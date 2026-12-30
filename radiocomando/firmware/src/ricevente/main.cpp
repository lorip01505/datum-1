// APEX | Ricevente sull'auto: ESP-NOW -> ESC (GPIO26) e servo (GPIO27), telemetria LiPo (GPIO34).
//
// Sicurezza:
//  - all'accensione le uscite sono spente (i pull-down da 10k tengono basso il segnale):
//    l'ESC non riceve impulsi finche' non arriva un pacchetto valido dalla radio abbinata;
//  - pacchetti accettati solo dalla radio abbinata, con firma, versione, CRC e cifratura ESP-NOW;
//  - dopo fsTimeout senza pacchetti validi: gas al valore di failsafe (neutro o freno leggero),
//    sterzo fermo o al centro, come impostato sulla radio;
//  - se la radio non e' armata il gas resta a neutro anche con il collegamento attivo;
//  - un nuovo abbinamento e' accettato solo nei primi 10 s dopo l'accensione.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "apex_keys.h"
#include "apex_protocol.h"

using namespace apex;

namespace {

constexpr int kPinEsc = 26;
constexpr int kPinServo = 27;
constexpr int kPinPack = 34;
constexpr int kPinLed = 2;
constexpr int kChEsc = 0;
constexpr int kChServo = 1;
constexpr int kPwmBits = 16;
constexpr uint32_t kPwmHz = 50;
constexpr uint32_t kPeriodUs = 1000000UL / kPwmHz;
constexpr float kPackRatio = (100.0f + 33.0f) / 33.0f;  // partitore R5/R6

const uint8_t kBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

portMUX_TYPE gMux = portMUX_INITIALIZER_UNLOCKED;

// stato condiviso con i callback Wi-Fi (protetto da gMux)
struct Shared {
    ControlPacket last{};
    uint32_t lastMs = 0;
    uint32_t validTotal = 0;
    bool newPacket = false;
    int8_t rssi = -127;
    bool bindPending = false;
    uint8_t bindMac[6] = {};
    uint32_t bindNonce = 0;
} gShared;

uint8_t gTxMac[6] = {};
bool gBound = false;
Preferences gPrefs;

// stato del ciclo principale
RxState gState = RxState::Waiting;
bool gOutputsOn = false;
uint16_t gEscUs = kNeutralUs;
uint16_t gServoUs = kNeutralUs;
uint16_t gFailsafeCount = 0;
float gPackMv = 0.0f;
uint8_t gRxPerSecond = 0;

bool sameMac(const uint8_t *a, const uint8_t *b) {
    return memcmp(a, b, 6) == 0;
}

uint32_t dutyFor(uint16_t us) {
    return (uint32_t(us) * ((1UL << kPwmBits) - 1)) / kPeriodUs;
}

void outputsOn() {
    if (gOutputsOn) {
        return;
    }
    ledcSetup(kChEsc, kPwmHz, kPwmBits);
    ledcSetup(kChServo, kPwmHz, kPwmBits);
    ledcWrite(kChEsc, dutyFor(gEscUs));
    ledcWrite(kChServo, dutyFor(gServoUs));
    ledcAttachPin(kPinEsc, kChEsc);
    ledcAttachPin(kPinServo, kChServo);
    gOutputsOn = true;
}

void writeOutputs(uint16_t escUs, uint16_t servoUs) {
    escUs = constrain(escUs, kMinUs, kMaxUs);
    servoUs = constrain(servoUs, kSteerMinUs, kSteerMaxUs);
    if (!gOutputsOn) {
        gEscUs = escUs;
        gServoUs = servoUs;
        outputsOn();
        return;
    }
    if (escUs != gEscUs) {
        gEscUs = escUs;
        ledcWrite(kChEsc, dutyFor(escUs));
    }
    if (servoUs != gServoUs) {
        gServoUs = servoUs;
        ledcWrite(kChServo, dutyFor(servoUs));
    }
}

// RSSI: ESP-NOW non lo passa al callback in questa versione del core, lo leggo in modalita' promiscua
void onPromiscuous(void *buf, wifi_promiscuous_pkt_type_t type) {
    if (type != WIFI_PKT_MGMT || !gBound) {
        return;
    }
    const wifi_promiscuous_pkt_t *pkt = static_cast<wifi_promiscuous_pkt_t *>(buf);
    const uint8_t *sender = pkt->payload + 10;  // addr2 nell'intestazione 802.11
    if (sameMac(sender, gTxMac)) {
        portENTER_CRITICAL_ISR(&gMux);
        gShared.rssi = int8_t(pkt->rx_ctrl.rssi);
        portEXIT_CRITICAL_ISR(&gMux);
    }
}

void onReceive(const uint8_t *mac, const uint8_t *data, int length) {
    if (!mac || !data) {
        return;
    }
    if (length == int(sizeof(ControlPacket))) {
        ControlPacket p;
        memcpy(&p, data, sizeof(p));
        if (!gBound || !sameMac(mac, gTxMac) || !valid(p, PacketType::Control)) {
            return;
        }
        portENTER_CRITICAL(&gMux);
        // scarta pacchetti vecchi o ripetuti (la sequenza riparte se la radio si riavvia)
        const bool newer = int32_t(p.seq - gShared.last.seq) > 0 || p.seq < 50;
        if (newer) {
            gShared.last = p;
            gShared.lastMs = millis();
            gShared.validTotal++;
            gShared.newPacket = true;
        }
        portEXIT_CRITICAL(&gMux);
        return;
    }
    if (length == int(sizeof(BindPacket))) {
        BindPacket b;
        memcpy(&b, data, sizeof(b));
        const bool windowOpen = !gBound || millis() < kBindWindowMs;
        if (windowOpen && valid(b, PacketType::Bind) && sameMac(b.mac, mac)) {
            portENTER_CRITICAL(&gMux);
            memcpy(gShared.bindMac, mac, 6);
            gShared.bindNonce = b.nonce;
            gShared.bindPending = true;
            portEXIT_CRITICAL(&gMux);
        }
    }
}

void addPeer(const uint8_t *mac, bool encrypt) {
    if (esp_now_is_peer_exist(mac)) {
        esp_now_del_peer(mac);
    }
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, mac, 6);
    peer.channel = kChannel;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = encrypt;
    if (encrypt) {
        memcpy(peer.lmk, kLmk, 16);
    }
    esp_now_add_peer(&peer);
}

void completeBind() {
    uint8_t mac[6];
    uint32_t nonce;
    portENTER_CRITICAL(&gMux);
    memcpy(mac, gShared.bindMac, 6);
    nonce = gShared.bindNonce;
    gShared.bindPending = false;
    portEXIT_CRITICAL(&gMux);

    memcpy(gTxMac, mac, 6);
    gBound = true;
    gPrefs.putBytes("txmac", gTxMac, 6);
    addPeer(gTxMac, true);

    BindPacket ack{};
    WiFi.macAddress(ack.mac);
    ack.nonce = nonce;
    seal(ack, PacketType::BindAck);
    for (int i = 0; i < 5; ++i) {
        esp_now_send(kBroadcast, reinterpret_cast<uint8_t *>(&ack), sizeof(ack));
        delay(20);
    }
    Serial.printf("[APEX RX] abbinata alla radio %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2], mac[3],
                  mac[4], mac[5]);
}

void sendTelemetry(const ControlPacket &p, int8_t rssi) {
    TelemetryPacket t{};
    t.seqEcho = p.seq;
    t.txMicrosEcho = p.txMicros;
    t.packMv = uint16_t(gPackMv);
    t.rssi = rssi;
    t.rxPerSecond = gRxPerSecond;
    t.failsafeCount = gFailsafeCount;
    t.uptimeS = uint16_t(millis() / 1000UL);
    t.state = uint8_t(gState);
    seal(t, PacketType::Telemetry);
    esp_now_send(gTxMac, reinterpret_cast<uint8_t *>(&t), sizeof(t));
}

void updatePack(uint32_t now) {
    static uint32_t last = 0;
    if (now - last < 100) {
        return;
    }
    last = now;
    uint32_t sum = 0;
    for (int i = 0; i < 8; ++i) {
        sum += analogReadMilliVolts(kPinPack);
    }
    const float mv = float(sum) / 8.0f * kPackRatio;
    gPackMv = gPackMv <= 0.0f ? mv : gPackMv + 0.2f * (mv - gPackMv);
}

void updateLed(uint32_t now) {
    bool on = false;
    switch (gState) {
        case RxState::Waiting:
            on = gBound ? ((now / 1000) % 2 == 0) : ((now / 100) % 2 == 0);  // lento: abbinata; veloce: da abbinare
            break;
        case RxState::Ok:
            on = true;
            break;
        case RxState::Failsafe:
            on = (now / 250) % 2 == 0;
            break;
    }
    digitalWrite(kPinLed, on ? HIGH : LOW);
}

}  // namespace

void setup() {
    pinMode(kPinEsc, INPUT);    // nessun impulso: i pull-down tengono il segnale basso
    pinMode(kPinServo, INPUT);
    pinMode(kPinLed, OUTPUT);
    analogSetPinAttenuation(kPinPack, ADC_11db);
    Serial.begin(115200);

    gPrefs.begin("apexrx", false);
    gBound = gPrefs.getBytes("txmac", gTxMac, 6) == 6;

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(kChannel, WIFI_SECOND_CHAN_NONE);
    wifi_promiscuous_filter_t filter{};
    filter.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
    esp_wifi_set_promiscuous_filter(&filter);
    esp_wifi_set_promiscuous_rx_cb(onPromiscuous);
    esp_wifi_set_max_tx_power(80);  // 20 dBm

    if (esp_now_init() != ESP_OK) {
        Serial.println("[APEX RX] errore ESP-NOW: riavvio");
        delay(1000);
        ESP.restart();
    }
    esp_now_set_pmk(kPmk);
    esp_now_register_recv_cb(onReceive);
    addPeer(kBroadcast, false);
    if (gBound) {
        addPeer(gTxMac, true);
    }
    Serial.printf("[APEX RX] pronta, %s. MAC %s\n", gBound ? "abbinata" : "DA ABBINARE", WiFi.macAddress().c_str());
}

void loop() {
    const uint32_t now = millis();

    bool bindPending;
    portENTER_CRITICAL(&gMux);
    bindPending = gShared.bindPending;
    portEXIT_CRITICAL(&gMux);
    if (bindPending) {
        completeBind();
    }

    ControlPacket p;
    uint32_t lastMs, total;
    bool fresh;
    int8_t rssi;
    portENTER_CRITICAL(&gMux);
    p = gShared.last;
    lastMs = gShared.lastMs;
    total = gShared.validTotal;
    fresh = gShared.newPacket;
    gShared.newPacket = false;
    rssi = gShared.rssi;
    portEXIT_CRITICAL(&gMux);

    // pacchetti validi nell'ultimo secondo
    static uint32_t secondStart = 0, secondBase = 0;
    if (now - secondStart >= 1000) {
        gRxPerSecond = uint8_t(min<uint32_t>(255, total - secondBase));
        secondBase = total;
        secondStart = now;
    }

    if (total == 0) {
        gState = RxState::Waiting;  // mai ricevuto nulla: uscite spente
    } else {
        const uint32_t timeoutMs = max<uint32_t>(100, uint32_t(p.fsTimeout10ms) * 10UL);
        const bool linkOk = (now - lastMs) <= timeoutMs;
        if (linkOk) {
            gState = RxState::Ok;
            const bool armed = p.flags & kFlagArmed;
            const uint16_t esc = armed ? p.throttleUs : kNeutralUs;
            writeOutputs(esc, p.steerUs);
        } else {
            if (gState != RxState::Failsafe) {
                ++gFailsafeCount;
                Serial.println("[APEX RX] FAILSAFE");
            }
            gState = RxState::Failsafe;
            const uint16_t fsEsc = constrain(p.fsThrottleUs, kMinUs, kNeutralUs);
            const uint16_t fsServo = (p.flags & kFlagFsSteerHold) ? gServoUs : kNeutralUs;
            writeOutputs(fsEsc, fsServo);
        }
    }

    if (fresh && (p.seq % kTelemetryEvery) == 0) {
        sendTelemetry(p, rssi);
    }
    updatePack(now);
    updateLed(now);
    delay(2);
}

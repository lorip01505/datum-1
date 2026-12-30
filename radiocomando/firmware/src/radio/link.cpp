// APEX | Radio: collegamento ESP-NOW con la ricevente, abbinamento e telemetria.
#include <WiFi.h>
#include <esp_now.h>
#include <esp_random.h>
#include <esp_wifi.h>

#include "apex_keys.h"
#include "app.h"

namespace app {

namespace {

const uint8_t kBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
constexpr uint32_t kBindTimeoutMs = 20000;

portMUX_TYPE gMux = portMUX_INITIALIZER_UNLOCKED;
uint8_t gRxMac[6] = {};
volatile bool gBound = false;

LinkStats gStats;
uint32_t gLastTelemetryMs = 0;

volatile BindState gBindState = BindState::Idle;
uint32_t gBindNonce = 0;
uint32_t gBindStartMs = 0;
uint32_t gBindLastSendMs = 0;
volatile bool gBindAckPending = false;
uint8_t gBindAckMac[6] = {};

bool sameMac(const uint8_t *a, const uint8_t *b) {
    return memcmp(a, b, 6) == 0;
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

void onSent(const uint8_t *mac, esp_now_send_status_t status) {
    if (status != ESP_NOW_SEND_SUCCESS && gBound && mac && sameMac(mac, gRxMac)) {
        portENTER_CRITICAL_ISR(&gMux);
        gStats.sendFail++;
        portEXIT_CRITICAL_ISR(&gMux);
    }
}

void onPromiscuous(void *buf, wifi_promiscuous_pkt_type_t type) {
    if (type != WIFI_PKT_MGMT || !gBound) {
        return;
    }
    const wifi_promiscuous_pkt_t *pkt = static_cast<wifi_promiscuous_pkt_t *>(buf);
    if (sameMac(pkt->payload + 10, gRxMac)) {
        portENTER_CRITICAL_ISR(&gMux);
        gStats.rssiTx = int8_t(pkt->rx_ctrl.rssi);
        portEXIT_CRITICAL_ISR(&gMux);
    }
}

void onReceive(const uint8_t *mac, const uint8_t *data, int length) {
    if (!mac || !data) {
        return;
    }
    if (length == int(sizeof(TelemetryPacket)) && gBound && sameMac(mac, gRxMac)) {
        TelemetryPacket t;
        memcpy(&t, data, sizeof(t));
        if (!valid(t, PacketType::Telemetry)) {
            return;
        }
        const uint32_t now = millis();
        const float rtt = float(uint32_t(micros() - t.txMicrosEcho)) / 1000.0f;
        portENTER_CRITICAL(&gMux);
        if (gLastTelemetryMs != 0) {
            const uint32_t gap = now - gLastTelemetryMs;
            if (gap > gStats.maxGapMs) {
                gStats.maxGapMs = gap;
            }
        }
        gLastTelemetryMs = now;
        gStats.packMv = t.packMv;
        gStats.rssiRx = t.rssi;
        gStats.lq = uint8_t(min<int>(100, t.rxPerSecond * 2));
        gStats.failsafeCount = t.failsafeCount;
        gStats.rxUptimeS = t.uptimeS;
        gStats.rxState = t.state;
        gStats.rttMs = gStats.rttMs <= 0 ? rtt : gStats.rttMs + 0.2f * (rtt - gStats.rttMs);
        portEXIT_CRITICAL(&gMux);
        return;
    }
    if (length == int(sizeof(BindPacket)) && gBindState == BindState::Searching) {
        BindPacket b;
        memcpy(&b, data, sizeof(b));
        if (valid(b, PacketType::BindAck) && b.nonce == gBindNonce && sameMac(b.mac, mac)) {
            portENTER_CRITICAL(&gMux);
            memcpy(gBindAckMac, mac, 6);
            gBindAckPending = true;
            portEXIT_CRITICAL(&gMux);
        }
    }
}

}  // namespace

void linkBegin() {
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
        Serial.println("[APEX] errore ESP-NOW");
        return;
    }
    esp_now_set_pmk(kPmk);
    esp_now_register_recv_cb(onReceive);
    esp_now_register_send_cb(onSent);
    addPeer(kBroadcast, false);
    const Settings s = cfgGet();
    if (s.bound) {
        memcpy(gRxMac, s.rxMac, 6);
        addPeer(gRxMac, true);
        gBound = true;
    }
    gStats.bound = gBound;
    Serial.printf("[APEX] radio MAC %s, %s\n", WiFi.macAddress().c_str(), gBound ? "abbinata" : "da abbinare");
}

void linkSendControl(ControlPacket &p) {
    if (!gBound || gBindState == BindState::Searching) {
        return;
    }
    seal(p, PacketType::Control);
    esp_now_send(gRxMac, reinterpret_cast<uint8_t *>(&p), sizeof(p));
    portENTER_CRITICAL(&gMux);
    gStats.sent++;
    portEXIT_CRITICAL(&gMux);
}

void linkTick(uint32_t now) {
    if (gBindState != BindState::Searching) {
        return;
    }
    if (gBindAckPending) {
        uint8_t mac[6];
        portENTER_CRITICAL(&gMux);
        memcpy(mac, gBindAckMac, 6);
        gBindAckPending = false;
        portEXIT_CRITICAL(&gMux);
        if (gBound) {
            esp_now_del_peer(gRxMac);
        }
        memcpy(gRxMac, mac, 6);
        addPeer(gRxMac, true);
        gBound = true;
        cfgApply([&](Settings &s) {
            s.bound = 1;
            memcpy(s.rxMac, mac, 6);
        });
        linkResetStats();
        gBindState = BindState::Done;
        Serial.printf("[APEX] abbinata alla ricevente %02X:%02X:%02X:%02X:%02X:%02X\n", mac[0], mac[1], mac[2],
                      mac[3], mac[4], mac[5]);
        return;
    }
    if (now - gBindStartMs > kBindTimeoutMs) {
        gBindState = BindState::Timeout;
        return;
    }
    if (now - gBindLastSendMs >= 100) {
        gBindLastSendMs = now;
        BindPacket b{};
        WiFi.macAddress(b.mac);
        b.nonce = gBindNonce;
        seal(b, PacketType::Bind);
        esp_now_send(kBroadcast, reinterpret_cast<uint8_t *>(&b), sizeof(b));
    }
}

LinkStats linkStats() {
    const uint32_t now = millis();
    LinkStats s;
    portENTER_CRITICAL(&gMux);
    s = gStats;
    const uint32_t last = gLastTelemetryMs;
    portEXIT_CRITICAL(&gMux);
    s.bound = gBound;
    s.telemetryAgeMs = last == 0 ? 0xFFFFFFFF : now - last;
    s.telemetryFresh = last != 0 && s.telemetryAgeMs < 500;
    if (!s.telemetryFresh) {
        s.lq = 0;
    }
    return s;
}

void linkResetStats() {
    portENTER_CRITICAL(&gMux);
    gStats.maxGapMs = 0;
    gStats.sent = 0;
    gStats.sendFail = 0;
    portEXIT_CRITICAL(&gMux);
}

void linkStartBind() {
    gBindNonce = esp_random();
    gBindStartMs = millis();
    gBindLastSendMs = 0;
    gBindAckPending = false;
    gBindState = BindState::Searching;
}

BindState linkBindState() {
    return gBindState;
}

void linkCancelBind() {
    gBindState = BindState::Idle;
}

}  // namespace app

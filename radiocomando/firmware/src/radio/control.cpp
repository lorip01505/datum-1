// APEX | Radio: ciclo di controllo a 50 Hz sul core 0.
// Legge volantino e grilletto, applica calibrazione e impostazioni, invia alla ricevente.
#include "app.h"

namespace app {

namespace {

portMUX_TYPE gMux = portMUX_INITIALIZER_UNLOCKED;
Live gLive;
volatile bool gArmed = false;
volatile bool gMenuLock = false;
volatile EscCal gEscCal = EscCal::Off;
uint32_t gLinkLostSince = 0;

uint16_t readAdc(int pin) {
    uint32_t sum = 0;
    for (int i = 0; i < 8; ++i) {
        sum += analogRead(pin);
    }
    return uint16_t(sum / 8);
}

void controlTask(void *) {
    ThrottleState throttleState;
    float fSteer = -1, fThrottle = -1;
    uint32_t seq = 1;
    uint32_t lastBatMs = 0;
    float radioMv = 0;
    uint32_t loops = 0, loopWindowStart = millis(), busyUs = 0;
    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(kControlPeriodMs));
        const uint32_t t0 = micros();
        const uint32_t now = millis();
        const Settings s = cfgGet();

        // ingressi con filtro leggero (passa basso del primo ordine)
        const uint16_t rawSteer = readAdc(kPinSteer);
        const uint16_t rawThrottle = readAdc(kPinThrottle);
        fSteer = fSteer < 0 ? rawSteer : fSteer + 0.5f * (float(rawSteer) - fSteer);
        fThrottle = fThrottle < 0 ? rawThrottle : fThrottle + 0.5f * (float(rawThrottle) - fThrottle);
        const float steerIn = normalize(uint16_t(fSteer), s.stLeft, s.stCenter, s.stRight, 0.01f);
        const float throttleIn = normalize(uint16_t(fThrottle), s.thBrake, s.thRest, s.thFull, s.thDeadband / 100.0f);

        // collegamento: se manca da oltre 1 s si disarma (al ritorno serve riarmare a grilletto rilasciato)
        const LinkStats ls = linkStats();
        if (ls.telemetryFresh) {
            gLinkLostSince = 0;
        } else if (gLinkLostSince == 0) {
            gLinkLostSince = now;
        } else if (gArmed && now - gLinkLostSince > 1000) {
            gArmed = false;
        }
        if (gMenuLock) {
            gArmed = false;
        }

        const SteerOut st = steer(s, steerIn);
        ThrottleOut th = throttle(s, throttleIn, kControlPeriodMs / 1000.0f, throttleState, gArmed);

        ControlPacket p{};
        p.seq = seq++;
        p.txMicros = micros();
        p.steerUs = st.us;
        p.throttleUs = th.us;
        p.fsThrottleUs = failsafeThrottleUs(s);
        p.fsTimeout10ms = uint8_t(s.fsTimeoutMs / 10);
        p.flags = (gArmed ? kFlagArmed : 0) | (s.fsSteerHold ? kFlagFsSteerHold : 0);

        // taratura ESC: valori fissi, ruote sollevate, comandi ignorati
        const EscCal cal = gEscCal;
        if (cal != EscCal::Off) {
            p.flags = kFlagArmed | kFlagEscCalibration | kFlagFsSteerHold;
            p.steerUs = kNeutralUs;
            p.throttleUs = cal == EscCal::Full ? kMaxUs : (cal == EscCal::Brake ? kMinUs : kNeutralUs);
            p.fsThrottleUs = kNeutralUs;
            th.gasPercent = cal == EscCal::Full ? 100 : 0;
            th.brakePercent = cal == EscCal::Brake ? 100 : 0;
        }
        linkSendControl(p);
        linkTick(now);

        // batteria della radio (partitore 1:2)
        if (now - lastBatMs >= 250) {
            lastBatMs = now;
            uint32_t sum = 0;
            for (int i = 0; i < 4; ++i) {
                sum += analogReadMilliVolts(kPinVbat);
            }
            const float mv = float(sum) / 4.0f * float(s.vbatRatio1000) / 1000.0f;
            radioMv = radioMv <= 0 ? mv : radioMv + 0.1f * (mv - radioMv);
        }

        busyUs += micros() - t0;
        ++loops;
        float hz = -1;
        uint8_t load = 0;
        if (now - loopWindowStart >= 1000) {
            hz = loops * 1000.0f / float(now - loopWindowStart);
            load = uint8_t(min<uint32_t>(100, busyUs / ((now - loopWindowStart) * 10)));
            loops = 0;
            busyUs = 0;
            loopWindowStart = now;
        }

        portENTER_CRITICAL(&gMux);
        gLive.rawSteer = uint16_t(fSteer);
        gLive.rawThrottle = uint16_t(fThrottle);
        gLive.steerIn = steerIn;
        gLive.throttleIn = throttleIn;
        gLive.steerPct = st.percent;
        gLive.gasPct = th.gasPercent;
        gLive.brakePct = th.brakePercent;
        gLive.steerUs = p.steerUs;
        gLive.throttleUs = p.throttleUs;
        gLive.armed = gArmed;
        gLive.menuLock = gMenuLock;
        gLive.escCal = cal;
        gLive.radioMv = uint16_t(radioMv);
        if (hz >= 0) {
            gLive.loopHz = hz;
            gLive.loopLoadPct = load;
        }
        gLive.uptimeS = now / 1000;
        portEXIT_CRITICAL(&gMux);
    }
}

}  // namespace

void controlBegin() {
    analogReadResolution(12);
    analogSetPinAttenuation(kPinSteer, ADC_11db);
    analogSetPinAttenuation(kPinThrottle, ADC_11db);
    analogSetPinAttenuation(kPinVbat, ADC_11db);
    xTaskCreatePinnedToCore(controlTask, "apex_ctrl", 4096, nullptr, 10, nullptr, 0);
}

Live live() {
    Live copy;
    portENTER_CRITICAL(&gMux);
    copy = gLive;
    portEXIT_CRITICAL(&gMux);
    return copy;
}

const char *requestArm(bool on) {
    if (!on) {
        gArmed = false;
        return nullptr;
    }
    if (gMenuLock) {
        return "Esci dal menu per armare";
    }
    const Live l = live();
    if (!linkStats().telemetryFresh) {
        return "Nessun collegamento con l'auto";
    }
    if (fabsf(l.throttleIn) > 0.05f) {
        return "Rilascia il grilletto per armare";
    }
    gArmed = true;
    return nullptr;
}

void setMenuLock(bool locked) {
    gMenuLock = locked;
    if (locked) {
        gArmed = false;
    }
}

void setEscCalibration(EscCal c) {
    gEscCal = c;
    if (c == EscCal::Off) {
        gArmed = false;
    }
}

}  // namespace app

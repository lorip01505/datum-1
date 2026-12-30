// APEX | Radio: dichiarazioni condivise tra controllo (core 0) e interfaccia (core 1).
#pragma once
#include <Arduino.h>

#include "apex_mixer.h"
#include "apex_protocol.h"

namespace app {
using namespace apex;

constexpr int kPinSteer = 32;
constexpr int kPinThrottle = 33;
constexpr int kPinVbat = 35;
constexpr const char *kFirmware = "0.4.1";

// ---------- impostazioni (modificate dall'interfaccia, lette dal controllo) ----------
Settings cfgGet();                       // copia coerente
void cfgEdit(void (*fn)(Settings &, int32_t), int32_t arg);
template <typename F>
void cfgApply(F fn);                     // vedi sotto
void storeBegin();
void storeSaveLater();                   // salva 1,5 s dopo l'ultima modifica
void storeTick();
void storeFactoryReset();

// ---------- collegamento ----------
enum class BindState : uint8_t { Idle, Searching, Done, Timeout };
struct LinkStats {
    bool bound = false;
    bool telemetryFresh = false;   // telemetria entro 500 ms
    uint32_t telemetryAgeMs = 0xFFFFFFFF;
    uint8_t lq = 0;                // % pacchetti arrivati alla ricevente nell'ultimo secondo
    int8_t rssiRx = -127;          // misurato dalla ricevente
    int8_t rssiTx = -127;          // misurato qui sui pacchetti di telemetria
    float rttMs = 0;
    uint32_t maxGapMs = 0;
    uint32_t sent = 0;
    uint32_t sendFail = 0;
    uint16_t packMv = 0;
    uint16_t failsafeCount = 0;
    uint16_t rxUptimeS = 0;
    uint8_t rxState = 0;
};
void linkBegin();
void linkSendControl(ControlPacket &p);  // sigilla e invia (solo se abbinata)
void linkTick(uint32_t nowMs);           // abbinamento in corso
LinkStats linkStats();
void linkResetStats();
void linkStartBind();
BindState linkBindState();
void linkCancelBind();

// ---------- controllo ----------
enum class EscCal : uint8_t { Off, Neutral, Full, Brake };
struct Live {
    uint16_t rawSteer = 0, rawThrottle = 0;
    float steerIn = 0, throttleIn = 0;    // -1..1 dopo calibrazione
    float steerPct = 0;                   // uscita sterzo %
    float gasPct = 0, brakePct = 0;       // uscita gas/freno %
    uint16_t steerUs = 1500, throttleUs = 1500;
    bool armed = false;
    bool menuLock = false;
    EscCal escCal = EscCal::Off;
    uint16_t radioMv = 0;                 // tensione cella radio
    float loopHz = 0;
    uint8_t loopLoadPct = 0;
    uint32_t uptimeS = 0;
};
void controlBegin();
Live live();
// richiesta di armamento: accettata solo con grilletto a riposo e collegamento attivo
// restituisce nullptr se accettata, altrimenti il motivo da mostrare
const char *requestArm(bool on);
void setMenuLock(bool locked);            // nei menu: disarma e blocca il gas a neutro
void setEscCalibration(EscCal c);

// ---------- display e interfaccia ----------
void displayBegin();
void displayCalibrateTouch();             // disegna i 4 angoli e salva la calibrazione
void displayBacklight(uint8_t percent);
uint32_t displayFps();
void uiBegin();
void serialLog(bool on);
bool serialLogOn();

template <typename F>
void cfgApply(F fn) {
    extern portMUX_TYPE gCfgMux;
    extern Settings gCfg;
    portENTER_CRITICAL(&gCfgMux);
    fn(gCfg);
    sanitize(gCfg);
    gCfg.crc = settingsCrc(gCfg);
    portEXIT_CRITICAL(&gCfgMux);
    storeSaveLater();
}

}  // namespace app

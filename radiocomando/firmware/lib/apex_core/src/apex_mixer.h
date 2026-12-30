// APEX | Impostazioni del modello e calcolo delle uscite (sterzo e gas).
// Codice senza dipendenze dall'hardware: compilato anche sul PC per i test.
#pragma once
#include <stdint.h>

namespace apex {

constexpr uint16_t kSettingsMagic = 0xA9E5;
constexpr uint16_t kSettingsVersion = 3;

enum Mode : uint8_t { ModeEco = 0, ModeSport = 1, ModeRace = 2 };

struct ModeCfg {
    uint8_t limit;    // % gas massimo
    uint16_t rampMs;  // tempo minimo 0 -> 100 % gas (anti-slittamento), 0 = libero
};

struct Settings {
    uint16_t magic;
    uint16_t version;
    // calibrazione ingressi: valori ADC grezzi a fine corsa e a riposo
    uint16_t stLeft, stCenter, stRight;
    uint16_t thBrake, thRest, thFull;
    // sterzo
    int8_t stExpo;        // -100..100 %
    uint8_t stRate;       // dual rate 20..100 %
    uint8_t stEpLeft;     // fine corsa 50..120 %
    uint8_t stEpRight;
    int8_t stTrim;        // passi da 5 us, -20..20
    uint8_t stReverse;
    // gas / freno
    int8_t thExpo;        // -100..100 %
    uint8_t brakeRate;    // 0..100 %
    uint8_t thEpForward;  // 50..120 %
    uint8_t thEpBrake;
    uint8_t thDeadband;   // 0..10 %
    uint8_t thReverse;
    // modalita'
    ModeCfg modes[3];
    uint8_t mode;
    // sicurezza
    uint16_t fsTimeoutMs; // 100..1000
    uint8_t fsBrake;      // 0..50 % di freno in failsafe (0 = neutro)
    uint8_t fsSteerHold;  // 1 = tieni, 0 = centro
    uint16_t radioWarnMv; // allarme batteria radio (cella)
    uint16_t carCellWarnMv;
    // radio
    uint8_t backlight;    // 10..100 %
    uint8_t bound;
    uint8_t rxMac[6];
    uint8_t touchValid;
    uint16_t touchCal[8];
    uint16_t vbatRatio1000;  // rapporto partitore x1000 (2000 = 1:2)
    uint16_t crc;
};

void defaults(Settings &s);
bool sanitize(Settings &s);           // riporta i valori nei limiti, true se ha corretto qualcosa
uint16_t settingsCrc(const Settings &s);

float clampf(float v, float lo, float hi);
// valore grezzo -> -1..+1 con zona morta, calibrazione a tre punti in qualsiasi verso
float normalize(uint16_t raw, uint16_t negEnd, uint16_t center, uint16_t posEnd, float deadband);
float expo(float x, int8_t expoPercent);

struct SteerOut {
    float percent;  // -100..100 dopo expo, dual rate e fine corsa (negativo = sinistra)
    uint16_t us;
};
SteerOut steer(const Settings &s, float in);

struct ThrottleState {
    float gas = 0.0f;  // stato della rampa, 0..1
};
struct ThrottleOut {
    float gasPercent;    // 0..100 effettivo verso l'ESC
    float brakePercent;  // 0..100
    uint16_t us;
};
ThrottleOut throttle(const Settings &s, float in, float dtS, ThrottleState &state, bool armed);
uint16_t failsafeThrottleUs(const Settings &s);

int liionPercent(uint16_t cellMv);  // stima carica di una cella Li-ion a carico leggero

}  // namespace apex

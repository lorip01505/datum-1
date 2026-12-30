// APEX | Implementazione comune: CRC, impostazioni, calcolo uscite.
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "apex_mixer.h"
#include "apex_protocol.h"

namespace apex {

uint16_t crc16(const void *data, size_t length) {
    // CRC-16/CCITT-FALSE
    const uint8_t *bytes = static_cast<const uint8_t *>(data);
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= uint16_t(bytes[i]) << 8;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x8000) ? uint16_t((crc << 1) ^ 0x1021) : uint16_t(crc << 1);
        }
    }
    return crc;
}

uint16_t settingsCrc(const Settings &s) {
    return crc16(&s, offsetof(Settings, crc));
}

void defaults(Settings &s) {
    memset(&s, 0, sizeof(s));
    s.magic = kSettingsMagic;
    s.version = kSettingsVersion;
    s.stLeft = 300;
    s.stCenter = 1900;
    s.stRight = 3700;
    s.thBrake = 1300;
    s.thRest = 1850;
    s.thFull = 3400;
    s.stExpo = 30;
    s.stRate = 100;
    s.stEpLeft = 100;
    s.stEpRight = 100;
    s.stTrim = 0;
    s.stReverse = 0;
    s.thExpo = 15;
    s.brakeRate = 60;
    s.thEpForward = 100;
    s.thEpBrake = 100;
    s.thDeadband = 3;
    s.thReverse = 0;
    s.modes[ModeEco] = {40, 300};
    s.modes[ModeSport] = {75, 100};
    s.modes[ModeRace] = {100, 0};
    s.mode = ModeSport;
    s.fsTimeoutMs = 200;
    s.fsBrake = 0;
    s.fsSteerHold = 1;
    s.radioWarnMv = 3450;
    s.carCellWarnMv = 3500;
    s.backlight = 80;
    s.bound = 0;
    s.touchValid = 0;
    s.vbatRatio1000 = 2000;
    s.crc = settingsCrc(s);
}

template <typename T>
static bool fix(T &v, long lo, long hi) {
    if (long(v) < lo) {
        v = T(lo);
        return true;
    }
    if (long(v) > hi) {
        v = T(hi);
        return true;
    }
    return false;
}

bool sanitize(Settings &s) {
    bool changed = false;
    changed |= fix(s.stExpo, -100, 100);
    changed |= fix(s.stRate, 20, 100);
    changed |= fix(s.stEpLeft, 50, 120);
    changed |= fix(s.stEpRight, 50, 120);
    changed |= fix(s.stTrim, -20, 20);
    changed |= fix(s.stReverse, 0, 1);
    changed |= fix(s.thExpo, -100, 100);
    changed |= fix(s.brakeRate, 0, 100);
    changed |= fix(s.thEpForward, 50, 120);
    changed |= fix(s.thEpBrake, 50, 120);
    changed |= fix(s.thDeadband, 0, 10);
    changed |= fix(s.thReverse, 0, 1);
    for (auto &m : s.modes) {
        changed |= fix(m.limit, 10, 100);
        changed |= fix(m.rampMs, 0, 1000);
    }
    changed |= fix(s.mode, 0, 2);
    changed |= fix(s.fsTimeoutMs, 100, 1000);
    changed |= fix(s.fsBrake, 0, 50);
    changed |= fix(s.fsSteerHold, 0, 1);
    changed |= fix(s.radioWarnMv, 3200, 3800);
    changed |= fix(s.carCellWarnMv, 3200, 3900);
    changed |= fix(s.backlight, 10, 100);
    changed |= fix(s.vbatRatio1000, 1500, 2500);
    // calibrazioni degeneri: torna ai valori di fabbrica per quell'asse
    if (abs(int(s.stLeft) - int(s.stCenter)) < 200 || abs(int(s.stRight) - int(s.stCenter)) < 200) {
        s.stLeft = 300;
        s.stCenter = 1900;
        s.stRight = 3700;
        changed = true;
    }
    if (abs(int(s.thBrake) - int(s.thRest)) < 150 || abs(int(s.thFull) - int(s.thRest)) < 150) {
        s.thBrake = 1300;
        s.thRest = 1850;
        s.thFull = 3400;
        changed = true;
    }
    return changed;
}

float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

float normalize(uint16_t raw, uint16_t negEnd, uint16_t center, uint16_t posEnd, float deadband) {
    const float r = float(raw), c = float(center);
    float v;
    const bool towardPos = (r - c) * (float(posEnd) - c) >= 0.0f;
    if (towardPos) {
        const float span = float(posEnd) - c;
        v = span != 0.0f ? (r - c) / span : 0.0f;
    } else {
        const float span = c - float(negEnd);
        v = span != 0.0f ? (r - c) / span : 0.0f;
    }
    v = clampf(v, -1.0f, 1.0f);
    deadband = clampf(deadband, 0.0f, 0.5f);
    const float a = fabsf(v);
    if (a <= deadband) {
        return 0.0f;
    }
    const float scaled = (a - deadband) / (1.0f - deadband);
    return v < 0 ? -scaled : scaled;
}

float expo(float x, int8_t expoPercent) {
    x = clampf(x, -1.0f, 1.0f);
    const float k = fabsf(float(expoPercent)) / 100.0f;
    if (expoPercent >= 0) {
        // centro piu' dolce
        return (1.0f - k) * x + k * x * x * x;
    }
    // centro piu' pronto
    const float a = fabsf(x);
    const float sharp = 1.0f - (1.0f - a) * (1.0f - a) * (1.0f - a);
    return (1.0f - k) * x + k * (x < 0 ? -sharp : sharp);
}

SteerOut steer(const Settings &s, float in) {
    float x = clampf(in, -1.0f, 1.0f);
    if (s.stReverse) {
        x = -x;
    }
    float y = expo(x, s.stExpo) * float(s.stRate) / 100.0f;
    const float ep = (y < 0 ? s.stEpLeft : s.stEpRight) / 100.0f;
    // il fermo si misura dal centro corretto col trim: e' li' che le ruote sono dritte
    constexpr float kLimit = float(kSteerLimitUs) / float(kSteerTravelUs);
    y = clampf(y * ep, -kLimit, kLimit);
    const float us = float(kNeutralUs) + float(s.stTrim) * 5.0f + y * float(kSteerTravelUs);
    SteerOut out;
    out.percent = y * 100.0f;
    out.us = uint16_t(lroundf(clampf(us, float(kSteerMinUs), float(kSteerMaxUs))));
    return out;
}

ThrottleOut throttle(const Settings &s, float in, float dtS, ThrottleState &state, bool armed) {
    float x = clampf(in, -1.0f, 1.0f);
    if (s.thReverse) {
        x = -x;
    }
    if (!armed) {
        x = 0.0f;
    }
    const ModeCfg &mode = s.modes[s.mode > 2 ? 2 : s.mode];
    float target = x > 0 ? expo(x, s.thExpo) * float(mode.limit) / 100.0f : 0.0f;
    if (target > state.gas && mode.rampMs > 0) {
        const float step = dtS * 1000.0f / float(mode.rampMs);
        state.gas = state.gas + step < target ? state.gas + step : target;
    } else {
        state.gas = target;  // il rilascio e' sempre immediato
    }
    const float brake = x < 0 ? -x * float(s.brakeRate) / 100.0f : 0.0f;
    float us = float(kNeutralUs);
    if (state.gas > 0.0f) {
        us += state.gas * 500.0f * float(s.thEpForward) / 100.0f;
    } else if (brake > 0.0f) {
        us -= brake * 500.0f * float(s.thEpBrake) / 100.0f;
    }
    ThrottleOut out;
    out.gasPercent = state.gas * 100.0f;
    out.brakePercent = brake * 100.0f;
    out.us = uint16_t(lroundf(clampf(us, float(kMinUs), float(kMaxUs))));
    return out;
}

uint16_t failsafeThrottleUs(const Settings &s) {
    const float us = float(kNeutralUs) - float(s.fsBrake) / 100.0f * 500.0f;
    return uint16_t(lroundf(clampf(us, float(kMinUs), float(kNeutralUs))));
}

int liionPercent(uint16_t cellMv) {
    static const uint16_t mv[] = {3300, 3450, 3600, 3700, 3750, 3800, 3900, 4000, 4100, 4200};
    static const uint8_t pct[] = {0, 5, 15, 30, 42, 52, 65, 78, 90, 100};
    if (cellMv <= mv[0]) {
        return 0;
    }
    for (int i = 1; i < 10; ++i) {
        if (cellMv <= mv[i]) {
            const float t = float(cellMv - mv[i - 1]) / float(mv[i] - mv[i - 1]);
            return int(lroundf(pct[i - 1] + t * (pct[i] - pct[i - 1])));
        }
    }
    return 100;
}

}  // namespace apex

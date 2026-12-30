// APEX | Radio: impostazioni in memoria non volatile (NVS), con firma, versione e CRC.
#include <Preferences.h>

#include "app.h"

namespace app {

portMUX_TYPE gCfgMux = portMUX_INITIALIZER_UNLOCKED;
Settings gCfg;

namespace {
Preferences gPrefs;
volatile uint32_t gDirtySince = 0;
volatile bool gDirty = false;
}  // namespace

Settings cfgGet() {
    Settings copy;
    portENTER_CRITICAL(&gCfgMux);
    copy = gCfg;
    portEXIT_CRITICAL(&gCfgMux);
    return copy;
}

void cfgEdit(void (*fn)(Settings &, int32_t), int32_t arg) {
    portENTER_CRITICAL(&gCfgMux);
    fn(gCfg, arg);
    sanitize(gCfg);
    gCfg.crc = settingsCrc(gCfg);
    portEXIT_CRITICAL(&gCfgMux);
    storeSaveLater();
}

void storeBegin() {
    gPrefs.begin("apex", false);
    Settings loaded;
    const size_t n = gPrefs.getBytes("cfg", &loaded, sizeof(loaded));
    const bool ok = n == sizeof(loaded) && loaded.magic == kSettingsMagic && loaded.version == kSettingsVersion &&
                    loaded.crc == settingsCrc(loaded);
    if (!ok) {
        defaults(loaded);
        Serial.println("[APEX] impostazioni di fabbrica");
    }
    if (sanitize(loaded)) {
        loaded.crc = settingsCrc(loaded);
    }
    portENTER_CRITICAL(&gCfgMux);
    gCfg = loaded;
    portEXIT_CRITICAL(&gCfgMux);
    if (!ok) {
        gPrefs.putBytes("cfg", &loaded, sizeof(loaded));
    }
}

void storeSaveLater() {
    gDirtySince = millis();
    gDirty = true;
}

void storeTick() {
    if (gDirty && millis() - gDirtySince > 1500) {
        gDirty = false;
        const Settings copy = cfgGet();
        gPrefs.putBytes("cfg", &copy, sizeof(copy));
    }
}

void storeFactoryReset() {
    Settings s;
    defaults(s);
    const Settings old = cfgGet();
    // mantiene abbinamento e calibrazioni di touch e comandi
    s.bound = old.bound;
    memcpy(s.rxMac, old.rxMac, 6);
    s.touchValid = old.touchValid;
    memcpy(s.touchCal, old.touchCal, sizeof(s.touchCal));
    s.stLeft = old.stLeft;
    s.stCenter = old.stCenter;
    s.stRight = old.stRight;
    s.thBrake = old.thBrake;
    s.thRest = old.thRest;
    s.thFull = old.thFull;
    s.crc = settingsCrc(s);
    portENTER_CRITICAL(&gCfgMux);
    gCfg = s;
    portEXIT_CRITICAL(&gCfgMux);
    storeSaveLater();
}

}  // namespace app

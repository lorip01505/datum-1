// APEX | Radio (trasmettitore): avvio e ciclo dell'interfaccia.
//  core 0: controllo a 50 Hz (control.cpp) + Wi-Fi/ESP-NOW
//  core 1: LVGL, touch, salvataggio impostazioni, log seriale
#include <Arduino.h>
#include <lvgl.h>

#include "app.h"

namespace app {
namespace {
bool gLog = false;
}
void serialLog(bool on) {
    gLog = on;
    if (on) {
        Serial.println("t_ms,raw_st,raw_th,st_in,th_in,st_us,th_us,armed,lq,rssi_rx,pack_mv,radio_mv");
    }
}
bool serialLogOn() {
    return gLog;
}
}  // namespace app

void setup() {
    Serial.begin(115200);
    Serial.printf("\n[APEX] radio firmware %s\n", app::kFirmware);
    app::storeBegin();
    app::displayBegin();
    app::linkBegin();
    app::controlBegin();
    app::uiBegin();
}

void loop() {
    lv_timer_handler();
    app::storeTick();

    static uint32_t lastLog = 0;
    if (app::serialLogOn() && millis() - lastLog >= 100) {
        lastLog = millis();
        const app::Live l = app::live();
        const app::LinkStats ls = app::linkStats();
        Serial.printf("%lu,%u,%u,%.3f,%.3f,%u,%u,%d,%u,%d,%u,%u\n", (unsigned long)millis(), l.rawSteer, l.rawThrottle,
                      l.steerIn, l.throttleIn, l.steerUs, l.throttleUs, l.armed ? 1 : 0, ls.lq, ls.rssiRx, ls.packMv,
                      l.radioMv);
    }
    delay(4);
}

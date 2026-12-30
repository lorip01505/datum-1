// APEX | Simulatore PC: esegue la vera interfaccia LVGL con dati finti e salva le schermate.
// Uso: sim.exe <cartella_uscita>
#include <lvgl.h>

#include <string>

#include "../../src/radio/app.h"
#include "../../src/radio/ui.h"

// ---------- orologio simulato ----------
static uint32_t gNowMs = 0;
uint32_t millis() { return gNowMs; }
uint32_t micros() { return gNowMs * 1000; }
void delay(uint32_t ms) { gNowMs += ms; }
EspClass ESP;
SerialClass Serial;

// ---------- stato finto della radio ----------
namespace app {
portMUX_TYPE gCfgMux = 0;
Settings gCfg;
static Live gLiveSim;
static LinkStats gLinkSim;
static bool gLogSim = false;

Settings cfgGet() { return gCfg; }
void cfgEdit(void (*fn)(Settings &, int32_t), int32_t arg) { fn(gCfg, arg); }
void storeBegin() {}
void storeSaveLater() {}
void storeTick() {}
void storeFactoryReset() { defaults(gCfg); }
void linkBegin() {}
void linkSendControl(ControlPacket &) {}
void linkTick(uint32_t) {}
LinkStats linkStats() { return gLinkSim; }
void linkResetStats() {}
void linkStartBind() {}
BindState linkBindState() { return BindState::Searching; }
void linkCancelBind() {}
void controlBegin() {}
Live live() { return gLiveSim; }
const char *requestArm(bool on) {
    gLiveSim.armed = on;
    return nullptr;
}
void setMenuLock(bool locked) {
    gLiveSim.menuLock = locked;
    if (locked) gLiveSim.armed = false;
}
void setEscCalibration(EscCal c) { gLiveSim.escCal = c; }
void displayBegin() {}
void displayCalibrateTouch() {}
void displayBacklight(uint8_t) {}
uint32_t displayFps() { return 27; }
void serialLog(bool on) { gLogSim = on; }
bool serialLogOn() { return gLogSim; }
}  // namespace app

// ---------- display in memoria ----------
static lv_color_t gFrame[320 * 480];
static lv_color_t gBuf[320 * 40];
static lv_disp_draw_buf_t gDrawBuf;
static lv_disp_drv_t gDrv;

static void flush(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px) {
    for (int y = a->y1; y <= a->y2; ++y) {
        for (int x = a->x1; x <= a->x2; ++x) {
            gFrame[y * 320 + x] = *px++;
        }
    }
    lv_disp_flush_ready(drv);
}

static void run(int ms) {
    for (int t = 0; t < ms; t += 5) {
        gNowMs += 5;
        lv_timer_handler();
    }
}

static void save(const std::string &dir, const char *name) {
    run(300);
    lv_obj_invalidate(lv_scr_act());
    run(100);
    const std::string path = dir + "/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb");
    fprintf(f, "P6\n320 480\n255\n");
    for (int i = 0; i < 320 * 480; ++i) {
        const uint16_t c = gFrame[i].full;
        const uint8_t r = ((c >> 11) & 0x1F) * 255 / 31, g = ((c >> 5) & 0x3F) * 255 / 63, b = (c & 0x1F) * 255 / 31;
        fputc(r, f);
        fputc(g, f);
        fputc(b, f);
    }
    fclose(f);
    printf("salvata %s\n", path.c_str());
}

int main(int argc, char **argv) {
    const std::string dir = argc > 1 ? argv[1] : ".";
    apex::defaults(app::gCfg);
    app::gCfg.stTrim = 2;
    app::gCfg.bound = 1;

    // dati d'esempio come nel mockup
    app::gLinkSim.bound = true;
    app::gLinkSim.telemetryFresh = true;
    app::gLinkSim.telemetryAgeMs = 12;
    app::gLinkSim.lq = 96;
    app::gLinkSim.rssiRx = -58;
    app::gLinkSim.rttMs = 4.2f;
    app::gLinkSim.maxGapMs = 140;
    app::gLinkSim.packMv = 7860;
    app::gLiveSim.armed = true;
    app::gLiveSim.gasPct = 62;
    app::gLiveSim.brakePct = 0;
    app::gLiveSim.steerIn = -0.18f;
    app::gLiveSim.steerPct = -10;
    app::gLiveSim.throttleIn = 0.62f;
    app::gLiveSim.rawSteer = 1712;
    app::gLiveSim.rawThrottle = 2964;
    app::gLiveSim.steerUs = apex::steer(app::gCfg, app::gLiveSim.steerIn).us;
    app::gLiveSim.throttleUs = 1810;
    app::gLiveSim.radioMv = 3950;
    app::gLiveSim.loopHz = 50;
    app::gLiveSim.loopLoadPct = 6;
    app::gLiveSim.uptimeS = 18 * 60 + 42;

    lv_init();
    lv_disp_draw_buf_init(&gDrawBuf, gBuf, nullptr, 320 * 40);
    lv_disp_drv_init(&gDrv);
    gDrv.hor_res = 320;
    gDrv.ver_res = 480;
    gDrv.flush_cb = flush;
    gDrv.draw_buf = &gDrawBuf;
    lv_disp_drv_register(&gDrv);

    app::uiBegin();
    save(dir, "01_guida");
    app::gLiveSim.armed = false;
    app::gLiveSim.gasPct = 0;
    app::gLiveSim.brakePct = 45;
    app::gLiveSim.steerPct = 64;
    app::gLinkSim.packMv = 6900;
    save(dir, "02_guida_freno");
    app::gLiveSim.armed = true;
    app::gLiveSim.gasPct = 62;
    app::gLiveSim.brakePct = 0;
    app::gLiveSim.steerPct = -10;
    app::gLinkSim.packMv = 7860;
    ui::showMenu();
    save(dir, "03_menu");
    ui::showPage(0);
    save(dir, "04_sterzo");
    ui::showPage(1);
    save(dir, "05_gas");
    ui::showPage(3);
    save(dir, "06_sicurezza");
    ui::showPage(4);
    save(dir, "07_radio");
    for (int i = 0; i < 40; ++i) {
        app::gLinkSim.lq = 92 + (i * 7) % 9;
        app::gLinkSim.rssiRx = -56 - (i * 5) % 7;
        run(500);
    }
    ui::showTelemetry();
    for (int i = 0; i < 40; ++i) {
        app::gLinkSim.lq = (i == 18 || i == 19) ? 78 : 92 + (i * 7) % 9;
        app::gLinkSim.rssiRx = (i == 18 || i == 19) ? -71 : -56 - (i * 5) % 7;
        run(500);
    }
    save(dir, "08_telemetria");
    ui::showStickCal();
    save(dir, "09_calibra");
    ui::showEscCal();
    save(dir, "10_esc");
    ui::showBind();
    save(dir, "11_abbina");
    return 0;
}

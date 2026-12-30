// APEX | Radio: display MSP3520 (ILI9488 SPI) e touch XPT2046 con LovyanGFX, collegati a LVGL.
// Pin come nello schema APEX-Radio: SCK 18, MOSI 23, MISO 19 (solo touch), CS 17, DC 16, RST 4,
// LED 25 (PWM), touch CS 22, IRQ 39. Il MISO del display NON e' collegato (pannello non leggibile).
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lvgl.h>

#include "app.h"

namespace app {

namespace {

class Panel : public lgfx::LGFX_Device {
    lgfx::Panel_ILI9488 panel_;
    lgfx::Bus_SPI bus_;
    lgfx::Light_PWM light_;
    lgfx::Touch_XPT2046 touch_;

public:
    Panel() {
        {
            auto cfg = bus_.config();
            cfg.spi_host = VSPI_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 40000000;
            cfg.freq_read = 16000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = 18;
            cfg.pin_mosi = 23;
            cfg.pin_miso = 19;
            cfg.pin_dc = 16;
            bus_.config(cfg);
            panel_.setBus(&bus_);
        }
        {
            auto cfg = panel_.config();
            cfg.pin_cs = 17;
            cfg.pin_rst = 4;
            cfg.pin_busy = -1;
            cfg.panel_width = 320;
            cfg.panel_height = 480;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.readable = false;
            cfg.invert = false;
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = true;
            panel_.config(cfg);
        }
        {
            auto cfg = light_.config();
            cfg.pin_bl = 25;
            cfg.invert = false;
            cfg.freq = 12000;
            cfg.pwm_channel = 7;
            light_.config(cfg);
            panel_.setLight(&light_);
        }
        {
            auto cfg = touch_.config();
            cfg.x_min = 300;
            cfg.x_max = 3900;
            cfg.y_min = 200;
            cfg.y_max = 3900;
            cfg.pin_int = 39;
            cfg.bus_shared = true;
            cfg.offset_rotation = 0;
            cfg.spi_host = VSPI_HOST;
            cfg.freq = 2500000;
            cfg.pin_sclk = 18;
            cfg.pin_mosi = 23;
            cfg.pin_miso = 19;
            cfg.pin_cs = 22;
            touch_.config(cfg);
            panel_.setTouch(&touch_);
        }
        setPanel(&panel_);
    }
};

Panel gTft;
constexpr uint16_t kW = 320;
constexpr uint16_t kH = 480;
constexpr uint32_t kBufLines = 40;
lv_color_t *gBuf = nullptr;  // allocato in heap DMA all'avvio
lv_disp_draw_buf_t gDrawBuf;
lv_disp_drv_t gDispDrv;
lv_indev_drv_t gIndevDrv;
volatile uint32_t gFlushes = 0;
uint32_t gFps = 0;
uint32_t gFpsWindow = 0;
uint32_t gFramesInWindow = 0;

void flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *pixels) {
    const uint32_t w = area->x2 - area->x1 + 1;
    const uint32_t h = area->y2 - area->y1 + 1;
    gTft.startWrite();
    gTft.setAddrWindow(area->x1, area->y1, w, h);
    gTft.writePixels(reinterpret_cast<lgfx::rgb565_t *>(&pixels->full), w * h);
    gTft.endWrite();
    if (lv_disp_flush_is_last(drv)) {
        ++gFramesInWindow;
    }
    lv_disp_flush_ready(drv);
}

void readTouch(lv_indev_drv_t *, lv_indev_data_t *data) {
    uint16_t x, y;
    if (gTft.getTouch(&x, &y)) {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

}  // namespace

void displayBegin() {
    gTft.init();
    gTft.setRotation(0);  // verticale 320x480, connettore del modulo in alto
    gTft.fillScreen(TFT_BLACK);
    const Settings s = cfgGet();
    displayBacklight(s.backlight);
    if (s.touchValid) {
        uint16_t cal[8];
        memcpy(cal, s.touchCal, sizeof(cal));
        gTft.setTouchCalibrate(cal);
    }

    lv_init();
    gBuf = static_cast<lv_color_t *>(heap_caps_malloc(kW * kBufLines * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_8BIT));
    lv_disp_draw_buf_init(&gDrawBuf, gBuf, nullptr, kW * kBufLines);
    lv_disp_drv_init(&gDispDrv);
    gDispDrv.hor_res = kW;
    gDispDrv.ver_res = kH;
    gDispDrv.flush_cb = flush;
    gDispDrv.draw_buf = &gDrawBuf;
    lv_disp_drv_register(&gDispDrv);

    lv_indev_drv_init(&gIndevDrv);
    gIndevDrv.type = LV_INDEV_TYPE_POINTER;
    gIndevDrv.read_cb = readTouch;
    lv_indev_drv_register(&gIndevDrv);

    if (!s.touchValid) {
        displayCalibrateTouch();
    }
}

void displayCalibrateTouch() {
    uint16_t cal[8];
    gTft.fillScreen(TFT_BLACK);
    gTft.setTextColor(TFT_ORANGE);
    gTft.setTextDatum(textdatum_t::middle_center);
    gTft.setTextSize(2);
    gTft.drawString("TOCCA LE FRECCE", kW / 2, kH / 2 - 14);
    gTft.drawString("NEGLI ANGOLI", kW / 2, kH / 2 + 14);
    gTft.calibrateTouch(cal, TFT_ORANGE, TFT_BLACK, 24);
    gTft.setTouchCalibrate(cal);
    cfgApply([&](Settings &s) {
        memcpy(s.touchCal, cal, sizeof(cal));
        s.touchValid = 1;
    });
    gTft.fillScreen(TFT_BLACK);
    if (lv_scr_act()) {
        lv_obj_invalidate(lv_scr_act());
    }
}

void displayBacklight(uint8_t percent) {
    percent = constrain(percent, 5, 100);
    gTft.setBrightness(uint8_t(percent * 255 / 100));
}

uint32_t displayFps() {
    const uint32_t now = millis();
    if (now - gFpsWindow >= 1000) {
        gFps = gFramesInWindow * 1000 / max<uint32_t>(1, now - gFpsWindow);
        gFramesInWindow = 0;
        gFpsWindow = now;
    }
    return gFps;
}

}  // namespace app

// APEX | Radio: interfaccia STRIKE (LVGL 8.3) - elementi condivisi tra le schermate.
#pragma once
#include <lvgl.h>

#include "app.h"

LV_FONT_DECLARE(apex_i16);
LV_FONT_DECLARE(apex_i22);
LV_FONT_DECLARE(apex_i30);
LV_FONT_DECLARE(apex_s12);
LV_FONT_DECLARE(apex_s14);
LV_FONT_DECLARE(apex_big);

namespace ui {

// palette STRIKE
constexpr uint32_t kOrange = 0xFF6A00;
constexpr uint32_t kAmber = 0xFFA31A;
constexpr uint32_t kRed = 0xFF2B1C;
constexpr uint32_t kWhite = 0xF4F4F2;
constexpr uint32_t kGrey = 0x8B9099;
constexpr uint32_t kDarkGrey = 0x2C2F35;
constexpr uint32_t kGreen = 0x3BE07C;
constexpr uint32_t kBlue = 0x2EA6FF;
constexpr uint32_t kCyan = 0x38C8FF;
constexpr uint32_t kCard = 0x0E0F12;
constexpr uint32_t kLine = 0x3C3F46;
constexpr uint32_t kInk = 0x0A0A0C;

inline lv_color_t col(uint32_t hex) {
    return lv_color_hex(hex);
}

// ---------- forme disegnate ----------
enum class Shape : uint8_t { Para, CutCard, Rect };
struct ShapeStyle {
    Shape shape = Shape::Para;
    uint32_t fill = kCard;
    lv_opa_t fillOpa = LV_OPA_COVER;
    uint32_t border = kLine;
    uint8_t borderW = 1;  // 0 = senza bordo
    uint8_t skew = 7;     // spostamento orizzontale del parallelogramma
    uint8_t cut = 9;      // angoli tagliati della scheda
    uint32_t accent = kOrange;
    uint8_t accentLen = 0;
};
lv_obj_t *shape(lv_obj_t *parent, int x, int y, int w, int h, const ShapeStyle &st);
ShapeStyle *shapeStyle(lv_obj_t *o);  // per cambiare colori; poi lv_obj_invalidate

lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *text, int letterSpace = 0);
lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, const char *text, bool active, lv_event_cb_t cb,
                 void *user = nullptr, uint32_t activeColor = kOrange, const lv_font_t *font = &apex_i16);
void buttonSetActive(lv_obj_t *btn, bool active, uint32_t activeColor = kOrange);

// icone (disegnate al volo, colore e livello modificabili)
enum class Icon : uint8_t { Car, Battery, Wheel, Gauge, Modes, Shield, Radio, Chart, Lock, Bars, Back, Next };
lv_obj_t *icon(lv_obj_t *parent, Icon kind, int x, int y, int w, int h, uint32_t color);
void iconSet(lv_obj_t *o, uint32_t color, int level);  // level: % batteria o tacche segnale (0..4)

// ---------- schermate ----------
lv_obj_t *newScreen();
struct TopBar {
    lv_obj_t *bars;
    lv_obj_t *linkPct;
    lv_obj_t *battery;
    lv_obj_t *title;
};
TopBar topBar(lv_obj_t *scr, const char *title, lv_event_cb_t onBack);  // title nullptr = logo APEX
void topBarUpdate(const TopBar &tb);
void toast(const char *text, uint32_t color = kAmber);

void go(lv_obj_t *scr);  // carica la schermata; quella precedente viene eliminata (tranne la principale)
void showMain();
void showMenu();
void showPage(int page);  // 0 sterzo, 1 gas, 2 modalita', 3 sicurezza, 4 radio
void showTelemetry();
void showStickCal();
void showBind();
void showEscCal();

lv_obj_t *mainScreen();
void mainUpdate();

// utilita'
int clampi(int v, int lo, int hi);
const char *modeName(uint8_t mode);

}  // namespace ui

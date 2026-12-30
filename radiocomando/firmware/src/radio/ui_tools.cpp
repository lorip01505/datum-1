// APEX | Radio: telemetria e procedure guidate (calibrazione comandi, abbinamento, taratura ESC).
#include <math.h>

#include "ui.h"

namespace app {
void uiBegin() {
    ui::showMain();
}
}  // namespace app

namespace ui {

namespace {

using apex::Settings;

lv_obj_t *card(lv_obj_t *scr, int x, int y, int w, int h, const char *title, uint32_t accent) {
    ShapeStyle st;
    st.shape = Shape::CutCard;
    st.fill = 0x0E0F12;
    st.fillOpa = LV_OPA_90;
    st.border = kLine;
    st.accent = accent;
    st.accentLen = 34;
    lv_obj_t *c = shape(scr, x, y, w, h, st);
    lv_obj_t *t = label(c, &apex_s14, kGrey, title, 1);
    lv_obj_set_pos(t, 10, 4);
    return c;
}

lv_obj_t *stat(lv_obj_t *parent, int x, int y, const char *title, uint32_t color, lv_obj_t **value) {
    lv_obj_t *t = label(parent, &apex_s12, 0x787C84, title, 1);
    lv_obj_set_pos(t, x, y);
    *value = label(parent, &apex_i16, color, "--", 0);
    lv_obj_set_pos(*value, x, y + 13);
    return t;
}

void setText(lv_obj_t *l, const char *fmt, ...) {
    char buf[40];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (strcmp(lv_label_get_text(l), buf) != 0) {
        lv_label_set_text(l, buf);
    }
}

// ---------- barra ADC con tacche di calibrazione ----------
struct AdcBar {
    uint16_t raw = 0, lo = 0, mid = 0, hi = 0;
    uint32_t color = kAmber;
};

void drawAdc(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    const AdcBar *d = static_cast<AdcBar *>(lv_obj_get_user_data(o));
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const int w = lv_area_get_width(&a);
    auto xOf = [&](uint16_t v) { return a.x1 + int(int32_t(v) * (w - 1) / 4095); };
    lv_draw_rect_dsc_t r;
    lv_draw_rect_dsc_init(&r);
    r.bg_color = lv_color_hex(0x22242A);
    r.radius = 2;
    lv_area_t bg = {a.x1, lv_coord_t(a.y1 + 3), a.x2, lv_coord_t(a.y2 - 3)};
    lv_draw_rect(ctx, &r, &bg);
    const int xm = xOf(d->mid), xr = xOf(d->raw);
    lv_area_t fill = {lv_coord_t(min(xm, xr)), lv_coord_t(a.y1 + 4), lv_coord_t(max(xm, xr)), lv_coord_t(a.y2 - 4)};
    r.bg_color = col(d->color);
    lv_draw_rect(ctx, &r, &fill);
    lv_draw_line_dsc_t ln;
    lv_draw_line_dsc_init(&ln);
    ln.width = 1;
    ln.color = lv_color_hex(0x9A9EA6);
    for (uint16_t v : {d->lo, d->hi}) {
        lv_point_t p1 = {lv_coord_t(xOf(v)), a.y1}, p2 = {lv_coord_t(xOf(v)), a.y2};
        lv_draw_line(ctx, &ln, &p1, &p2);
    }
    ln.color = col(kWhite);
    ln.width = 2;
    lv_point_t c1 = {lv_coord_t(xm), a.y1}, c2 = {lv_coord_t(xm), a.y2};
    lv_draw_line(ctx, &ln, &c1, &c2);
}

void freeData(lv_event_t *e) {
    lv_mem_free(lv_obj_get_user_data(lv_event_get_target(e)));
}

lv_obj_t *adcBar(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    AdcBar *d = static_cast<AdcBar *>(lv_mem_alloc(sizeof(AdcBar)));
    *d = AdcBar{};
    d->color = color;
    lv_obj_set_user_data(o, d);
    lv_obj_add_event_cb(o, drawAdc, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(o, freeData, LV_EVENT_DELETE, nullptr);
    return o;
}

void adcBarSet(lv_obj_t *o, uint16_t raw, uint16_t lo, uint16_t mid, uint16_t hi) {
    AdcBar *d = static_cast<AdcBar *>(lv_obj_get_user_data(o));
    if (abs(int(d->raw) - int(raw)) > 4 || d->lo != lo || d->mid != mid || d->hi != hi) {
        d->raw = raw;
        d->lo = lo;
        d->mid = mid;
        d->hi = hi;
        lv_obj_invalidate(o);
    }
}

// ---------- telemetria ----------
struct TelUi {
    lv_obj_t *scr = nullptr;
    TopBar top{};
    lv_timer_t *timer = nullptr;
    lv_obj_t *lq, *chart;
    lv_chart_series_t *serLq, *serRssi;
    lv_obj_t *rssi, *lost, *rtt, *gap;
    lv_obj_t *barSteer, *barThr, *adcSteer, *adcThr, *calSteer, *calThr, *usSteer, *usThr;
    lv_obj_t *pack, *cell, *age, *fs;
    lv_obj_t *cpu, *ram, *loop, *fps, *up, *bat;
    lv_obj_t *logBtn;
    uint32_t ticks = 0;
} t;

void telBack(lv_event_t *) {
    showMenu();
}

void telReset(lv_event_t *) {
    app::linkResetStats();
    toast("Statistiche azzerate", kGreen);
}

void telLog(lv_event_t *) {
    app::serialLog(!app::serialLogOn());
    buttonSetActive(t.logBtn, app::serialLogOn(), kCyan);
}

void telDelete(lv_event_t *e) {
    if (lv_event_get_target(e) != t.scr) {
        return;
    }
    if (t.timer) {
        lv_timer_del(t.timer);
        t.timer = nullptr;
    }
    t.scr = nullptr;
}

void telTimer(lv_timer_t *) {
    if (lv_scr_act() != t.scr) {
        return;
    }
    const app::LinkStats ls = app::linkStats();
    const app::Live l = app::live();
    const Settings s = app::cfgGet();
    topBarUpdate(t.top);
    setText(t.lq, ls.telemetryFresh ? "LQ %d%%" : "LQ --", ls.lq);
    if (++t.ticks % 2 == 0) {
        lv_chart_set_next_value(t.chart, t.serLq, ls.telemetryFresh ? ls.lq : 0);
        lv_chart_set_next_value(t.chart, t.serRssi, ls.telemetryFresh ? ls.rssiRx : -100);
    }
    if (ls.telemetryFresh) {
        setText(t.rssi, "%d dBm", ls.rssiRx);
        setText(t.lost, "%d%%", 100 - ls.lq);
        setText(t.rtt, "%.1f ms", ls.rttMs);
    } else {
        setText(t.rssi, "--");
        setText(t.lost, "--");
        setText(t.rtt, "--");
    }
    setText(t.gap, "%u ms", unsigned(ls.maxGapMs));

    adcBarSet(t.barSteer, l.rawSteer, s.stLeft, s.stCenter, s.stRight);
    adcBarSet(t.barThr, l.rawThrottle, s.thBrake, s.thRest, s.thFull);
    setText(t.adcSteer, "ADC %u", l.rawSteer);
    setText(t.adcThr, "ADC %u", l.rawThrottle);
    setText(t.calSteer, "cal %u/%u/%u", s.stLeft, s.stCenter, s.stRight);
    setText(t.calThr, "cal %u/%u/%u", s.thBrake, s.thRest, s.thFull);
    setText(t.usSteer, "%u us", l.steerUs);
    setText(t.usThr, "%u us", l.throttleUs);

    if (ls.telemetryFresh) {
        setText(t.pack, "%.2f V", ls.packMv / 1000.0f);
        setText(t.cell, "%.2f V", ls.packMv / 2000.0f);
        setText(t.age, "%u ms", unsigned(ls.telemetryAgeMs));
    } else {
        setText(t.pack, "--");
        setText(t.cell, "--");
        setText(t.age, ls.telemetryAgeMs == 0xFFFFFFFF ? "mai" : "%u s", unsigned(ls.telemetryAgeMs / 1000));
    }
    setText(t.fs, "%u", ls.failsafeCount);

    setText(t.cpu, "%u%%", l.loopLoadPct);
    setText(t.ram, "%u kB", unsigned(ESP.getFreeHeap() / 1024));
    setText(t.loop, "%.0f Hz", l.loopHz);
    setText(t.fps, "%u fps", unsigned(app::displayFps()));
    setText(t.up, "%02u:%02u", unsigned(l.uptimeS / 60), unsigned(l.uptimeS % 60));
    setText(t.bat, "%.2f V", l.radioMv / 1000.0f);
}

// ---------- calibrazione comandi ----------
struct CalUi {
    lv_obj_t *scr = nullptr;
    TopBar top{};
    lv_obj_t *stepTitle, *stepText, *rawSteer, *rawThr, *btn, *btnLabel;
    lv_timer_t *timer = nullptr;
    int step = 0;
    uint16_t center = 0, rest = 0, left = 0, right = 0, full = 0, brake = 0;
} c;

const char *kCalTitles[] = {"1 / 5  RIPOSO", "2 / 5  SINISTRA", "3 / 5  DESTRA", "4 / 5  GAS", "5 / 5  FRENO", "FATTO"};
const char *kCalTexts[] = {
    "Lascia volantino e grilletto liberi, a riposo, poi premi REGISTRA.",
    "Gira il volantino tutto a SINISTRA, tienilo e premi REGISTRA.",
    "Gira il volantino tutto a DESTRA, tienilo e premi REGISTRA.",
    "Tira il grilletto fino in fondo (GAS), tienilo e premi REGISTRA.",
    "Spingi il grilletto fino in fondo (FRENO), tienilo e premi REGISTRA.",
    "Calibrazione salvata. Controlla le barre nella pagina TELEMETRIA.",
};

void calShow() {
    lv_label_set_text(c.stepTitle, kCalTitles[c.step]);
    lv_label_set_text(c.stepText, kCalTexts[c.step]);
    lv_label_set_text(c.btnLabel, c.step < 5 ? "REGISTRA" : "FINE");
    lv_obj_center(c.btnLabel);
}

void calRecord(lv_event_t *) {
    if (c.step >= 5) {
        showPage(4);
        return;
    }
    // media di 10 letture del valore filtrato
    uint32_t ss = 0, st = 0;
    for (int i = 0; i < 10; ++i) {
        const app::Live l = app::live();
        ss += l.rawSteer;
        st += l.rawThrottle;
        delay(22);
    }
    const uint16_t vs = ss / 10, vt = st / 10;
    switch (c.step) {
        case 0:
            c.center = vs;
            c.rest = vt;
            break;
        case 1:
            c.left = vs;
            break;
        case 2:
            c.right = vs;
            break;
        case 3:
            c.full = vt;
            break;
        case 4:
            c.brake = vt;
            break;
    }
    if (c.step == 4) {
        const bool okSteer = abs(int(c.left) - int(c.center)) >= 200 && abs(int(c.right) - int(c.center)) >= 200 &&
                             (int(c.left) - int(c.center)) * (int(c.right) - int(c.center)) < 0;
        const bool okThr = abs(int(c.full) - int(c.rest)) >= 150 && abs(int(c.brake) - int(c.rest)) >= 150 &&
                           (int(c.full) - int(c.rest)) * (int(c.brake) - int(c.rest)) < 0;
        if (!okSteer || !okThr) {
            toast(okSteer ? "Corsa del grilletto troppo corta: ripeti" : "Corsa del volantino troppo corta: ripeti", kRed);
            c.step = 0;
            calShow();
            return;
        }
        static CalUi copy;
        copy = c;
        app::cfgApply([](Settings &s) {
            s.stCenter = copy.center;
            s.stLeft = copy.left;
            s.stRight = copy.right;
            s.thRest = copy.rest;
            s.thFull = copy.full;
            s.thBrake = copy.brake;
        });
        toast("Calibrazione salvata", kGreen);
    }
    ++c.step;
    calShow();
}

void calTimer(lv_timer_t *) {
    if (lv_scr_act() != c.scr) {
        return;
    }
    topBarUpdate(c.top);
    const app::Live l = app::live();
    setText(c.rawSteer, "%u", l.rawSteer);
    setText(c.rawThr, "%u", l.rawThrottle);
}

void calDelete(lv_event_t *e) {
    if (lv_event_get_target(e) != c.scr) {
        return;
    }
    if (c.timer) {
        lv_timer_del(c.timer);
        c.timer = nullptr;
    }
    c.scr = nullptr;
}

void toRadioPage(lv_event_t *) {
    showPage(4);
}

// ---------- abbinamento ----------
struct BindUi {
    lv_obj_t *scr = nullptr;
    TopBar top{};
    lv_obj_t *status, *btn;
    lv_timer_t *timer = nullptr;
    uint32_t start = 0;
} b;

void bindStart(lv_event_t *) {
    app::linkStartBind();
    b.start = millis();
}

void bindBack(lv_event_t *) {
    app::linkCancelBind();
    showPage(4);
}

void bindTimer(lv_timer_t *) {
    if (lv_scr_act() != b.scr) {
        return;
    }
    topBarUpdate(b.top);
    const int32_t left = 20 - int32_t((millis() - b.start) / 1000);
    switch (app::linkBindState()) {
        case app::BindState::Idle:
            setText(b.status, "Pronta: premi AVVIA");
            lv_obj_set_style_text_color(b.status, col(kGrey), 0);
            break;
        case app::BindState::Searching:
            setText(b.status, "Ricerca... accendi l'auto (%ds)", int(left < 0 ? 0 : left));
            lv_obj_set_style_text_color(b.status, col(kAmber), 0);
            break;
        case app::BindState::Done:
            setText(b.status, "ABBINATA");
            lv_obj_set_style_text_color(b.status, col(kGreen), 0);
            break;
        case app::BindState::Timeout:
            setText(b.status, "Nessuna risposta: riprova");
            lv_obj_set_style_text_color(b.status, col(kRed), 0);
            break;
    }
}

void bindDelete(lv_event_t *e) {
    if (lv_event_get_target(e) != b.scr) {
        return;
    }
    if (b.timer) {
        lv_timer_del(b.timer);
        b.timer = nullptr;
    }
    b.scr = nullptr;
}

// ---------- taratura ESC ----------
struct EscUi {
    lv_obj_t *scr = nullptr;
    TopBar top{};
    lv_obj_t *btn[3];
    lv_obj_t *out, *warn;
    lv_timer_t *timer = nullptr;
} esc;

void escSet(app::EscCal v) {
    app::setEscCalibration(v);
    for (int i = 0; i < 3; ++i) {
        buttonSetActive(esc.btn[i], int(v) == i + 1, i == 0 ? kGreen : (i == 1 ? kOrange : kBlue));
    }
}

void escNeutral(lv_event_t *) {
    escSet(app::EscCal::Neutral);
}

void escFull(lv_event_t *e) {
    if (lv_event_get_code(e) == LV_EVENT_LONG_PRESSED) {
        escSet(app::EscCal::Full);
    } else if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        toast("Tieni premuto per inviare GAS MAX", kAmber);
    }
}

void escBrake(lv_event_t *e) {
    if (lv_event_get_code(e) == LV_EVENT_LONG_PRESSED) {
        escSet(app::EscCal::Brake);
    } else if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        toast("Tieni premuto per inviare FRENO MAX", kAmber);
    }
}

void escDone(lv_event_t *) {
    app::setEscCalibration(app::EscCal::Off);
    showPage(4);
}

void escTimer(lv_timer_t *) {
    if (lv_scr_act() != esc.scr) {
        return;
    }
    const app::Live l = app::live();
    const app::LinkStats ls = app::linkStats();
    topBarUpdate(esc.top);
    setText(esc.out, "ESC %u us", l.throttleUs);
    lv_obj_add_flag(esc.warn, LV_OBJ_FLAG_HIDDEN);
    if (!ls.telemetryFresh) {
        lv_obj_clear_flag(esc.warn, LV_OBJ_FLAG_HIDDEN);
    }
}

void escDelete(lv_event_t *e) {
    if (lv_event_get_target(e) != esc.scr) {
        return;
    }
    app::setEscCalibration(app::EscCal::Off);
    if (esc.timer) {
        lv_timer_del(esc.timer);
        esc.timer = nullptr;
    }
    esc.scr = nullptr;
}

lv_obj_t *textBlock(lv_obj_t *scr, int y, const char *text, uint32_t color = 0xC8CBD2) {
    lv_obj_t *l = label(scr, &apex_s14, color, text, 0);
    lv_obj_set_width(l, 292);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(l, 14, y);
    return l;
}

}  // namespace

void showTelemetry() {
    app::setMenuLock(true);
    if (t.timer) {
        lv_timer_del(t.timer);
        t.timer = nullptr;
    }
    lv_obj_t *scr = newScreen();
    t.scr = scr;
    lv_obj_add_event_cb(scr, telDelete, LV_EVENT_DELETE, nullptr);
    t.top = topBar(scr, "TELEMETRIA", telBack);

    lv_obj_t *link = card(scr, 10, 46, 300, 114, "LINK ESP-NOW · CH 6 · 50 Hz", kCyan);
    t.lq = label(link, &apex_i22, kWhite, "LQ --", 0);
    lv_obj_align(t.lq, LV_ALIGN_TOP_RIGHT, -12, 2);
    t.chart = lv_chart_create(link);
    lv_obj_set_pos(t.chart, 10, 26);
    lv_obj_set_size(t.chart, 280, 44);
    lv_chart_set_type(t.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(t.chart, 60);
    lv_chart_set_div_line_count(t.chart, 3, 5);
    lv_chart_set_range(t.chart, LV_CHART_AXIS_PRIMARY_Y, 60, 100);
    lv_chart_set_range(t.chart, LV_CHART_AXIS_SECONDARY_Y, -95, -30);
    lv_obj_set_style_bg_opa(t.chart, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(t.chart, 0, 0);
    lv_obj_set_style_pad_all(t.chart, 0, 0);
    lv_obj_set_style_line_color(t.chart, lv_color_hex(0x26282E), LV_PART_MAIN);
    lv_obj_set_style_size(t.chart, 0, LV_PART_INDICATOR);
    lv_obj_set_style_line_width(t.chart, 2, LV_PART_ITEMS);
    t.serLq = lv_chart_add_series(t.chart, col(kOrange), LV_CHART_AXIS_PRIMARY_Y);
    t.serRssi = lv_chart_add_series(t.chart, col(kCyan), LV_CHART_AXIS_SECONDARY_Y);
    stat(link, 10, 76, "RSSI", kCyan, &t.rssi);
    stat(link, 82, 76, "PERSI", kWhite, &t.lost);
    stat(link, 154, 76, "RTT", kWhite, &t.rtt);
    stat(link, 226, 76, "BUCO MAX", kWhite, &t.gap);

    lv_obj_t *in = card(scr, 10, 168, 300, 94, "INGRESSI  ›  USCITE", kOrange);
    lv_obj_t *l1 = label(in, &apex_i16, kWhite, "STERZO", 0);
    lv_obj_set_pos(l1, 10, 26);
    t.barSteer = adcBar(in, 64, 28, 148, 12, kAmber);
    t.adcSteer = label(in, &apex_s12, 0xBEC2C9, "", 0);
    lv_obj_set_pos(t.adcSteer, 64, 41);
    t.calSteer = label(in, &apex_s12, 0x6E727A, "", 0);
    lv_obj_set_pos(t.calSteer, 120, 41);
    t.usSteer = label(in, &apex_i16, kCyan, "", 0);
    lv_obj_align(t.usSteer, LV_ALIGN_TOP_RIGHT, -10, 24);
    lv_obj_t *l2 = label(in, &apex_i16, kWhite, "GAS", 0);
    lv_obj_set_pos(l2, 10, 58);
    t.barThr = adcBar(in, 64, 60, 148, 12, kOrange);
    t.adcThr = label(in, &apex_s12, 0xBEC2C9, "", 0);
    lv_obj_set_pos(t.adcThr, 64, 73);
    t.calThr = label(in, &apex_s12, 0x6E727A, "", 0);
    lv_obj_set_pos(t.calThr, 120, 73);
    t.usThr = label(in, &apex_i16, kCyan, "", 0);
    lv_obj_align(t.usThr, LV_ALIGN_TOP_RIGHT, -10, 56);

    lv_obj_t *car = card(scr, 10, 270, 300, 70, "AUTO · RICEVENTE", kGreen);
    icon(car, Icon::Car, 270, 6, 18, 11, 0x787C84);
    stat(car, 10, 28, "PACCO 2S", kGreen, &t.pack);
    stat(car, 82, 28, "MEDIA CELLA", kWhite, &t.cell);
    stat(car, 154, 28, "ULTIMO PK", kWhite, &t.age);
    stat(car, 226, 28, "FAILSAFE", kGreen, &t.fs);

    lv_obj_t *radio = card(scr, 10, 348, 300, 84, "RADIO · ESP32", kOrange);
    lv_obj_t *fw = label(radio, &apex_s12, 0x787C84, "FW " , 0);
    lv_label_set_text_fmt(fw, "FW %s", app::kFirmware);
    lv_obj_align(fw, LV_ALIGN_TOP_RIGHT, -10, 6);
    stat(radio, 10, 22, "CICLO CTRL", kWhite, &t.cpu);
    stat(radio, 106, 22, "RAM LIBERA", kWhite, &t.ram);
    stat(radio, 202, 22, "FREQUENZA", kWhite, &t.loop);
    stat(radio, 10, 50, "DISPLAY", kWhite, &t.fps);
    stat(radio, 106, 50, "ACCESA DA", kWhite, &t.up);
    stat(radio, 202, 50, "BATTERIA", kWhite, &t.bat);

    button(scr, 10, 440, 146, 30, "AZZERA STAT", false, telReset);
    t.logBtn = button(scr, 164, 440, 146, 30, "LOG USB", app::serialLogOn(), telLog, nullptr, kCyan);

    t.timer = lv_timer_create(telTimer, 250, nullptr);
    go(scr);
}

void showStickCal() {
    app::setMenuLock(true);
    if (c.timer) {
        lv_timer_del(c.timer);
        c.timer = nullptr;
    }
    c = CalUi{};
    lv_obj_t *scr = newScreen();
    c.scr = scr;
    lv_obj_add_event_cb(scr, calDelete, LV_EVENT_DELETE, nullptr);
    c.top = topBar(scr, "CALIBRA COMANDI", toRadioPage);

    lv_obj_t *box = card(scr, 10, 52, 300, 150, "PASSO", kOrange);
    c.stepTitle = label(box, &apex_i30, kWhite, "", 1);
    lv_obj_set_pos(c.stepTitle, 12, 24);
    c.stepText = label(box, &apex_s14, 0xC8CBD2, "", 0);
    lv_obj_set_width(c.stepText, 276);
    lv_label_set_long_mode(c.stepText, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(c.stepText, 12, 70);

    lv_obj_t *raw = card(scr, 10, 214, 300, 96, "VALORI GREZZI (ADC 0-4095)", kCyan);
    lv_obj_t *a = label(raw, &apex_s14, kGrey, "VOLANTINO", 1);
    lv_obj_set_pos(a, 14, 30);
    c.rawSteer = label(raw, &apex_i30, kCyan, "--", 0);
    lv_obj_set_pos(c.rawSteer, 14, 48);
    lv_obj_t *bb = label(raw, &apex_s14, kGrey, "GRILLETTO", 1);
    lv_obj_set_pos(bb, 160, 30);
    c.rawThr = label(raw, &apex_i30, kCyan, "--", 0);
    lv_obj_set_pos(c.rawThr, 160, 48);

    textBlock(scr, 322, "Il gas resta bloccato a neutro durante la calibrazione.", kAmber);
    c.btn = button(scr, 60, 414, 200, 52, "REGISTRA", true, calRecord, nullptr, kOrange, &apex_i22);
    c.btnLabel = lv_obj_get_child(c.btn, 0);
    calShow();
    c.timer = lv_timer_create(calTimer, 100, nullptr);
    go(scr);
}

void showBind() {
    app::setMenuLock(true);
    if (b.timer) {
        lv_timer_del(b.timer);
        b.timer = nullptr;
    }
    b = BindUi{};
    lv_obj_t *scr = newScreen();
    b.scr = scr;
    lv_obj_add_event_cb(scr, bindDelete, LV_EVENT_DELETE, nullptr);
    b.top = topBar(scr, "ABBINA RICEVENTE", bindBack);
    lv_obj_t *box = card(scr, 10, 52, 300, 200, "PROCEDURA", kOrange);
    lv_obj_t *txt = label(box, &apex_s14, 0xC8CBD2,
                          "1) Spegni l'auto.\n"
                          "2) Premi AVVIA qui sotto.\n"
                          "3) Accendi l'auto: la ricevente accetta un nuovo abbinamento solo nei primi 10 secondi.\n"
                          "4) Attendi ABBINATA. Il LED della ricevente resta acceso quando riceve.",
                          0);
    lv_obj_set_width(txt, 276);
    lv_label_set_long_mode(txt, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(txt, 12, 28);
    b.status = label(scr, &apex_i22, kGrey, "", 0);
    lv_obj_set_width(b.status, 300);
    lv_obj_set_style_text_align(b.status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(b.status, 10, 280);
    b.btn = button(scr, 60, 414, 200, 52, "AVVIA", true, bindStart, nullptr, kOrange, &apex_i22);
    b.timer = lv_timer_create(bindTimer, 200, nullptr);
    go(scr);
}

void showEscCal() {
    app::setMenuLock(true);
    if (esc.timer) {
        lv_timer_del(esc.timer);
        esc.timer = nullptr;
    }
    esc = EscUi{};
    lv_obj_t *scr = newScreen();
    esc.scr = scr;
    lv_obj_add_event_cb(scr, escDelete, LV_EVENT_DELETE, nullptr);
    esc.top = topBar(scr, "TARATURA ESC", [](lv_event_t *) { escDone(nullptr); });
    lv_obj_t *box = card(scr, 10, 48, 300, 214, "RUOTE SOLLEVATE DA TERRA", kRed);
    lv_obj_t *txt = label(box, &apex_s14, 0xC8CBD2,
                          "1) Auto spenta, ruote sollevate.\n"
                          "2) Tieni premuto SET sull'ESC e accendi l'auto; rilascia quando il LED lampeggia.\n"
                          "3) Premi NEUTRO qui, poi SET sull'ESC.\n"
                          "4) Tieni premuto GAS MAX qui, poi SET sull'ESC.\n"
                          "5) Tieni premuto FRENO MAX qui, poi SET sull'ESC.\n"
                          "6) Premi FINE: il gas torna bloccato.",
                          0);
    lv_obj_set_width(txt, 276);
    lv_label_set_long_mode(txt, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(txt, 12, 26);
    esc.warn = label(scr, &apex_i16, kRed, "NESSUN COLLEGAMENTO CON L'AUTO", 0);
    lv_obj_align(esc.warn, LV_ALIGN_TOP_MID, 0, 272);
    esc.out = label(scr, &apex_i22, kCyan, "ESC 1500 us", 0);
    lv_obj_align(esc.out, LV_ALIGN_TOP_MID, 0, 294);
    esc.btn[0] = button(scr, 10, 334, 96, 40, "NEUTRO", false, escNeutral, nullptr, kGreen);
    esc.btn[1] = button(scr, 112, 334, 96, 40, "GAS MAX", false, nullptr);
    lv_obj_add_event_cb(esc.btn[1], escFull, LV_EVENT_ALL, nullptr);
    esc.btn[2] = button(scr, 214, 334, 96, 40, "FRENO MAX", false, nullptr);
    lv_obj_add_event_cb(esc.btn[2], escBrake, LV_EVENT_ALL, nullptr);
    button(scr, 60, 414, 200, 52, "FINE", true, escDone, nullptr, kOrange, &apex_i22);
    escSet(app::EscCal::Neutral);
    esc.timer = lv_timer_create(escTimer, 150, nullptr);
    go(scr);
}

}  // namespace ui

// APEX | Radio: menu impostazioni e pagine dei parametri.
#include <math.h>

#include "ui.h"

namespace ui {

namespace {

using apex::Settings;

// ---------- formattazione dei valori ----------
void fmtPct(char *b, size_t n, int32_t v) { snprintf(b, n, "%d%%", int(v)); }
void fmtSignedPct(char *b, size_t n, int32_t v) { snprintf(b, n, "%+d%%", int(v)); }
void fmtSigned(char *b, size_t n, int32_t v) { snprintf(b, n, "%+d", int(v)); }
void fmtMs(char *b, size_t n, int32_t v) { snprintf(b, n, v == 0 ? "OFF" : "%d ms", int(v)); }
void fmtVolt(char *b, size_t n, int32_t v) { snprintf(b, n, "%.2f V", v / 1000.0f); }
void fmtOnOff(char *b, size_t n, int32_t v) { snprintf(b, n, v ? "ON" : "OFF"); }
void fmtHold(char *b, size_t n, int32_t v) { snprintf(b, n, v ? "TIENI" : "CENTRO"); }
void fmtGo(char *b, size_t n, int32_t) { snprintf(b, n, ">"); }

enum class Kind : uint8_t { Value, Toggle, Action };

struct Row {
    const char *label;
    const char *hint;
    Kind kind;
    int32_t (*get)(const Settings &);
    void (*set)(Settings &, int32_t);
    int32_t min, max, step;
    void (*fmt)(char *, size_t, int32_t);
    void (*action)();
};

enum class Graph : uint8_t { None, Steer, Throttle };

struct Page {
    const char *title;
    Graph graph;
    const Row *rows;
    int count;
};

#define GETSET(field) [](const Settings &s) -> int32_t { return s.field; }, [](Settings &s, int32_t v) { s.field = v; }

const Row kSteerRows[] = {
    {"EXPO", "Addolcisce la risposta vicino al centro. Negativo: piu' pronto.", Kind::Value, GETSET(stExpo), -100, 100, 5, fmtSignedPct, nullptr},
    {"DUAL RATE", "Corsa totale dello sterzo rispetto al massimo.", Kind::Value, GETSET(stRate), 20, 100, 5, fmtPct, nullptr},
    {"FINE CORSA SX", "Limite a sinistra: regolalo perche' il servo non forzi a fondo corsa.", Kind::Value, GETSET(stEpLeft), 50, 120, 2, fmtPct, nullptr},
    {"FINE CORSA DX", "Limite a destra: regolalo perche' il servo non forzi a fondo corsa.", Kind::Value, GETSET(stEpRight), 50, 120, 2, fmtPct, nullptr},
    {"SUB-TRIM", "Centro delle ruote, passi da 5 us. E' il TRIM della schermata di guida.", Kind::Value, GETSET(stTrim), -20, 20, 1, fmtSigned, nullptr},
    {"INVERSIONE", "Inverte il verso dello sterzo.", Kind::Toggle, GETSET(stReverse), 0, 1, 1, fmtOnOff, nullptr},
};

const Row kThrottleRows[] = {
    {"CURVA GAS", "Positivo: gas piu' dolce ai primi millimetri del grilletto.", Kind::Value, GETSET(thExpo), -100, 100, 5, fmtSignedPct, nullptr},
    {"FORZA FRENO", "Freno massimo con il grilletto tutto in avanti.", Kind::Value, GETSET(brakeRate), 0, 100, 5, fmtPct, nullptr},
    {"FINE CORSA GAS", "Ampiezza del segnale verso l'ESC in accelerazione.", Kind::Value, GETSET(thEpForward), 50, 120, 2, fmtPct, nullptr},
    {"FINE CORSA FRENO", "Ampiezza del segnale verso l'ESC in frenata.", Kind::Value, GETSET(thEpBrake), 50, 120, 2, fmtPct, nullptr},
    {"ZONA MORTA", "Gioco attorno alla posizione di riposo del grilletto.", Kind::Value, GETSET(thDeadband), 0, 10, 1, fmtPct, nullptr},
    {"INVERSIONE", "Inverte gas e freno.", Kind::Toggle, GETSET(thReverse), 0, 1, 1, fmtOnOff, nullptr},
};

const Row kModeRows[] = {
    {"ECO LIMITE", "Gas massimo in ECO.", Kind::Value, GETSET(modes[0].limit), 10, 100, 5, fmtPct, nullptr},
    {"ECO RAMPA", "Tempo minimo da 0 al massimo: evita lo slittamento.", Kind::Value, GETSET(modes[0].rampMs), 0, 1000, 50, fmtMs, nullptr},
    {"SPORT LIMITE", "Gas massimo in SPORT.", Kind::Value, GETSET(modes[1].limit), 10, 100, 5, fmtPct, nullptr},
    {"SPORT RAMPA", "Tempo minimo da 0 al massimo in SPORT.", Kind::Value, GETSET(modes[1].rampMs), 0, 1000, 50, fmtMs, nullptr},
    {"RACE LIMITE", "Gas massimo in RACE.", Kind::Value, GETSET(modes[2].limit), 10, 100, 5, fmtPct, nullptr},
    {"RACE RAMPA", "Tempo minimo da 0 al massimo in RACE (OFF = libero).", Kind::Value, GETSET(modes[2].rampMs), 0, 1000, 50, fmtMs, nullptr},
};

const Row kSafetyRows[] = {
    {"FAILSAFE DOPO", "Tempo senza pacchetti prima che la ricevente metta il gas a riposo.", Kind::Value, GETSET(fsTimeoutMs), 100, 1000, 50, fmtMs, nullptr},
    {"FRENO IN FAILSAFE", "0% = gas a neutro. Con un valore l'auto frena leggermente quando perde il segnale.", Kind::Value, GETSET(fsBrake), 0, 50, 5, fmtPct, nullptr},
    {"STERZO IN FAILSAFE", "TIENI: resta dov'era. CENTRO: ruote dritte.", Kind::Toggle, GETSET(fsSteerHold), 0, 1, 1, fmtHold, nullptr},
    {"ALLARME RADIO", "Sotto questa tensione l'icona della batteria della radio diventa rossa.", Kind::Value, GETSET(radioWarnMv), 3200, 3800, 50, fmtVolt, nullptr},
    {"ALLARME AUTO / CELLA", "Soglia per cella della LiPo 2S dell'auto (letta dalla telemetria).", Kind::Value, GETSET(carCellWarnMv), 3200, 3900, 50, fmtVolt, nullptr},
};

void actStickCal() { showStickCal(); }
void actTouchCal() {
    app::displayCalibrateTouch();
    toast("Touch calibrato", kGreen);
}
void actBind() { showBind(); }
void actEsc() { showEscCal(); }
void actReset() {
    app::storeFactoryReset();
    toast("Impostazioni di fabbrica (abbinamento e calibrazioni tenuti)", kAmber);
}

const Row kRadioRows[] = {
    {"LUMINOSITA'", "Retroilluminazione del display. Meno luce = piu' autonomia.", Kind::Value, GETSET(backlight), 10, 100, 10, fmtPct, nullptr},
    {"CALIBRA COMANDI", "Registra centro e fine corsa di volantino e grilletto.", Kind::Action, nullptr, nullptr, 0, 0, 0, fmtGo, actStickCal},
    {"CALIBRA TOUCH", "Tocca le frecce nei quattro angoli.", Kind::Action, nullptr, nullptr, 0, 0, 0, fmtGo, actTouchCal},
    {"ABBINA RICEVENTE", "Collega questa radio alla ricevente dell'auto.", Kind::Action, nullptr, nullptr, 0, 0, 0, fmtGo, actBind},
    {"TARATURA ESC", "Insegna all'ESC neutro, tutto gas e tutto freno. Ruote sollevate!", Kind::Action, nullptr, nullptr, 0, 0, 0, fmtGo, actEsc},
    {"VALORI DI FABBRICA", "Riporta i parametri ai valori iniziali. Tiene abbinamento e calibrazioni.", Kind::Action, nullptr, nullptr, 0, 0, 0, fmtGo, actReset},
};

#undef GETSET

const Page kPages[] = {
    {"STERZO", Graph::Steer, kSteerRows, 6},
    {"GAS / FRENO", Graph::Throttle, kThrottleRows, 6},
    {"MODALITA'", Graph::None, kModeRows, 6},
    {"SICUREZZA", Graph::None, kSafetyRows, 5},
    {"RADIO", Graph::None, kRadioRows, 6},
};

// ---------- stato della pagina aperta ----------
struct PageUi {
    const Page *page = nullptr;
    int selected = 0;
    lv_obj_t *scr = nullptr;
    lv_obj_t *rows[6] = {};
    lv_obj_t *values[6] = {};
    lv_obj_t *graph = nullptr;
    lv_obj_t *graphIn = nullptr, *graphOut = nullptr, *graphUs = nullptr;
    lv_obj_t *hint = nullptr;
    lv_obj_t *boxTitle = nullptr, *boxValue = nullptr;
    lv_obj_t *minus = nullptr, *plus = nullptr;
    TopBar top{};
    lv_timer_t *timer = nullptr;
    float liveX = 0, liveY = 0;
} p;

void back(lv_event_t *) {
    showMenu();
}

void refreshRow(int i) {
    const Row &r = p.page->rows[i];
    const Settings s = app::cfgGet();
    char buf[20];
    r.fmt(buf, sizeof(buf), r.get ? r.get(s) : 0);
    lv_label_set_text(p.values[i], buf);
    const bool sel = i == p.selected;
    ShapeStyle *st = shapeStyle(p.rows[i]);
    st->fill = sel ? kOrange : 0x0E0F12;
    st->fillOpa = sel ? 40 : LV_OPA_90;
    st->border = sel ? kOrange : 0x32353C;
    st->accentLen = 0;
    lv_obj_set_style_text_color(p.values[i], col(sel ? kAmber : kWhite), 0);
    lv_obj_invalidate(p.rows[i]);
}

void refreshBox() {
    const Row &r = p.page->rows[p.selected];
    lv_label_set_text(p.boxTitle, r.label);
    char buf[20];
    if (r.kind == Kind::Action) {
        snprintf(buf, sizeof(buf), "APRI");
    } else {
        r.fmt(buf, sizeof(buf), r.get(app::cfgGet()));
    }
    lv_label_set_text(p.boxValue, buf);
    lv_label_set_text(p.hint, r.hint);
    const bool editable = r.kind != Kind::Action;
    lv_obj_set_style_opa(p.minus, editable ? LV_OPA_COVER : LV_OPA_30, 0);
    lv_obj_set_style_opa(p.plus, editable ? LV_OPA_COVER : LV_OPA_30, 0);
}

void select(int i) {
    const int old = p.selected;
    p.selected = i;
    refreshRow(old);
    refreshRow(i);
    refreshBox();
}

void change(int dir) {
    const Row &r = p.page->rows[p.selected];
    if (r.kind == Kind::Action) {
        return;
    }
    struct Ctx {
        const Row *row;
        int dir;
    } ctx{&r, dir};
    static Ctx c;
    c = ctx;
    app::cfgApply([](Settings &s) {
        int32_t v = c.row->get(s);
        if (c.row->kind == Kind::Toggle) {
            v = v ? 0 : 1;
        } else {
            v = clampi(v + c.dir * c.row->step, c.row->min, c.row->max);
        }
        c.row->set(s, v);
    });
    if (&r == &kRadioRows[0]) {
        app::displayBacklight(app::cfgGet().backlight);
    }
    refreshRow(p.selected);
    refreshBox();
    if (p.graph) {
        lv_obj_invalidate(p.graph);
    }
}

void onRow(lv_event_t *e) {
    const int i = int(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    const Row &r = p.page->rows[i];
    if (i == p.selected && r.kind == Kind::Toggle) {
        change(1);
        return;
    }
    select(i);
    if (r.kind == Kind::Action) {
        r.action();
    }
}

void onMinus(lv_event_t *e) {
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED || code == LV_EVENT_LONG_PRESSED_REPEAT) {
        change(-1);
    }
}

void onPlus(lv_event_t *e) {
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED || code == LV_EVENT_LONG_PRESSED_REPEAT) {
        change(1);
    }
}

void onBox(lv_event_t *) {
    const Row &r = p.page->rows[p.selected];
    if (r.kind == Kind::Action) {
        r.action();
    } else if (r.kind == Kind::Toggle) {
        change(1);
    }
}

// grafico della curva con punto dal vivo
void drawGraph(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const int x0 = a.x1 + 30, x1 = a.x2 - 14, y0 = a.y1 + 14, y1 = a.y2 - 18;
    const int cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
    const float hx = (x1 - x0) / 2.0f, hy = (y1 - y0) / 2.0f;
    lv_draw_line_dsc_t ln;
    lv_draw_line_dsc_init(&ln);
    ln.width = 1;
    for (int k = -4; k <= 4; ++k) {
        ln.color = lv_color_hex(k == 0 ? 0x464950 : 0x26282E);
        lv_point_t a1 = {lv_coord_t(cx + k * hx / 4), lv_coord_t(y0)}, a2 = {lv_coord_t(cx + k * hx / 4), lv_coord_t(y1)};
        lv_draw_line(ctx, &ln, &a1, &a2);
        lv_point_t b1 = {lv_coord_t(x0), lv_coord_t(cy + k * hy / 4)}, b2 = {lv_coord_t(x1), lv_coord_t(cy + k * hy / 4)};
        lv_draw_line(ctx, &ln, &b1, &b2);
    }
    ln.color = lv_color_hex(0x6E727A);
    ln.dash_width = 3;
    ln.dash_gap = 3;
    lv_point_t d1 = {lv_coord_t(x0), lv_coord_t(y1)}, d2 = {lv_coord_t(x1), lv_coord_t(y0)};
    lv_draw_line(ctx, &ln, &d1, &d2);
    ln.dash_width = 0;
    ln.dash_gap = 0;

    const Settings s = app::cfgGet();
    ln.color = col(kOrange);
    ln.width = 3;
    lv_point_t prev{};
    for (int i = 0; i <= 64; ++i) {
        const float x = -1.0f + i / 32.0f;
        float y;
        if (p.page->graph == Graph::Steer) {
            y = apex::steer(s, x).percent / 100.0f;
        } else {
            apex::ThrottleState ts;
            apex::Settings flat = s;
            flat.modes[flat.mode > 2 ? 2 : flat.mode].rampMs = 0;
            const apex::ThrottleOut t = apex::throttle(flat, x, 0.02f, ts, true);
            y = (t.gasPercent - t.brakePercent) / 100.0f;
        }
        lv_point_t pt = {lv_coord_t(cx + x * hx), lv_coord_t(cy - y * hy)};
        if (i > 0) {
            lv_draw_line(ctx, &ln, &prev, &pt);
        }
        prev = pt;
    }
    // punto dal vivo
    lv_draw_rect_dsc_t r;
    lv_draw_rect_dsc_init(&r);
    r.bg_color = col(kWhite);
    r.radius = LV_RADIUS_CIRCLE;
    const int lx = cx + p.liveX * hx, ly = cy - p.liveY * hy;
    ln.color = col(kWhite);
    ln.width = 1;
    ln.opa = LV_OPA_50;
    lv_point_t v1 = {lv_coord_t(lx), lv_coord_t(y1)}, v2 = {lv_coord_t(lx), lv_coord_t(ly)};
    lv_draw_line(ctx, &ln, &v1, &v2);
    lv_point_t h1 = {lv_coord_t(x0), lv_coord_t(ly)}, h2 = {lv_coord_t(lx), lv_coord_t(ly)};
    lv_draw_line(ctx, &ln, &h1, &h2);
    lv_area_t dot = {lv_coord_t(lx - 4), lv_coord_t(ly - 4), lv_coord_t(lx + 4), lv_coord_t(ly + 4)};
    lv_draw_rect(ctx, &r, &dot);
}

void pageTimer(lv_timer_t *) {
    if (lv_scr_act() != p.scr) {
        return;
    }
    topBarUpdate(p.top);
    if (!p.graph) {
        return;
    }
    const app::Live l = app::live();
    float x, y, outPct;
    uint16_t us;
    char buf[32];
    if (p.page->graph == Graph::Steer) {
        x = l.steerIn;
        y = l.steerPct / 100.0f;
        outPct = l.steerPct;
        us = l.steerUs;
    } else {
        x = l.throttleIn;
        const Settings s = app::cfgGet();
        apex::ThrottleState ts;
        apex::Settings flat = s;
        flat.modes[flat.mode > 2 ? 2 : flat.mode].rampMs = 0;
        const apex::ThrottleOut t = apex::throttle(flat, x, 0.02f, ts, true);
        y = (t.gasPercent - t.brakePercent) / 100.0f;
        outPct = t.gasPercent - t.brakePercent;
        us = t.us;
    }
    if (fabsf(x - p.liveX) > 0.004f || fabsf(y - p.liveY) > 0.004f) {
        p.liveX = x;
        p.liveY = y;
        lv_obj_invalidate(p.graph);
        snprintf(buf, sizeof(buf), "IN %+d%%", int(lroundf(x * 100)));
        lv_label_set_text(p.graphIn, buf);
        snprintf(buf, sizeof(buf), "OUT %+d%%", int(lroundf(outPct)));
        lv_label_set_text(p.graphOut, buf);
        snprintf(buf, sizeof(buf), "%s %u us", p.page->graph == Graph::Steer ? "SERVO" : "ESC", unsigned(us));
        lv_label_set_text(p.graphUs, buf);
    }
}

void onScreenDelete(lv_event_t *e) {
    if (lv_event_get_target(e) != p.scr) {
        return;
    }
    if (p.timer) {
        lv_timer_del(p.timer);
        p.timer = nullptr;
    }
    p.scr = nullptr;
    p.graph = nullptr;
}

// ---------- menu ----------
struct MenuUi {
    lv_obj_t *scr = nullptr;
    TopBar top{};
    lv_timer_t *timer = nullptr;
} m;

void menuTimer(lv_timer_t *) {
    if (lv_scr_act() == m.scr) {
        topBarUpdate(m.top);
    }
}

void menuDelete(lv_event_t *e) {
    if (lv_event_get_target(e) != m.scr) {
        return;
    }
    if (m.timer) {
        lv_timer_del(m.timer);
        m.timer = nullptr;
    }
    m.scr = nullptr;
}

void onTile(lv_event_t *e) {
    const int i = int(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    if (i == 5) {
        showTelemetry();
    } else {
        showPage(i);
    }
}

void onDrive(lv_event_t *) {
    showMain();
}

void tileSummary(int i, const Settings &s, char *b, size_t n) {
    switch (i) {
        case 0:
            snprintf(b, n, "EXPO %+d · D/R %d%%", s.stExpo, s.stRate);
            break;
        case 1:
            snprintf(b, n, "CURVA %+d · FRENO %d%%", s.thExpo, s.brakeRate);
            break;
        case 2:
            snprintf(b, n, "ECO %d · SPORT %d · RACE %d", s.modes[0].limit, s.modes[1].limit, s.modes[2].limit);
            break;
        case 3:
            snprintf(b, n, "FAILSAFE %d ms", s.fsTimeoutMs);
            break;
        case 4:
            snprintf(b, n, "LUCE %d%% · CANALE %d", s.backlight, apex::kChannel);
            break;
        default:
            snprintf(b, n, "LINK · INGRESSI · CPU");
            break;
    }
}

}  // namespace

void showMenu() {
    app::setMenuLock(true);
    if (m.timer) {
        lv_timer_del(m.timer);
        m.timer = nullptr;
    }
    lv_obj_t *scr = newScreen();
    m.scr = scr;
    lv_obj_add_event_cb(scr, menuDelete, LV_EVENT_DELETE, nullptr);
    m.top = topBar(scr, "IMPOSTAZIONI", onDrive);

    ShapeStyle bs;
    bs.shape = Shape::Para;
    bs.skew = 6;
    bs.fill = kAmber;
    bs.fillOpa = 38;
    bs.border = kAmber;
    lv_obj_t *banner = shape(scr, 10, 47, 300, 22, bs);
    icon(banner, Icon::Lock, 12, 5, 12, 12, kAmber);
    lv_obj_t *bl = label(banner, &apex_i16, kAmber, "DISARMATO · GAS BLOCCATO IN NEUTRO", 0);
    lv_obj_set_pos(bl, 30, 1);

    static const char *titles[] = {"STERZO", "GAS / FRENO", "MODALITA'", "SICUREZZA", "RADIO", "TELEMETRIA"};
    static const Icon icons[] = {Icon::Wheel, Icon::Gauge, Icon::Modes, Icon::Shield, Icon::Radio, Icon::Chart};
    const Settings s = app::cfgGet();
    for (int i = 0; i < 6; ++i) {
        const int x = 10 + (i % 2) * 153, y = 80 + (i / 2) * 110;
        const bool nerd = i == 5;
        ShapeStyle ts;
        ts.shape = Shape::CutCard;
        ts.cut = 12;
        ts.fill = 0x0E0F12;
        ts.fillOpa = LV_OPA_90;
        ts.border = nerd ? 0x3896BE : kLine;
        ts.accent = nerd ? kCyan : kOrange;
        ts.accentLen = 40;
        lv_obj_t *t = shape(scr, x, y, 147, 102, ts);
        lv_obj_add_flag(t, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(t, onTile, LV_EVENT_CLICKED, reinterpret_cast<void *>(intptr_t(i)));
        icon(t, icons[i], 13, 18, 22, 22, nerd ? kCyan : kOrange);
        icon(t, Icon::Next, 120, 22, 9, 13, 0x6E727A);
        lv_obj_t *tl = label(t, &apex_i22, kWhite, titles[i], 1);
        lv_obj_set_pos(tl, 12, 50);
        char buf[48];
        tileSummary(i, s, buf, sizeof(buf));
        lv_obj_t *sl = label(t, &apex_s12, kGrey, buf, 0);
        lv_obj_set_width(sl, 128);
        lv_label_set_long_mode(sl, LV_LABEL_LONG_WRAP);
        lv_obj_set_pos(sl, 12, 76);
    }

    button(scr, 10, 418, 140, 30, "GUIDA", true, onDrive);
    ShapeStyle cs;
    cs.shape = Shape::Para;
    cs.fill = 0x121317;
    cs.fillOpa = LV_OPA_90;
    cs.border = 0x464950;
    lv_obj_t *chip = shape(scr, 158, 418, 152, 30, cs);
    lv_obj_t *c1 = label(chip, &apex_s12, kGrey, "MODELLO 1", 1);
    lv_obj_set_pos(c1, 14, 0);
    lv_obj_t *c2 = label(chip, &apex_i16, kWhite, "DATUM-1 · 2S", 0);
    lv_obj_set_pos(c2, 14, 12);
    lv_obj_t *foot = label(scr, &apex_s12, 0x6E727A, "Salvataggio automatico in memoria (NVS)", 0);
    lv_obj_align(foot, LV_ALIGN_BOTTOM_MID, 0, -12);

    m.timer = lv_timer_create(menuTimer, 250, nullptr);
    topBarUpdate(m.top);
    go(scr);
}

void showPage(int index) {
    app::setMenuLock(true);
    if (p.timer) {
        lv_timer_del(p.timer);
    }
    p = PageUi{};
    p.page = &kPages[clampi(index, 0, 4)];
    lv_obj_t *scr = newScreen();
    p.scr = scr;
    lv_obj_add_event_cb(scr, onScreenDelete, LV_EVENT_DELETE, nullptr);
    p.top = topBar(scr, p.page->title, back);

    int y = 48;
    if (p.page->graph != Graph::None) {
        ShapeStyle gs;
        gs.shape = Shape::CutCard;
        gs.cut = 12;
        gs.fill = 0x0E0F12;
        gs.fillOpa = LV_OPA_90;
        gs.accentLen = 34;
        lv_obj_t *frame = shape(scr, 10, y, 300, 170, gs);
        p.graph = lv_obj_create(frame);
        lv_obj_remove_style_all(p.graph);
        lv_obj_set_size(p.graph, 300, 170);
        lv_obj_clear_flag(p.graph, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_event_cb(p.graph, drawGraph, LV_EVENT_DRAW_MAIN, nullptr);
        p.graphIn = label(frame, &apex_i16, kWhite, "IN 0%", 0);
        lv_obj_set_pos(p.graphIn, 36, 14);
        p.graphOut = label(frame, &apex_i16, kAmber, "OUT 0%", 0);
        lv_obj_set_pos(p.graphOut, 36, 32);
        p.graphUs = label(frame, &apex_i16, kCyan, "", 0);
        lv_obj_align(p.graphUs, LV_ALIGN_BOTTOM_RIGHT, -16, -20);
        y += 178;
    }

    const bool tall = p.page->graph == Graph::None;
    const int rowH = tall ? 34 : 26, gap = tall ? 6 : 4;
    for (int i = 0; i < p.page->count; ++i) {
        const Row &r = p.page->rows[i];
        ShapeStyle rs;
        rs.shape = Shape::Para;
        rs.skew = 6;
        p.rows[i] = shape(scr, 10, y, 300, rowH, rs);
        lv_obj_add_flag(p.rows[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(p.rows[i], onRow, LV_EVENT_CLICKED, reinterpret_cast<void *>(intptr_t(i)));
        lv_obj_t *l = label(p.rows[i], &apex_i16, 0xD2D4DA, r.label, 1);
        lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0);
        p.values[i] = label(p.rows[i], &apex_i22, kWhite, "", 0);
        lv_obj_align(p.values[i], LV_ALIGN_RIGHT_MID, -14, 0);
        y += rowH + gap;
    }
    // descrizione della riga selezionata
    p.hint = label(scr, &apex_s14, 0x8B9099, "", 0);
    lv_obj_set_width(p.hint, 296);
    lv_label_set_long_mode(p.hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(p.hint, 14, tall ? y + 6 : 394);
    if (!tall) {
        lv_obj_add_flag(p.hint, LV_OBJ_FLAG_HIDDEN);
    }

    // tasti grandi per il touch resistivo
    p.minus = button(scr, 10, 418, 86, 52, "-", false, nullptr, nullptr, kOrange, &apex_i30);
    lv_obj_add_event_cb(p.minus, onMinus, LV_EVENT_ALL, nullptr);
    p.plus = button(scr, 224, 418, 86, 52, "+", false, nullptr, nullptr, kOrange, &apex_i30);
    lv_obj_add_event_cb(p.plus, onPlus, LV_EVENT_ALL, nullptr);
    lv_obj_set_style_text_color(lv_obj_get_child(p.minus, 0), col(kWhite), 0);
    lv_obj_set_style_text_color(lv_obj_get_child(p.plus, 0), col(kWhite), 0);
    ShapeStyle vs;
    vs.shape = Shape::Para;
    vs.fill = 0x0E0F12;
    vs.fillOpa = LV_OPA_90;
    vs.border = kOrange;
    lv_obj_t *box = shape(scr, 104, 418, 112, 52, vs);
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(box, onBox, LV_EVENT_CLICKED, nullptr);
    p.boxTitle = label(box, &apex_s12, kGrey, "", 1);
    lv_obj_align(p.boxTitle, LV_ALIGN_TOP_MID, 0, 6);
    p.boxValue = label(box, &apex_i22, kOrange, "", 0);
    lv_obj_align(p.boxValue, LV_ALIGN_BOTTOM_MID, 0, -6);

    for (int i = 0; i < p.page->count; ++i) {
        refreshRow(i);
    }
    refreshBox();
    p.timer = lv_timer_create(pageTimer, 60, nullptr);
    topBarUpdate(p.top);
    go(scr);
}

}  // namespace ui

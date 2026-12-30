// APEX | Radio: schermata di guida STRIKE.
#include <math.h>

#include "ui.h"

namespace ui {

namespace {

constexpr int kSegments = 34;
constexpr float kA0 = -135.0f, kA1 = 135.0f;  // gradi in senso orario dalle ore 12
constexpr float kRin = 101.0f, kRout = 127.0f;
constexpr int kGaugeY = 52;                     // posizione dell'oggetto arco sullo schermo
constexpr int kCx = 160, kCy = 144;             // centro dell'arco nelle coordinate dell'oggetto

struct Gauge {
    int litSegments = 0;   // segmenti accesi (gas)
    int limitPct = 75;
};

struct Steer {
    float pct = 0;
    int trim = 0;
};

struct MainUi {
    lv_obj_t *scr = nullptr;
    TopBar top{};
    lv_obj_t *pill = nullptr;
    lv_obj_t *pillLabel = nullptr;
    lv_obj_t *gauge = nullptr;
    Gauge gaugeData;
    lv_obj_t *number = nullptr;
    lv_obj_t *percent = nullptr;
    lv_obj_t *brake = nullptr;
    lv_obj_t *brakeLabel = nullptr;
    lv_obj_t *modeChip = nullptr;
    lv_obj_t *modeLabel = nullptr;
    lv_obj_t *steer = nullptr;
    Steer steerData;
    lv_obj_t *steerSide = nullptr;
    lv_obj_t *trimLabel = nullptr;
    lv_obj_t *carValue = nullptr, *carSub = nullptr, *carBar = nullptr, *carCard = nullptr;
    lv_obj_t *radioValue = nullptr, *radioSub = nullptr, *radioBar = nullptr;
    lv_obj_t *tabs[3] = {};
    // ultimo stato mostrato, per aggiornare solo cio' che cambia
    int shownGas = -1, shownBrake = -1, shownMode = -1, shownLimit = -1, shownSteer = 999, shownTrim = 999;
    int shownCar = -1, shownRadio = -1, shownPill = -1;
} g;

lv_point_t polar(const lv_area_t &a, float r, float deg) {
    const float rad = deg * float(M_PI) / 180.0f;
    return {lv_coord_t(a.x1 + kCx + lroundf(r * sinf(rad))), lv_coord_t(a.y1 + kCy - lroundf(r * cosf(rad)))};
}

lv_color_t segmentColor(float t) {
    // giallo -> arancio -> rosso lungo l'arco
    struct Stop {
        float t;
        uint32_t c;
    };
    static const Stop stops[] = {{0.0f, 0xFFB000}, {0.45f, 0xFF7A00}, {0.75f, 0xFF4A00}, {1.0f, 0xFF1A1A}};
    for (int i = 1; i < 4; ++i) {
        if (t <= stops[i].t) {
            const float k = (t - stops[i - 1].t) / (stops[i].t - stops[i - 1].t);
            return lv_color_mix(col(stops[i].c), col(stops[i - 1].c), lv_opa_t(k * 255));
        }
    }
    return col(0xFF1A1A);
}

void segmentPoints(const lv_area_t &a, int i, lv_point_t pts[4]) {
    const float span = (kA1 - kA0) / kSegments;
    const float gap = 1.7f, skew = 2.2f;
    const float s0 = kA0 + i * span + gap / 2, s1 = kA0 + (i + 1) * span - gap / 2;
    pts[0] = polar(a, kRout, s0 + skew);
    pts[1] = polar(a, kRout, s1 + skew);
    pts[2] = polar(a, kRin, s1);
    pts[3] = polar(a, kRin, s0);
}

void invalidateSegment(lv_obj_t *o, int i) {
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    lv_point_t p[4];
    segmentPoints(a, i, p);
    lv_area_t box = {p[0].x, p[0].y, p[0].x, p[0].y};
    for (auto &q : p) {
        box.x1 = min(box.x1, q.x);
        box.y1 = min(box.y1, q.y);
        box.x2 = max(box.x2, q.x);
        box.y2 = max(box.y2, q.y);
    }
    box.x1 -= 2;
    box.y1 -= 2;
    box.x2 += 2;
    box.y2 += 2;
    lv_obj_invalidate_area(o, &box);
}

void drawGauge(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const Gauge &gd = g.gaugeData;
    const float limT = gd.limitPct / 100.0f;

    lv_draw_rect_dsc_t r;
    lv_draw_rect_dsc_init(&r);
    for (int i = 0; i < kSegments; ++i) {
        const float tm = (i + 0.5f) / kSegments;
        if (i < gd.litSegments) {
            r.bg_color = segmentColor(tm);
        } else if (tm <= limT) {
            r.bg_color = lv_color_hex(0x30323A);
        } else {
            r.bg_color = lv_color_hex(0x3A1210);
        }
        lv_point_t p[4];
        segmentPoints(a, i, p);
        lv_draw_polygon(ctx, &r, p, 4);
    }

    // anello sottile, tacche e tratteggio della zona bloccata dal limite
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.color = lv_color_hex(0x464850);
    arc.width = 1;
    const lv_point_t center = {lv_coord_t(a.x1 + kCx), lv_coord_t(a.y1 + kCy)};
    lv_draw_arc(ctx, &arc, &center, 134, uint16_t(kA0 + 270.0f), uint16_t(kA1 + 270.0f + 360.0f) % 360);
    lv_draw_line_dsc_t ln;
    lv_draw_line_dsc_init(&ln);
    for (int k = 0; k <= 10; ++k) {
        const float deg = kA0 + k * (kA1 - kA0) / 10.0f;
        lv_point_t p1 = polar(a, 134, deg), p2 = polar(a, k % 5 == 0 ? 140 : 137.5f, deg);
        ln.color = lv_color_hex(0x969AA2);
        ln.width = 1;
        lv_draw_line(ctx, &ln, &p1, &p2);
    }
    const float aLim = kA0 + limT * (kA1 - kA0);
    ln.color = col(kRed);
    ln.opa = LV_OPA_60;
    for (float d = aLim + 3; d < kA1; d += 6) {
        lv_point_t p1 = polar(a, 129.5f, d), p2 = polar(a, 132, d - 3);
        lv_draw_line(ctx, &ln, &p1, &p2);
    }
    // marcatore del limite
    ln.opa = LV_OPA_COVER;
    ln.color = col(kWhite);
    ln.width = 2;
    lv_point_t m1 = polar(a, 98, aLim), m2 = polar(a, 139, aLim);
    lv_draw_line(ctx, &ln, &m1, &m2);
    lv_point_t tri[3] = {polar(a, 139, aLim), polar(a, 146, aLim - 3.2f), polar(a, 146, aLim + 3.2f)};
    r.bg_color = col(kWhite);
    lv_draw_polygon(ctx, &r, tri, 3);
}

void drawSteer(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const int n = 9;
    const float cw = 13.2f, chh = 22.0f, step = 15.6f;
    const int yc = a.y1 + 13;
    const int lit = lroundf(fabsf(g.steerData.pct) / 100.0f * n);
    lv_draw_rect_dsc_t r;
    lv_draw_rect_dsc_init(&r);
    for (int i = 0; i < n; ++i) {
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            const float xa = a.x1 + 160 + sgn * (8 + i * step);
            const float xb = xa + sgn * cw;
            const bool active = ((sgn < 0) == (g.steerData.pct < 0)) && i < lit;
            r.bg_color = active ? lv_color_mix(col(0xFF3A10), col(0xFFB000), lv_opa_t(i * 255 / (n - 1)))
                                : lv_color_hex(0x2C2E34);
            const lv_point_t up[] = {{lv_coord_t(xa), lv_coord_t(yc - chh / 2)}, {lv_coord_t(xa + sgn * 6), lv_coord_t(yc - chh / 2)},
                                     {lv_coord_t(xb), lv_coord_t(yc)}, {lv_coord_t(xb - sgn * 6), lv_coord_t(yc)}};
            const lv_point_t dn[] = {{lv_coord_t(xb - sgn * 6), lv_coord_t(yc)}, {lv_coord_t(xb), lv_coord_t(yc)},
                                     {lv_coord_t(xa + sgn * 6), lv_coord_t(yc + chh / 2)}, {lv_coord_t(xa), lv_coord_t(yc + chh / 2)}};
            lv_draw_polygon(ctx, &r, up, 4);
            lv_draw_polygon(ctx, &r, dn, 4);
        }
    }
    lv_draw_line_dsc_t ln;
    lv_draw_line_dsc_init(&ln);
    ln.color = col(kWhite);
    ln.width = 2;
    lv_point_t c1 = {lv_coord_t(a.x1 + 160), lv_coord_t(yc - 14)}, c2 = {lv_coord_t(a.x1 + 160), lv_coord_t(yc + 14)};
    lv_draw_line(ctx, &ln, &c1, &c2);
    const int tx = a.x1 + 160 + g.steerData.trim * 2;
    const lv_point_t tri[] = {{lv_coord_t(tx), lv_coord_t(yc + 13)}, {lv_coord_t(tx - 4), lv_coord_t(yc + 18)}, {lv_coord_t(tx + 4), lv_coord_t(yc + 18)}};
    r.bg_color = col(kAmber);
    lv_draw_polygon(ctx, &r, tri, 3);
}

void onLogo(lv_event_t *) {
    // il menu disarma e blocca il gas a neutro
    showMenu();
}

void onPill(lv_event_t *) {
    const app::Live l = app::live();
    const char *why = app::requestArm(!l.armed);
    if (why) {
        toast(why, kAmber);
    }
}

void onTab(lv_event_t *e) {
    const int mode = int(reinterpret_cast<intptr_t>(lv_event_get_user_data(e)));
    app::cfgApply([&](apex::Settings &s) { s.mode = uint8_t(mode); });
    mainUpdate();
}

lv_obj_t *card(lv_obj_t *scr, int x, int y, const char *title, Icon ic, lv_obj_t **value, lv_obj_t **sub,
               lv_obj_t **bar) {
    ShapeStyle st;
    st.shape = Shape::CutCard;
    st.fill = 0x0E0F12;
    st.fillOpa = LV_OPA_90;
    st.border = kLine;
    st.accentLen = 34;
    lv_obj_t *c = shape(scr, x, y, 145, 66, st);
    icon(c, ic, 9, 6, 16, 10, kGrey);
    lv_obj_t *t = label(c, &apex_s12, kGrey, title, 1);
    lv_obj_set_pos(t, 30, 3);
    *value = label(c, &apex_i30, kWhite, "--", 0);
    lv_obj_set_pos(*value, 10, 16);
    *sub = label(c, &apex_s12, kGrey, "", 0);
    lv_obj_align(*sub, LV_ALIGN_TOP_RIGHT, -10, 33);
    *bar = lv_bar_create(c);
    lv_obj_remove_style_all(*bar);
    lv_obj_set_pos(*bar, 10, 54);
    lv_obj_set_size(*bar, 125, 4);
    lv_obj_set_style_bg_color(*bar, lv_color_hex(0x282A30), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(*bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(*bar, 2, LV_PART_MAIN);
    lv_obj_set_style_bg_color(*bar, col(kGreen), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(*bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(*bar, 2, LV_PART_INDICATOR);
    lv_bar_set_range(*bar, 0, 100);
    return c;
}

void updateTimer(lv_timer_t *) {
    if (lv_scr_act() == g.scr) {
        mainUpdate();
    }
}

}  // namespace

lv_obj_t *mainScreen() {
    if (g.scr) {
        return g.scr;
    }
    g.scr = newScreen();
    lv_obj_t *scr = g.scr;
    g.top = topBar(scr, nullptr, onLogo);

    // pulsante di armamento nella barra superiore
    ShapeStyle ps;
    ps.shape = Shape::Para;
    ps.skew = 6;
    ps.fill = kGreen;
    ps.fillOpa = 40;
    ps.border = kGreen;
    g.pill = shape(scr, 124, 9, 90, 19, ps);
    lv_obj_add_flag(g.pill, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(g.pill, 8);
    lv_obj_add_event_cb(g.pill, onPill, LV_EVENT_CLICKED, nullptr);
    g.pillLabel = label(g.pill, &apex_i16, kGreen, "ARMATO", 1);
    lv_obj_center(g.pillLabel);

    // arco del gas
    g.gauge = lv_obj_create(scr);
    lv_obj_remove_style_all(g.gauge);
    lv_obj_set_pos(g.gauge, 0, kGaugeY);
    lv_obj_set_size(g.gauge, 320, 250);
    lv_obj_clear_flag(g.gauge, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(g.gauge, drawGauge, LV_EVENT_DRAW_MAIN, nullptr);

    lv_obj_t *gasTitle = label(scr, &apex_s14, kGrey, "GAS", 3);
    lv_obj_align(gasTitle, LV_ALIGN_TOP_MID, 0, 104);
    lv_obj_t *zero = label(scr, &apex_s12, kGrey, "0", 0);
    lv_obj_set_pos(zero, 92, 252);
    lv_obj_t *hundred = label(scr, &apex_s12, kGrey, "100", 0);
    lv_obj_set_pos(hundred, 214, 252);
    g.number = label(scr, &apex_big, kWhite, "0", 0);
    g.percent = label(scr, &apex_i30, kOrange, "%", 0);

    lv_obj_t *brakeBox = lv_obj_create(scr);
    lv_obj_remove_style_all(brakeBox);
    lv_obj_set_pos(brakeBox, 118, 234);
    lv_obj_set_size(brakeBox, 84, 19);
    lv_obj_set_style_bg_color(brakeBox, lv_color_hex(0x14161A), 0);
    lv_obj_set_style_bg_opa(brakeBox, LV_OPA_90, 0);
    lv_obj_set_style_border_color(brakeBox, col(kBlue), 0);
    lv_obj_set_style_border_opa(brakeBox, LV_OPA_50, 0);
    lv_obj_set_style_border_width(brakeBox, 1, 0);
    lv_obj_set_style_radius(brakeBox, 3, 0);
    g.brake = brakeBox;
    g.brakeLabel = label(brakeBox, &apex_s12, kBlue, "FRENO 0%", 1);
    lv_obj_center(g.brakeLabel);

    ShapeStyle ms;
    ms.shape = Shape::Para;
    ms.skew = 6;
    ms.fill = kOrange;
    ms.borderW = 0;
    g.modeChip = shape(scr, 92, 274, 136, 22, ms);
    g.modeLabel = label(g.modeChip, &apex_i22, kInk, "SPORT 75%", 1);
    lv_obj_center(g.modeLabel);

    // sterzo
    lv_obj_t *steerTitle = label(scr, &apex_s12, kGrey, "STERZO", 2);
    lv_obj_set_pos(steerTitle, 14, 309);
    g.trimLabel = label(scr, &apex_s12, kGrey, "TRIM 0", 1);
    lv_obj_align(g.trimLabel, LV_ALIGN_TOP_MID, 0, 309);
    g.steerSide = label(scr, &apex_i16, kAmber, "0%", 0);
    lv_obj_align(g.steerSide, LV_ALIGN_TOP_RIGHT, -14, 307);
    g.steer = lv_obj_create(scr);
    lv_obj_remove_style_all(g.steer);
    lv_obj_set_pos(g.steer, 0, 329);
    lv_obj_set_size(g.steer, 320, 32);
    lv_obj_clear_flag(g.steer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(g.steer, drawSteer, LV_EVENT_DRAW_MAIN, nullptr);

    // schede batterie
    g.carCard = card(scr, 10, 366, "AUTO 2S", Icon::Car, &g.carValue, &g.carSub, &g.carBar);
    card(scr, 165, 366, "RADIO", Icon::Battery, &g.radioValue, &g.radioSub, &g.radioBar);

    // modalita'
    for (int i = 0; i < 3; ++i) {
        g.tabs[i] = button(scr, 13 + i * 102, 444, 96, 28, modeName(i), false, onTab,
                           reinterpret_cast<void *>(intptr_t(i)), kOrange, &apex_i16);
    }

    lv_timer_create(updateTimer, 50, nullptr);
    mainUpdate();
    return scr;
}

void mainUpdate() {
    const app::Live l = app::live();
    const app::LinkStats ls = app::linkStats();
    const apex::Settings s = app::cfgGet();
    topBarUpdate(g.top);

    // stato: 0 armato, 1 disarmato, 2 senza collegamento, 3 da abbinare
    const int pill = !ls.bound ? 3 : (!ls.telemetryFresh ? 2 : (l.armed ? 0 : 1));
    if (pill != g.shownPill) {
        g.shownPill = pill;
        static const char *text[] = {"ARMATO", "DISARMATO", "NO LINK", "ABBINA"};
        static const uint32_t colors[] = {kGreen, kAmber, kRed, kGrey};
        ShapeStyle *st = shapeStyle(g.pill);
        st->fill = colors[pill];
        st->border = colors[pill];
        lv_label_set_text(g.pillLabel, text[pill]);
        lv_obj_set_style_text_color(g.pillLabel, col(colors[pill]), 0);
        lv_obj_center(g.pillLabel);
        lv_obj_invalidate(g.pill);
    }

    const int limit = s.modes[s.mode > 2 ? 2 : s.mode].limit;
    if (limit != g.shownLimit) {
        g.shownLimit = limit;
        g.gaugeData.limitPct = limit;
        lv_obj_invalidate(g.gauge);
        g.shownMode = -1;  // aggiorna anche il testo del riquadro modalita'
    }

    const int gas = lroundf(l.gasPct);
    if (gas != g.shownGas) {
        g.shownGas = gas;
        const int lit = lroundf(gas / 100.0f * kSegments);
        const int lo = min(lit, g.gaugeData.litSegments), hi = max(lit, g.gaugeData.litSegments);
        g.gaugeData.litSegments = lit;
        for (int i = lo; i < hi; ++i) {
            invalidateSegment(g.gauge, i);
        }
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", gas);
        lv_label_set_text(g.number, buf);
        lv_obj_align(g.number, LV_ALIGN_TOP_MID, -8, 128);
        lv_obj_update_layout(g.number);
        const int baseline = lv_obj_get_y(g.number) + apex_big.line_height - apex_big.base_line;
        lv_obj_set_pos(g.percent, lv_obj_get_x(g.number) + lv_obj_get_width(g.number) + 2,
                       baseline - (apex_i30.line_height - apex_i30.base_line));
    }
    const int brake = lroundf(l.brakePct);
    if (brake != g.shownBrake) {
        g.shownBrake = brake;
        char buf[16];
        snprintf(buf, sizeof(buf), "FRENO %d%%", brake);
        lv_label_set_text(g.brakeLabel, buf);
    }
    if (s.mode != g.shownMode) {
        g.shownMode = s.mode;
        char chip[16];
        snprintf(chip, sizeof(chip), "%s %d%%", modeName(s.mode), limit);
        lv_label_set_text(g.modeLabel, chip);
        lv_obj_center(g.modeLabel);
        for (int i = 0; i < 3; ++i) {
            buttonSetActive(g.tabs[i], i == s.mode);
        }
    }

    const int steerPct = lroundf(l.steerPct);
    if (steerPct != g.shownSteer || s.stTrim != g.shownTrim) {
        g.shownSteer = steerPct;
        g.shownTrim = s.stTrim;
        g.steerData.pct = steerPct;
        g.steerData.trim = s.stTrim;
        lv_obj_invalidate(g.steer);
        char buf[16];
        snprintf(buf, sizeof(buf), "%s %d%%", steerPct < 0 ? "SX" : (steerPct > 0 ? "DX" : ""), abs(steerPct));
        lv_label_set_text(g.steerSide, buf);
        snprintf(buf, sizeof(buf), "TRIM %+d", s.stTrim);
        lv_label_set_text(g.trimLabel, buf);
    }

    // batteria auto (telemetria) e radio
    const int carMv = ls.telemetryFresh ? ls.packMv : 0;
    if (carMv / 10 != g.shownCar) {
        g.shownCar = carMv / 10;
        char buf[16];
        if (carMv > 0) {
            snprintf(buf, sizeof(buf), "%.2f", carMv / 1000.0f);
            lv_label_set_text(g.carValue, buf);
            const int pct = apex::liionPercent(carMv / 2);
            snprintf(buf, sizeof(buf), "%d%%", pct);
            lv_label_set_text(g.carSub, buf);
            lv_bar_set_value(g.carBar, pct, LV_ANIM_OFF);
            const bool low = carMv / 2 < s.carCellWarnMv;
            lv_obj_set_style_bg_color(g.carBar, col(low ? kRed : kGreen), LV_PART_INDICATOR);
            lv_obj_set_style_text_color(g.carValue, col(low ? kRed : kWhite), 0);
        } else {
            lv_label_set_text(g.carValue, "--");
            lv_label_set_text(g.carSub, "");
            lv_bar_set_value(g.carBar, 0, LV_ANIM_OFF);
        }
    }
    const int radioPct = apex::liionPercent(l.radioMv);
    if (radioPct != g.shownRadio) {
        g.shownRadio = radioPct;
        char buf[16];
        snprintf(buf, sizeof(buf), "%d%%", radioPct);
        lv_label_set_text(g.radioValue, buf);
        snprintf(buf, sizeof(buf), "%.2f V", l.radioMv / 1000.0f);
        lv_label_set_text(g.radioSub, buf);
        lv_bar_set_value(g.radioBar, radioPct, LV_ANIM_OFF);
        const bool low = l.radioMv < s.radioWarnMv;
        lv_obj_set_style_bg_color(g.radioBar, col(low ? kRed : kGreen), LV_PART_INDICATOR);
    }
}

}  // namespace ui

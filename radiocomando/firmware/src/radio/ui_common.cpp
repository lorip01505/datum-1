// APEX | Radio: forme, icone, barra superiore, avvisi e navigazione.
#include <math.h>

#include "ui.h"

namespace ui {

namespace {

lv_obj_t *gMain = nullptr;
lv_obj_t *gToast = nullptr;
lv_timer_t *gToastTimer = nullptr;

// trama in carbonio 6x6 ripetuta sullo sfondo
lv_color_t gCarbonPx[36];
lv_img_dsc_t gCarbon;

void buildCarbon() {
    const lv_color_t a = lv_color_hex(0x0F1013);
    const lv_color_t b = lv_color_hex(0x17181C);
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 6; ++x) {
            const int phase = ((x / 3) + (y / 3)) % 2;
            const bool diag = ((x + y) % 3) == 0;
            gCarbonPx[y * 6 + x] = phase ? (diag ? b : a) : (diag ? a : b);
        }
    }
    memset(&gCarbon, 0, sizeof(gCarbon));
    gCarbon.header.cf = LV_IMG_CF_TRUE_COLOR;
    gCarbon.header.w = 6;
    gCarbon.header.h = 6;
    gCarbon.data_size = sizeof(gCarbonPx);
    gCarbon.data = reinterpret_cast<const uint8_t *>(gCarbonPx);
}

void fillPoly(lv_draw_ctx_t *ctx, const lv_point_t *pts, uint16_t n, lv_color_t c, lv_opa_t opa) {
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = c;
    d.bg_opa = opa;
    lv_draw_polygon(ctx, &d, pts, n);
}

void drawLine(lv_draw_ctx_t *ctx, lv_coord_t x1, lv_coord_t y1, lv_coord_t x2, lv_coord_t y2, lv_color_t c, int w,
              lv_opa_t opa = LV_OPA_COVER) {
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.color = c;
    d.width = w;
    d.opa = opa;
    lv_point_t a = {x1, y1}, b = {x2, y2};
    lv_draw_line(ctx, &d, &a, &b);
}

void outline(lv_draw_ctx_t *ctx, const lv_point_t *pts, int n, lv_color_t c, int w) {
    for (int i = 0; i < n; ++i) {
        const lv_point_t &p = pts[i];
        const lv_point_t &q = pts[(i + 1) % n];
        drawLine(ctx, p.x, p.y, q.x, q.y, c, w);
    }
}

void freeUserData(lv_event_t *e) {
    void *p = lv_obj_get_user_data(lv_event_get_target(e));
    if (p) {
        lv_mem_free(p);
    }
}

void drawShape(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    const ShapeStyle *st = static_cast<ShapeStyle *>(lv_obj_get_user_data(o));
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    lv_point_t pts[6];
    int n = 0;
    switch (st->shape) {
        case Shape::Para:
            pts[0] = {lv_coord_t(a.x1 + st->skew), a.y1};
            pts[1] = {a.x2, a.y1};
            pts[2] = {lv_coord_t(a.x2 - st->skew), a.y2};
            pts[3] = {a.x1, a.y2};
            n = 4;
            break;
        case Shape::CutCard:
            pts[0] = {a.x1, a.y1};
            pts[1] = {lv_coord_t(a.x2 - st->cut), a.y1};
            pts[2] = {a.x2, lv_coord_t(a.y1 + st->cut)};
            pts[3] = {a.x2, a.y2};
            pts[4] = {lv_coord_t(a.x1 + st->cut), a.y2};
            pts[5] = {a.x1, lv_coord_t(a.y2 - st->cut)};
            n = 6;
            break;
        case Shape::Rect:
            pts[0] = {a.x1, a.y1};
            pts[1] = {a.x2, a.y1};
            pts[2] = {a.x2, a.y2};
            pts[3] = {a.x1, a.y2};
            n = 4;
            break;
    }
    if (st->fillOpa > 0) {
        fillPoly(ctx, pts, n, col(st->fill), st->fillOpa);
    }
    if (st->borderW > 0) {
        outline(ctx, pts, n, col(st->border), st->borderW);
    }
    if (st->accentLen > 0) {
        drawLine(ctx, a.x1, a.y1 + 1, a.x1 + st->accentLen, a.y1 + 1, col(st->accent), 2);
    }
}

// ---------- icone ----------
struct IconData {
    Icon kind;
    uint32_t color;
    int level;
};

void drawIcon(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    const IconData *d = static_cast<IconData *>(lv_obj_get_user_data(o));
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const lv_color_t c = col(d->color);
    const int w = lv_area_get_width(&a), h = lv_area_get_height(&a);
    const int cx = a.x1 + w / 2, cy = a.y1 + h / 2;
    lv_draw_rect_dsc_t r;
    lv_draw_rect_dsc_init(&r);
    switch (d->kind) {
        case Icon::Bars: {
            const int bw = 3, gap = 2;
            for (int i = 0; i < 4; ++i) {
                const int bh = h * (i + 1) / 4;
                lv_area_t b = {lv_coord_t(a.x1 + i * (bw + gap)), lv_coord_t(a.y2 - bh + 1),
                               lv_coord_t(a.x1 + i * (bw + gap) + bw - 1), a.y2};
                r.bg_color = i < d->level ? c : col(kDarkGrey);
                lv_draw_rect(ctx, &r, &b);
            }
            break;
        }
        case Icon::Battery: {
            lv_area_t body = {a.x1, a.y1, lv_coord_t(a.x2 - 3), a.y2};
            r.bg_opa = LV_OPA_TRANSP;
            r.border_color = col(kWhite);
            r.border_width = 1;
            r.radius = 2;
            lv_draw_rect(ctx, &r, &body);
            lv_draw_rect_dsc_init(&r);
            r.bg_color = col(kWhite);
            lv_area_t nub = {lv_coord_t(a.x2 - 2), lv_coord_t(a.y1 + h / 3), a.x2, lv_coord_t(a.y2 - h / 3)};
            lv_draw_rect(ctx, &r, &nub);
            const int inner = (body.x2 - body.x1 - 3) * clampi(d->level, 0, 100) / 100;
            if (inner > 0) {
                r.bg_color = c;
                r.radius = 1;
                lv_area_t fill = {lv_coord_t(body.x1 + 2), lv_coord_t(body.y1 + 2), lv_coord_t(body.x1 + 2 + inner),
                                  lv_coord_t(body.y2 - 2)};
                lv_draw_rect(ctx, &r, &fill);
            }
            break;
        }
        case Icon::Car: {
            const lv_point_t roof[] = {{lv_coord_t(cx - w * 0.28), lv_coord_t(cy - h * 0.05)},
                                       {lv_coord_t(cx - w * 0.12), lv_coord_t(cy - h * 0.40)},
                                       {lv_coord_t(cx + w * 0.18), lv_coord_t(cy - h * 0.40)},
                                       {lv_coord_t(cx + w * 0.32), lv_coord_t(cy - h * 0.05)}};
            fillPoly(ctx, roof, 4, c, LV_OPA_COVER);
            lv_area_t body = {a.x1, lv_coord_t(cy - h * 0.08), a.x2, lv_coord_t(cy + h * 0.22)};
            r.bg_color = c;
            r.radius = 2;
            lv_draw_rect(ctx, &r, &body);
            r.bg_color = col(kInk);
            r.border_color = c;
            r.border_width = 1;
            r.radius = LV_RADIUS_CIRCLE;
            const int wr = h / 5;
            for (int k = -1; k <= 1; k += 2) {
                const int wx = cx + k * w * 0.27;
                lv_area_t wheel = {lv_coord_t(wx - wr), lv_coord_t(cy + h * 0.22 - wr), lv_coord_t(wx + wr),
                                   lv_coord_t(cy + h * 0.22 + wr)};
                lv_draw_rect(ctx, &r, &wheel);
            }
            break;
        }
        case Icon::Wheel:
        case Icon::Gauge: {
            lv_draw_arc_dsc_t arc;
            lv_draw_arc_dsc_init(&arc);
            arc.color = c;
            arc.width = 2;
            const lv_point_t center = {lv_coord_t(cx), lv_coord_t(cy)};
            const int rad = min(w, h) / 2 - 1;
            if (d->kind == Icon::Wheel) {
                lv_draw_arc(ctx, &arc, &center, rad, 0, 360);
                drawLine(ctx, cx - rad, cy, cx + rad, cy, c, 2);
                drawLine(ctx, cx, cy, cx, cy + rad, c, 2);
                r.bg_color = c;
                r.radius = LV_RADIUS_CIRCLE;
                lv_area_t hub = {lv_coord_t(cx - rad / 3), lv_coord_t(cy - rad / 3), lv_coord_t(cx + rad / 3),
                                 lv_coord_t(cy + rad / 3)};
                lv_draw_rect(ctx, &r, &hub);
            } else {
                lv_draw_arc(ctx, &arc, &center, rad, 150, 30);
                drawLine(ctx, cx, cy, cx + rad * 0.6, cy - rad * 0.5, c, 2);
                r.bg_color = c;
                r.radius = LV_RADIUS_CIRCLE;
                lv_area_t hub = {lv_coord_t(cx - 2), lv_coord_t(cy - 2), lv_coord_t(cx + 2), lv_coord_t(cy + 2)};
                lv_draw_rect(ctx, &r, &hub);
            }
            break;
        }
        case Icon::Modes: {
            for (int i = 0; i < 3; ++i) {
                const int x0 = a.x1 + i * w / 3.2;
                const lv_opa_t opa = lv_opa_t(110 + 70 * i);
                const lv_point_t up[] = {{lv_coord_t(x0), a.y1}, {lv_coord_t(x0 + w * 0.12), a.y1},
                                         {lv_coord_t(x0 + w * 0.30), lv_coord_t(cy)}, {lv_coord_t(x0 + w * 0.18), lv_coord_t(cy)}};
                const lv_point_t dn[] = {{lv_coord_t(x0 + w * 0.18), lv_coord_t(cy)}, {lv_coord_t(x0 + w * 0.30), lv_coord_t(cy)},
                                         {lv_coord_t(x0 + w * 0.12), a.y2}, {lv_coord_t(x0), a.y2}};
                fillPoly(ctx, up, 4, c, opa);
                fillPoly(ctx, dn, 4, c, opa);
            }
            break;
        }
        case Icon::Shield: {
            const lv_point_t p[] = {{lv_coord_t(cx), a.y1}, {a.x2, lv_coord_t(a.y1 + h / 5)}, {lv_coord_t(a.x2 - w / 8), lv_coord_t(cy + h / 5)},
                                    {lv_coord_t(cx), a.y2}, {lv_coord_t(a.x1 + w / 8), lv_coord_t(cy + h / 5)}, {a.x1, lv_coord_t(a.y1 + h / 5)}};
            outline(ctx, p, 6, c, 2);
            drawLine(ctx, cx - w / 5, cy, cx - w / 20, cy + h / 6, c, 2);
            drawLine(ctx, cx - w / 20, cy + h / 6, cx + w / 4, cy - h / 6, c, 2);
            break;
        }
        case Icon::Radio: {
            lv_area_t body = {lv_coord_t(cx - w / 4), lv_coord_t(cy - h / 10), lv_coord_t(cx + w / 4), a.y2};
            r.bg_opa = LV_OPA_TRANSP;
            r.border_color = c;
            r.border_width = 2;
            r.radius = 2;
            lv_draw_rect(ctx, &r, &body);
            drawLine(ctx, cx + w / 8, cy - h / 10, cx + w / 3, a.y1, c, 2);
            lv_draw_rect_dsc_init(&r);
            r.bg_color = c;
            r.radius = LV_RADIUS_CIRCLE;
            lv_area_t dot = {lv_coord_t(cx - 2), lv_coord_t(cy + h / 5 - 2), lv_coord_t(cx + 2), lv_coord_t(cy + h / 5 + 2)};
            lv_draw_rect(ctx, &r, &dot);
            break;
        }
        case Icon::Chart: {
            lv_area_t box = a;
            r.bg_opa = LV_OPA_TRANSP;
            r.border_color = c;
            r.border_width = 2;
            r.radius = 2;
            lv_draw_rect(ctx, &r, &box);
            const float px[] = {0.15f, 0.35f, 0.5f, 0.68f, 0.85f};
            const float py[] = {0.75f, 0.45f, 0.6f, 0.3f, 0.2f};
            for (int i = 0; i < 4; ++i) {
                drawLine(ctx, a.x1 + w * px[i], a.y1 + h * py[i], a.x1 + w * px[i + 1], a.y1 + h * py[i + 1], c, 2);
            }
            break;
        }
        case Icon::Lock: {
            lv_area_t body = {a.x1, lv_coord_t(cy - 1), a.x2, a.y2};
            r.bg_color = c;
            r.radius = 2;
            lv_draw_rect(ctx, &r, &body);
            lv_draw_arc_dsc_t arc;
            lv_draw_arc_dsc_init(&arc);
            arc.color = c;
            arc.width = 2;
            const lv_point_t center = {lv_coord_t(cx), lv_coord_t(cy - 1)};
            lv_draw_arc(ctx, &arc, &center, w / 3, 180, 360);
            break;
        }
        case Icon::Back: {
            const lv_point_t up[] = {{lv_coord_t(a.x2 - w / 3), a.y1}, {a.x2, a.y1}, {lv_coord_t(a.x1 + w / 3), lv_coord_t(cy)}, {a.x1, lv_coord_t(cy)}};
            const lv_point_t dn[] = {{a.x1, lv_coord_t(cy)}, {lv_coord_t(a.x1 + w / 3), lv_coord_t(cy)}, {a.x2, a.y2}, {lv_coord_t(a.x2 - w / 3), a.y2}};
            fillPoly(ctx, up, 4, c, LV_OPA_COVER);
            fillPoly(ctx, dn, 4, c, LV_OPA_COVER);
            break;
        }
        case Icon::Next: {
            const lv_point_t up[] = {{a.x1, a.y1}, {lv_coord_t(a.x1 + w / 3), a.y1}, {a.x2, lv_coord_t(cy)}, {lv_coord_t(a.x2 - w / 3), lv_coord_t(cy)}};
            const lv_point_t dn[] = {{lv_coord_t(a.x2 - w / 3), lv_coord_t(cy)}, {a.x2, lv_coord_t(cy)}, {lv_coord_t(a.x1 + w / 3), a.y2}, {a.x1, a.y2}};
            fillPoly(ctx, up, 4, c, LV_OPA_COVER);
            fillPoly(ctx, dn, 4, c, LV_OPA_COVER);
            break;
        }
    }
}

// barra superiore con incavo obliquo e filo arancio
void drawTopBar(lv_event_t *e) {
    lv_obj_t *o = lv_event_get_target(e);
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const bool logo = lv_obj_get_user_data(o) != nullptr;
    const lv_point_t top[] = {{a.x1, a.y1}, {a.x2, a.y1}, {a.x2, lv_coord_t(a.y1 + 30)}, {a.x1, lv_coord_t(a.y1 + 30)}};
    const lv_point_t low[] = {{a.x1, lv_coord_t(a.y1 + 30)}, {lv_coord_t(a.x1 + 214), lv_coord_t(a.y1 + 30)},
                              {lv_coord_t(a.x1 + 204), lv_coord_t(a.y1 + 38)}, {a.x1, lv_coord_t(a.y1 + 38)}};
    fillPoly(ctx, top, 4, lv_color_hex(0x060608), LV_OPA_90);
    fillPoly(ctx, low, 4, lv_color_hex(0x060608), LV_OPA_90);
    drawLine(ctx, a.x1, a.y1 + 38, a.x1 + 204, a.y1 + 38, col(kOrange), 2);
    drawLine(ctx, a.x1 + 204, a.y1 + 38, a.x1 + 214, a.y1 + 30, col(kOrange), 2);
    drawLine(ctx, a.x1 + 214, a.y1 + 30, a.x2, a.y1 + 30, col(kOrange), 2);
    if (logo) {
        const int xs[] = {8, 15, 22};
        const lv_opa_t opas[] = {110, 170, 255};
        for (int i = 0; i < 3; ++i) {
            const lv_point_t s[] = {{lv_coord_t(a.x1 + xs[i] + 5), lv_coord_t(a.y1 + 10)}, {lv_coord_t(a.x1 + xs[i] + 9), lv_coord_t(a.y1 + 10)},
                                    {lv_coord_t(a.x1 + xs[i] + 4), lv_coord_t(a.y1 + 27)}, {lv_coord_t(a.x1 + xs[i]), lv_coord_t(a.y1 + 27)}};
            fillPoly(ctx, s, 4, col(kOrange), opas[i]);
        }
    }
}

void hideToast(lv_timer_t *) {
    if (gToast) {
        lv_obj_add_flag(gToast, LV_OBJ_FLAG_HIDDEN);
    }
    gToastTimer = nullptr;
}

}  // namespace

int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

const char *modeName(uint8_t mode) {
    static const char *names[] = {"ECO", "SPORT", "RACE"};
    return names[mode > 2 ? 2 : mode];
}

lv_obj_t *shape(lv_obj_t *parent, int x, int y, int w, int h, const ShapeStyle &st) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    ShapeStyle *copy = static_cast<ShapeStyle *>(lv_mem_alloc(sizeof(ShapeStyle)));
    *copy = st;
    lv_obj_set_user_data(o, copy);
    lv_obj_add_event_cb(o, drawShape, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(o, freeUserData, LV_EVENT_DELETE, nullptr);
    return o;
}

ShapeStyle *shapeStyle(lv_obj_t *o) {
    return static_cast<ShapeStyle *>(lv_obj_get_user_data(o));
}

lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *text, int letterSpace) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, col(color), 0);
    if (letterSpace) {
        lv_obj_set_style_text_letter_space(l, letterSpace, 0);
    }
    lv_label_set_text(l, text);
    return l;
}

lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, const char *text, bool active, lv_event_cb_t cb,
                 void *user, uint32_t activeColor, const lv_font_t *font) {
    ShapeStyle st;
    st.shape = Shape::Para;
    st.skew = h > 30 ? 8 : 7;
    lv_obj_t *b = shape(parent, x, y, w, h, st);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *l = label(b, font, kGrey, text, 1);
    lv_obj_center(l);
    buttonSetActive(b, active, activeColor);
    if (cb) {
        lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    }
    return b;
}

void buttonSetActive(lv_obj_t *btn, bool active, uint32_t activeColor) {
    ShapeStyle *st = shapeStyle(btn);
    st->fill = active ? activeColor : 0x121317;
    st->fillOpa = active ? LV_OPA_COVER : LV_OPA_90;
    st->borderW = active ? 0 : 1;
    st->border = 0x464950;
    lv_obj_t *l = lv_obj_get_child(btn, 0);
    if (l) {
        lv_obj_set_style_text_color(l, col(active ? kInk : 0xAAAEB6), 0);
    }
    lv_obj_invalidate(btn);
}

lv_obj_t *icon(lv_obj_t *parent, Icon kind, int x, int y, int w, int h, uint32_t color) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    IconData *d = static_cast<IconData *>(lv_mem_alloc(sizeof(IconData)));
    d->kind = kind;
    d->color = color;
    d->level = 100;
    lv_obj_set_user_data(o, d);
    lv_obj_add_event_cb(o, drawIcon, LV_EVENT_DRAW_MAIN, nullptr);
    lv_obj_add_event_cb(o, freeUserData, LV_EVENT_DELETE, nullptr);
    return o;
}

void iconSet(lv_obj_t *o, uint32_t color, int level) {
    IconData *d = static_cast<IconData *>(lv_obj_get_user_data(o));
    if (d->color != color || d->level != level) {
        d->color = color;
        d->level = level;
        lv_obj_invalidate(o);
    }
}

lv_obj_t *newScreen() {
    static bool ready = false;
    if (!ready) {
        buildCarbon();
        ready = true;
    }
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_remove_style_all(scr);
    lv_obj_set_size(scr, 320, 480);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0A0B0D), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_img_src(scr, &gCarbon, 0);
    lv_obj_set_style_bg_img_tiled(scr, true, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    return scr;
}

TopBar topBar(lv_obj_t *scr, const char *title, lv_event_cb_t onBack) {
    TopBar tb{};
    lv_obj_t *bar = lv_obj_create(scr);
    lv_obj_remove_style_all(bar);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_size(bar, 320, 40);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_user_data(bar, title ? nullptr : reinterpret_cast<void *>(1));
    lv_obj_add_event_cb(bar, drawTopBar, LV_EVENT_DRAW_MAIN, nullptr);
    if (title) {
        lv_obj_t *back = lv_obj_create(bar);
        lv_obj_remove_style_all(back);
        lv_obj_set_pos(back, 0, 0);
        lv_obj_set_size(back, 200, 38);
        lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
        icon(back, Icon::Back, 10, 10, 13, 18, kOrange);
        tb.title = label(back, &apex_i22, kWhite, title, 1);
        lv_obj_set_pos(tb.title, 32, 6);
        if (onBack) {
            lv_obj_add_event_cb(back, onBack, LV_EVENT_CLICKED, nullptr);
        }
    } else {
        tb.title = label(bar, &apex_i22, kWhite, "DATUM-1", 1);
        lv_obj_set_pos(tb.title, 36, 6);
        if (onBack) {
            lv_obj_add_flag(tb.title, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_ext_click_area(tb.title, 12);
            lv_obj_add_event_cb(tb.title, onBack, LV_EVENT_CLICKED, nullptr);
        }
    }
    tb.bars = icon(bar, Icon::Bars, 224, 10, 18, 13, kWhite);
    tb.linkPct = label(bar, &apex_i16, kWhite, "--", 0);
    lv_obj_set_pos(tb.linkPct, 246, 8);
    tb.battery = icon(bar, Icon::Battery, 276, 11, 26, 12, kGreen);
    return tb;
}

void topBarUpdate(const TopBar &tb) {
    const app::LinkStats ls = app::linkStats();
    const app::Live l = app::live();
    const apex::Settings s = app::cfgGet();
    const int bars = ls.telemetryFresh ? clampi((ls.lq + 24) / 25, 1, 4) : 0;
    iconSet(tb.bars, ls.telemetryFresh ? kWhite : kRed, bars);
    char buf[12];
    if (ls.telemetryFresh) {
        snprintf(buf, sizeof(buf), "%d%%", ls.lq);
    } else {
        snprintf(buf, sizeof(buf), "--");
    }
    lv_label_set_text(tb.linkPct, buf);
    const int pct = apex::liionPercent(l.radioMv);
    const uint32_t c = l.radioMv < s.radioWarnMv ? kRed : (pct < 30 ? kAmber : kGreen);
    iconSet(tb.battery, c, pct);
}

void toast(const char *text, uint32_t color) {
    if (!gToast) {
        gToast = lv_label_create(lv_layer_top());
        lv_obj_set_style_text_font(gToast, &apex_i16, 0);
        lv_obj_set_style_bg_color(gToast, lv_color_hex(0x16171B), 0);
        lv_obj_set_style_bg_opa(gToast, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_hor(gToast, 12, 0);
        lv_obj_set_style_pad_ver(gToast, 6, 0);
        lv_obj_set_style_border_width(gToast, 1, 0);
        lv_obj_set_style_radius(gToast, 3, 0);
    }
    lv_obj_set_style_text_color(gToast, col(color), 0);
    lv_obj_set_style_border_color(gToast, col(color), 0);
    lv_label_set_text(gToast, text);
    lv_obj_clear_flag(gToast, LV_OBJ_FLAG_HIDDEN);
    lv_obj_align(gToast, LV_ALIGN_BOTTOM_MID, 0, -52);
    if (gToastTimer) {
        lv_timer_del(gToastTimer);
    }
    gToastTimer = lv_timer_create(hideToast, 2200, nullptr);
    lv_timer_set_repeat_count(gToastTimer, 1);
}

namespace {
// il cambio di schermata avviene dopo l'evento in corso: chi ha generato il tocco non viene eliminato sotto i piedi
void loadLater(void *target) {
    lv_obj_t *scr = static_cast<lv_obj_t *>(target);
    lv_obj_t *current = lv_scr_act();
    if (current == scr) {
        return;
    }
    lv_scr_load(scr);
    if (current && current != gMain) {
        lv_obj_del(current);
    }
}
}  // namespace

void go(lv_obj_t *scr) {
    if (!gMain) {
        gMain = mainScreen();
    }
    lv_async_call(loadLater, scr);
}

void showMain() {
    app::setMenuLock(false);
    if (!gMain) {
        gMain = mainScreen();
    }
    go(gMain);
}

}  // namespace ui

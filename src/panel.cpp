#include "panel.h"
#include <Arduino.h>
#include <stdio.h>
#include "ui_common.h"

static const int32_t MARGIN = 14;
static const int32_t BUTTON_GAP = 12;

static void step_label(char *buf, size_t n, int amount) {
    int a = amount < 0 ? -amount : amount;
    if (a == 1) snprintf(buf, n, "%s", amount < 0 ? MINUS_SIGN : "+");
    else snprintf(buf, n, "%s%d", amount < 0 ? MINUS_SIGN : "+", a);
}

void panel_build(Panel &p, lv_obj_t *parent, const PanelSpec &s) {
    p.root = make_box(parent);
    lv_obj_set_size(p.root, s.w, s.h);
    lv_obj_add_flag(p.root, LV_OBJ_FLAG_CLICKABLE);

    int32_t bh = (s.h - 2 * MARGIN - (s.nsteps - 1) * BUTTON_GAP) / s.nsteps;
    for (int i = 0; i < s.nsteps; i++) {
        int32_t y = MARGIN + i * (bh + BUTTON_GAP);
        const lv_font_t *font = s.steps[i] == 1 ? font_bold(96) : font_bold(36);
        char text[16];
        step_label(text, sizeof text, -s.steps[i]);
        p.minus[i] = make_step_button(p.root, text, s.button_w, bh, s.on_step, step_data(s.index, -s.steps[i]), font);
        lv_obj_align(p.minus[i], LV_ALIGN_TOP_LEFT, MARGIN, y);
        step_label(text, sizeof text, s.steps[i]);
        p.plus[i] = make_step_button(p.root, text, s.button_w, bh, s.on_step, step_data(s.index, s.steps[i]), font);
        lv_obj_align(p.plus[i], LV_ALIGN_TOP_RIGHT, -MARGIN, y);
    }
    for (int i = s.nsteps; i < PANEL_MAX_STEPS; i++) p.minus[i] = p.plus[i] = nullptr;

    p.number = make_label(p.root, font_bold(120), lv_color_white());
    lv_obj_align(p.number, LV_ALIGN_CENTER, 0, -10);

    p.delta = make_label(p.root, font_bold(36), lv_color_white());
    lv_obj_align(p.delta, LV_ALIGN_TOP_RIGHT, -(s.button_w + 2 * MARGIN), 12);
    lv_obj_add_flag(p.delta, LV_OBJ_FLAG_HIDDEN);

    // Captions only show in views without badges, so they share the badges' spot.
    p.caption = make_title(p.root, "");
    lv_obj_align(p.caption, LV_ALIGN_BOTTOM_MID, 0, -(ACCENT_W + 14));
    lv_obj_add_flag(p.caption, LV_OBJ_FLAG_HIDDEN);

    p.info = make_box(p.root);
    lv_obj_set_size(p.info, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(p.info, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(p.info, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(p.info, 22, 0);
    lv_obj_align(p.info, LV_ALIGN_BOTTOM_MID, 0, -(ACCENT_W + 8));
}

void panel_set_number(Panel &p, int value, const lv_font_t *font, lv_color_t color) {
    set_font(p.number, font);
    set_text_color(p.number, color);
    set_text_fmt(p.number, "%d", value);
}

void panel_set_delta(Panel &p, int delta) {
    show(p.delta, delta != 0);
    if (delta == 0) return;
    if (delta < 0) set_text_fmt(p.delta, MINUS_SIGN "%d", -delta);
    else set_text_fmt(p.delta, "+%d", delta);
}

void panel_set_caption(Panel &p, const char *text, lv_color_t color) {
    show(p.caption, text != nullptr);
    if (!text) return;
    set_text(p.caption, text);
    set_text_color(p.caption, color);
}

lv_obj_t *make_poison_badge(lv_obj_t *parent, int text_px) {
    lv_obj_t *row = make_box(parent);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 6, 0);
    lv_obj_t *drop = lv_image_create(row);
    lv_image_set_src(drop, &poison_drop);
    lv_obj_set_style_image_recolor_opa(drop, LV_OPA_COVER, 0);
    make_label(row, font_bold(text_px), COLOR_POISON);
    lv_obj_add_flag(row, LV_OBJ_FLAG_HIDDEN);
    return row;
}

void set_poison_badge(lv_obj_t *badge, int poison, lv_color_t color) {
    show(badge, poison > 0);
    if (poison <= 0) return;
    lv_obj_t *drop = lv_obj_get_child(badge, 0);
    if (!lv_color_eq(lv_obj_get_style_image_recolor(drop, 0), color)) lv_obj_set_style_image_recolor(drop, color, 0);
    lv_obj_t *label = lv_obj_get_child(badge, 1);
    set_text_color(label, color);
    set_text_fmt(label, "%d", poison);
}

void deltas_add(Deltas &d, int player, int change) {
    d.value[player] += change;
    d.last_ms[player] = millis();
}

unsigned deltas_expire(Deltas &d, int players) {
    unsigned cleared = 0;
    uint32_t now = millis();
    for (int i = 0; i < players; i++) {
        if (d.value[i] != 0 && now - d.last_ms[i] >= DELTA_HIDE_MS) {
            d.value[i] = 0;
            cleared |= 1u << i;
        }
    }
    return cleared;
}

void deltas_clear(Deltas &d) {
    for (int &v : d.value) v = 0;
}

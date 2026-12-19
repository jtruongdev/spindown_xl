#pragma once
#include <lvgl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "fonts.h"

// Shared look and helpers for the screens.

static const lv_color_t COLOR_BG = lv_color_hex(0x000000);
static const lv_color_t COLOR_SELECTED = lv_color_hex(0x3A3A3A);
static const lv_color_t COLOR_DIVIDER = lv_color_hex(0x2A2A2A);
static const lv_color_t COLOR_BUTTON = lv_color_hex(0x1C1C1C);
static const lv_color_t COLOR_BUTTON_PRESSED = lv_color_hex(0x444444);
static const lv_color_t COLOR_DIM = lv_color_hex(0x8A9199);
static const lv_color_t COLOR_DEAD = lv_color_hex(0x555555);  // number and accent of a player who is out
static const lv_color_t COLOR_POISON = lv_color_hex(0x8BE04E);

static const int32_t SCREEN_W = 800;
static const int32_t SCREEN_H = 480;
static const int32_t ACCENT_W = 8;        // coloured bar along a player's edge of the screen
static const int32_t DIVIDER_GAP = 4;     // between the players' areas
static const int32_t CENTER_BUTTON = 64;  // the menu button in the middle of the screen

// How long the change indicator stays up after the last tap on a player's buttons. Taps on
// one player within this time are one change in the life history.
static const uint32_t DELTA_HIDE_MS = 2000;

// A plain object with no theme styling, not clickable or scrollable.
static inline lv_obj_t *make_box(lv_obj_t *parent) {
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static inline lv_obj_t *make_rect(lv_obj_t *parent, int32_t w, int32_t h, lv_color_t color) {
    lv_obj_t *o = make_box(parent);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
}

// A hidden, full-screen black page that takes the taps meant for whatever is under it.
static inline lv_obj_t *make_screen(lv_obj_t *parent) {
    lv_obj_t *s = make_rect(parent, SCREEN_W, SCREEN_H, COLOR_BG);
    lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
    return s;
}

static inline lv_obj_t *make_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color) {
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, color, 0);
    return l;
}

// Spaced-out capitals in grey, for page titles.
static inline lv_obj_t *make_title(lv_obj_t *parent, const char *text) {
    lv_obj_t *t = make_label(parent, &lv_font_montserrat_20, COLOR_DIM);
    lv_obj_set_style_text_letter_space(t, 2, 0);
    lv_label_set_text(t, text);
    return t;
}

// A rounded button with a text label (the button's first child).
static inline lv_obj_t *make_button(lv_obj_t *parent, const char *text, int32_t w, int32_t h,
                                    lv_event_cb_t cb, void *user_data = nullptr,
                                    const lv_font_t *font = &lv_font_montserrat_28) {
    lv_obj_t *btn = make_rect(parent, w, h, COLOR_BUTTON);
    lv_obj_set_style_radius(btn, h < 80 ? h / 2 : 24, 0);
    lv_obj_set_style_bg_color(btn, COLOR_BUTTON_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, COLOR_DIVIDER, 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    if (cb) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user_data);

    lv_obj_t *label = make_label(btn, font, lv_color_white());
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return btn;
}

// A − or + button: one step per tap, and repeating while held.
static inline lv_obj_t *make_step_button(lv_obj_t *parent, const char *text, int32_t w, int32_t h,
                                         lv_event_cb_t cb, void *user_data, const lv_font_t *font) {
    lv_obj_t *btn = make_button(parent, text, w, h, nullptr, nullptr, font);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_SHORT_CLICKED, user_data);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_LONG_PRESSED, user_data);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_LONG_PRESSED_REPEAT, user_data);
    return btn;
}

static inline lv_obj_t *button_label(lv_obj_t *btn) {
    return lv_obj_get_child(btn, 0);
}

// Turns an object (and everything in it) upside down, for a player across the table.
// Setting a style redraws the whole object, which is slow for a turned one, so this only
// touches the style when the orientation changes.
static inline void set_flipped(lv_obj_t *o, bool flipped) {
    int32_t rotation = flipped ? 1800 : 0;
    if (lv_obj_get_style_transform_rotation(o, 0) == rotation) return;
    lv_obj_set_style_transform_pivot_x(o, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(o, LV_PCT(50), 0);
    lv_obj_set_style_transform_rotation(o, rotation, 0);
}

// Style setters that skip the redraw when nothing changes; screens re-render on every tap.
static inline void set_bg(lv_obj_t *o, lv_color_t c) {
    if (!lv_color_eq(lv_obj_get_style_bg_color(o, 0), c)) lv_obj_set_style_bg_color(o, c, 0);
}
static inline void set_text_color(lv_obj_t *o, lv_color_t c) {
    if (!lv_color_eq(lv_obj_get_style_text_color(o, 0), c)) lv_obj_set_style_text_color(o, c, 0);
}
static inline void set_font(lv_obj_t *o, const lv_font_t *f) {
    if (lv_obj_get_style_text_font(o, 0) != f) lv_obj_set_style_text_font(o, f, 0);
}

// lv_label_set_text redraws even when the text is the same.
static inline void set_text(lv_obj_t *label, const char *text) {
    if (strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}
static inline void set_text_fmt(lv_obj_t *label, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static inline void set_text_fmt(lv_obj_t *label, const char *fmt, ...) {
    char buf[48];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    set_text(label, buf);
}

static inline void show(lv_obj_t *o, bool visible) {
    if (visible == !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
    if (visible) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

// Button data packing a player (or slot) and a signed amount into one pointer.
static inline void *step_data(int index, int amount) {
    return (void *)(intptr_t)((index << 16) | (amount & 0xFFFF));
}
static inline int step_index(lv_event_t *e) {
    return (int)((intptr_t)lv_event_get_user_data(e) >> 16);
}
static inline int step_amount(lv_event_t *e) {
    return (int16_t)((intptr_t)lv_event_get_user_data(e) & 0xFFFF);
}

static inline int clampi(int v, int lo, int hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

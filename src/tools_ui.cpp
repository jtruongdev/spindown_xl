#include "tools_ui.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "ui_common.h"

static const int32_t HEADER_H = 92;    // title, Reset and the close button
static const int32_t HEADER_BUTTON_W = 150;
static const int32_t HEADER_BUTTON_H = 60;
static const int32_t CLOSE_SPACE = 96;  // the app's close button sits in the top-right corner

// ---- Tile rows: one count per tile, each with − and + buttons ----

struct Segment {
    const char *name;
    lv_color_t color;
};

static const int MAX_SEGMENTS = 6;

struct Tiles {
    const Segment *segs;
    int n;
    int max;
    int number_px;
    int counts[MAX_SEGMENTS];
    lv_obj_t *screen;
    lv_obj_t *numbers[MAX_SEGMENTS];
};

// Mana: white, blue, black, red, green and colourless.
static const Segment MANA[] = {
    {"W", lv_color_hex(0xFFF4C7)}, {"U", lv_color_hex(0x3B8FE0)}, {"B", lv_color_hex(0x9D7FB5)},
    {"R", lv_color_hex(0xE5483A)}, {"G", lv_color_hex(0x3BAA5C)}, {"C", lv_color_hex(0xBDBDBD)},
};

enum { TOKENS_TAPPED, TOKENS_SICK, TOKENS_UNTAPPED };
static const Segment TOKENS[] = {
    {"Tapped", lv_color_hex(0x7A8CA5)},
    {"Summoning sick", lv_color_hex(0xF5A623)},
    {"Untapped", lv_color_hex(0x4CC26B)},
};

static Tiles mana = {MANA, 6, 99, 96};
static Tiles tokens = {TOKENS, 3, 999, 120};

// ---- Scute Swarm: one count, doubled by a button ----

static const int SCUTE_MAX = 999999;
static const lv_color_t COLOR_SCUTE = lv_color_hex(0x8FBF3F);
static int scute_count;
static lv_obj_t *scute_screen;
static lv_obj_t *scute_number;

static Tool current = TOOL_NONE;

static void render_tiles(Tiles &t) {
    for (int i = 0; i < t.n; i++) set_text_fmt(t.numbers[i], "%d", t.counts[i]);
}

static void on_tile_step(lv_event_t *e) {
    Tiles &t = current == TOOL_MANA ? mana : tokens;
    int i = step_index(e);
    t.counts[i] = clampi(t.counts[i] + step_amount(e), 0, t.max);
    render_tiles(t);
}

static void render_scute() {
    char buf[12];
    snprintf(buf, sizeof buf, "%d", scute_count);
    size_t digits = strlen(buf);
    set_font(scute_number, font_bold(digits <= 3 ? 190 : digits <= 4 ? 160 : 120));
    set_text(scute_number, buf);
}

static void on_scute_step(lv_event_t *e) {
    scute_count = clampi(scute_count + step_amount(e), 0, SCUTE_MAX);
    render_scute();
}

static void on_double(lv_event_t *) {
    scute_count = scute_count > SCUTE_MAX / 2 ? SCUTE_MAX : scute_count * 2;
    render_scute();
}

// Start of your turn: everything untaps and summoning sickness wears off.
static void on_new_turn(lv_event_t *) {
    int &untapped = tokens.counts[TOKENS_UNTAPPED];
    untapped = clampi(untapped + tokens.counts[TOKENS_TAPPED] + tokens.counts[TOKENS_SICK], 0, tokens.max);
    tokens.counts[TOKENS_TAPPED] = tokens.counts[TOKENS_SICK] = 0;
    render_tiles(tokens);
}

static void reset_tiles(Tiles &t) {
    for (int &c : t.counts) c = 0;
    render_tiles(t);
}

static void on_reset(lv_event_t *) {
    if (current == TOOL_MANA) reset_tiles(mana);
    else if (current == TOOL_TOKENS) reset_tiles(tokens);
    else if (current == TOOL_SCUTE) {
        scute_count = 0;
        render_scute();
    }
}

// A tool screen with its title on the left and a Reset button by the close button.
static lv_obj_t *make_tool_screen(lv_obj_t *parent, const char *title, lv_color_t color) {
    lv_obj_t *s = make_screen(parent);
    lv_obj_t *t = make_title(s, title);
    lv_obj_set_style_text_color(t, color, 0);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_28, 0);
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 28, (HEADER_H - 28) / 2);
    lv_obj_t *reset = make_button(s, "Reset", HEADER_BUTTON_W, HEADER_BUTTON_H, on_reset);
    lv_obj_align(reset, LV_ALIGN_TOP_RIGHT, -CLOSE_SPACE, (HEADER_H - HEADER_BUTTON_H) / 2);
    return s;
}

static void build_tiles(lv_obj_t *parent, Tiles &t, const char *title) {
    t.screen = make_tool_screen(parent, title, COLOR_DIM);
    const int32_t gap = 10, margin = 10;
    int32_t w = (SCREEN_W - 2 * margin - (t.n - 1) * gap) / t.n;
    int32_t h = SCREEN_H - HEADER_H - margin;
    int32_t bw = (w - 3 * 8) / 2;
    for (int i = 0; i < t.n; i++) {
        lv_color_t c = t.segs[i].color;
        lv_obj_t *tile = make_rect(t.screen, w, h, COLOR_BG);
        lv_obj_set_pos(tile, margin + i * (w + gap), HEADER_H);
        lv_obj_set_style_radius(tile, 18, 0);
        lv_obj_set_style_border_width(tile, 3, 0);
        lv_obj_set_style_border_color(tile, c, 0);

        lv_obj_t *name = make_label(tile, t.n > 3 ? font_bold(40) : &lv_font_montserrat_28, c);
        lv_label_set_text(name, t.segs[i].name);
        lv_obj_align(name, LV_ALIGN_TOP_MID, 0, 14);

        t.numbers[i] = make_label(tile, font_bold(t.number_px), lv_color_white());
        lv_obj_align(t.numbers[i], LV_ALIGN_CENTER, 0, -30);

        lv_obj_t *minus = make_step_button(tile, MINUS_SIGN, bw, 110, on_tile_step, step_data(i, -1), font_bold(60));
        lv_obj_align(minus, LV_ALIGN_BOTTOM_LEFT, 8, -8);
        lv_obj_t *plus = make_step_button(tile, "+", bw, 110, on_tile_step, step_data(i, 1), font_bold(60));
        lv_obj_align(plus, LV_ALIGN_BOTTOM_RIGHT, -8, -8);
    }
    render_tiles(t);
}

static void build_scute(lv_obj_t *parent) {
    scute_screen = make_tool_screen(parent, "SCUTE SWARM", COLOR_SCUTE);
    scute_number = make_label(scute_screen, font_bold(190), lv_color_white());
    lv_obj_align(scute_number, LV_ALIGN_CENTER, 0, -40);

    lv_obj_t *minus = make_step_button(scute_screen, MINUS_SIGN, 200, 120, on_scute_step, step_data(0, -1), font_bold(72));
    lv_obj_align(minus, LV_ALIGN_BOTTOM_LEFT, 16, -16);
    lv_obj_t *dbl = make_button(scute_screen, "Double", 336, 120, on_double, nullptr, font_bold(48));
    lv_obj_set_style_border_color(dbl, COLOR_SCUTE, 0);
    lv_obj_set_style_text_color(button_label(dbl), COLOR_SCUTE, 0);
    lv_obj_align(dbl, LV_ALIGN_BOTTOM_MID, 0, -16);
    lv_obj_t *plus = make_step_button(scute_screen, "+", 200, 120, on_scute_step, step_data(0, 1), font_bold(72));
    lv_obj_align(plus, LV_ALIGN_BOTTOM_RIGHT, -16, -16);
    render_scute();
}

static lv_obj_t *screen_of(Tool t) {
    switch (t) {
        case TOOL_MANA: return mana.screen;
        case TOOL_SCUTE: return scute_screen;
        case TOOL_TOKENS: return tokens.screen;
        default: return nullptr;
    }
}

void tools_ui_init(lv_obj_t *parent) {
    build_tiles(parent, mana, "MANA");
    build_tiles(parent, tokens, "TOKENS");
    lv_obj_t *new_turn = make_button(tokens.screen, "New turn", 190, HEADER_BUTTON_H, on_new_turn);
    lv_obj_align(new_turn, LV_ALIGN_TOP_RIGHT, -(CLOSE_SPACE + HEADER_BUTTON_W + 16), (HEADER_H - HEADER_BUTTON_H) / 2);
    build_scute(parent);
}

void tools_ui_open(Tool tool) {
    tools_ui_close();
    current = tool;
    if (lv_obj_t *s = screen_of(tool)) lv_obj_remove_flag(s, LV_OBJ_FLAG_HIDDEN);
}

void tools_ui_close() {
    if (lv_obj_t *s = screen_of(current)) lv_obj_add_flag(s, LV_OBJ_FLAG_HIDDEN);
    current = TOOL_NONE;
}

Tool tools_ui_current() {
    return current;
}

void tools_ui_reset_all() {
    reset_tiles(mana);
    reset_tiles(tokens);
    scute_count = 0;
    render_scute();
}

// Magic, one player (Commander, 40 life): your life across the top, and a row of tiles under
// it for the commander damage taken from each of four commanders (yours included) and poison.
#include <Arduino.h>
#include "history.h"
#include "mtg.h"
#include "panel.h"
#include "ui_common.h"

static const int COMMANDERS = 4;
static const int TILES = COMMANDERS + 1;  // the last tile is poison
static const int TILE_POISON = COMMANDERS;
static const int32_t LIFE_H = 206;        // life row, above the menu button
static const int32_t TILE_Y = 280;
static const int32_t TILE_W = 148;
static const int32_t TILE_H = 182;
static const int32_t TILE_GAP = 10;
static const int32_t TILE_BUTTON_W = 62;
static const int32_t TILE_BUTTON_H = 76;

static const lv_color_t ACCENT = COLOR_PURPLE;
static const lv_color_t COMMANDER_COLORS[COMMANDERS] = {COLOR_YELLOW, COLOR_TEAL, COLOR_PINK, COLOR_PURPLE};

static int life;
static int commander[COMMANDERS];
static int poison;
static Deltas deltas;  // slot 0: life
static History history;

static Panel life_panel;
static lv_obj_t *accent;
static lv_obj_t *tile_numbers[TILES];

static bool is_dead() {
    if (life <= 0 || poison >= POISON_LETHAL) return true;
    for (int dmg : commander)
        if (dmg >= COMMANDER_LETHAL) return true;
    return false;
}

static void render() {
    bool dead = is_dead();
    set_bg(accent, dead ? COLOR_DEAD : ACCENT);
    panel_set_number(life_panel, life, font_bold(life < 100 ? 190 : 150), dead ? COLOR_DEAD : lv_color_white());
    panel_set_delta(life_panel, deltas.value[0]);
    for (int t = 0; t < TILES; t++)
        set_text_fmt(tile_numbers[t], "%d", t == TILE_POISON ? poison : commander[t]);
}

static void change_life(int change) {
    int l = clampi(life + change, 0, LIFE_MAX);
    if (l == life) return;
    deltas_add(deltas, 0, l - life);
    history_add(history, 0, l - life, l);
    life = l;
}

static void on_life_step(lv_event_t *e) {
    change_life(step_amount(e));
    render();
}

static void on_tile_step(lv_event_t *e) {
    int t = step_index(e), amount = step_amount(e);
    if (t == TILE_POISON) {
        poison = clampi(poison + amount, 0, POISON_MAX);
    } else {
        // Commander damage is also life loss.
        int d = clampi(commander[t] + amount, 0, COMMANDER_MAX);
        int change = d - commander[t];
        commander[t] = d;
        change_life(-change);
    }
    render();
}

static void expire(lv_timer_t *) {
    if (!deltas_expire(deltas, 1)) return;
    history_close(history, 0);
    render();
}

void mtg1_build(lv_obj_t *screen) {
    panel_build(life_panel, screen, {SCREEN_W, LIFE_H, 180, 0, {1}, 1, on_life_step});
    lv_obj_align(life_panel.root, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_align(life_panel.number, LV_ALIGN_CENTER, 0, 0);

    // Tiles: commander damage from each commander in its colour, then poison in green.
    int32_t left = (SCREEN_W - TILES * TILE_W - (TILES - 1) * TILE_GAP) / 2;
    for (int t = 0; t < TILES; t++) {
        bool is_poison = t == TILE_POISON;
        lv_color_t c = is_poison ? COLOR_POISON : COMMANDER_COLORS[t];
        lv_obj_t *tile = make_rect(screen, TILE_W, TILE_H, COLOR_BG);
        lv_obj_set_pos(tile, left + t * (TILE_W + TILE_GAP), TILE_Y);
        lv_obj_set_style_radius(tile, 18, 0);
        lv_obj_set_style_border_width(tile, 3, 0);
        lv_obj_set_style_border_color(tile, c, 0);

        lv_obj_t *top = make_box(tile);
        lv_obj_set_size(top, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(top, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(top, 6, 0);
        lv_obj_align(top, LV_ALIGN_TOP_MID, 0, 10);
        if (is_poison) {
            lv_obj_t *drop = lv_image_create(top);
            lv_image_set_src(drop, &poison_drop);
            lv_obj_set_style_image_recolor_opa(drop, LV_OPA_COVER, 0);
            lv_obj_set_style_image_recolor(drop, c, 0);
        }
        tile_numbers[t] = make_label(top, font_bold(64), c);

        lv_obj_t *minus = make_step_button(tile, MINUS_SIGN, TILE_BUTTON_W, TILE_BUTTON_H, on_tile_step,
                                           step_data(t, -1), font_bold(52));
        lv_obj_align(minus, LV_ALIGN_BOTTOM_LEFT, 6, -6);
        lv_obj_t *plus = make_step_button(tile, "+", TILE_BUTTON_W, TILE_BUTTON_H, on_tile_step,
                                          step_data(t, 1), font_bold(52));
        lv_obj_align(plus, LV_ALIGN_BOTTOM_RIGHT, -6, -6);
    }

    accent = make_rect(screen, SCREEN_W, ACCENT_W, ACCENT);
    lv_obj_align(accent, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_timer_create(expire, 200, nullptr);
    mtg1_new_game();
}

void mtg1_new_game() {
    life = COMMANDER_LIFE;
    poison = 0;
    for (int &dmg : commander) dmg = 0;
    deltas_clear(deltas);
    history_clear(history);
    render();
}

void mtg1_show_history() {
    deltas_clear(deltas);
    history.open = false;
    render();
    history_screen_show(history, 1, &ACCENT);
}

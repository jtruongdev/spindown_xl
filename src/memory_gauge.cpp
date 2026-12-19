// Digimon Card Game memory gauge, from github.com/jtruongdev/memory_gauge.
// Memory runs from 10 on Player 1's side (left, blue), through 0, to 10 on Player 2's side
// (right, red). Tap a spot on the track to move memory there, or use the arrow buttons.
#include <Arduino.h>
#include <stdlib.h>
#include "games.h"
#include "ui_common.h"

static const lv_color_t COLOR_P1 = PLAYER_COLORS[0];
static const lv_color_t COLOR_P2 = PLAYER_COLORS[1];

static const int CELLS = 2 * MEMORY_LIMIT + 1;
static const int32_t CELL_W = 36;
static const int32_t CELL_H = 84;
static const int32_t CELL_GAP = 0;
static const int32_t TRACK_Y = 286;
static const int32_t NUMBER_Y = 100;
static const int32_t ACCENT_H = 8;     // bar along the bottom edge in the active side's colour  // centre of the big number, above the menu button

static int memory = 0;
static int pending_delta = 0;  // net change in the current action
static uint32_t last_change_ms = 0;

// Turn tracking. Whose turn it is follows which side memory is on; 0 means not yet known.
static int active = 0;  // -1 = Player 1, +1 = Player 2
static int turn = 1;    // every turn in the game: 1 = first player's first turn, 2 = second player's first
// Changes in a row (without a pause of DELTA_HIDE_MS) are one action: it can pass the turn at most once.
static bool in_action = false;
static int action_start_active, action_start_turn;

static lv_obj_t *number_label;
static lv_obj_t *delta_label;
static lv_obj_t *turn_label;
static lv_obj_t *cells[CELLS];
static lv_obj_t *cell_labels[CELLS];
static lv_obj_t *accent_left, *accent_right;

static lv_color_t side_color(int m) {
    return m < 0 ? COLOR_P1 : m > 0 ? COLOR_P2 : lv_color_white();
}

static void render() {
    // Both halves in the active side's colour; half blue, half red at 0.
    set_bg(accent_left, memory > 0 ? COLOR_P2 : COLOR_P1);
    set_bg(accent_right, memory < 0 ? COLOR_P1 : COLOR_P2);
    set_text_fmt(number_label, "%d", abs(memory));
    set_text_color(number_label, side_color(memory));

    for (int c = 0; c < CELLS; c++) {
        int m = c - MEMORY_LIMIT;
        bool here = m == memory;
        set_bg(cells[c], here ? side_color(m) : COLOR_BG);
        set_text_color(cell_labels[c], here ? (m == 0 ? COLOR_BG : lv_color_white()) : side_color(m));
    }

    // Each player's own turn count: turns 1 and 2 are both players' first turn.
    if (active == 0) {
        set_text_fmt(turn_label, "TURN %d", (turn + 1) / 2);
        set_text_color(turn_label, lv_color_white());
    } else {
        set_text_fmt(turn_label, "PLAYER %d   TURN %d", active < 0 ? 1 : 2, (turn + 1) / 2);
        set_text_color(turn_label, side_color(active));
    }

    // Change indicator: "+N" right of the number, "-N" left of it.
    show(delta_label, pending_delta != 0);
    if (pending_delta != 0) {
        if (pending_delta < 0) set_text_fmt(delta_label, MINUS_SIGN "%d", -pending_delta);
        else set_text_fmt(delta_label, "+%d", pending_delta);
        lv_obj_align(delta_label, LV_ALIGN_TOP_MID, pending_delta > 0 ? 170 : -170, NUMBER_Y - 70);
    }
}

static void set_memory(int target) {
    int m = clampi(target, -MEMORY_LIMIT, MEMORY_LIMIT);
    if (m == memory) return;
    if (!in_action) {
        in_action = true;
        action_start_active = active;
        action_start_turn = turn;
    }
    pending_delta += m - memory;
    memory = m;
    last_change_ms = millis();

    // Memory on the other player's side passes the turn. Returning to the starting side (or 0)
    // within the same action undoes it.
    int side = (memory > 0) - (memory < 0);
    if (side == 0 || side == action_start_active) {
        active = action_start_active;
        turn = action_start_turn;
    } else {
        active = side;
        turn = action_start_turn + 1;
    }
    render();
}

static void on_cell(lv_event_t *e) {
    set_memory((int)(intptr_t)lv_event_get_user_data(e));
}

static void on_arrow(lv_event_t *e) {
    set_memory(memory + step_amount(e));
}

static void expire(lv_timer_t *) {
    if (!in_action || millis() - last_change_ms < DELTA_HIDE_MS) return;
    in_action = false;
    pending_delta = 0;
    render();
}

void memory_gauge_build(lv_obj_t *screen) {
    number_label = make_label(screen, font_bold(190), lv_color_white());
    lv_obj_align(number_label, LV_ALIGN_CENTER, 0, NUMBER_Y - SCREEN_H / 2);
    delta_label = make_label(screen, font_bold(40), lv_color_white());

    // Arrows: toward Player 1 on the left, toward Player 2 on the right.
    lv_obj_t *left = make_step_button(screen, LV_SYMBOL_LEFT, 180, 180, on_arrow, step_data(0, -1), &lv_font_montserrat_48);
    lv_obj_align(left, LV_ALIGN_TOP_LEFT, 16, 14);
    lv_obj_set_style_bg_color(left, tint(COLOR_P1, TINT_BUTTON), 0);
    lv_obj_set_style_bg_color(left, tint(COLOR_P1, TINT_PRESSED), LV_STATE_PRESSED);
    lv_obj_t *right = make_step_button(screen, LV_SYMBOL_RIGHT, 180, 180, on_arrow, step_data(0, 1), &lv_font_montserrat_48);
    lv_obj_align(right, LV_ALIGN_TOP_RIGHT, -16, 14);
    lv_obj_set_style_bg_color(right, tint(COLOR_P2, TINT_BUTTON), 0);
    lv_obj_set_style_bg_color(right, tint(COLOR_P2, TINT_PRESSED), LV_STATE_PRESSED);

    // The track: 10 ... 1 0 1 ... 10.
    int32_t track_w = CELLS * CELL_W + (CELLS - 1) * CELL_GAP;
    int32_t x0 = (SCREEN_W - track_w) / 2;
    for (int c = 0; c < CELLS; c++) {
        int m = c - MEMORY_LIMIT;
        lv_obj_t *cell = make_rect(screen, CELL_W, CELL_H, COLOR_BG);
        lv_obj_set_pos(cell, x0 + c * (CELL_W + CELL_GAP), TRACK_Y);
        lv_obj_set_style_radius(cell, 8, 0);
        lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(cell, on_cell, LV_EVENT_PRESSED, (void *)(intptr_t)m);
        cell_labels[c] = make_label(cell, font_bold(m == 0 ? 30 : 24), side_color(m));
        lv_label_set_text_fmt(cell_labels[c], "%d", abs(m));
        lv_obj_center(cell_labels[c]);
        cells[c] = cell;
    }
    lv_obj_t *p1 = make_title(screen, "PLAYER 1");
    lv_obj_set_style_text_color(p1, COLOR_P1, 0);
    lv_obj_align(p1, LV_ALIGN_TOP_LEFT, x0, TRACK_Y + CELL_H + 10);
    lv_obj_t *p2 = make_title(screen, "PLAYER 2");
    lv_obj_set_style_text_color(p2, COLOR_P2, 0);
    lv_obj_align(p2, LV_ALIGN_TOP_RIGHT, -x0, TRACK_Y + CELL_H + 10);

    turn_label = make_label(screen, font_bold(30), lv_color_white());
    lv_obj_set_style_text_letter_space(turn_label, 2, 0);
    lv_obj_align(turn_label, LV_ALIGN_BOTTOM_MID, 0, -28);

    accent_left = make_rect(screen, SCREEN_W / 2, ACCENT_H, COLOR_P1);
    lv_obj_align(accent_left, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    accent_right = make_rect(screen, SCREEN_W / 2, ACCENT_H, COLOR_P2);
    lv_obj_align(accent_right, LV_ALIGN_BOTTOM_RIGHT, 0, 0);

    lv_timer_create(expire, 200, nullptr);
    memory_gauge_reset();
}

void memory_gauge_reset() {
    memory = 0;
    pending_delta = 0;
    active = 0;
    turn = 1;
    in_action = false;
    render();
}

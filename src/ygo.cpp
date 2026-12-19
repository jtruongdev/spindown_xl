// Yu-Gi-Oh!, two players, in portrait: Life Points, half the screen each, the top half upside
// down. Player 1 (blue) has the bottom half and player 2 (red) the top. Under each total,
// buttons for 1000 and 100 LP: take away on the left, add on the right.
#include <Arduino.h>
#include "games.h"
#include "history.h"
#include "panel.h"
#include "ui_common.h"

static const int PLAYERS = 2;
static const int32_t HALF_H = (PORTRAIT_H - DIVIDER_GAP) / 2;
static const lv_color_t COLORS[PLAYERS] = {lv_color_hex(0x4C8DF6), lv_color_hex(0xE5483A)};

struct Player {
    int lp;
    Panel panel;
    lv_obj_t *accent;
};

static Player players[PLAYERS];
static Deltas deltas;
static History history;

static void render() {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        bool out = p.lp <= 0;
        set_bg(p.accent, out ? COLOR_DEAD : COLORS[i]);
        panel_set_number(p.panel, p.lp, font_bold(p.lp < 10000 ? 120 : 100), out ? COLOR_DEAD : lv_color_white());
        panel_set_delta(p.panel, deltas.value[i]);
    }
}

static void on_step(lv_event_t *e) {
    int i = step_index(e);
    Player &p = players[i];
    int lp = clampi(p.lp + step_amount(e), 0, YGO_MAX_LP);
    int change = lp - p.lp;
    if (change == 0) return;
    p.lp = lp;
    deltas_add(deltas, i, change);
    history_add(history, i, change, lp);
    render();
}

static void expire(lv_timer_t *) {
    unsigned cleared = deltas_expire(deltas, PLAYERS);
    if (!cleared) return;
    for (int i = 0; i < PLAYERS; i++)
        if (cleared & (1u << i)) history_close(history, i);
    render();
}

void ygo_build(lv_obj_t *screen) {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        bool top = i == 1;
        panel_build(p.panel, screen, {PORTRAIT_W, HALF_H, 190, i, {YGO_BIG_STEP, YGO_SMALL_STEP}, 2, on_step, true});
        lv_obj_align(p.panel.root, top ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, 0);
        set_flipped(p.panel.root, top);
        p.accent = make_rect(screen, PORTRAIT_W, ACCENT_W, COLORS[i]);
        lv_obj_align(p.accent, top ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, 0);
    }
    lv_obj_t *divider = make_rect(screen, PORTRAIT_W, 2, COLOR_DIVIDER);
    lv_obj_center(divider);

    lv_timer_create(expire, 200, nullptr);
    ygo_new_game();
}

void ygo_new_game() {
    for (auto &p : players) p.lp = YGO_START_LP;
    deltas_clear(deltas);
    history_clear(history);
    render();
}

void ygo_show_history() {
    deltas_clear(deltas);
    history.open = false;
    render();
    history_screen_show(history, PLAYERS, COLORS);
}

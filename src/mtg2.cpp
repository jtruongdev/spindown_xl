// Magic, two players (1v1, 20 life), in portrait: half the screen each, the top half upside
// down for the player across the table. Player 1 (purple) has the bottom half, player 2 (yellow) the top.
#include <Arduino.h>
#include "history.h"
#include "mtg.h"
#include "panel.h"
#include "ui_common.h"

static const int PLAYERS = 2;
static const int32_t HALF_H = (PORTRAIT_H - DIVIDER_GAP) / 2;
static const lv_color_t COLORS[PLAYERS] = {COLOR_PURPLE, COLOR_YELLOW};

struct Player {
    int life;
    int poison;
    Panel panel;
    lv_obj_t *accent;
    lv_obj_t *poison_badge;
};

static Player players[PLAYERS];
static bool poison_view = false;
static Deltas deltas;
static History history;

static bool is_dead(int i) {
    return players[i].life <= 0 || players[i].poison >= POISON_LETHAL;
}

static void render() {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        bool dead = is_dead(i);
        set_bg(p.accent, dead ? COLOR_DEAD : COLORS[i]);
        int value = poison_view ? p.poison : p.life;
        lv_color_t color = dead ? COLOR_DEAD : poison_view ? COLOR_POISON : lv_color_white();
        panel_set_number(p.panel, value, font_bold(value < 100 ? 150 : 100), color);
        panel_set_delta(p.panel, deltas.value[i]);
        panel_set_caption(p.panel, poison_view ? "POISON" : nullptr, COLOR_POISON);
        set_poison_badge(p.poison_badge, poison_view ? 0 : p.poison, dead ? COLOR_DEAD : COLOR_POISON);
    }
}

static void on_step(lv_event_t *e) {
    int i = step_index(e);
    Player &p = players[i];
    int change;
    if (poison_view) {
        int n = clampi(p.poison + step_amount(e), 0, POISON_MAX);
        change = n - p.poison;
        p.poison = n;
    } else {
        int l = clampi(p.life + step_amount(e), 0, LIFE_MAX);
        change = l - p.life;
        p.life = l;
        history_add(history, i, change, l);
    }
    if (change == 0) return;
    deltas_add(deltas, i, change);
    render();
}

static void expire(lv_timer_t *) {
    unsigned cleared = deltas_expire(deltas, PLAYERS);
    if (!cleared) return;
    for (int i = 0; i < PLAYERS; i++)
        if (cleared & (1u << i)) history_close(history, i);
    render();
}

void mtg2_build(lv_obj_t *screen) {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        bool top = i == 1;
        panel_build(p.panel, screen, {PORTRAIT_W, HALF_H, 120, i, {1}, 1, on_step});
        lv_obj_align(p.panel.root, top ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, 0);
        p.poison_badge = make_poison_badge(p.panel.info, 36);
        set_flipped(p.panel.root, top);  // after the badge, so it turns too
        p.accent = make_rect(screen, PORTRAIT_W, ACCENT_W, COLORS[i]);
        lv_obj_align(p.accent, top ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, 0);
    }
    lv_obj_t *divider = make_rect(screen, PORTRAIT_W, 2, COLOR_DIVIDER);
    lv_obj_center(divider);

    lv_timer_create(expire, 200, nullptr);
    mtg2_new_game();
}

void mtg2_new_game() {
    for (auto &p : players) {
        p.life = STANDARD_LIFE;
        p.poison = 0;
    }
    poison_view = false;
    deltas_clear(deltas);
    history_clear(history);
    render();
}

void mtg2_show_poison() {
    poison_view = true;
    deltas_clear(deltas);
    render();
}

bool mtg2_in_subview() {
    return poison_view;
}

void mtg2_back() {
    poison_view = false;
    deltas_clear(deltas);
    history.open = false;
    render();
}

void mtg2_show_history() {
    deltas_clear(deltas);
    history.open = false;
    render();
    history_screen_show(history, PLAYERS, COLORS);
}

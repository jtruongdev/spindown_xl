// Magic, four players (Commander, 40 life): a quarter each, the top two upside down.
// Hold a quarter to see that player's commander damage; the menu button goes back.
#include <Arduino.h>
#include "app.h"
#include "mtg.h"
#include "panel.h"
#include "ui_common.h"

static const int PLAYERS = 4;
static const int32_t QUARTER_W = (SCREEN_W - 3 * CARD_GAP) / 2;
static const int32_t QUARTER_H = (SCREEN_H - 3 * CARD_GAP) / 2;

struct Seat {
    lv_color_t accent;
    lv_align_t corner;
    int32_t x, y;  // in from the corner
    bool flipped;  // top seats face the other way across the table
};

// Clockwise round the table from player 1, bottom left.
static const Seat SEATS[PLAYERS] = {
    {PLAYER_COLORS[0], LV_ALIGN_BOTTOM_LEFT, CARD_GAP, -CARD_GAP, false},
    {PLAYER_COLORS[1], LV_ALIGN_TOP_LEFT, CARD_GAP, CARD_GAP, true},
    {PLAYER_COLORS[2], LV_ALIGN_TOP_RIGHT, -CARD_GAP, CARD_GAP, true},
    {PLAYER_COLORS[3], LV_ALIGN_BOTTOM_RIGHT, -CARD_GAP, -CARD_GAP, false},
};

struct Player {
    int life;
    int commander[PLAYERS];  // commander damage taken from each player
    int poison;
    Panel panel;
    lv_obj_t *damage[PLAYERS];  // badges: commander damage taken from each other player
    lv_obj_t *poison_badge;
};

static Player players[PLAYERS];
enum View { VIEW_LIFE, VIEW_COMMANDER, VIEW_POISON };
static View view = VIEW_LIFE;
static int viewer = -1;  // commander view: whose damage is shown
static Deltas deltas;

// Out at 0 life, lethal poison, or lethal commander damage from any one player.
static bool is_dead(int i) {
    if (players[i].life <= 0 || players[i].poison >= POISON_LETHAL) return true;
    for (int dmg : players[i].commander)
        if (dmg >= COMMANDER_LETHAL) return true;
    return false;
}

static void render_player(int i) {
    const Seat &s = SEATS[i];
    Player &p = players[i];
    bool dead = is_dead(i);

    // Life view: each quarter's life. Poison view: each quarter's poison, in green.
    // Commander view: every other quarter shows the damage the viewer has taken from that
    // quarter's player, in that player's colour, with every quarter facing the viewer.
    int value = p.life;
    lv_color_t color = lv_color_white();
    bool flipped = s.flipped;
    const char *caption = nullptr;
    lv_color_t caption_color = COLOR_DIM;
    if (view == VIEW_POISON) {
        value = p.poison;
        color = COLOR_POISON;
        caption = "POISON";
        caption_color = COLOR_POISON;
    } else if (view == VIEW_COMMANDER) {
        flipped = SEATS[viewer].flipped;
        if (i == viewer) {
            caption = "LIFE";
        } else {
            value = players[viewer].commander[i];
            color = s.accent;
            caption = "CMDR DMG";
            caption_color = s.accent;
            dead = false;
        }
    }

    set_flipped(p.panel.root, flipped);
    panel_set_color(p.panel, dead ? COLOR_DEAD : s.accent);
    panel_set_number(p.panel, value, font_bold(value < 100 ? 104 : 72), dead ? COLOR_DIM : color);
    panel_set_delta(p.panel, deltas.value[i]);
    panel_set_caption(p.panel, caption, caption_color);

    // Badges under the life total: commander damage taken, in each attacker's colour, then poison.
    for (int from = 0; from < PLAYERS; from++) {
        if (from == i) continue;
        int dmg = p.commander[from];
        show(p.damage[from], view == VIEW_LIFE && dmg > 0);
        set_text_fmt(p.damage[from], "%d", dmg);
    }
    set_poison_badge(p.poison_badge, view == VIEW_LIFE ? p.poison : 0, dead ? COLOR_DEAD : COLOR_POISON);
}

static void render_all() {
    for (int i = 0; i < PLAYERS; i++) render_player(i);
}

static void on_step(lv_event_t *e) {
    int i = step_index(e), amount = step_amount(e);
    int change;
    if (view == VIEW_POISON) {
        Player &p = players[i];
        int n = clampi(p.poison + amount, 0, POISON_MAX);
        change = n - p.poison;
        p.poison = n;
    } else if (view == VIEW_LIFE || i == viewer) {
        Player &p = players[i];
        int l = clampi(p.life + amount, 0, LIFE_MAX);
        change = l - p.life;
        p.life = l;
    } else {
        // Commander damage from player i to the viewer, which is also life loss.
        Player &v = players[viewer];
        int d = clampi(v.commander[i] + amount, 0, COMMANDER_MAX);
        change = d - v.commander[i];
        v.commander[i] = d;
        v.life = clampi(v.life - change, 0, LIFE_MAX);
    }
    if (change == 0) return;
    deltas_add(deltas, i, change);
    render_all();
}

// Hold a quarter: show that player's commander damage.
static void on_long_pressed(lv_event_t *e) {
    if (view != VIEW_LIFE) return;
    view = VIEW_COMMANDER;
    viewer = (int)(intptr_t)lv_event_get_user_data(e);
    Serial.printf("mtg4: commander view for player %d\n", viewer);
    deltas_clear(deltas);
    render_all();
    app_refresh_center();
}

static void expire(lv_timer_t *) {
    if (deltas_expire(deltas, PLAYERS)) render_all();
}

void mtg4_build(lv_obj_t *screen) {
    for (int i = 0; i < PLAYERS; i++) {
        const Seat &s = SEATS[i];
        Player &p = players[i];
        panel_build(p.panel, screen, {QUARTER_W, QUARTER_H, 80, i, {1}, 1, on_step});
        lv_obj_align(p.panel.root, s.corner, s.x, s.y);
        lv_obj_add_event_cb(p.panel.root, on_long_pressed, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)i);

        for (int from = 0; from < PLAYERS; from++) {
            p.damage[from] = nullptr;
            if (from == i) continue;
            p.damage[from] = make_label(p.panel.info, font_bold(30), SEATS[from].accent);
        }
        p.poison_badge = make_poison_badge(p.panel.info, 30);
    }

    lv_timer_create(expire, 200, nullptr);
    mtg4_new_game();
}

void mtg4_new_game() {
    for (auto &p : players) {
        p.life = COMMANDER_LIFE;
        p.poison = 0;
        for (int &dmg : p.commander) dmg = 0;
    }
    view = VIEW_LIFE;
    deltas_clear(deltas);
    render_all();
}

void mtg4_show_poison() {
    view = VIEW_POISON;
    deltas_clear(deltas);
    render_all();
}

bool mtg4_in_subview() {
    return view != VIEW_LIFE;
}

void mtg4_back() {
    view = VIEW_LIFE;
    deltas_clear(deltas);
    render_all();
}

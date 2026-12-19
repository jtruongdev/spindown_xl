// Riftbound, two players, in portrait: points, half the screen each, the top half upside down. Along each
// player's edge, a bar of RIFT_VICTORY segments fills from that player's left as they score.
#include <Arduino.h>
#include "games.h"
#include "panel.h"
#include "ui_common.h"

static const int PLAYERS = 2;
static const int32_t CARD_W = PORTRAIT_W - 2 * CARD_GAP;
static const int32_t HALF_H = (PORTRAIT_H - 3 * CARD_GAP) / 2;
static const int32_t SEGMENT_GAP = 6;
static const int32_t SEGMENT_INSET = 30;  // clear of the card's rounded corners
static const int32_t SEGMENT_H = 8;
static const lv_color_t COLOR_VICTORY = lv_color_hex(0xFFD23F);
static const lv_color_t COLORS[PLAYERS] = {PLAYER_COLORS[0], PLAYER_COLORS[1]};

struct Player {
    int points;
    Panel panel;
    lv_obj_t *segments[RIFT_VICTORY];
};

static Player players[PLAYERS];

// A player wins at the victory score if they're ahead.
static bool won(int i) {
    return players[i].points >= RIFT_VICTORY && players[i].points > players[1 - i].points;
}

static void render() {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        panel_set_color(p.panel, COLORS[i]);
        panel_set_number(p.panel, p.points, font_bold(150), won(i) ? COLOR_VICTORY : lv_color_white());
        for (int k = 0; k < RIFT_VICTORY; k++) {
            lv_color_t c = won(i) ? COLOR_VICTORY : k < p.points ? COLORS[i] : tint(COLORS[i], TINT_BUTTON);
            set_bg(p.segments[k], c);
        }
    }
}

static void on_step(lv_event_t *e) {
    Player &p = players[step_index(e)];
    p.points = clampi(p.points + step_amount(e), 0, RIFT_MAX);
    render();
}

void riftbound_build(lv_obj_t *screen) {
    for (int i = 0; i < PLAYERS; i++) {
        Player &p = players[i];
        bool top = i == 1;
        panel_build(p.panel, screen, {CARD_W, HALF_H, 120, i, {1}, 1, on_step});
        lv_obj_align(p.panel.root, top ? LV_ALIGN_TOP_MID : LV_ALIGN_BOTTOM_MID, 0, top ? CARD_GAP : -CARD_GAP);

        // Segments inside the panel along its bottom edge, so they turn with it: the first
        // point is on the player's left.
        int32_t w = (CARD_W - 2 * SEGMENT_INSET - (RIFT_VICTORY - 1) * SEGMENT_GAP) / RIFT_VICTORY;
        for (int k = 0; k < RIFT_VICTORY; k++) {
            p.segments[k] = make_rect(p.panel.root, w, SEGMENT_H, COLOR_TRACK);
            lv_obj_set_style_radius(p.segments[k], SEGMENT_H / 2, 0);
            lv_obj_align(p.segments[k], LV_ALIGN_BOTTOM_LEFT, SEGMENT_INSET + k * (w + SEGMENT_GAP), -4);
        }
        set_flipped(p.panel.root, top);  // after the segments, so they turn too
    }
    riftbound_reset();
}

void riftbound_reset() {
    players[0].points = players[1].points = 0;
    render();
}

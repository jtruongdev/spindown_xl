#pragma once
#include <lvgl.h>
#include <stdint.h>

// Life history: each change to a player's life, oldest first. Taps on one player's buttons
// in a row (without a pause of DELTA_HIDE_MS) are one entry, so "-1 -1 -1" is recorded as "-3".

static const int HISTORY_MAX = 100;  // the oldest entries are dropped after this many

struct HistoryEntry {
    int8_t player;
    int32_t change;
    int32_t total;  // life after the change
};

struct History {
    HistoryEntry entries[HISTORY_MAX];
    int count;
    bool open;  // the last entry can still grow
};

void history_clear(History &h);

// Records a life change. It joins the last entry while that entry is open and for the same
// player; an entry that comes back to 0 is removed.
void history_add(History &h, int player, int change, int total);

// Ends the current entry if it is `player`'s: their next change starts a new one.
void history_close(History &h, int player);

// The history screen: newest at the top. With two players, the first player's changes are in
// the left column and the second's in the right, each in its player's colour. Drag to scroll.
void history_screen_build(lv_obj_t *parent);
void history_screen_show(const History &h, int players, const lv_color_t *colors);
void history_screen_hide();
bool history_screen_is_open();

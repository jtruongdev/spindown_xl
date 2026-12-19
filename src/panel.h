#pragma once
#include <lvgl.h>

// A player's area, drawn as a rounded card in their colour: a big number with − buttons on the left and + buttons on the right (or, with
// `below`, in two columns under the number), a change indicator, a caption and a row of badges
// under the number. Laid out for a player sitting at the panel's bottom edge; turn it with
// set_flipped for a player across the table.

static const int PANEL_MAX_STEPS = 2;

struct PanelSpec {
    int32_t w, h;
    int32_t button_w;              // button width; with `below`, the height of the button rows
    int index;                     // passed to on_step with step_data(index, amount)
    int steps[PANEL_MAX_STEPS];    // amount per button, top to bottom, e.g. {1} or {1000, 100}
    int nsteps;
    lv_event_cb_t on_step;
    bool below;                    // buttons under the number instead of beside it
};

struct Panel {
    lv_obj_t *root;
    lv_obj_t *number;
    lv_obj_t *delta;
    lv_obj_t *caption;
    lv_obj_t *info;  // badges row, empty until the game adds to it
    lv_obj_t *minus[PANEL_MAX_STEPS], *plus[PANEL_MAX_STEPS];
    lv_color_t color;  // as last set by panel_set_color
};

void panel_build(Panel &p, lv_obj_t *parent, const PanelSpec &spec);
// The card and its buttons in this colour, darkened (see tint in ui_common.h).
void panel_set_color(Panel &p, lv_color_t color);
void panel_set_number(Panel &p, int value, const lv_font_t *font, lv_color_t color);
void panel_set_delta(Panel &p, int delta);                          // 0 hides it
void panel_set_caption(Panel &p, const char *text, lv_color_t color);  // nullptr hides it

// A poison drop and count, for a panel's info row (or anywhere).
lv_obj_t *make_poison_badge(lv_obj_t *parent, int text_px);
void set_poison_badge(lv_obj_t *badge, int poison, lv_color_t color);  // 0 hides it

// Per-player change indicators that disappear DELTA_HIDE_MS after that player's last change.
struct Deltas {
    int value[4];
    uint32_t last_ms[4];
};
void deltas_add(Deltas &d, int player, int change);
// Clears indicators that have timed out; returns a bit per player that was cleared.
unsigned deltas_expire(Deltas &d, int players);
void deltas_clear(Deltas &d);

#pragma once
#include <lvgl.h>

// Upside-down areas for players across the table, drawn without LVGL transforms (which render
// a turned object into a separate layer and are slow). Turning an area mirrors where each child
// sits in it, draws its text with upside-down copies of the fonts in reverse order, and swaps
// images for upside-down copies. Everything in a turned area carries LV_OBJ_FLAG_FLIPPED, and
// the text setters in ui_common.h check it, so game code sets text the same way either way.

#define LV_OBJ_FLAG_FLIPPED LV_OBJ_FLAG_USER_1

// Turns `obj` and everything in it upside down, or back (it only changes on a change).
void set_flipped(lv_obj_t *obj, bool flipped);

static inline bool is_flipped(const lv_obj_t *obj) {
    return lv_obj_has_flag(obj, LV_OBJ_FLAG_FLIPPED);
}

// The upside-down copy of `font` when `flipped`, the upright one otherwise (either way in).
const lv_font_t *oriented_font(const lv_font_t *font, bool flipped);

// Reverses a UTF-8 string in place, character by character.
void reverse_utf8(char *text);

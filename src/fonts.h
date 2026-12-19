#pragma once
#include <lvgl.h>

// Montserrat Bold at any pixel size, rendered by LVGL's Tiny TTF from an embedded subset
// (printable ASCII, U+00D7 "×" and U+2212 "−"). Each size is made on first use and kept.
const lv_font_t *font_bold(int px);

#define MINUS_SIGN "\xE2\x88\x92"  // U+2212, the width of "+"

LV_IMAGE_DECLARE(poison_drop);  // A8: colour it with image_recolor

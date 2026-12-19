#include "fonts.h"

extern "C" {
extern const uint8_t montserrat_bold_ttf[];
extern const size_t montserrat_bold_ttf_size;
}

struct SizedFont {
    int px;
    lv_font_t *font;
};

static SizedFont fonts[32];
static int count = 0;

const lv_font_t *font_bold(int px) {
    for (int i = 0; i < count; i++)
        if (fonts[i].px == px) return fonts[i].font;
    lv_font_t *f = lv_tiny_ttf_create_data(montserrat_bold_ttf, montserrat_bold_ttf_size, px);
    if (!f) return &lv_font_montserrat_20;
    if (count < (int)(sizeof fonts / sizeof fonts[0])) fonts[count++] = {px, f};
    return f;
}

// Sizes of the numbers and − + signs on the game screens.
static const int WARM_SIZES[] = {190, 170, 160, 150, 140, 120, 104, 100, 96, 72, 64, 60, 52, 40, 36, 34, 30};
static const uint32_t WARM_CHARS[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', 0x2212};
static const unsigned N_SIZES = sizeof WARM_SIZES / sizeof WARM_SIZES[0];
static const unsigned N_CHARS = sizeof WARM_CHARS / sizeof WARM_CHARS[0];
static unsigned warm_next = 0;

// One glyph per tick, so a tap during the warm-up never waits on more than one glyph
// (a 190 px glyph takes a few tens of milliseconds to rasterize).
static void warm_one(lv_timer_t *t) {
    if (warm_next >= N_SIZES * N_CHARS) {
        lv_timer_delete(t);
        return;
    }
    const lv_font_t *font = font_bold(WARM_SIZES[warm_next / N_CHARS]);
    uint32_t c = WARM_CHARS[warm_next % N_CHARS];
    warm_next++;
    lv_font_glyph_dsc_t g;
    if (!lv_font_get_glyph_dsc(font, &g, c, 0)) return;
    lv_font_get_glyph_bitmap(&g, nullptr);
    lv_font_glyph_release_draw_data(&g);
}

void fonts_warm_up() {
    lv_timer_create(warm_one, 10, nullptr);
}

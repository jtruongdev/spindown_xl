#include "fonts.h"

extern "C" {
extern const uint8_t montserrat_bold_ttf[];
extern const size_t montserrat_bold_ttf_size;
}

struct SizedFont {
    int px;
    lv_font_t *font;
};

static SizedFont fonts[24];
static int count = 0;

const lv_font_t *font_bold(int px) {
    for (int i = 0; i < count; i++)
        if (fonts[i].px == px) return fonts[i].font;
    lv_font_t *f = lv_tiny_ttf_create_data(montserrat_bold_ttf, montserrat_bold_ttf_size, px);
    if (!f) return &lv_font_montserrat_20;
    if (count < (int)(sizeof fonts / sizeof fonts[0])) fonts[count++] = {px, f};
    return f;
}

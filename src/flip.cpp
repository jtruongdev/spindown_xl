#include "flip.h"
#include <string.h>
#include "fonts.h"

// ---- Upside-down fonts ----
// Turning text 180° about the centre of its line maps a glyph drawn at pen position p to the
// mirrored spot; drawing the reversed string with these metrics puts every glyph exactly there.
// LVGL draws a glyph at
//     x = pen + ofs_x,  y = top + (line_height - base_line) - box_h - ofs_y
// so for a turned glyph:
//     ofs_x' = adv - ofs_x - box_w
//     ofs_y' = line_height - 2 * base_line - box_h - ofs_y
// Kerning of the pair (a, b) belongs to `a` upright; reversed, that pair reads (b, a), so it is
// added to `b`, whose next letter is then `a`.

static bool flipped_glyph_dsc(const lv_font_t *font, lv_font_glyph_dsc_t *out, uint32_t letter, uint32_t next) {
    const lv_font_t *base = (const lv_font_t *)font->dsc;
    if (!base->get_glyph_dsc(base, out, letter, 0)) return false;

    int adv = out->adv_w;
    out->ofs_x = adv - out->ofs_x - out->box_w;
    out->ofs_y = base->line_height - 2 * base->base_line - out->box_h - out->ofs_y;

    if (next) {
        lv_font_glyph_dsc_t pair, single;
        if (base->get_glyph_dsc(base, &pair, next, letter) && base->get_glyph_dsc(base, &single, next, 0)) {
            adv += (int)pair.adv_w - (int)single.adv_w;
            out->adv_w = adv < 0 ? 0 : adv;
        }
    }
    return true;
}

// The base font's A8 glyph, turned 180° into LVGL's glyph buffer (in place if the base font
// drew into that buffer; copied if it handed back its own cached one).
static const void *flipped_glyph_bitmap(lv_font_glyph_dsc_t *g, lv_draw_buf_t *buf) {
    const lv_font_t *self = g->resolved_font;
    const lv_font_t *base = (const lv_font_t *)self->dsc;
    g->resolved_font = base;
    const lv_draw_buf_t *src = (const lv_draw_buf_t *)base->get_glyph_bitmap(g, buf);
    g->resolved_font = self;
    if (!src || !buf) return src;

    int32_t w = g->box_w, h = g->box_h;
    uint32_t ss = src->header.stride, ds = buf->header.stride;
    const uint8_t *s = src->data;
    uint8_t *d = buf->data;
    if (src == buf) {
        int32_t n = w * h;
        for (int32_t i = 0, j = n - 1; i < j; i++, j--) {
            uint8_t *a = &d[(i / w) * ds + i % w];
            uint8_t *b = &d[(j / w) * ds + j % w];
            uint8_t t = *a;
            *a = *b;
            *b = t;
        }
    } else {
        for (int32_t r = 0; r < h; r++) {
            const uint8_t *srow = s + (h - 1 - r) * ss + (w - 1);
            uint8_t *drow = d + r * ds;
            for (int32_t c = 0; c < w; c++) drow[c] = srow[-c];
        }
    }
    return buf;
}

static void flipped_release(const lv_font_t *font, lv_font_glyph_dsc_t *g) {
    const lv_font_t *base = (const lv_font_t *)font->dsc;
    if (!base->release_glyph) return;
    g->resolved_font = base;
    base->release_glyph(base, g);
    g->resolved_font = font;
}

static bool is_flipped_font(const lv_font_t *f) {
    return f && f->get_glyph_dsc == flipped_glyph_dsc;
}

struct FontPair {
    const lv_font_t *upright;
    lv_font_t *flipped;
};
static FontPair pairs[32];
static int pair_count = 0;

const lv_font_t *oriented_font(const lv_font_t *font, bool flipped) {
    if (!font) return font;
    const lv_font_t *upright = is_flipped_font(font) ? (const lv_font_t *)font->dsc : font;
    if (!flipped) return upright;
    for (int i = 0; i < pair_count; i++)
        if (pairs[i].upright == upright) return pairs[i].flipped;
    if (pair_count == (int)(sizeof pairs / sizeof pairs[0])) return upright;

    lv_font_t *f = (lv_font_t *)lv_malloc_zeroed(sizeof(lv_font_t));
    f->get_glyph_dsc = flipped_glyph_dsc;
    f->get_glyph_bitmap = flipped_glyph_bitmap;
    f->release_glyph = flipped_release;
    f->line_height = upright->line_height;
    f->base_line = upright->base_line;
    f->subpx = LV_FONT_SUBPX_NONE;
    f->kerning = upright->kerning;
    f->dsc = upright;
    pairs[pair_count++] = {upright, f};
    return f;
}

// ---- Upside-down images ----

struct ImagePair {
    const lv_image_dsc_t *upright;
    lv_image_dsc_t *flipped;
};
static ImagePair images[4];
static int image_count = 0;

// Upside-down copy of an A8 (one byte per pixel) image.
static const void *oriented_image(const void *src, bool flipped) {
    for (int i = 0; i < image_count; i++) {
        if (src == images[i].upright || src == images[i].flipped)
            return flipped ? images[i].flipped : images[i].upright;
    }
    const lv_image_dsc_t *up = (const lv_image_dsc_t *)src;
    if (!flipped || up->header.cf != LV_COLOR_FORMAT_A8 || image_count == (int)(sizeof images / sizeof images[0]))
        return src;
    lv_image_dsc_t *f = (lv_image_dsc_t *)lv_malloc(sizeof(lv_image_dsc_t));
    *f = *up;
    uint8_t *data = (uint8_t *)lv_malloc(up->data_size);
    uint32_t w = up->header.w, h = up->header.h, stride = up->header.stride;
    for (uint32_t r = 0; r < h; r++)
        for (uint32_t c = 0; c < w; c++) data[r * stride + c] = up->data[(h - 1 - r) * stride + (w - 1 - c)];
    f->data = data;
    images[image_count++] = {up, f};
    return f;
}

// ---- Text ----

static void reverse_bytes(char *a, char *b) {  // [a, b)
    for (; a + 1 < b; a++, b--) {
        char t = *a;
        *a = b[-1];
        b[-1] = t;
    }
}

void reverse_utf8(char *text) {
    // Reverse each multi-byte character's bytes, then the whole string: the characters end up
    // in reverse order with their bytes back in the right order.
    char *end = text + strlen(text);
    for (char *p = text; p < end;) {
        char *q = p + 1;
        while (q < end && ((unsigned char)*q & 0xC0) == 0x80) q++;
        reverse_bytes(p, q);
        p = q;
    }
    reverse_bytes(text, end);
}

// ---- Turning a tree of objects ----

static lv_align_t opposite(lv_align_t a) {
    switch (a) {
        case LV_ALIGN_DEFAULT:
        case LV_ALIGN_TOP_LEFT: return LV_ALIGN_BOTTOM_RIGHT;
        case LV_ALIGN_TOP_MID: return LV_ALIGN_BOTTOM_MID;
        case LV_ALIGN_TOP_RIGHT: return LV_ALIGN_BOTTOM_LEFT;
        case LV_ALIGN_BOTTOM_LEFT: return LV_ALIGN_TOP_RIGHT;
        case LV_ALIGN_BOTTOM_MID: return LV_ALIGN_TOP_MID;
        case LV_ALIGN_BOTTOM_RIGHT: return LV_ALIGN_TOP_LEFT;
        case LV_ALIGN_LEFT_MID: return LV_ALIGN_RIGHT_MID;
        case LV_ALIGN_RIGHT_MID: return LV_ALIGN_LEFT_MID;
        default: return a;  // centre
    }
}

static lv_flex_flow_t reversed_flow(lv_flex_flow_t f) {
    return (lv_flex_flow_t)(f ^ LV_FLEX_REVERSE);
}

// Turns the contents of `obj` 180° within it (its own place stays), and marks it.
static void turn(lv_obj_t *obj, bool flipped) {
    if (flipped) lv_obj_add_flag(obj, LV_OBJ_FLAG_FLIPPED);
    else lv_obj_remove_flag(obj, LV_OBJ_FLAG_FLIPPED);

    if (lv_obj_check_type(obj, &lv_label_class)) {
        lv_obj_set_style_text_font(obj, oriented_font(lv_obj_get_style_text_font(obj, 0), flipped), 0);
        char buf[64];
        strncpy(buf, lv_label_get_text(obj), sizeof buf - 1);
        buf[sizeof buf - 1] = 0;
        reverse_utf8(buf);
        lv_label_set_text(obj, buf);
    } else if (lv_obj_check_type(obj, &lv_image_class)) {
        lv_image_set_src(obj, oriented_image(lv_image_get_src(obj), flipped));
    }

    bool flex = lv_obj_get_style_layout(obj, 0) == LV_LAYOUT_FLEX;
    if (flex) lv_obj_set_style_flex_flow(obj, reversed_flow(lv_obj_get_style_flex_flow(obj, 0)), 0);

    uint32_t n = lv_obj_get_child_count(obj);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_t *c = lv_obj_get_child(obj, i);
        if (!flex) {
            lv_align_t a = (lv_align_t)lv_obj_get_style_align(c, 0);
            int32_t x = lv_obj_get_style_x(c, 0), y = lv_obj_get_style_y(c, 0);
            lv_obj_align(c, opposite(a), -x, -y);
        }
        turn(c, flipped);
    }
}

void set_flipped(lv_obj_t *obj, bool flipped) {
    if (is_flipped(obj) == flipped) return;
    turn(obj, flipped);
}

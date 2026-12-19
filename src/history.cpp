#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui_common.h"

static const int32_t LIST_TOP = 96;
static const int32_t ROW_H = 48;
static const int32_t COLUMN_GAP = 40;  // each column stops this far from the middle

void history_clear(History &h) {
    h.count = 0;
    h.open = false;
}

void history_add(History &h, int player, int change, int total) {
    if (change == 0) return;
    if (h.open && h.count > 0 && h.entries[h.count - 1].player == player) {
        HistoryEntry &e = h.entries[h.count - 1];
        e.change += change;
        e.total = total;
        if (e.change == 0) {  // came back to where it started: nothing happened
            h.count--;
            h.open = false;
        }
        return;
    }
    if (h.count == HISTORY_MAX) {
        memmove(h.entries, h.entries + 1, (HISTORY_MAX - 1) * sizeof h.entries[0]);
        h.count--;
    }
    h.entries[h.count++] = {(int8_t)player, (int32_t)change, (int32_t)total};
    h.open = true;
}

void history_close(History &h, int player) {
    if (h.count > 0 && h.entries[h.count - 1].player == player) h.open = false;
}

static lv_obj_t *screen;
static lv_obj_t *list;
static lv_obj_t *headers[2];
static lv_obj_t *empty_label;

void history_screen_build(lv_obj_t *parent) {
    screen = make_screen(parent);
    lv_obj_t *title = make_title(screen, "LIFE HISTORY");
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 28, 26);

    for (int i = 0; i < 2; i++) {
        headers[i] = make_label(screen, font_bold(24), lv_color_white());
        lv_obj_set_style_text_letter_space(headers[i], 2, 0);
        lv_label_set_text(headers[i], i == 0 ? "PLAYER 1" : "PLAYER 2");
        lv_obj_align(headers[i], i == 0 ? LV_ALIGN_TOP_RIGHT : LV_ALIGN_TOP_LEFT,
                     i == 0 ? -(SCREEN_W / 2 + COLUMN_GAP) : SCREEN_W / 2 + COLUMN_GAP, 56);
    }

    list = make_box(screen);
    lv_obj_set_size(list, SCREEN_W, SCREEN_H - LIST_TOP);
    lv_obj_align(list, LV_ALIGN_TOP_LEFT, 0, LIST_TOP);
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(list, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_style_bg_color(list, COLOR_DIM, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_50, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(list, 6, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_bottom(list, 16, 0);

    empty_label = make_label(screen, &lv_font_montserrat_28, COLOR_DIM);
    lv_label_set_text(empty_label, "No life changes yet");
    lv_obj_center(empty_label);
}

static void hex(char *out, lv_color_t c) {
    snprintf(out, 7, "%02X%02X%02X", c.red, c.green, c.blue);
}

static void fmt_change(char *out, size_t n, int change) {
    if (change < 0) snprintf(out, n, MINUS_SIGN "%d", -change);
    else snprintf(out, n, "+%d", change);
}

void history_screen_show(const History &h, int players, const lv_color_t *colors) {
    lv_obj_clean(list);
    lv_obj_scroll_to_y(list, 0, LV_ANIM_OFF);

    for (int i = 0; i < 2; i++) {
        show(headers[i], players == 2);
        if (players == 2) lv_obj_set_style_text_color(headers[i], colors[i], 0);
    }

    const lv_font_t *font = font_bold(34);
    for (int r = 0; r < h.count; r++) {
        const HistoryEntry &e = h.entries[h.count - 1 - r];  // newest first
        int32_t y = r * ROW_H;
        char change[16], total[16];
        fmt_change(change, sizeof change, (int)e.change);
        snprintf(total, sizeof total, "%d", (int)e.total);

        // The change sits next to the middle and the total after it further out. One player:
        // the change on the left, the total on the right.
        bool left = players == 2 && e.player == 0;
        lv_obj_t *c = make_label(list, font, colors[players == 2 ? e.player : 0]);
        lv_label_set_text(c, change);
        lv_obj_t *t = make_label(list, font, COLOR_DIM);
        lv_label_set_text(t, total);
        if (players == 1) {
            lv_obj_align(c, LV_ALIGN_TOP_RIGHT, -(SCREEN_W / 2 + COLUMN_GAP), y);
            lv_obj_align(t, LV_ALIGN_TOP_LEFT, SCREEN_W / 2 + COLUMN_GAP, y);
        } else if (left) {
            lv_obj_align(c, LV_ALIGN_TOP_RIGHT, -(SCREEN_W / 2 + COLUMN_GAP), y);
            lv_obj_align(t, LV_ALIGN_TOP_RIGHT, -(SCREEN_W / 2 + COLUMN_GAP + 170), y);
        } else {
            lv_obj_align(c, LV_ALIGN_TOP_LEFT, SCREEN_W / 2 + COLUMN_GAP, y);
            lv_obj_align(t, LV_ALIGN_TOP_LEFT, SCREEN_W / 2 + COLUMN_GAP + 170, y);
        }
    }
    show(empty_label, h.count == 0);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_HIDDEN);
}

void history_screen_hide() {
    lv_obj_add_flag(screen, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clean(list);  // the rows are rebuilt each time the screen opens
}

bool history_screen_is_open() {
    return !lv_obj_has_flag(screen, LV_OBJ_FLAG_HIDDEN);
}

#include "app.h"
#include <Arduino.h>
#include <lvgl.h>
#include "games.h"
#include "history.h"
#include "mtg.h"
#include "ui_common.h"
#include "board/board.h"

enum Mode { MODE_MTG2, MODE_MTG4, MODE_RIFTBOUND, MODE_DIGIMON, MODE_YGO, MODE_COUNT };
enum Page { PAGE_HOME, PAGE_MTG, PAGE_GAME };

static const char *MODE_NAMES[MODE_COUNT] = {
    "MAGIC - 2 PLAYERS", "MAGIC - 4 PLAYERS",
    "RIFTBOUND", "DIGIMON", "YU-GI-OH!",
};

static Page page = PAGE_HOME;
static Mode mode = MODE_MTG4;
static bool menu_open = false;

static lv_obj_t *home_page;
static lv_obj_t *mtg_page;
static lv_obj_t *game_screens[MODE_COUNT];
static lv_obj_t *menu;
static lv_obj_t *menu_title;
static lv_obj_t *menu_buttons;  // rebuilt for the game each time the menu opens
static lv_obj_t *center;
static lv_obj_t *center_icon;

static bool is_mtg(Mode m) {
    return m == MODE_MTG2 || m == MODE_MTG4;
}

// Two-player games run in portrait, a player at each short end. Digimon's gauge runs across
// the long side, so it stays landscape.
static bool is_portrait(Mode m) {
    return m == MODE_MTG2 || m == MODE_YGO || m == MODE_RIFTBOUND;
}

// ---- What each game does ----

static void mode_new_game() {
    switch (mode) {
        case MODE_MTG2: mtg2_new_game(); break;
        case MODE_MTG4: mtg4_new_game(); break;
        case MODE_RIFTBOUND: riftbound_reset(); break;
        case MODE_DIGIMON: memory_gauge_reset(); break;
        case MODE_YGO: ygo_new_game(); break;
        default: break;
    }
}

// A view inside the game that the menu button leaves (poison or commander damage).
static bool mode_in_subview() {
    if (mode == MODE_MTG2) return mtg2_in_subview();
    if (mode == MODE_MTG4) return mtg4_in_subview();
    return false;
}

static void mode_back() {
    if (mode == MODE_MTG2) mtg2_back();
    if (mode == MODE_MTG4) mtg4_back();
}

// ---- Pages ----

static bool overlay_open() {
    return menu_open || history_screen_is_open();
}

void app_refresh_center() {
    // Portrait only while a two-player game is in view: the menu and history are landscape pages.
    board_set_portrait(page == PAGE_GAME && is_portrait(mode) && !overlay_open());
    if (page != PAGE_GAME) {
        lv_obj_add_flag(center, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_remove_flag(center, LV_OBJ_FLAG_HIDDEN);
    // Over the game it sits in the middle and opens the menu, or closes a view inside the game.
    // Over a full-screen page (menu, history) it closes that page from the corner.
    if (overlay_open()) lv_obj_align(center, LV_ALIGN_TOP_RIGHT, -16, 14);
    else lv_obj_center(center);
    bool closes = overlay_open() || mode_in_subview();
    lv_label_set_text(center_icon, closes ? LV_SYMBOL_CLOSE : LV_SYMBOL_LIST);
}

static void close_menu() {
    menu_open = false;
    lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
}

static void show_page(Page p) {
    close_menu();
    history_screen_hide();
    if (page == PAGE_GAME && mode_in_subview()) mode_back();  // come back to the life totals
    page = p;
    for (int m = 0; m < MODE_COUNT; m++) show(game_screens[m], p == PAGE_GAME && m == mode);
    show(home_page, p == PAGE_HOME);
    show(mtg_page, p == PAGE_MTG);
    app_refresh_center();
}

// A game keeps its state while you're away from it: New game in its menu starts over.
static void start_mode(Mode m) {
    Serial.printf("app: start mode %d\n", m);
    mode = m;
    show_page(PAGE_GAME);
}

static void on_mode_button(lv_event_t *e) {
    start_mode((Mode)(intptr_t)lv_event_get_user_data(e));
}

static void on_magic(lv_event_t *) { show_page(PAGE_MTG); }
static void on_back_home(lv_event_t *) { show_page(PAGE_HOME); }

// ---- The game menu ----

static void on_poison(lv_event_t *) {
    close_menu();
    if (mode == MODE_MTG2) mtg2_show_poison();
    if (mode == MODE_MTG4) mtg4_show_poison();
    app_refresh_center();
}

static void on_history(lv_event_t *) {
    close_menu();
    if (mode == MODE_MTG2) mtg2_show_history();
    if (mode == MODE_YGO) ygo_show_history();
    app_refresh_center();
}

static void on_new_game(lv_event_t *) {
    Serial.printf("app: new game, mode %d\n", mode);
    close_menu();
    mode_new_game();
    app_refresh_center();
}

static void on_home(lv_event_t *) { show_page(PAGE_HOME); }

static void add_menu_button(const char *text, lv_event_cb_t cb) {
    make_button(menu_buttons, text, 236, 100, cb, nullptr, &lv_font_montserrat_28);
}

static void open_menu() {
    lv_obj_clean(menu_buttons);
    if (is_mtg(mode)) {
        add_menu_button("Poison", on_poison);
        if (mode != MODE_MTG4) add_menu_button("History", on_history);
    } else if (mode == MODE_YGO) {
        add_menu_button("History", on_history);
    }
    add_menu_button("New game", on_new_game);
    add_menu_button("Home", on_home);
    lv_label_set_text(menu_title, MODE_NAMES[mode]);
    menu_open = true;
    lv_obj_remove_flag(menu, LV_OBJ_FLAG_HIDDEN);
}

// Closes whatever is open over the game, or leaves a view inside it; otherwise opens the menu.
static void on_center_clicked(lv_event_t *) {
    if (page != PAGE_GAME) return;
    if (menu_open) close_menu();
    else if (history_screen_is_open()) history_screen_hide();
    else if (mode_in_subview()) mode_back();
    else open_menu();
    app_refresh_center();
}

static lv_obj_t *make_page(lv_obj_t *scr, const char *title) {
    lv_obj_t *p = make_screen(scr);
    lv_obj_t *t = make_title(p, title);
    lv_obj_set_style_text_font(t, font_bold(34), 0);
    lv_obj_set_style_text_letter_space(t, 6, 0);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 34);
    return p;
}

// A game tile: its name, a line under it, and optionally a dot per player in their colours.
static lv_obj_t *make_tile(lv_obj_t *parent, const char *name, const char *detail, int32_t w, int32_t h,
                           lv_event_cb_t cb, void *data, int dots = 0) {
    lv_obj_t *t = make_button(parent, name, w, h, cb, data, font_bold(40));
    lv_obj_align(button_label(t), LV_ALIGN_CENTER, 0, dots ? -24 : -14);
    lv_obj_t *d = make_label(t, &lv_font_montserrat_20, COLOR_DIM);
    lv_label_set_text(d, detail);
    lv_obj_align(d, LV_ALIGN_CENTER, 0, dots ? 18 : 30);
    if (dots) {
        const int32_t size = 14, gap = 10;
        int32_t x0 = -(dots * size + (dots - 1) * gap) / 2 + size / 2;
        for (int i = 0; i < dots; i++) {
            lv_obj_t *dot = make_rect(t, size, size, PLAYER_COLORS[i]);
            lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
            lv_obj_align(dot, LV_ALIGN_CENTER, x0 + i * (size + gap), 58);
        }
    }
    return t;
}

static lv_obj_t *make_grid(lv_obj_t *parent, int32_t top, int32_t gap, bool centred = true) {
    lv_obj_t *g = make_box(parent);
    lv_obj_set_size(g, SCREEN_W - 40, SCREEN_H - top - 20);
    lv_obj_align(g, LV_ALIGN_TOP_MID, 0, top);
    lv_obj_set_flex_flow(g, LV_FLEX_FLOW_ROW_WRAP);
    lv_flex_align_t rows = centred ? LV_FLEX_ALIGN_CENTER : LV_FLEX_ALIGN_START;
    lv_obj_set_flex_align(g, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, rows);
    lv_obj_set_style_pad_column(g, gap, 0);
    lv_obj_set_style_pad_row(g, gap, 0);
    return g;
}

void app_init() {
    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Game screens, then what opens over them: history, menu.
    for (int m = 0; m < MODE_COUNT; m++) {
        game_screens[m] = make_screen(scr);
        if (is_portrait((Mode)m)) lv_obj_set_size(game_screens[m], PORTRAIT_W, PORTRAIT_H);
    }
    mtg2_build(game_screens[MODE_MTG2]);
    mtg4_build(game_screens[MODE_MTG4]);
    riftbound_build(game_screens[MODE_RIFTBOUND]);
    memory_gauge_build(game_screens[MODE_DIGIMON]);
    ygo_build(game_screens[MODE_YGO]);
    history_screen_build(scr);

    menu = make_screen(scr);
    menu_title = make_title(menu, "");
    lv_obj_set_style_text_font(menu_title, &lv_font_montserrat_28, 0);
    lv_obj_align(menu_title, LV_ALIGN_TOP_LEFT, 28, 30);
    menu_buttons = make_grid(menu, 120, 20, false);  // rows from the top, so buttons keep their places

    // Home: choose a game. Magic: choose how many players.
    home_page = make_page(scr, "SPINDOWN");
    lv_obj_t *games = make_grid(home_page, 110, 24);
    make_tile(games, "Magic", "Life, poison, commander", 360, 150, on_magic, nullptr);
    make_tile(games, "Yu-Gi-Oh!", "Life Points", 360, 150, on_mode_button, (void *)(intptr_t)MODE_YGO);
    make_tile(games, "Riftbound", "Points to 8", 360, 150, on_mode_button, (void *)(intptr_t)MODE_RIFTBOUND);
    make_tile(games, "Digimon", "Memory gauge", 360, 150, on_mode_button, (void *)(intptr_t)MODE_DIGIMON);

    mtg_page = make_page(scr, "MAGIC");
    lv_obj_t *counts = make_grid(mtg_page, 120, 24);
    lv_obj_set_height(counts, 210);
    make_tile(counts, "2 players", "20 life", 340, 190, on_mode_button, (void *)(intptr_t)MODE_MTG2, 2);
    make_tile(counts, "4 players", "Commander, 40 life", 340, 190, on_mode_button, (void *)(intptr_t)MODE_MTG4, 4);
    lv_obj_t *back = make_button(mtg_page, LV_SYMBOL_LEFT "  Back", 220, 80, on_back_home);
    lv_obj_align(back, LV_ALIGN_BOTTOM_MID, 0, -30);

    // Menu button, on top of everything so it can close what is open.
    // A black ring cuts it out of the cards it sits on.
    center = make_rect(scr, CENTER_BUTTON, CENTER_BUTTON, COLOR_SURFACE);
    lv_obj_set_style_radius(center, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(center, COLOR_SURFACE_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_border_color(center, COLOR_BG, 0);
    lv_obj_set_style_border_width(center, 5, 0);
    lv_obj_add_flag(center, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(center, 8);
    lv_obj_add_event_cb(center, on_center_clicked, LV_EVENT_CLICKED, nullptr);
    center_icon = make_label(center, &lv_font_montserrat_28, lv_color_white());
    lv_obj_center(center_icon);

    show_page(PAGE_HOME);
    fonts_warm_up();
}

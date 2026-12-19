#include "app.h"
#include <Arduino.h>
#include <lvgl.h>
#include "games.h"
#include "history.h"
#include "mtg.h"
#include "ui_common.h"
#include "board/power.h"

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
static lv_obj_t *menu_battery;
static lv_obj_t *center;
static lv_obj_t *center_icon;

static bool is_mtg(Mode m) {
    return m == MODE_MTG2 || m == MODE_MTG4;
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

// Battery level next to the menu's close button, once the battery is wired to the ADC
// (see board/power.h); hidden until then.
static void update_battery() {
    BatteryStatus b = battery_status();
    show(menu_battery, b.known);
    if (!b.known) return;
    const char *icon = b.percent >= 90   ? LV_SYMBOL_BATTERY_FULL
                       : b.percent >= 60 ? LV_SYMBOL_BATTERY_3
                       : b.percent >= 35 ? LV_SYMBOL_BATTERY_2
                       : b.percent >= 10 ? LV_SYMBOL_BATTERY_1
                                         : LV_SYMBOL_BATTERY_EMPTY;
    char text[32];
    snprintf(text, sizeof text, "%s%s  %d%%", b.charging ? LV_SYMBOL_CHARGE "  " : "", icon, b.percent);
    set_text(menu_battery, text);
    set_text_color(menu_battery, b.percent <= 15 && !b.charging ? lv_color_hex(0xFF5A5A) : COLOR_DIM);
}

static void battery_timer(lv_timer_t *) {
    if (menu_open) update_battery();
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
    update_battery();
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
    for (int m = 0; m < MODE_COUNT; m++) game_screens[m] = make_screen(scr);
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
    menu_battery = make_label(menu, &lv_font_montserrat_28, COLOR_DIM);
    lv_obj_align(menu_battery, LV_ALIGN_TOP_RIGHT, -104, 28);
    lv_timer_create(battery_timer, 2000, nullptr);

    // Home: choose a game. Magic: choose how many players.
    home_page = make_page(scr, "SPINDOWN");
    lv_obj_t *games = make_grid(home_page, 110, 24);
    const lv_font_t *big = font_bold(44);
    make_button(games, "Magic", 360, 150, on_magic, nullptr, big);
    make_button(games, "Yu-Gi-Oh!", 360, 150, on_mode_button, (void *)(intptr_t)MODE_YGO, big);
    make_button(games, "Riftbound", 360, 150, on_mode_button, (void *)(intptr_t)MODE_RIFTBOUND, big);
    make_button(games, "Digimon", 360, 150, on_mode_button, (void *)(intptr_t)MODE_DIGIMON, big);

    mtg_page = make_page(scr, "MAGIC");
    lv_obj_t *counts = make_grid(mtg_page, 120, 24);
    lv_obj_set_height(counts, 210);
    make_button(counts, "2 players", 340, 190, on_mode_button, (void *)(intptr_t)MODE_MTG2, font_bold(40));
    make_button(counts, "4 players", 340, 190, on_mode_button, (void *)(intptr_t)MODE_MTG4, font_bold(40));
    lv_obj_t *back = make_button(mtg_page, LV_SYMBOL_LEFT "  Back", 220, 80, on_back_home);
    lv_obj_align(back, LV_ALIGN_BOTTOM_MID, 0, -30);

    // Menu button, on top of everything so it can close what is open.
    center = make_rect(scr, CENTER_BUTTON, CENTER_BUTTON, lv_color_hex(0x1E1E1E));
    lv_obj_set_style_radius(center, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(center, COLOR_SELECTED, LV_STATE_PRESSED);
    lv_obj_set_style_border_color(center, lv_color_hex(0x6A6A6A), 0);
    lv_obj_set_style_border_width(center, 2, 0);
    lv_obj_add_flag(center, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_ext_click_area(center, 8);
    lv_obj_add_event_cb(center, on_center_clicked, LV_EVENT_CLICKED, nullptr);
    center_icon = make_label(center, &lv_font_montserrat_28, lv_color_white());
    lv_obj_center(center_icon);

    show_page(PAGE_HOME);
    fonts_warm_up();
}

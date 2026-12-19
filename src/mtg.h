#pragma once
#include <lvgl.h>

// Magic: The Gathering rules and limits shared by the 1, 2 and 4 player modes.
static const int COMMANDER_LIFE = 40;    // 1 and 4 players
static const int STANDARD_LIFE = 20;     // 2 players
static const int LIFE_MAX = 999;
static const int COMMANDER_LETHAL = 21;  // commander damage from one player that knocks you out
static const int COMMANDER_MAX = 99;
static const int POISON_LETHAL = 10;
static const int POISON_MAX = 99;

// Player colours, shared so a player keeps theirs between modes.
static const lv_color_t COLOR_YELLOW = lv_color_hex(0xFFD23F);
static const lv_color_t COLOR_TEAL = lv_color_hex(0x2EC4B6);
static const lv_color_t COLOR_PURPLE = lv_color_hex(0x9B5DE5);
static const lv_color_t COLOR_PINK = lv_color_hex(0xFF6FB5);

// Each game mode's screen is built once on a full-screen object and keeps its state while
// you're away from it.
void mtg1_build(lv_obj_t *screen);
void mtg1_new_game();
void mtg1_show_history();

void mtg2_build(lv_obj_t *screen);
void mtg2_new_game();
void mtg2_show_poison();
bool mtg2_in_subview();
void mtg2_back();
void mtg2_show_history();

void mtg4_build(lv_obj_t *screen);
void mtg4_new_game();
void mtg4_show_poison();
bool mtg4_in_subview();
void mtg4_back();

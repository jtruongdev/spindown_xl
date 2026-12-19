#pragma once
#include <lvgl.h>

// Yu-Gi-Oh! Life Points for two players.
static const int YGO_START_LP = 8000;
static const int YGO_MAX_LP = 99999;
static const int YGO_SMALL_STEP = 100;
static const int YGO_BIG_STEP = 1000;
void ygo_build(lv_obj_t *screen);
void ygo_new_game();
void ygo_show_history();

// Riftbound 1v1 points: the first player to the victory score wins.
static const int RIFT_VICTORY = 8;
static const int RIFT_MAX = 20;
void riftbound_build(lv_obj_t *screen);
void riftbound_reset();

// Digimon Card Game memory gauge. Memory: negative = Player 1's side, positive = Player 2's.
static const int MEMORY_LIMIT = 10;
void memory_gauge_build(lv_obj_t *screen);
void memory_gauge_reset();

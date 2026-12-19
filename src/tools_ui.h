#pragma once
#include <lvgl.h>

// Extra Magic counters opened from the menu, each on its own screen.
enum Tool { TOOL_NONE, TOOL_MANA, TOOL_SCUTE, TOOL_TOKENS };

// Creates the (hidden) tool screens on `parent`.
void tools_ui_init(lv_obj_t *parent);

void tools_ui_open(Tool tool);
void tools_ui_close();
Tool tools_ui_current();

// Sets every tool's counts back to 0 (a new game of Magic).
void tools_ui_reset_all();

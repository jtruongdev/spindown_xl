#pragma once

// Pages and navigation: the home page (choose a game), the Magic page (choose how many
// players), each game's screen, its menu (opened with the button in the middle of the screen)
// and the counters.

void app_init();

// Call after a game changes what the menu button does (for example, a commander view opens).
void app_refresh_center();

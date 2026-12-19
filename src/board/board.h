#pragma once
#include <lvgl.h>

// Board bring-up (IO expander, display, touch) and the LVGL display and input driver.
void board_init();

// Portrait: LVGL lays out a 480x800 screen, shown turned a quarter turn on the panel. Touch
// follows. Landscape (800x480) otherwise.
void board_set_portrait(bool portrait);

// Runs LVGL and the serial commands below; call from loop().
void board_loop();

// Serial commands for testing without touching the screen (see tools/devctl.py):
//   tap X Y        press and release at (X, Y)
//   hold X Y MS    press at (X, Y) for MS milliseconds
//   shot           send a run-length encoded screenshot
//   who X Y        which object a tap at (X, Y) reaches
//   perf           LVGL time per loop since the last perf
//   mem            free internal RAM and PSRAM
//   boot           whether BOOT is held
//   off            turn off, as BOOT does
void board_poll_serial();

#pragma once
#include <lvgl.h>

// Board bring-up (IO expander, display, touch) and the LVGL display and input driver.
void board_init();

// Runs LVGL and the serial commands below; call from loop().
void board_loop();

// Serial commands for testing without touching the screen (see tools/devctl.py):
//   tap X Y        press and release at (X, Y)
//   hold X Y MS    press at (X, Y) for MS milliseconds
//   shot           send a run-length encoded screenshot
//   who X Y        which object a tap at (X, Y) reaches
//   perf           LVGL time per loop since the last perf
//   mem            free internal RAM and PSRAM
//   bat            battery reading
//   batfake MV C   pretend the battery reads MV millivolts, charging if C is 1 (MV 0 stops)
//   boot           whether BOOT is held
//   off            turn off, as BOOT does
void board_poll_serial();

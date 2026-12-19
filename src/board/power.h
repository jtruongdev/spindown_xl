#pragma once

// BOOT button.
//
// BOOT turns the board off: the backlight goes out and the ESP32 goes into deep sleep. Pressing
// BOOT again (or RESET) turns it back on with a fresh start. The board has no power switch, so
// "off" still draws a little from the battery (the power LED and the 5 V boost stay on).

void power_init();
void power_loop();          // call often: watches BOOT
void power_off();           // backlight off, deep sleep until BOOT is pressed
bool power_boot_pressed();  // BOOT's current state

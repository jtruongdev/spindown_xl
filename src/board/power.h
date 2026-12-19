#pragma once
#include <stdint.h>

// BOOT button and battery.
//
// BOOT turns the board off: the backlight goes out and the ESP32 goes into deep sleep. Pressing
// BOOT again (or RESET) turns it back on with a fresh start. The board has no power switch, so
// "off" still draws a little from the battery (the power LED and the 5 V boost stay on).
//
// The battery's 200K/100K divider (VBAT/3) only reaches test pad TP1. Wire TP1 to the AD pin of
// the Sensor AD header (GPIO6) and the battery level appears in the game menus.

struct BatteryStatus {
    bool known;     // false until TP1 is wired to GPIO6
    int millivolts;
    int percent;    // 0-100
    bool charging;  // a guess from jumps in voltage: the charger's state isn't wired to the ESP32
};

void power_init();
void power_loop();               // call often: watches BOOT and samples the battery
void power_off();                // backlight off, deep sleep until BOOT is pressed
bool power_boot_pressed();       // BOOT's current state
BatteryStatus battery_status();
void battery_fake(int mv, bool charging);  // testing: pretend; mv 0 stops

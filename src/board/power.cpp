#include "power.h"
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <esp_sleep.h>
#include <rom/ets_sys.h>
#include <soc/gpio_struct.h>
#include <soc/io_mux_reg.h>
#include "board_pins.h"

// ---- BOOT button ----
// BOOT pulls GPIO0 to ground (10K pull-up), but GPIO0 is also the panel's G3 data line, driven
// by the LCD peripheral the whole time. To read the button, GPIO0 stops driving for 2 µs: the
// pull-up lifts it unless BOOT is held. The panel sees at most ~30 pixels of one line with the
// G3 bit set for one frame, which is invisible.

static const gpio_num_t BOOT_PIN = GPIO_NUM_0;

bool power_boot_pressed() {
    static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&mux);
    uint32_t saved = GPIO.func_out_sel_cfg[BOOT_PIN].val;
    uint32_t enabled = GPIO.enable & (1u << BOOT_PIN);
    GPIO.func_out_sel_cfg[BOOT_PIN].oen_sel = 1;  // output enable from GPIO_ENABLE, not the LCD
    GPIO.enable_w1tc = 1u << BOOT_PIN;
    ets_delay_us(2);
    bool low = !(GPIO.in & (1u << BOOT_PIN));
    GPIO.func_out_sel_cfg[BOOT_PIN].val = saved;
    if (enabled) GPIO.enable_w1ts = 1u << BOOT_PIN;
    portEXIT_CRITICAL(&mux);
    return low;
}

// ---- Power ----

static bool boot_armed = false;   // BOOT counts only once seen released (it may still be held
static int boot_held = 0;         // from waking the board)
static uint32_t last_boot_poll = 0;

void power_init() {
    PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[BOOT_PIN]);  // read the pad while the LCD drives it
}

void power_off() {
    Serial.println("power: off");
    Serial.flush();
    // Backlight off: every expander output as before except the backlight.
    uint8_t out = EXIO_LCD_RST | EXIO_USB_SEL | EXIO_TP_RST;
    lgfx::i2c::transactionWrite(1, CH422G_ADDR_OUT, &out, 1, 400000);

    // Wait for BOOT to be let go, or it would wake the board straight away.
    uint32_t released_since = millis();
    while (millis() - released_since < 100) {
        if (power_boot_pressed()) released_since = millis();
        delay(10);
    }
    esp_sleep_enable_ext0_wakeup(BOOT_PIN, 0);
    esp_deep_sleep_start();
}

void power_loop() {
    uint32_t now = millis();
    if (now - last_boot_poll >= 40) {
        last_boot_poll = now;
        bool down = power_boot_pressed();
        if (!down) {
            boot_armed = true;
            boot_held = 0;
        } else if (boot_armed && ++boot_held >= 2) {  // held 40-80 ms: not a glitch
            power_off();
        }
    }
}

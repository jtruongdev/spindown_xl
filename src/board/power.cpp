#include "power.h"
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <driver/rtc_io.h>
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

// ---- Battery ----
// VBAT through the board's 200K/100K divider, wired from TP1 to GPIO6 (ADC1). Unwired, the pin
// floats; with the internal pull-down on it reads near 0 V, while the divider holds it above
// 0.4 V for any usable battery. That tells the two apart.

static const uint8_t BAT_PIN = 6;
static const int DIVIDER = 3;
static const uint32_t SAMPLE_MS = 2000;
static const int STEP_MV = 40;   // a jump this size within ~10 s: the charger came on or off
static const int HISTORY = 5;    // samples kept: 10 s

static BatteryStatus status = {false, 0, 0, false};
static int history[HISTORY];
static int history_count = 0;
static uint32_t last_sample = 0;

static int read_pin_mv(int samples) {
    uint32_t sum = 0;
    for (int i = 0; i < samples; i++) sum += analogReadMilliVolts(BAT_PIN);
    return sum / samples;
}

static bool wired() {
    rtc_gpio_pulldown_en((gpio_num_t)BAT_PIN);
    delay(2);
    int mv = read_pin_mv(4);
    rtc_gpio_pulldown_dis((gpio_num_t)BAT_PIN);
    delay(2);
    return mv > 150;
}

// Resting Li-ion voltage to charge left.
static int percent_for(int mv) {
    static const int16_t curve[][2] = {
        {4180, 100}, {4100, 90}, {4000, 79}, {3900, 64}, {3800, 48}, {3750, 38},
        {3700, 26}, {3650, 16}, {3600, 9}, {3500, 4}, {3300, 0},
    };
    const int n = sizeof curve / sizeof curve[0];
    if (mv >= curve[0][0]) return 100;
    for (int i = 1; i < n; i++) {
        if (mv >= curve[i][0]) {
            int v0 = curve[i][0], v1 = curve[i - 1][0], p0 = curve[i][1], p1 = curve[i - 1][1];
            return p0 + (p1 - p0) * (mv - v0) / (v1 - v0);
        }
    }
    return 0;
}

static void sample_battery() {
    if (!wired()) {
        status = {false, 0, 0, false};
        history_count = 0;
        return;
    }
    int mv = read_pin_mv(32) * DIVIDER;
    bool first = !status.known;
    status.known = true;
    status.millivolts = first ? mv : (status.millivolts * 3 + mv) / 4;  // smooth out noise

    // Plugging in the charger lifts the battery voltage at once; unplugging drops it. When it
    // was already plugged in at power-on, only a full-looking voltage gives it away.
    if (first) status.charging = mv >= 4150;
    if (history_count == HISTORY) {
        int before = history[0];
        if (mv - before >= STEP_MV) status.charging = true;
        if (before - mv >= STEP_MV) status.charging = false;
        memmove(history, history + 1, (HISTORY - 1) * sizeof history[0]);
        history_count--;
    }
    history[history_count++] = mv;
    status.percent = percent_for(status.millivolts);
}

static int fake_mv = 0;  // serial test override: "batfake MV CHARGING", "batfake 0" to stop
static bool fake_charging = false;

void battery_fake(int mv, bool charging) {
    fake_mv = mv;
    fake_charging = charging;
}

BatteryStatus battery_status() {
    if (fake_mv) return {true, fake_mv, percent_for(fake_mv), fake_charging};
    return status;
}

// ---- Power ----

static bool boot_armed = false;   // BOOT counts only once seen released (it may still be held
static int boot_held = 0;         // from waking the board)
static uint32_t last_boot_poll = 0;

void power_init() {
    PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[BOOT_PIN]);  // read the pad while the LCD drives it
    analogSetPinAttenuation(BAT_PIN, ADC_11db);
    sample_battery();
    last_sample = millis();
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
    if (now - last_sample >= SAMPLE_MS) {
        last_sample = now;
        sample_battery();
    }
}

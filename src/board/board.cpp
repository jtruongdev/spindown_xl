#include "board.h"
#include <Arduino.h>
#include <Wire.h>
#include <esp_heap_caps.h>
#include <string.h>
#include <src/indev/lv_indev_private.h>
#include <src/core/lv_obj_class_private.h>
#include "board_pins.h"
#include "lcd.h"
#include "power.h"

static LGFX lcd;

// ---- Board bring-up ----
// The CH422G expander drives the backlight, LCD reset and touch reset. Holding the GT911's
// INT low while its reset is released selects I2C address 0x5D.

static void ch422g_write(uint8_t addr, uint8_t value) {
    Wire.beginTransmission(addr);
    Wire.write(value);
    Wire.endTransmission();
}

static void expander_init() {
    Wire.begin(I2C_SDA, I2C_SCL);
    ch422g_write(CH422G_ADDR_MODE, 0x01);  // IO0-7 outputs

    const uint8_t base = EXIO_LCD_BL | EXIO_LCD_RST | EXIO_USB_SEL;
    ch422g_write(CH422G_ADDR_OUT, base);  // touch held in reset
    pinMode(TOUCH_INT, OUTPUT);
    digitalWrite(TOUCH_INT, LOW);
    delay(20);
    ch422g_write(CH422G_ADDR_OUT, base | EXIO_TP_RST);  // release touch reset
    delay(100);
    pinMode(TOUCH_INT, INPUT);

    Wire.end();  // the touch driver takes over the I2C pins
}

// ---- Touch, with an injected press for serial testing ----

static uint32_t fake_until = 0;
static int16_t fake_x, fake_y;

static uint32_t flush_us = 0;

static uint16_t *rotate_buf;  // a turned copy of one LVGL buffer, for portrait

// The panel's framebuffer holds RGB565 with its bytes swapped. Swapping LVGL's buffer first
// (in internal RAM) lets LovyanGFX copy rows straight in with memcpy instead of converting
// pixel by pixel.
//
// In portrait (LV_DISPLAY_ROTATION_90) LVGL draws 480x800 and leaves the turning to us: logical
// (x, y) goes to panel (y, 479 - x), the same mapping LVGL applies to touch points.
static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
    uint32_t t0 = micros();
    int32_t w = lv_area_get_width(area), h = lv_area_get_height(area);
    lv_draw_sw_rgb565_swap(px, w * h);
    if (lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_90) {
        // Logical column x becomes panel row (479 - x); its pixels keep their order.
        const uint16_t *src = (const uint16_t *)px;
        uint16_t *dst = rotate_buf;
        for (int32_t x = w - 1; x >= 0; x--) {
            const uint16_t *col = src + x;
            for (int32_t y = 0; y < h; y++, col += w) *dst++ = *col;
        }
        lcd.pushImage(area->y1, LCD_HEIGHT - 1 - area->x2, h, w, (lgfx::swap565_t *)rotate_buf);
    } else {
        lcd.pushImage(area->x1, area->y1, w, h, (lgfx::swap565_t *)px);
    }
    flush_us += micros() - t0;
    lv_display_flush_ready(disp);
}

void board_set_portrait(bool portrait) {
    lv_display_t *disp = lv_display_get_default();
    lv_display_rotation_t r = portrait ? LV_DISPLAY_ROTATION_90 : LV_DISPLAY_ROTATION_0;
    if (lv_display_get_rotation(disp) == r) return;
    lv_display_set_rotation(disp, r);
    lv_obj_invalidate(lv_screen_active());
}

static void touch_cb(lv_indev_t *, lv_indev_data_t *data) {
    if ((int32_t)(fake_until - millis()) > 0) {
        data->point.x = fake_x;
        data->point.y = fake_y;
        data->state = LV_INDEV_STATE_PRESSED;
        return;
    }
    uint16_t x, y;
    if (lcd.getTouch(&x, &y)) {
        data->point.x = x;
        data->point.y = y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static uint32_t tick_cb() { return millis(); }

void board_init() {
    expander_init();
    lcd.init();
    lcd.fillScreen(0);

    lv_init();
    lv_tick_set_cb(tick_cb);

    const size_t buf_bytes = LCD_WIDTH * 48 * sizeof(uint16_t);
    void *buf1 = heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    void *buf2 = heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!buf1 || !buf2) {  // fall back to PSRAM
        free(buf1);
        free(buf2);
        buf1 = heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);
        buf2 = heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);
    }

    rotate_buf = (uint16_t *)heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!rotate_buf) rotate_buf = (uint16_t *)heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);

    lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_buffers(disp, buf1, buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_cb);
    lv_indev_set_long_press_time(indev, 450);
    indev->long_press_repeat_time = 90;  // no setter in LVGL 9.2

    power_init();
}

// ---- Serial test commands ----

// Screenshot: "SHOT w h\n", then runs of (count, rgb565) as little-endian uint16 pairs,
// then "\nEND\n".
static void send_screenshot() {
    static uint16_t line[LCD_WIDTH];
    Serial.printf("SHOT %d %d\n", LCD_WIDTH, LCD_HEIGHT);
    uint16_t run_value = 0, run_len = 0;
    auto flush_run = [&]() {
        if (!run_len) return;
        uint16_t pair[2] = {run_len, run_value};
        Serial.write((const uint8_t *)pair, sizeof pair);
        run_len = 0;
    };
    for (int y = 0; y < LCD_HEIGHT; y++) {
        lcd.readRect(0, y, LCD_WIDTH, 1, (lgfx::rgb565_t *)line);
        for (int x = 0; x < LCD_WIDTH; x++) {
            if (run_len && (line[x] != run_value || run_len == 0xFFFF)) flush_run();
            if (!run_len) run_value = line[x];
            run_len++;
        }
    }
    flush_run();
    Serial.print("\nEND\n");
}

static uint32_t perf_max_us = 0, perf_total_us = 0, perf_count = 0;

void board_loop() {
    board_poll_serial();
    power_loop();
    uint32_t t0 = micros();
    lv_timer_handler();
    uint32_t dt = micros() - t0;
    if (dt > perf_max_us) perf_max_us = dt;
    perf_total_us += dt;
    perf_count++;
}

void board_poll_serial() {
    static char buf[64];
    static size_t len = 0;
    while (Serial.available()) {
        char c = Serial.read();
        if (c != '\n' && c != '\r') {
            if (len < sizeof buf - 1) buf[len++] = c;
            continue;
        }
        buf[len] = 0;
        len = 0;
        int x, y, ms;
        if (sscanf(buf, "tap %d %d", &x, &y) == 2) {
            fake_x = x, fake_y = y, fake_until = millis() + 80;
            Serial.printf("OK tap %d %d\n", x, y);
        } else if (sscanf(buf, "hold %d %d %d", &x, &y, &ms) == 3) {
            fake_x = x, fake_y = y, fake_until = millis() + ms;
            Serial.printf("OK hold %d %d %d\n", x, y, ms);
        } else if (sscanf(buf, "who %d %d", &x, &y) == 2) {
            // Which object a tap at (x, y) would reach, and its parents.
            lv_point_t pt = {x, y};
            lv_obj_t *o = lv_indev_search_obj(lv_screen_active(), &pt);
            Serial.printf("OK who %d %d:", x, y);
            for (; o; o = lv_obj_get_parent(o))
                Serial.printf(" %p(%s%s %dx%d@%d,%d kids=%d)", o, lv_obj_get_class(o)->name ? lv_obj_get_class(o)->name : "?",
                              lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN) ? ",hidden" : "", (int)lv_obj_get_width(o),
                              (int)lv_obj_get_height(o), (int)lv_obj_get_x(o), (int)lv_obj_get_y(o),
                              (int)lv_obj_get_child_count(o));
            Serial.println();
        } else if (strcmp(buf, "shot") == 0) {
            send_screenshot();
        } else if (strcmp(buf, "perf") == 0) {
            // LVGL time per loop since the last "perf": the longest and the average.
            Serial.printf("OK perf max %u us, avg %u us over %u loops, flush total %u us\n", (unsigned)perf_max_us,
                          (unsigned)(perf_count ? perf_total_us / perf_count : 0), (unsigned)perf_count,
                          (unsigned)flush_us);
            perf_max_us = perf_total_us = perf_count = flush_us = 0;
        } else if (strcmp(buf, "mem") == 0) {
            Serial.printf("OK heap %u psram %u\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
        } else if (strcmp(buf, "boot") == 0) {
            Serial.printf("OK boot %s\n", power_boot_pressed() ? "pressed" : "released");
        } else if (strcmp(buf, "off") == 0) {
            Serial.println("OK off");
            power_off();
        }
    }
}

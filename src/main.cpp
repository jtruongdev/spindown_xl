#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>
#include <esp_heap_caps.h>
#include "board.h"
#include "display.h"

static LGFX lcd;

// ---------------------------------------------------------------------------
// Board bring-up: CH422G expander drives backlight, LCD reset and touch reset.
// Holding GT911 INT low while releasing its reset selects I2C address 0x5D.
// ---------------------------------------------------------------------------
static void ch422g_write(uint8_t addr, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(value);
  Wire.endTransmission();
}

static void board_init() {
  Wire.begin(I2C_SDA, I2C_SCL);
  ch422g_write(CH422G_ADDR_MODE, 0x01);  // IO0-7 outputs

  const uint8_t base = EXIO_LCD_BL | EXIO_LCD_RST | EXIO_USB_SEL;
  ch422g_write(CH422G_ADDR_OUT, base);   // touch held in reset
  pinMode(TOUCH_INT, OUTPUT);
  digitalWrite(TOUCH_INT, LOW);
  delay(20);
  ch422g_write(CH422G_ADDR_OUT, base | EXIO_TP_RST);  // release touch reset
  delay(100);
  pinMode(TOUCH_INT, INPUT);

  Wire.end();  // touch driver takes over the I2C pins
}

// ---------------------------------------------------------------------------
// LVGL glue
// ---------------------------------------------------------------------------
static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px) {
  lcd.pushImage(area->x1, area->y1, lv_area_get_width(area), lv_area_get_height(area),
                (lgfx::rgb565_t *)px);
  lv_display_flush_ready(disp);
}

static void touch_cb(lv_indev_t *, lv_indev_data_t *data) {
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

static void lvgl_init() {
  lv_init();
  lv_tick_set_cb(tick_cb);

  const size_t buf_px = LCD_WIDTH * 40;
  const size_t buf_bytes = buf_px * sizeof(uint16_t);
  void *buf1 = heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  void *buf2 = heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!buf1 || !buf2) {  // fall back to PSRAM
    free(buf1);
    free(buf2);
    buf1 = heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);
    buf2 = heap_caps_malloc(buf_bytes, MALLOC_CAP_SPIRAM);
  }

  lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
  lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(disp, flush_cb);
  lv_display_set_buffers(disp, buf1, buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touch_cb);
}

// ---------------------------------------------------------------------------
// Demo UI -- replace with your app
// ---------------------------------------------------------------------------
static lv_obj_t *count_label;
static int counter = 0;

static void button_cb(lv_event_t *) {
  lv_label_set_text_fmt(count_label, "Taps: %d", ++counter);
}

static void ui_init() {
  lv_obj_t *scr = lv_screen_active();
  lv_obj_set_style_bg_color(scr, lv_color_hex(0x101418), 0);

  lv_obj_t *title = lv_label_create(scr);
  lv_label_set_text(title, "spindown_xl");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_48, 0);
  lv_obj_set_style_text_color(title, lv_color_white(), 0);
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);

  count_label = lv_label_create(scr);
  lv_label_set_text(count_label, "Taps: 0");
  lv_obj_set_style_text_color(count_label, lv_color_hex(0xB0BEC5), 0);
  lv_obj_align(count_label, LV_ALIGN_CENTER, 0, -40);

  lv_obj_t *btn = lv_button_create(scr);
  lv_obj_set_size(btn, 220, 80);
  lv_obj_align(btn, LV_ALIGN_CENTER, 0, 50);
  lv_obj_add_event_cb(btn, button_cb, LV_EVENT_CLICKED, nullptr);
  lv_obj_t *btn_label = lv_label_create(btn);
  lv_label_set_text(btn_label, "Tap me");
  lv_obj_center(btn_label);

  lv_obj_t *slider = lv_slider_create(scr);
  lv_obj_set_width(slider, 500);
  lv_obj_align(slider, LV_ALIGN_BOTTOM_MID, 0, -50);
}

void setup() {
  Serial.begin(115200);
  board_init();
  lcd.init();
  lvgl_init();
  ui_init();
  Serial.printf("spindown_xl up. PSRAM free: %u bytes\n", (unsigned)ESP.getFreePsram());
}

void loop() {
  lv_timer_handler();
  delay(5);
}

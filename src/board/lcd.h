#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include "board_pins.h"

// LovyanGFX driver for the 7" ST7262 RGB panel + GT911 touch.
class LGFX : public lgfx::LGFX_Device {
public:
  lgfx::Bus_RGB _bus;
  lgfx::Panel_RGB _panel;
  lgfx::Touch_GT911 _touch;

  LGFX() {
    {
      auto cfg = _panel.config();
      cfg.memory_width = LCD_WIDTH;
      cfg.memory_height = LCD_HEIGHT;
      cfg.panel_width = LCD_WIDTH;
      cfg.panel_height = LCD_HEIGHT;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      _panel.config(cfg);
    }
    {
      auto cfg = _panel.config_detail();
      cfg.use_psram = 1;
      _panel.config_detail(cfg);
    }
    {
      auto cfg = _bus.config();
      cfg.panel = &_panel;
      // Blue
      cfg.pin_d0 = GPIO_NUM_14;   // B3
      cfg.pin_d1 = GPIO_NUM_38;   // B4
      cfg.pin_d2 = GPIO_NUM_18;   // B5
      cfg.pin_d3 = GPIO_NUM_17;   // B6
      cfg.pin_d4 = GPIO_NUM_10;   // B7
      // Green
      cfg.pin_d5 = GPIO_NUM_39;   // G2
      cfg.pin_d6 = GPIO_NUM_0;    // G3
      cfg.pin_d7 = GPIO_NUM_45;   // G4
      cfg.pin_d8 = GPIO_NUM_48;   // G5
      cfg.pin_d9 = GPIO_NUM_47;   // G6
      cfg.pin_d10 = GPIO_NUM_21;  // G7
      // Red
      cfg.pin_d11 = GPIO_NUM_1;   // R3
      cfg.pin_d12 = GPIO_NUM_2;   // R4
      cfg.pin_d13 = GPIO_NUM_42;  // R5
      cfg.pin_d14 = GPIO_NUM_41;  // R6
      cfg.pin_d15 = GPIO_NUM_40;  // R7

      cfg.pin_henable = GPIO_NUM_5;
      cfg.pin_vsync = GPIO_NUM_3;
      cfg.pin_hsync = GPIO_NUM_46;
      cfg.pin_pclk = GPIO_NUM_7;
      cfg.freq_write = 14000000;

      cfg.hsync_polarity = 0;
      cfg.hsync_front_porch = 8;
      cfg.hsync_pulse_width = 4;
      cfg.hsync_back_porch = 8;
      cfg.vsync_polarity = 0;
      cfg.vsync_front_porch = 8;
      cfg.vsync_pulse_width = 4;
      cfg.vsync_back_porch = 8;
      cfg.pclk_active_neg = 1;
      cfg.de_idle_high = 0;
      cfg.pclk_idle_high = 0;
      _bus.config(cfg);
    }
    _panel.setBus(&_bus);

    {
      auto cfg = _touch.config();
      cfg.x_min = 0;
      cfg.x_max = LCD_WIDTH - 1;
      cfg.y_min = 0;
      cfg.y_max = LCD_HEIGHT - 1;
      cfg.pin_int = -1;  // polled; INT is only used to pick the I2C address at reset
      cfg.pin_rst = -1;  // reset is on the CH422G expander
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      cfg.i2c_port = 1;
      cfg.pin_sda = I2C_SDA;
      cfg.pin_scl = I2C_SCL;
      cfg.freq = 400000;
      cfg.i2c_addr = 0x5D;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};

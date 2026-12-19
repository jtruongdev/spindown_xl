#pragma once
// Pin map for the Waveshare ESP32-S3-Touch-LCD-7 (800x480).

#define LCD_WIDTH  800
#define LCD_HEIGHT 480

// Shared I2C bus: GT911 touch + CH422G IO expander
#define I2C_SDA 8
#define I2C_SCL 9

// GT911 touch
#define TOUCH_INT 4

// CH422G IO expander (I2C)
#define CH422G_ADDR_MODE 0x24  // write 0x01 => IO0-7 as outputs
#define CH422G_ADDR_OUT  0x38  // write output byte for EXIO0-7
// EXIO bits
#define EXIO_TP_RST  (1 << 1)
#define EXIO_LCD_BL  (1 << 2)
#define EXIO_LCD_RST (1 << 3)
#define EXIO_SD_CS   (1 << 4)
#define EXIO_USB_SEL (1 << 5)

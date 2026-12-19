# spindown_xl

Firmware for the **Waveshare ESP32-S3-Touch-LCD-7** (800×480 RGB display, GT911 capacitive touch, 8 MB flash, 8 MB PSRAM).

Stack: PlatformIO · Arduino (ESP32 core 2.x) · [LovyanGFX](https://github.com/lovyan03/LovyanGFX) (display + touch driver) · [LVGL 9](https://lvgl.io) (UI).

## Layout

| Path | What |
|---|---|
| `platformio.ini` | Board, memory, and library config |
| `src/main.cpp` | Board bring-up, LVGL glue, and the demo UI (`ui_init()`, the part to replace with your app) |
| `include/display.h` | LovyanGFX panel/touch driver config (pins, timings) |
| `include/board.h` | Pin map and CH422G IO-expander bits |
| `include/lv_conf.h` | LVGL settings (fonts, memory) |

## Build & flash

Use the PlatformIO extension in VS Code (Build / Upload / Monitor buttons in the status bar), or the CLI:

```sh
pio run                 # build
pio run -t upload       # flash
pio device monitor      # serial log at 115200
```

The board has two USB-C ports: **UART** (CH343 chip) and **USB** (native). Both can flash. `Serial` output goes to the UART port. To log through the native port instead, set `ARDUINO_USB_CDC_ON_BOOT=1` in `platformio.ini`.

If an upload can't connect, hold **BOOT**, tap **RESET**, release **BOOT**, then retry.

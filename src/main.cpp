#include <Arduino.h>
#include <lvgl.h>
#include "app.h"
#include "board/board.h"

// Rasterizing big glyphs (Tiny TTF) needs more than the default 8 KB of stack.
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

void setup() {
    Serial.begin(921600);
    board_init();
    app_init();
    Serial.printf("spindown_xl ready. heap %u, psram %u\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
}

void loop() {
    board_loop();
    delay(5);
}

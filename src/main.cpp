#include <Arduino.h>
#include <lvgl.h>
#include "app.h"
#include "board/board.h"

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

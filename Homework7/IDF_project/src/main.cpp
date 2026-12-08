#include "buzzer.hpp"
#include "game.hpp"
#include "lcd.hpp"
#include "sensors.hpp"
#include "storage.hpp"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void app_main(void) {
    storageInit();
    lcdInit();
    buzzerInit();
    sensorsInit();
    gameInit();

    while (true) {
        int64_t nowMs = esp_timer_get_time() / 1000;
        buzzerUpdate(nowMs);
        gameUpdate(nowMs);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
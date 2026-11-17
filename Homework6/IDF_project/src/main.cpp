#include "hardware.h"
#include "elevator.h"
#include "esp_log.h"

static const char *TAG = "MAIN";

extern "C" void app_main(void) {
    configureGpios();
    configureBuzzer();

    ESP_LOGI(TAG, "System Initializing Multi-Tasking Architecture...");

    xTaskCreatePinnedToCore(
        buttonPollingTask,
        "ButtonTask",
        4096,
        nullptr,
        2,
        nullptr,
        0 // Core 0
    );

    xTaskCreatePinnedToCore(
        elevatorControlTask,
        "ElevatorTask",
        4096,
        nullptr,
        2,
        nullptr,
        1 // Core 1
    );
}
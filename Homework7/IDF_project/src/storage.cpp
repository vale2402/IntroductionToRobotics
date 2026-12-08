#include "storage.hpp"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace {
static const char *TAG = "STORAGE";
constexpr const char *NVS_NAMESPACE = "skewer_game";
constexpr const char *KEY_HIGHSCORE = "high_score";
} // namespace

void storageInit() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_LOGI(TAG, "NVS initialized");
}

int storageGetHighScore() {
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        return 0;
    }
    int32_t score = 0;
    nvs_get_i32(handle, KEY_HIGHSCORE, &score);
    nvs_close(handle);
    return static_cast<int>(score);
}

void storageSaveHighScore(int score) {
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        ESP_LOGW(TAG, "Failed to open NVS for write");
        return;
    }
    nvs_set_i32(handle, KEY_HIGHSCORE, static_cast<int32_t>(score));
    nvs_commit(handle);
    nvs_close(handle);
    ESP_LOGI(TAG, "Saved new high score: %d", score);
}
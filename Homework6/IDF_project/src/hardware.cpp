#include "hardware.h"

constexpr uint8_t FLOOR_DIGITS[4] = {
    0b00000000, // 0: Blank
    0b01100000, // 1: B, C
    0b11011010, // 2: A, B, D, E, G
    0b11110010  // 3: A, B, C, D, G
};

void configureGpios() {
    gpio_config_t out_conf = {};
    out_conf.pin_bit_mask = (1ULL << LED_FLOOR_1) | (1ULL << LED_FLOOR_2) |
                            (1ULL << LED_FLOOR_3) | (1ULL << LED_MOVING)  |
                            (1ULL << SR_DS)       | (1ULL << SR_ST_CP)    |
                            (1ULL << SR_SH_CP)    | (1ULL << SEG_GND_COM);
    out_conf.mode = GPIO_MODE_OUTPUT;
    out_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    out_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    out_conf.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&out_conf));

    gpio_set_level(LED_FLOOR_1, 0);
    gpio_set_level(LED_FLOOR_2, 0);
    gpio_set_level(LED_FLOOR_3, 0);
    gpio_set_level(LED_MOVING, 0);
    gpio_set_level(SEG_GND_COM, 0);

    gpio_config_t in_conf = {};
    in_conf.pin_bit_mask = (1ULL << BTN_FLOOR_1) |
                           (1ULL << BTN_FLOOR_2) |
                           (1ULL << BTN_FLOOR_3) |
                           (1ULL << BTN_DOOR_CTRL) |
                           (1ULL << BTN_EMERGENCY);
    in_conf.mode = GPIO_MODE_INPUT;
    in_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    in_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    in_conf.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&in_conf));
}

void displayFloor(uint8_t floor) {
    if (floor < 1 || floor > 3) return;
    uint8_t data = FLOOR_DIGITS[floor];

    gpio_set_level(SR_ST_CP, 0);
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(SR_SH_CP, 0);
        uint8_t bit = (data >> i) & 1U;
        gpio_set_level(SR_DS, bit);
        gpio_set_level(SR_SH_CP, 1);
    }
    gpio_set_level(SR_ST_CP, 1);
}

void setFloorLed(uint8_t floor, int level) {
    if (floor == 1) gpio_set_level(LED_FLOOR_1, level);
    else if (floor == 2) gpio_set_level(LED_FLOOR_2, level);
    else if (floor == 3) gpio_set_level(LED_FLOOR_3, level);
}

constexpr ledc_mode_t PWM_MODE       = LEDC_LOW_SPEED_MODE;
constexpr ledc_timer_t PWM_TIMER     = LEDC_TIMER_0;
constexpr ledc_channel_t BUZZER_CHAN = LEDC_CHANNEL_0;
constexpr uint32_t PWM_MAX_DUTY      = (1U << 10) - 1;

bool buzzerActive = false;
TickType_t buzzerStartTick = 0;
uint32_t currentBuzzerDuration = 0;

void configureBuzzer() {
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode = PWM_MODE;
    timer_conf.timer_num = PWM_TIMER;
    timer_conf.duty_resolution = LEDC_TIMER_10_BIT;
    timer_conf.freq_hz = 1000;
    timer_conf.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

    ledc_channel_config_t chan_conf = {};
    chan_conf.gpio_num = BUZZER_GPIO;
    chan_conf.speed_mode = PWM_MODE;
    chan_conf.channel = BUZZER_CHAN;
    chan_conf.timer_sel = PWM_TIMER;
    chan_conf.duty = 0;
    chan_conf.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&chan_conf));

    ESP_ERROR_CHECK(ledc_fade_func_install(0));
}

void startBuzzerTone(uint32_t freqHz, uint32_t durationMs) {
    ledc_set_freq(PWM_MODE, PWM_TIMER, freqHz);
    ESP_ERROR_CHECK(ledc_set_duty_and_update(PWM_MODE, BUZZER_CHAN, PWM_MAX_DUTY / 2, 0));
    buzzerActive = true;
    buzzerStartTick = xTaskGetTickCount();
    currentBuzzerDuration = durationMs;
}

void updateBuzzer(TickType_t now) {
    if (buzzerActive && (now - buzzerStartTick) >= pdMS_TO_TICKS(currentBuzzerDuration)) {
        ESP_ERROR_CHECK(ledc_set_duty_and_update(PWM_MODE, BUZZER_CHAN, 0, 0));
        buzzerActive = false;
    }
}
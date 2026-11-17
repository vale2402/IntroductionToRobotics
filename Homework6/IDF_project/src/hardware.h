#pragma once

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

constexpr gpio_num_t LED_FLOOR_1    = GPIO_NUM_16;
constexpr gpio_num_t LED_FLOOR_2    = GPIO_NUM_17;
constexpr gpio_num_t LED_FLOOR_3    = GPIO_NUM_18;
constexpr gpio_num_t LED_MOVING     = GPIO_NUM_19;

constexpr gpio_num_t BTN_FLOOR_1    = GPIO_NUM_21;
constexpr gpio_num_t BTN_FLOOR_2    = GPIO_NUM_22;
constexpr gpio_num_t BTN_FLOOR_3    = GPIO_NUM_23;
constexpr gpio_num_t BTN_DOOR_CTRL  = GPIO_NUM_12;
constexpr gpio_num_t BTN_EMERGENCY  = GPIO_NUM_14;

constexpr gpio_num_t SR_DS          = GPIO_NUM_26;
constexpr gpio_num_t SR_ST_CP       = GPIO_NUM_27;
constexpr gpio_num_t SR_SH_CP       = GPIO_NUM_32;
constexpr gpio_num_t SEG_GND_COM    = GPIO_NUM_33;
constexpr gpio_num_t BUZZER_GPIO    = GPIO_NUM_25;

void configureGpios();
void configureBuzzer();
void displayFloor(uint8_t floor);
void setFloorLed(uint8_t floor, int level);
void startBuzzerTone(uint32_t freqHz, uint32_t durationMs);
void updateBuzzer(TickType_t now);
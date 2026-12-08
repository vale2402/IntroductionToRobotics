#pragma once

#include <cstdint>
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"

constexpr bool  IR_ACTIVE_LOW      = true;
constexpr bool  BUZZER_ACTIVE_LOW  = false;
constexpr int   LDR_DARK_THRESHOLD = 1850;
constexpr float SHAKE_THRESHOLD_G  = 0.65f;
constexpr bool  FLIP_VERTICAL      = false;
constexpr int   WIN_HEIGHT         = 12;

constexpr gpio_num_t LCD_RS = GPIO_NUM_23;
constexpr gpio_num_t LCD_E  = GPIO_NUM_22;
constexpr gpio_num_t LCD_DATA[4] = {
    GPIO_NUM_21, GPIO_NUM_19, GPIO_NUM_18, GPIO_NUM_17
};

constexpr gpio_num_t IR_LEFT_PIN  = GPIO_NUM_33;
constexpr gpio_num_t IR_RIGHT_PIN = GPIO_NUM_32;
constexpr gpio_num_t BUZZER_PIN   = GPIO_NUM_16;

constexpr gpio_num_t SDA_PIN = GPIO_NUM_25;
constexpr gpio_num_t SCL_PIN = GPIO_NUM_26;

constexpr adc_channel_t LDR_CHANNEL = ADC_CHANNEL_6; // GPIO34


constexpr uint8_t CHAR_GOLDEN_FRUIT = 0;
constexpr uint8_t CHAR_SKEWER_F1    = 1;
constexpr uint8_t CHAR_SKEWER_F2    = 2;
constexpr uint8_t CHAR_STICK_TIP    = 3;
constexpr uint8_t CHAR_FRUIT_F1     = 4;
constexpr uint8_t CHAR_FRUIT_F2     = 5;
constexpr uint8_t CHAR_BOMB         = 6;
constexpr uint8_t CHAR_FLASH        = 7;


constexpr uint8_t CHAR_MENU_CROWN    = 1;
constexpr uint8_t CHAR_MENU_SHURIKEN = 2;
constexpr uint8_t CHAR_MENU_ARROW    = 3;
constexpr uint8_t CHAR_MENU_CURTAIN  = 4;
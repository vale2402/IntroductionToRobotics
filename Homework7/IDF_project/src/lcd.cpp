#include "lcd.hpp"
#include "config.hpp"
#include <cstdio>
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

// Bank 1: Gameplay glyphs (rotated 90 deg for vertical LCD)
const uint8_t GAME_GLYPHS[8][8] = {
    // 0: Golden Fruit (hollow diamond)
    {0b00000, 0b00100, 0b01010, 0b10001, 0b01010, 0b00100, 0b00000, 0b00000},
    // 1: Skewered fruit frame 1
    {0b00000, 0b01110, 0b11111, 0b11111, 0b11111, 0b11111, 0b01110, 0b00000},
    // 2: Skewered fruit frame 2 (shine)
    {0b00000, 0b01110, 0b11011, 0b11111, 0b11111, 0b11111, 0b01110, 0b00000},
    // 3: Skewer tip
    {0b00000, 0b11000, 0b11110, 0b11111, 0b11110, 0b11000, 0b00000, 0b00000},
    // 4: Falling fruit frame 1
    {0b00000, 0b01100, 0b11110, 0b11111, 0b11110, 0b01100, 0b00000, 0b00000},
    // 5: Falling fruit frame 2
    {0b00000, 0b01110, 0b11010, 0b11111, 0b11110, 0b01100, 0b00000, 0b00000},
    // 6: Bomb / rotten fruit
    {0b10001, 0b01010, 0b00100, 0b01110, 0b00100, 0b01010, 0b10001, 0b00000},
    // 7: Cut / Hit flash
    {0b10101, 0b01110, 0b11111, 0b01110, 0b11111, 0b01110, 0b10101, 0b00000}
};

// Bank 2: Menu & Transition glyphs (upright for horizontal text)
const uint8_t MENU_GLYPHS[4][8] = {
    // 0: Crown
    {0b00000, 0b00000, 0b10101, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000},
    // 1: Shuriken
    {0b00000, 0b00000, 0b00100, 0b01110, 0b11011, 0b01110, 0b00100, 0b00000},
    // 2: Menu Arrow
    {0b00000, 0b00100, 0b00110, 0b11111, 0b00110, 0b00100, 0b00000, 0b00000},
    // 3: Curtain / Wipe Block (retro checkerboard)
    {0b10101, 0b01010, 0b10101, 0b01010, 0b10101, 0b01010, 0b10101, 0b01010}
};

void writeNibble(uint8_t value) {
    for (int i = 0; i < 4; i++) {
        gpio_set_level(LCD_DATA[i], (value >> i) & 1);
    }
    esp_rom_delay_us(1);
    gpio_set_level(LCD_E, 1);
    esp_rom_delay_us(2);
    gpio_set_level(LCD_E, 0);
    esp_rom_delay_us(1);
}

void writeByte(uint8_t value, bool data) {
    gpio_set_level(LCD_RS, data ? 1 : 0);
    writeNibble(value >> 4);
    writeNibble(value & 0x0F);
    esp_rom_delay_us(50);
}

} // namespace

void lcdCommand(uint8_t command) {
    writeByte(command, false);
    if (command == 0x01 || command == 0x02) esp_rom_delay_us(2000);
}

void lcdData(uint8_t value) { writeByte(value, true); }

void lcdSetCursor(uint8_t column, uint8_t row) {
    if (column >= 16 || row >= 2) return;
    lcdCommand((row == 0 ? 0x80 : 0xC0) + column);
}

void lcdPrint(const char *text) {
    while (*text) lcdData(static_cast<uint8_t>(*text++));
}

void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]) {
    if (slot >= 8) return;
    lcdCommand(0x40 | (slot << 3));
    for (int i = 0; i < 8; i++) lcdData(pattern[i] & 0x1F);
}

void lcdLoadGameChars() {
    for (uint8_t i = 0; i < 8; i++) lcdCreateChar(i, GAME_GLYPHS[i]);
}

void lcdLoadMenuChars() {
    for (uint8_t i = 0; i < 4; i++) lcdCreateChar(i + 1, MENU_GLYPHS[i]);
}

void lcdRenderMessage(const char *line0, const char *line1) {
    char p0[17], p1[17];
    snprintf(p0, sizeof(p0), "%-16.16s", line0);
    snprintf(p1, sizeof(p1), "%-16.16s", line1);
    lcdSetCursor(0, 0); lcdPrint(p0);
    lcdSetCursor(0, 1); lcdPrint(p1);
}

void lcdInit() {
    gpio_config_t config = {};
    config.pin_bit_mask = (1ULL << LCD_RS) | (1ULL << LCD_E);
    for (gpio_num_t pin : LCD_DATA) config.pin_bit_mask |= (1ULL << pin);
    config.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&config));

    gpio_set_level(LCD_RS, 0);
    gpio_set_level(LCD_E, 0);
    vTaskDelay(pdMS_TO_TICKS(50));

    writeNibble(0x03); esp_rom_delay_us(5000);
    writeNibble(0x03); esp_rom_delay_us(5000);
    writeNibble(0x03); esp_rom_delay_us(200);
    writeNibble(0x02);

    lcdCommand(0x28);
    lcdCommand(0x08);
    lcdCommand(0x01);
    lcdCommand(0x06);
    lcdCommand(0x0C);

    lcdLoadMenuChars();
}
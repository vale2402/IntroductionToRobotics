#pragma once

#include <cstdint>

void lcdInit();
void lcdLoadGameChars();
void lcdLoadMenuChars();
void lcdCommand(uint8_t command);
void lcdData(uint8_t value);
void lcdSetCursor(uint8_t column, uint8_t row);
void lcdPrint(const char *text);
void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]);
void lcdRenderMessage(const char *line0, const char *line1);
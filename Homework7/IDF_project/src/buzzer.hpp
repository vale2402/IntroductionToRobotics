#pragma once

#include <cstdint>

enum class SoundEffect {
    MENU_CLICK,
    MISS,
    GOLDEN,
    POWERUP,
    LEVEL_UP,
    GAME_OVER,
    NEW_RECORD,
    NINJA_UNLOCK
};

void buzzerInit();
void buzzerPlay(SoundEffect sfx);
void buzzerPlayCatch(int combo);
void buzzerUpdate(int64_t nowMs);
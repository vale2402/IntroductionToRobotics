#include "game.hpp"
#include "buzzer.hpp"
#include "config.hpp"
#include "lcd.hpp"
#include "sensors.hpp"
#include "storage.hpp"
#include <cstdio>
#include "esp_log.h"
#include "esp_random.h"

namespace {

static const char *TAG = "GAME";

enum class GameMode  { CLASSIC = 0, ENDLESS = 1, VERSUS_2P = 2 };
enum class GameState { START, TRANSITION, PLAYING, LEVEL_CLEAR, GAME_OVER };
enum class ItemType  { FRUIT, GOLDEN, BOMB };

struct FallingItem {
    bool active   = false;
    ItemType type = ItemType::FRUIT;
    int lane      = 0;
    int pos       = 15;
};

constexpr int MAX_ITEMS = 6;
FallingItem items[MAX_ITEMS];

GameMode  selectedMode = GameMode::CLASSIC;
GameState state        = GameState::START;
GameState nextState    = GameState::PLAYING;

bool ninjaMode   = false;
int  highScore   = 0;


int playerLane   = 0;
int stickHeight  = 1;
int level        = 1;
int score        = 0;
int combo        = 0;


int p1Height     = 1;
int p2Height     = 1;
int winner2P     = 0;


int     animFrame      = 0;
int     wipeCol        = 0;
bool    prevIrL        = false;
bool    prevIrR        = false;
int64_t lastFallMs     = 0;
int64_t lastSpawnMs    = 0;
int64_t lastAnimMs     = 0;
int64_t lastWipeMs     = 0;
int64_t stateChangeMs  = 0;
int64_t flashUntilMs   = 0;
int64_t p2FlashUntilMs = 0;
int64_t slowMoUntilMs  = 0;
int64_t slowMoReadyMs  = 0;
int64_t shakeReadyMs   = 0;

const char *modeName(GameMode m) {
    switch (m) {
        case GameMode::CLASSIC:   return "CLASSIC";
        case GameMode::ENDLESS:   return "ENDLESS";
        case GameMode::VERSUS_2P: return "2P VS  ";
    }
    return "CLASSIC";
}

const char *levelTitle(int lvl) {
    if (lvl == 1) return "Classic";
    if (lvl == 2) return "Bombs!";
    if (lvl == 3) return "Gold Rush";
    return "Chaos!";
}

void clearItems() {
    for (auto &it : items) it.active = false;
}

void renderStartScreen() {
    char l0[32], l1[32];
    if (ninjaMode) {
        snprintf(l0, sizeof(l0), "%cNINJA 3X HI:%d", CHAR_MENU_SHURIKEN, CHAR_MENU_SHURIKEN);
    } else {
        snprintf(l0, sizeof(l0), "SKEWER %cHI:%d", CHAR_MENU_CROWN, highScore);
    }
    snprintf(l1, sizeof(l1), "%c%s  R:GO", CHAR_MENU_ARROW, modeName(selectedMode));
    lcdRenderMessage(l0, l1);
}

void beginTransition(GameState target, int64_t t) {
    state      = GameState::TRANSITION;
    nextState  = target;
    wipeCol    = 0;
    lastWipeMs = t;
    lcdLoadMenuChars();
}

void startLevel(int newLevel, int64_t t) {
    level       = newLevel;
    stickHeight = 1;
    playerLane  = 0;
    p1Height    = 1;
    p2Height    = 1;
    clearItems();
    lastFallMs  = t;
    lastSpawnMs = t;
    lcdLoadGameChars();
    state = GameState::PLAYING;
    ESP_LOGI(TAG, "Playing Mode=%s Level=%d Ninja=%d", modeName(selectedMode), level, ninjaMode);
}

void startNewGame(int64_t t) {
    score         = 0;
    combo         = 0;
    slowMoUntilMs = 0;
    slowMoReadyMs = 0;
    shakeReadyMs  = 0;
    beginTransition(GameState::PLAYING, t);
}

void spawnItem() {
    for (auto &it : items) {
        if (!it.active) {
            it.active = true;
            it.lane   = esp_random() % 2;
            it.pos    = 15;

            uint32_t r = esp_random() % 100;
            bool bombsAllowed = (selectedMode != GameMode::CLASSIC) || (level >= 2);
            bool goldAllowed  = (selectedMode != GameMode::CLASSIC) || (level >= 3);

            if (bombsAllowed && r < 25) {
                it.type = ItemType::BOMB;
            } else if (goldAllowed && r >= 25 && r < 40) {
                it.type = ItemType::GOLDEN;
            } else {
                it.type = ItemType::FRUIT;
            }
            return;
        }
    }
}

void finishSinglePlayerGameOver(int64_t t) {
    state         = GameState::GAME_OVER;
    stateChangeMs = t;
    lcdLoadMenuChars();

    char l0[32], l1[32];
    if (score > highScore) {
        highScore = score;
        storageSaveHighScore(highScore);
        buzzerPlay(SoundEffect::NEW_RECORD);
        snprintf(l0, sizeof(l0), "%c NEW RECORD! %c", CHAR_MENU_CROWN, CHAR_MENU_CROWN);
    } else {
        buzzerPlay(SoundEffect::GAME_OVER);
        snprintf(l0, sizeof(l0), "   GAME OVER!   ");
    }
    snprintf(l1, sizeof(l1), "Scr:%d HI:%d", score, highScore);
    lcdRenderMessage(l0, l1);
    ESP_LOGI(TAG, "Game Over. Score=%d HighScore=%d", score, highScore);
}

void renderGame(int64_t t, bool irL, bool irR) {
    uint8_t buf[2][16];
    for (int r = 0; r < 2; r++) {
        for (int c = 0; c < 16; c++) buf[r][c] = ' ';
    }

    auto drawSkewer = [&](int lane, int height, bool activeTip, bool flashing) {
        for (int i = 0; i < height; i++) {
            uint8_t ch = CHAR_SKEWER_F1;
            if (flashing && i == height - 1) {
                ch = CHAR_FLASH;
            } else if (i == 0 && height == 1) {
                ch = activeTip ? CHAR_STICK_TIP : '-';
            } else if (i == 0) {
                ch = '-';
            } else if (i == height - 1) {
                ch = activeTip ? CHAR_STICK_TIP : CHAR_SKEWER_F1;
            } else {
                ch = (animFrame == 0) ? CHAR_SKEWER_F1 : CHAR_SKEWER_F2;
            }
            int col = FLIP_VERTICAL ? (15 - i) : i;
            buf[lane][col] = ch;
        }
    };

    if (selectedMode == GameMode::VERSUS_2P) {
        drawSkewer(0, p1Height, irL, t < flashUntilMs);
        drawSkewer(1, p2Height, irR, t < p2FlashUntilMs);
    } else {
        drawSkewer(playerLane, stickHeight, true, t < flashUntilMs);
    }

    for (const auto &it : items) {
        if (!it.active || it.pos < 0 || it.pos > 15) continue;
        int col = FLIP_VERTICAL ? (15 - it.pos) : it.pos;
        if (it.type == ItemType::BOMB) {
            buf[it.lane][col] = CHAR_BOMB;
        } else if (it.type == ItemType::GOLDEN) {
            buf[it.lane][col] = CHAR_GOLDEN_FRUIT;
        } else {
            buf[it.lane][col] = (animFrame == 0) ? CHAR_FRUIT_F1 : CHAR_FRUIT_F2;
        }
    }

    for (int r = 0; r < 2; r++) {
        lcdSetCursor(0, r);
        for (int c = 0; c < 16; c++) lcdData(buf[r][c]);
    }
}

} // namespace

void gameInit() {
    highScore = storageGetHighScore();
    state     = GameState::START;
    lcdLoadMenuChars();
    renderStartScreen();
}

void gameUpdate(int64_t t) {
    bool irL = sensorsIsLeftIrTriggered();
    bool irR = sensorsIsRightIrTriggered();
    bool irLRising = irL && !prevIrL;
    bool irRRising = irR && !prevIrR;
    prevIrL = irL;
    prevIrR = irR;

    if (state == GameState::TRANSITION) {
        if (t - lastWipeMs >= 25) {
            lastWipeMs = t;
            if (wipeCol < 16) {
                lcdSetCursor(wipeCol, 0); lcdData(CHAR_MENU_CURTAIN);
                lcdSetCursor(wipeCol, 1); lcdData(CHAR_MENU_CURTAIN);
                wipeCol++;
            } else {
                if (nextState == GameState::PLAYING) {
                    startLevel(1, t);
                } else {
                    state = GameState::START;
                    renderStartScreen();
                }
            }
        }
        return;
    }

    //START SCREEN
    if (state == GameState::START) {
        //Cover LDR + Shake MPU6050 to toggle Ninja Mode
        if (!ninjaMode && sensorsReadLdr() < LDR_DARK_THRESHOLD && sensorsDetectShake()) {
            ninjaMode = true;
            buzzerPlay(SoundEffect::NINJA_UNLOCK);
            renderStartScreen();
            ESP_LOGI(TAG, "NINJA MODE UNLOCKED!");
            return;
        }

        if (irLRising) {
            selectedMode = static_cast<GameMode>((static_cast<int>(selectedMode) + 1) % 3);
            buzzerPlay(SoundEffect::MENU_CLICK);
            renderStartScreen();
        } else if (irRRising) {
            buzzerPlay(SoundEffect::POWERUP);
            startNewGame(t);
        }
        return;
    }

    //LEVEL CLEAR
    if (state == GameState::LEVEL_CLEAR) {
        if (t - stateChangeMs >= 2000) {
            startLevel(level + 1, t);
        }
        return;
    }

    //GAME OVER
    if (state == GameState::GAME_OVER) {
        if (t - stateChangeMs >= 1500 && (irLRising || irRRising)) {
            buzzerPlay(SoundEffect::MENU_CLICK);
            ninjaMode = false;
            beginTransition(GameState::START, t);
        }
        return;
    }

    //PLAYING
    if (selectedMode != GameMode::VERSUS_2P) {
        if (irL && !irR)      playerLane = 0;
        else if (irR && !irL) playerLane = 1;
    }

    //Slow-Mo via Photoresistor
    int ldrVal = sensorsReadLdr();
    if (ldrVal < LDR_DARK_THRESHOLD && t >= slowMoReadyMs) {
        slowMoUntilMs = t + 3000;
        slowMoReadyMs = t + 8000;
        buzzerPlay(SoundEffect::POWERUP);
        ESP_LOGI(TAG, "Slow-Mo activated! (LDR=%d)", ldrVal);
    }

    //Shake MPU6050 to clear bombs
    if (t >= shakeReadyMs && sensorsDetectShake()) {
        bool cleared = false;
        for (auto &it : items) {
            if (it.active && it.type == ItemType::BOMB) {
                it.active = false;
                cleared   = true;
            }
        }
        if (cleared) {
            shakeReadyMs = t + 3000;
            buzzerPlay(SoundEffect::POWERUP);
            ESP_LOGI(TAG, "Shake bomb-clear!");
        }
    }

    if (t - lastAnimMs >= 250) {
        lastAnimMs = t;
        animFrame ^= 1;
    }

    //Adaptive Difficulty + Level + Ninja Mode speed calculation
    int64_t fallInterval = 320 - (level - 1) * 40;
    if (selectedMode == GameMode::ENDLESS) {
        fallInterval = 300 - (score / 150) * 15;
    }
    if (ninjaMode) fallInterval -= 60;
    if (selectedMode != GameMode::VERSUS_2P) {
        if (combo >= 5)       fallInterval -= 35; //speed up on hot streak
        if (stickHeight <= 2) fallInterval += 40; //mercy slow-down when low
    }
    if (fallInterval < 95) fallInterval = 95;
    if (t < slowMoUntilMs) fallInterval *= 2;

    if (t - lastFallMs >= fallInterval) {
        lastFallMs = t;

        for (auto &it : items) {
            if (!it.active) continue;
            it.pos--;

            if (selectedMode == GameMode::VERSUS_2P) {
                int &h        = (it.lane == 0) ? p1Height : p2Height;
                bool stabbing = (it.lane == 0) ? irL : irR;
                int64_t &fl   = (it.lane == 0) ? flashUntilMs : p2FlashUntilMs;

                if (it.pos == h - 1 && stabbing) {
                    it.active = false;
                    if (it.type == ItemType::BOMB) {
                        h--;
                        fl = t + 200;
                        buzzerPlay(SoundEffect::MISS);
                    } else if (it.type == ItemType::GOLDEN) {
                        h += 2;
                        buzzerPlay(SoundEffect::GOLDEN);
                    } else {
                        h++;
                        buzzerPlayCatch(h);
                    }
                } else if (it.pos < 0) {
                    it.active = false;
                }
            } else {
                //Single Player (Classic/Endless)
                if (it.lane == playerLane && it.pos == stickHeight - 1) {
                    it.active = false;
                    int mult  = (combo >= 5 ? 2 : 1) * (ninjaMode ? 3 : 1);

                    if (it.type == ItemType::BOMB) {
                        stickHeight--;
                        combo = 0;
                        flashUntilMs = t + 200;
                        buzzerPlay(SoundEffect::MISS);
                    } else if (it.type == ItemType::GOLDEN) {
                        stickHeight += 2;
                        combo++;
                        score += 50 * mult;
                        buzzerPlay(SoundEffect::GOLDEN);
                    } else {
                        stickHeight++;
                        combo++;
                        score += 10 * level * mult;
                        buzzerPlayCatch(combo);
                    }
                } else if (it.pos < 0) {
                    it.active = false;
                    if (it.type != ItemType::BOMB) {
                        stickHeight--;
                        combo = 0;
                        flashUntilMs = t + 200;
                        buzzerPlay(SoundEffect::MISS);
                    }
                }
            }
        }

        //Check Win/Lose conditions
        if (selectedMode == GameMode::VERSUS_2P) {
            if (p1Height >= WIN_HEIGHT || p2Height <= 0) {
                winner2P = 1;
            } else if (p2Height >= WIN_HEIGHT || p1Height <= 0) {
                winner2P = 2;
            }
            if (winner2P != 0) {
                state = GameState::GAME_OVER;
                stateChangeMs = t;
                lcdLoadMenuChars();
                buzzerPlay(SoundEffect::LEVEL_UP);
                char l0[32], l1[32];
                snprintf(l0, sizeof(l0), "%c PLAYER %d WINS!", CHAR_MENU_CROWN, winner2P);
                snprintf(l1, sizeof(l1), "P1:%d  P2:%d", p1Height, p2Height);
                lcdRenderMessage(l0, l1);
                winner2P = 0;
                return;
            }
        } else {
            if (stickHeight <= 0) {
                finishSinglePlayerGameOver(t);
                return;
            }
            if (selectedMode == GameMode::CLASSIC && stickHeight >= WIN_HEIGHT) {
                state = GameState::LEVEL_CLEAR;
                stateChangeMs = t;
                lcdLoadMenuChars();
                buzzerPlay(SoundEffect::LEVEL_UP);
                char l1[32];
                snprintf(l1, sizeof(l1), "L%d: %s", level + 1, levelTitle(level + 1));
                lcdRenderMessage("  LEVEL CLEAR!  ", l1);
                return;
            }
            if (selectedMode == GameMode::ENDLESS && stickHeight > WIN_HEIGHT) {
                stickHeight = WIN_HEIGHT;
            }
        }
    }

    int64_t spawnInterval = fallInterval * (selectedMode == GameMode::VERSUS_2P ? 3 : 4);
    if (t - lastSpawnMs >= spawnInterval) {
        lastSpawnMs = t;
        spawnItem();
    }

    renderGame(t, irL, irR);
}
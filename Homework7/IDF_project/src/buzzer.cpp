#include "buzzer.hpp"
#include "config.hpp"
#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_timer.h"

namespace {

struct Note {
    uint32_t freqHz;
    int64_t durationMs;
};

constexpr int MAX_NOTES = 8;
Note soundQueue[MAX_NOTES];
int soundLen = 0;
int soundIdx = 0;
int64_t noteEndMs = 0;

const Note SFX_CLICK[]      = {{1200, 35}};
const Note SFX_MISS[]       = {{240, 100}, {160, 140}};
const Note SFX_GOLDEN[]     = {{1046, 55}, {1318, 55}, {1568, 90}};
const Note SFX_POWERUP[]    = {{523, 50}, {659, 50}, {1046, 80}};
const Note SFX_LEVEL_UP[]   = {{523, 75}, {659, 75}, {784, 75}, {1046, 150}};
const Note SFX_GAME_OVER[]  = {{392, 110}, {330, 110}, {262, 220}};
const Note SFX_NEW_RECORD[] = {{523, 70}, {659, 70}, {784, 70}, {1046, 70}, {1318, 160}};
const Note SFX_NINJA[]      = {{440, 60}, {554, 60}, {659, 60}, {880, 60}, {1108, 140}};

void setTone(uint32_t freqHz) {
    uint32_t offDuty = BUZZER_ACTIVE_LOW ? 1023 : 0;
    if (freqHz == 0) {
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, offDuty);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    } else {
        ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freqHz);
        ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    }
}

void enqueueNotes(const Note *notes, int count) {
    if (count > MAX_NOTES) count = MAX_NOTES;
    for (int i = 0; i < count; i++) soundQueue[i] = notes[i];
    soundLen  = count;
    soundIdx  = 0;
    noteEndMs = (esp_timer_get_time() / 1000) + soundQueue[0].durationMs;
    setTone(soundQueue[0].freqHz);
}

} // namespace

void buzzerInit() {
    ledc_timer_config_t timerCfg = {};
    timerCfg.speed_mode      = LEDC_LOW_SPEED_MODE;
    timerCfg.timer_num       = LEDC_TIMER_0;
    timerCfg.duty_resolution = LEDC_TIMER_10_BIT;
    timerCfg.freq_hz         = 1000;
    timerCfg.clk_cfg         = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timerCfg));

    ledc_channel_config_t chCfg = {};
    chCfg.gpio_num   = BUZZER_PIN;
    chCfg.speed_mode = LEDC_LOW_SPEED_MODE;
    chCfg.channel    = LEDC_CHANNEL_0;
    chCfg.timer_sel  = LEDC_TIMER_0;
    chCfg.duty       = BUZZER_ACTIVE_LOW ? 1023 : 0;
    ESP_ERROR_CHECK(ledc_channel_config(&chCfg));
}

void buzzerPlayCatch(int combo) {
    int step = combo > 10 ? 10 : combo;
    uint32_t base = 660 + static_cast<uint32_t>(step * 70);
    Note dynamicCatch[2] = {{base, 45}, {base + 220, 65}};
    enqueueNotes(dynamicCatch, 2);
}

void buzzerPlay(SoundEffect sfx) {
    switch (sfx) {
        case SoundEffect::MENU_CLICK:   enqueueNotes(SFX_CLICK, 1);      break;
        case SoundEffect::MISS:         enqueueNotes(SFX_MISS, 2);       break;
        case SoundEffect::GOLDEN:       enqueueNotes(SFX_GOLDEN, 3);     break;
        case SoundEffect::POWERUP:      enqueueNotes(SFX_POWERUP, 3);    break;
        case SoundEffect::LEVEL_UP:     enqueueNotes(SFX_LEVEL_UP, 4);   break;
        case SoundEffect::GAME_OVER:    enqueueNotes(SFX_GAME_OVER, 3);  break;
        case SoundEffect::NEW_RECORD:   enqueueNotes(SFX_NEW_RECORD, 5); break;
        case SoundEffect::NINJA_UNLOCK: enqueueNotes(SFX_NINJA, 5);      break;
    }
}

void buzzerUpdate(int64_t nowMs) {
    if (soundIdx >= soundLen) return;
    if (nowMs >= noteEndMs) {
        soundIdx++;
        if (soundIdx < soundLen) {
            noteEndMs = nowMs + soundQueue[soundIdx].durationMs;
            setTone(soundQueue[soundIdx].freqHz);
        } else {
            setTone(0);
        }
    }
}
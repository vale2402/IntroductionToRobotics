# Homework 7 - Sensor Arcade (Vertical Fruit Skewer)

## Task

Design and implement a small, interactive game using the ESP32, a 16x2 LCD, and physical sensors in native ESP-IDF:
- **LCD Interface & Custom Graphics:** Use the 16x2 LCD as the primary game display with custom 5×8 characters and at least two distinct animation frames or visual states.
- **Sensor Integration & Meaningful Interaction:** Integrate at least two different laboratory sensors (three recommended) that directly affect gameplay rather than merely displaying raw measurements.
- **Audio Feedback:** Drive a buzzer to produce at least two distinct, meaningful sound effects for game events.
- **Gameplay & State Management:** Implement a clear objective, player actions, progression/scoring, and full state transitions (start screen, active gameplay, win/level-clear or game-over state, and restart).
- **Non-Blocking Implementation:** Build in native ESP-IDF using non-blocking timing so sensor polling, animations, and audio never freeze gameplay.
- **Physical Design & Usability:** Assemble a safe, neat, and accessible breadboard layout where controls and sensors can be operated comfortably during gameplay.

## Game Design

### Concept
**Vertical Fruit Skewer** rotates the 16x2 LCD by **90°** to turn it into a 2-column × 16-row vertical tower inspired by *Fruit Ninja* and *Tanghulu* fruit skewers. The player's growing skewer acts simultaneously as the player avatar and an in-world progress bar.

### Gameplay
- Fruits, rare **Golden Fruits**, and **Bombs** spawn at the top of the tower (row `15`) and fall down two vertical lanes toward the base (row `0`).
- Catching a fruit with the skewer tip extends the stick by **+1** block (`+2` blocks for a Golden Fruit). Missing a fruit or skewering a bomb cuts the stick by **-1** block.
- **Level Clear / Win:** Reaching `WIN_HEIGHT` (**12 blocks**) completes the level (keeping the top 4 rows as a spawn/reaction zone), plays a level-up fanfare, resets the stick to 1 block, and advances to a faster stage.
- **Game Over:** Dropping to **0 blocks** ends the run, saves any new high score to ESP32 NVS flash, and lets the player return to the start screen via the IR sensors.

### Controls
- **2x Digital IR Sensors (Left / Right):** Switch between Lane 0 and Lane 1 in 1-player modes (`CLASSIC` / `ENDLESS`), cycle/confirm modes on the start screen, or control each player's stab-to-catch / lift-to-dodge action in `2P VS`.
- **Photoresistor (LDR):** Covering the sensor activates a 3-second **Slow-Mo** ability (doubles fall interval, 8-second cooldown cycle).
- **MPU6050 (IMU):** Shaking the breadboard destroys all active **Bombs** on screen (3-second cooldown). Covering the LDR while shaking on the start screen unlocks the hidden **Ninja Mode (3x)**.

### Feedback
- **Visual:** 2-frame animations for falling fruits and skewered segments, a `200 ms` hit/cut flash glyph, dynamic 2-bank CGRAM switching between gameplay and menus, and a non-blocking checkerboard curtain wipe between states.
- **Audio:** Non-blocking LEDC PWM sound effects—combo pitch-scaling catch chimes, miss/bomb tones, Golden Fruit arpeggio, Slow-Mo/bomb-clear power-up chime, level-up fanfare, game-over descent, new-record jingle, and Ninja Mode unlock melody.


## Components

- 1x ESP32 development board (`esp32dev` / ESP32-WROOM-38)
- 1x 16x2 HD44780-compatible LCD - main game interface (operated in 4-bit mode, oriented vertically)
- 1x Potentiometer - LCD contrast adjustment
- 1x 220 ohm resistor - current-limiting resistor for the LCD backlight cathode (`K`)
- 2x Digital IR obstacle sensor modules - Left (`GPIO33`) and Right (`GPIO32`) touchless lane / player controls
- 1x `MPU6050` (`GY-521`) 6-axis IMU module - accelerometer shake detection over I2C (`0x68`)
- 1x Photoresistor (LDR) - ambient light sensing for Slow-Mo and secret mode unlock
- 1x 10 kΩ resistor - fixed resistor for the 3.3 V LDR voltage divider
- 1x Passive buzzer - non-blocking PWM audio feedback via the ESP32 LEDC peripheral
- 1x Breadboard and jumper wires

## Circuit

### Pin Configuration

| Component / Signal | Code Constant | ESP32 Pin | Direction / Mode | Role |
|---|---|---|---|---|
| LCD Register Select (`RS`) | `LCD_RS` | `GPIO23` | `GPIO_MODE_OUTPUT` | Selects command (`0`) or character data (`1`) |
| LCD Enable (`E`) | `LCD_E` | `GPIO22` | `GPIO_MODE_OUTPUT` | Falling-edge latch pulse for 4-bit transfers |
| LCD Data Bit 4 (`D4`) | `LCD_DATA[0]` | `GPIO21` | `GPIO_MODE_OUTPUT` | 4-bit parallel data bus (LSB of nibble) |
| LCD Data Bit 5 (`D5`) | `LCD_DATA[1]` | `GPIO19` | `GPIO_MODE_OUTPUT` | 4-bit parallel data bus |
| LCD Data Bit 6 (`D6`) | `LCD_DATA[2]` | `GPIO18` | `GPIO_MODE_OUTPUT` | 4-bit parallel data bus |
| LCD Data Bit 7 (`D7`) | `LCD_DATA[3]` | `GPIO17` | `GPIO_MODE_OUTPUT` | 4-bit parallel data bus (MSB of nibble) |
| LCD Power / Contrast / R/W | — | `5V`, `GND`, Potentiometer | Power / Analog | `VSS` & `RW` tied to `GND`; `VCC` to `5V`; `VO` to potentiometer wiper; `K` to `GND` via `220 Ω` |
| Left IR Sensor (`OUT`) | `IR_LEFT_PIN` | `GPIO33` | `GPIO_MODE_INPUT` | Lane 0 / menu cycle / Player 1 control (active LOW) |
| Right IR Sensor (`OUT`) | `IR_RIGHT_PIN` | `GPIO32` | `GPIO_MODE_INPUT` | Lane 1 / menu start / Player 2 control (active LOW) |
| Photoresistor (LDR) | `LDR_CHANNEL` | `GPIO34` (`ADC1_CH6`) | `ADC_BITWIDTH_12` (`12 dB`) | Reads 3.3 V voltage divider (`0–4095`) for Slow-Mo & Ninja Mode |
| MPU6050 I2C Data (`SDA`) | `SDA_PIN` | `GPIO25` | `I2C_NUM_0` (`100 kHz`) | Bidirectional I2C data line (`AD0 -> GND`, address `0x68`) |
| MPU6050 I2C Clock (`SCL`) | `SCL_PIN` | `GPIO26` | `I2C_NUM_0` (`100 kHz`) | I2C clock line (internal pull-ups enabled, powered from `3.3V`) |
| Passive Buzzer | `BUZZER_PIN` | `GPIO16` | `LEDC_CHANNEL_0` (`LEDC_TIMER_0`) | Plays non-blocking melodies and pitch-scaled sound effects |

### Custom Character CGRAM Mapping (Dynamic 2-Bank Switching)

Because the HD44780 controller stores 8 custom 5×8 characters in CGRAM at once, `lcdLoadGameChars()` and `lcdLoadMenuChars()` swap between two dedicated glyph banks when transitioning between menus and active gameplay. Menu glyphs occupy slots `1–4` rather than starting at `0` so `0x00` is never interpreted as a C string null terminator (`'\0'`) inside `snprintf()` / `lcdPrint()`.

| Bank 1: Gameplay (Rotated 90°) | Preview | Bank 2: Menus (Upright) | Preview |
|---|---|---|---|
| `CHAR_GOLDEN_FRUIT` (Slot `0`) | ![Golden Fruit](photos/GOLDEN_FRUIT.png) | `CHAR_MENU_CROWN` (Slot `1`) | ![Menu Crown](photos/MENU_CROWN.png) |
| `CHAR_SKEWER_F1` (Slot `1`) | ![Skewered Fruit F1](photos/SKEWER_F1.png) | `CHAR_MENU_SHURIKEN` (Slot `2`) | ![Menu Shuriken](photos/MENU_SHURIKEN.png) |
| `CHAR_SKEWER_F2` (Slot `2`) | ![Skewered Fruit F2](photos/SKEWER_F2.png) | `CHAR_MENU_ARROW` (Slot `3`) | ![Menu Arrow](photos/MENU_ARROW.png) |
| `CHAR_STICK_TIP` (Slot `3`) | ![Stick Tip](photos/STICK_TIP.png) | `CHAR_MENU_CURTAIN` (Slot `4`) | ![Menu Curtain](photos/MENU_CURTAIN.png) |
| `CHAR_FRUIT_F1` (Slot `4`) | ![Falling Fruit F1](photos/FRUIT_F1.png) | | |
| `CHAR_FRUIT_F2` (Slot `5`) | ![Falling Fruit F2](photos/FRUIT_F2.png) | | |
| `CHAR_BOMB` (Slot `6`) | ![Bomb](photos/BOMB.png) | | |
| `CHAR_FLASH` (Slot `7`) | ![Hit Flash](photos/FLASH.png) | | |

### Wiring Notes & Resistor Calculations

- **ESP32 3.3 V GPIO Safety:** LCD `RW` is tied permanently to `GND` (write-only mode) so the 5 V LCD never drives data lines back into 3.3 V ESP32 GPIOs. The MPU6050 (`GY-521`) and the LDR divider are powered directly from `3.3 V`.
- **LDR Voltage Divider (`10 kΩ`):** One leg of the photoresistor connects to `3.3 V` and the other connects to both `GPIO34` and `GND` through a `10 kΩ` resistor:
  $$V_{\text{out}} = 3.3\text{ V} \times \frac{10\text{ k}\Omega}{R_{\text{LDR}} + 10\text{ k}\Omega}$$
  Covering the LDR increases $R_{\text{LDR}}$, dropping $V_{\text{out}}$ and the 12-bit ADC reading (`0–4095`) below `LDR_DARK_THRESHOLD` (calibrated to room lighting; covered readings measure around `1850`).
- **LCD Backlight Resistor (`220 Ω`):** Placed in series between the backlight cathode (`K`) and `GND` to limit LED current safely.
- **I2C Pin Assignment:** `GPIO25` and `GPIO26` are used for `SDA` and `SCL` because the default I2C pins (`GPIO21`, `GPIO22`) are assigned to the 4-bit LCD bus.

### Schematics

Breadboard Layout
![Breadboard Layout](photos/Homework7_breadboard.png)

Circuit Schematic
![Circuit Schematic](photos/Homework7_schem.png)

## How It Works

The firmware runs a single non-blocking FreeRTOS loop in `app_main()` ticking every `20 ms` (`vTaskDelay(pdMS_TO_TICKS(20))`). All game timers, fall intervals, sprite animations, cooldowns, screen wipe transitions, and buzzer note durations are tracked against microsecond-derived millisecond timestamps from `esp_timer_get_time() / 1000`, ensuring audio and sensor reads never block input or rendering.

### State Machine

| State (`GameState`) | Entry / Active Behavior | Duration / Timing Constant | Next State Transition |
|---|---|---|---|
| `START` | Loads Menu CGRAM bank; displays NVS high score (`HI:<n>` with crown) and selected mode (`CLASSIC`, `ENDLESS`, `2P VS`). | Polled every `20 ms` | Left IR cycles mode; Right IR starts (`TRANSITION`); covering LDR + shaking MPU6050 unlocks `NINJA MODE 3X`. |
| `TRANSITION` | Draws a non-blocking checkerboard curtain (`CHAR_MENU_CURTAIN`) left-to-right across columns `0–15`. | `25 ms` per column (`400 ms` total) | Loads Gameplay CGRAM bank and enters `PLAYING`, or returns to `START`. |
| `PLAYING` | Polls IR, LDR, and MPU6050; animates sprites (`250 ms`); advances falling items; renders full 2×16 framebuffer. | Base fall `320 ms` (`-40 ms`/level, min `95 ms`); Slow-Mo `3000 ms` (`8000 ms` cycle); Shake cooldown `3000 ms` | `stickHeight >= 12` -> `LEVEL_CLEAR` (Classic) or `GAME_OVER` (2P winner); `stickHeight <= 0` -> `GAME_OVER`. |
| `LEVEL_CLEAR` | Loads Menu CGRAM bank; displays `LEVEL CLEAR!` and next stage title (`L2: Bombs!`, `L3: Gold Rush`, `L4: Chaos!`). | `2000 ms` | Automatically starts `level + 1` in `PLAYING`. |
| `GAME_OVER` | Loads Menu CGRAM bank; displays score vs. high score (`NEW RECORD!` if beaten, saved to NVS) or 2P winner. | `1500 ms` input lockout | Rising edge on either IR sensor -> `TRANSITION` back to `START`. |

### Sensor Controls & Game Modes

| Sensor / Input | Pin | Action |
|---|---|---|
| **Left IR Sensor** | `GPIO33` | **Start Screen:** cycles mode (`CLASSIC` -> `ENDLESS` -> `2P VS`). **1P:** moves skewer to Lane 0. **2P VS:** Player 1 stab-to-catch (hold) / dodge bombs (lift). |
| **Right IR Sensor** | `GPIO32` | **Start Screen:** starts selected mode. **1P:** moves skewer to Lane 1. **2P VS:** Player 2 stab-to-catch (hold) / dodge bombs (lift). |
| **Photoresistor (LDR)** | `GPIO34` | **Playing:** covering sensor (`< LDR_DARK_THRESHOLD`) activates 3 s **Slow-Mo** (`fallInterval *= 2`, 8 s cooldown cycle). **Start Screen:** hold covered + shake to unlock **Ninja Mode**. |
| **MPU6050 IMU** | `GPIO25` / `GPIO26` | **Playing:** shaking clears all active **Bombs** on screen (`3000 ms` cooldown). **Start Screen:** shake while covering LDR to unlock **Ninja Mode**. |

**Playable Modes:**
1. **`CLASSIC`:** Progressive levels starting at `320 ms`/step (`-40 ms` per level). Level 1 (*Classic*) spawns fruits only; Level 2 (*Bombs!*) adds 25% bomb spawns; Level 3 (*Gold Rush*) adds 15% Golden Fruit spawns; Level 4+ (*Chaos!*) continues accelerating down to `95 ms`.
2. **`ENDLESS`:** Single survival run where fall speed tightens with score (`300 - (score / 150) * 15` ms) and stick height caps at `12` to preserve reaction space.
3. **`2P VS`:** Competitive split-lane duel where Player 1 owns Lane 0 (Left IR) and Player 2 owns Lane 1 (Right IR). Holding a hand over the IR extends the skewer tip to catch fruits (`+1`, Golden `+2`), while lifting the hand dodges bombs (`-1` if caught). First player to reach height `12` (or last standing) wins.

### Buzzer Audio Notifications (LEDC PWM)

Audio is driven on `GPIO16` via `LEDC_TIMER_0` and `LEDC_CHANNEL_0` (`10-bit` resolution, 50% duty = `512`). `buzzerPlay()` and `buzzerPlayCatch()` load a sequence into a non-blocking `Note` queue (`MAX_NOTES = 8`), and `buzzerUpdate()` advances notes by comparing `nowMs >= noteEndMs`:

| Event | Frequency Sequence | Durations | Notes |
|---|---|---|---|
| Menu Click (`MENU_CLICK`) | `1200 Hz` | `35 ms` | Mode cycling / return to menu |
| Fruit Catch (`buzzerPlayCatch(combo)`) | `base` -> `base + 220 Hz` | `45 ms` + `65 ms` | `base = 660 + min(combo, 10) × 70 Hz` (rises with streak) |
| Miss / Bomb Hit (`MISS`) | `240 Hz` -> `160 Hz` | `100 ms` + `140 ms` | Descending buzz on `-1` block |
| Golden Fruit (`GOLDEN`) | `1046` -> `1318` -> `1568 Hz` | `55` + `55` + `90 ms` | Bright C-major arpeggio |
| Power-Up / Start (`POWERUP`) | `523` -> `659` -> `1046 Hz` | `50` + `50` + `80 ms` | Slow-Mo, bomb-clear shake, or game start |
| Level Clear / 2P Win (`LEVEL_UP`) | `523` -> `659` -> `784` -> `1046 Hz` | `75` + `75` + `75` + `150 ms` | Ascending victory fanfare |
| Game Over (`GAME_OVER`) | `392` -> `330` -> `262 Hz` | `110` + `110` + `220 ms` | Descending failure melody |
| New High Score (`NEW_RECORD`) | `523` -> `659` -> `784` -> `1046` -> `1318 Hz` | `70 × 4` + `160 ms` | Celebration jingle when beating NVS record |
| Ninja Mode Unlock (`NINJA_UNLOCK`) | `440` -> `554` -> `659` -> `880` -> `1108 Hz` | `60 × 4` + `140 ms` | Secret Easter egg jingle |

### Scoring, Adaptive Difficulty & NVS Persistence

- **Scoring:** Normal fruit awards `10 × level × multiplier`; Golden Fruit awards `50 × multiplier`. Sustaining a 5+ catch combo activates a `2x` multiplier, and Ninja Mode adds a `3x` multiplier (stacking up to `6x`).
- **Adaptive Difficulty:** In 1-player modes, `fallInterval` tightens by `-35 ms` when `combo >= 5` to reward momentum and eases by `+40 ms` when `stickHeight <= 2` to give the player a fair recovery window (clamped to a `95 ms` floor).
- **NVS High-Score Storage:** High scores are persisted in ESP32 flash memory (`nvs_flash`) under namespace `"skewer_game"` and key `"high_score"` (`int32_t`), surviving power cycles and resets.

## Code Structure

The native ESP-IDF project is located in [`IDF_project/`](IDF_project/) and split into modular drivers registered in [`CMakeLists.txt`](IDF_project/src/CMakeLists.txt) (requiring `esp_driver_gpio`, `esp_driver_i2c`, `esp_driver_ledc`, `esp_adc`, `esp_timer`, `esp_rom`, `nvs_flash`, `freertos`, and `log`):

- [`src/main.cpp`](IDF_project/src/main.cpp):
  - `app_main()` - initializes NVS storage, LCD, buzzer, sensors, and game state, then executes the `20 ms` non-blocking update loop.
- [`src/config.hpp`](IDF_project/src/config.hpp):
  - Holds all GPIO pin definitions, CGRAM slot indices (Gameplay and Menu banks), and calibration constants (`IR_ACTIVE_LOW`, `BUZZER_ACTIVE_LOW`, `LDR_DARK_THRESHOLD`, `SHAKE_THRESHOLD_G`, `FLIP_VERTICAL`, `WIN_HEIGHT`).
- [`src/lcd.hpp`](IDF_project/src/lcd.hpp) & [`src/lcd.cpp`](IDF_project/src/lcd.cpp):
  - `lcdInit()` - configures 4-bit LCD GPIOs and runs the HD44780 power-up initialization sequence.
  - `lcdLoadGameChars()` & `lcdLoadMenuChars()` - dynamically loads Bank 1 (rotated gameplay glyphs) or Bank 2 (upright menu glyphs) into CGRAM via `lcdCreateChar()`.
  - `lcdCommand()`, `lcdData()`, `lcdSetCursor()`, `lcdPrint()`, `lcdRenderMessage()` - low-level 4-bit nibble transfer and padded 16-column line rendering.
- [`src/sensors.hpp`](IDF_project/src/sensors.hpp) & [`src/sensors.cpp`](IDF_project/src/sensors.cpp):
  - `sensorsInit()` - initializes IR GPIOs, `ADC_UNIT_1` oneshot channel for the LDR, and the I2C master bus + MPU6050 wake/range registers (`±2g`, `±250 °/s`).
  - `sensorsIsLeftIrTriggered()` & `sensorsIsRightIrTriggered()` - reads digital IR inputs with configurable active-LOW logic.
  - `sensorsReadLdr()` - reads the 12-bit ADC value from `GPIO34`.
  - `sensorsDetectShake()` - reads 6-byte accelerometer data, computes acceleration magnitude $\sqrt{a_x^2 + a_y^2 + a_z^2}$ in $g$, and checks $|\|a\| - 1.0| > \text{SHAKE\_THRESHOLD\_G}$.
- [`src/buzzer.hpp`](IDF_project/src/buzzer.hpp) & [`src/buzzer.cpp`](IDF_project/src/buzzer.cpp):
  - `buzzerInit()` - sets up `LEDC_TIMER_0` and `LEDC_CHANNEL_0` on `GPIO16`.
  - `buzzerPlay(SoundEffect sfx)` & `buzzerPlayCatch(int combo)` - queues non-blocking note sequences and combo-scaled catch chimes.
  - `buzzerUpdate(int64_t nowMs)` - steps through queued notes and silences the buzzer when finished.
- [`src/storage.hpp`](IDF_project/src/storage.hpp) & [`src/storage.cpp`](IDF_project/src/storage.cpp):
  - `storageInit()`, `storageGetHighScore()`, `storageSaveHighScore(int score)` - initializes NVS flash and reads/commits the persistent high score.
- [`src/game.hpp`](IDF_project/src/game.hpp) & [`src/game.cpp`](IDF_project/src/game.cpp):
  - `gameInit()` & `gameUpdate(int64_t t)` - implements the full state machine, edge-detected menu controls, spawning, collision logic, adaptive difficulty, 2P Versus rules, and 2×16 vertical framebuffer rendering.

## Challenges and Decisions

- **MPU6050 Shake Threshold Too High (`±2g` Range)** - With `ACCEL_CONFIG` set to `±2g` (`16384` counts/g), the initial `SHAKE_THRESHOLD_G = 1.8f` exceeded normal breadboard shakes so bomb-clearing rarely fired -> Lowered `SHAKE_THRESHOLD_G` to `0.65f` -> Shaking reliably clears bombs on Level 2+ without accidental triggers.
- **LDR Calibration Under Room Lighting** - Covering the photoresistor with a finger yielded ADC readings around `1850`, above the initial `LDR_DARK_THRESHOLD = 1200`, preventing Slow-Mo and Ninja Mode from activating -> Logged live readings and raised `LDR_DARK_THRESHOLD` above the covered room reading -> Both Slow-Mo and the start-screen Ninja Mode trigger consistently.
- **Balancing Win Height vs. Reaction Time** - Reaching height `16` left zero reaction space below row `15` where new fruits spawn -> Set `WIN_HEIGHT = 12` to reserve a 4-row spawn and reaction zone at the top of the tower -> Late-stage catches remain fast yet fair.

## Bonus Features Implemented

- **Persistent NVS High Score:** Best score is saved in ESP32 NVS flash (`storage.cpp`) and survives power cycles, displayed with a custom crown glyph on the start and `NEW RECORD!` screens.
- **Multiple Game Modes & 2-Player Multiplayer:** Three selectable modes (`CLASSIC`, `ENDLESS`, and `2P VS` split-lane reflex duel) controlled directly from the start screen.
- **More Complex Gameplay & Named Levels:** Adds rare **Golden Fruits** (`+2` height, `+50` pts), 5+ catch **Combo Streaks** (`2x` score), and progressively themed stages (*Classic*, *Bombs!*, *Gold Rush*, *Chaos!*).
- **Adaptive Difficulty:** Dynamically tightens fall speed during hot combo streaks (`-35 ms`) and eases off (`+40 ms`) when the skewer drops to height `<= 2`.
- **Three Distinct Sensor Types:** Meaningful gameplay integration of 2x digital IR sensors, a photoresistor (LDR), and an MPU6050 IMU.
- **Context-Dependent Audio:** Non-blocking LEDC note queue with combo pitch-scaling catch chimes and eight distinct multi-note melodies.
- **Hidden Easter Egg:** Secret **Ninja Mode (3x)** unlocked on the start screen by covering the LDR and shaking the MPU6050 simultaneously.
- **Advanced Graphics & Original Layout:** Rotated 90° vertical 16x2 LCD design, dynamic 2-bank CGRAM swapping (12 total custom glyphs), 2-frame animations, hit flashes, and a non-blocking checkerboard curtain wipe transition.

## Demo

### Circuit Photos

Top View
![Circuit Photo Above](photos/circuit_photo_above.jpeg)

Side View
![Circuit Photo Side](photos/circuit_photo_side.jpeg)

### Video Demonstration

- **Video:** [YouTube](https://youtu.be/PrKD9MP4Uuo?feature=shared)

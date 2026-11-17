# Homework 6 - Three-Floor Elevator Controller

## Task

Design and build an event-driven three-floor elevator control system using the ESP32 and native ESP-IDF within a single fixed circuit:
- **Initial State & Display:** Start at Floor 1, stationary, with doors open (`DOORS_OPEN`). Display the current floor (`1`, `2`, `3`) on a seven-segment display and update it sequentially as the elevator passes each intermediate floor.
- **Floor Requests & Indicators:** Read three floor call buttons (Floors 1, 2, and 3) using software debouncing and edge detection. Illuminate the corresponding pending-request LED when a request is registered and turn it OFF only when the elevator arrives and opens its doors at that floor.
- **State Machine:** Model `DOORS_OPEN`, `DOORS_CLOSING`, `MOVING`, and `ARRIVING` (`DOORS_OPENING`) transitions with realistic, non-blocking timing.
- **Movement Feedback & Audio:** Blink a movement indicator LED (`LED_MOVING`) at a steady interval only while in the `MOVING` state, and generate distinct PWM audio notifications on a passive buzzer using the ESP32 LEDC peripheral.
- **Request Queue & Scheduling:** Remember requests received while busy and service all accepted requests without duplicates or dropped inputs.
- **Diagnostics:** Report state transitions, floor requests, movement progress, and core execution via native ESP-IDF logging (`ESP_LOGI`, `ESP_LOGW`, `ESP_LOGE`).

## Components

- 1x ESP32 development board (`esp32dev`)
- 1x Single-digit 7-segment display (common cathode) - current floor indicator (`1`, `2`, `3`)
- 1x `74HC595` 8-bit serial-in, parallel-out shift register - drives the 7-segment display segments using 3 GPIOs
- 5x Pushbuttons (tactile, 4-pin) - 3 floor request buttons (Floors 1–3), 1 door control button (hold open / accelerate close), 1 emergency stop toggle button
- 4x LEDs - 3 pending floor request indicators (Floors 1–3) and 1 movement status indicator (`LED_MOVING`)
- 1x Passive buzzer - audible feedback driven by the ESP32 LEDC PWM peripheral
- <TODO: e.g., 4x 220–330 ohm> resistors - current-limiting resistors for the 4 indicator LEDs
- <TODO: e.g., 7x 220–1000 ohm> resistors - current-limiting resistors for the 7-segment display pins (`A`–`G`)
- 1x Breadboard and jumper wires

## Circuit

### Pin Configuration

| Component / Signal | Code Constant | ESP32 Pin | Direction / Mode | Role |
|---|---|---|---|---|
| Floor 1 Request LED | `LED_FLOOR_1` | `GPIO16` | `GPIO_MODE_OUTPUT` | Lit while Floor 1 request is pending/active |
| Floor 2 Request LED | `LED_FLOOR_2` | `GPIO17` | `GPIO_MODE_OUTPUT` | Lit while Floor 2 request is pending/active |
| Floor 3 Request LED | `LED_FLOOR_3` | `GPIO18` | `GPIO_MODE_OUTPUT` | Lit while Floor 3 request is pending/active |
| Movement LED | `LED_MOVING` | `GPIO19` | `GPIO_MODE_OUTPUT` | Blinks every 250 ms while `MOVING`; solid ON in `FAULT_EMERGENCY` |
| Floor 1 Button | `BTN_FLOOR_1` | `GPIO21` | `GPIO_MODE_INPUT` (`PULLUP`) | Requests Floor 1 (active LOW) |
| Floor 2 Button | `BTN_FLOOR_2` | `GPIO22` | `GPIO_MODE_INPUT` (`PULLUP`) | Requests Floor 2 (active LOW) |
| Floor 3 Button | `BTN_FLOOR_3` | `GPIO23` | `GPIO_MODE_INPUT` (`PULLUP`) | Requests Floor 3 (active LOW) |
| Door Control Button | `BTN_DOOR_CTRL` | `GPIO12` | `GPIO_MODE_INPUT` (`PULLUP`) | Resets open timer in `DOORS_OPEN` / skips wait in `DOORS_CLOSING` |
| Emergency Button | `BTN_EMERGENCY` | `GPIO14` | `GPIO_MODE_INPUT` (`PULLUP`) | Toggles `FAULT_EMERGENCY` state |
| Passive Buzzer | `BUZZER_GPIO` | `GPIO25` | `LEDC_CHANNEL_0` (`LEDC_TIMER_0`) | Plays state and button notification tones |
| 74HC595 Data (`DS`) | `SR_DS` | `GPIO26` | `GPIO_MODE_OUTPUT` | Serial data input to shift register |
| 74HC595 Latch (`ST_CP`) | `SR_ST_CP` | `GPIO27` | `GPIO_MODE_OUTPUT` | Storage register clock (latch) |
| 74HC595 Clock (`SH_CP`) | `SR_SH_CP` | `GPIO32` | `GPIO_MODE_OUTPUT` | Shift register clock |
| 7-Segment Common Cathode | `SEG_GND_COM` | `GPIO33` | `GPIO_MODE_OUTPUT` (set `0`) | Sinks common cathode to logic LOW |

### 74HC595 Bit-to-Segment Mapping

`displayFloor()` shifts out one byte (`FLOOR_DIGITS[floor]`) MSB-first (`i = 7` down to `0`). The shift register outputs map to segments `A` through `DP` as follows:

| Shift Register Bit | Bit 7 (`MSB`) | Bit 6 | Bit 5 | Bit 4 | Bit 3 | Bit 2 | Bit 1 | Bit 0 (`LSB`) |
|---|---|---|---|---|---|---|---|---|
| **7-Segment Pin** | `A` | `B` | `C` | `D` | `E` | `F` | `G` | `DP` |
| **Blank (`0`)** | `0` | `0` | `0` | `0` | `0` | `0` | `0` | `0` (`0b00000000`) |
| **Digit `1`** | `0` | `1` | `1` | `0` | `0` | `0` | `0` | `0` (`0b01100000`) |
| **Digit `2`** | `1` | `1` | `0` | `1` | `1` | `0` | `1` | `0` (`0b11011010`) |
| **Digit `3`** | `1` | `1` | `1` | `1` | `0` | `0` | `1` | `0` (`0b11110010`) |

### Wiring Notes & Resistor Calculations

- **Internal Pull-Ups:** All five pushbuttons connect their GPIO pin to `GND` when pressed and rely on `GPIO_PULLUP_ENABLE` (`button pressed = 0`, `released = 1`), avoiding external pull-up resistors.
- **Current-Limiting Resistors:** With a `3.3 V` supply from the ESP32 and an assumed red LED forward voltage of $V_f \approx 2.0\text{ V}$, a resistor of $R = \frac{3.3\text{ V} - 2.0\text{ V}}{I}$ limits segment and indicator current to safe GPIO/74HC595 levels (e.g., $220\text{ }\Omega$ yields $\approx 5.9\text{ mA}$; $330\text{ }\Omega$ yields $\approx 3.9\text{ mA}$; $1\text{ k}\Omega$ yields $\approx 1.3\text{ mA}$).

### Schematics

Breadboard Layout
![Breadboard Layout](photos/Homework6_breadboard.png)


Circuit Schematic
![Circuit Schematic](photos/Homework6_schem.png)

## How It Works

The firmware splits execution across two FreeRTOS tasks pinned to separate ESP32 cores. Core 0 continuously samples and debounces the five physical buttons, while Core 1 runs the elevator finite-state machine, updates the 74HC595 display, blinks the movement LED, and manages the LEDC buzzer timer.

### State Machine

| State (`ElevatorState`) | Entry / Active Behavior | Duration / Timing Constant | Next State Transition |
|---|---|---|---|
| `DOORS_OPEN` | Stationary; `LED_MOVING` is OFF. Holds doors open for at least `1200 ms` before starting a new journey. | `DOORS_OPEN_MIN = 1200` ms | Transitions to `DOORS_CLOSING` when `getNextTargetFloor() > 0` and `1200 ms` have elapsed. |
| `DOORS_CLOSING` | Plays a `600 Hz` tone (`250 ms`) and waits for doors to close. Pressing `BTN_DOOR_CTRL` skips the remaining wait time. | `DOORS_CLOSING_MS = 1500` ms | Logs target floor, turns `LED_MOVING` ON, and transitions to `MOVING`. |
| `MOVING` | Toggles `LED_MOVING` every `250 ms`. Advances `currentFloor` by 1 floor toward `target` every `2000 ms` and updates the 74HC595 display. | `FLOOR_TRAVEL_MS = 2000` ms per floor (`MOVING_BLINK_MS = 250` ms) | Transitions to `ARRIVING` upon reaching `target` **or** upon reaching an intermediate floor that has a pending request (`floorRequests[currentFloor] == true`). |
| `ARRIVING` | Turns `LED_MOVING` OFF, clears `floorRequests[currentFloor]`, turns off the floor's request LED, and plays the arrival audio notification. | `ARRIVING_MS = 800` ms | Transitions to `DOORS_OPEN` after `800 ms`. |
| `FAULT_EMERGENCY` | Halts state progression and timers, turns `LED_MOVING` solid ON, and sounds a `2000 Hz` alarm (`1000 ms`). | Indefinite (polled every `50 ms`) | Pressing `BTN_EMERGENCY` a second time clears the fault, turns `LED_MOVING` OFF, and restores `previousStateBeforeFault`. |

### Button Controls

| Button | Pin | Action |
|---|---|---|
| **Floor 1 / 2 / 3** | `GPIO21`, `GPIO22`, `GPIO23` | Debounced (`DEBOUNCE_MS = 30` ms) falling-edge detection. If already at that floor in `DOORS_OPEN`, plays an `800 Hz` (`100 ms`) beep and ignores the request; otherwise sets `floorRequests[floor] = true` and lights the floor LED. |
| **Door Control** | `GPIO12` | In `DOORS_OPEN`: resets `stateStartTick = now` to hold doors open for another `1200 ms` and plays a `400 Hz` (`150 ms`) tone. In `DOORS_CLOSING`: shifts `stateStartTick` back by `DOORS_CLOSING_MS` to close doors immediately. |
| **Emergency Stop** | `GPIO14` | Toggles `FAULT_EMERGENCY`. Saves the current state in `previousStateBeforeFault` on entry and resumes it when cleared. |

### Buzzer Audio Notifications (LEDC PWM)

All audio feedback is generated on `GPIO25` using `LEDC_TIMER_0` and `LEDC_CHANNEL_0` (`10-bit` resolution, 50% duty cycle = `511`). `startBuzzerTone()` reconfigures the timer frequency via `ledc_set_freq()` and records the start tick, while `updateBuzzer()` silences the channel non-blockingly once `durationMs` expires:

| Event | Frequency | Duration | Notes |
|---|---|---|---|
| Request for current floor (`DOORS_OPEN`) | `800 Hz` | `100 ms` | Short confirmation beep |
| Door Hold Open (`BTN_DOOR_CTRL`) | `400 Hz` | `150 ms` | Low-pitched acknowledgment |
| Doors Closing (`DOORS_CLOSING`) | `600 Hz` | `250 ms` | Played when doors start closing |
| Intermediate Floor Stop | `1200 Hz` | `300 ms` | Single high tone when stopping along the current route |
| Final Destination Arrival | `1200 Hz` -> `1600 Hz` | `200 ms` + `250 ms` | Two-tone ascending chime (`220 ms` interval) |
| Emergency Stop Activated | `2000 Hz` | `1000 ms` | High-frequency alert tone |

### Intelligent Floor Scheduling

Instead of a strict FIFO queue, `getNextTargetFloor()` implements directional (`SCAN`-style) scheduling using `floorRequests[1..3]` and `travelDirection` (`IDLE`, `UP`, `DOWN`):
1. When moving `UP`, the scheduler scans floors above `currentFloor` (`currentFloor + 1` to `3`) first; only if none are requested does it reverse `travelDirection` to `DOWN` and scan downward.
2. When moving `DOWN`, it scans floors below `currentFloor` first before reversing to `UP`.
3. Additionally, during `MOVING`, if the elevator passes an intermediate floor whose request flag `floorRequests[currentFloor]` is active (e.g., Floor 2 is pressed while traveling from Floor 1 to Floor 3), it automatically stops at Floor 2 to service the request before continuing to Floor 3.

## Code Structure

The ESP-IDF project is Located in [`IDF_project/`](IDF_project/) and organized into modular source and header files registered in [`CMakeLists.txt`](IDF_project/src/CMakeLists.txt):

- [`src/main.cpp`](IDF_project/src/main.cpp):
  - `app_main()` - initializes GPIO and LEDC peripherals, then spawns `buttonPollingTask` on Core 0 and `elevatorControlTask` on Core 1 via `xTaskCreatePinnedToCore()`.
- [`src/hardware.h`](IDF_project/src/hardware.h) & [`src/hardware.cpp`](IDF_project/src/hardware.cpp):
  - `configureGpios()` - batch-configures all 8 output pins and 5 pull-up input pins using bitmasks (`1ULL << pin`) and `gpio_config()`.
  - `configureBuzzer()` - initializes `LEDC_TIMER_0` (`10-bit`, `LEDC_LOW_SPEED_MODE`) and `LEDC_CHANNEL_0` on `GPIO25`.
  - `displayFloor(uint8_t floor)` - bit-bangs `FLOOR_DIGITS[floor]` to the `74HC595` via `SR_DS`, `SR_SH_CP`, and `SR_ST_CP`.
  - `setFloorLed(uint8_t floor, int level)` - controls `LED_FLOOR_1`–`LED_FLOOR_3`.
  - `startBuzzerTone(uint32_t freqHz, uint32_t durationMs)` & `updateBuzzer(TickType_t now)` - non-blocking LEDC tone generator and timeout handler.
- [`src/elevator.h`](IDF_project/src/elevator.h) & [`src/elevator.cpp`](IDF_project/src/elevator.cpp):
  - `getNextTargetFloor()` - directional floor scheduler that selects the next target floor and updates `travelDirection`.
  - `requestFloor(uint8_t floor)` - validates floor requests, ignores duplicate requests, lights the request LED, and logs the core ID.
  - `buttonPollingTask(void *pvParameters)` - Core 0 task polling all 5 buttons every `15 ms` with `30 ms` per-button tick-based debouncing (`xTaskGetTickCount()`).
  - `elevatorControlTask(void *pvParameters)` - Core 1 task executing the state machine every `10 ms`, updating floor movement, LED blinking, and buzzer state.

## Challenges and Decisions

- **Pin Budget with 5 Buttons, 4 LEDs, Buzzer, and 7-Segment Display** - Driving a 7-segment display directly requires 7–8 GPIOs, which combined with 5 buttons, 4 LEDs, and a buzzer would crowd the ESP32 header and force use of boot-strapping or input-only pins -> Added a `74HC595` shift register driven by `GPIO26`, `GPIO27`, and `GPIO32` -> Reduced the display interface to 3 data/clock lines plus `GPIO33` (`SEG_GND_COM`) for the common cathode.
- **Servicing Mid-Journey Floor Requests Naturally** - A basic FIFO queue would travel from Floor 1 to Floor 3 and then backtrack to Floor 2 if Floor 2 was pressed while moving past it -> Implemented directional scanning (`getNextTargetFloor()`) plus an intermediate-floor check (`if (floorRequests[currentFloor])`) inside the `MOVING` state -> The elevator stops at Floor 2 on the way up to Floor 3, clears Floor 2's request LED, and then resumes its journey to Floor 3.
- **Keeping Button Detection Responsive During Movement and Audio** - Long delays during floor transitions (`2000 ms`) or door operations (`1500 ms`) would miss button presses -> Separated input polling (`buttonPollingTask` on Core 0, `15 ms` loop) from the state machine (`elevatorControlTask` on Core 1, `10 ms` loop) and used FreeRTOS tick comparisons (`now - stateStartTick`) -> Button presses are debounced and registered immediately at any point in the elevator cycle.

## Bonus Features Implemented

- **74HC595 Shift Register:** Controls the 7-segment display over 3 control pins (`SR_DS`, `SR_ST_CP`, `SR_SH_CP`) using bitwise shifting (`(data >> i) & 1U`).
- **Intelligent Floor Scheduling:** Directional (`SCAN`) scheduling algorithm with intermediate floor stops along the current travel direction.
- **Advanced Door Controls:** Dedicated `BTN_DOOR_CTRL` (`GPIO12`) holds doors open (resets the open timer in `DOORS_OPEN`) and accelerates door closing when pressed during `DOORS_CLOSING`.
- **Emergency Stop / Fault Simulation:** Dedicated `BTN_EMERGENCY` (`GPIO14`) places the elevator into `FAULT_EMERGENCY`, halts movement, turns `LED_MOVING` solid ON, sounds a `2000 Hz` alarm, and resumes `previousStateBeforeFault` when pressed again.
- **Custom Sound Effects:** Six distinct LEDC PWM audio cues across `400 Hz`–`2000 Hz` for door hold, door closing, already-open confirmation, intermediate arrival, final destination two-tone chime, and emergency stop.
- **Multiple FreeRTOS Tasks & Multicore Execution:** `buttonPollingTask` is pinned to **Core 0** and `elevatorControlTask` is pinned to **Core 1** via `xTaskCreatePinnedToCore()`, with `xPortGetCoreID()` logged to the Serial Monitor.

## Demo

### Circuit Photos & Serial Monitor Output

Top View 
![Circuit Photo Above](photos/circuit_photo_above.jpeg)


Side View
![Circuit Photo Side](photos/circuit_photo_side.jpeg)


Serial Monitor Output
![Serial Monitor Output](photos/Serial_Monitor_result.png)

### Video Demonstration

- **Video:** [YouTube](https://youtu.be/K_DWVdjW2fs?is=rx5Lv-C-29AQWnq0)

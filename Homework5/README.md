## Homework 5 - Stop the Counter!

### Task
Build a simple reaction game using the ESP32, a 74HC595 shift register, a four-digit seven-segment display, and a joystick. The game displays a target number. The player starts a countdown from a higher number (9999) and must stop it as close as possible to the target. The closer the stopped value is to the target, the better the result.

### Components
- 1x ESP32 - Main microcontroller
- 1x 74HC595 Shift Register - Drives the 7-segment display using only 3 GPIOs
- 1x 4-Digit 7-Segment Display - Displays the target and the active countdown
- 1x Analog Joystick - Handles all game inputs (start, stop, reset, secret edit)
- 8x 1 kΩ resistors - Current limiting for the segment lines

### Circuit
| Component | Pin | ESP32 GPIO |
|---|---|---|
| 74HC595 | DS (Data) | `23` |
| 74HC595 | SHCP (Clock) | `18` |
| 74HC595 | STCP (Latch) | `22` |
| Display | D1, D2, D3, D4 | `25`, `26`, `27`, `33` |
| Joystick | VRx | `34` |
| Joystick | VRy | `35` |
| Joystick | SW (Button) | `32` |

### How it works
The game logic relies on a state machine with four states: `WAITING_TO_START`, `COUNTING_DOWN`, `STOPPED`, and `HACKER_MODE`. 

At startup, the display shows a random target number between 1000 and 9000. When the countdown starts, it drops from 9999 towards 0. After stopping it, the absolute error (distance from target) is calculated and printed to the Serial Monitor.

| State / Input | Behaviour |
|---|---|
| Joystick DOWN (Y-axis) | Starts the countdown (transitions to `COUNTING_DOWN`) |
| Joystick Button | Stops the countdown (transitions to `STOPPED`) |
| Joystick UP (Y-axis) | Resets the game with a new target (transitions to `WAITING_TO_START`) |
| Joystick RIGHT (X-axis) | Secretly enters `HACKER_MODE` (only works when `STOPPED`) |

**Key mechanisms:**
- **Non-blocking multiplexing:** `refreshDisplay()` cycles through digits every 2 ms (`REFRESH_INTERVAL_MS`) using `millis()`.
- **Game Speed:** The countdown decreases by 1 unit every 2 ms (`INTERVAL_COUNTDOWN`).
- **Input Polling & Dead zones:** The joystick is read every 150 ms to act as a debounce, and a dead zone of 450 is applied around the center value (2000) to prevent drift and false triggers.
- **Leading Zeros:** Unnecessary leading zeros are blanked natively inside `setDisplayNumber()` by skipping the display buffer assignment when a digit is zero and not the last digit.

### Code structure
- `refreshDisplay()` - Cycles the active digit to create the illusion of a static 4-digit number.
- `writeReg(uint8_t logicalPattern)` - Converts logical segments to electrical levels and transmits the 8 bits into the 74HC595 shift register.
- `setDisplayNumber(uint16_t number)` - Extracts digits via modulo/division, updates the display buffer, and suppresses leading zeros.
- `printScore()` - Calculates the absolute error, checks for a new high score, and logs data to the Serial Monitor.
- Enums: `GameState` manages the high-level flow of the game.

### Challenges and decisions
- **Display multiplexing blocks:** If `refreshDisplay()` is not called frequently enough, the display flickers. Fixed by removing all `delay()` functions and strictly using `millis()` for a 2 ms refresh interval and a 150 ms joystick sampling interval.

### Bonus
- **Random Targets:** A new target between 1000 and 9000 is generated using `random()` seeded by an unconnected analog pin at the start of every round.
- **High Scores:** The program tracks the `bestScore` across rounds. If a player achieves a lower error than the current best, it prints `"NEW HIGH SCORE!"` to the Serial Monitor.
- **Hacker Mode - Secret Bonus:** Pushing the joystick right after stopping the counter enters Hacker Mode. The selected digit provides a visual cue (the decimal point is illuminated via `|= 0b00000001`). The X-axis selects the active digit, the Y-axis increments/decrements the value by powers of 10 (`pwr[] = {1000, 100, 10, 1}`), and pressing the button confirms the fake score.

### Photos
Breadboard Setup
![Breadboard Setup](photos/Homework5_breadboard.png)

Schematic Setup
![Schematic Setup](photos/Homework5_schem.png)

Circuit Side View
![Circuit Side View](photos/circuit_photo_side.jpeg)

Circuit Above View
![Circuit Above View](photos/circuit_photo_above.jpeg)

Serial Monitor Result
![Serial Monitor Result](photos/Serial_Monitor_result.png)



Video: [YouTube Demo](https://youtu.be/mfl0mKNLItA?is=9RE71jbLH5_ebZA5)
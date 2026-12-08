# Introduction to Robotics

This private repository contains the laboratory assignments for the Introduction to Robotics course, taken during the 3rd year at the Faculty of Mathematics and Computer Science, University of Bucharest. Each folder includes the specific project requirements, implementation details, editable simulation files or source code, and visual demonstrations of the circuits.

## [Homework 2 - Falstad Circuits](Homework2/README.md)
- **Requirement:** Design, calculate, and simulate three fundamental DC circuits (Series, Parallel, and RC) using the Falstad Circuit Simulator to demonstrate KVL, KCL, and capacitor charge/discharge behaviors.
- **Files:** `circuit1.txt`, `circuit2.txt`, `circuit3_paralel.txt`, `circuit3_serie.txt`, and associated screenshot images. 
- **Implementation details:** Theoretical calculations for current, voltage drops, power dissipation, and RC time constants, compared directly against simulation measurements.
- **Documentation:** See the [Homework 2 README](Homework2/README.md) for full calculations and circuit screenshots.
- **Video:** N/A (Hardware video not required for this simulation assignment; see screenshots inside).

## [Homework 3 - Fan Control and Status Panel](Homework3/README.md)
- **Requirement:** Build a simplified fan control and status panel using an ESP32. The system simulates a ventilation fan controlled by a potentiometer, provides visual operating status feedback via an RGB LED, and plays a notification sound on a passive buzzer. All timing operations are non-blocking using `millis()`.
- **Files:** Source code in folder [esp32](Homework3/esp32) and photo folder [photos](Homework3/photos) containing `Homework3_b.png`, `Homework3_schem.png`, and `circuit_photo.jpeg`.
- **Implementation details:** Features ADC signal smoothing (EMA filter), PWM brightness mapping, state hysteresis to prevent LED flickering, and a non-blocking custom buzzer melody ("Bink's Sake") that plays once upon entering the high-speed threshold.
- **Documentation:** See the [Homework 3 README](Homework3/README.md) for the full circuit, state tables, component list, and wiring details.
- **Video:** [YouTube Demo](https://youtu.be/zw3kBiuEYhc?is=u4Bh1rjAk7MD1Arz)

## [Homework 4 - Smart Lamp Controller](Homework4/README.md)
- **Requirement:** Complete Smart Lamp Controller. The system uses a single push button to manage six operating modes (OFF, DIM, MEDIUM, FULL, BLINK, and BREATHING) relying on non-blocking timing and interrupt-assisted button handling.
- **Files:**  Source code in folder [esp32](Homework4/esp32) and photo folder [photos](Homework4/photos) containing schematic `Homework4_schem.png`, breadboard setup `Homework4_breadboard.png` and physical setup photo `circuit_photo.jpeg`.
- **Implementation details:** Combines a hardware interrupt (`FALLING` edge) with a 30 ms software debounce. Features advanced input detection including double-clicks (350 ms timeout) and long-presses (≥ 1000 ms). Includes an independent system heartbeat and non-blocking fading (breathing effect). The system also tracks and prints raw hardware interrupts versus validated software presses.
- **Documentation:** See the [Homework 4 README](Homework4/README.md) for the full state table, wiring details, and explanations of mechanical bounce and double-click logic.
- **Video:** [YouTube Demo](https://youtu.be/YiSCseaeI-M?is=81GYKZfXNbxxP3wH)

## [Homework 5 - Stop the Counter!](Homework5/README.md)
- **Requirement:** Build a simple reaction game using the ESP32, a 74HC595 shift register, a four-digit seven-segment display, and a joystick. The player must stop a fast-paced countdown as close as possible to a target number.
- **Files:** Source code in folder `esp32` and images `Homework5_breadboard.png`, `Homework5_schem.png`, `circuit_photo_above.jpeg`, `circuit_photo_side.jpeg`, `Serial_Monitor_result.jpeg`.
- **Implementation details:** Uses bitwise operations and a shift register to drive a 4-digit 7-segment display (multiplexing). The game uses a non-blocking state machine with joystick dead zones for robust input. Includes Random Targets, High Scores tracking, and a secret Hacker Mode allowing the player to manipulate the digits after stopping the countdown.
- **Documentation:** See the [Homework 5 README](Homework5/README.md) for the state machine logic, pinouts, and shift register implementation details.
- **Video:** [YouTube Demo](https://youtu.be/mfl0mKNLItA?is=9RE71jbLH5_ebZA5)

## [Homework 6 - Three-Floor Elevator Controller](Homework6/README.md)
- **Requirement:** Design and build a three-floor elevator control system using the ESP32 and native ESP-IDF. The elevator responds to physical floor requests, simulates door operations and floor-to-floor movement, queues requests received while busy, and provides visual and audible feedback using non-blocking timing.
- **Files:** Source code in folder [IDF_project](Homework6/IDF_project) and photo folder [photos](Homework6/photos) containing `Homework6_breadboard.png`, `Homework6_schem.png`, `circuit_photo_above.jpeg`, `circuit_photo_side.jpeg`, and `Serial_Monitor_result.png`.
- **Implementation details:** Built on dual-core FreeRTOS multitasking (`buttonPollingTask` on Core 0 and `elevatorControlTask` on Core 1) with a 5-state machine (`DOORS_OPEN`, `DOORS_CLOSING`, `MOVING`, `ARRIVING`, and `FAULT_EMERGENCY`). Uses a 74HC595 shift register to drive the 7-segment floor display, directional (`SCAN`) scheduling with intermediate stops, 6 custom LEDC PWM buzzer audio cues, a dedicated door hold/close button, and an emergency stop toggle.
- **Documentation:** See the [Homework 6 README](Homework6/README.md) for the state machine table, GPIO pinout, 74HC595 bit-to-segment mapping, and scheduling logic.
- **Video:** [YouTube Demo](https://youtu.be/K_DWVdjW2fs?is=rx5Lv-C-29AQWnq0)

## [Homework 7 - Sensor Arcade (Vertical Fruit Skewer)](Homework7/README.md)
- **Requirement:** Design and implement an interactive game using the ESP32, a 16x2 LCD, a buzzer, and at least two different physical sensors (three recommended) in native ESP-IDF. The game must feature custom LCD characters and animations, meaningful sensor-driven gameplay, distinct sound effects, full state transitions (start, gameplay, win/game-over, restart), and a non-blocking architecture.
- **Files:** Source code in folder [IDF_project](Homework7/IDF_project) and photo folder [photos](Homework7/photos) containing `Homework7_breadboard.png`, `Homework7_schem.png`, `circuit_photo_above.jpeg`, `circuit_photo_side.jpeg`, and 12 custom character preview sprites (`BOMB.png`, `FLASH.png`, `FRUIT_F1.png`, `FRUIT_F2.png`, `GOLDEN_FRUIT.png`, `SKEWER_F1.png`, `SKEWER_F2.png`, `STICK_TIP.png`, `MENU_ARROW.png`, `MENU_CROWN.png`, `MENU_CURTAIN.png`, `MENU_SHURIKEN.png`).
- **Implementation details:** Rotates the 16x2 HD44780 LCD (4-bit mode) vertically into a 2-column × 16-row tower driven by a `20 ms` non-blocking FreeRTOS/ESP-IDF loop and a 5-state machine (`START`, `TRANSITION`, `PLAYING`, `LEVEL_CLEAR`, `GAME_OVER`). Integrates three sensor types into gameplay: two digital IR obstacle sensors for lane switching, menu navigation, and 2-player controls; a photoresistor (LDR) voltage divider for a 3-second Slow-Mo ability; and an MPU6050 IMU over I2C for shake-to-clear bombs. Includes dynamic 2-bank CGRAM switching, a non-blocking curtain wipe transition, LEDC PWM audio with combo pitch-scaling catch chimes, adaptive difficulty, persistent NVS high-score storage, three game modes (`CLASSIC`, `ENDLESS`, `2P VS`), Golden Fruits, and a hidden Ninja Mode (`3x`) unlocked by covering the LDR and shaking the board on the start screen.
- **Documentation:** See the [Homework 7 README](Homework7/README.md) for the Game Design section, GPIO pinout, CGRAM banks, state machine, buzzer table, and modular code structure.
- **Video:** [YouTube Demo](https://youtu.be/PrKD9MP4Uuo?feature=shared)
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
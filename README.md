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
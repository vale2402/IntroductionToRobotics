## Homework 4 - Smart Lamp Controller

### Task
Complete the Smart Lamp Controller introduced in Laboratory 3. The requirements are:
- **Operating Modes:** Implement OFF, DIM, FULL, and BLINK modes controlled by debounced button presses.
- **Independent Operations:** Implement non-blocking blinking and an independent system heartbeat using `millis()`.
- **Short and Long Presses:** Distinguish between short and long presses and implement their corresponding actions.
- **Interrupt-Assisted Button Handling:** Use a GPIO interrupt to detect possible button events, while preserving debouncing and all previous functionality.

### Components
- 1x ESP32-WROOM-32 (HiLetgo WiFi Module) - main microcontroller
- 1x Pushbutton - mode control
- 1x Red LED (633nm) - smart lamp output
- 1x 220 Ω resistor - current limiting for the external LED
- 1x Breadboard and jumper wires

### Circuit
| Component | Pin | ESP32 GPIO |
|---|---|---|
| Pushbutton | Terminal 1 | `21` |
| Pushbutton | Terminal 2 | `GND` |
| Red LED | Anode (+) | `18` |
| Red LED | Cathode (-) | `GND` (via 220 Ω resistor) |
| Built-in LED| Internal | `2` |

- **Button Wiring:** The button is wired to ground and utilizes the ESP32's internal pull-up resistor (`INPUT_PULLUP`). This keeps the pin `HIGH` by default and pulls it `LOW` when pressed, avoiding a floating input.
- **LED Resistor:** The 220 Ω resistor limits the current to the red LED. Assuming a 3.3V logic level and a ~2.0V forward voltage for a red LED, the drawn current is `(3.3V - 2.0V) / 220 Ω ≈ 5.9 mA`, which is safely within the ESP32's limits.
- **Schematic & Setup:** See [`Homework4_schem.png`](photos/Homework4_schem.png) and [`Homework4_breadboard.png`](photos/Homework4_breadboard.png).

### How it works
The lamp transitions through four different states via a single button. A hardware interrupt flags a possible press, and a non-blocking software debouncer confirms it. A system heartbeat blinks the built-in LED continuously, completely independent of the smart lamp's state.

| State / Input | Behaviour |
|---|---|
| **Short Press** (Single) | Cycles mode: OFF → DIM → MEDIUM → FULL → BLINK → BREATHING → OFF. |
| **Double Click** (< 350 ms) | Immediately jumps to `MODE_FULL` (`PWM = 255`). |
| **Long Press** (≥ 1000 ms) | Immediately resets the mode to OFF, ignoring release actions. |
| `MODE_OFF` | Lamp is completely off (`PWM = 0`). |
| `MODE_DIM` | Lamp is at ~25% brightness (`PWM = 64`). |
| `MODE_MEDIUM` | Lamp is at ~50% brightness (`PWM = 128`). |
| `MODE_FULL` | Lamp is at 100% brightness (`PWM = 255`). |
| `MODE_BLINK` | Lamp toggles ON/OFF every 500 ms without blocking the loop. |
| `MODE_BREATHING` | Lamp smoothly fades up and down, updating by a value of 5 every 20 ms. |


**Key mechanisms:**
- **Interrupts & Debouncing:** A `FALLING` edge triggers the `handleButtonInterrupt` ISR. The ISR only sets a flag (`buttonEvent = true`) and increments `rawInterruptCount`. The main loop applies a `30` ms software debounce before confirming the input and incrementing `validPressCount`.
- **Double-Click Handling:** To detect double-clicks, the single-click action is deliberately delayed. It only executes if `350` ms pass since the button release without a second click occurring.
- **Non-blocking timing:** `millis()` tracks both the 500 ms heartbeat (`blinkIntervalInt`) and the 500 ms external lamp blink (`blinkIntervalExt`) independently. 


### Code structure
- `setup()` - Configures pin modes, ensures the LED starts OFF, reads the initial button state, and attaches the `FALLING` interrupt.
- `loop()` - Evaluates the interrupt flag, validates the button state with software debouncing, processes short and long presses, and handles the timing for both LEDs.
- `handleButtonInterrupt()` - The ISR marked with `IRAM_ATTR`. 
- **Constants / Enums:** `LampMode` encapsulates the 6 states. Timers (`doubleClickTimeout = 350`, `debounceDelay = 30`, `blinkIntervalExt = 500`) are stored in named constants.
- **Source:** [`esp32/src/main.cpp`](esp32/src/main.cpp)

### Challenges and decisions
- **Validating Interrupts (Mechanical Bounce):** Because a mechanical button bounces, a single press can cause multiple `FALLING` interrupts. **Fix:** The ISR only sets a flag indicating a *possible* event. The `loop()` then enters an `isMonitoring` state, ignoring further interrupts and applying a 30 ms software debounce before verifying and accepting the press.
- **Double-Click Delay:** You cannot immediately execute a single click if you want to allow double-clicks. **Fix:** The code records `lastReleaseTime` and waits for `currentTime - lastReleaseTime >= doubleClickTimeout` before registering a single short press.
- **Interrupt Statistics (Why they differ):** The Serial monitor prints `Raw Interrupts` vs `Valid Presses`. These values differ significantly because mechanical contacts "bounce" rapidly when closing. The hardware interrupt faithfully catches every electrical falling edge (the bounce), while the software debounce filters these out, registering only one valid press per physical interaction.

### Bonus
- **Double-click:** Implemented with a 350 ms timeout block.
- **Additional Modes:** Added `MODE_MEDIUM` and `MODE_BREATHING` (non-blocking 20 ms fade loop).
- **Interrupt Statistics:** Verified the bounce effect by printing raw ISR hits vs validated inputs.

### Demo
Breadboard Setup
![Breadboard Setup](photos/Homework4_breadboard.png)


Schematic Setup
![Schematic Setup](photos/Homework4_schem.png)


Circuit photo
![Circuit photo](photos/circuit_photo.jpeg)


Video: [YouTube Demo](<https://youtu.be/YiSCseaeI-M?is=81GYKZfXNbxxP3wH>) 

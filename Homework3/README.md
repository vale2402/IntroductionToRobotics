## Homework 3 - Fan Control and Status Panel

### Task
Build a simplified fan control and status panel using an ESP32. The system simulates a ventilation fan (using a standard external LED) controlled by a potentiometer, provides visual operating status feedback via an RGB LED, and plays a notification sound on a passive buzzer when the system reaches high operating thresholds. All timing operations (system heartbeat, sensors, serial monitor, animation, and audio) must be non-blocking using `millis()`.

### Components
- 1x ESP32 microcontroller
- 1x Potentiometer - represents the requested fan speed
- 1x Standard LED - external indicator simulating the fan output
- 1x Common-cathode RGB LED - indicates the current operating level
- 1x Passive Buzzer - provides sound notifications
- 5x 220 Ω resistors - current limiting for the external LED, all three RGB channels, and the passive buzzer
- Jumper wires and breadboard

### Circuit

| Component | Pin | ESP32 |
|---|---|---|
| External LED (Fan) | Anode | `18` |
| RGB LED (Red) | Anode | `25` |
| RGB LED (Green) | Anode | `26` |
| RGB LED (Blue) | Anode | `27` |
| Passive Buzzer | Positive pin | `23` |
| Potentiometer | Wiper | `34` |
| Built-in LED | Internal | `2` |

**Wiring constraints & Resistors:** 
The potentiometer is powered directly from the ESP32's **3.3V** pin, not 5V, to match the ADC reference voltage limits. I used 220 Ω resistors for all LED connections and the passive buzzer. Given the ESP32's 3.3V logic level and a typical LED forward voltage of ~2.0V, the 220 Ω resistor restricts the current to a safe \~5.9 mA (`(3.3V - 2.0V) / 220 Ω`), which safely illuminates the LEDs while protecting the ESP32 GPIO pins. For the buzzer, the series resistor limits the current drawn from the GPIO pin and softens the volume.

### How it works
The system reads the potentiometer analog value (0-4095) continuously and updates the external "fan" LED using PWM (mapped to 0-255). The RGB LED acts as a dashboard status indicator, stepping through different colors based on the ADC reading. A passive buzzer alerts the operator when reaching the high-speed thresholds, and the built-in LED blinks as a constant system heartbeat.

| State / Input (ADC) | Operating Level | Fan LED | RGB LED | Buzzer |
|---|---|---|---|---|
| `<= 1365` | Low | PWM (Dim) | Blue | Off |
| `<= 2730` | Medium | PWM (Medium) | Yellow | Off |
| `<= 4000` | High | PWM (Bright) | Red | Plays melody once on entry |
| `> 4000` | Max (Anim) | PWM (Max) | RGB transition animation | Plays melody once on entry |

**Key mechanisms:**
- **Non-blocking timing:** `millis()` replaces `delay()` entirely. There are separate, independent interval trackers for the heartbeat (`250 ms`), serial debugging (`500 ms`), RGB animation (`150 ms`), and note playback durations.
- **Hysteresis:** A `margin` of 50 is subtracted from the threshold boundaries when checking state transitions to prevent the RGB color from rapidly flickering back and forth if the potentiometer rests exactly on the borderline.
- **Smoothing:** An Exponential Moving Average (EMA) filter formula (`smoothPot = 0.1 * analogRead(...) + 0.9 * smoothPot`) softens the raw ADC readings, stabilizing the PWM duty cycle and preventing sudden jumps caused by noise. 

### Code structure
- `setup()` - Initializes pin modes and starts the serial communication at 115200 baud.
- `loop()` - The main non-blocking state machine. It updates the smoothed potentiometer reading, maps PWM, prints to the serial monitor, blinks the internal heartbeat LED, determines the operating level, and advances the melody if playing.
- `setColor()` - Helper function that takes red, green, and blue parameters (0-255) and writes them to the corresponding pins using `analogWrite()`.
- **Constants and variables:** Uses `unsigned long` for all `previousMillis` timestamps, named constants for the pins (e.g., `PotentiometerPin = 34`), and integer arrays (`melody[]`, `noteDurations[]`) to store the pitches and timings for the buzzer. 

### Challenges and decisions
- **Buzzer Current / Volume:** Connecting a passive buzzer directly to an ESP32 GPIO can sometimes draw more current than the pin is rated for, or result in an overwhelmingly loud sound. I fixed this by placing a 220 Ω resistor in series with the buzzer, which keeps the current well within safe limits and produces a more pleasant volume.

### Bonus 
- **Signal smoothing:** Applied an EMA filter on the ADC readings to stabilize noisy values before they reach the PWM output.
- **State hysteresis:** Built a state margin logic to prevent the RGB LED from flickering nervously when the potentiometer sits right on the threshold between two zones. 
- **Non-blocking Melody:** Implemented a short custom melody ("Bink's Sake" from *One Piece*) using independent `millis()` tracking to step through an array of notes (`NOTE_C4`, `NOTE_DS4`, etc.) and variable note durations, allowing the system heartbeat and fan to keep running uninterrupted during playback.
- **Max-out Animation:** Added a fourth state layer (`> 4000` ADC) which triggers a non-blocking RGB color rotation animation at 150 ms intervals, indicating maximum system load.

### Photos

![Breadboard Circuit Setup](photos/Homework3_b.png)


![Fritzing Schematic](photos/Homework3_schem.png)


![Circuit Photo](photos/circuit_photo.jpeg)


**Video Demo:** [Youtube](https://youtu.be/zw3kBiuEYhc?is=u4Bh1rjAk7MD1Arz)

In the video, you can observe the following sequence:
1. The built-in blue LED blinking continuously (the system heartbeat).
2. The potentiometer being turned, smoothly increasing the external LED's brightness (fan speed) without erratic jumping.
3. The RGB LED cleanly shifting from blue to yellow and then to red as the thresholds are crossed.
4. The "Bink's Sake" melody playing via the buzzer the moment the system enters the upper third range, triggering only once.
5. The potentiometer maxed out to trigger the bonus RGB color cycling animation.
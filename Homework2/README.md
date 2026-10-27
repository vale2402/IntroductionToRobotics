# Homework 2 - Falstad Circuits

## Overview
This project explores fundamental DC circuit behaviors using the Falstad Circuit Simulator. The assignment is divided into three parts: a series circuit demonstrating Kirchhoff's Voltage Law (KVL), a parallel circuit demonstrating Kirchhoff's Current Law (KCL), and an RC circuit demonstrating the charging and discharging time constants of capacitors in both series and parallel configurations. 

*(Note: All calculus and formulas shown below are also available in the [Homework2_calcule](Homework2_calcule.txt) file.)*

---

## 1. Series Circuit (5 V DC)

**Description:** A simple series circuit designed to pass a target current of roughly 10 mA through a single LED.
**Simulation File:** `circuits/circuit1.txt`

### Components
- 1x 5V DC Voltage Source
- 1x LED (assuming a 2V forward voltage drop)
- 1x 100 Ω resistor (R1)
- 1x 200 Ω resistor (R2)

![Series Circuit](pictures/circuit1.png)

### Calculations vs. Simulation
I took the voltage on the LED as 2V. 
`U = 5V - 2V = 3V` for the 2 resistors in series.
I chose from existing resistors R1 as 100 Ω and R2 as 200 Ω which together gives us 300 Ω.

Using Ohm's Law, we calculated:
- `I = U / R(series) = 3V / 300 Ω = 0.01A = 10mA`
- `U1 = R1 * I = 100 Ω * 10mA = 1V`
- `U2 = R2 * I = 200 Ω * 10mA = 2V`
- `P1 = U1 * I = 1V * 10mA = 0.01W`
- `P2 = U2 * I = 2V * 10mA = 0.02W`

| Parameter | Theoretical Calculation | Falstad Simulation |
| :--- | :--- | :--- |
| **Current (I)** | 10 mA | 10.697 mA |
| **Voltage Drop R1** | 1 V | 1.07 V |
| **Voltage Drop R2** | 2 V | 2.139 V |
| **Power R1** | 10 mW (0.01 W) | 11.443 mW |
| **Power R2** | 20 mW (0.02 W) | 22.885 mW |

**Verification:** KVL is verified. The voltage drops across R1 (1.07V) and R2 (2.139V), plus the LED's forward voltage, correctly sum to the 5V source.

---

## 2. Parallel Circuit (9 V DC)

**Description:** A parallel circuit with two independent branches, each containing a resistor and an LED, calculated to draw different currents (10 mA and 5 mA).
**Simulation File:** `circuits/circuit2.txt`

### Components
- 1x 9V DC Voltage Source
- 2x LEDs (assuming 2V forward voltage each)
- 1x 700 Ω resistor (Branch 1)
- 1x 1.4 kΩ resistor (Branch 2)

![Parallel Circuit](pictures/circuit2.png)

### Calculations vs. Simulation
I took the voltage on the LED as 2V. 
`U = 9V - 2V = 7V` for each resistor.
I chose from existing resistors R1 as 700 Ω and R2 as 1.4 kΩ.

Using Ohm's Law, we calculated:
- `I1 = U / R1 = 7V / 700 Ω = 0.01A = 10mA`
- `I2 = U / R2 = 7V / 1.4 kΩ = 7V / 1400 Ω = 0.005A = 5mA`
- `I = I1 + I2 = 10mA + 5mA = 15mA`
- `P1 = U * I1 = 7V * 10mA = 0.07W`
- `P2 = U * I2 = 7V * 5mA = 0.035W`

| Parameter | Theoretical Calculation | Falstad Simulation |
| :--- | :--- | :--- |
| **Current I1** | 10 mA | 10.304 mA |
| **Current I2** | 5 mA | 5.199 mA |
| **Total Current (I)** | 15 mA | 15.503 mA |
| **Power R1** | 70 mW (0.07 W) | 74.319 mW |
| **Power R2** | 35 mW (0.035 W) | 37.845 mW |

**Verification:** KCL is verified; the total simulated current drawn from the source (15.503 mA) equals the sum of the currents passing through the two parallel branches.

---

## 3. RC Circuit (12 V DC)

**Description:** A circuit demonstrating capacitor charging and discharging using a push button. When pressed, the capacitors charge. When released, they discharge through an LED, causing it to fade out gradually. Two variations were tested: capacitors in parallel and in series.

### Common Components
- 1x 12V DC Source, 1x Push Button, 1x LED
- 2x 1 kΩ resistors
- 2x 10 µF capacitors

### A. Parallel Capacitor Configuration
**Simulation File:** `circuits/circuit3_paralel.txt`

**Formulas & Calculations:**
- `C(paralel) = C1 + C2 = 10 µF + 10 µF = 20 µF`
- `RC(paralel,closed) = R1 * C(paralel) = 1 kΩ * 20 µF = 20 ms` (charging, button pressed)
  - Expected charge time to threshold: `3 * tau = 3 * RC = 3 * 20 ms = 60 ms`
  - **Simulation Measurement:** 59.75 ms
- `RC(paralel,open) = (R1 + R2) * C(paralel) = (1 kΩ + 1 kΩ) * 20 µF = 40 ms` (discharging, button not pressed)
  - Expected discharge time to threshold: `3 * tau = 3 * RC = 3 * 40 ms = 120 ms`
  - **Simulation Measurement:** Doesn't get to 5% of the total Voltage

![RC Parallel Closed](pictures/circuit3_paralel_closed.png)
![RC Parallel Faded](pictures/circuit3_paralel_faded.png)
*Simulation Graph (Charging):* ![RC Parallel Charging](pictures/RC(paralel,closed)simulation.png)
*Simulation Graph (Discharging):* ![RC Parallel Discharging](pictures/RC(paralel,open)simulation.png)

### B. Series Capacitor Configuration
**Simulation File:** `circuits/circuit3_serie.txt`

**Formulas & Calculations:**
- `C(series) = C1 * C2 / (C1 + C2) = 10 µF * 10 µF / (10 µF + 10 µF) = 100 µF^2 / 20 µF = 5 µF`
- `RC(series,closed) = R1 * C(series) = 1 kΩ * 5 µF = 5 ms` (charging, button pressed)
  - Expected charge time to threshold: `3 * tau = 3 * RC = 3 * 5 ms = 15 ms`
  - **Simulation Measurement:** 14.95 ms
- `RC(series,open) = (R1 + R2) * C(series) = (1 kΩ + 1 kΩ) * 5 µF = 10 ms` (discharging, button not pressed)
  - Expected discharge time to threshold: `3 * tau = 3 * RC = 3 * 10 ms = 30 ms`
  - **Simulation Measurement:** Doesn't get to 5% of the total Voltage

![RC Series Closed](pictures/circuit3_serie.png)
![RC Series Faded](pictures/circuit3_serie_faded.png)
*Simulation Graph (Charging):* 

![RC Series Charging](pictures/RC(series,closed)simulation.png)

*Simulation Graph (Discharging):* 

![RC Series Discharging](pictures/RC(series,open)simulation.png)

### Simulation Insights & Challenges
During the simulation, the discharging phase never reaches 0V (or 5% of the total voltage). This behavior is expected because the LED in the discharge path requires a minimum forward voltage (approx. 1.8V - 2V) to conduct. Once the discharging capacitors drop below this forward voltage threshold, the LED acts as an open circuit, trapping the remaining voltage inside the capacitors.


---
### Bonus: Modificarea descărcării folosind un comutator SPDT

**Modificarea realizată:**
În circuitul RC (configurația serie), am înlocuit rezistența simplă de pe calea de descărcare cu un comutator de tip SPDT (Single Pole Double Throw) care comută între două rezistențe de valori diferite: 1 kΩ și 10 kΩ.
**Fișier simulare:** `circuits/circuit_bonus.txt`

**Noul comportament și explicația:**
Această modificare permite selectarea manuală a rutei de descărcare, schimbând astfel rezistența și constanta de timp ($\tau$). Prin comutarea între cele două ramuri, se poate observa clar schimbarea intensității cu care luminează LED-ul:
- Când comutatorul este pe ramura de **1 kΩ**, rezistența este mai mică, curentul care trece prin LED este mai mare, iar condensatoarele se descarcă mai rapid.
- Când comutatorul este pe ramura de **10 kΩ**, curentul este limitat, intensitatea luminoasă a LED-ului scade vizibil, iar timpul de stingere (fade-out) crește.

![Descărcare prin ramura de 1k](pictures/circuit_bonus_1k.png)

![Descărcare prin ramura de 10k](pictures/circuit_bonus_10k.png)

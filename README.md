# Smart ID-Based Automated Parking System

An Arduino Uno dual-gate (Entry & Exit) automated parking barrier controller with barcode ID verification, ultrasonic vehicle-passing detection, status LEDs, and piezo buzzer alerts.

- **Wokwi Simulation:** https://wokwi.com/projects/460921961090950145
- **Presentation:** [`docs/Smart_ID_Parking_System.pptx`](docs/Smart_ID_Parking_System.pptx) | [`docs/Smart_ID_Parking_System.pdf`](docs/Smart_ID_Parking_System.pdf)

---

## Features

- **Dual-Gate Control:** Independent Entry (`entryGate`) and Exit (`exitGate`) SG90 servo barriers (`0°` closed, `90°` open).
- **Barcode ID Verification:** Validates vehicle IDs (`CAR1`, `CAR2`, `CAR3`, case-insensitive) via Serial UART (`9600` baud; simulated using Wokwi Serial Monitor).
- **Two-Phase Ultrasonic Passing Detection:** Uses two HC-SR04 sensors to detect when a vehicle enters the gate zone (`<= 15 cm`) and automatically closes the barrier once the vehicle clears (`>= 20 cm`), with a `15 s` safety timeout.
- **Visual & Audio Feedback:**
  - Entry Granted: Green LED (`pin 7`) + `1000 Hz` tone
  - Exit Approved: Cyan LED (`pin 4`) + `1200 Hz` tone
  - Access Denied: Red LED (`pin 8`) + `400 Hz` tone

---

## Hardware & Pin Mapping

| Component | Purpose | Arduino Pin |
| :--- | :--- | :--- |
| Entry Pushbutton (`btn2`) | Vehicle arrival trigger at Entry (`INPUT_PULLUP`) | `D2` |
| Exit Pushbutton (`btn1`) | Vehicle arrival trigger at Exit (`INPUT_PULLUP`) | `D3` |
| Exit LED (`led2`, Cyan) | Exit barrier open indicator (+ `220 Ω` to GND) | `D4` |
| Exit Servo (`servo1`) | Exit barrier actuator | `D5` (PWM) |
| Piezo Buzzer (`bz1`) | Audio feedback (+ `220 Ω` to GND) | `D6` |
| Entry Green LED (`led3`) | Entry access granted indicator (+ `220 Ω` to GND) | `D7` |
| Denied Red LED (`led4`) | Invalid ID indicator (+ `220 Ω` to GND) | `D8` |
| Entry Servo (`servo2`) | Entry barrier actuator | `D9` (PWM) |
| Entry Ultrasonic (`ultrasonic1`) | Entry vehicle passing sensor (`TRIG` / `ECHO`) | `D10` / `D11` |
| Exit Ultrasonic (`ultrasonic2`) | Exit vehicle passing sensor (`TRIG` / `ECHO`) | `D12` / `D13` |

---

## Repository Structure

```text
smart-id-parking-system/
├── sketch.ino                      # Arduino Uno firmware (GateState controller)
├── diagram.json                    # Fixed Wokwi circuit schematic & breadboard wiring
├── libraries.txt                   # Wokwi library manifest (Servo)
├── README.md                       # Project documentation
└── docs/
    ├── Smart_ID_Parking_System.pptx
    └── Smart_ID_Parking_System.pdf
```

---

## How to Run in Wokwi

1. Open [the Wokwi project](https://wokwi.com/projects/460921961090950145) (or paste `sketch.ino` and `diagram.json` from this repo).
2. Start the simulation and open the **Serial Monitor**.
3. Press the **Entry button** (or keyboard key `1`) or **Exit button** (key `2`).
4. Type an authorized barcode (`CAR1`, `CAR2`, or `CAR3`) and press Enter — the corresponding gate opens to `90°`.
5. In Wokwi, slide the corresponding HC-SR04 ultrasonic sensor distance below `15 cm` (vehicle passing), then above `20 cm` (vehicle cleared) to trigger automatic gate closure (`0°`).
6. Test an invalid code (e.g., `XYZ9`) to verify access denial (`redLED` + `400 Hz` tone).

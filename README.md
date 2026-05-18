# Automated Work Offset Setting System for CNC Milling Machines

> Final Year Project — 2019/20 Engineering Technology Batch  
> Faculty of Technology, Sabaragamuwa University of Sri Lanka  
> Presented at **Innovatech 2026** · Published at **URSTech 2026**

---

## Overview

CNC milling machines traditionally require operators to set work offsets manually using edge finders and dial indicators — a slow, error-prone process that increases machine downtime and depends on operator skill.

This project develops a **semi-automated work offset detection system** that uses Time-of-Flight distance sensors and a custom firmware to automatically detect and set X, Y, and Z reference positions, reducing setup time and improving machining consistency.

---

## Features

- Automatic 3-axis (X, Y, Z) work offset detection using VL53L1X ToF sensors
- Homing sequence on startup using limit switches
- Real-time step-based coordinate tracking
- Sensor distance to machine coordinate conversion
- Manual axis jogging via keypad
- Live position display on LCD
- Limit switch safety cut-off during all motion
- Event-driven sensor reads — prevents I2C bus contention with motor control

---

## Hardware

| Component | Quantity | Purpose |
|---|---|---|
| Arduino Mega 2560 | 1 | Main microcontroller |
| NEMA 17 Stepper Motor | 3 | X, Y, Z axis motion |
| TB6600 Stepper Driver | 3 | Motor drive per axis |
| VL53L1X ToF Sensor | 3 | Work offset detection |
| Limit Switch | 3 | Homing and safety |
| 16×2 LCD (I2C) | 1 | User display |
| 4×4 Keypad | 1 | User input |
| Lead Screw 300mm | 3 | Linear motion |
| 12V DC Power Supply | 1 | System power |

---

## Wiring Summary

| Component | Arduino Pins |
|---|---|
| X axis — DIR / STEP | 2 / 3 |
| Y axis — DIR / STEP | 4 / 5 |
| Z axis — DIR / STEP | 7 / 6 |
| Limit switch X / Y / Z | 18 / 19 / 17 |
| XSHUT X / Y / Z | 30 / 31 / 32 |
| Keypad rows | 22, 23, 24, 25 |
| Keypad cols | 26, 27, 28, 29 |
| LCD + Sensors | SDA / SCL (I2C bus) |

> All three VL53L1X sensors share the I2C bus. XSHUT pins are used to power each sensor individually and assign unique addresses (0x30, 0x31, 0x32) to avoid address conflicts.

---

## How It Works

### 1. Homing
On startup, each axis moves toward its limit switch. When triggered, the position counter resets to zero — establishing machine home coordinates.

### 2. Sensor Read (Press key `6`)
The active axis sensor powers up via XSHUT, takes a single distance reading, compensates for physical mounting offset, then powers down. This event-driven approach keeps the I2C bus free during motor movement.

### 3. Go To Offset (Press key `9`)
The firmware converts the sensor reading to a target step coordinate:

```cpp
long targetSteps = (long)((cm * 10.0 / leadScrewPitch) * stepsPerRevolution);
stepsRemaining   = abs(current - targetSteps);
direction        = (current < targetSteps);
```

The axis then moves the delta between the current position and the target.

---

## Keypad Controls

| Key | Action |
|---|---|
| `A` | Select X axis |
| `B` | Select Y axis |
| `C` | Select Z axis |
| `1` | Move forward |
| `3` | Move backward |
| `2` | Stop |
| `6` | Read sensor |
| `9` | Go to detected offset |
| `0` | Re-home all axes |

---

## Libraries Used

- [Keypad](https://github.com/Chris--A/Keypad)
- [Adafruit_VL53L1X](https://github.com/adafruit/Adafruit_VL53L1X)
- [LiquidCrystal_I2C](https://github.com/johnrickman/LiquidCrystal_I2C)
- Wire (built-in)

---

## Key Technical Challenge

All three VL53L1X sensors and the LCD share the same I2C bus (SDA/SCL). Continuously polling sensors in the main loop disrupted stepper motor step timing, causing motors to stall and the LCD to crash.

**Solution:** Sensor reads are triggered only on button press (event-driven). Each sensor is powered up via its XSHUT pin only during its read, then immediately powered down — keeping the bus free during all motor movement.

---

## Project Structure

```
├── main.ino              # Full firmware source
├── README.md             # This file
├── components.md         # Full components list with specs
├── wiring_diagram.png    # Wiring diagram
└── images/
    ├── machine.jpg
    ├── wiring.jpg
    ├── lcd_display.jpg
    └── sensor_mounting.jpg
```

---

## Recognition

- 🏛️ Presented at **Innovatech 2026** — Invention & Innovation Exhibition, evaluated by the Sri Lanka Inventors Commission (SLIC)
- 📄 Published at **URSTech 2026** — 3rd Undergraduate Research Symposium of Technology, SUSL
- 🎓 Assessed as the Final Year Research Project of the 2019/20 Engineering Technology batch

---

## Team

| Name | Index |
|---|---|
| W.M.N. Kumara *(Firmware & Electronics)* | 19TEE0353 |
| B.L.S. Lakshan | 19TEE0356 |
| O.K.D.R. Nadeepa | 19TEE0366 |
| K.H.L. Nisansala | 19TEE0370 |
| K.E.S.A. Premarathna | 19TEE0385 |
| S.S.C.L. Jayasahan | 22TEE1067 |

---

## License

This project is open source. Feel free to use or build on it with attribution.

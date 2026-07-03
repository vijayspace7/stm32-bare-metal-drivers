# Bare-Metal Sensor Driver — ADXL345 over I2C on STM32F407G-DISC1

A bare-metal I2C device driver for the ADXL345 3-axis accelerometer, written entirely in register-level C with no HAL or middleware. Includes threshold-based vibration alert using onboard LEDs.

---

## Hardware

| Component | Details |
|---|---|
| MCU | STM32F407G-DISC1 |
| Sensor | ADXL345 3-axis accelerometer |
| Protocol | I2C1, Standard Mode, 100kHz |
| I2C Pins | PB6 (SCL), PB7 (SDA) |

## Wiring

| STM32F407G-DISC1 | ADXL345 |
|---|---|
| 3.3V | VCC |
| GND | GND |
| PB6 | SCL |
| PB7 | SDA |
| GND | SDO (sets address to 0x53) |
| GND | CS (enables I2C mode) |

---

## Features

- Pure register-level I2C driver — no HAL
- Full GPIO configuration: Alternate Function, Open-Drain, Pull-up, AF4
- I2C peripheral configuration: clock, CCR, TRISE
- ADXL345 initialization: data rate, range, power control
- Device ID verification (reads 0xE5 from DEVID register)
- XYZ acceleration reading with high/low byte combining
- Threshold-based vibration alert using onboard LEDs
  - Green LED (PD12) — normal operation
  - Red LED (PD14) — vibration threshold exceeded

---

## How It Works

### I2C Driver Layer
Five primitive functions handle all I2C communication:
- `I2C_Start()` — generates START condition
- `I2C_SendAddress()` — sends 7-bit address with R/W bit
- `I2C_WriteData()` — transmits one byte
- `I2C_ReadData()` — receives one byte with ACK/NACK control
- `I2C_Stop()` — generates STOP condition

### Sensor Layer
Built on top of the I2C primitives:
- `ADXL345_WriteRegister()` — writes to any sensor register
- `ADXL345_ReadRegister()` — reads from any sensor register
- `ADXL345_Init()` — configures data rate, range, wakes sensor
- `ADXL345_CheckID()` — verifies 0xE5 device ID
- `ADXL345_ReadXYZ()` — reads all three axes

### Threshold Alert
```
magnitude = |X| + |Y| + |Z|
if magnitude > 400  →  Red LED ON   (vibration detected)
else                →  Green LED ON (normal)
```

At rest flat: X~0, Y~0, Z~256 (1g gravity), magnitude~256
Threshold set at 400 — tune in main.c as needed.

---

## Expected Output at Rest (Flat on Table)

| Axis | Raw Value | Meaning |
|---|---|---|
| X | ~0 | No horizontal force |
| Y | ~0 | No horizontal force |
| Z | ~256 | 1g gravity downward |

Scale factor: 3.9mg per LSB in full resolution ±2g mode.

---

## Tools Used

- STM32CubeIDE
- Saleae Logic (logic analyzer for I2C verification)
- STM32F407G-DISC1 onboard ST-Link for flashing and debugging

---

## Author

Vijay Teja Uppalapati
[github.com/vijayspace7](https://github.com/vijayspace7)

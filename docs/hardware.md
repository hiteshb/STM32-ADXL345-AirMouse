# Hardware

## Wiring diagram

```mermaid
flowchart LR
    subgraph MCU[STM32F401RBT6 board]
        V[3.3 V]
        G[GND]
        SCL[PB6]
        SDA[PB7]
        L[PC8]
        R[PC9]
    end
    V --- AV[ADXL345 VCC and CS]
    G --- AG[ADXL345 GND and SDO]
    SCL --- AC[ADXL345 SCL]
    SDA --- AD[ADXL345 SDA]
    L --- SL[Left button] --- G
    R --- SR[Right button] --- G
```

## ADXL345 connections

| ADXL345 pin | Connect to | Purpose |
|---|---|---|
| VCC | 3.3 V | Power |
| GND | GND | Ground |
| CS | 3.3 V | Selects I2C mode |
| SDO / ALT ADDRESS | GND | Selects address `0x53` |
| SCL | PB6 | I2C clock |
| SDA | PB7 | I2C data |

## MCU pin configuration

| Signal | Pin | Configuration |
|---|---|---|
| I2C1 SCL | PB6 | AF4, open-drain, internal pull-up |
| I2C1 SDA | PB7 | AF4, open-drain, internal pull-up |
| USB D- | PA11 | AF10, push-pull, very high speed, no pull |
| USB D+ | PA12 | AF10, push-pull, very high speed, no pull |
| Left button | PC8 | Input, pull-up, pressed = low |
| Right button | PC9 | Input, pull-up, pressed = low |

## Design notes

- **I2C pull-ups:** The internal pull-ups are weak. Use external pull-ups (for example 4.7 kΩ to 3.3 V) if your sensor module does not include them.
- **Buttons:** Connect each button between its pin and GND. No external resistor is needed.
- **Crystal:** The PLL settings assume 8 MHz. A different crystal gives a wrong USB clock.
- **VBUS:** VBUS sensing is disabled, so the firmware does not use PA9.

## Programming interface (SWD)

| ST-Link | STM32 |
|---|---|
| SWDIO | PA13 |
| SWCLK | PA14 |
| GND | GND |
| NRST (optional) | NRST |

Connect the ST-Link target voltage pin if your programmer requires it.

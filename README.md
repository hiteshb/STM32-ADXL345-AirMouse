# STM32 ADXL345 Air Mouse

A tilt-controlled USB mouse built on the STM32F401RBT6 and the ADXL345 accelerometer, written in register-level bare-metal C.

Tilting the board moves the cursor. Two push buttons provide left and right click. The computer sees a standard USB HID mouse, so no custom driver is needed.

> **Project status:** The firmware has not yet been verified with ARM Compiler 5.06, on hardware, or with a USB host. See [Verification status](#verification-status).

## Highlights

- No HAL, CubeMX or RTOS. Peripherals are programmed through registers, using CMSIS headers.
- Own USB OTG FS device driver (polled): enumeration, control transfers and HID interrupt IN endpoint.
- I2C master driver with timeouts and error recovery.
- Low-pass filter, dead zone and output limit for cursor motion.
- 20 ms button debounce.
- No dynamic memory allocation in the application code.

## Hardware

| Item | Details |
|---|---|
| Microcontroller | STM32F401RBT6 (Cortex-M4, 128 KB flash, 64 KB SRAM) |
| Board | Raayan Mini |
| Sensor | ADXL345 (I2C address `0x53`) |
| Buttons | 2 momentary push buttons |
| Crystal | 8 MHz HSE (required) |
| Programmer | ST-Link (selected in the Keil project) |

### Pin summary

| Function | STM32 pin |
|---|---|
| I2C1 SCL / SDA | PB6 / PB7 |
| USB D- / D+ | PA11 / PA12 |
| Left / right click | PC8 / PC9 |

Full wiring is in [docs/hardware.md](docs/hardware.md).

## System overview

```mermaid
flowchart LR
    A[ADXL345] -- I2C1 --> M[STM32F401RBT6]
    B[Left and right buttons] -- GPIO --> M
    M -- USB full speed HID --> P[Computer]
```

## Quick start

1. Wire the sensor and buttons as shown in [docs/hardware.md](docs/hardware.md).
2. Open `Keil_main.uvprojx` in Keil uVision 5.
3. Build (**F7**) and download (**F8**) with an ST-Link.
4. Connect the USB port (PA11/PA12) to the computer and reset the board.

Detailed steps and test cases are in [docs/build-and-test.md](docs/build-and-test.md).

## Repository structure

```text
.
├── Inc/                  Header files
├── Src/                  Source files
├── docs/
│   ├── architecture.md   Modules, clocks, USB, data flow
│   ├── hardware.md       Wiring and pin configuration
│   └── build-and-test.md Build, flash and test procedure
├── Keil_main.uvprojx     Keil uVision 5 project
├── .gitignore
└── README.md
```

## Verification status

| Check | Status |
|---|---|
| Code review | Done |
| Syntax check and link with `arm-none-eabi-gcc` (startup code not included) | Done, no warnings reported |
| Build with ARM Compiler 5.06 | Not done |
| Test on hardware | Not done |
| Test with a USB host | Not done |

## Known limitations

- Cursor control uses tilt only. Fast hand movements can cause unwanted cursor motion because no gyroscope is used.
- Calibration offsets are fixed in the firmware and may not suit another sensor.
- The HID `GET_REPORT` request is not supported.
- No scroll wheel, middle button, remote wakeup or USB string descriptors.
- There is no error indication if the sensor is missing.

The full list is in [docs/architecture.md](docs/architecture.md#known-limitations).

## Author

Kernel Masters | **Nihith Potlapally**

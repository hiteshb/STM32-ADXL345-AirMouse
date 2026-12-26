# Architecture

## Modules

| Module | Responsibility |
|---|---|
| `main.c` | Start-up sequence and 10 ms application loop |
| `clock.c` | System and USB clocks, TIM2 timebase, SysTick delay |
| `gpio.c` | Pin configuration and button input |
| `i2c1.c` | I2C1 master driver |
| `adxl345.c` | Device ID check, configuration, reading and scaling |
| `mouse.c` | Filtering, dead zone, limits and debounce |
| `usb_device.c` | USB core setup, reset, enumeration and EP0 |
| `usb_descriptors.c` | Device, configuration, HID and report descriptors |
| `usb_hid_mouse.c` | EP1 IN endpoint, HID class requests and reports |

`usb_otg_regs.h` holds the USB OTG FS register definitions.

```mermaid
flowchart TD
    main --> clock
    main --> gpio
    main --> mouse
    main --> adxl345
    main --> i2c1
    main --> usb_device
    main --> usb_hid_mouse
    adxl345 --> i2c1
    usb_device --> usb_descriptors
    usb_device --> usb_hid_mouse
```

## Working flow

```mermaid
flowchart TD
    A[Clocks, TIM2, GPIO] --> B[USB device init]
    B --> C[I2C1, motion filter, ADXL345 init]
    C --> D[Service USB]
    D --> E{Configured by host?}
    E -- No --> D
    E -- Yes --> F{10 ms elapsed?}
    F -- No --> D
    F -- Yes --> G[Debounce buttons]
    G --> H{Sensor ready?}
    H -- No --> I[Retry sensor init]
    H -- Yes --> J[Read, scale, filter]
    I --> K{Movement or button change?}
    J --> K
    K -- Yes --> L[Send HID report]
    K -- No --> D
    L --> D
```

If the clock or USB core initialisation fails, the firmware stops in an endless loop. A sensor failure does not stop it.

## Clock tree

| Clock | Frequency | Derivation |
|---|---|---|
| HSE | 8 MHz | External crystal |
| PLL VCO | 336 MHz | HSE / 4 × 168 |
| SYSCLK and AHB | 84 MHz | VCO / 4 |
| USB | 48 MHz | VCO / 7 |
| APB1 | 42 MHz | AHB / 2 |
| TIM2 counter | 1 MHz | 84 MHz timer clock / 84 |

Flash is set to 2 wait states, with prefetch and caches enabled.

## Sensor

| Setting | Value |
|---|---|
| `DATA_FORMAT` (`0x31`) | `0x08`: full resolution, ±2 g, 256 LSB/g |
| `POWER_CTL` (`0x2D`) | `0x08`: measurement mode |
| Output data rate | 100 Hz (reset default) |
| Device ID (`0x00`) | `0xE5`, checked at start-up |

Each sample uses six single-byte reads starting at register `0x32`. The USB task runs after each read so that control requests are served during sensor access.

### I2C timing

The firmware sets `CR2 = 16`, `CCR = 80` and `TRISE = 17`. Because PCLK1 is 42 MHz, SCL is about **262 kHz**. This is within the ADXL345 limit of 400 kHz, but the register values do not form a standard STM32 100 kHz configuration.

## Motion processing

1. Subtract the calibration offsets (X: 1.63 LSB, Y: 4.28 LSB) and convert to g.
2. Apply a first-order low-pass filter (α = 0.25).
3. Multiply by a gain of 10 counts per g and truncate.
4. Set values with a magnitude below 2 counts to zero (about 11° of static tilt).
5. Limit the result to ±127.

Cursor X follows the sensor Y axis, and cursor Y follows the sensor X axis. Tilt sets cursor speed. At 1 g, the output is about 10 counts per report.

## USB

| Item | Value |
|---|---|
| Peripheral | OTG FS, internal PHY, forced device mode, full speed |
| Driver model | Polled, no USB interrupt in the NVIC |
| Power | Bus powered, 100 mA |
| VID / PID | `0x0483` / `0x5710` (STMicroelectronics test values) |
| EP0 | Control, 64 bytes |
| EP1 IN | Interrupt, 4 bytes, 10 ms interval |
| FIFO (words) | RX 0-127, EP0 TX 128-191, EP1 TX 192-255 |

### HID report

| Byte | Content |
|---|---|
| 0 | Bit 0 left, bit 1 right, bit 2 middle (unused), bits 3-7 padding |
| 1 | X, signed relative, -127 to 127 |
| 2 | Y, signed relative, -127 to 127 |
| 3 | Wheel, always 0 |

A report is sent when there is movement or a button change. If the endpoint is busy, the report is skipped. A button change is retried on the next cycle.

## Known limitations

- Hand acceleration is read as tilt, which can cause unwanted motion.
- The low and high bytes of an axis are read in separate transactions, so they can come from different samples.
- Calibration offsets are fixed at build time.
- `GET_REPORT` is not supported.
- No remote wakeup, full suspend handling or string descriptors.
- No LED or display reports errors.
- Use an assigned VID/PID before distributing hardware.

## Possible improvements

These are not implemented:

- Read all six data registers in one I2C burst.
- Use standard I2C timing values.
- Add startup calibration.
- Add a gyroscope for smoother motion control.

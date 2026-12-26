# Build, flash and test

## Requirements

- Keil uVision 5 with ARM Compiler 5.06
- Keil STM32F4xx Device Family Pack and ARM CMSIS pack
- ST-Link programmer
- Assembled hardware ([hardware.md](hardware.md))

## Build

1. Open `Keil_main.uvprojx`.
2. Install any packs that uVision reports as missing.
3. Check **Options for Target**:
   - Device: `STM32F401RBTx`
   - Compiler: ARM Compiler V5.06
   - Floating point hardware: Single Precision
   - Include path: `.\Inc`
4. Confirm that the Run-Time Environment includes **CMSIS:CORE** and **Device:Startup**.
5. Press **F7**. The output is created in `Objects/`.

The STM32F401RB uses the `STM32F401xC` device definition and `startup_stm32f401xc.s`. The device pack normally supplies the definition.

The motion filter uses `float`, so check that `SystemInit()` enables the FPU. The application configures the PLL itself in `Clock_Init()`.

## Flash

1. Connect the ST-Link ([SWD wiring](hardware.md#programming-interface-swd)).
2. Under **Options for Target → Debug**, select **ST-Link Debugger**.
3. Press **F8** to download.
4. Reset the board.
5. Connect the USB port on PA11/PA12 to the computer.

## Test plan

| # | Test | Expected result |
|---|---|---|
| 1 | Connect USB | A HID mouse appears (Windows: Device Manager; Linux: `lsusb` shows `0483:5710`) |
| 2 | Keep the board level and still | Cursor does not move |
| 3 | Tilt around each axis | Cursor moves; larger tilt gives faster movement |
| 4 | Press the PC8 button | Left click, released when the button is released |
| 5 | Press the PC9 button | Right click, released when the button is released |
| 6 | Hold left click and tilt | Drag operation works |
| 7 | Unplug and reconnect USB | Device enumerates again |
| 8 | Start with the sensor disconnected | USB still enumerates; buttons still work |

## Troubleshooting

| Symptom | Check |
|---|---|
| No USB device | 8 MHz crystal, PA11/PA12 wiring, USB data cable |
| Buttons work but cursor does not move | Sensor power, CS high, SDO low, SCL/SDA wiring, pull-ups |
| Cursor drifts when level | Sensor mounting and calibration offsets |
| Cursor direction is wrong | Sensor mounting orientation |
| ST-Link cannot connect | SWD wiring, common ground, board power |

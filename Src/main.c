/**
 * @file    main.c
 * @brief   ADXL345 tilt-controlled USB HID mouse (STM32F401RBT6).
 *
 * Sequence: 84 MHz / 48 MHz clocks -> 1 MHz timebase -> GPIO -> USB device
 * -> I2C1 + ADXL345. The main loop polls the USB core continuously and
 * every 10 ms samples the sensor and buttons and sends one HID report when
 * the cursor moves or a button changes.
 */
#include "main.h"
#include "clock.h"
#include "gpio.h"
#include "i2c1.h"
#include "adxl345.h"
#include "mouse.h"
#include "usb_device.h"
#include "usb_hid_mouse.h"

/* Unrecoverable start-up failure (no clock / USB core): there is no LED or
 * display on this board, so the device simply stays off the bus. */
static void app_halt(void)
{
    for (;;)
    {
    }
}

int main(void)
{
    uint32_t          t_last = 0U;           /* Time of the last 10 ms tick */
    uint32_t          sensor_ok;
    uint8_t           buttons;
    uint8_t           last_sent_buttons = 0U;
    Adxl345_Raw       raw;
    Adxl345_Accel     accel;
    Mouse_Motion      motion;
    UsbHidMouseReport report;

    if (Clock_Init() != 0U)
    {
        app_halt();
    }
    Clock_TimebaseInit();
    Gpio_Init();

    if (UsbDevice_Init() != 0U)
    {
        app_halt();
    }

    I2c1_Init();
    Mouse_Init();

    /* Keep the USB device serviced during the (slow) I2C register reads */
    Adxl345_SetIdleHook(UsbDevice_Task);
    sensor_ok = (Adxl345_Init() == ADXL345_OK) ? 1U : 0U;

    report.wheel = 0;                        /* No wheel hardware */

    for (;;)
    {
        UsbDevice_Task();

        if (UsbDevice_IsConfigured() == 0U)
        {
            last_sent_buttons = 0U;          /* Host starts with all released */
            continue;
        }

        if ((Clock_GetUs() - t_last) >= MOUSE_REPORT_PERIOD_US)
        {
            t_last = Clock_GetUs();

            buttons = Mouse_DebounceButtons(Gpio_ReadButtons());
            motion.dx = 0;
            motion.dy = 0;

            if (sensor_ok == 0U)
            {
                /* Sensor missing or bus error: retry the probe each tick */
                sensor_ok = (Adxl345_Init() == ADXL345_OK) ? 1U : 0U;
            }
            else if (Adxl345_ReadRaw(&raw) == ADXL345_OK)
            {
                Adxl345_Convert(&raw, &accel);
                Mouse_Process(&accel, &motion);
            }
            else
            {
                sensor_ok = 0U;
            }

            /* Report on movement, and on any button change that has not yet
             * been delivered (a busy endpoint makes the send fail; the
             * change is retried on the next tick). */
            if ((motion.dx != 0) || (motion.dy != 0) || (buttons != last_sent_buttons))
            {
                report.buttons = buttons;
                report.x = motion.dx;
                report.y = motion.dy;

                if (UsbHidMouse_SendReport(&report) != 0U)
                {
                    last_sent_buttons = buttons;
                }
            }
        }
    }
}

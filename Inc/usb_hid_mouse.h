#ifndef USB_HID_MOUSE_H
#define USB_HID_MOUSE_H

#include <stdint.h>
#include "usb_device.h"

/* Button bits in byte 0 of the report */
#define HID_MOUSE_BUTTON_LEFT      0x01U
#define HID_MOUSE_BUTTON_RIGHT     0x02U
#define HID_MOUSE_BUTTON_MIDDLE    0x04U

/**
 * HID mouse input report (4 bytes, matches usb_hid_report_desc):
 *   byte 0 buttons, byte 1 X, byte 2 Y, byte 3 wheel.
 */
typedef struct
{
    uint8_t buttons;
    int8_t  x;
    int8_t  y;
    int8_t  wheel;
} UsbHidMouseReport;

/** @brief Activates interrupt IN endpoint 1 (after SET_CONFIGURATION). */
void UsbHidMouse_EndpointConfig(void);

/** @brief Safely disables endpoint 1 (bus reset or configuration 0). */
void UsbHidMouse_EndpointStop(void);

/**
 * @brief Handles a HID class request (GET/SET_IDLE, GET/SET_PROTOCOL).
 * @param setup Decoded SETUP packet.
 * @param data  Set to the data to return (NULL = status stage only).
 * @param len   Set to the number of bytes in *data.
 * @retval 1 if the request is supported, 0 if it must be STALLed.
 */
uint32_t UsbHidMouse_HandleClassRequest(const UsbSetupPacket *setup,
                                        const uint8_t **data,
                                        uint32_t *len);

/**
 * @brief Queues one mouse report on EP1 IN.
 * @param report Report to send (must not be NULL).
 * @retval 1 if the report was queued; 0 if the device is not configured,
 *         the previous report is still pending or the FIFO has no space
 *         (the report is dropped; the caller may retry later).
 */
uint32_t UsbHidMouse_SendReport(const UsbHidMouseReport *report);

#endif /* USB_HID_MOUSE_H */

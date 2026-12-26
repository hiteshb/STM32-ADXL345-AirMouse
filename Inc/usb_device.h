#ifndef USB_DEVICE_H
#define USB_DEVICE_H

#include <stdint.h>

/** Decoded 8-byte SETUP packet. */
typedef struct
{
    uint8_t  bmRequestType;
    uint8_t  bRequest;
    uint16_t wValue;
    uint16_t wIndex;
    uint16_t wLength;
} UsbSetupPacket;

/** Device state, updated by the enumeration code. */
typedef enum
{
    USB_STATE_WAIT       = 0,   /* No host reset seen yet */
    USB_STATE_RESET      = 1,
    USB_STATE_ENUM_DONE  = 2,   /* Speed negotiation finished */
    USB_STATE_ADDRESSED  = 3,   /* SET_ADDRESS received */
    USB_STATE_CONFIGURED = 4    /* SET_CONFIGURATION(1) received */
} UsbDeviceState;

/**
 * @brief Brings up the USB OTG FS core as a full-speed device and connects
 *        to the host (D+ pull-up enabled).
 * @note  Clock_Init() (48 MHz USB clock) and Gpio_Init() (PA11/PA12 AF10)
 *        must have run. The driver is polled: no NVIC interrupt is enabled.
 * @retval 0 on success, nonzero if the core did not leave reset in time.
 */
uint32_t UsbDevice_Init(void);

/**
 * @brief Services the USB core: bus reset, enumeration done, RX FIFO
 *        (SETUP/OUT data) and EP0 IN status flags. Call at least every
 *        few milliseconds; it never blocks for long.
 */
void UsbDevice_Task(void);

/** @retval 1 if the host has selected configuration 1, else 0. */
uint32_t UsbDevice_IsConfigured(void);

/** @retval Current enumeration state. */
UsbDeviceState UsbDevice_GetState(void);

#endif /* USB_DEVICE_H */

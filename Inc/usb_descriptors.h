#ifndef USB_DESCRIPTORS_H
#define USB_DESCRIPTORS_H

#include <stdint.h>

#define USB_DEVICE_DESC_SIZE        18U
#define USB_CONFIG_DESC_SIZE        34U   /* config + interface + HID + EP */
#define USB_HID_REPORT_DESC_SIZE    52U

/** Offset of the 9-byte HID class descriptor inside the configuration. */
#define USB_CONFIG_HID_DESC_OFFSET  18U
#define USB_HID_DESC_SIZE           9U

/** Maximum EP0 packet size (full speed). */
#define USB_EP0_MAX_PACKET          64U

/** Interrupt IN endpoint 1 packet size (= HID report size). */
#define USB_HID_EP_MAX_PACKET       4U

/* Descriptor type codes used in GET_DESCRIPTOR wValue (high byte) */
#define USB_DESC_TYPE_DEVICE        0x01U
#define USB_DESC_TYPE_CONFIG        0x02U
#define USB_DESC_TYPE_HID           0x21U
#define USB_DESC_TYPE_HID_REPORT    0x22U

extern const uint8_t usb_device_desc[];
extern const uint8_t usb_config_desc[];
extern const uint8_t usb_hid_report_desc[];

#endif /* USB_DESCRIPTORS_H */

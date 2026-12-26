#include "usb_descriptors.h"

/* Compile-time assertion usable in C90 (negative array size on failure). */
#define USB_STATIC_ASSERT(name, cond)  typedef char name[(cond) ? 1 : -1]

const uint8_t usb_device_desc[] =
{
    0x12,             /* bLength = 18 */
    0x01,             /* bDescriptorType = DEVICE */
    0x00, 0x02,       /* bcdUSB 2.00 */
    0x00,             /* bDeviceClass: defined per interface */
    0x00,             /* bDeviceSubClass */
    0x00,             /* bDeviceProtocol */
    0x40,             /* bMaxPacketSize0 = 64 */
    0x83, 0x04,       /* idVendor  = 0x0483 (STMicroelectronics, test value) */
    0x10, 0x57,       /* idProduct = 0x5710 (test value) */
    0x00, 0x02,       /* bcdDevice 2.00 */
    0x00,             /* iManufacturer: none */
    0x00,             /* iProduct: none */
    0x00,             /* iSerialNumber: none */
    0x01              /* bNumConfigurations */
};

const uint8_t usb_config_desc[] =
{
    /* Configuration descriptor */
    0x09, 0x02,       /* bLength, CONFIGURATION */
    0x22, 0x00,       /* wTotalLength = 34 */
    0x01,             /* bNumInterfaces */
    0x01,             /* bConfigurationValue */
    0x00,             /* iConfiguration */
    0x80,             /* bmAttributes: bus powered */
    0x32,             /* bMaxPower = 100 mA */

    /* Interface descriptor */
    0x09, 0x04,       /* bLength, INTERFACE */
    0x00,             /* bInterfaceNumber */
    0x00,             /* bAlternateSetting */
    0x01,             /* bNumEndpoints */
    0x03,             /* bInterfaceClass = HID */
    0x01,             /* bInterfaceSubClass = boot interface */
    0x02,             /* bInterfaceProtocol = mouse */
    0x00,             /* iInterface */

    /* HID descriptor (offset 18) */
    0x09, 0x21,       /* bLength, HID */
    0x11, 0x01,       /* bcdHID 1.11 */
    0x00,             /* bCountryCode */
    0x01,             /* bNumDescriptors */
    0x22,             /* bDescriptorType = REPORT */
    0x34, 0x00,       /* wDescriptorLength = 52 */

    /* Endpoint descriptor */
    0x07, 0x05,       /* bLength, ENDPOINT */
    0x81,             /* bEndpointAddress = EP1 IN */
    0x03,             /* bmAttributes = interrupt */
    0x04, 0x00,       /* wMaxPacketSize = 4 */
    0x0A              /* bInterval = 10 ms */
};

/*
 * Report layout (4 bytes, no report ID):
 *   byte 0: bit0 left, bit1 right, bit2 middle, bits 3-7 padding
 *   byte 1: X  (signed, relative, -127..127)
 *   byte 2: Y  (signed, relative, -127..127)
 *   byte 3: wheel (signed, relative, -127..127)
 */
const uint8_t usb_hid_report_desc[] =
{
    0x05, 0x01,       /* Usage Page (Generic Desktop) */
    0x09, 0x02,       /* Usage (Mouse) */
    0xA1, 0x01,       /* Collection (Application) */
    0x09, 0x01,       /*   Usage (Pointer) */
    0xA1, 0x00,       /*   Collection (Physical) */
    0x05, 0x09,       /*     Usage Page (Button) */
    0x19, 0x01,       /*     Usage Minimum (Button 1) */
    0x29, 0x03,       /*     Usage Maximum (Button 3) */
    0x15, 0x00,       /*     Logical Minimum (0) */
    0x25, 0x01,       /*     Logical Maximum (1) */
    0x95, 0x03,       /*     Report Count (3) */
    0x75, 0x01,       /*     Report Size (1) */
    0x81, 0x02,       /*     Input (Data, Variable, Absolute) */
    0x95, 0x01,       /*     Report Count (1) */
    0x75, 0x05,       /*     Report Size (5) - padding */
    0x81, 0x01,       /*     Input (Constant) */
    0x05, 0x01,       /*     Usage Page (Generic Desktop) */
    0x09, 0x30,       /*     Usage (X) */
    0x09, 0x31,       /*     Usage (Y) */
    0x09, 0x38,       /*     Usage (Wheel) */
    0x15, 0x81,       /*     Logical Minimum (-127) */
    0x25, 0x7F,       /*     Logical Maximum (127) */
    0x75, 0x08,       /*     Report Size (8) */
    0x95, 0x03,       /*     Report Count (3) */
    0x81, 0x06,       /*     Input (Data, Variable, Relative) */
    0xC0,             /*   End Collection */
    0xC0              /* End Collection */
};

/* The arrays above are sized by their initializers; fail the build if a
 * byte is ever added or removed without updating the length fields. */
USB_STATIC_ASSERT(usb_chk_device, sizeof(usb_device_desc) == USB_DEVICE_DESC_SIZE);
USB_STATIC_ASSERT(usb_chk_config, sizeof(usb_config_desc) == USB_CONFIG_DESC_SIZE);
USB_STATIC_ASSERT(usb_chk_report, sizeof(usb_hid_report_desc) == USB_HID_REPORT_DESC_SIZE);

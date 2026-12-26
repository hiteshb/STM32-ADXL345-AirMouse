#include "usb_hid_mouse.h"
#include "usb_otg_regs.h"
#include "usb_descriptors.h"

/* HID class bRequest values */
#define HID_REQ_GET_IDLE        0x02U
#define HID_REQ_GET_PROTOCOL    0x03U
#define HID_REQ_SET_IDLE        0x0AU
#define HID_REQ_SET_PROTOCOL    0x0BU

#define HID_EP1_WAIT_LOOPS      100000U

/*
 * HID class state. These are stored and reported back only: the device
 * always sends the 4-byte report (also in boot protocol, where hosts read
 * the first 3 bytes) and always reports on change, never on an idle timer.
 */
static uint32_t hid_idle_rate = 0U;
static uint32_t hid_protocol  = 1U;           /* 1 = report protocol */
static uint8_t  hid_reply[1];                 /* Static: pointer outlives the call */

void UsbHidMouse_EndpointStop(void)
{
    uint32_t t = 0U;

    if ((USBFS_DIEPCTL1 & USBFS_EPCTL_EPENA) != 0U)       /* Transfer pending */
    {
        USBFS_DIEPCTL1 |= USBFS_EPCTL_EPDIS | USBFS_EPCTL_SNAK;
        while (((USBFS_DIEPCTL1 & USBFS_EPCTL_EPENA) != 0U) && (t < HID_EP1_WAIT_LOOPS))
        {
            t++;                                          /* Wait for EPENA to drop */
        }
    }
    USBFS_DIEPINT1 = 0xFFFFFFFFU;                         /* Clear EP1 flags */
}

void UsbHidMouse_EndpointConfig(void)
{
    UsbHidMouse_EndpointStop();                           /* Start from a clean state */

    USBFS_DIEPTSIZ1 = 0U;

    USBFS_DIEPCTL1 = USB_HID_EP_MAX_PACKET |              /* MPSIZ = 4 bytes */
                     USBFS_EPCTL_USBAEP    |              /* Endpoint active */
                     USBFS_EPCTL_EPTYP_INTR |             /* Interrupt */
                     USBFS_DIEPCTL_TXFNUM(1U) |           /* TX FIFO 1 */
                     USBFS_EPCTL_SD0PID    |              /* First packet is DATA0 */
                     USBFS_EPCTL_SNAK;                    /* NAK until data is queued */

    USBFS_DAINTMSK |= USBFS_DAINT_IEP1;
}

uint32_t UsbHidMouse_HandleClassRequest(const UsbSetupPacket *setup,
                                        const uint8_t **data,
                                        uint32_t *len)
{
    uint32_t ok = 1U;

    *data = 0;
    *len  = 0U;

    switch (setup->bRequest)
    {
    case HID_REQ_SET_IDLE:
        hid_idle_rate = (uint32_t)(setup->wValue >> 8);
        break;

    case HID_REQ_SET_PROTOCOL:
        hid_protocol = (uint32_t)(setup->wValue & 1U);
        break;

    case HID_REQ_GET_IDLE:
        hid_reply[0] = (uint8_t)hid_idle_rate;
        *data = hid_reply;
        *len  = 1U;
        break;

    case HID_REQ_GET_PROTOCOL:
        hid_reply[0] = (uint8_t)hid_protocol;
        *data = hid_reply;
        *len  = 1U;
        break;

    default:
        ok = 0U;
        break;
    }
    return ok;
}

uint32_t UsbHidMouse_SendReport(const UsbHidMouseReport *report)
{
    uint32_t w;

    if (UsbDevice_IsConfigured() == 0U)
    {
        return 0U;                        /* Host has not finished enumeration */
    }
    if ((USBFS_DIEPCTL1 & USBFS_EPCTL_EPENA) != 0U)
    {
        return 0U;                        /* Previous report not yet taken */
    }
    if ((USBFS_DTXFSTS1 & USBFS_DTXFSTS_MASK) < 1U)
    {
        return 0U;                        /* No FIFO space */
    }

    USBFS_DIEPINT1 = USBFS_DIEPINT_XFRC;  /* Clear old transfer-complete flag */

    /* Pack bytes little endian: byte0 = buttons, 1 = X, 2 = Y, 3 = wheel.
     * Signed values are converted to their two's-complement byte first. */
    w = ((uint32_t)report->buttons & 0x07U) |
        ((uint32_t)(uint8_t)report->x << 8)  |
        ((uint32_t)(uint8_t)report->y << 16) |
        ((uint32_t)(uint8_t)report->wheel << 24);

    USBFS_DIEPTSIZ1 = USBFS_DIEPTSIZ_PKTCNT(1U) | USB_HID_EP_MAX_PACKET;
    USBFS_DIEPCTL1 |= USBFS_EPCTL_EPENA | USBFS_EPCTL_CNAK;
    USBFS_FIFO1 = w;                      /* Data goes to TX FIFO 1 */
    return 1U;
}

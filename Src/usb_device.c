#include "stm32f4xx.h"
#include "usb_device.h"
#include "usb_otg_regs.h"
#include "usb_descriptors.h"
#include "usb_hid_mouse.h"
#include "clock.h"

/* RCC bits for the OTG FS core */
#define APP_AHB2ENR_OTGFS_BIT     (1U << 7)
#define APP_AHB2RSTR_OTGFS_BIT   (1U << 7)

/* Bounded wait for core/FIFO handshakes (never spin forever) */
#define USB_WAIT_LOOPS          100000U

/* USB turnaround time for an AHB clock of 84 MHz (preserved) */
#define USB_TRDT_84MHZ          6U

/* bmRequestType fields */
#define USB_REQ_TYPE_MASK       0x60U
#define USB_REQ_TYPE_STANDARD   0x00U
#define USB_REQ_TYPE_CLASS      0x20U
#define USB_REQ_DEVICE_TO_HOST_DEVICE     0x80U   /* standard IN, device */
#define USB_REQ_DEVICE_TO_HOST_INTERFACE  0x81U   /* standard IN, interface */

/* Standard bRequest values */
#define USB_REQ_GET_STATUS      0U
#define USB_REQ_CLEAR_FEATURE   1U
#define USB_REQ_SET_FEATURE     3U
#define USB_REQ_SET_ADDRESS     5U
#define USB_REQ_GET_DESCRIPTOR  6U
#define USB_REQ_GET_CONFIG      8U
#define USB_REQ_SET_CONFIG      9U
#define USB_REQ_GET_INTERFACE   10U
#define USB_REQ_SET_INTERFACE   11U

/*
 * Shared state. The driver is polled from the main loop only (no USB
 * interrupt is enabled), so none of this needs to be volatile or atomic.
 */
static uint32_t       usb_setup_words[2];   /* Raw 8-byte SETUP packet */
static uint32_t       usb_setup_pending = 0U;
static UsbDeviceState usb_state = USB_STATE_WAIT;
static uint32_t       usb_configured = 0U;
static uint32_t       usb_config_value = 0U;

/* Waits (bounded) until (*reg & mask) != 0. Returns 0 on success. */
static uint32_t usb_wait_set(volatile uint32_t *reg, uint32_t mask)
{
    uint32_t n = USB_WAIT_LOOPS;

    while ((*reg & mask) == 0U)
    {
        if (n == 0U)
        {
            return 1U;
        }
        n--;
    }
    return 0U;
}

/* Waits (bounded) until (*reg & mask) == 0. Returns 0 on success. */
static uint32_t usb_wait_clear(volatile uint32_t *reg, uint32_t mask)
{
    uint32_t n = USB_WAIT_LOOPS;

    while ((*reg & mask) != 0U)
    {
        if (n == 0U)
        {
            return 1U;
        }
        n--;
    }
    return 0U;
}

/* ------------------------------------------------------------------ */
/* Endpoint 0                                                         */
/* ------------------------------------------------------------------ */

/* Arms EP0 OUT to receive the next SETUP (up to 3 back-to-back) or OUT packet. */
static void usb_ep0_out_rearm(void)
{
    USBFS_DOEPINT0 = 0xFFFFFFFFU;                 /* Write 1 to clear all flags */

    USBFS_DOEPTSIZ0 = USBFS_DOEPTSIZ0_STUPCNT(3U) |  /* Up to 3 SETUP packets */
                      USBFS_DOEPTSIZ0_PKTCNT(1U)  |  /* 1 OUT packet */
                      24U;                           /* 3 x 8 bytes */

    USBFS_DOEPCTL0 |= USBFS_EPCTL_EPENA | USBFS_EPCTL_CNAK;
}

/*
 * Sends up to one 64-byte packet on EP0 IN. The data is copied into the TX
 * FIFO before returning, so the source buffer may live on the caller's
 * stack. Longer data is truncated to one packet; all descriptors in this
 * device fit (largest is 52 bytes).
 * If the FIFO never frees up, the function gives up and leaves EP0 armed;
 * the host will time out and re-issue the request after a bus reset.
 */
static void usb_ep0_send(const uint8_t *data, uint32_t len)
{
    uint32_t i;
    uint32_t n;
    uint32_t words;
    uint32_t w;
    uint32_t timeout;

    if (len > USB_EP0_MAX_PACKET)
    {
        len = USB_EP0_MAX_PACKET;
    }
    words = (len + 3U) / 4U;

    USBFS_DIEPINT0  = USBFS_DIEPINT_XFRC;                  /* Clear old flag */
    USBFS_DIEPTSIZ0 = USBFS_DIEPTSIZ_PKTCNT(1U) | len;     /* 1 packet, len bytes */
    USBFS_DIEPCTL0 |= USBFS_EPCTL_EPENA | USBFS_EPCTL_CNAK;

    for (i = 0U; i < words; i++)
    {
        w = 0U;
        for (n = 0U; n < 4U; n++)
        {
            if (((i * 4U) + n) < len)
            {
                w |= (uint32_t)data[(i * 4U) + n] << (n * 8U);   /* Little endian */
            }
        }

        timeout = 0U;
        while ((USBFS_DTXFSTS0 & USBFS_DTXFSTS_MASK) == 0U)
        {
            timeout++;
            if (timeout > USB_WAIT_LOOPS)
            {
                return;
            }
        }
        USBFS_FIFO0 = w;
    }
}

/* Decodes the 8-byte SETUP packet (USB is little endian, as is Cortex-M4). */
static void usb_decode_setup(UsbSetupPacket *s)
{
    s->bmRequestType = (uint8_t)(usb_setup_words[0] & 0xFFU);
    s->bRequest      = (uint8_t)((usb_setup_words[0] >> 8) & 0xFFU);
    s->wValue        = (uint16_t)(usb_setup_words[0] >> 16);
    s->wIndex        = (uint16_t)(usb_setup_words[1] & 0xFFFFU);
    s->wLength       = (uint16_t)(usb_setup_words[1] >> 16);
}

/* Answers the pending SETUP request: data stage, status stage or STALL. */
static void usb_handle_setup(void)
{
    UsbSetupPacket setup;
    uint8_t        tmp[2] = {0U, 0U};   /* Small reply buffer */
    const uint8_t *p   = 0;             /* Data to send (NULL = status only) */
    uint32_t       len = 0U;
    uint32_t       ok  = 0U;            /* 1 = request supported */
    uint32_t       desc_type;

    usb_decode_setup(&setup);
    desc_type = (uint32_t)(setup.wValue >> 8);

    if ((setup.bmRequestType & USB_REQ_TYPE_MASK) == USB_REQ_TYPE_STANDARD)
    {
        switch (setup.bRequest)
        {
        case USB_REQ_GET_DESCRIPTOR:
            if (setup.bmRequestType == USB_REQ_DEVICE_TO_HOST_DEVICE)
            {
                if (desc_type == USB_DESC_TYPE_DEVICE)
                {
                    p = usb_device_desc;  len = USB_DEVICE_DESC_SIZE;  ok = 1U;
                }
                else if (desc_type == USB_DESC_TYPE_CONFIG)
                {
                    p = usb_config_desc;  len = USB_CONFIG_DESC_SIZE;  ok = 1U;
                }
                else
                {
                    /* String / device-qualifier etc.: STALL (full-speed only,
                     * no strings) */
                }
            }
            else if (setup.bmRequestType == USB_REQ_DEVICE_TO_HOST_INTERFACE)
            {
                if (desc_type == USB_DESC_TYPE_HID_REPORT)
                {
                    p = usb_hid_report_desc;  len = USB_HID_REPORT_DESC_SIZE;  ok = 1U;
                }
                else if (desc_type == USB_DESC_TYPE_HID)
                {
                    p = &usb_config_desc[USB_CONFIG_HID_DESC_OFFSET];
                    len = USB_HID_DESC_SIZE;  ok = 1U;
                }
                else
                {
                    /* Physical descriptors are not supported */
                }
            }
            else
            {
                /* Other recipients: not supported */
            }
            break;

        case USB_REQ_SET_ADDRESS:
            /* The new address takes effect after the status stage; the core
             * handles that, so it can be written right away. */
            USBFS_DCFG = (USBFS_DCFG & ~USBFS_DCFG_DAD_MASK) |
                         (((uint32_t)setup.wValue & 0x7FU) << USBFS_DCFG_DAD_POS);
            if (setup.wValue != 0U)
            {
                usb_state = USB_STATE_ADDRESSED;
            }
            ok = 1U;
            break;

        case USB_REQ_SET_CONFIG:
            usb_config_value = (uint32_t)setup.wValue & 0xFFU;
            if (usb_config_value == 1U)
            {
                UsbHidMouse_EndpointConfig();     /* Enable the mouse endpoint */
                usb_configured = 1U;
                usb_state = USB_STATE_CONFIGURED;
                ok = 1U;
            }
            else if (usb_config_value == 0U)
            {
                UsbHidMouse_EndpointStop();       /* Back to addressed state */
                usb_configured = 0U;
                ok = 1U;
            }
            else
            {
                /* Only configuration 1 exists: STALL anything else */
            }
            break;

        case USB_REQ_GET_CONFIG:
            tmp[0] = (uint8_t)usb_config_value;
            p = tmp;  len = 1U;  ok = 1U;
            break;

        case USB_REQ_GET_STATUS:
            p = tmp;  len = 2U;  ok = 1U;         /* Bus powered, no remote wakeup */
            break;

        case USB_REQ_GET_INTERFACE:
            p = tmp;  len = 1U;  ok = 1U;         /* Alternate setting 0 */
            break;

        case USB_REQ_CLEAR_FEATURE:
        case USB_REQ_SET_FEATURE:
        case USB_REQ_SET_INTERFACE:
            ok = 1U;                              /* Accepted, nothing to do */
            break;

        default:
            break;
        }
    }
    else if ((setup.bmRequestType & USB_REQ_TYPE_MASK) == USB_REQ_TYPE_CLASS)
    {
        ok = UsbHidMouse_HandleClassRequest(&setup, &p, &len);
    }
    else
    {
        /* Vendor requests: not supported */
    }

    if (ok == 0U)
    {
        USBFS_DIEPCTL0 |= USBFS_EPCTL_STALL;      /* "Request not supported" */
    }
    else if (p != 0)
    {
        if (len > (uint32_t)setup.wLength)
        {
            len = (uint32_t)setup.wLength;        /* Never exceed what host asked */
        }
        usb_ep0_send(p, len);
    }
    else
    {
        usb_ep0_send(0, 0U);                      /* Zero-length status packet */
    }
}

/* Pops one entry from the RX FIFO and acts on it. */
static void usb_rx_handler(void)
{
    uint32_t status;
    uint32_t byte_count;
    uint32_t pkt_status;
    uint32_t words;
    volatile uint32_t dummy;

    status     = USBFS_GRXSTSP;       /* Reading pops the status entry */
    byte_count = (status >> USBFS_GRXSTSP_BCNT_POS) & USBFS_GRXSTSP_BCNT_MASK;
    pkt_status = (status >> USBFS_GRXSTSP_PKTSTS_POS) & USBFS_GRXSTSP_PKTSTS_MASK;

    if (pkt_status == USBFS_PKTSTS_SETUP_DATA)
    {
        if (byte_count == 8U)
        {
            usb_setup_words[0] = USBFS_FIFO0;
            usb_setup_words[1] = USBFS_FIFO0;
            usb_setup_pending  = 1U;          /* Answered when SETUP-done arrives */
        }
        else
        {
            words = (byte_count + 3U) / 4U;   /* Malformed: drain and ignore */
            while (words != 0U)
            {
                dummy = USBFS_FIFO0;
                words--;
            }
        }
    }
    else if (pkt_status == USBFS_PKTSTS_SETUP_DONE)
    {
        usb_ep0_out_rearm();

        if (usb_setup_pending != 0U)
        {
            usb_setup_pending = 0U;
            usb_handle_setup();
        }
    }
    else if (pkt_status == USBFS_PKTSTS_OUT_DATA)
    {
        words = (byte_count + 3U) / 4U;       /* No OUT data is used: drain */
        while (words != 0U)
        {
            dummy = USBFS_FIFO0;
            words--;
        }
    }
    else if (pkt_status == USBFS_PKTSTS_OUT_DONE)
    {
        usb_ep0_out_rearm();
    }
    else
    {
        /* Global OUT NAK status: nothing to do */
    }
    (void)dummy;
}

/* ------------------------------------------------------------------ */
/* Bus events                                                         */
/* ------------------------------------------------------------------ */

static void usb_flush_fifos(void)
{
    /* Flush all TX FIFOs (TXFNUM = 0x10), then the RX FIFO */
    USBFS_GRSTCTL = USBFS_GRSTCTL_TXFFLSH | USBFS_GRSTCTL_TXFNUM_ALL;
    (void)usb_wait_clear(&USBFS_GRSTCTL, USBFS_GRSTCTL_TXFFLSH);

    USBFS_GRSTCTL = USBFS_GRSTCTL_RXFFLSH;
    (void)usb_wait_clear(&USBFS_GRSTCTL, USBFS_GRSTCTL_RXFFLSH);
}

static void usb_reset_handler(void)
{
    USBFS_GINTSTS = USBFS_GINT_USBRST;                    /* Write 1 to clear */

    usb_configured    = 0U;       /* Not usable until SET_CONFIGURATION */
    usb_config_value  = 0U;
    usb_setup_pending = 0U;

    UsbHidMouse_EndpointStop();
    usb_flush_fifos();

    USBFS_DCFG &= ~USBFS_DCFG_DAD_MASK;                   /* Address 0 after reset */

    USBFS_DIEPMSK  = USBFS_DIEPMSK_XFRCM;
    USBFS_DOEPMSK  = USBFS_DOEPMSK_XFRCM | USBFS_DOEPMSK_STUPM;
    USBFS_DAINTMSK = USBFS_DAINT_IEP0 | USBFS_DAINT_IEP1 | USBFS_DAINT_OEP0;

    usb_ep0_out_rearm();
    usb_state = USB_STATE_RESET;
}

static void usb_enumeration_handler(void)
{
    USBFS_GINTSTS = USBFS_GINT_ENUMDNE;                   /* Write 1 to clear */

    USBFS_DIEPCTL0 &= ~USBFS_DIEPCTL0_MPSIZ_MASK;         /* MPSIZ = 0: 64 bytes */
    USBFS_DCTL |= USBFS_DCTL_CGINAK;                      /* Clear global IN NAK */

    usb_state = USB_STATE_ENUM_DONE;
}

void UsbDevice_Task(void)
{
    uint32_t g = USBFS_GINTSTS;           /* Snapshot of pending events */

    if ((g & USBFS_GINT_USBRST) != 0U)
    {
        usb_reset_handler();
    }
    if ((g & USBFS_GINT_ENUMDNE) != 0U)
    {
        usb_enumeration_handler();
    }

    while ((USBFS_GINTSTS & USBFS_GINT_RXFLVL) != 0U)
    {
        usb_rx_handler();
    }

    if ((g & (USBFS_GINT_ESUSP | USBFS_GINT_USBSUSP)) != 0U)
    {
        /* Suspend is only acknowledged: the device keeps running (bus
         * powered, no low-power or remote-wakeup support) */
        USBFS_GINTSTS = USBFS_GINT_ESUSP | USBFS_GINT_USBSUSP;
    }

    if ((USBFS_DIEPINT0 & USBFS_DIEPINT_XFRC) != 0U)
    {
        USBFS_DIEPINT0 = USBFS_DIEPINT_XFRC;              /* Host took EP0 data */
    }
    if ((USBFS_DIEPINT0 & USBFS_DIEPINT_TOC) != 0U)
    {
        USBFS_DIEPINT0 = USBFS_DIEPINT_TOC;               /* Host did not answer */
    }
}

/* ------------------------------------------------------------------ */
/* Initialization                                                     */
/* ------------------------------------------------------------------ */

uint32_t UsbDevice_Init(void)
{
    volatile uint32_t dummy;

    /* Clock the core and pulse its reset */
    RCC->AHB2ENR |= APP_AHB2ENR_OTGFS_BIT;
    dummy = RCC->AHB2ENR;                 /* Clock-enable latency */
    (void)dummy;
    RCC->AHB2RSTR |= APP_AHB2RSTR_OTGFS_BIT;
    RCC->AHB2RSTR &= ~APP_AHB2RSTR_OTGFS_BIT;
    Clock_DelayMs(1U);

    /* The PHY must be selected BEFORE the core soft reset */
    USBFS_GUSBCFG |= USBFS_GUSBCFG_PHYSEL;
    if (usb_wait_set(&USBFS_GRSTCTL, USBFS_GRSTCTL_AHBIDL) != 0U)
    {
        return 1U;                        /* AHB master never became idle */
    }
    USBFS_GRSTCTL |= USBFS_GRSTCTL_CSRST;
    if (usb_wait_clear(&USBFS_GRSTCTL, USBFS_GRSTCTL_CSRST) != 0U)
    {
        return 2U;                        /* Core reset never completed */
    }
    Clock_DelayMs(1U);                    /* Let the core settle (3 PHY clocks) */

    /* Power the internal PHY after the core reset; no VBUS sensing on PA9 */
    USBFS_GUSBCFG |= USBFS_GUSBCFG_PHYSEL;
    USBFS_GCCFG = USBFS_GCCFG_PWRDWN | USBFS_GCCFG_NOVBUSSENS;

    /* Force device mode (no OTG ID pin used) and set the turnaround time */
    USBFS_GUSBCFG &= ~USBFS_GUSBCFG_FHMOD;
    USBFS_GUSBCFG |= USBFS_GUSBCFG_FDMOD;
    USBFS_GUSBCFG &= ~USBFS_GUSBCFG_TRDT_MASK;
    USBFS_GUSBCFG |= USBFS_GUSBCFG_TRDT(USB_TRDT_84MHZ);
    Clock_DelayMs(50U);                   /* Mode switch needs > 25 ms */

    USBFS_DCFG &= ~USBFS_DCFG_DSPD_MASK;
    USBFS_DCFG |= USBFS_DCFG_DSPD_FS;

    /* FIFO RAM split: see usb_otg_regs.h. Must precede the FIFO flush. */
    USBFS_GRXFSIZ  = USBFS_RX_FIFO_WORDS;
    USBFS_DIEPTXF0 = (USBFS_TX0_FIFO_WORDS << 16) | USBFS_TX0_FIFO_START;
    USBFS_DIEPTXF1 = (USBFS_TX1_FIFO_WORDS << 16) | USBFS_TX1_FIFO_START;
    usb_flush_fifos();

    /* Only reset and enumeration-done are enabled in GINTMSK; everything
     * else (RX FIFO level, suspend, EP flags) is polled via GINTSTS/DIEPINT. */
    USBFS_GINTSTS = 0xFFFFFFFFU;
    USBFS_GINTMSK = USBFS_GINT_USBRST | USBFS_GINT_ENUMDNE;

    USBFS_DCTL &= ~USBFS_DCTL_SDIS;       /* Connect: D+ pull-up on */
    return 0U;
}

uint32_t UsbDevice_IsConfigured(void)
{
    return usb_configured;
}

UsbDeviceState UsbDevice_GetState(void)
{
    return usb_state;
}

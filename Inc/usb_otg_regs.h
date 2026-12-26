#ifndef USB_OTG_REGS_H
#define USB_OTG_REGS_H

/*
 * Register and bit definitions for the STM32F401 USB OTG FS core
 * (device mode only). Only registers that the firmware uses are listed.
 * Names use the USBFS_ prefix to avoid clashing with the CMSIS USB_OTG_*
 * macros. Addresses are the same as in the original firmware.
 */

#include <stdint.h>

#define USBFS_BASE_ADDR     0x50000000UL
#define USBFS_REG(offset)   (*(volatile uint32_t *)(USBFS_BASE_ADDR + (offset)))

/* Core global registers */
#define USBFS_GUSBCFG       USBFS_REG(0x00CUL)
#define USBFS_GRSTCTL       USBFS_REG(0x010UL)
#define USBFS_GINTSTS       USBFS_REG(0x014UL)
#define USBFS_GINTMSK       USBFS_REG(0x018UL)
#define USBFS_GRXSTSP       USBFS_REG(0x020UL)   /* RX status pop */
#define USBFS_GRXFSIZ       USBFS_REG(0x024UL)
#define USBFS_DIEPTXF0      USBFS_REG(0x028UL)
#define USBFS_GCCFG         USBFS_REG(0x038UL)
#define USBFS_DIEPTXF1      USBFS_REG(0x104UL)

/* Device registers */
#define USBFS_DCFG          USBFS_REG(0x800UL)
#define USBFS_DCTL          USBFS_REG(0x804UL)
#define USBFS_DIEPMSK       USBFS_REG(0x810UL)
#define USBFS_DOEPMSK       USBFS_REG(0x814UL)
#define USBFS_DAINTMSK      USBFS_REG(0x81CUL)

/* Endpoint 0 IN / OUT */
#define USBFS_DIEPCTL0      USBFS_REG(0x900UL)
#define USBFS_DIEPINT0      USBFS_REG(0x908UL)
#define USBFS_DIEPTSIZ0     USBFS_REG(0x910UL)
#define USBFS_DTXFSTS0      USBFS_REG(0x918UL)
#define USBFS_DOEPCTL0      USBFS_REG(0xB00UL)
#define USBFS_DOEPINT0      USBFS_REG(0xB08UL)
#define USBFS_DOEPTSIZ0     USBFS_REG(0xB10UL)

/* Endpoint 1 IN (mouse reports) */
#define USBFS_DIEPCTL1      USBFS_REG(0x920UL)
#define USBFS_DIEPINT1      USBFS_REG(0x928UL)
#define USBFS_DIEPTSIZ1     USBFS_REG(0x930UL)
#define USBFS_DTXFSTS1      USBFS_REG(0x938UL)

/* FIFO data windows: FIFO n at 0x1000 * (n + 1). Reading any window pops RX. */
#define USBFS_FIFO0         USBFS_REG(0x1000UL)
#define USBFS_FIFO1         USBFS_REG(0x2000UL)

/* GUSBCFG */
#define USBFS_GUSBCFG_PHYSEL    (1U << 6)    /* Internal full-speed PHY */
#define USBFS_GUSBCFG_TRDT_MASK (0xFU << 10) /* USB turnaround time */
#define USBFS_GUSBCFG_TRDT(n)   ((uint32_t)(n) << 10)
#define USBFS_GUSBCFG_FHMOD     (1U << 29)   /* Force host mode */
#define USBFS_GUSBCFG_FDMOD     (1U << 30)   /* Force device mode */

/* GRSTCTL */
#define USBFS_GRSTCTL_CSRST     (1U << 0)    /* Core soft reset */
#define USBFS_GRSTCTL_RXFFLSH   (1U << 4)
#define USBFS_GRSTCTL_TXFFLSH   (1U << 5)
#define USBFS_GRSTCTL_TXFNUM_ALL (0x10U << 6)
#define USBFS_GRSTCTL_AHBIDL    (1U << 31)   /* AHB master idle */

/* GINTSTS / GINTMSK */
#define USBFS_GINT_RXFLVL       (1U << 4)
#define USBFS_GINT_ESUSP        (1U << 10)   /* Early suspend */
#define USBFS_GINT_USBSUSP      (1U << 11)
#define USBFS_GINT_USBRST       (1U << 12)
#define USBFS_GINT_ENUMDNE      (1U << 13)

/* GRXSTSP fields */
#define USBFS_GRXSTSP_BCNT_POS      4U
#define USBFS_GRXSTSP_BCNT_MASK     0x7FFU
#define USBFS_GRXSTSP_PKTSTS_POS    17U
#define USBFS_GRXSTSP_PKTSTS_MASK   0xFU
#define USBFS_PKTSTS_OUT_DATA       2U
#define USBFS_PKTSTS_OUT_DONE       3U
#define USBFS_PKTSTS_SETUP_DONE     4U
#define USBFS_PKTSTS_SETUP_DATA     6U

/* GCCFG */
#define USBFS_GCCFG_PWRDWN      (1U << 16)   /* 1 = PHY powered on */
#define USBFS_GCCFG_NOVBUSSENS  (1U << 21)   /* VBUS sensing disabled */

/* DCFG / DCTL */
#define USBFS_DCFG_DSPD_MASK    3U
#define USBFS_DCFG_DSPD_FS      3U           /* Full speed, internal PHY */
#define USBFS_DCFG_DAD_POS      4U
#define USBFS_DCFG_DAD_MASK     (0x7FU << 4)
#define USBFS_DCTL_SDIS         (1U << 1)    /* Soft disconnect */
#define USBFS_DCTL_CGINAK       (1U << 8)    /* Clear global IN NAK */

/* DIEPCTLx / DOEPCTLx */
#define USBFS_EPCTL_EPENA       (1U << 31)
#define USBFS_EPCTL_EPDIS       (1U << 30)
#define USBFS_EPCTL_SD0PID      (1U << 28)   /* Next packet uses DATA0 */
#define USBFS_EPCTL_SNAK        (1U << 27)
#define USBFS_EPCTL_CNAK        (1U << 26)
#define USBFS_DIEPCTL_TXFNUM(n) ((uint32_t)(n) << 22)
#define USBFS_EPCTL_STALL       (1U << 21)
#define USBFS_EPCTL_EPTYP_INTR  (3U << 18)
#define USBFS_EPCTL_USBAEP      (1U << 15)   /* Endpoint active */
#define USBFS_DIEPCTL0_MPSIZ_MASK 3U         /* 0 = 64 bytes */

/* DIEPINTx / DOEPINTx */
#define USBFS_DIEPINT_XFRC      (1U << 0)    /* Transfer complete */
#define USBFS_DIEPINT_TOC       (1U << 3)    /* Timeout condition */

/* DIEPTSIZx / DOEPTSIZ0 */
#define USBFS_DIEPTSIZ_PKTCNT(n)  ((uint32_t)(n) << 19)
#define USBFS_DOEPTSIZ0_STUPCNT(n) ((uint32_t)(n) << 29)
#define USBFS_DOEPTSIZ0_PKTCNT(n)  ((uint32_t)(n) << 19)

/* DIEPMSK / DOEPMSK / DAINTMSK */
#define USBFS_DIEPMSK_XFRCM     (1U << 0)
#define USBFS_DOEPMSK_XFRCM     (1U << 0)
#define USBFS_DOEPMSK_STUPM     (1U << 3)    /* SETUP phase done */
#define USBFS_DAINT_IEP0        (1U << 0)
#define USBFS_DAINT_IEP1        (1U << 1)
#define USBFS_DAINT_OEP0        (1U << 16)

#define USBFS_DTXFSTS_MASK      0xFFFFU      /* Free space, in 32-bit words */

/*
 * FIFO RAM layout (words, total 256 of the 320 available):
 *   RX FIFO   : 0..127   (128 words)
 *   EP0 TX    : 128..191 (64 words)
 *   EP1 TX    : 192..255 (64 words) - mouse
 */
#define USBFS_RX_FIFO_WORDS     128U
#define USBFS_TX0_FIFO_START    128U
#define USBFS_TX0_FIFO_WORDS    64U
#define USBFS_TX1_FIFO_START    192U
#define USBFS_TX1_FIFO_WORDS    64U

#endif /* USB_OTG_REGS_H */

#include "i2c1.h"
#include "stm32f4xx.h"

#define RCC_APB1ENR_I2C1EN_BIT  (1U << 21)

/* I2C_CR1 */
#define I2C1_CR1_PE             (1U << 0)
#define I2C1_CR1_START          (1U << 8)
#define I2C1_CR1_STOP           (1U << 9)
#define I2C1_CR1_ACK            (1U << 10)
#define I2C1_CR1_SWRST          (1U << 15)

/* I2C_SR1 */
#define I2C1_SR1_SB             (1U << 0)
#define I2C1_SR1_ADDR           (1U << 1)
#define I2C1_SR1_BTF            (1U << 2)
#define I2C1_SR1_RXNE           (1U << 6)
#define I2C1_SR1_TXE            (1U << 7)
#define I2C1_SR1_BERR           (1U << 8)
#define I2C1_SR1_ARLO           (1U << 9)
#define I2C1_SR1_AF             (1U << 10)
#define I2C1_SR1_OVR            (1U << 11)
#define I2C1_SR1_ERR_FLAGS      (I2C1_SR1_BERR | I2C1_SR1_ARLO | I2C1_SR1_AF | I2C1_SR1_OVR)

/* I2C_SR2 */
#define I2C1_SR2_BUSY           (1U << 1)

/*
 * Timing values preserved from the original firmware (see i2c1.h).
 * 100 kHz alternative for PCLK1 = 42 MHz: CR2 = 42, CCR = 210, TRISE = 43.
 */
#define I2C1_CR2_VALUE          16U
#define I2C1_CCR_VALUE          80U
#define I2C1_TRISE_VALUE        17U

/*
 * Polling budget per flag. At 84 MHz one loop iteration is a few cycles, so
 * this is a few milliseconds - much longer than any legal byte time.
 */
#define I2C1_TIMEOUT_LOOPS      50000U

static void i2c1_configure(void)
{
    I2C1->CR1 &= ~I2C1_CR1_PE;                 /* Timing regs need PE = 0 */
    I2C1->CR2   = I2C1_CR2_VALUE;
    I2C1->CCR   = I2C1_CCR_VALUE;              /* Standard mode, 50 % duty */
    I2C1->TRISE = I2C1_TRISE_VALUE;
    I2C1->CR1  |= I2C1_CR1_PE;
}

void I2c1_Init(void)
{
    volatile uint32_t dummy;

    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN_BIT;
    dummy = RCC->APB1ENR;                      /* Clock-enable latency */
    (void)dummy;

    i2c1_configure();
}

/* Returns I2C1_OK when any bit of mask is set in SR1, else I2C1_ERR_TIMEOUT. */
static int32_t i2c1_wait_sr1(uint32_t mask)
{
    uint32_t n = I2C1_TIMEOUT_LOOPS;

    while ((I2C1->SR1 & mask) == 0U)
    {
        if (n == 0U)
        {
            return I2C1_ERR_TIMEOUT;
        }
        n--;
    }
    return I2C1_OK;
}

/* Waits until the previous STOP has completed and the bus is idle. */
static int32_t i2c1_wait_idle(void)
{
    uint32_t n = I2C1_TIMEOUT_LOOPS;

    while ((I2C1->SR2 & I2C1_SR2_BUSY) != 0U)
    {
        if (n == 0U)
        {
            return I2C1_ERR_TIMEOUT;
        }
        n--;
    }
    return I2C1_OK;
}

/* Waits until hardware has cleared the STOP request bit. */
static int32_t i2c1_wait_stop_done(void)
{
    uint32_t n = I2C1_TIMEOUT_LOOPS;

    while ((I2C1->CR1 & I2C1_CR1_STOP) != 0U)
    {
        if (n == 0U)
        {
            return I2C1_ERR_TIMEOUT;
        }
        n--;
    }
    return I2C1_OK;
}

/* Clears ADDR: the hardware requires an SR1 read followed by an SR2 read. */
static void i2c1_clear_addr(void)
{
    volatile uint32_t tmp;

    tmp = I2C1->SR1;
    tmp = I2C1->SR2;
    (void)tmp;
}

static int32_t i2c1_start(void)
{
    I2C1->CR1 |= I2C1_CR1_START;
    return i2c1_wait_sr1(I2C1_SR1_SB);         /* EV5: START sent */
}

/* Sends the address byte; returns NACK if the slave does not respond. */
static int32_t i2c1_send_addr(uint8_t addr_byte)
{
    int32_t st;

    I2C1->DR = addr_byte;                      /* Write clears SB */
    st = i2c1_wait_sr1(I2C1_SR1_ADDR | I2C1_SR1_AF);
    if (st == I2C1_OK)
    {
        if ((I2C1->SR1 & I2C1_SR1_AF) != 0U)
        {
            st = I2C1_ERR_NACK;
        }
    }
    return st;
}

/*
 * Error recovery: request STOP, clear sticky error flags, and if the bus is
 * still reported busy, reset the peripheral (SWRST) and reprogram it so a
 * stuck transaction cannot block later sampling forever.
 */
static void i2c1_abort(void)
{
    I2C1->CR1 |= I2C1_CR1_STOP;
    (void)i2c1_wait_stop_done();
    I2C1->SR1 &= ~I2C1_SR1_ERR_FLAGS;          /* rc_w0 flags */

    if (i2c1_wait_idle() != I2C1_OK)
    {
        I2C1->CR1 |= I2C1_CR1_SWRST;
        I2C1->CR1 &= ~I2C1_CR1_SWRST;
        i2c1_configure();
    }
}

int32_t I2c1_ReadReg(uint8_t dev_addr, uint8_t reg, uint8_t *value)
{
    int32_t st;

    if (value == 0)
    {
        return I2C1_ERR_PARAM;
    }

    st = i2c1_wait_idle();

    /* Phase 1: write the register pointer */
    if (st == I2C1_OK) { st = i2c1_start(); }
    if (st == I2C1_OK) { st = i2c1_send_addr((uint8_t)(dev_addr << 1)); }
    if (st == I2C1_OK)
    {
        i2c1_clear_addr();
        st = i2c1_wait_sr1(I2C1_SR1_TXE);
    }
    if (st == I2C1_OK)
    {
        I2C1->DR = reg;
        /* BTF (not just TXE): the byte must be fully shifted out before the
         * repeated START, otherwise the register pointer can be corrupted. */
        st = i2c1_wait_sr1(I2C1_SR1_BTF);
    }

    /* Phase 2: repeated START, then single-byte read */
    if (st == I2C1_OK) { st = i2c1_start(); }
    if (st == I2C1_OK) { st = i2c1_send_addr((uint8_t)((dev_addr << 1) | 1U)); }
    if (st == I2C1_OK)
    {
        /* Single-byte reception sequence from the reference manual:
         * ACK off -> clear ADDR -> STOP -> wait RXNE -> read DR.
         * ACK off makes the master NACK the only byte, STOP is queued so it
         * is issued right after that byte. */
        I2C1->CR1 &= ~I2C1_CR1_ACK;
        i2c1_clear_addr();
        I2C1->CR1 |= I2C1_CR1_STOP;
        st = i2c1_wait_sr1(I2C1_SR1_RXNE);
    }
    if (st == I2C1_OK)
    {
        *value = (uint8_t)I2C1->DR;
        st = i2c1_wait_stop_done();
    }

    if (st != I2C1_OK)
    {
        i2c1_abort();
    }
    return st;
}

int32_t I2c1_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t value)
{
    int32_t st;

    st = i2c1_wait_idle();

    if (st == I2C1_OK) { st = i2c1_start(); }
    if (st == I2C1_OK) { st = i2c1_send_addr((uint8_t)(dev_addr << 1)); }
    if (st == I2C1_OK)
    {
        i2c1_clear_addr();
        st = i2c1_wait_sr1(I2C1_SR1_TXE);
    }
    if (st == I2C1_OK)
    {
        I2C1->DR = reg;
        st = i2c1_wait_sr1(I2C1_SR1_TXE);
    }
    if (st == I2C1_OK)
    {
        I2C1->DR = value;
        /* Wait for BTF so STOP does not cut the last byte short */
        st = i2c1_wait_sr1(I2C1_SR1_BTF);
    }
    if (st == I2C1_OK)
    {
        I2C1->CR1 |= I2C1_CR1_STOP;
        st = i2c1_wait_stop_done();
    }

    if (st != I2C1_OK)
    {
        i2c1_abort();
    }
    return st;
}

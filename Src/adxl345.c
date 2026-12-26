#include "adxl345.h"
#include "i2c1.h"

/*
 * Software calibration offsets in raw LSB, measured with the board held
 * level (carried over from the original firmware). The original Z offset
 * (30.69) was never applied to anything and has been dropped.
 */
#define ADXL345_OFFSET_X_LSB    1.63f
#define ADXL345_OFFSET_Y_LSB    4.28f

/** Full-resolution scale factor: 256 LSB per g (3.9 mg/LSB). */
#define ADXL345_LSB_PER_G       256.0f

static void (*adxl345_idle_hook)(void) = 0;

static void adxl345_idle(void)
{
    if (adxl345_idle_hook != 0)
    {
        adxl345_idle_hook();
    }
}

void Adxl345_SetIdleHook(void (*hook)(void))
{
    adxl345_idle_hook = hook;
}

int32_t Adxl345_Init(void)
{
    uint8_t id = 0U;

    if (I2c1_ReadReg(ADXL345_I2C_ADDR, ADXL345_REG_DEVID, &id) != I2C1_OK)
    {
        return ADXL345_ERR_I2C;
    }
    if (id != ADXL345_DEVID_VALUE)
    {
        return ADXL345_ERR_ID;
    }

    /* Range must be set before leaving standby. BW_RATE is left at its reset
     * value (100 Hz output rate), matching the 10 ms sampling period. */
    if (I2c1_WriteReg(ADXL345_I2C_ADDR, ADXL345_REG_DATA_FORMAT,
                      ADXL345_DATA_FORMAT_FULL_RES_2G) != I2C1_OK)
    {
        return ADXL345_ERR_I2C;
    }
    if (I2c1_WriteReg(ADXL345_I2C_ADDR, ADXL345_REG_POWER_CTL,
                      ADXL345_POWER_CTL_MEASURE) != I2C1_OK)
    {
        return ADXL345_ERR_I2C;
    }
    return ADXL345_OK;
}

/* Reads a 16-bit little-endian axis starting at reg_lo. */
static int32_t adxl345_read_axis(uint8_t reg_lo, int16_t *out)
{
    uint8_t lo = 0U;
    uint8_t hi = 0U;

    if (I2c1_ReadReg(ADXL345_I2C_ADDR, reg_lo, &lo) != I2C1_OK)
    {
        return ADXL345_ERR_I2C;
    }
    adxl345_idle();

    if (I2c1_ReadReg(ADXL345_I2C_ADDR, (uint8_t)(reg_lo + 1U), &hi) != I2C1_OK)
    {
        return ADXL345_ERR_I2C;
    }
    adxl345_idle();

    /* Two's-complement reinterpretation (value-preserving on ARM) */
    *out = (int16_t)(((uint16_t)hi << 8) | (uint16_t)lo);
    return ADXL345_OK;
}

int32_t Adxl345_ReadRaw(Adxl345_Raw *raw)
{
    int32_t st;

    if (raw == 0)
    {
        return ADXL345_ERR_I2C;
    }

    st = adxl345_read_axis(ADXL345_REG_DATAX0, &raw->x);
    if (st == ADXL345_OK)
    {
        st = adxl345_read_axis((uint8_t)(ADXL345_REG_DATAX0 + 2U), &raw->y);
    }
    if (st == ADXL345_OK)
    {
        st = adxl345_read_axis((uint8_t)(ADXL345_REG_DATAX0 + 4U), &raw->z);
    }
    return st;
}

void Adxl345_Convert(const Adxl345_Raw *raw, Adxl345_Accel *accel)
{
    accel->x_g = ((float)raw->x - ADXL345_OFFSET_X_LSB) / ADXL345_LSB_PER_G;
    accel->y_g = ((float)raw->y - ADXL345_OFFSET_Y_LSB) / ADXL345_LSB_PER_G;
}

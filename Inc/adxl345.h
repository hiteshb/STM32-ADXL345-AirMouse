#ifndef ADXL345_H
#define ADXL345_H

#include <stdint.h>

/** 7-bit I2C address (SDO/ALT ADDRESS pin tied to GND). */
#define ADXL345_I2C_ADDR        0x53U

/* Register map (subset used) */
#define ADXL345_REG_DEVID       0x00U   /* Reads 0xE5 */
#define ADXL345_REG_POWER_CTL   0x2DU
#define ADXL345_REG_DATA_FORMAT 0x31U
#define ADXL345_REG_DATAX0      0x32U   /* X0,X1,Y0,Y1,Z0,Z1 (little endian) */

#define ADXL345_DEVID_VALUE     0xE5U
#define ADXL345_DATA_FORMAT_FULL_RES_2G  0x08U  /* FULL_RES = 1, range +-2 g */
#define ADXL345_POWER_CTL_MEASURE        0x08U  /* MEASURE = 1 */

/* Return codes */
#define ADXL345_OK              0
#define ADXL345_ERR_I2C         1
#define ADXL345_ERR_ID          2       /* DEVID is not 0xE5 */

/** Raw signed 16-bit axis readings (256 LSB/g in full-resolution +-2 g). */
typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} Adxl345_Raw;

/** Calibrated acceleration in g (only the axes used by the mouse). */
typedef struct
{
    float x_g;
    float y_g;
} Adxl345_Accel;

/**
 * @brief Registers a function called after every register read in
 *        Adxl345_ReadRaw() (the main application passes the USB task so the
 *        USB device is serviced while the I2C transfers are in progress).
 * @param hook Function to call, or NULL to disable.
 */
void Adxl345_SetIdleHook(void (*hook)(void));

/**
 * @brief Verifies the device ID, selects full resolution +-2 g and enters
 *        measurement mode. I2c1_Init() must have been called.
 * @retval ADXL345_OK, ADXL345_ERR_I2C or ADXL345_ERR_ID.
 */
int32_t Adxl345_Init(void);

/**
 * @brief Reads raw X, Y, Z (six single-byte register reads, in the order
 *        X0, X1, Y0, Y1, Z0, Z1).
 * @param raw Destination structure (must not be NULL).
 * @retval ADXL345_OK, or ADXL345_ERR_I2C if any read fails (raw unchanged
 *         for the axes not completed).
 */
int32_t Adxl345_ReadRaw(Adxl345_Raw *raw);

/**
 * @brief Applies the software calibration offsets and converts the X/Y raw
 *        readings to g.
 * @param raw   Raw measurement.
 * @param accel Destination (must not be NULL).
 */
void Adxl345_Convert(const Adxl345_Raw *raw, Adxl345_Accel *accel);

#endif /* ADXL345_H */

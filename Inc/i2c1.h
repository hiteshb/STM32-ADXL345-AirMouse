#ifndef I2C1_H
#define I2C1_H

#include <stdint.h>

/* Return codes */
#define I2C1_OK             0
#define I2C1_ERR_TIMEOUT    1   /* a status flag never appeared */
#define I2C1_ERR_NACK       2   /* slave did not acknowledge its address */
#define I2C1_ERR_PARAM      3   /* invalid argument */

/**
 * @brief Initializes I2C1 (PB6 = SCL, PB7 = SDA) as a master.
 * @note  Gpio_Init() must have configured PB6/PB7 first. PCLK1 must be 42 MHz.
 *        Timing: CR2 = 16, CCR = 80, TRISE = 17 (preserved from the original
 *        firmware). With PCLK1 = 42 MHz this gives SCL of about 262 kHz,
 *        which exceeds the 100 kHz standard-mode limit but is within the
 *        ADXL345 maximum of 400 kHz. For a 100 kHz bus use CR2 = 42,
 *        CCR = 210, TRISE = 43 (see I2C1_*_VALUE in i2c1.c).
 */
void I2c1_Init(void);

/**
 * @brief Reads one 8-bit register from a slave.
 * @param dev_addr 7-bit slave address (NOT shifted; e.g. 0x53 for ADXL345).
 * @param reg      Register address inside the slave.
 * @param value    Destination for the register value (must not be NULL).
 * @retval I2C1_OK on success, otherwise an I2C1_ERR_* code. On error the bus
 *         is released (STOP / peripheral reset) before returning.
 */
int32_t I2c1_ReadReg(uint8_t dev_addr, uint8_t reg, uint8_t *value);

/**
 * @brief Writes one 8-bit register in a slave.
 * @param dev_addr 7-bit slave address (NOT shifted).
 * @param reg      Register address inside the slave.
 * @param value    Value to write.
 * @retval I2C1_OK on success, otherwise an I2C1_ERR_* code.
 */
int32_t I2c1_WriteReg(uint8_t dev_addr, uint8_t reg, uint8_t value);

#endif /* I2C1_H */

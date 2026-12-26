#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

/*
 * Button mask bits returned by Gpio_ReadButtons(). The bit positions are
 * identical to the HID report button bits (bit0 = left, bit1 = right).
 */
#define GPIO_BUTTON_LEFT_MASK     (1U << 0)   /* PC8, active low */
#define GPIO_BUTTON_RIGHT_MASK    (1U << 1)   /* PC9, active low */

/**
 * @brief Enables GPIOA/B/C clocks and configures all application pins:
 *        PA11/PA12 (USB OTG FS, AF10), PB6/PB7 (I2C1, AF4, open-drain,
 *        pull-up), PC8/PC9 (inputs with pull-up).
 */
void Gpio_Init(void);

/**
 * @brief Reads the (undebounced) click buttons.
 * @retval Bitmask of GPIO_BUTTON_*_MASK; a set bit means "pressed".
 */
uint8_t Gpio_ReadButtons(void);

#endif /* GPIO_H */

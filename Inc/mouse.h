#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>
#include "adxl345.h"

/** Mouse movement for one HID report, limited to -127..+127. */
typedef struct
{
    int8_t dx;
    int8_t dy;
} Mouse_Motion;

/** @brief Resets filter and button-debounce state. */
void Mouse_Init(void);

/**
 * @brief Converts one calibrated acceleration sample to mouse movement.
 *
 * Algorithm (unchanged from the original firmware): first-order low-pass
 * (alpha = 0.25) per axis, gain 10 counts per g, dead zone |v| < 2 counts,
 * clamp to +-127. Board Y tilt drives cursor X and board X tilt drives
 * cursor Y. Movement is proportional to tilt angle (velocity control), not
 * to acceleration, and is only valid for slow tilts (gravity dominates).
 *
 * @param accel  Calibrated acceleration in g.
 * @param motion Destination (must not be NULL).
 */
void Mouse_Process(const Adxl345_Accel *accel, Mouse_Motion *motion);

/**
 * @brief Debounces the click buttons. Call once per sample period (10 ms);
 *        a new button state is accepted after two identical consecutive
 *        samples (20 ms).
 * @param raw_buttons Output of Gpio_ReadButtons().
 * @retval Debounced button mask (same bit layout as the input).
 */
uint8_t Mouse_DebounceButtons(uint8_t raw_buttons);

#endif /* MOUSE_H */

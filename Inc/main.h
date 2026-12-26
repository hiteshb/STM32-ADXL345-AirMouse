#ifndef MAIN_H
#define MAIN_H

#include "stm32f4xx.h"
#include <stdint.h>

/**
 * HID report period in microseconds. Matches the endpoint descriptor
 * bInterval (10 ms at full speed) so the host polls once per new sample.
 */
#define MOUSE_REPORT_PERIOD_US    10000U

#endif /* MAIN_H */

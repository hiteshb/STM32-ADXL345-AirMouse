#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/** SYSCLK / AHB frequency after Clock_Init() (HSE 8 MHz assumed). */
#define CLOCK_SYSCLK_HZ    84000000UL

/**
 * @brief Configures HSE -> PLL -> 84 MHz SYSCLK with a 48 MHz USB clock.
 * @retval 0 on success, nonzero if HSE or the PLL did not become ready.
 */
uint32_t Clock_Init(void);

/** @brief Starts TIM2 as a free-running 32-bit 1 MHz counter. */
void Clock_TimebaseInit(void);

/** @brief Returns the free-running 1 MHz TIM2 counter (wraps after ~71 min). */
uint32_t Clock_GetUs(void);

/**
 * @brief Blocking millisecond delay using SysTick (needs Clock_Init() first).
 * @param ms Delay in milliseconds.
 */
void Clock_DelayMs(uint32_t ms);

#endif /* CLOCK_H */

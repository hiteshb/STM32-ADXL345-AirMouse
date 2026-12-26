#include "clock.h"
#include "stm32f4xx.h"

/* RCC_CR bits */
#define RCC_CR_HSEON_BIT       (1U << 16)
#define RCC_CR_HSERDY_BIT      (1U << 17)
#define RCC_CR_PLLON_BIT       (1U << 24)
#define RCC_CR_PLLRDY_BIT      (1U << 25)

/*
 * PLL: VCO = HSE / PLLM * PLLN = 8 MHz / 4 * 168 = 336 MHz
 *      SYSCLK = VCO / PLLP = 336 / 4 = 84 MHz
 *      USB    = VCO / PLLQ = 336 / 7 = 48 MHz (required by OTG FS)
 * NOTE: assumes an 8 MHz HSE crystal. Any other crystal breaks USB.
 */
#define PLL_M                  4U
#define PLL_N                  168U
#define PLL_P_DIV4             1U           /* PLLP field: 01 = /4 */
#define PLL_Q                  7U
#define APP_PLLCFGR_PLLSRC_HSE (1U << 22)

#define APP_CFGR_PPRE1_DIV2    (4U << 10)   /* APB1 = 42 MHz (max 42) */
#define RCC_CFGR_HPRE_MASK     (0xFU << 4)
#define RCC_CFGR_PPRE1_MASK    (7U << 10)
#define RCC_CFGR_PPRE2_MASK    (7U << 13)
#define RCC_CFGR_SW_MASK       3U
#define APP_CFGR_SW_PLL        2U
#define RCC_CFGR_SWS_SHIFT     2U

#define RCC_APB1ENR_TIM2EN_BIT (1U << 0)
#define RCC_APB1ENR_PWREN_BIT  (1U << 28)
#define PWR_CR_VOS_SCALE1      (3U << 14)

/* FLASH_ACR: 2 wait states (84 MHz @ 3.3 V), prefetch, I-cache, D-cache */
#define FLASH_ACR_VALUE        0x702U

#define CLOCK_WAIT_LOOPS       100000U

/* Returns 0 when (*reg & mask) becomes nonzero before the timeout. */
static uint32_t clock_wait_set(volatile uint32_t *reg, uint32_t mask)
{
    uint32_t n = CLOCK_WAIT_LOOPS;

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

uint32_t Clock_Init(void)
{
    uint32_t n;

    RCC->CR |= RCC_CR_HSEON_BIT;
    if (clock_wait_set(&RCC->CR, RCC_CR_HSERDY_BIT) != 0U)
    {
        return 1U;
    }

    RCC->PLLCFGR = (PLL_M << 0) |
                   (PLL_N << 6) |
                   (PLL_P_DIV4 << 16) |
                   APP_PLLCFGR_PLLSRC_HSE |
                   (PLL_Q << 24);

    /* Voltage scale 1 must be selected before running at 84 MHz */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN_BIT;
    PWR->CR |= PWR_CR_VOS_SCALE1;

    /* Wait states must be raised BEFORE the faster clock is selected */
    FLASH->ACR = FLASH_ACR_VALUE;

    RCC->CFGR &= ~(RCC_CFGR_HPRE_MASK | RCC_CFGR_PPRE1_MASK | RCC_CFGR_PPRE2_MASK);
    RCC->CFGR |= APP_CFGR_PPRE1_DIV2;

    RCC->CR |= RCC_CR_PLLON_BIT;
    if (clock_wait_set(&RCC->CR, RCC_CR_PLLRDY_BIT) != 0U)
    {
        return 2U;
    }

    RCC->CFGR &= ~RCC_CFGR_SW_MASK;
    RCC->CFGR |= APP_CFGR_SW_PLL;

    /* Confirm the switch actually happened (SWS field mirrors SW) */
    n = CLOCK_WAIT_LOOPS;
    while (((RCC->CFGR >> RCC_CFGR_SWS_SHIFT) & RCC_CFGR_SW_MASK) != APP_CFGR_SW_PLL)
    {
        if (n == 0U)
        {
            return 3U;
        }
        n--;
    }
    return 0U;
}

void Clock_TimebaseInit(void)
{
    volatile uint32_t dummy;

    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN_BIT;
    dummy = RCC->APB1ENR;                 /* Read-back: clock-enable latency */
    (void)dummy;

    /* APB1 prescaler is /2, so the timer kernel clock is 2 x 42 = 84 MHz */
    TIM2->PSC = 83U;                      /* 84 MHz / 84 = 1 MHz */
    TIM2->ARR = 0xFFFFFFFFU;              /* TIM2 is a 32-bit timer */
    TIM2->EGR = 1U;                       /* UG: load prescaler immediately */
    TIM2->CR1 = 1U;                       /* CEN */
}

uint32_t Clock_GetUs(void)
{
    return TIM2->CNT;
}

void Clock_DelayMs(uint32_t ms)
{
    SysTick->LOAD = (CLOCK_SYSCLK_HZ / 1000UL) - 1UL;   /* 1 ms tick */
    SysTick->VAL  = 0U;                                 /* Also clears COUNTFLAG */
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;

    while (ms != 0U)
    {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
        {
            /* COUNTFLAG is set on every reload; reading CTRL clears it */
        }
        ms--;
    }

    SysTick->CTRL = 0U;
}

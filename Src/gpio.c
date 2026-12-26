#include "gpio.h"
#include "stm32f4xx.h"

#define GPIO_MODE_INPUT      0U
#define GPIO_MODE_AF         2U
#define GPIO_PULL_NONE       0U
#define GPIO_PULL_UP         1U
#define GPIO_SPEED_VERY_HIGH 3U
#define GPIO_OTYPE_PP        0U
#define GPIO_OTYPE_OD        1U

#define GPIO_AF4_I2C1        4U
#define GPIO_AF10_USB_FS     10U

#define RCC_AHB1ENR_GPIOA_BIT   (1U << 0)
#define RCC_AHB1ENR_GPIOB_BIT   (1U << 1)
#define RCC_AHB1ENR_GPIOC_BIT   (1U << 2)

#define PIN_USB_DM           11U   /* PA11 */
#define PIN_USB_DP           12U   /* PA12 */
#define PIN_I2C1_SCL         6U    /* PB6  */
#define PIN_I2C1_SDA         7U    /* PB7  */
#define PIN_BTN_LEFT         8U    /* PC8  */
#define PIN_BTN_RIGHT        9U    /* PC9  */

static void gpio_mode(GPIO_TypeDef *p, uint32_t pin, uint32_t mode)
{
    p->MODER = (p->MODER & ~(3U << (pin * 2U))) | (mode << (pin * 2U));
}

static void gpio_pull(GPIO_TypeDef *p, uint32_t pin, uint32_t pull)
{
    p->PUPDR = (p->PUPDR & ~(3U << (pin * 2U))) | (pull << (pin * 2U));
}

static void gpio_speed(GPIO_TypeDef *p, uint32_t pin, uint32_t speed)
{
    p->OSPEEDR = (p->OSPEEDR & ~(3U << (pin * 2U))) | (speed << (pin * 2U));
}

static void gpio_otype(GPIO_TypeDef *p, uint32_t pin, uint32_t otype)
{
    p->OTYPER = (p->OTYPER & ~(1U << pin)) | (otype << pin);
}

static void gpio_af(GPIO_TypeDef *p, uint32_t pin, uint32_t af)
{
    uint32_t idx   = pin >> 3;             /* AFR[0] = pins 0-7, AFR[1] = 8-15 */
    uint32_t shift = (pin & 7U) * 4U;

    p->AFR[idx] = (p->AFR[idx] & ~(0xFU << shift)) | (af << shift);
}

void Gpio_Init(void)
{
    volatile uint32_t dummy;

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOA_BIT | RCC_AHB1ENR_GPIOB_BIT | RCC_AHB1ENR_GPIOC_BIT;
    dummy = RCC->AHB1ENR;                  /* Clock-enable latency */
    (void)dummy;

    /* USB OTG FS data lines: AF10, push-pull, very high speed, no pull */
    gpio_mode(GPIOA, PIN_USB_DM, GPIO_MODE_AF);
    gpio_mode(GPIOA, PIN_USB_DP, GPIO_MODE_AF);
    gpio_af(GPIOA, PIN_USB_DM, GPIO_AF10_USB_FS);
    gpio_af(GPIOA, PIN_USB_DP, GPIO_AF10_USB_FS);
    gpio_otype(GPIOA, PIN_USB_DM, GPIO_OTYPE_PP);
    gpio_otype(GPIOA, PIN_USB_DP, GPIO_OTYPE_PP);
    gpio_speed(GPIOA, PIN_USB_DM, GPIO_SPEED_VERY_HIGH);
    gpio_speed(GPIOA, PIN_USB_DP, GPIO_SPEED_VERY_HIGH);
    gpio_pull(GPIOA, PIN_USB_DM, GPIO_PULL_NONE);
    gpio_pull(GPIOA, PIN_USB_DP, GPIO_PULL_NONE);

    /* I2C1: AF4, open-drain, internal pull-up (supplements board pull-ups) */
    gpio_mode(GPIOB, PIN_I2C1_SCL, GPIO_MODE_AF);
    gpio_mode(GPIOB, PIN_I2C1_SDA, GPIO_MODE_AF);
    gpio_af(GPIOB, PIN_I2C1_SCL, GPIO_AF4_I2C1);
    gpio_af(GPIOB, PIN_I2C1_SDA, GPIO_AF4_I2C1);
    gpio_otype(GPIOB, PIN_I2C1_SCL, GPIO_OTYPE_OD);
    gpio_otype(GPIOB, PIN_I2C1_SDA, GPIO_OTYPE_OD);
    gpio_pull(GPIOB, PIN_I2C1_SCL, GPIO_PULL_UP);
    gpio_pull(GPIOB, PIN_I2C1_SDA, GPIO_PULL_UP);

    /* Click buttons: switch to GND, so internal pull-up gives idle = high */
    gpio_mode(GPIOC, PIN_BTN_LEFT, GPIO_MODE_INPUT);
    gpio_mode(GPIOC, PIN_BTN_RIGHT, GPIO_MODE_INPUT);
    gpio_pull(GPIOC, PIN_BTN_LEFT, GPIO_PULL_UP);
    gpio_pull(GPIOC, PIN_BTN_RIGHT, GPIO_PULL_UP);
}

uint8_t Gpio_ReadButtons(void)
{
    uint32_t idr = GPIOC->IDR;
    uint8_t  mask = 0U;

    if ((idr & (1U << PIN_BTN_LEFT)) == 0U)
    {
        mask |= GPIO_BUTTON_LEFT_MASK;
    }
    if ((idr & (1U << PIN_BTN_RIGHT)) == 0U)
    {
        mask |= GPIO_BUTTON_RIGHT_MASK;
    }
    return mask;
}

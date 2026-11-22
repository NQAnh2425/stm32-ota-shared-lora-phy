#include "../../LoRa_PHY/Inc/lora_phy_interface.h"

/* STM32F103 register definitions */
#define REG32(addr) (*(volatile uint32_t *)(addr))

#define RCC_APB2ENR     REG32(0x40021018UL)
#define GPIOC_CRH       REG32(0x40011004UL)
#define GPIOC_BSRR      REG32(0x40011010UL)
#define GPIOC_BRR       REG32(0x40011014UL)

#define RCC_IOPCEN      (1UL << 4U)

#define LED_PIN         13U
#define LED_ON          1U
#define LED_OFF         0U

/* =========================================================
 * TEST API 1: CONTROL LED
 * ========================================================= */

static void lora_phy_test_led(uint8_t state)
{
    /* Enable GPIOC clock */
    RCC_APB2ENR |= RCC_IOPCEN;

    /* Configure PC13: Output Push-Pull, 10 MHz */
    GPIOC_CRH &= ~(0xFUL << 20U);
    GPIOC_CRH |=  (0x1UL << 20U);

    if (state == LED_ON)
    {
        /* PC13 LOW -> LED ON */
        GPIOC_BRR = (1UL << LED_PIN);
    }
    else
    {
        /* PC13 HIGH -> LED OFF */
        GPIOC_BSRR = (1UL << LED_PIN);
    }
}

/* =========================================================
 * TEST API 2: BLINK LED
 * ========================================================= */

static void lora_phy_test_blink(uint32_t count)
{
    volatile uint32_t delay;

    for (uint32_t i = 0U; i < count; i++)
    {
        lora_phy_test_led(LED_ON);

        for (delay = 0U; delay < 1000000UL; delay++)
        {
            __asm volatile ("nop");
        }

        lora_phy_test_led(LED_OFF);

        for (delay = 0U; delay < 1000000UL; delay++)
        {
            __asm volatile ("nop");
        }
    }
}

/* =========================================================
 * TEST API 3: RETURN TEST VALUE
 * ========================================================= */

static uint32_t lora_phy_test_value(void)
{
    return 0x12345678UL;
}

/* =========================================================
 * TEST API TABLE
 * ========================================================= */

#ifdef LORA_PHY_TEST_API

__attribute__((section(".phy_api"), used, aligned(4))) // pin API table to section name .phy_api in flash

const lora_phy_api_t lora_phy_test_api =
{
    .table_size         = sizeof(lora_phy_api_t),
    .abi_major          = LORA_PHY_ABI_MAJOR,
    .abi_minor          = LORA_PHY_ABI_MINOR,

    .reset              = NULL,
    .init               = NULL,
    .set_mode           = NULL,
    .read_regs          = NULL,
    .write_regs         = NULL,
    .send               = NULL,
    .receive_start      = NULL,
    .receive            = NULL,
    .get_rssi           = NULL,
    .get_crc_error      = NULL,
    .get_irq_flags      = NULL,

    .test_func1         = lora_phy_test_led,
    .test_func2         = lora_phy_test_blink,
    .test_func3         = lora_phy_test_value
};

#endif

#include "tim.h"


#define LORA_TIM2_TICK_HZ   2000UL  /* 1 tick = 0.5 ms */

void lora_phy_tim_init(void)
{
	//
	RCC_TIM2_CLK_ENABLE();
    uint32_t tim2_clk = lora_phy_rcc_get_tim2_freq();
    uint32_t psc = (tim2_clk / LORA_TIM2_TICK_HZ) - 1UL;

    if (psc > 0xFFFFUL)
    {
        psc = 0xFFFFUL;
    }

    TIM2->CR1  = 0;
    TIM2->DIER = 0U;
    TIM2->PSC  = (uint16_t)psc;
    TIM2->ARR  = 0xFFFFU;
    TIM2->EGR  = TIM_EGR_UG;    /* Nạp PSC mới ngay lập tức */
    TIM2->SR   = 0;
    TIM2->CNT  = 0U;
    TIM2->CR1 |= TIM_CR1_CEN;   /* Chạy bộ đếm tự do */
}

uint16_t lora_phy_tim_get_tick(void)
{
    return (uint16_t)TIM2->CNT;
}

bool lora_phy_tim_is_timeout(uint16_t start_tick, uint32_t timeout_ms)
{
    uint16_t elapsed_ticks = (uint16_t)(lora_phy_tim_get_tick() - start_tick);
    return (elapsed_ticks >= (timeout_ms * 2U));
}

void lora_phy_tim_delay_ms(uint32_t ms)
{
    uint16_t start = lora_phy_tim_get_tick();
    while (!lora_phy_tim_is_timeout(start, ms))
    {
        __NOP();
    }
}

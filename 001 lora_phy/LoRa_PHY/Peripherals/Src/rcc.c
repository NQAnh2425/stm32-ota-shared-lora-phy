/*
 * rcc.c
 */
#include "rcc.h"

Sysclk_Source lora_phy_rcc_get_sysclk_source(void)
{
    uint32_t sws = RCC->CFGR & RCC_CFGR_SWS_Msk;
    if (sws == RCC_CFGR_SWS_HSI)      return HSI_ON;
    else if (sws == RCC_CFGR_SWS_HSE) return HSE_ON;
    else if (sws == RCC_CFGR_SWS_PLL) return PLL_ON;
    return SYSCLK_UNKNOWN;
}

uint32_t lora_phy_rcc_get_sysclk_freq(void)
{
    uint32_t cfgr = RCC->CFGR;
    uint32_t pll_src = 0;
    uint32_t pll_mul = 0;

    switch (lora_phy_rcc_get_sysclk_source())
    {
        case HSI_ON:
            return RCC_HSI_FREQ;

        case HSE_ON:
            return RCC_HSE_FREQ;

        case PLL_ON:
            if (cfgr & RCC_CFGR_PLLSRC_Msk)
            {
                pll_src = RCC_HSE_FREQ;
                if ((cfgr & RCC_CFGR_PLLXTPRE_Msk) == RCC_CFGR_PLLXTPRE_HSE_DIV2)
                {
                    pll_src >>= 1;
                }
            }
            else
            {
                pll_src = RCC_HSI_FREQ >> 1;
            }
            pll_mul = (cfgr & RCC_CFGR_PLLMULL_Msk) >> RCC_CFGR_PLLMULL_Pos;
            pll_mul = (pll_mul >= 14U) ? 16U : (pll_mul + 2U);
            return pll_src * pll_mul;

        case SYSCLK_UNKNOWN:
        default:
            return RCC_HSI_FREQ;
    }
}

uint32_t lora_phy_rcc_get_hclk_freq(void)
{
    uint32_t hpre = RCC->CFGR & RCC_CFGR_HPRE_Msk;
    uint32_t sysclk = lora_phy_rcc_get_sysclk_freq();

    switch (hpre)
    {
        case RCC_CFGR_HPRE_DIV1:   return sysclk;
        case RCC_CFGR_HPRE_DIV2:   return sysclk >> 1;
        case RCC_CFGR_HPRE_DIV4:   return sysclk >> 2;
        case RCC_CFGR_HPRE_DIV8:   return sysclk >> 3;
        case RCC_CFGR_HPRE_DIV16:  return sysclk >> 4;
        case RCC_CFGR_HPRE_DIV64:  return sysclk >> 6;
        case RCC_CFGR_HPRE_DIV128: return sysclk >> 7;
        case RCC_CFGR_HPRE_DIV256: return sysclk >> 8;
        case RCC_CFGR_HPRE_DIV512: return sysclk >> 9;
        default:                   return 0;
    }
}

uint32_t lora_phy_rcc_get_pclk1_freq(void)
{
    uint32_t ppre1 = RCC->CFGR & RCC_CFGR_PPRE1_Msk;
    uint32_t hclk  = lora_phy_rcc_get_hclk_freq();

    switch (ppre1)
    {
        case RCC_CFGR_PPRE1_DIV1:  return hclk;
        case RCC_CFGR_PPRE1_DIV2:  return hclk >> 1;
        case RCC_CFGR_PPRE1_DIV4:  return hclk >> 2;
        case RCC_CFGR_PPRE1_DIV8:  return hclk >> 3;
        case RCC_CFGR_PPRE1_DIV16: return hclk >> 4;
        default:                   return 0;
    }
}

uint32_t lora_phy_rcc_get_pclk2_freq(void)
{
    uint32_t ppre2 = RCC->CFGR & RCC_CFGR_PPRE2_Msk;
    uint32_t hclk  = lora_phy_rcc_get_hclk_freq();

    switch (ppre2)
    {
        case RCC_CFGR_PPRE2_DIV1:  return hclk;
        case RCC_CFGR_PPRE2_DIV2:  return hclk >> 1;
        case RCC_CFGR_PPRE2_DIV4:  return hclk >> 2;
        case RCC_CFGR_PPRE2_DIV8:  return hclk >> 3;
        case RCC_CFGR_PPRE2_DIV16: return hclk >> 4;
        default:                   return 0;
    }
}

/* Tính tần số thực tế cấp vào TIM2 (x2 PCLK1 nếu APB1 Prescaler != 1) */
uint32_t lora_phy_rcc_get_tim2_freq(void)
{
    uint32_t pclk1 = lora_phy_rcc_get_pclk1_freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE1_Msk) != RCC_CFGR_PPRE1_DIV1)
    {
        return pclk1 << 1;
    }
    return pclk1;
}

void lora_phy_rcc_init(void)
{
    /* 1. Bật clock cho GPIOA (PA4..PA7), GPIOB (PB8), AFIO và SPI1 trên APB2 */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN
                 |  RCC_APB2ENR_IOPBEN
                 |  RCC_APB2ENR_AFIOEN
                 |  RCC_APB2ENR_SPI1EN;

    /* 2. Bật clock cho TIM2 trên APB1 */
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    /* 3. Reset các ngoại vi thuộc driver để xóa cấu hình cũ trước khi init */
    RCC->APB2RSTR |=  (RCC_APB2RSTR_SPI1RST);
    RCC->APB2RSTR &= ~(RCC_APB2RSTR_SPI1RST);

    RCC->APB1RSTR |=  RCC_APB1RSTR_TIM2RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM2RST;
}

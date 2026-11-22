/*
 * rcc.c
 * Definitions of lora clock configuration functions
 *  Created on: Nov 22, 2026
 *      Author: Admin
 */
#include "rcc.h"
/**
 * Get system clock source
 */
Sysclk_Source lora_phy_rcc_get_sysclk_source(void)
{
	if((RCC->CFGR & RCC_CFGR_SWS_Msk) == RCC_CFGR_SWS_HSI)
	{
		return HSI_ON;
	}
	else if((RCC->CFGR & RCC_CFGR_SWS_Msk) == RCC_CFGR_SWS_HSE)
	{
		return HSE_ON;
	}
	else if((RCC->CFGR & RCC_CFGR_SWS_Msk) == RCC_CFGR_SWS_PLL)
	{
	return PLL_ON;
	}
	return SYSCLK_UNKNOWN;
}
/**
 * Gets pclk1 and pclk2,
 * Reset pre-configuration, configure clock and enable clock source for GPIO, SPI, TIM if needed
 * Hardware defines:
 * SPI1: (PA5,PA6,PA7)
 * GPIO:
 * 		- sofware chip select pin: PA4,
 * 		- reset pin: PB8,
 * Timer: TIM2
 */
void lora_phy_rcc_init(void)
{
	// get pclk1 and plck2
	uint32_t pclk1 = lora_phy_rcc_get_pclk1_freq();
	uint32_t pclk2 = lora_phy_rcc_get_pclk2_freq();

	(void)pclk1;
	(void)pclk2;

	//
}


/**
 * Gets system clock frequency
 */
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
        	// get pll clock source
            if (cfgr & RCC_CFGR_PLLSRC_Msk)
            {
                pll_src = RCC_HSE_FREQ;
                // check divide bit
                if ((cfgr & RCC_CFGR_PLLXTPRE_Msk) == RCC_CFGR_PLLXTPRE_HSE_DIV2)
                {
                    pll_src >>= 1;
                }
            }
            else
            {
                pll_src = RCC_HSI_FREQ >> 1;
            }
            // get multiplication factor bits
            pll_mul = (cfgr & RCC_CFGR_PLLMULL_Msk) >> RCC_CFGR_PLLMULL_Pos;
            // calculate multiplication fator
            pll_mul = (pll_mul >= 14U) ? 16U : (pll_mul + 2U);

            return pll_src * pll_mul;

        case SYSCLK_UNKNOWN:
        default:
            return RCC_HSI_FREQ;
    }
}

uint32_t lora_phy_rcc_get_hclk_freq(void)
{
	// get AHB prescaler
	uint16_t HPRE =  RCC->CFGR & RCC_CFGR_HPRE_Msk;
	switch(HPRE)
	{
	case(RCC_CFGR_HPRE_DIV1):
		return lora_phy_rcc_get_sysclk_freq();
	case(RCC_CFGR_HPRE_DIV2):
		return lora_phy_rcc_get_sysclk_freq()/2;
	case(RCC_CFGR_HPRE_DIV4):
		return lora_phy_rcc_get_sysclk_freq()/4;
	case(RCC_CFGR_HPRE_DIV8):
		return lora_phy_rcc_get_sysclk_freq()/8;
	case(RCC_CFGR_HPRE_DIV16):
		return lora_phy_rcc_get_sysclk_freq()/16;
	case(RCC_CFGR_HPRE_DIV64):
		return lora_phy_rcc_get_sysclk_freq()/64;
	case(RCC_CFGR_HPRE_DIV128):
		return lora_phy_rcc_get_sysclk_freq()/128;
	case(RCC_CFGR_HPRE_DIV256):
		return lora_phy_rcc_get_sysclk_freq()/256;
	case(RCC_CFGR_HPRE_DIV512):
		return lora_phy_rcc_get_sysclk_freq()/512;
	default:
		return 0;
	}
}



uint32_t lora_phy_rcc_get_pclk1_freq(void)
{
	//get apb2 prescaler
	uint32_t apb2_pres = RCC->CFGR & RCC_CFGR_PPRE1_Msk;
	switch(apb2_pres)
	{
	case(RCC_CFGR_PPRE2_DIV1):
			return lora_phy_rcc_get_hclk_freq();
	case(RCC_CFGR_PPRE2_DIV2):
			return lora_phy_rcc_get_hclk_freq()/2;
	case(RCC_CFGR_PPRE2_DIV4):
			return lora_phy_rcc_get_hclk_freq()/4;
	case(RCC_CFGR_PPRE2_DIV8):
			return lora_phy_rcc_get_hclk_freq()/8;
	case(RCC_CFGR_PPRE2_DIV16):
			return lora_phy_rcc_get_hclk_freq()/16;
	default:
		return 0;
	}
}



uint32_t lora_phy_rcc_get_pclk2_freq(void)
{
	//get apb1 prescaler
	uint32_t apb1_pres = RCC->CFGR & RCC_CFGR_PPRE1_Msk;
	switch(apb1_pres)
	{
	case(RCC_CFGR_PPRE1_DIV1):
			return lora_phy_rcc_get_hclk_freq();
	case(RCC_CFGR_PPRE1_DIV2):
			return lora_phy_rcc_get_hclk_freq()/2;
	case(RCC_CFGR_PPRE1_DIV4):
			return lora_phy_rcc_get_hclk_freq()/4;
	case(RCC_CFGR_PPRE1_DIV8):
			return lora_phy_rcc_get_hclk_freq()/8;
	case(RCC_CFGR_PPRE1_DIV16):
			return lora_phy_rcc_get_hclk_freq()/16;
	default:
		return 0;
	}
}













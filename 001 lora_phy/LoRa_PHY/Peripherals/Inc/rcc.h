/*
 * RCC.h
 * This file declare function prototypes for clock source checking, peripherals clock configurations:
 * GPIO clock
 * SPI1 clock
 * TIM clock
 *  Created on: Nov 22, 2026
 *  Author: NQA
 */

#ifndef PERIPHERALS_INC_RCC_H_
#define PERIPHERALS_INC_RCC_H_

#include <stdint.h>
#include "rcc_def.h"


// define value of HSE, HSI frequency (these values depend on hardware)
#define RCC_HSI_FREQ	8000000UL
#define RCC_HSE_FREQ	8000000UL

typedef enum{
	SYSCLK_UNKNOWN = 0,
	HSI_ON,
	HSE_ON,
	PLL_ON
} Sysclk_Source;

/**
 * Get system clock source
 */
Sysclk_Source lora_phy_rcc_get_sysclk_source(void);

/**
 * Initializes the clock configuration:
 * enable clock source for GPIO, SPI, TIM if needed
 */
void lora_phy_rcc_init(void);

/**
 * Gets system clock frequency
 */
uint32_t lora_phy_rcc_get_sysclk_freq(void);

/**
 * Gets pclk1 frequency
 */
uint32_t lora_phy_rcc_get_pclk1_freq(void);

/**
 * Gets pclk2 frequency
 */
uint32_t lora_phy_rcc_get_pclk2_freq(void);

uint32_t lora_phy_rcc_get_hclk_freq(void);

uint32_t lora_phy_rcc_get_tim2_freq(void);

#endif /* PERIPHERALS_INC_RCC_H_ */

/**
 ******************************************************************************
 * @file        tim.h
 * @author      Nguyen Quoc Anh
 * @brief       Timer peripheral interface for STM32.
 *
 * @details     This module provides the public interface for configuring and
 *              controlling STM32 timer peripherals in bare-metal operation.
 *
 * @date        2026-11-23
 *
 ******************************************************************************
 */

#ifndef PERIPHERALS_INC_TIM_H_
#define PERIPHERALS_INC_TIM_H_

#include "mcu.h"
#include "rcc_def.h"
#include "rcc.h"
#include <stdbool.h>

void lora_phy_tim_init(void);

uint16_t lora_phy_tim_get_tick(void);

bool lora_phy_tim_is_timeout(uint16_t start_tick, uint32_t timeout_ms);

void lora_phy_tim_delay_ms(uint32_t ms);




#endif /* PERIPHERALS_INC_TIM_H_ */

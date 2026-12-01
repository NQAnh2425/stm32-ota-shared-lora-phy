/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "lora.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* Chon vai tro cho node: 1 = Node Phat (TX), 0 = Node Thu (RX) */
#define LORA_NODE_IS_TX         1
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */
static void Error_Blink_Loop(uint32_t delay_ms);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void Error_Blink_Loop(uint32_t delay_ms)
{
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        HAL_Delay(delay_ms);
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  /* USER CODE BEGIN 2 */
  lora_app_status_t app_st;

#if (LORA_NODE_IS_TX == 1)
  uint32_t packet_counter = 0;
  char tx_msg[64];
#else
  uint8_t rx_buf[LORA_APP_MAX_PACKET_SIZE];
  uint16_t rx_len = 0;
  int16_t rssi_dbm = 0;
#endif

  /* 1. Kiem tra va anh xa shared binary lora_phy tai 0x08004000 */
  app_st = lora_bind_phy(false);
  if (app_st != LORA_APP_OK)
  {
      /* Loi thieu firmware PHY (LORA_APP_ERR_INVALID_MAGIC) hoac sai ABI */
      Error_Blink_Loop(100);
  }

  /* 2. Cau hinh SX1278: 433MHz, SF7, BW125kHz */
  const lora_phy_config_t lora_cfg = {
      .frequency_hz       = 433000000UL,
      .spreading_factor   = SF_7,
      .bandwidth          = BW_125KHz,
      .coding_rate        = CR_4_5,
      .tx_power_reg       = POWER_17db,
      .preamble_length    = 8U,
      .ocp_ma             = 120U,         /* Cap dong bao ve >= 120mA cho muc 17dBm */
      .sync_word          = 0x12U,        /* 0x12: mang LoRa rieng, 0x34: LoRaWAN */
      .payload_crc_enable = 1U,
      .reserved           = { 0U, 0U },
  };

  /* 3. Khoi tao module SX1278 qua bang API cua lora_phy */
  app_st = lora_init(&lora_cfg);
  if (app_st != LORA_APP_OK)
  {
      /* 404 (LORA_NOT_FOUND): Loi SPI/CS/RST; 503 (LORA_UNAVAILABLE): Timeout SPI */
      int32_t phy_err = lora_get_last_phy_status();
      (void)phy_err;
      Error_Blink_Loop(300);
  }

  /* USER CODE BEGIN 2 */

#if (LORA_NODE_IS_TX == 0)
  /* Bat che do thu lien tuc cho Node RX */
  if (lora_receive_start() != LORA_APP_OK)
  {
      Error_Blink_Loop(500);
  }
#endif
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#if (LORA_NODE_IS_TX == 1)
    /* ================= CHE DO NODE PHAT (TX) ================= */
    int len = snprintf(tx_msg, sizeof(tx_msg), "HUST_NODE_01|PKT:%lu", packet_counter++);
    if (len > 0)
    {
        app_st = lora_send((const uint8_t *)tx_msg, (uint16_t)len, TRANSMIT_TIMEOUT);
        if (app_st == LORA_APP_OK)
        {
            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13); /* Nhay LED bao gui thanh cong */
        }
    }
    HAL_Delay(1000);

#else
    /* ================= CHE DO NODE THU (RX) ================== */
    memset(rx_buf, 0, sizeof(rx_buf));
    rx_len = 0;

    app_st = lora_receive(rx_buf, (uint16_t)(sizeof(rx_buf) - 1U), &rx_len, RECEIVE_TIMEOUT);
    if ((app_st == LORA_APP_OK) && (rx_len > 0U))
    {
        rx_buf[rx_len] = '\0'; /* Ket thuc chuoi an toan de in log */
        lora_get_rssi(&rssi_dbm);

        /* Xu ly du lieu nhan duoc trong rx_buf va cuong do tin hieu rssi_dbm */
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    }
#endif
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

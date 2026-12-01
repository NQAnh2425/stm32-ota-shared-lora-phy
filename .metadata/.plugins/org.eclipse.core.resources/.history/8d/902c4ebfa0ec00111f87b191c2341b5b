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
#include "lora_phy.h"
#include "lora.h"
#include "ota_protocol.h"
#include "stm32_lora_latency_test.h"
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* =========================================================
 * 1. DINH NGHIA CHAN NGAT DIO0 = PB9
 * ========================================================= */
#define LORA_DIO0_GPIO_PORT     GPIOB
#define LORA_DIO0_GPIO_PIN      GPIO_PIN_9
#define LORA_DIO0_EXTI_IRQn     EXTI9_5_IRQn

#define OTA_NODE_ID_DEFAULT		1

/* =========================================================
 * 2. CONTEXT & BO DEM TINH CHO LORA PHY
 * ========================================================= */
static uint8_t s_lora_tx_buf[256];
static uint8_t s_lora_rx_buf[256];

static lora_phy_context_t s_lora_ctx = {
    .current_mode = SLEEP_MODE,
    .last_status  = LORA_UNAVAILABLE,
    .data_tx      = s_lora_tx_buf,
    .tx_buf_size  = sizeof(s_lora_tx_buf),
    .tx_len       = 0U,
    .data_rx      = s_lora_rx_buf,
    .rx_buf_size  = sizeof(s_lora_rx_buf),
    .rx_len       = 0U,
};
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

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
static void LoRa_DIO0_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Bat clock cho GPIOB (va AFIO neu dung dong STM32F1) */
    __HAL_RCC_GPIOB_CLK_ENABLE();
#ifdef __HAL_RCC_AFIO_CLK_ENABLE
    __HAL_RCC_AFIO_CLK_ENABLE();
#endif

    /* Cau hinh PB9: Input ngat suon len (Rising Edge), keo xuong (Pull-down) */
    GPIO_InitStruct.Pin  = LORA_DIO0_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(LORA_DIO0_GPIO_PORT, &GPIO_InitStruct);

    /* Xoa co ngat ton dong & bat ngat EXTI9_5 trong NVIC */
    __HAL_GPIO_EXTI_CLEAR_IT(LORA_DIO0_GPIO_PIN);
    HAL_NVIC_SetPriority(LORA_DIO0_EXTI_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(LORA_DIO0_EXTI_IRQn);
}

/* =========================================================
 * 4. TRINH PHUC VU NGAT EXTI CHO PB9
 * ========================================================= */

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == LORA_DIO0_GPIO_PIN)
    {
        STM32_LoRa_LatencyTest_Dio0IrqHandler();
    }
}

/* =========================================================
 * 5. KHOI TAO LORA PHY DONG BO THONG SO VOI ESP32-S3
 * ========================================================= */
static int32_t App_LoRaPhyInit(void)
{

    lora_phy_config_t cfg = {
        .frequency_hz       = 433000000UL,  /* 433 MHz */
        .spreading_factor   = SF_7,         /* SF7 */
        .bandwidth          = BW_250KHz,    /* 250 kHz */
        .coding_rate        = CR_4_5,       /* CR 4/5 */
        .tx_power_reg       = POWER_11db,   /* 11 dBm */
        .preamble_length    = 8U,           /* 8 symbols */
        .ocp_ma             = 120U,         /* 120 mA */
        .sync_word          = 0x12U,        /* Private Sync Word */
        .payload_crc_enable = 1U,           /* Bat Hardware CRC */
        .reserved           = {0U, 0U}
    };

    return LORA_PHY_API->init(&s_lora_ctx, &cfg);
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  /* Khoi tao chan ngat PB9 (DIO0) */
      LoRa_DIO0_GPIO_Init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
      /* Khoi tao module LoRa SX1278 qua bang API tren Flash */
  	lora_bind_phy(false);
          if (App_LoRaPhyInit() != LORA_OK)
          {
              /* Loi khoi tao SX1278 (kiem tra SPI, chan Reset hoac Flash PHY) */
              while (1)
              {
                  __NOP();
              }
          }

          /* Chay bai test: nghe 10 lan lenh OTA_CMD_START & phan hoi OTA_RESP_ACK */
          STM32_LoRa_RunFullOtaLatencyTest(LORA_PHY_API, &s_lora_ctx, OTA_NODE_ID_DEFAULT);
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin : PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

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

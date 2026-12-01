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
#include "boot_ota.h"
#include "app_ota.h"
#include "app_version.h"
#include "lora.h"
#include "string.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
/* Cau hinh RF dong bo 100% voi ESP32-S3 */
static const lora_phy_config_t s_lora_cfg = {
    .frequency_hz       = 433000000UL,
    .spreading_factor   = SF_7,
    .bandwidth          = BW_250KHz,
    .coding_rate        = CR_4_5,
    .tx_power_reg       = POWER_11db,
    .preamble_length    = 8U,
    .ocp_ma             = 100U,
    .sync_word          = 0x12U,
    .payload_crc_enable = 1U,
    .reserved           = {0U, 0U}
};

/* Gui goi ACK / NACK ve ESP32-S3 */
static void AppTest_SendResponse(uint8_t status, uint16_t frame_idx, ota_err_t err_code)
{
    ota_resp_pkt_t resp = {
        .sof             = OTA_PACKET_SOF,
        .status          = status,
        .node_id         = OTA_NODE_ID,
        .ack_frame_index = frame_idx,
        .error_code      = (uint8_t)err_code,
        .reserved        = 0x00U
    };
    lora_send((uint8_t *)&resp, sizeof(resp), 500U);
}

/* Xu ly goi OTA_CMD_START giong nhu Application that */
static bool AppTest_HandleStartPacket(const uint8_t *rx_buf, uint16_t rx_len)
{
    if (rx_len < sizeof(ota_cmd_start_pkt_t)) {
        return false;
    }

    ota_cmd_start_pkt_t start_pkt;
    memcpy(&start_pkt, rx_buf, sizeof(ota_cmd_start_pkt_t));

    /* 1. Kiem tra Header & Node ID */
    if ((start_pkt.sof != OTA_PACKET_SOF) ||
        (start_pkt.cmd != OTA_CMD_START) ||
        (start_pkt.node_id != OTA_NODE_ID)) {
        return false;
    }

    /* 2. Kiem tra kich thuoc firmware (toi da 19 KB = SLOT_MAX_SIZE) */
    if ((start_pkt.fw_size == 0U) || (start_pkt.fw_size > SLOT_MAX_SIZE)) {
        AppTest_SendResponse(OTA_RESP_NACK, 0x0000U, OTA_ERR_INVALID_HEADER);
        return false;
    }

    /* 3. Doc Metadata hien tai tai 0x0800FC00 */
    ota_metadata_t meta;
    OTA_Meta_Read(&meta);

    /* Khi chay test tu Slot A, ep active_slot = OTA_SLOT_A de BOOT_Main_Handler()
     * ghi firmware moi sang Slot B (0x0800B000), khong xoa de len chinh code test */
    if ((meta.active_slot != OTA_SLOT_A) && (meta.active_slot != OTA_SLOT_B)) {
        meta.active_slot = OTA_SLOT_A;
    }

    /* Kiem tra chong ha cap / trung phien ban (neu da co version truoc do) */
    if ((meta.fw_version != 0xFFFFFFFFUL) &&
        (start_pkt.fw_version <= meta.fw_version)) {
        AppTest_SendResponse(OTA_RESP_NACK, 0x0000U, OTA_ERR_INVALID_VERSION);
        return false;
    }

    /* 4. Ghi magic 0xDEADBEEF va thong tin firmware moi vao Metadata (0x0800FC00) */
    meta.magic_number = OTA_MAGIC_VALUE;
    meta.fw_size      = start_pkt.fw_size;
    meta.fw_crc32     = start_pkt.fw_crc32;
    meta.fw_version   = start_pkt.fw_version;
    meta.last_error   = (uint32_t)OTA_ERR_NONE;

    if (!OTA_Meta_Write(&meta)) {
        AppTest_SendResponse(OTA_RESP_NACK, 0x0000U, OTA_ERR_FLASH_WRITE);
        return false;
    }

    /* 5. Phan hoi ACK bao cho ESP32-S3 biet da san sang nhan du lieu */
    AppTest_SendResponse(OTA_RESP_ACK, 0x0000U, OTA_ERR_NONE);
    return true;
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
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  /* Bind va khoi tao SX1278 */
      if (lora_bind_phy(false) != LORA_APP_OK) {
          while (1) {}
      }
      if (lora_init(&s_lora_cfg) != LORA_APP_OK) { /* Doi ten ham init theo lora.h cua ban */
          while (1) {}
      }

      lora_receive_start();

      uint8_t  rx_buf[LORA_APP_MAX_PACKET_SIZE];
      uint16_t rx_len = 0U;

      /* Bien test day firmware moi vao Slot B */
     ota_metadata_t g_test_meta_slot_b = {
          .magic_number = 0xFFFFFFFF,   /* Dat 0xDEADBEEF truoc khi bootloader xac nhan/chot */
          .active_slot  = OTA_SLOT_A,           /* Chuyen muc tieu sang Slot B */
          .fw_size      = 00000U,             /* Thay bang kich thuoc thuc cua binary test (byte) */
          .fw_crc32     = 0x12345678U,         /* Thay bang CRC32 thuc cua binary test */
          .fw_version   = 0x00000000U,         /* Vi du v1.0.1 */
          .last_error   = OTA_ERR_NONE
      };

     OTA_Meta_Write(&g_test_meta_slot_b);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if (lora_receive(rx_buf, sizeof(rx_buf), &rx_len, 100U) == LORA_APP_OK)
	          {
	              uint8_t crc_err = 0U;
	              lora_get_crc_error(&crc_err);

	              if ((crc_err == 0U) && AppTest_HandleStartPacket(rx_buf, rx_len))
	              {
	                  /* Da ghi xong magic 0xDEADBEEF + metadata va gui ACK -> goi thang BOOT */
	                  BOOT_Main_Handler();

	                  /* Phong truong hop BOOT_Main_Handler() return (app moi khong hop le) */
	                  while (1) {}
	              }
	          }
	          lora_receive_start();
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
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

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

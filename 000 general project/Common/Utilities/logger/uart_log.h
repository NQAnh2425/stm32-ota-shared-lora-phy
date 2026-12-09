/*
 * uart_log.h
 *
 *  Created on: Dec 4, 2026
 *      Author: Admin
 */

#ifndef UTILITIES_LOGGER_UART_LOG_H_
#define UTILITIES_LOGGER_UART_LOG_H_
#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#define LOG_QUEUE_SIZE      50U

/* Enum định nghĩa các mã sự kiện / mã lỗi */
typedef enum {
    LOG_EVT_NONE = 0,
    LOG_EVT_SYS_BOOT,
    LOG_EVT_LORA_INIT_OK,
    LOG_EVT_LORA_INIT_FAIL,
    LOG_EVT_LORA_TX_TIMEOUT,
    LOG_EVT_LORA_CRC_ERR,
    LOG_EVT_OTA_START,
    LOG_EVT_OTA_FLASH_ERR,
    LOG_EVT_OTA_CRC_MISMATCH,
    LOG_EVT_OTA_SUCCESS,
    LOG_EVT_IWDG_RESET,
    LOG_EVT_MAX
} log_err_code_t;

/* 1 phần tử trong Queue gồm 3 thông số: Timestamp, Mã lỗi, Tham số phụ */
typedef struct {
    uint32_t       timestamp_ms;
    log_err_code_t err_code;
    uint32_t       param;
} log_entry_t;

void AsyncLog_Init(void);
void AsyncLog_Push(log_err_code_t code, uint32_t param);
void AsyncLog_RxByteCallback(uint8_t byte);
void AsyncLog_Process(void);


#endif /* UTILITIES_LOGGER_UART_LOG_H_ */

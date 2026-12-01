#ifndef STM32_LORA_LATENCY_TEST_H
#define STM32_LORA_LATENCY_TEST_H

#include <stdint.h>
#include <stdbool.h>
#include "lora_phy.h"
#include "ota_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STM32_RX_TEST_ITERATIONS    10U

/* Cau truc luu cac moc chu ky DWT de danh gia hieu suat ham api->send() */
typedef struct {
    uint8_t  iter;                  /* 0 cho CMD_START; 1..10 cho CMD_DATA */
    uint8_t  cmd_type;              /* OTA_CMD_START (0x01) hoac OTA_CMD_DATA (0x02) */
    uint16_t rx_frame_index;        /* frame_index nhan duoc */
    uint16_t rx_payload_len;        /* Do dai payload (20 voi START, 128 voi DATA) */
    bool     success;               /* true neu nhan dung goi va api->send() tra ve LORA_OK */
    int32_t  err_step;              /* 0 neu OK, nguoc lai la ma buoc loi/timeout */

    /* Cac moc chu ky DWT goc */
    uint32_t c_rx_setup_start;      /* 1. Bat dau chuyen sang RX & bat ngat DIO0 RX_DONE */
    uint32_t c_wait_cmd_start;      /* 2. Bat dau cho goi tin tu ESP32-S3 */
    uint32_t c_rx_done_irq;         /* 3. Co RX done (ngat EXTI PB9 DIO0 RX_DONE) */
    uint32_t c_fifo_read_done;      /* 4. Doc xong FIFO & xac thuc goi tin */
    uint32_t c_build_ack_start;     /* 5. Bat dau tao frame phan hoi OTA_RESP_ACK (8B) */
    uint32_t c_tx_ack_start;        /* 6. Bat dau goi ham api->send() */
    uint32_t c_dio0_tx_done_hw;     /* 7a. Suon len DIO0 TX_DONE (trigger Logic Analyzer) */
    uint32_t c_send_api_return;     /* 7b. Thoat ham api->send() sau khi polling xong co IRQ */

    /* Thoi gian quy doi (us) de xem nhanh tren Live Expressions / Watch */
    uint32_t us_rx_setup;           /* Moc 1 -> 2 */
    uint32_t us_wait_cmd;           /* Moc 2 -> 3 */
    uint32_t us_fifo_read_parse;    /* Moc 3 -> 4 (doc FIFO qua SPI + parse) */
    uint32_t us_hw_tx_air_time;     /* Moc 6 -> 7a (nap FIFO + phat song phan cung xong) */
    uint32_t us_sw_poll_overhead;   /* Moc 7a -> 7b (do rong xung DIO0: tre polling phan mem) */
    uint32_t us_send_total;         /* Moc 6 -> 7b (tong thoi gian thuc thi ham api->send) */
    uint32_t us_turnaround_time;    /* Moc 3 -> 7b (tong thoi gian STM32 xu ly & phan hoi ACK) */
    uint32_t cyc_send_total;        /* Moc 6 -> 7b (tong chu ky CPU cua ham api->send) */
} stm32_lora_rx_ack_record_t;

/* Bien toan cuc luu ket qua danh gia hieu suat api->send() */
typedef struct {
    bool     test_completed;        /* true khi da chay xong tron ven START + 10 DATA */
    uint32_t sys_core_clock_hz;     /* Tan so CPU (Hz) */
    uint32_t data_ok_count;         /* So goi DATA thanh cong (0 .. 10) */
    uint32_t data_fail_count;       /* So goi DATA loi/timeout */
    uint32_t avg_send_cycles;       /* Chu ky CPU trung binh cua ham api->send() */
    uint32_t avg_send_us;           /* Thoi gian trung binh cua ham api->send() (us) */
    uint32_t avg_poll_overhead_us;  /* Do tre polling trung binh sau TX_DONE (us) */

    stm32_lora_rx_ack_record_t start_record;                        /* Ket qua goi OTA_CMD_START */
    stm32_lora_rx_ack_record_t data_records[STM32_RX_TEST_ITERATIONS]; /* Ket qua 10 goi OTA_CMD_DATA */
} stm32_lora_rx_ack_debug_t;

extern volatile stm32_lora_rx_ack_debug_t g_lora_rx_ack_debug;

/* Goi ham nay trong HAL_GPIO_EXTI_Callback() khi chan PB9 (DIO0) co suon len */
void STM32_LoRa_LatencyTest_Dio0IrqHandler(void);

/* Chay quy trinh day du va danh gia hieu suat api->send() */
void STM32_LoRa_RunFullOtaLatencyTest(const lora_phy_api_t *api,
                                      lora_phy_context_t *ctx,
                                      uint8_t my_node_id);

#ifdef __cplusplus
}
#endif

#endif /* STM32_LORA_LATENCY_TEST_H */

#include "boot_ota.h"
#include "lora.h"
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

/* ================= IN LOG QUA UART1 ================= */
static void BOOT_Log_UART1(const char *fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (len <= 0) return;
    if (len > (int)sizeof(buf)) len = (int)sizeof(buf);

    for (int i = 0; i < len; i++) {
        uint32_t t0 = HAL_GetTick();
        while ((USART1->SR & USART_SR_TXE) == 0U) {
            if ((HAL_GetTick() - t0) > 10U) return;
        }
        USART1->DR = (uint8_t)buf[i];
    }
    while ((USART1->SR & USART_SR_TC) == 0U) {}
}

static const char *BOOT_GetErrorString(uint32_t err) {
    switch (err) {
        case OTA_ERR_PHY_BIND:     return "Loi bind LoRa PHY";
        case OTA_ERR_RX_TIMEOUT:   return "Timeout nhan du lieu OTA";
        case OTA_ERR_FLASH_WRITE:  return "Loi xoa/ghi bo nho Flash";
        case OTA_ERR_CRC_MISMATCH: return "Sai ma kiem tra CRC32 (Chong Brick)";
        case OTA_ERR_INVALID_APP:  return "Hong Vector Table / Stack Pointer (Chong Brick)";
        default:                   return "Loi khong xac dinh";
    }
}

/* ================= WATCHDOG & PHẢN HỒI ================= */
static void BOOT_Watchdog_Init(uint32_t timeout_ms) {
    uint32_t reload = (timeout_ms * 625U) / 1000U;
    if (reload > 0x0FFFU) reload = 0x0FFFU;
    IWDG->KR  = 0x5555U;
    IWDG->PR  = 0x04U;          /* Prescaler /64 (~1.6ms/tick) */
    IWDG->RLR = reload;
    IWDG->KR  = 0xAAAAU;
    IWDG->KR  = 0xCCCCU;
}

static inline void BOOT_Watchdog_Refresh(void) {
    IWDG->KR = 0xAAAAU;
}

static void BOOT_SendResponse(uint8_t resp_code, uint16_t frame_idx, uint8_t err_code) {
    ota_resp_pkt_t resp = {
        .sof             = OTA_PACKET_SOF,
        .status          = resp_code,
        .node_id         = OTA_NODE_ID,
        .ack_frame_index = frame_idx,
        .error_code      = err_code,
        .reserved        = 0U
    };
    lora_send((uint8_t *)&resp, sizeof(resp), 500U);
}

static bool BOOT_IsValidAppImage(uint32_t app_addr) {
    uint32_t app_sp = *(__IO uint32_t *)app_addr;
    return ((app_sp & 0x2FFE0000UL) == 0x20000000UL);
}

/* Lưu mã lỗi vào Metadata và ép reset hệ thống */
static void BOOT_FailAndReset(ota_metadata_t *meta, ota_err_t err) {
    meta->magic_number = OTA_MAGIC_VALUE;
    meta->last_error   = (uint32_t)err;
    OTA_Meta_Write(meta);
    OTA_Reset_Via_IWDG();
}

/* ================= VÒNG LẶP NHẬN DATA ================= */
static ota_err_t BOOT_ReceiveFirmwareLoop(uint32_t target_addr, uint32_t total_size) {
    uint8_t rx_buf[LORA_APP_MAX_PACKET_SIZE];
    uint16_t rx_len = 0U;
    uint32_t bytes_written = 0U;
    uint16_t expected_frame = 0U;
    uint32_t last_rx_tick = HAL_GetTick();

    if (!OTA_Flash_ErasePages(target_addr, SLOT_MAX_SIZE)) {
        return OTA_ERR_FLASH_WRITE;
    }

    lora_receive_start();

    while (bytes_written < total_size) {
        BOOT_Watchdog_Refresh();

        /* Kiểm tra Timeout nhận frame */
        if ((HAL_GetTick() - last_rx_tick) > OTA_FRAME_TIMEOUT_MS) {
            return OTA_ERR_RX_TIMEOUT;
        }

        if (lora_receive(rx_buf, sizeof(rx_buf), &rx_len, 500U) != LORA_APP_OK) {
            lora_receive_start();
            continue;
        }

        uint8_t crc_err = 0U;
        lora_get_crc_error(&crc_err);
        if (crc_err != 0U || rx_len < sizeof(ota_data_pkt_t)) {
            lora_receive_start();
            continue;
        }

        ota_data_pkt_t pkt;
        memcpy(&pkt, rx_buf, sizeof(ota_data_pkt_t));

        if (pkt.sof != OTA_PACKET_SOF ||
            pkt.cmd != OTA_CMD_DATA ||
            pkt.node_id != OTA_NODE_ID ||
            pkt.payload_len == 0U ||
            pkt.payload_len > OTA_CHUNK_SIZE ||
            (pkt.offset % 4U) != 0U ||
            (pkt.offset + pkt.payload_len) > total_size ||
            (pkt.offset + pkt.payload_len) > SLOT_MAX_SIZE) {
            lora_receive_start();
            continue;
        }

        /* Gói gửi lại do ESP32 bị mất ACK trước đó */
        if (pkt.frame_index < expected_frame && pkt.offset < bytes_written) {
            last_rx_tick = HAL_GetTick();
            BOOT_SendResponse(OTA_RESP_ACK, pkt.frame_index, OTA_ERR_NONE);
            lora_receive_start();
            continue;
        }

        /* Đúng frame và offset mong đợi */
        if (pkt.frame_index == expected_frame && pkt.offset == bytes_written) {
            if (!OTA_Flash_WriteChunk(target_addr + pkt.offset, pkt.data, pkt.payload_len)) {
                return OTA_ERR_FLASH_WRITE;
            }

            bytes_written += pkt.payload_len;
            expected_frame++;
            last_rx_tick = HAL_GetTick();

            BOOT_SendResponse(OTA_RESP_ACK, pkt.frame_index, OTA_ERR_NONE);
        }

        if (bytes_written < total_size) {
            lora_receive_start();
        }
    }

    return OTA_ERR_NONE;
}

/* ================= NHẢY SANG APPLICATION ================= */
void BOOT_JumpToApplication(uint32_t app_addr) {
    uint32_t app_sp    = *(__IO uint32_t *)app_addr;
    uint32_t app_reset = *(__IO uint32_t *)(app_addr + 4U);

    if (BOOT_IsValidAppImage(app_addr)) {
        BOOT_Log_UART1("[BOOT] Nhay vao App tai 0x%08lX\r\n", app_addr);
        __disable_irq();
        HAL_RCC_DeInit();
        HAL_DeInit();

        SysTick->CTRL = 0U;
        SysTick->LOAD = 0U;
        SysTick->VAL  = 0U;

        SCB->VTOR = app_addr;
        __set_MSP(app_sp);
        __enable_irq();

        ((void (*)(void))app_reset)();
    } else {
        BOOT_Log_UART1("[BOOT][CRIT] App tai 0x%08lX khong hop le!\r\n", app_addr);
    }
    //while(1)
}

/* ================= LUỒNG ĐIỀU PHỐI CHÍNH ================= */
void BOOT_Main_Handler(void) {
    ota_metadata_t meta;
    OTA_Meta_Read(&meta);

    if (meta.active_slot != OTA_SLOT_A && meta.active_slot != OTA_SLOT_B) {
        meta.active_slot = OTA_SLOT_A;
    }

    uint32_t old_app_addr = (meta.active_slot == OTA_SLOT_A) ? SLOT_A_ADDR : SLOT_B_ADDR;
    uint32_t new_app_addr = (meta.active_slot == OTA_SLOT_A) ? SLOT_B_ADDR : SLOT_A_ADDR;

    /* 1. Khởi động bình thường (không có cờ OTA) -> Vào thẳng App hiện tại */
    if (meta.magic_number != OTA_MAGIC_VALUE) {
        __HAL_RCC_CLEAR_RESET_FLAGS();
        BOOT_JumpToApplication(old_app_addr);
 //       while (1);
// todo: remove after debug
        return;
    }

    /* 2. Kiểm tra xem lần reset này có phải do OTA bị lỗi / timeout trước đó không */
    bool is_iwdg_reset = (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET);
    __HAL_RCC_CLEAR_RESET_FLAGS();

    /* Lưu ý: Khi App gọi OTA_Reset_Via_IWDG() để bắt đầu OTA, meta.last_error == OTA_ERR_NONE.
       Chỉ coi là lỗi sau reset nếu meta.last_error != OTA_ERR_NONE (lỗi chủ động reset)
       HOẶC IWDG reset xảy ra khi Bootloader đang nhận dở (được đánh dấu cờ đang nhận). */
    if (meta.last_error != OTA_ERR_NONE) {
        uint8_t err_code = (uint8_t)meta.last_error;

        /* In mã lỗi ra UART1 */
        BOOT_Log_UART1("\r\n[OTA][FAIL] Phat hien loi sau Reset! Ma loi: 0x%02X (%s)\r\n",
                       err_code, BOOT_GetErrorString(err_code));

        /* Xóa MAGIC_NUMBER và reset trạng thái lỗi */
        meta.magic_number = 0xFFFFFFFFUL;
        meta.last_error   = OTA_ERR_NONE;
        OTA_Meta_Write(&meta);

        /* Gửi bản tin OTA thất bại (NACK + mã lỗi) về ESP32-S3 */
        if (lora_bind_phy(false) == LORA_APP_OK) {
            BOOT_SendResponse(OTA_RESP_NACK, 0xFFFFU, err_code);
            HAL_Delay(20U);
        }

        /* Quay về chạy Application cũ */
        BOOT_Log_UART1("[OTA][ROLLBACK] Khoi phuc App cu tai 0x%08lX\r\n", old_app_addr);
        BOOT_JumpToApplication(old_app_addr);
        while (1);
    }

    /* 3. Bắt đầu quá trình nhận OTA mới */
    (void)is_iwdg_reset;
    BOOT_Log_UART1("\r\n[OTA] Bat dau nhan firmware moi vao 0x%08lX...\r\n", new_app_addr);

    /* Đặt sẵn last_error = OTA_ERR_RX_TIMEOUT phòng trường hợp chip bị treo cứng và IWDG tự reset */
    meta.last_error = OTA_ERR_RX_TIMEOUT;
    OTA_Meta_Write(&meta);

    BOOT_Watchdog_Init(5000U);

    if (lora_bind_phy(false) != LORA_APP_OK) {
        BOOT_FailAndReset(&meta, OTA_ERR_PHY_BIND);
    }
    lora_set_payload_crc(1U);

    /* Nhận các gói 128 byte */
    ota_err_t status = BOOT_ReceiveFirmwareLoop(new_app_addr, meta.fw_size);
    if (status != OTA_ERR_NONE) {
        BOOT_FailAndReset(&meta, status);
    }

    BOOT_Watchdog_Refresh();

    /* Kiểm tra toàn vẹn CRC32 & Vector Table (Chống Brick) */
    uint32_t calc_crc = OTA_Calc_CRC32(new_app_addr, meta.fw_size);
    if (calc_crc != meta.fw_crc32) {
        BOOT_FailAndReset(&meta, OTA_ERR_CRC_MISMATCH);
    }
    if (!BOOT_IsValidAppImage(new_app_addr)) {
        BOOT_FailAndReset(&meta, OTA_ERR_INVALID_APP);
    }

    /* 4. Thành công: Xóa MAGIC, đảo active_slot, gửi ACK và nhảy vào App mới */
    BOOT_Log_UART1("[OTA][SUCCESS] Nap thanh cong! Kich hoat App moi tai 0x%08lX\r\n", new_app_addr);
    meta.magic_number = 0xFFFFFFFFUL;
    meta.active_slot  = (meta.active_slot == OTA_SLOT_A) ? OTA_SLOT_B : OTA_SLOT_A;
    meta.last_error   = OTA_ERR_NONE;
    OTA_Meta_Write(&meta);

    BOOT_SendResponse(OTA_RESP_ACK, 0xFFFFU, OTA_ERR_NONE);
    HAL_Delay(20U);
    BOOT_JumpToApplication(new_app_addr);

}

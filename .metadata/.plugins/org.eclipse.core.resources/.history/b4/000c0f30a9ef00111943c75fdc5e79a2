/*
 * app_ota.c
 *
 * Xử lý nhận lệnh OTA_CMD_START từ ESP32-S3 và nhúng Image Header cho Application
 */

#include "app_ota.h"
#include "app_version.h"
#include "lora.h"
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>

/* ================= NHÚNG IMAGE HEADER VÀO OFFSET 0x140 ================= */
__attribute__((section(".fw_header"), used))
const fw_image_header_t g_fw_header = {
    .image_magic = FW_IMAGE_MAGIC,
    .fw_version  = APP_FW_VERSION,
    .fw_size     = 0xFFFFFFFFUL,    /* Điền tự động bởi script post-build */
    .fw_crc32    = 0xFFFFFFFFUL     /* Điền tự động bởi script post-build */
};

/* ================= HÀM HỖ TRỢ ================= */
static void APP_OTA_SendResponse(uint8_t status, uint8_t err_code) {
    ota_resp_pkt_t resp = {
        .sof             = OTA_PACKET_SOF,
        .status          = status,
        .node_id         = OTA_NODE_ID,
        .ack_frame_index = 0xFFFFU,
        .error_code      = err_code,
        .reserved        = 0U
    };
    lora_send((uint8_t *)&resp, sizeof(resp), 500U);
}

/* Lấy giá trị phiên bản 32-bit đang chạy */
uint32_t APP_OTA_GetVersionRaw(void) {
    return g_fw_header.fw_version;
}

/* Xuất chuỗi phiên bản dễ đọc (VD: "v1.0.0-b0") */
void APP_OTA_GetVersionString(char *out_buf, size_t buf_size) {
    if (out_buf == NULL || buf_size == 0U) return;
    uint32_t v = g_fw_header.fw_version;
    snprintf(out_buf, buf_size, "v%lu.%lu.%lu-b%lu",
             FW_VER_MAJOR(v), FW_VER_MINOR(v),
             FW_VER_PATCH(v), FW_VER_BUILD(v));
}

/* Kiểm tra điều kiện phiên bản trước khi cho phép OTA */
static bool APP_OTA_IsVersionAllowed(uint32_t new_ver) {
#if (APP_ENABLE_ANTI_ROLLBACK == 1U)
    /* Chỉ cho phép khi phiên bản mới lớn hơn phiên bản đang chạy */
    return (new_ver > g_fw_header.fw_version);
#else
    /* Chế độ debug: cho phép nạp lại cùng phiên bản hoặc hạ cấp */
    return (new_ver != 0U && new_ver != 0xFFFFFFFFUL);
#endif
}

/* ================= KHỞI TẠO & POLLING OTA ================= */
void APP_OTA_Init(void) {
    /* Đảm bảo đã bind lớp lora_phy và đưa module vào chế độ nhận */
    // todo: set true when debug complete
    lora_bind_phy(false);
    lora_set_payload_crc(1U);
    lora_receive_start();
}

void APP_OTA_Poll(void) {
    uint8_t rx_buf[LORA_APP_MAX_PACKET_SIZE];
    uint16_t rx_len = 0U;

    /* Kiểm tra gói tin tới */
    if (lora_receive(rx_buf, sizeof(rx_buf), &rx_len, 500U) != LORA_APP_OK) {
        return;
    }

    uint8_t crc_err = 0U;
    lora_get_crc_error(&crc_err);
    if (crc_err != 0U || rx_len < sizeof(ota_cmd_start_pkt_t)) {
        lora_receive_start();
        return;
    }

    ota_cmd_start_pkt_t cmd_pkt;
    memcpy(&cmd_pkt, rx_buf, sizeof(ota_cmd_start_pkt_t));

    if (cmd_pkt.sof != OTA_PACKET_SOF ||
        cmd_pkt.cmd != OTA_CMD_START ||
        cmd_pkt.node_id != OTA_NODE_ID) {
        lora_receive_start();
        return;
    }

    /* 1. Kiểm tra kích thước firmware hợp lệ (lớn hơn Header và không vượt quá 19 KB) */
    if (cmd_pkt.fw_size <= (FW_HEADER_OFFSET + sizeof(fw_image_header_t)) ||
        cmd_pkt.fw_size > SLOT_MAX_SIZE) {
        APP_OTA_SendResponse(OTA_RESP_NACK, OTA_ERR_INVALID_APP);
        lora_receive_start();
        return;
    }

    /* 2. Kiểm tra điều kiện phiên bản (Chống nạp trùng / hạ cấp) */
    if (!APP_OTA_IsVersionAllowed(cmd_pkt.fw_version)) {
        APP_OTA_SendResponse(OTA_RESP_NACK, OTA_ERR_INVALID_VERSION);
        lora_receive_start();
        return;
    }

    /* 3. Đọc metadata hiện tại để giữ nguyên active_slot đang chạy */
    ota_metadata_t meta;
    OTA_Meta_Read(&meta);
    if (meta.active_slot != OTA_SLOT_A && meta.active_slot != OTA_SLOT_B) {
        meta.active_slot = OTA_SLOT_A;  /* Mặc định lần đầu chạy ở Slot A */
    }

    /* 4. Ghi thông tin bản cập nhật mới vào Metadata (Bootloader sẽ tự xóa Flash target_addr) */
    meta.magic_number = OTA_MAGIC_VALUE;
    meta.fw_size      = cmd_pkt.fw_size;
    meta.fw_crc32     = cmd_pkt.fw_crc32;
    meta.fw_version   = cmd_pkt.fw_version;
    meta.last_error   = OTA_ERR_NONE;   /* Bắt buộc xóa lỗi cũ để Bootloader không Rollback nhầm */

    if (OTA_Meta_Write(&meta)) {
        /* Phản hồi ACK sẵn sàng vào Bootloader */
        APP_OTA_SendResponse(OTA_RESP_ACK, OTA_ERR_NONE);
        HAL_Delay(20U);

        /* Reset bằng IWDG để nhảy vào Bootloader */
        OTA_Reset_Via_IWDG();
    } else {
        APP_OTA_SendResponse(OTA_RESP_NACK, OTA_ERR_FLASH_WRITE);
        lora_receive_start();
    }
}

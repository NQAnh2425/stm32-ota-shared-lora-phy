/*
 * app_ota.c
 *
 * Xử lý nhận lệnh OTA_CMD_START từ ESP32-S3 và nhúng Image Header cho Application
 */

#include "app_ota.h"
#include "app_version.h"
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


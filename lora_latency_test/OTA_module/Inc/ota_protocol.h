/*
 * ota_protocol.h
 *
 * Bản đồ địa chỉ Flash, định nghĩa gói tin, struct Metadata
 *
 */

#ifndef INC_OTA_PROTOCOL_H_
#define INC_OTA_PROTOCOL_H_

#include <stdint.h>
#include <stdbool.h>




/* ================= PHÂN VÙNG BỘ NHỚ FLASH ================= */
#define FLASH_PAGE_SIZE_BYTES   0x00000400UL    /* 1 KB / page trên STM32F103 */
#define BOOTLOADER_ADDR         0x08000000UL    /* 16 KB: 0x08000000 - 0x08003FFF */
#define LORA_PHY_ADDR           0x08004000UL    /* 8 KB:  0x08004000 - 0x08005FFF */
#define SLOT_A_ADDR             0x08006000UL    /* 20 KB: 0x08006000 - 0x0800AFFF */
#define SLOT_B_ADDR             0x0800B000UL    /* 19 KB: 0x0800B000 - 0x0800FBFF */
#define METADATA_ADDR           0x0800FC00UL    /* 1 KB:  0x0800FC00 - 0x0800FFFF */

/* Giới hạn kích thước tối đa mỗi bản firmware (lấy theo slot nhỏ hơn là 19 KB) */
#define SLOT_A_MAX_SIZE         0x00005000UL    /* 20 KB = 20480 bytes */
#define SLOT_B_MAX_SIZE         0x00004C00UL    /* 19 KB = 19456 bytes */
#define SLOT_MAX_SIZE           SLOT_B_MAX_SIZE /* Đảm bảo mọi file .bin đều nạp vừa cả 2 slot */

/* ================= CẤU HÌNH GIAO THỨC OTA ================= */
#define OTA_MAGIC_VALUE         0xDEADBEEFUL    /*[cite: 1] */
#define OTA_SLOT_A              0x00000000UL    /*[cite: 1] */
#define OTA_SLOT_B              0x00000001UL    /*[cite: 1] */

#define OTA_PACKET_SOF          0xAA55U
#define OTA_CMD_START           0x01U
#define OTA_CMD_DATA            0x02U
#define OTA_RESP_ACK            0x06U           /*[cite: 1] */
#define OTA_RESP_NACK           0x15U           /*[cite: 1] */

#define OTA_CHUNK_SIZE          128U            /*[cite: 1] */
#define OTA_NODE_ID             0x01U

#define OTA_FRAME_TIMEOUT_MS    3000U   /* Timeout tối đa giữa 2 gói tin */

/* Mã lỗi của quá trình FOTA */
typedef enum {
    OTA_ERR_NONE            = 0x00U,
    OTA_ERR_PHY_BIND        = 0x01U,    /* Lỗi ánh xạ lora_phy tại 0x08004000 */
    OTA_ERR_RX_TIMEOUT      = 0x02U,    /* Timeout chờ dữ liệu (IWDG hoặc Soft Timeout) */
    OTA_ERR_FLASH_WRITE     = 0x03U,    /* Lỗi xóa/ghi Flash nội */
    OTA_ERR_CRC_MISMATCH    = 0x04U,    /* Sai CRC32 toàn bộ firmware mới */
    OTA_ERR_INVALID_APP     = 0x05U     /* Hỏng Vector Table / Stack Pointer (Brick) */
} ota_err_t;

/* Metadata */
typedef struct __attribute__((packed)) {
    uint32_t magic_number;      /* 0xDEADBEEF: Đang OTA; 0xFFFFFFFF: Chạy bình thường */
    uint32_t active_slot;       /* OTA_SLOT_A hoặc OTA_SLOT_B */
    uint32_t fw_size;           /* Tổng kích thước firmware mới (byte) */
    uint32_t fw_crc32;          /* Mã CRC32 toàn cục */
    uint32_t fw_version;        /* Phiên bản firmware */
    uint32_t last_error;        /* Lưu mã lỗi ota_err_t trước khi reset */
} ota_metadata_t;


/* ================= Định nghĩa cấu trúc các gói tin (frame) ================= */

/* Cấu trúc gói tin yêu cầu cập nhật firmware */
typedef struct {
    uint16_t sof;               /* 0xAA55 */
    uint8_t  cmd;               /* OTA_CMD_START */
    uint8_t  node_id;           /* ID của STM32 */
    uint32_t fw_size;           /* Kích thước file .bin */
    uint32_t fw_crc32;          /* CRC32 toàn bộ file */
    uint32_t fw_version;        /* Phiên bản */
    uint16_t total_frames;      /* Tổng số gói 128 byte */
    uint16_t reserved;          /* Đệm đủ bội số 4 byte */
} ota_cmd_start_pkt_t;

/* Cấu trúc gói tin data */
typedef struct {
    uint16_t sof;               /* 0xAA55 */
    uint8_t  cmd;               /* OTA_CMD_DATA */
    uint8_t  node_id;           /* ID của STM32 */
    uint32_t offset;            /* Vị trí byte tương đối so với đầu firmware (0, 128, 256...) */
    uint16_t frame_index;       /* Thứ tự frame: 0 .. total_frames - 1 */
    uint16_t payload_len;       /* Số byte hợp lệ trong data[] (thường là 128) */
    uint8_t  data[OTA_CHUNK_SIZE];
} ota_data_pkt_t;

/* Gói phản hồi từ STM32 gửi về ESP32-S3 (kèm mã lỗi khi NACK) */
typedef struct {
    uint16_t sof;               /* 0xAA55 */
    uint8_t  status;            /* OTA_RESP_ACK hoặc OTA_RESP_NACK */
    uint8_t  node_id;           /* ID của STM32 */
    uint16_t ack_frame_index;   /* Số thứ tự frame (0xFFFF nếu là kết quả cuối) */
    uint8_t  error_code;        /* Mã lỗi ota_err_t (0x00 nếu ACK) */
    uint8_t  reserved;
} ota_resp_pkt_t;


#endif /* INC_OTA_PROTOCOL_H_ */

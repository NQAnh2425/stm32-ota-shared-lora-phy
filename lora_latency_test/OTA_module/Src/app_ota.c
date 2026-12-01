/*
 * app_ota.c
 *
 *  Created on: Nov 25, 2026
 *      Author: Admin
 */
#include "app_ota.h"
#include "lora.h"
#include "stm32f1xx_hal.h"
#include <string.h>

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

    /* Kiểm tra gói tin tới (non-blocking / timeout ngắn 10ms) */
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

    /* Kiểm tra kích thước firmware không vượt quá 20 KB[cite: 1] */
    if (cmd_pkt.fw_size == 0U || cmd_pkt.fw_size > SLOT_MAX_SIZE) {
        ota_resp_pkt_t nack = { OTA_PACKET_SOF, OTA_RESP_NACK, OTA_NODE_ID, 0xFFFFU, 0U };
        lora_send((uint8_t *)&nack, sizeof(nack), 500U);
        lora_receive_start();
        return;
    }

    /* Đọc metadata hiện tại để xác định slot dự phòng cần nạp */
    ota_metadata_t meta;
    OTA_Meta_Read(&meta);
    if (meta.active_slot != OTA_SLOT_A && meta.active_slot != OTA_SLOT_B) {
        meta.active_slot = OTA_SLOT_A; /* Mặc định lần đầu chạy ở Slot A */
    }

    uint32_t target_addr = (meta.active_slot == OTA_SLOT_A) ? SLOT_B_ADDR : SLOT_A_ADDR;

    /* Bước 3 & 4: Ghi MAGIC_NUMBER vào Metadata và xóa trước phân vùng Slot mới[cite: 1] */
    meta.magic_number = OTA_MAGIC_VALUE;
    meta.fw_size      = cmd_pkt.fw_size;
    meta.fw_crc32     = cmd_pkt.fw_crc32;
    meta.fw_version   = cmd_pkt.fw_version;

    if (OTA_Meta_Write(&meta) && OTA_Flash_ErasePages(target_addr, SLOT_MAX_SIZE)) {
        /* Phản hồi ACK sẵn sàng vào Bootloader */
        ota_resp_pkt_t ack = { OTA_PACKET_SOF, OTA_RESP_ACK, OTA_NODE_ID, 0xFFFFU, 0U };
        lora_send((uint8_t *)&ack, sizeof(ack), 700U);
//        HAL_Delay(300);
//        lora_send((uint8_t *)&ack, sizeof(ack), 700U);

        /* Bước 5: Reset bằng IWDG để nhảy vào Bootloader[cite: 1] */
        OTA_Reset_Via_IWDG();
    } else {
        ota_resp_pkt_t nack = { OTA_PACKET_SOF, OTA_RESP_NACK, OTA_NODE_ID, 0xFFFFU, 0U };
        lora_send((uint8_t *)&nack, sizeof(nack), 500U);
        lora_receive_start();
    }
}


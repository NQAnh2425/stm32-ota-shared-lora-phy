/*
 * ota_common.c
 *
 *  Created on: Nov 25, 2026
 *      Author: Admin
 */

#include "ota_common.h"
#include "stm32f1xx_hal.h"
#include <string.h>


bool OTA_Flash_ErasePages(uint32_t start_addr, uint32_t size) {
    if (size == 0U || (start_addr % FLASH_PAGE_SIZE_BYTES) != 0U) {
        return false;
    }

    uint32_t num_pages = (size + FLASH_PAGE_SIZE_BYTES - 1U) / FLASH_PAGE_SIZE_BYTES;
    FLASH_EraseInitTypeDef erase_init = {0};
    uint32_t page_error = 0U;

    erase_init.TypeErase   = FLASH_TYPEERASE_PAGES;
    erase_init.PageAddress = start_addr;
    erase_init.NbPages     = num_pages;

    HAL_FLASH_Unlock();
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&erase_init, &page_error);
    HAL_FLASH_Lock();

    return (status == HAL_OK);
}

bool OTA_Flash_WriteChunk(uint32_t addr, const uint8_t *data, uint16_t len) {
    if (data == NULL || len == 0U || (addr % 4U) != 0U) {
        return false;
    }

    HAL_FLASH_Unlock();
    for (uint16_t i = 0U; i < len; i += 4U) {
        uint32_t word = 0xFFFFFFFFUL;
        uint16_t remain = len - i;
        uint16_t copy_bytes = (remain >= 4U) ? 4U : remain;

        memcpy(&word, &data[i], copy_bytes);

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, addr + i, word) != HAL_OK) {
            HAL_FLASH_Lock();
            return false;
        }
        /* Đọc đối chiếu lại sau khi ghi[cite: 1] */
        if (*(__IO uint32_t *)(addr + i) != word) {
            HAL_FLASH_Lock();
            return false;
        }
    }
    HAL_FLASH_Lock();
    return true;
}

void OTA_Meta_Read(ota_metadata_t *meta) {
    if (meta != NULL) {
        memcpy(meta, (const void *)METADATA_ADDR, sizeof(ota_metadata_t));
    }
}

bool OTA_Meta_Write(const ota_metadata_t *meta) {
    if (meta == NULL) {
        return false;
    }
    if (!OTA_Flash_ErasePages(METADATA_ADDR, FLASH_PAGE_SIZE_BYTES)) {
        return false;
    }
    return OTA_Flash_WriteChunk(METADATA_ADDR, (const uint8_t *)meta, sizeof(ota_metadata_t));
}

bool OTA_Meta_ClearMagic(void) {
    ota_metadata_t meta;
    OTA_Meta_Read(&meta);
    meta.magic_number = 0xFFFFFFFFUL;
    return OTA_Meta_Write(&meta);
}

/* Tính CRC-32/ISO-HDLC (reflected, poly 0xEDB88320) khớp zlib.crc32() của Python,
 * chỉ trung hòa 4 byte trường fw_crc32 (0x14C..0x14F) thành 0xFFFFFFFFU
 * và giữ nguyên fw_size tại 0x148..0x14B. */
uint32_t OTA_Calc_CRC32(uint32_t start_addr, uint32_t len) {
    uint32_t crc = 0xFFFFFFFFUL;
    const uint8_t *ptr = (const uint8_t *)start_addr;

    const uint32_t crc_off_start = FW_HEADER_OFFSET + (uint32_t)offsetof(fw_image_header_t, fw_crc32);
    const uint32_t crc_off_end   = crc_off_start + (uint32_t)sizeof(((fw_image_header_t *)0)->fw_crc32);

    for (uint32_t i = 0U; i < len; i++) {
        uint8_t byte_val = ptr[i];

        if ((i >= crc_off_start) && (i < crc_off_end)) {
            byte_val = 0xFFU;
        }

        crc ^= (uint32_t)byte_val;
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            uint32_t mask = -(crc & 1UL);
            crc = (crc >> 1) ^ (0xEDB88320UL & mask);
        }
    }

    return ~crc;
}

void OTA_Reset_Via_IWDG(void) {
    /* Kích hoạt IWDG với LSI ~40kHz, Prescaler = 4 (10kHz), Reload = 10 (~1ms) -> Reset cứng toàn chip */
    __disable_irq();
    IWDG->KR = 0x5555U;     /* Mở khóa ghi thanh ghi PR và RLR */
    IWDG->PR = 0x00U;       /* Prescaler /4 */
    IWDG->RLR = 10U;        /* Đếm ngược ~1ms */
    IWDG->KR = 0xCCCCU;     /* Bắt đầu chạy IWDG */
    while (1) {
        /* Chờ IWDG tràn và reset vi điều khiển */
    }
}

/*
 * ota_common.h
 *
 * Khai báo các nguyên mẫu hàm giao tiếp với Flash, Metadata, tính toán CRC32, cấu hình IWDG Reset
 */

#ifndef INC_OTA_COMMON_H_
#define INC_OTA_COMMON_H_

#include "ota_protocol.h"


bool     OTA_Flash_ErasePages(uint32_t start_addr, uint32_t size);
bool     OTA_Flash_WriteChunk(uint32_t addr, const uint8_t *data, uint16_t len);
void     OTA_Meta_Read(ota_metadata_t *meta);
bool     OTA_Meta_Write(const ota_metadata_t *meta);
bool     OTA_Meta_ClearMagic(void);
uint32_t OTA_Calc_CRC32(uint32_t start_addr, uint32_t len);
void     OTA_Reset_Via_IWDG(void);



#endif /* INC_OTA_COMMON_H_ */

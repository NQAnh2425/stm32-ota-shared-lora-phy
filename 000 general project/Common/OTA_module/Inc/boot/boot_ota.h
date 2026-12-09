/*
 * boot_ota.h
 *
 * API xử lý nhận firmware và nhảy App phía Bootloader
 */

#ifndef INC_BOOT_OTA_H_
#define INC_BOOT_OTA_H_

#include "ota_common.h"


void BOOT_Main_Handler(void);
void BOOT_JumpToApplication(uint32_t app_addr);

#endif /* INC_BOOT_OTA_H_ */

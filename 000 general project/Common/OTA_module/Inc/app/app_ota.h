/*
 * app_ota.h
 *
 * API lắng nghe lệnh OTA phía Application
 *
 */

#ifndef INC_APP_OTA_H_
#define INC_APP_OTA_H_

#include "ota_common.h"
#include "stddef.h"

void APP_OTA_Init(void);
void APP_OTA_Poll(void);
uint32_t APP_OTA_GetVersionRaw(void);
void     APP_OTA_GetVersionString(char *out_buf, size_t buf_size);

#endif /* INC_APP_OTA_H_ */

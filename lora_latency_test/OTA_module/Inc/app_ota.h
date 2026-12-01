/*
 * app_ota.h
 *
 * API lắng nghe lệnh OTA phía Application
 *
 */

#ifndef INC_APP_OTA_H_
#define INC_APP_OTA_H_

#include "ota_common.h"

void APP_OTA_Init(void);
void APP_OTA_Poll(void);

#endif /* INC_APP_OTA_H_ */

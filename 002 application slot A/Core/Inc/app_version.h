/*
 * app_version.h chứa firmware version
 *
 *  Created on: Dec 1, 2026
 *      Author: Admin
 */


#ifndef INC_APP_VERSION_H_
#define INC_APP_VERSION_H_

#include "ota_protocol.h"

/* Thay đổi thông số phiên bản tại đây trước khi Build */
#define APP_VER_MAJOR           1U
#define APP_VER_MINOR           0U
#define APP_VER_PATCH           0U
#define APP_VER_BUILD           2U      /* 0: Release, 1..255: Beta/RC */

/* Giá trị 32-bit tự động tính toán (VD: 0x01000000UL) */
#define APP_FW_VERSION          FW_VER_MAKE(APP_VER_MAJOR, \
                                            APP_VER_MINOR, \
                                            APP_VER_PATCH, \
                                            APP_VER_BUILD)

/* Bật = 1: Chặn nạp trùng hoặc hạ cấp phiên bản; Bật = 0: Cho phép nạp tự do khi debug */
#define APP_ENABLE_ANTI_ROLLBACK    1U


#endif /* INC_APP_VERSION_H_ */

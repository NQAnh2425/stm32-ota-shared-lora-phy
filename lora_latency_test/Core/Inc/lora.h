#ifndef INC_LORA_H_
#define INC_LORA_H_

#include <stdint.h>
#include <stdbool.h>
#include "lora_phy.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LORA_APP_MAX_PACKET_SIZE        (256U)

/* Ma trang thai lop ung dung (tach biet voi LORA_OK = 200 cua lora_phy.h) */
typedef enum {
    LORA_APP_OK = 0,
    LORA_APP_ERR_INVALID_PARAM,         /* Tham so truyen vao NULL hoac khong hop le */
    LORA_APP_ERR_INVALID_MAGIC,         /* Sai Magic Number tai 0x08004000 */
    LORA_APP_ERR_ABI_MISMATCH,          /* Khong tuong thich phien ban ABI */
    LORA_APP_ERR_INVALID_IMAGE,         /* Loi kich thuoc hoac sai CRC32 */
    LORA_APP_ERR_INVALID_API_TABLE,     /* Bang con tro ham sai kich thuoc hoac dia chi */
    LORA_APP_ERR_NOT_READY,             /* Chua bind/init thanh cong lop PHY */
    LORA_APP_ERR_PHY_FAIL               /* Lop PHY tra ve ma loi != LORA_OK (200) */
} lora_app_status_t;

/* Kiem tra toan ven (Magic, ABI, Size, CRC32) va anh xa bang API */
lora_app_status_t lora_bind_phy(bool verify_crc);

/* Khoi tao & dieu khien che do */
lora_app_status_t lora_init(const lora_phy_config_t *config);
lora_app_status_t lora_reset(void);
lora_app_status_t lora_set_mode(uint8_t mode);

/* Truy xuat thanh ghi truc tiep */
lora_app_status_t lora_read_regs(uint8_t address, uint8_t *data, uint16_t length);
lora_app_status_t lora_write_regs(uint8_t address, const uint8_t *data, uint16_t length);

/* Truyen / Nhan goi tin */
lora_app_status_t lora_send(const uint8_t *data, uint16_t length, uint32_t timeout_ms);
lora_app_status_t lora_receive_start(void);
lora_app_status_t lora_receive(uint8_t *data, uint16_t capacity,
                               uint16_t *received_length, uint32_t timeout_ms);

/* Tien ich & trang thai song */
lora_app_status_t lora_get_rssi(int16_t *rssi_dbm);
lora_app_status_t lora_set_payload_crc(uint8_t enable);
lora_app_status_t lora_get_crc_error(uint8_t *crc_error);
lora_app_status_t lora_set_dio0_irq(uint8_t irq_mode);
lora_app_status_t lora_get_irq_flags(uint8_t *irq_flags);
lora_app_status_t lora_cad_scan(uint8_t *channel_detected, uint32_t timeout_ms);

/* Truy xuat context & ma loi chi tiet tu lop PHY (200, 404, 413, 503) */
int32_t lora_get_last_phy_status(void);
const lora_phy_context_t *lora_get_context(void);
const lora_phy_api_t *lora_get_phy_api(void);

#ifdef LORA_PHY_TEST_API
lora_app_status_t lora_test_led(uint8_t state);
lora_app_status_t lora_test_blink(uint32_t count);
lora_app_status_t lora_test_value(uint32_t *out_val);
#endif

#ifdef __cplusplus
}
#endif

#endif /* INC_LORA_H_ */

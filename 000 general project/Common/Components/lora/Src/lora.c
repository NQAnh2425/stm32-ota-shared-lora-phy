#include "lora.h"
#include <string.h>

/* Con tro toi bang API tai 0x08004020 sau khi da xac thuc */
static const lora_phy_api_t *s_phy_api = NULL;

/* Context va bo dem FIFO cap phat tinh cho lop PHY stateless */
static uint8_t s_tx_buf[LORA_APP_MAX_PACKET_SIZE];
static uint8_t s_rx_buf[LORA_APP_MAX_PACKET_SIZE];

lora_phy_context_t s_ctx = {
    .current_mode = SLEEP_MODE,
    .last_status  = LORA_UNAVAILABLE,
    .data_tx      = s_tx_buf,
    .tx_buf_size  = LORA_APP_MAX_PACKET_SIZE,
    .tx_len       = 0U,
    .data_rx      = s_rx_buf,
    .rx_buf_size  = LORA_APP_MAX_PACKET_SIZE,
    .rx_len       = 0U,
};

/* Kiem tra con tro ham nam trong vung Flash PHY va co bit Thumb (bit 0 = 1) */
static bool lora_is_valid_phy_fn(uintptr_t fn_addr)
{
    const uintptr_t flash_start = (uintptr_t)LORA_PHY_FLASH_BASE + LORA_PHY_API_OFFSET;
    const uintptr_t flash_end   = (uintptr_t)LORA_PHY_FLASH_BASE + LORA_PHY_RESERVED_SIZE;

    return ((fn_addr & 1U) != 0U) &&
           (fn_addr >= flash_start) &&
           (fn_addr < flash_end);
}

/* Tinh CRC32 chuan (Ethernet/zlib polynomial 0xEDB88320) */
static uint32_t lora_calc_crc32(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFUL;
    for (uint32_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 1UL) != 0UL) {
                crc = (crc >> 1) ^ 0xEDB88320UL;
            } else {
                crc >>= 1;
            }
        }
    }
    return ~crc;
}

lora_app_status_t lora_bind_phy(bool verify_crc)
{
    s_phy_api = NULL;

    const lora_phy_metadata_t *meta = LORA_PHY_METADATA;

    /* 1. Kiem tra Magic Number (0x4C505859 - "LPXY") */
    if (meta->magic != LORA_PHY_MAGIC) {
        return LORA_APP_ERR_INVALID_MAGIC;
    }

    /* 2. Kiem tra phien ban ABI */
    if ((meta->abi_major != LORA_PHY_ABI_MAJOR) ||
        (meta->abi_minor < LORA_PHY_ABI_MINOR)) {
        return LORA_APP_ERR_ABI_MISMATCH;
    }

    /* 3. Kiem tra vi tri bang API */
    if ((meta->api_offset < sizeof(lora_phy_metadata_t)) ||
        (meta->api_offset >= LORA_PHY_RESERVED_SIZE)) {
        return LORA_APP_ERR_INVALID_IMAGE;
    }

    if (verify_crc) {
        if ((meta->image_size <= meta->api_offset) ||
            (meta->image_size > LORA_PHY_RESERVED_SIZE)) {
            return LORA_APP_ERR_INVALID_IMAGE;
        }

        const uint8_t *payload_ptr = (const uint8_t *)(LORA_PHY_FLASH_BASE + meta->api_offset);
        uint32_t payload_len = meta->image_size - meta->api_offset;
        if (lora_calc_crc32(payload_ptr, payload_len) != meta->crc32) {
            return LORA_APP_ERR_INVALID_IMAGE;
        }
    }

    /* 4. Anh xa va xac thuc bang con tro ham API */
    const lora_phy_api_t *api = (const lora_phy_api_t *)(LORA_PHY_FLASH_BASE + meta->api_offset);

    if ((api->table_size < sizeof(lora_phy_api_t)) ||
        (api->abi_major != LORA_PHY_ABI_MAJOR)) {
        return LORA_APP_ERR_INVALID_API_TABLE;
    }

    if (!lora_is_valid_phy_fn((uintptr_t)api->reset) ||
        !lora_is_valid_phy_fn((uintptr_t)api->init) ||
        !lora_is_valid_phy_fn((uintptr_t)api->set_mode) ||
        !lora_is_valid_phy_fn((uintptr_t)api->send) ||
        !lora_is_valid_phy_fn((uintptr_t)api->receive_start) ||
        !lora_is_valid_phy_fn((uintptr_t)api->receive)) {
        return LORA_APP_ERR_INVALID_API_TABLE;
    }

    s_phy_api = api;
    return LORA_APP_OK;
}

lora_app_status_t lora_init(const lora_phy_config_t *config)
{
    if (config == NULL) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    if (s_phy_api == NULL) {
        lora_app_status_t st = lora_bind_phy(false);
        if (st != LORA_APP_OK) {
            return st;
        }
    }

    memset(s_tx_buf, 0, sizeof(s_tx_buf));
    memset(s_rx_buf, 0, sizeof(s_rx_buf));
    s_ctx.current_mode = SLEEP_MODE;
    s_ctx.last_status  = LORA_UNAVAILABLE;
    s_ctx.data_tx      = s_tx_buf;
    s_ctx.tx_buf_size  = LORA_APP_MAX_PACKET_SIZE;
    s_ctx.tx_len       = 0U;
    s_ctx.data_rx      = s_rx_buf;
    s_ctx.rx_buf_size  = LORA_APP_MAX_PACKET_SIZE;
    s_ctx.rx_len       = 0U;

    int32_t ret = s_phy_api->init(&s_ctx, config);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_reset(void)
{
    if (s_phy_api == NULL) {
        return LORA_APP_ERR_NOT_READY;
    }

    int32_t ret = s_phy_api->reset();
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_set_mode(uint8_t mode)
{
    if (s_phy_api == NULL) {
        return LORA_APP_ERR_NOT_READY;
    }

    int32_t ret = s_phy_api->set_mode(&s_ctx, mode);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_read_regs(uint8_t address, uint8_t *data, uint16_t length)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->read_regs)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if ((data == NULL) || (length == 0U)) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->read_regs(&s_ctx, address, data, length);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_write_regs(uint8_t address, const uint8_t *data, uint16_t length)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->write_regs)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if ((data == NULL) || (length == 0U)) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->write_regs(&s_ctx, address, data, length);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_send(const uint8_t *data, uint16_t length, uint32_t timeout_ms)
{
    if (s_phy_api == NULL) {
        return LORA_APP_ERR_NOT_READY;
    }
    if ((data == NULL) || (length == 0U) || (length > LORA_APP_MAX_PACKET_SIZE)) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->send(&s_ctx, data, length, timeout_ms);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_receive_start(void)
{
    if (s_phy_api == NULL) {
        return LORA_APP_ERR_NOT_READY;
    }

    int32_t ret = s_phy_api->receive_start(&s_ctx);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_receive(uint8_t *data, uint16_t capacity,
                               uint16_t *received_length, uint32_t timeout_ms)
{
    if (s_phy_api == NULL) {
        return LORA_APP_ERR_NOT_READY;
    }
    if ((data == NULL) || (capacity == 0U) || (received_length == NULL)) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->receive(&s_ctx, data, capacity, received_length, timeout_ms);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_get_rssi(int16_t *rssi_dbm)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->get_rssi)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if (rssi_dbm == NULL) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->get_rssi(&s_ctx, rssi_dbm);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_set_payload_crc(uint8_t enable)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->set_payload_crc)) {
        return LORA_APP_ERR_NOT_READY;
    }

    int32_t ret = s_phy_api->set_payload_crc(&s_ctx, enable);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_get_crc_error(uint8_t *crc_error)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->get_crc_error)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if (crc_error == NULL) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->get_crc_error(&s_ctx, crc_error);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_set_dio0_irq(uint8_t irq_mode)
{
    if (s_phy_api == NULL) {
        return LORA_APP_ERR_NOT_READY;
    }

    if ((s_phy_api->table_size < sizeof(lora_phy_api_t)) ||
        !lora_is_valid_phy_fn((uintptr_t)s_phy_api->set_dio0_irq)) {
        return LORA_APP_ERR_ABI_MISMATCH;
    }

    switch (irq_mode) {
        case LORA_PHY_IRQ_NONE:
        case LORA_PHY_DIO0_RX_DONE:
        case LORA_PHY_DIO0_TX_DONE:
        case LORA_PHY_DIO0_CAD_DONE:
            break;

        default:
            return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->set_dio0_irq(&s_ctx, irq_mode);
    s_ctx.last_status = ret;

    if (ret != LORA_OK) {
        return (ret == LORA_NOT_FOUND) ? LORA_APP_ERR_INVALID_PARAM : LORA_APP_ERR_PHY_FAIL;
    }

    return LORA_APP_OK;
}

lora_app_status_t lora_get_irq_flags(uint8_t *irq_flags)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->get_irq_flags)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if (irq_flags == NULL) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->get_irq_flags(&s_ctx, irq_flags);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

lora_app_status_t lora_cad_scan(uint8_t *channel_detected, uint32_t timeout_ms)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->cad_scan)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if (channel_detected == NULL) {
        return LORA_APP_ERR_INVALID_PARAM;
    }

    int32_t ret = s_phy_api->cad_scan(&s_ctx, channel_detected, timeout_ms);
    s_ctx.last_status = ret;

    return (ret == LORA_OK) ? LORA_APP_OK : LORA_APP_ERR_PHY_FAIL;
}

int32_t lora_get_last_phy_status(void)
{
    return s_ctx.last_status;
}

const lora_phy_context_t *lora_get_context(void)
{
    return &s_ctx;
}

const lora_phy_api_t *lora_get_phy_api(void)
{
    return s_phy_api;
}

#ifdef LORA_PHY_TEST_API
lora_app_status_t lora_test_led(uint8_t state)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->test_func1)) {
        return LORA_APP_ERR_NOT_READY;
    }
    s_phy_api->test_func1(state);
    return LORA_APP_OK;
}

lora_app_status_t lora_test_blink(uint32_t count)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->test_func2)) {
        return LORA_APP_ERR_NOT_READY;
    }
    s_phy_api->test_func2(count);
    return LORA_APP_OK;
}

lora_app_status_t lora_test_value(uint32_t *out_val)
{
    if ((s_phy_api == NULL) || !lora_is_valid_phy_fn((uintptr_t)s_phy_api->test_func3)) {
        return LORA_APP_ERR_NOT_READY;
    }
    if (out_val == NULL) {
        return LORA_APP_ERR_INVALID_PARAM;
    }
    *out_val = s_phy_api->test_func3();
    return LORA_APP_OK;
}
#endif

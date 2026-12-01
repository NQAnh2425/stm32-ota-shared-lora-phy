/*
 * lora_phy_api.c
 *
 * Trien khai driver SX1278 LoRa PHY theo bang con tro ham
 * (lora_phy_api_t) dinh nghia trong lora_def.h.
 *
 * - Logic dang ky / thu tuc dieu khien SX1278 duoc chuyen the tu LoRa.c
 *   (ham LoRa_init, LoRa_transmit, LoRa_receive, ...).
 * - Lop giao tiep phan cung dung spi_master_transfer_byte() /
 *   spi_master_transmit_receive() tu spi.c (tu viet, khong dung HAL_SPI_*).
 * - Chan CS dung chung voi spi.c (CS_port / CS_pin). Chan RESET cua module
 *   LoRa la rieng, ban can dinh nghia RS_port / RS_pin
 *   (vi ham reset trong bang API khong nhan tham so context/handle nao).
 *
 * Created on: Nov 24, 2026
 */

#include "lora_def.h"
#include <string.h>

/* =========================================================
 * 0. CHAN RESET RIENG CUA MODULE LORA
 * Can duoc dinh nghia/cau hinh (gpio_pin_config) o noi khac,
 * vi lora_phy_reset_fn khong nhan tham so handle.
 * ========================================================= */
#ifndef RS_port
extern GPIO_TypeDef *RS_port;
#endif
#ifndef RS_pin
extern uint16_t RS_pin;
#endif

/* =========================================================
 * 1. HANG SO NOI BO
 * ========================================================= */
#define LORA_PHY_MAX_PAYLOAD        255U
#define LORA_PHY_RESET_LOW_MS       1U
#define LORA_PHY_RESET_WAIT_MS      100U
#define LORA_PHY_POLL_PERIOD_MS     1U

/* =========================================================
 * 2. TIEN ICH DELAY / TIMEOUT (dung chung voi spi.c)
 * lora_phy_tim_get_tick() / lora_phy_tim_is_timeout() da duoc
 * dung trong spi.c, don vi tinh bang ms.
 * ========================================================= */

static void lora_phy_delay_ms(uint16_t ms)
{
    uint16_t start = lora_phy_tim_get_tick();
    while (!lora_phy_tim_is_timeout(start, ms))
    {
        /* busy wait */
    }
}

/* =========================================================
 * 3. DIEU KHIEN CHAN CS (dung chung spi.c)
 * ========================================================= */
static inline void lora_phy_cs_low(void)
{
    CS_port->BSRR = (uint32_t)(1U << CS_pin) << 16U; /* reset bit -> CS = 0 */
}

static inline void lora_phy_cs_high(void)
{
    CS_port->BSRR = (1U << CS_pin); /* set bit -> CS = 1 */
}

/* =========================================================
 * 4. DOC/GHI THANH GHI MUC THAP (1 thanh ghi)
 * Tuong duong LoRa_read / LoRa_write trong LoRa.c, nhung dung
 * spi_master_transfer_byte() thay vi HAL_SPI_*.
 * ========================================================= */
static int32_t lora_phy_reg_read(uint8_t address, uint8_t *value)
{
    spi_status_t st;
    uint8_t addr = address & 0x7FU; /* bit7 = 0 -> read */

    lora_phy_cs_low();
    st = spi_master_transfer_byte(addr, NULL);
    if (st == SPI_OK)
    {
        st = spi_master_transfer_byte(0xFF, value);
    }
    lora_phy_cs_high();

    return (st == SPI_OK) ? LORA_OK : LORA_UNAVAILABLE;
}

static int32_t lora_phy_reg_write(uint8_t address, uint8_t value)
{
    spi_status_t st;
    uint8_t addr = address | 0x80U; /* bit7 = 1 -> write */

    lora_phy_cs_low();
    st = spi_master_transfer_byte(addr, NULL);
    if (st == SPI_OK)
    {
        st = spi_master_transfer_byte(value, NULL);
    }
    lora_phy_cs_high();

    return (st == SPI_OK) ? LORA_OK : LORA_UNAVAILABLE;
}

/* =========================================================
 * 5. API: reset
 * lora_phy_reset_fn khong co tham so, dieu khien truc tiep
 * chan reset phan cung cua module.
 * ========================================================= */
static int32_t lora_phy_reset(void)
{
    RS_port->BSRR = (uint32_t)(1U << RS_pin) << 16U; /* RESET = 0 */
    lora_phy_delay_ms(LORA_PHY_RESET_LOW_MS);
    RS_port->BSRR = (1U << RS_pin);                  /* RESET = 1 */
    lora_phy_delay_ms(LORA_PHY_RESET_WAIT_MS);

    return LORA_OK;
}

/* =========================================================
 * 6. API: set_mode
 * Tuong duong LoRa_gotoMode()
 * ========================================================= */
static int32_t lora_phy_set_mode(lora_phy_context_t *ctx, uint8_t mode)
{
    uint8_t read_val;
    uint8_t data;
    int32_t status;

    if (ctx == NULL)
    {
        return LORA_NOT_FOUND;
    }

    status = lora_phy_reg_read(RegOpMode, &read_val);
    if (status != LORA_OK)
    {
        ctx->last_status = status;
        return status;
    }

    switch (mode)
    {
        case SLEEP_MODE:    data = (read_val & 0xF8U) | 0x00U; break;
        case STNBY_MODE:    data = (read_val & 0xF8U) | 0x01U; break;
        case TRANSMIT_MODE: data = (read_val & 0xF8U) | 0x03U; break;
        case RXCONTIN_MODE: data = (read_val & 0xF8U) | 0x05U; break;
        case RXSINGLE_MODE: data = (read_val & 0xF8U) | 0x06U; break;
        default:
            ctx->last_status = LORA_NOT_FOUND;
            return LORA_NOT_FOUND;
    }

    status = lora_phy_reg_write(RegOpMode, data);
    if (status == LORA_OK)
    {
        ctx->current_mode = mode;
    }
    ctx->last_status = status;

    return status;
}

/* =========================================================
 * 7. API: read_regs / write_regs (nhieu byte lien tiep, vd FIFO)
 * ========================================================= */
static int32_t lora_phy_read_regs(lora_phy_context_t *ctx, uint8_t address,
                                   uint8_t *data, uint16_t length)
{
    spi_status_t st;
    uint8_t addr = address & 0x7FU;

    if ((ctx == NULL) || (data == NULL) || (length == 0U))
    {
        return LORA_NOT_FOUND;
    }

    lora_phy_cs_low();
    st = spi_master_transfer_byte(addr, NULL);
    if (st == SPI_OK)
    {
        st = spi_master_receive(data, length);
    }
    lora_phy_cs_high();

    ctx->last_status = (st == SPI_OK) ? LORA_OK : LORA_UNAVAILABLE;
    return ctx->last_status;
}

static int32_t lora_phy_write_regs(lora_phy_context_t *ctx, uint8_t address,
                                    const uint8_t *data, uint16_t length)
{
    spi_status_t st;
    uint8_t addr = address | 0x80U;

    if ((ctx == NULL) || (data == NULL) || (length == 0U))
    {
        return LORA_NOT_FOUND;
    }

    lora_phy_cs_low();
    st = spi_master_transfer_byte(addr, NULL);
    if (st == SPI_OK)
    {
        st = spi_master_transmit_receive(data, NULL, length);
    }
    lora_phy_cs_high();

    ctx->last_status = (st == SPI_OK) ? LORA_OK : LORA_UNAVAILABLE;
    return ctx->last_status;
}

/* =========================================================
 * 8. CAU HINH TOC DO / TAN SO / CONG SUAT
 * Tuong duong LoRa_setFrequency / LoRa_setPower / LoRa_setOCP /
 * LoRa_setSpreadingFactor / LoRa_setAutoLDO trong LoRa.c
 * ========================================================= */
static void lora_phy_set_frequency(uint32_t frequency_hz)
{
    uint32_t frf;
    uint8_t  data;

    /* Frf = Freq_Hz * 2^19 / F_XOSC(32MHz)  (giong cong thuc goc cua LoRa.c,
     * chi khac don vi dau vao la Hz thay vi MHz) */
    frf = (uint32_t)(((uint64_t)frequency_hz * 524288ULL) / 32000000ULL);

    data = (uint8_t)(frf >> 16);
    lora_phy_reg_write(RegFrMsb, data);
    lora_phy_delay_ms(5);

    data = (uint8_t)(frf >> 8);
    lora_phy_reg_write(RegFrMid, data);
    lora_phy_delay_ms(5);

    data = (uint8_t)(frf >> 0);
    lora_phy_reg_write(RegFrLsb, data);
    lora_phy_delay_ms(5);
}

static void lora_phy_set_power(uint8_t tx_power_reg)
{
    lora_phy_reg_write(RegPaConfig, tx_power_reg);
    lora_phy_delay_ms(10);
}

static void lora_phy_set_ocp(uint16_t current_ma)
{
    uint8_t ocp_trim = 0;
    uint16_t current = current_ma;

    if (current < 45U)  { current = 45U; }
    if (current > 240U) { current = 240U; }

    if (current <= 120U)
    {
        ocp_trim = (uint8_t)((current - 45U) / 5U);
    }
    else
    {
        ocp_trim = (uint8_t)((current + 30U) / 10U);
    }
    ocp_trim = (uint8_t)(ocp_trim + (1U << 5));

    lora_phy_reg_write(RegOcp, ocp_trim);
    lora_phy_delay_ms(10);
}

static void lora_phy_set_low_data_rate_opt(uint8_t enable)
{
    uint8_t read_val;
    uint8_t data;

    lora_phy_reg_read(RegModemConfig3, &read_val);
    data = enable ? (read_val | 0x08U) : (read_val & 0xF7U);
    lora_phy_reg_write(RegModemConfig3, data);
    lora_phy_delay_ms(10);
}

static void lora_phy_set_auto_ldo(uint8_t spreading_factor, uint8_t bandwidth)
{
    static const uint32_t bw_x10[] =
        { 78U, 104U, 156U, 208U, 312U, 417U, 625U, 1250U, 2500U, 5000U };
    uint32_t symbol_time_x10;
    uint8_t  enable;

    if (bandwidth > BW_500KHz)
    {
        bandwidth = BW_500KHz;
    }

    /* symbol_time(ms) = 2^SF / BW(kHz); nhan 10 de giu so nguyen,
     * bat LDO khi symbol_time > 16ms */
    symbol_time_x10 = ((uint32_t)(1U << spreading_factor) * 10000U)
                       / bw_x10[bandwidth];
    enable = (symbol_time_x10 > 160U) ? 1U : 0U;

    lora_phy_set_low_data_rate_opt(enable);
}

static void lora_phy_set_spreading_factor(uint8_t spreading_factor, uint8_t bandwidth)
{
    uint8_t read_val;
    uint8_t data;
    uint8_t sf = spreading_factor;

    if (sf > SF_12) { sf = SF_12; }
    if (sf < SF_7)  { sf = SF_7;  }

    lora_phy_reg_read(RegModemConfig2, &read_val);
    data = (uint8_t)((sf << 4) | (read_val & 0x0FU));
    lora_phy_reg_write(RegModemConfig2, data);
    lora_phy_delay_ms(10);

    lora_phy_set_auto_ldo(sf, bandwidth);
}

/* =========================================================
 * 9. API: init
 * Tuong duong LoRa_init() trong LoRa.c
 * ========================================================= */
int32_t lora_phy_init(lora_phy_context_t *ctx, const lora_phy_config_t *config)
{
    uint8_t  read_val;
    uint8_t  data;
    int32_t  status;

    if ((ctx == NULL) || (config == NULL))
    {
        return LORA_NOT_FOUND;
    }

    memset(ctx, 0, sizeof(*ctx));

    /* Khoi tao timer */
	lora_phy_tim_init();

    /* Khoi tao lop SPI (self-made, khong dung HAL) */
    spi_init_master();

    /* Khoi tao RS va CS*/
    gpio_init();

    /* Reset phan cung module */
    lora_phy_reset();

    /* 1. Vao sleep mode */
    ctx->current_mode = SLEEP_MODE;
    status = lora_phy_set_mode(ctx, SLEEP_MODE);
    lora_phy_delay_ms(10);

    /* 2. Bat LoRa mode (bit7 cua RegOpMode) */
    lora_phy_reg_read(RegOpMode, &read_val);
    lora_phy_delay_ms(10);
    data = read_val | 0x80U;
    lora_phy_reg_write(RegOpMode, data);
    lora_phy_delay_ms(100);

    /* 3. Tan so, cong suat, OCP */
    lora_phy_set_frequency(config->frequency_hz);
    lora_phy_set_power(config->tx_power_reg);
    lora_phy_set_ocp(config->ocp_ma);

    /* 4. LNA gain (gia tri mac dinh nhu LoRa.c) */
    lora_phy_reg_write(RegLna, 0x23U);

    /* 5. CRC on + timeout MSB, roi spreading factor */
    lora_phy_reg_read(RegModemConfig2, &read_val);
    data = (uint8_t)(read_val | 0x07U
            | (config->payload_crc_enable ? 0x04U : 0x00U));
    lora_phy_reg_write(RegModemConfig2, data);
    lora_phy_delay_ms(10);

    lora_phy_set_spreading_factor(config->spreading_factor, config->bandwidth);

    /* 6. Timeout LSB */
    lora_phy_reg_write(RegSymbTimeoutL, 0xFFU);

    /* 7. Bang thong + ty le ma hoa + che do explicit header */
    data = (uint8_t)((config->bandwidth << 4) | (config->coding_rate << 1));
    lora_phy_reg_write(RegModemConfig1, data);
    lora_phy_set_auto_ldo(config->spreading_factor, config->bandwidth);

    /* 8. Preamble */
    lora_phy_reg_write(RegPreambleMsb, (uint8_t)(config->preamble_length >> 8));
    lora_phy_reg_write(RegPreambleLsb, (uint8_t)(config->preamble_length >> 0));

    /* 9. Sync word */
    lora_phy_reg_write(RegSyncWord, config->sync_word);
    lora_phy_delay_ms(10);

    /* 10. DIO mapping (DIO0 = RxDone/TxDone mac dinh) */
    lora_phy_reg_write(RegDioMapping1, 0x00U);

    /* 11. Chuyen standby */
    lora_phy_set_mode(ctx, STNBY_MODE);
    lora_phy_delay_ms(10);

    /* 12. Doc RegVersion de xac nhan co module */
    lora_phy_reg_read(RegVersion, &read_val);
    status = (read_val == 0x12U) ? LORA_OK : LORA_NOT_FOUND;
    ctx->last_status = status;

    return status;
}

/* =========================================================
 * 10. API: send
 * Tuong duong LoRa_transmit()
 * ========================================================= */
int32_t lora_phy_send(lora_phy_context_t *ctx, const uint8_t *data,
                              uint16_t length, uint32_t timeout_ms)
{
    uint8_t  irq;
    uint8_t  fifo_tx_base;
    uint8_t  mode_r1;
    uint8_t  previous_mode;
    uint16_t start_tick;

    if ((ctx == NULL) || (data == NULL) || (length == 0U))
    {
        return LORA_NOT_FOUND;
    }
    if (length > LORA_PHY_MAX_PAYLOAD)
    {
        ctx->last_status = LORA_LARGE_PAYLOAD;
        return LORA_LARGE_PAYLOAD;
    }

    previous_mode = ctx->current_mode;

    /* Dam bao dang o LoRa mode (bit7 RegOpMode) */
    lora_phy_reg_read(RegOpMode, &mode_r1);

    if ((mode_r1 & 0x80U) == 0U)
    {
        lora_phy_reg_write(RegOpMode, 0x88U);
        lora_phy_delay_ms(10);
        lora_phy_set_mode(ctx, STNBY_MODE);
    }

    lora_phy_set_mode(ctx, STNBY_MODE);

    lora_phy_reg_read(RegFiFoTxBaseAddr, &fifo_tx_base);
    lora_phy_reg_write(RegFiFoAddPtr, fifo_tx_base);
    lora_phy_reg_write(RegPayloadLength, (uint8_t)length);

    /* Ghi du lieu vao FIFO (burst write) */
    if (lora_phy_write_regs(ctx, RegFiFo, data, length) != LORA_OK)
    {
        lora_phy_set_mode(ctx, previous_mode);
        return ctx->last_status;
    }

    lora_phy_set_mode(ctx, TRANSMIT_MODE);

    start_tick = lora_phy_tim_get_tick();
    for (;;)
    {
        lora_phy_reg_read(RegIrqFlags, &irq);

        if (irq == 0xFFU)
        {
            lora_phy_set_mode(ctx, previous_mode);
            ctx->last_status = LORA_UNAVAILABLE;
            return LORA_UNAVAILABLE;
        }

        if ((irq & LORA_PHY_IRQ_TX_DONE) != 0U)
        {
            lora_phy_reg_write(RegIrqFlags, 0xFFU);
            lora_phy_set_mode(ctx, previous_mode);
            ctx->last_status = LORA_OK;
            return LORA_OK;
        }

        if (lora_phy_tim_is_timeout(start_tick, (uint16_t)timeout_ms))
        {
            lora_phy_set_mode(ctx, previous_mode);
            ctx->last_status = LORA_UNAVAILABLE;
            return LORA_UNAVAILABLE;
        }
        lora_phy_delay_ms(LORA_PHY_POLL_PERIOD_MS);
    }
}

/* =========================================================
 * 11. API: receive_start / receive
 * Tuong duong LoRa_startReceiving() / LoRa_receive()
 * ========================================================= */
static int32_t lora_phy_receive_start(lora_phy_context_t *ctx)
{
    if (ctx == NULL)
    {
        return LORA_NOT_FOUND;
    }
    return lora_phy_set_mode(ctx, RXCONTIN_MODE);
}

static int32_t lora_phy_receive(lora_phy_context_t *ctx, uint8_t *data,
                                 uint16_t capacity, uint16_t *received_length,
                                 uint32_t timeout_ms)
{
    uint8_t  irq;
    uint8_t  number_of_bytes;
    uint8_t  fifo_addr;
    uint16_t copy_len = 0U;
    uint16_t start_tick;

    if ((ctx == NULL) || (data == NULL) || (received_length == NULL) || (capacity == 0U))
    {
        return LORA_NOT_FOUND;
    }

    *received_length = 0U;
    memset(data, 0, capacity);

    start_tick = lora_phy_tim_get_tick();
    for (;;)
    {
        lora_phy_reg_read(RegIrqFlags, &irq);
        if ((irq & LORA_PHY_IRQ_RX_DONE) != 0U)
        {
            break;
        }
        if (lora_phy_tim_is_timeout(start_tick, (uint16_t)timeout_ms))
        {
            lora_phy_set_mode(ctx, RXCONTIN_MODE);
            ctx->last_status = LORA_UNAVAILABLE;
            return LORA_UNAVAILABLE;
        }
        lora_phy_delay_ms(LORA_PHY_POLL_PERIOD_MS);
    }

    /* Ngan FIFO bi ghi de trong luc xu ly goi hien tai */
    lora_phy_set_mode(ctx, STNBY_MODE);

    lora_phy_reg_write(RegIrqFlags, 0xFFU);
    lora_phy_reg_read(RegRxNbBytes, &number_of_bytes);
    lora_phy_reg_read(RegFiFoRxCurrentAddr, &fifo_addr);
    lora_phy_reg_write(RegFiFoAddPtr, fifo_addr);

    copy_len = (capacity >= number_of_bytes) ? number_of_bytes : capacity;
    lora_phy_read_regs(ctx, RegFiFo, data, copy_len);

    lora_phy_set_mode(ctx, RXCONTIN_MODE);

    *received_length = copy_len;
    ctx->last_status = LORA_OK;
    return LORA_OK;
}

/* =========================================================
 * 12. API: get_rssi / get_crc_error / get_irq_flags
 * ========================================================= */
static int32_t lora_phy_get_rssi(lora_phy_context_t *ctx, int16_t *rssi_dbm)
{
    uint8_t read_val;
    int32_t status;

    if ((ctx == NULL) || (rssi_dbm == NULL))
    {
        return LORA_NOT_FOUND;
    }

    status = lora_phy_reg_read(RegPktRssiValue, &read_val);
    if (status == LORA_OK)
    {
        *rssi_dbm = (int16_t)(-164 + read_val);
    }
    ctx->last_status = status;
    return status;
}

/* =========================================================
 * API: set_payload_crc
 * Bat/tat CRC cho payload (bit PayloadCrcOn trong RegModemConfig2)
 * ma khong can goi lai init().
 * ========================================================= */
int32_t lora_phy_set_payload_crc(lora_phy_context_t *ctx, uint8_t enable)
{
    uint8_t read_val;
    uint8_t data;
    int32_t status;

    if (ctx == NULL)
    {
        return LORA_NOT_FOUND;
    }

    status = lora_phy_reg_read(RegModemConfig2, &read_val);
    if (status != LORA_OK)
    {
        ctx->last_status = status;
        return status;
    }

    data = enable ? (read_val | 0x04U) : (read_val & (uint8_t)~0x04U);

    status = lora_phy_reg_write(RegModemConfig2, data);
    ctx->last_status = status;
    return status;
}

int32_t lora_phy_set_dio0_irq(lora_phy_context_t *ctx, uint8_t irq_mode)
{
    uint8_t irq_mask   = 0xFFU;
    uint8_t dio0_bits  = 0xC0U;
    uint8_t dio_map1   = 0x00U;
    uint8_t clear_all  = 0xFFU;
    int32_t ret;

    if (ctx == NULL)
    {
        return LORA_UNAVAILABLE;
    }

    switch (irq_mode)
    {
        case LORA_PHY_IRQ_NONE:
            irq_mask  = 0xFFU; /* Che toan bo 8 nguon ngat */
            dio0_bits = 0xC0U; /* DIO0[7:6] = 11: Khong anh xa */
            break;

        case LORA_PHY_DIO0_RX_DONE:
            irq_mask  = (uint8_t)(~LORA_PHY_IRQ_RX_DONE);
            dio0_bits = 0x00U; /* DIO0[7:6] = 00: RxDone */
            break;

        case LORA_PHY_DIO0_TX_DONE:
            irq_mask  = (uint8_t)(~LORA_PHY_IRQ_TX_DONE);
            dio0_bits = 0x40U; /* DIO0[7:6] = 01: TxDone */
            break;

        case LORA_PHY_DIO0_CAD_DONE:
            irq_mask  = (uint8_t)(~LORA_PHY_IRQ_CAD_DONE);
            dio0_bits = 0x80U; /* DIO0[7:6] = 10: CadDone */
            break;

        default:
            ctx->last_status = LORA_NOT_FOUND;
            return LORA_NOT_FOUND;
    }

    /* 1. Che tam thoi toan bo ngat va xoa co ton dong de tranh kich ngat gia */
    ret = lora_phy_write_regs(ctx, RegIrqFlagsMask, &clear_all, 1U);
    if (ret != LORA_OK)
    {
        ctx->last_status = ret;
        return ret;
    }

    ret = lora_phy_write_regs(ctx, RegIrqFlags, &clear_all, 1U);
    if (ret != LORA_OK)
    {
        ctx->last_status = ret;
        return ret;
    }

    /* 2. Doc-sua-ghi RegDioMapping1 (giu nguyen cau hinh cac chan DIO1..DIO3 o bit [5:0]) */
    ret = lora_phy_read_regs(ctx, RegDioMapping1, &dio_map1, 1U);
    if (ret != LORA_OK)
    {
        ctx->last_status = ret;
        return ret;
    }

    dio_map1 = (uint8_t)((dio_map1 & 0x3FU) | dio0_bits);
    ret = lora_phy_write_regs(ctx, RegDioMapping1, &dio_map1, 1U);
    if (ret != LORA_OK)
    {
        ctx->last_status = ret;
        return ret;
    }

    /* 3. Ap dung mat na ngat moi cho RegIrqFlagsMask */
    ret = lora_phy_write_regs(ctx, RegIrqFlagsMask, &irq_mask, 1U);
    if (ret != LORA_OK)
    {
        ctx->last_status = ret;
        return ret;
    }

    ctx->last_status = LORA_OK;
    return LORA_OK;
}

static int32_t lora_phy_get_crc_error(lora_phy_context_t *ctx, uint8_t *crc_error)
{
    uint8_t read_val;
    int32_t status;

    if ((ctx == NULL) || (crc_error == NULL))
    {
        return LORA_NOT_FOUND;
    }

    status = lora_phy_reg_read(RegIrqFlags, &read_val);
    if (status == LORA_OK)
    {
        *crc_error = (read_val & LORA_PHY_IRQ_PAYLOAD_CRC_ERR) ? 1U : 0U;
    }
    ctx->last_status = status;
    return status;
}

static int32_t lora_phy_get_irq_flags(lora_phy_context_t *ctx, uint8_t *irq_flags)
{
    int32_t status;

    if ((ctx == NULL) || (irq_flags == NULL))
    {
        return LORA_NOT_FOUND;
    }

    status = lora_phy_reg_read(RegIrqFlags, irq_flags);
    ctx->last_status = status;
    return status;
}

/* =========================================================
 * 12b. API: cad_scan
 * Quet Channel Activity Detection (CAD): vao CAD_MODE, doi
 * CAD_DONE, kiem tra co CAD_DETECTED de biet kenh co dang ban
 * (co nguon phat LoRa hop le) hay khong. Dung de nghe truoc khi
 * phat (LBT - Listen Before Talk) hoac danh thuc RX theo CAD.
 * ========================================================= */
static int32_t lora_phy_cad_scan(lora_phy_context_t *ctx, uint8_t *channel_detected,
                                  uint32_t timeout_ms)
{
    uint8_t  irq;
    uint8_t  previous_mode;
    uint16_t start_tick;
    int32_t  status;

    if ((ctx == NULL) || (channel_detected == NULL))
    {
        return LORA_NOT_FOUND;
    }

    *channel_detected = 0U;
    previous_mode = ctx->current_mode;

    /* Xoa co IRQ cu truoc khi quet, roi vao CAD_MODE */
    lora_phy_reg_write(RegIrqFlags, 0xFFU);
    status = lora_phy_set_mode(ctx, CAD_MODE);
    if (status != LORA_OK)
    {
        return status;
    }

    start_tick = lora_phy_tim_get_tick();
    for (;;)
    {
        lora_phy_reg_read(RegIrqFlags, &irq);

        if ((irq & LORA_PHY_IRQ_CAD_DONE) != 0U)
        {
            *channel_detected = (irq & LORA_PHY_IRQ_CAD_DETECTED) ? 1U : 0U;

            /* Xoa co CAD_DONE/CAD_DETECTED va quay ve mode truoc do */
            lora_phy_reg_write(RegIrqFlags,
                                (uint8_t)(LORA_PHY_IRQ_CAD_DONE | LORA_PHY_IRQ_CAD_DETECTED));
            lora_phy_set_mode(ctx, previous_mode);

            ctx->last_status = LORA_OK;
            return LORA_OK;
        }

        if (lora_phy_tim_is_timeout(start_tick, (uint16_t)timeout_ms))
        {
            lora_phy_set_mode(ctx, previous_mode);
            ctx->last_status = LORA_UNAVAILABLE;
            return LORA_UNAVAILABLE;
        }

        lora_phy_delay_ms(LORA_PHY_POLL_PERIOD_MS);
    }
}

/* =========================================================
 * 13. API TEST (chi bien dich khi LORA_PHY_TEST_API duoc bat)
 * Cac ham nay phuc vu test ngoai doi tuong LoRa (vd. LED tren
 * board), khong lien quan truc tiep SX1278.
 * ========================================================= */
#ifdef LORA_PHY_TEST_API
#ifndef LORA_TEST_LED_port
#define LORA_TEST_LED_port     CS_port
#endif
#ifndef LORA_TEST_LED_pin
#define LORA_TEST_LED_pin		CS_pin
#endif

static void lora_phy_test_led(uint8_t state)
{
	gpio_init();
    if (state)
    {
        LORA_TEST_LED_port->BSRR = (1U << LORA_TEST_LED_pin);
    }
    else
    {
        LORA_TEST_LED_port->BSRR = (uint32_t)(1U << LORA_TEST_LED_pin) << 16U;
    }
}

static void lora_phy_test_blink(uint32_t count)
{
	gpio_init();
    for (uint32_t i = 0; i < count; i++)
    {
        lora_phy_test_led(1U);
        lora_phy_delay_ms(100);
        lora_phy_test_led(0U);
        lora_phy_delay_ms(100);
    }
}

static uint32_t lora_phy_test_value(void)
{
    return LORA_PHY_MAGIC;
}
#endif /* LORA_PHY_TEST_API */

/* =========================================================
 * 14. BANG API & METADATA (dat vao vung flash co dinh)
 * ========================================================= */
__attribute__((used, section(".lora_phy_api_table")))
const lora_phy_api_t lora_phy_api =
{
    .table_size      = sizeof(lora_phy_api_t),

    .abi_major       = LORA_PHY_ABI_MAJOR,
    .abi_minor       = LORA_PHY_ABI_MINOR,

    .reset           = lora_phy_reset,
    .init            = lora_phy_init,

    .set_mode        = lora_phy_set_mode,

    .read_regs       = lora_phy_read_regs,
    .write_regs      = lora_phy_write_regs,

    .send            = lora_phy_send,
    .receive_start   = lora_phy_receive_start,
    .receive         = lora_phy_receive,

    .get_rssi        = lora_phy_get_rssi,
    .set_payload_crc = lora_phy_set_payload_crc,
    .get_crc_error   = lora_phy_get_crc_error,
    .get_irq_flags   = lora_phy_get_irq_flags,

    .cad_scan        = lora_phy_cad_scan,
	.set_dio0_irq    = lora_phy_set_dio0_irq,

#ifdef LORA_PHY_TEST_API
    .test_func1      = lora_phy_test_led,
    .test_func2      = lora_phy_test_blink,
    .test_func3      = lora_phy_test_value,
#endif
};

/* image_size / crc32 duoc dien boi cong cu dong goi firmware sau khi build,
 * khong tinh duoc tai thoi diem bien dich. */
__attribute__((used, section(".lora_phy_metadata")))
const lora_phy_metadata_t lora_phy_metadata =
{
    .magic      = LORA_PHY_MAGIC,
    .abi_major  = LORA_PHY_ABI_MAJOR,
    .abi_minor  = LORA_PHY_ABI_MINOR,
    .image_size = 0U,
    .crc32      = 0U,
    .api_offset = LORA_PHY_API_OFFSET,
    .reserved   = { 0U, 0U, 0U },
};

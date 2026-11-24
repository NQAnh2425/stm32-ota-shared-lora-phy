
#ifndef LORA_PHY_INTERFACE_H
#define LORA_PHY_INTERFACE_H

#include <stdint.h>
#include <stddef.h>
/* =========================================================
 * 1. ABI VERSION & FLASH LAYOUT
 * ========================================================= */
#define LORA_PHY_TEST_API

#define LORA_PHY_ABI_MAJOR          1U
#define LORA_PHY_ABI_MINOR          0U

#define LORA_PHY_MAGIC              0x4C505859UL /* LPXY */

#define LORA_PHY_FLASH_BASE          0x08004000UL
#define LORA_PHY_RESERVED_SIZE       0x00002000UL /* 8 KB */

#define LORA_PHY_METADATA_OFFSET     0x00000000UL
#define LORA_PHY_API_OFFSET         0x00000020UL

/* =========================================================
 * 2. ERROR CODES
 * ========================================================= */

#define LORA_PHY_OK                  0
#define LORA_PHY_ERR_INVALID         -1
#define LORA_PHY_ERR_TIMEOUT         -2
#define LORA_PHY_ERR_BUSY            -3
#define LORA_PHY_ERR_IO              -4
#define LORA_PHY_ERR_UNSUPPORTED     -5
#define LORA_PHY_ERR_STATE           -6
#define LORA_PHY_ERR_CRC             -7
#define LORA_PHY_ERR_BUFFER          -8

/* =========================================================
 * 3. OPERATING MODES
 * ========================================================= */

#define LORA_PHY_MODE_SLEEP          0U
#define LORA_PHY_MODE_STANDBY        1U
#define LORA_PHY_MODE_TX             3U
#define LORA_PHY_MODE_RX_CONT        5U
#define LORA_PHY_MODE_RX_SINGLE      6U

/* =========================================================
 * 4. BANDWIDTH
 * Values correspond to SX1278 ModemConfig1 BW field.
 * ========================================================= */

#define LORA_PHY_BW_7_8              0U
#define LORA_PHY_BW_10_4             1U
#define LORA_PHY_BW_15_6             2U
#define LORA_PHY_BW_20_8             3U
#define LORA_PHY_BW_31_25             4U
#define LORA_PHY_BW_41_7              5U
#define LORA_PHY_BW_62_5              6U
#define LORA_PHY_BW_125               7U
#define LORA_PHY_BW_250               8U
#define LORA_PHY_BW_500               9U

/* =========================================================
 * 5. CODING RATE
 * ========================================================= */

#define LORA_PHY_CR_4_5               1U
#define LORA_PHY_CR_4_6               2U
#define LORA_PHY_CR_4_7               3U
#define LORA_PHY_CR_4_8               4U

/* =========================================================
 * 6. SPREADING FACTOR
 * ========================================================= */

#define LORA_PHY_SF7                   7U
#define LORA_PHY_SF8                   8U
#define LORA_PHY_SF9                   9U
#define LORA_PHY_SF10                 10U
#define LORA_PHY_SF11                 11U
#define LORA_PHY_SF12                 12U

/* =========================================================
 * 7. IRQ FLAGS
 * SX1278 RegIrqFlags
 * ========================================================= */

#define LORA_PHY_IRQ_RX_TIMEOUT       0x80U
#define LORA_PHY_IRQ_RX_DONE          0x40U
#define LORA_PHY_IRQ_PAYLOAD_CRC_ERR  0x20U
#define LORA_PHY_IRQ_VALID_HEADER     0x10U
#define LORA_PHY_IRQ_TX_DONE          0x08U
#define LORA_PHY_IRQ_CAD_DONE         0x04U
#define LORA_PHY_IRQ_FHSS_CHANGE      0x02U
#define LORA_PHY_IRQ_CAD_DETECTED     0x01U

/* =========================================================
 * 8. SX1278 REGISTER ADDRESSES
 * ========================================================= */

#define LORA_PHY_REG_FIFO             0x00U
#define LORA_PHY_REG_OP_MODE          0x01U

#define LORA_PHY_REG_FRF_MSB          0x06U
#define LORA_PHY_REG_FRF_MID          0x07U
#define LORA_PHY_REG_FRF_LSB          0x08U

#define LORA_PHY_REG_PA_CONFIG         0x09U
#define LORA_PHY_REG_OCP               0x0BU
#define LORA_PHY_REG_LNA               0x0CU

#define LORA_PHY_REG_FIFO_ADDR_PTR     0x0DU
#define LORA_PHY_REG_FIFO_TX_BASE      0x0EU
#define LORA_PHY_REG_FIFO_RX_BASE      0x0FU
#define LORA_PHY_REG_FIFO_RX_CURRENT   0x10U

#define LORA_PHY_REG_IRQ_FLAGS         0x12U
#define LORA_PHY_REG_RX_NB_BYTES       0x13U

#define LORA_PHY_REG_PKT_RSSI          0x1AU
#define LORA_PHY_REG_HOP_CHANNEL       0x1CU

#define LORA_PHY_REG_MODEM_CONFIG1     0x1DU
#define LORA_PHY_REG_MODEM_CONFIG2     0x1EU
#define LORA_PHY_REG_SYMB_TIMEOUT_L    0x1FU

#define LORA_PHY_REG_PREAMBLE_MSB      0x20U
#define LORA_PHY_REG_PREAMBLE_LSB      0x21U
#define LORA_PHY_REG_PAYLOAD_LENGTH    0x22U

#define LORA_PHY_REG_MODEM_CONFIG3     0x26U
#define LORA_PHY_REG_SYNC_WORD          0x39U

#define LORA_PHY_REG_DIO_MAPPING1      0x40U
#define LORA_PHY_REG_DIO_MAPPING2      0x41U
#define LORA_PHY_REG_VERSION            0x42U

/* =========================================================
 * 9. CONFIGURATION STRUCTURE
 * LoRa physic layer configurable index
 * ========================================================= */

typedef struct
{
    uint32_t frequency_hz;

    uint8_t spreading_factor;
    uint8_t bandwidth;
    uint8_t coding_rate;

    uint8_t tx_power_reg;

    uint16_t preamble_length;
    uint16_t ocp_ma;

    uint8_t sync_word;
    uint8_t payload_crc_enable;

    uint8_t reserved[2];

} lora_phy_config_t;

/* =========================================================
 * 10. CONTEXT
 * Caller allocated.
 * ========================================================= */

#define LORA_PHY_CONTEXT_SIZE         128U

typedef struct
{
    uint32_t storage[LORA_PHY_CONTEXT_SIZE / 4U];

} lora_phy_context_t;

/* =========================================================
 * 11. FUNCTION DATA TYPES
 * ========================================================= */

#ifdef LORA_PHY_TEST_API
typedef void (*lora_phy_test_led_fn)(uint8_t state);
typedef void (*lora_phy_test_blink_fn)(uint32_t count);
typedef uint32_t (*lora_phy_test_value_fn)(void);
#endif
/* Hardware reset */
typedef int32_t (*lora_phy_reset_fn)(void);

/* Driver initialization */
typedef int32_t (*lora_phy_init_fn)(
    lora_phy_context_t *ctx,
    const lora_phy_config_t *config);

/* Set operating mode */
typedef int32_t (*lora_phy_set_mode_fn)(
    lora_phy_context_t *ctx,
    uint8_t mode);

/* Read register(s) */
typedef int32_t (*lora_phy_read_regs_fn)(
    lora_phy_context_t *ctx,
    uint8_t address,
    uint8_t *data,
    uint16_t length);

/* Write register(s) */
typedef int32_t (*lora_phy_write_regs_fn)(
    lora_phy_context_t *ctx,
    uint8_t address,
    const uint8_t *data,
    uint16_t length);

/* Transmit packet */
typedef int32_t (*lora_phy_send_fn)(
    lora_phy_context_t *ctx,
    const uint8_t *data,
    uint16_t length,
    uint32_t timeout_ms);

/* Start RX Continuous */
typedef int32_t (*lora_phy_receive_start_fn)(
    lora_phy_context_t *ctx);

/* Receive packet */
typedef int32_t (*lora_phy_receive_fn)(
    lora_phy_context_t *ctx,
    uint8_t *data,
    uint16_t capacity,
    uint16_t *received_length,
    uint32_t timeout_ms);

/* Get RSSI */
typedef int32_t (*lora_phy_get_rssi_fn)(
    lora_phy_context_t *ctx,
    int16_t *rssi_dbm);

/* Get CRC error status */
typedef int32_t (*lora_phy_get_crc_error_fn)(
    lora_phy_context_t *ctx,
    uint8_t *crc_error);

/* Get IRQ flags */
typedef int32_t (*lora_phy_get_irq_flags_fn)(
    lora_phy_context_t *ctx,
    uint8_t *irq_flags);

/* =========================================================
 * 12. API TABLE
 * ========================================================= */

typedef struct
{
    uint32_t table_size;

    // Application binary interface version & sub version
    uint16_t abi_major;
    uint16_t abi_minor;

    lora_phy_reset_fn reset;
    lora_phy_init_fn init;

    lora_phy_set_mode_fn set_mode;

    lora_phy_read_regs_fn read_regs;
    lora_phy_write_regs_fn write_regs;

    lora_phy_send_fn send;
    lora_phy_receive_start_fn receive_start;
    lora_phy_receive_fn receive;

    lora_phy_get_rssi_fn get_rssi;
    lora_phy_get_crc_error_fn get_crc_error;
    lora_phy_get_irq_flags_fn get_irq_flags;

#ifdef LORA_PHY_TEST_API
    lora_phy_test_led_fn test_func1;
    lora_phy_test_blink_fn test_func2;
    lora_phy_test_value_fn test_func3;
#endif

} lora_phy_api_t;

/* =========================================================
 * 13. METADATA
 * ========================================================= */

typedef struct
{
    uint32_t magic;

    uint16_t abi_major;
    uint16_t abi_minor;

    uint32_t image_size;
    uint32_t crc32;
    uint32_t api_offset;

    uint32_t reserved[3];

} lora_phy_metadata_t;

/* =========================================================
 * 14. FIXED FLASH POINTERS
 * ========================================================= */

#define LORA_PHY_METADATA \
    ((const lora_phy_metadata_t *)LORA_PHY_FLASH_BASE)

#define LORA_PHY_API \
    ((const lora_phy_api_t *) \
    (LORA_PHY_FLASH_BASE + LORA_PHY_API_OFFSET))

#endif /* LORA_PHY_INTERFACE_H */

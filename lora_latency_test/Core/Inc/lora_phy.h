#ifndef LORA_PHY_H
#define LORA_PHY_H

#include <stdint.h>
#include <stddef.h>

/* =========================================================
 * 1. ABI VERSION & FLASH LAYOUT
 * ========================================================= */
#define LORA_PHY_TEST_API

#define LORA_PHY_ABI_MAJOR          1U
#define LORA_PHY_ABI_MINOR          0U

#define LORA_PHY_MAGIC              0x4C505859UL /* LPXY */

#define LORA_PHY_FLASH_BASE         0x08004000UL
#define LORA_PHY_RESERVED_SIZE      0x00002000UL /* 8 KB */

#define LORA_PHY_METADATA_OFFSET    0x00000000UL
#define LORA_PHY_API_OFFSET         0x00000020UL

/* =========================================================
 * 2. TIMEOUTS & LORA STATUS
 * ========================================================= */
#define TRANSMIT_TIMEOUT            2000
#define RECEIVE_TIMEOUT             2000

#define LORA_OK                     200
#define LORA_NOT_FOUND              404
#define LORA_LARGE_PAYLOAD          413
#define LORA_UNAVAILABLE            503

/* =========================================================
 * 3. OPERATING MODES
 * ========================================================= */
#define SLEEP_MODE                  0
#define STNBY_MODE                  1
#define TRANSMIT_MODE               3
#define RXCONTIN_MODE               5
#define RXSINGLE_MODE               6
#define CAD_MODE                    7

/* =========================================================
 * 4. BANDWIDTH
 * Values correspond to SX1278 ModemConfig1 BW field.
 * ========================================================= */
#define BW_7_8KHz                   0
#define BW_10_4KHz                  1
#define BW_15_6KHz                  2
#define BW_20_8KHz                  3
#define BW_31_25KHz                 4
#define BW_41_7KHz                  5
#define BW_62_5KHz                  6
#define BW_125KHz                   7
#define BW_250KHz                   8
#define BW_500KHz                   9

/* =========================================================
 * 5. CODING RATE
 * ========================================================= */
#define CR_4_5                      1
#define CR_4_6                      2
#define CR_4_7                      3
#define CR_4_8                      4

/* =========================================================
 * 6. SPREADING FACTORS
 * ========================================================= */
#define SF_7                        7
#define SF_8                        8
#define SF_9                        9
#define SF_10                       10
#define SF_11                       11
#define SF_12                       12

/* =========================================================
 * 7. POWER GAIN
 * ========================================================= */
#define POWER_11db                  0xF6
#define POWER_14db                  0xF9
#define POWER_17db                  0xFC
#define POWER_20db                  0xFF

/* =========================================================
 * 8. IRQ FLAGS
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

/* DIO0 IRQ configuration modes */
#define LORA_PHY_IRQ_NONE             0x00U   /* Che tat ca ngat & ngat anh xa DIO0 */
#define LORA_PHY_DIO0_RX_DONE         0x01U   /* DIO0 = 00: RxDone */
#define LORA_PHY_DIO0_TX_DONE         0x02U   /* DIO0 = 01: TxDone */
#define LORA_PHY_DIO0_CAD_DONE        0x03U   /* DIO0 = 10: CadDone */

/* =========================================================
 * 9. SX1278 REGISTER ADDRESSES
 * ========================================================= */
#define RegFiFo                     0x00
#define RegOpMode                   0x01
#define RegFrMsb                    0x06
#define RegFrMid                    0x07
#define RegFrLsb                    0x08
#define RegPaConfig                 0x09
#define RegOcp                      0x0B
#define RegLna                      0x0C
#define RegFiFoAddPtr               0x0D
#define RegFiFoTxBaseAddr           0x0E
#define RegFiFoRxBaseAddr           0x0F
#define RegFiFoRxCurrentAddr        0x10
#define RegIrqFlagsMask             0x11
#define RegIrqFlags                 0x12
#define RegRxNbBytes                0x13
#define RegPktRssiValue             0x1A
#define RegHopChannel               0x1C
#define RegModemConfig1             0x1D
#define RegModemConfig2             0x1E
#define RegSymbTimeoutL             0x1F
#define RegPreambleMsb              0x20
#define RegPreambleLsb              0x21
#define RegPayloadLength            0x22
#define RegModemConfig3             0x26
#define RegSyncWord                 0x39
#define RegDioMapping1              0x40
#define RegDioMapping2              0x41
#define RegVersion                  0x42

/* =========================================================
 * 10. CONFIGURATION STRUCTURE
 * LoRa physical layer configurable index
 * ========================================================= */
typedef struct
{
    uint32_t frequency_hz;

    uint8_t spreading_factor;   /* SF_7 .. SF_12 */
    uint8_t bandwidth;          /* BW_7_8KHz .. BW_500KHz */
    uint8_t coding_rate;        /* CR_4_5 .. CR_4_8 */

    uint8_t tx_power_reg;       /* POWER_11db .. POWER_20db */

    uint16_t preamble_length;
    uint16_t ocp_ma;

    uint8_t sync_word;
    uint8_t payload_crc_enable;

    uint8_t reserved[2];

} lora_phy_config_t;

/* =========================================================
 * 11. CONTEXT
 * Caller allocated.
 * ========================================================= */
typedef struct
{
    /* Trang thai hoat dong */
    uint8_t         current_mode;   /* SLEEP_MODE, STNBY_MODE, TRANSMIT_MODE, ... */
    int32_t         last_status;    /* LORA_OK (200), LORA_NOT_FOUND (404), ... */

    /* Bo dem du lieu (Caller cap phat mang tinh, thuong la 256 byte) */
    uint8_t        *data_tx;
    uint16_t        tx_buf_size;    /* Kich thuoc toi da cua mang data_tx */
    uint16_t        tx_len;         /* So byte thuc te chuan bi gui */

    uint8_t        *data_rx;
    uint16_t        rx_buf_size;    /* Kich thuoc toi da cua mang data_rx */
    uint16_t        rx_len;         /* So byte thuc te nhan duoc tu FIFO */

} lora_phy_context_t;

/* =========================================================
 * 12. FUNCTION DATA TYPES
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

/* Configure DIO0 interrupt mode (RX_DONE, TX_DONE, CAD_DONE, or IRQ_NONE) */
typedef int32_t (*lora_phy_set_dio0_irq_fn)(
    lora_phy_context_t *ctx,
    uint8_t irq_mode);

/* Get RSSI */
typedef int32_t (*lora_phy_get_rssi_fn)(
    lora_phy_context_t *ctx,
    int16_t *rssi_dbm);

/* Bat/tat Payload CRC runtime */
typedef int32_t (*lora_phy_set_payload_crc_fn)(
    lora_phy_context_t *ctx,
    uint8_t enable);

/* Get CRC error status */
typedef int32_t (*lora_phy_get_crc_error_fn)(
    lora_phy_context_t *ctx,
    uint8_t *crc_error);

/* Get IRQ flags */
typedef int32_t (*lora_phy_get_irq_flags_fn)(
    lora_phy_context_t *ctx,
    uint8_t *irq_flags);

/* Channel Activity Detection scan */
typedef int32_t (*lora_phy_cad_scan_fn)(
    lora_phy_context_t *ctx,
    uint8_t *channel_detected,
    uint32_t timeout_ms);

/* =========================================================
 * 13. API TABLE
 * ========================================================= */
typedef struct
{
    uint32_t table_size;

    /* Application binary interface version & sub version */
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
    lora_phy_set_payload_crc_fn set_payload_crc;
    lora_phy_get_crc_error_fn get_crc_error;
    lora_phy_get_irq_flags_fn get_irq_flags;

    lora_phy_cad_scan_fn cad_scan;
    lora_phy_set_dio0_irq_fn set_dio0_irq;

#ifdef LORA_PHY_TEST_API
    lora_phy_test_led_fn test_func1;
    lora_phy_test_blink_fn test_func2;
    lora_phy_test_value_fn test_func3;
#endif

} lora_phy_api_t;

/* =========================================================
 * 14. METADATA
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
 * 15. FIXED FLASH POINTERS
 * ========================================================= */
#define LORA_PHY_METADATA 	((const lora_phy_metadata_t *)LORA_PHY_FLASH_BASE)

#define LORA_PHY_API		((const lora_phy_api_t *)(LORA_PHY_FLASH_BASE + LORA_PHY_API_OFFSET))



#endif /* LORA_PHY_INTERFACE_H */

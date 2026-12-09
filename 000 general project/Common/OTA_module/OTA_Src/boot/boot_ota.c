#include "boot_ota.h"
#include "lora.h"
#include "uart_log.h"
#include "stm32f1xx_hal.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

#define PING_PONG_FIRMWARE_NONE

// #include "uart_log.h"
// #define BOOT_LOGGER 1

/* ================= CẤU TRÚC THỐNG KÊ MỐC THỜI GIAN OTA ================= */
typedef struct {
    uint32_t t_ota_start;       /* Mốc bắt đầu tiến trình OTA */
    uint32_t t_erase_start;     /* Mốc bắt đầu xóa Flash */
    uint32_t t_erase_end;       /* Mốc xóa xong Flash */
    uint32_t t_rx_first_pkt;    /* Mốc nhận gói DATA đầu tiên */
    uint32_t t_rx_last_pkt;     /* Mốc ghi xong gói DATA cuối cùng */
    uint32_t t_verify_start;    /* Mốc bắt đầu tính CRC32 & kiểm tra Header */
    uint32_t t_verify_end;      /* Mốc hoàn tất kiểm tra toàn vẹn */
    uint16_t retry_count;       /* Số lần nhận gói gửi lại (retransmission) */
} ota_benchmark_t;

static ota_benchmark_t g_bench;

/* ================= IN LOG QUA UART1 ================= */
#ifdef BOOT_LOGGER
#define BOOT_Log_UART1(fmt, ...)   Log_UART1("[BOOT] " fmt, ##__VA_ARGS__)

static const char *BOOT_GetErrorString(uint32_t err) {
    switch (err) {
        case OTA_ERR_PHY_BIND:       return "Loi bind LoRa PHY";
        case OTA_ERR_RX_TIMEOUT:     return "Timeout nhan du lieu OTA";
        case OTA_ERR_FLASH_WRITE:    return "Loi xoa/ghi bo nho Flash";
        case OTA_ERR_CRC_MISMATCH:   return "Sai ma kiem tra CRC32 (Chong Brick)";
        case OTA_ERR_INVALID_APP:    return "Hong Vector Table / Stack Pointer (Chong Brick)";
        case OTA_ERR_INVALID_HEADER: return "Sai Image Header / Magic Number";
        default:                     return "Loi khong xac dinh";
    }
}

static void BOOT_PrintBenchmarkReport(uint32_t fw_size, uint32_t fw_version) {
    uint32_t t_now        = HAL_GetTick();
    uint32_t erase_ms     = g_bench.t_erase_end - g_bench.t_erase_start;
    uint32_t wait_first   = (g_bench.t_rx_first_pkt >= g_bench.t_erase_end)
                            ? (g_bench.t_rx_first_pkt - g_bench.t_erase_end) : 0U;
    uint32_t transfer_ms  = (g_bench.t_rx_last_pkt >= g_bench.t_rx_first_pkt)
                            ? (g_bench.t_rx_last_pkt - g_bench.t_rx_first_pkt) : 1U;
    uint32_t verify_ms    = g_bench.t_verify_end - g_bench.t_verify_start;
    uint32_t total_ota_ms = t_now - g_bench.t_ota_start;
    uint32_t throughput   = (fw_size * 1000UL) / (transfer_ms > 0U ? transfer_ms : 1U);

    BOOT_Log_UART1("\r\n================ BAO CAO THOI GIAN OTA ================\r\n");
    BOOT_Log_UART1(" - Phien ban moi  : 0x%08lX (%lu bytes)\r\n", fw_version, fw_size);
    BOOT_Log_UART1(" - Xoa Flash      : %lu ms\r\n", erase_ms);
    BOOT_Log_UART1(" - Cho goi dau    : %lu ms\r\n", wait_first);
    BOOT_Log_UART1(" - Truyen & Ghi   : %lu ms (Retry: %u goi)\r\n", transfer_ms, g_bench.retry_count);
    BOOT_Log_UART1(" - Tinh CRC32     : %lu ms\r\n", verify_ms);
    BOOT_Log_UART1(" - Tong thoi gian : %lu ms\r\n", total_ota_ms);
    BOOT_Log_UART1(" - Toc do thuc te : %lu Bytes/s\r\n", throughput);
    BOOT_Log_UART1("=======================================================\r\n");
}
#else
#define BOOT_Log_UART1(...)                 ((void)0)
#define BOOT_PrintBenchmarkReport(sz, ver)  ((void)0)
#endif

/* ================= WATCHDOG & PHẢN HỒI ================= */
static void BOOT_Watchdog_Init(uint32_t timeout_ms) {
    uint32_t reload = (timeout_ms * 625U) / 1000U;
    if (reload > 0x0FFFU) reload = 0x0FFFU;
    IWDG->KR  = 0x5555U;
    IWDG->PR  = 0x04U;          /* Prescaler /64 (~1.6ms/tick) */
    IWDG->RLR = reload;
    IWDG->KR  = 0xAAAAU;
    IWDG->KR  = 0xCCCCU;
}

static inline void BOOT_Watchdog_Refresh(void) {
    IWDG->KR = 0xAAAAU;
}

static void BOOT_SendResponse(uint8_t resp_code, uint16_t frame_idx, uint8_t err_code) {
    ota_resp_pkt_t resp = {
        .sof             = OTA_PACKET_SOF,
        .status          = resp_code,
        .node_id         = OTA_NODE_ID,
        .ack_frame_index = frame_idx,
        .error_code      = err_code,
        .reserved        = 0U
    };
    lora_send((uint8_t *)&resp, sizeof(resp), 500U);
}

/* ================= KIỂM TRA APP & KHÔI PHỤC METADATA ================= */
static bool BOOT_IsValidAppImage(uint32_t app_addr) {
    uint32_t app_sp = *(__IO uint32_t *)app_addr;
    return ((app_sp & 0x2FFE0000UL) == 0x20000000UL);
}

static bool BOOT_ReadEmbeddedHeader(uint32_t slot_addr, fw_image_header_t *out_hdr) {
    const fw_image_header_t *hdr = (const fw_image_header_t *)(slot_addr + FW_HEADER_OFFSET);
    if (hdr->image_magic != FW_IMAGE_MAGIC) {
        return false;
    }
    if (hdr->fw_size == 0U || hdr->fw_size > SLOT_MAX_SIZE) {
        return false;
    }
    memcpy(out_hdr, hdr, sizeof(fw_image_header_t));
    return true;
}

#ifndef PING_PONG_FIRMWARE_NONE
/* Khôi phục lại fw_version, fw_size, fw_crc32 của bản cũ từ Image Header trong Flash */
static void BOOT_RollbackRestoreMetadata(ota_metadata_t *meta, uint32_t old_slot_addr) {
    fw_image_header_t old_hdr;

    meta->magic_number = 0xFFFFFFFFUL;
    meta->last_error   = OTA_ERR_NONE;

    if (BOOT_ReadEmbeddedHeader(old_slot_addr, &old_hdr)) {
        meta->fw_version = old_hdr.fw_version;
        meta->fw_size    = old_hdr.fw_size;
        meta->fw_crc32   = old_hdr.fw_crc32;
        BOOT_Log_UART1("[OTA][ROLLBACK] Khoi phuc metadata tu Header: Ver=0x%08lX, Size=%lu\r\n",
                       meta->fw_version, meta->fw_size);
    } else {
        BOOT_Log_UART1("[OTA][WARN] Khong tim thay Image Header tai 0x%08lX!\r\n",
                       old_slot_addr + FW_HEADER_OFFSET);
    }

    OTA_Meta_Write(meta);
}
#endif

/* Lưu mã lỗi vào Metadata và ép reset hệ thống */
static void BOOT_FailAndReset(ota_metadata_t *meta, ota_err_t err) {
    meta->magic_number = OTA_MAGIC_VALUE;
    meta->last_error   = (uint32_t)err;
    OTA_Meta_Write(meta);
    OTA_Reset_Via_IWDG();
}

typedef enum {
    OTA_RX_STATE_ERASE_FLASH = 0,
    OTA_RX_STATE_WAIT_PACKET,
    OTA_RX_STATE_PROCESS_PACKET,
    OTA_RX_STATE_SEND_ACK,
    OTA_RX_STATE_DONE,
    OTA_RX_STATE_ERROR
} ota_rx_state_t;

/* ================= VÒNG LẶP NHẬN DATA (STATE MACHINE) ================= */
static ota_err_t BOOT_ReceiveFirmwareLoop(uint32_t target_addr, uint32_t total_size) {
    ota_rx_state_t state = OTA_RX_STATE_ERASE_FLASH;
    ota_err_t err_code   = OTA_ERR_NONE;

    uint8_t rx_buf[LORA_APP_MAX_PACKET_SIZE];
    uint16_t rx_len         = 0U;
    uint32_t bytes_written  = 0U;
    uint16_t expected_frame = 0U;
    uint16_t ack_frame_idx  = 0U;
    uint32_t last_rx_tick   = HAL_GetTick();
    bool first_pkt_received = false;
    ota_data_pkt_t pkt;

    while (state != OTA_RX_STATE_DONE && state != OTA_RX_STATE_ERROR) {
        BOOT_Watchdog_Refresh();

        switch (state) {
            case OTA_RX_STATE_ERASE_FLASH:
                g_bench.t_erase_start = HAL_GetTick();
                if (!OTA_Flash_ErasePages(target_addr, SLOT_MAX_SIZE)) {
                    err_code = OTA_ERR_FLASH_WRITE;
                    state    = OTA_RX_STATE_ERROR;
                } else {
                    g_bench.t_erase_end = HAL_GetTick();
                    last_rx_tick        = g_bench.t_erase_end;
                    lora_receive_start();
                    state = OTA_RX_STATE_WAIT_PACKET;
                }
                break;

            case OTA_RX_STATE_WAIT_PACKET:
                if ((HAL_GetTick() - last_rx_tick) > OTA_FRAME_TIMEOUT_MS) {
                    err_code = OTA_ERR_RX_TIMEOUT;
                    state    = OTA_RX_STATE_ERROR;
                    break;
                }

                if (lora_receive(rx_buf, sizeof(rx_buf), &rx_len, 50U) == LORA_APP_OK) {
                    uint8_t crc_err = 0U;
                    lora_get_crc_error(&crc_err);
                    if (crc_err == 0U && rx_len >= sizeof(ota_data_pkt_t)) {
                        memcpy(&pkt, rx_buf, sizeof(ota_data_pkt_t));
                        state = OTA_RX_STATE_PROCESS_PACKET;
                        break;
                    }
                }
                lora_receive_start();
                break;

            case OTA_RX_STATE_PROCESS_PACKET:
                /* 1. Lọc gói tin rác, sai node hoặc vượt kích thước slot */
                if (pkt.sof != OTA_PACKET_SOF ||
                    pkt.cmd != OTA_CMD_DATA ||
                    pkt.node_id != OTA_NODE_ID ||
                    pkt.payload_len == 0U ||
                    pkt.payload_len > OTA_CHUNK_SIZE ||
                    (pkt.offset % 4U) != 0U ||
                    (pkt.offset + pkt.payload_len) > total_size ||
                    (pkt.offset + pkt.payload_len) > SLOT_MAX_SIZE) {
                    lora_receive_start();
                    state = OTA_RX_STATE_WAIT_PACKET;
                    break;
                }

                /* Ghi nhận mốc thời gian gói hợp lệ đầu tiên */
                if (!first_pkt_received) {
                    g_bench.t_rx_first_pkt = HAL_GetTick();
                    first_pkt_received     = true;
                }

                /* 2. Gói gửi lại do ESP32 bị mất ACK trước đó -> Không ghi đè Flash */
                if (pkt.frame_index < expected_frame && pkt.offset < bytes_written) {
                    g_bench.retry_count++;
                    last_rx_tick  = HAL_GetTick();
                    ack_frame_idx = pkt.frame_index;
                    state         = OTA_RX_STATE_SEND_ACK;
                    break;
                }

                /* 3. Đúng frame và offset mong đợi -> Ghi Flash */
                if (pkt.frame_index == expected_frame && pkt.offset == bytes_written) {
                    if (!OTA_Flash_WriteChunk(target_addr + pkt.offset, pkt.data, pkt.payload_len)) {
                        err_code = OTA_ERR_FLASH_WRITE;
                        state    = OTA_RX_STATE_ERROR;
                        break;
                    }

                    bytes_written += pkt.payload_len;
                    expected_frame++;
                    last_rx_tick          = HAL_GetTick();
                    g_bench.t_rx_last_pkt = last_rx_tick;
                    ack_frame_idx         = pkt.frame_index;
                    state                 = OTA_RX_STATE_SEND_ACK;
                } else {
                    lora_receive_start();
                    state = OTA_RX_STATE_WAIT_PACKET;
                }
                break;

            case OTA_RX_STATE_SEND_ACK:
                BOOT_SendResponse(OTA_RESP_ACK, ack_frame_idx, OTA_ERR_NONE);
                if (bytes_written >= total_size) {
                    state = OTA_RX_STATE_DONE;
                } else {
                    lora_receive_start();
                    state = OTA_RX_STATE_WAIT_PACKET;
                }
                break;

            default:
                err_code = OTA_ERR_INVALID_APP;
                state    = OTA_RX_STATE_ERROR;
                break;
        }
    }

    return err_code;
}

/* ================= NHẢY SANG APPLICATION ================= */
void BOOT_JumpToApplication(uint32_t app_addr) {
    uint32_t app_sp    = *(__IO uint32_t *)app_addr;
    uint32_t app_reset = *(__IO uint32_t *)(app_addr + 4U);

    if (BOOT_IsValidAppImage(app_addr)) {
        BOOT_Log_UART1("Nhay vao App tai 0x%08lX\r\n", app_addr);
        __disable_irq();
        HAL_RCC_DeInit();
        HAL_DeInit();

        SysTick->CTRL = 0U;
        SysTick->LOAD = 0U;
        SysTick->VAL  = 0U;

        SCB->VTOR = app_addr;
        __set_MSP(app_sp);
        __enable_irq();

        ((void (*)(void))app_reset)();
    } else {
        BOOT_Log_UART1("[CRIT] App tai 0x%08lX khong hop le!\r\n", app_addr);
    }
}

/* ================= LUỒNG ĐIỀU PHỐI CHÍNH ================= */
void BOOT_Main_Handler(void) {
    memset(&g_bench, 0, sizeof(g_bench));
    g_bench.t_ota_start = HAL_GetTick();

    ota_metadata_t meta;
    OTA_Meta_Read(&meta);

#ifndef PING_PONG_FIRMWARE_NONE
    if (meta.active_slot != OTA_SLOT_A && meta.active_slot != OTA_SLOT_B) {
        meta.active_slot = OTA_SLOT_A;
    }
    uint32_t old_app_addr = (meta.active_slot == OTA_SLOT_A) ? SLOT_A_ADDR : SLOT_B_ADDR;
    uint32_t new_app_addr = (meta.active_slot == OTA_SLOT_A) ? SLOT_B_ADDR : SLOT_A_ADDR;
#else
    uint32_t old_app_addr = APP_ADDR;
    uint32_t new_app_addr = APP_ADDR;
#endif

    /* 1. Khởi động bình thường (không có cờ OTA) -> Vào thẳng App hiện tại */
    if (meta.magic_number != OTA_MAGIC_VALUE) {
        __HAL_RCC_CLEAR_RESET_FLAGS();
        BOOT_JumpToApplication(old_app_addr);
        return;
    }

    /* 2. Kiểm tra xem lần reset này có phải do OTA bị lỗi / timeout trước đó không */
    bool is_iwdg_reset = (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != RESET);
    __HAL_RCC_CLEAR_RESET_FLAGS();
    (void)is_iwdg_reset;

    if (meta.last_error != OTA_ERR_NONE) {
            uint8_t err_code = (uint8_t)meta.last_error;
            BOOT_Log_UART1("\r\n[OTA][FAIL] Phat hien loi sau Reset! Ma loi: 0x%02X (%s)\r\n",\
            		err_code, BOOT_GetErrorString(err_code));

#ifndef PING_PONG_FIRMWARE_NONE
            /* ================= NHÁNH 2 SLOT (PING-PONG ROLLBACK) ================= */
            if (lora_bind_phy(false) == LORA_APP_OK) {
                BOOT_SendResponse(OTA_RESP_NACK, 0xFFFFU, err_code);
                HAL_Delay(20U);
            }

            BOOT_RollbackRestoreMetadata(&meta, old_app_addr);
            BOOT_Log_UART1("[OTA][ROLLBACK] Khoi phuc App cu tai 0x%08lX\r\n", old_app_addr);
            BOOT_JumpToApplication(old_app_addr);
            while (1);
#else
        /* ================= NHÁNH 1 SLOT (RESCUE MODE: CHỜ OTA_CMD & NACK 10S) ================= */
        BOOT_Log_UART1("[OTA][RESCUE] Che do 1-Slot: Gui NACK moi 10s va cho lenh OTA moi...\r\n");

        if (lora_bind_phy(false) != LORA_APP_OK) {
            BOOT_Log_UART1("[OTA][CRIT] Loi ket noi LoRa PHY! Thu reset sau 10s...\r\n");
            HAL_Delay(10000U);
            NVIC_SystemReset();
        }
        lora_set_payload_crc(1U);

        /* Gửi NACK lần đầu ngay sau khi reset */
        BOOT_SendResponse(OTA_RESP_NACK, 0xFFFFU, err_code);
        lora_receive_start();

        uint32_t last_nack_tick = HAL_GetTick();
        uint8_t rx_buf[LORA_APP_MAX_PACKET_SIZE];
        uint16_t rx_len = 0U;

        while (1) {
            /* 1. Định kỳ mỗi 10 giây gửi lại bản tin NACK kèm mã lỗi */
            if ((HAL_GetTick() - last_nack_tick) >= 10000U) {
                BOOT_Log_UART1("[OTA][RESCUE] Gui lai NACK (Err: 0x%02X)...\r\n", err_code);
                BOOT_SendResponse(OTA_RESP_NACK, 0xFFFFU, err_code);
                lora_receive_start();
                last_nack_tick = HAL_GetTick();
            }

            /* 2. Lắng nghe gói tin OTA_CMD_START từ Gateway */
            if (lora_receive(rx_buf, sizeof(rx_buf), &rx_len, 50U) == LORA_APP_OK) {
                uint8_t crc_err = 0U;
                lora_get_crc_error(&crc_err);

                if (crc_err == 0U && rx_len >= sizeof(ota_cmd_start_pkt_t)) {
                    const ota_cmd_start_pkt_t *cmd_pkt = (const ota_cmd_start_pkt_t *)rx_buf;

                    if (cmd_pkt->sof == OTA_PACKET_SOF &&
                        cmd_pkt->node_id == OTA_NODE_ID &&
                        cmd_pkt->cmd == OTA_CMD_START &&
                        cmd_pkt->fw_size > 0U &&
                        cmd_pkt->fw_size <= SLOT_MAX_SIZE) {

                        BOOT_Log_UART1("[OTA][RESCUE] Nhan OTA_CMD_START! Ver=0x%08lX, Size=%lu, Frames=%u\r\n",
                                       cmd_pkt->fw_version, cmd_pkt->fw_size, cmd_pkt->total_frames);

                        /* Cập nhật thông số firmware mới vào Metadata và xóa cờ lỗi */
                        meta.magic_number = OTA_MAGIC_VALUE;
                        meta.active_slot  = OTA_SLOT_NONE;
                        meta.fw_size      = cmd_pkt->fw_size;
                        meta.fw_crc32     = cmd_pkt->fw_crc32;
                        meta.fw_version   = cmd_pkt->fw_version;
                        meta.last_error   = OTA_ERR_NONE;
                        OTA_Meta_Write(&meta);

                        /* Phản hồi ACK cho gói START để Gateway bắt đầu bơm DATA */
                        BOOT_SendResponse(OTA_RESP_ACK, 0x0000U, OTA_ERR_NONE);
                        HAL_Delay(10U);

                        /* Thoát vòng lặp cứu hộ -> Chạy thẳng xuống Bước 3 để nạp lại */
                        break;
                    }
                }
                lora_receive_start();
            }
        }
#endif
        }

    /* 3. Bắt đầu quá trình nhận OTA mới */
    BOOT_Log_UART1("\r\n[OTA] Bat dau nhan firmware moi vao 0x%08lX (Size: %lu B)...\r\n",
                   new_app_addr, meta.fw_size);

    /* Đặt sẵn last_error = OTA_ERR_RX_TIMEOUT phòng trường hợp chip treo cứng và IWDG tự reset */
    meta.last_error = OTA_ERR_RX_TIMEOUT;
    OTA_Meta_Write(&meta);

    BOOT_Watchdog_Init(5000U);

    if (lora_bind_phy(false) != LORA_APP_OK) {
        BOOT_FailAndReset(&meta, OTA_ERR_PHY_BIND);
    }
    lora_set_payload_crc(1U);

    /* Nhận các gói dữ liệu */
    ota_err_t status = BOOT_ReceiveFirmwareLoop(new_app_addr, meta.fw_size);
    if (status != OTA_ERR_NONE) {
        BOOT_FailAndReset(&meta, status);
    }

    BOOT_Watchdog_Refresh();

    /* 4. Kiểm tra toàn vẹn Header, CRC32 & Vector Table (Chống Brick) */
    g_bench.t_verify_start = HAL_GetTick();

    if (!BOOT_IsValidAppImage(new_app_addr)) {
        BOOT_FailAndReset(&meta, OTA_ERR_INVALID_APP);
    }

    fw_image_header_t new_hdr;
    if (!BOOT_ReadEmbeddedHeader(new_app_addr, &new_hdr) ||
        new_hdr.fw_size != meta.fw_size ||
        new_hdr.fw_crc32 != meta.fw_crc32) {
        BOOT_FailAndReset(&meta, OTA_ERR_INVALID_HEADER);
    }

    uint32_t calc_crc = OTA_Calc_CRC32(new_app_addr, meta.fw_size);
    if (calc_crc != meta.fw_crc32) {
        BOOT_FailAndReset(&meta, OTA_ERR_CRC_MISMATCH);
    }

    g_bench.t_verify_end = HAL_GetTick();

    /* 5. Thành công: Cập nhật Metadata chuẩn từ Header, đảo slot, in benchmark và khởi động App mới */
    BOOT_Log_UART1("[OTA][SUCCESS] Nap thanh cong! Kich hoat App moi tai 0x%08lX\r\n", new_app_addr);

    meta.magic_number = 0xFFFFFFFFUL;
#ifndef PING_PONG_FIRMWARE_NONE
    meta.active_slot  = (meta.active_slot == OTA_SLOT_A) ? OTA_SLOT_B : OTA_SLOT_A;
#endif
    meta.fw_version   = new_hdr.fw_version;
    meta.last_error   = OTA_ERR_NONE;
    OTA_Meta_Write(&meta);

    BOOT_PrintBenchmarkReport(meta.fw_size, meta.fw_version);

    BOOT_SendResponse(OTA_RESP_ACK, 0xFFFFU, OTA_ERR_NONE);
    HAL_Delay(20U);

    /* Nạp lại bộ đếm 5s cho IWDG để App mới có đủ thời gian khởi tạo ngoại vi */
    BOOT_Watchdog_Refresh();
    BOOT_JumpToApplication(new_app_addr);
}

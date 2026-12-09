
#include "uart_log.h"      /* File header chứa prototype của hàm void Log_UART1(const char *fmt, ...) */
#include "stm32f1xx.h"     /* Đổi thành stm32f4xx.h nếu dùng F4 */
#include <string.h>

/* Bộ con trỏ xâu hằng (lưu trong Flash) làm rõ từng mã lỗi */
static const char * const k_log_descriptions[LOG_EVT_MAX] = {
    [LOG_EVT_NONE]             = "Khong co su kien",
    [LOG_EVT_SYS_BOOT]         = "He thong khoi dong",
    [LOG_EVT_LORA_INIT_OK]     = "Khoi tao LoRa PHY thanh cong",
    [LOG_EVT_LORA_INIT_FAIL]   = "Loi ket noi LoRa PHY (SPI/Magic)",
    [LOG_EVT_LORA_TX_TIMEOUT]  = "Timeout phat goi tin LoRa",
    [LOG_EVT_LORA_CRC_ERR]     = "Goi tin LoRa bi loi CRC",
    [LOG_EVT_OTA_START]        = "Bat dau phien cap nhat OTA",
    [LOG_EVT_OTA_FLASH_ERR]    = "Loi xoa/ghi bo nho Flash",
    [LOG_EVT_OTA_CRC_MISMATCH] = "Sai ma kiem tra CRC32 toan bo Firmware",
    [LOG_EVT_OTA_SUCCESS]      = "Cap nhat OTA thanh cong",
    [LOG_EVT_IWDG_RESET]       = "Phat hien he thong vua reset do Watchdog"
};

/* Ring Buffer 50 phần tử */
typedef struct {
    log_entry_t buffer[LOG_QUEUE_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint16_t count;
} log_ring_queue_t;

static log_ring_queue_t g_log_queue;
static volatile bool g_dump_requested = false;
static uint8_t g_cmd_match_idx = 0U;

extern uint32_t HAL_GetTick(void);

void AsyncLog_Init(void) {
    memset(&g_log_queue, 0, sizeof(g_log_queue));
    g_dump_requested = false;
    g_cmd_match_idx  = 0U;

    /* Bật ngắt nhận RXNE trên USART1 để lắng nghe chuỗi "log" từ laptop */
    USART1->CR1 |= USART_CR1_RXNEIE;
    NVIC_EnableIRQ(USART1_IRQn);
}

/* Trong lúc runtime: Chỉ ghi 3 thông số vào Queue, không đụng tới UART */
void AsyncLog_Push(log_err_code_t code, uint32_t param) {
    if (code >= LOG_EVT_MAX) return;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint16_t head = g_log_queue.head;
    g_log_queue.buffer[head].timestamp_ms = HAL_GetTick();
    g_log_queue.buffer[head].err_code     = code;
    g_log_queue.buffer[head].param        = param;

    g_log_queue.head = (head + 1U) % LOG_QUEUE_SIZE;

    if (g_log_queue.count < LOG_QUEUE_SIZE) {
        g_log_queue.count++;
    } else {
        /* Đầy 50 phần tử -> Ghi đè bản ghi cũ nhất */
        g_log_queue.tail = (g_log_queue.tail + 1U) % LOG_QUEUE_SIZE;
    }

    if (primask == 0U) {
        __enable_irq();
    }
}

/* Gọi trong ngắt USART1_IRQHandler để bắt chuỗi "log" */
void AsyncLog_RxByteCallback(uint8_t byte) {
    if (byte >= 'A' && byte <= 'Z') {
        byte += ('a' - 'A');
    }

    const char target[] = "log";
    if (byte == (uint8_t)target[g_cmd_match_idx]) {
        g_cmd_match_idx++;
        if (g_cmd_match_idx == 3U) {
            g_dump_requested = true;
            g_cmd_match_idx  = 0U;
        }
    } else {
        g_cmd_match_idx = (byte == (uint8_t)'l') ? 1U : 0U;
    }
}

static bool AsyncLog_Pop(log_entry_t *out_entry) {
    bool has_data = false;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (g_log_queue.count > 0U) {
        uint16_t tail = g_log_queue.tail;
        *out_entry = g_log_queue.buffer[tail];
        g_log_queue.tail = (tail + 1U) % LOG_QUEUE_SIZE;
        g_log_queue.count--;
        has_data = true;
    }

    if (primask == 0U) {
        __enable_irq();
    }

    return has_data;
}

/* Khi nhận tín hiệu "log" từ laptop -> Dùng luôn Log_UART1() bắn toàn bộ lên PC */
void AsyncLog_Process(void) {
    if (!g_dump_requested) {
        return;
    }
    g_dump_requested = false;

    log_entry_t entry;
    uint16_t dumped_cnt = 0U;

    Log_UART1("\r\n================ SYSTEM ASYNC LOG DUMP ================\r\n");

    while (AsyncLog_Pop(&entry)) {
        const char *desc = (entry.err_code < LOG_EVT_MAX && k_log_descriptions[entry.err_code] != NULL)
                           ? k_log_descriptions[entry.err_code]
                           : "Unknown Event";

        /* Gọi thẳng hàm Log_UART1 có sẵn của bạn */
        Log_UART1("[%8lu ms] [ERR: 0x%02X] %-40s | Param: 0x%08lX (%lu)\r\n",
                  entry.timestamp_ms,
                  (uint8_t)entry.err_code,
                  desc,
                  entry.param,
                  entry.param);

        dumped_cnt++;
    }

    if (dumped_cnt == 0U) {
        Log_UART1(" (Queue trong - Khong co ban ghi moi)\r\n");
    }

    Log_UART1("=======================================================\r\n");
}

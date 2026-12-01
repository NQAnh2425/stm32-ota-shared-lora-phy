#include "stm32_lora_latency_test.h"
#include "main.h"
#include <string.h>

/* =========================================================
 * 1. BIEN TOAN CUC DEBUG & HANG DOI TINH (FIFO QUEUE)
 * ========================================================= */
volatile stm32_lora_rx_ack_debug_t g_lora_rx_ack_debug;

#define TOTAL_QUEUE_ITEMS           (1U + STM32_RX_TEST_ITERATIONS) /* 1 START + 10 DATA */
#define TEST_WAIT_DATA_TIMEOUT_MS   5000U
#define TEST_TX_ACK_TIMEOUT_MS      1500U

typedef struct {
    stm32_lora_rx_ack_record_t buf[TOTAL_QUEUE_ITEMS];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} rx_latency_queue_t;

rx_latency_queue_t s_rx_queue;
static volatile uint8_t   s_dio0_irq_triggered = 0U;
static volatile uint32_t  s_dio0_irq_timestamp = 0U;

/* =========================================================
 * 2. KHOI TAO BO DEM CHU KY DWT (ARM Cortex-M3/M4/M7/M33)
 * ========================================================= */
static bool dwt_cyccnt_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

#if defined(DWT_LAR_KEY) || (defined(__CORTEX_M) && (__CORTEX_M == 7U))
    DWT->LAR = 0xC5ACCE55UL;
#endif

    DWT->CYCCNT = 0UL;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;

    uint32_t c1 = DWT->CYCCNT;
    __NOP();
    __NOP();
    __NOP();
    return (DWT->CYCCNT > c1);
}

static inline uint32_t dwt_get_cycles(void)
{
    return DWT->CYCCNT;
}

/* =========================================================
 * 3. CAC HAM THAO TAC QUEUE TINH
 * ========================================================= */
static void queue_reset(rx_latency_queue_t *q)
{
    q->head  = 0U;
    q->tail  = 0U;
    q->count = 0U;
}

static bool queue_push(rx_latency_queue_t *q, const stm32_lora_rx_ack_record_t *item)
{
    if (q->count >= TOTAL_QUEUE_ITEMS) {
        return false;
    }
    q->buf[q->tail] = *item;
    q->tail = (uint8_t)((q->tail + 1U) % TOTAL_QUEUE_ITEMS);
    q->count++;
    return true;
}

static bool queue_pop(rx_latency_queue_t *q, stm32_lora_rx_ack_record_t *out_item)
{
    if (q->count == 0U) {
        return false;
    }
    *out_item = q->buf[q->head];
    q->head = (uint8_t)((q->head + 1U) % TOTAL_QUEUE_ITEMS);
    q->count--;
    return true;
}

/* =========================================================
 * 4. TRINH PHUC VU NGAT DIO0 (GOI TU EXTI CALLBACK PB9)
 * ========================================================= */
void STM32_LoRa_LatencyTest_Dio0IrqHandler(void)
{
    s_dio0_irq_timestamp = DWT->CYCCNT;
    s_dio0_irq_triggered = 1U;
}

/* =========================================================
 * 5. DO 1 VONG NHAN GOI & DANH GIA HIEU SUAT HAM api->send()
 * ========================================================= */
static stm32_lora_rx_ack_record_t measure_rx_packet_and_eval_send(const lora_phy_api_t *api,
                                                                   lora_phy_context_t *ctx,
                                                                   uint8_t my_node_id,
                                                                   uint8_t expected_cmd,
                                                                   uint8_t iter_num,
                                                                   bool infinite_wait)
{
    stm32_lora_rx_ack_record_t rec;
    memset(&rec, 0, sizeof(rec));
    rec.iter     = iter_num;
    rec.cmd_type = expected_cmd;

    uint8_t  irq_flags = 0U;
    uint8_t  clear_irq = 0xFFU;
    uint16_t ack_idx   = 0U;
    uint8_t irq_msk = 0;

    /* ---------------------------------------------------------
     * MOC 1: Chuyen sang che do nhan & bat ngat DIO0 RX_DONE
     * --------------------------------------------------------- */
    rec.c_rx_setup_start = dwt_get_cycles();

    if (api->set_mode(ctx, STNBY_MODE) != LORA_OK) {
        rec.err_step = -10;
        return rec;
    }

    api->write_regs(ctx, RegIrqFlags, &clear_irq, 1U);
    s_dio0_irq_triggered = 0U;

    if (api->set_dio0_irq(ctx, LORA_PHY_DIO0_RX_DONE) != LORA_OK) {
        rec.err_step = -11;
        return rec;
    }

    if (api->set_mode(ctx, RXCONTIN_MODE) != LORA_OK) {
        rec.err_step = -12;
        return rec;
    }

    /* ---------------------------------------------------------
     * MOC 2: Bat dau cho goi tin tu ESP32-S3
     * --------------------------------------------------------- */
    rec.c_wait_cmd_start = dwt_get_cycles();

    uint32_t wait_start_cyc   = rec.c_wait_cmd_start;
    uint32_t wait_timeout_cyc = (SystemCoreClock / 1000UL) * TEST_WAIT_DATA_TIMEOUT_MS;

    while (1) {
        if ((!infinite_wait) && ((dwt_get_cycles() - wait_start_cyc) >= wait_timeout_cyc)) {
            rec.err_step = -20;
            api->set_dio0_irq(ctx, LORA_PHY_IRQ_NONE);
            api->set_mode(ctx, STNBY_MODE);
            return rec;
        }

        if (s_dio0_irq_triggered == 0U) {
            continue;
        }

        /* ---------------------------------------------------------
         * MOC 3: Co RX done (ngat EXTI PB9 DIO0 RX_DONE)
         * --------------------------------------------------------- */
        rec.c_rx_done_irq    = s_dio0_irq_timestamp;
        s_dio0_irq_triggered = 0U;

        api->get_irq_flags(ctx, &irq_flags);
        api->write_regs(ctx, RegIrqFlags, &clear_irq, 1U);

        if ((irq_flags & LORA_PHY_IRQ_RX_DONE) == 0U) {
            continue;
        }
        if ((irq_flags & LORA_PHY_IRQ_PAYLOAD_CRC_ERR) != 0U) {
            continue;
        }

        uint8_t rx_bytes     = 0U;
        uint8_t fifo_rx_addr = 0U;
        uint8_t rx_buf[160]  = {0};

        api->read_regs(ctx, RegRxNbBytes, &rx_bytes, 1U);
        api->read_regs(ctx, RegFiFoRxCurrentAddr, &fifo_rx_addr, 1U);
        api->write_regs(ctx, RegFiFoAddPtr, &fifo_rx_addr, 1U);

        uint16_t read_len = (rx_bytes <= sizeof(rx_buf)) ? rx_bytes : sizeof(rx_buf);
        if (read_len == 0U) {
            continue;
        }

        api->read_regs(ctx, RegFiFo, rx_buf, read_len);

        if ((expected_cmd == OTA_CMD_START) && (read_len >= sizeof(ota_cmd_start_pkt_t))) {
            ota_cmd_start_pkt_t start_pkt;
            memcpy(&start_pkt, rx_buf, sizeof(ota_cmd_start_pkt_t));

            if ((start_pkt.sof == OTA_PACKET_SOF) &&
                (start_pkt.cmd == OTA_CMD_START) &&
                (start_pkt.node_id == my_node_id)) {
                /* MOC 4: Xac thuc xong OTA_CMD_START (20B) */
                rec.c_fifo_read_done = dwt_get_cycles();
                ack_idx              = 0U;
                rec.rx_frame_index   = 0U;
                rec.rx_payload_len   = (uint16_t)sizeof(ota_cmd_start_pkt_t);
                break;
            }
        } else if ((expected_cmd == OTA_CMD_DATA) && (read_len >= sizeof(ota_data_pkt_t))) {
            ota_data_pkt_t data_pkt;
            memcpy(&data_pkt, rx_buf, sizeof(ota_data_pkt_t));

            if ((data_pkt.sof == OTA_PACKET_SOF) &&
                (data_pkt.cmd == OTA_CMD_DATA) &&
                (data_pkt.node_id == my_node_id)) {
                /* MOC 4: Xac thuc xong OTA_CMD_DATA (140B) */
                rec.c_fifo_read_done = dwt_get_cycles();
                ack_idx              = data_pkt.frame_index;
                rec.rx_frame_index   = ack_idx;
                rec.rx_payload_len   = data_pkt.payload_len;
                break;
            }
        }
    }

    /* ---------------------------------------------------------
     * MOC 5: Tao frame phan hoi OTA_RESP_ACK (8B)
     * --------------------------------------------------------- */
    rec.c_build_ack_start = dwt_get_cycles();

    ota_resp_pkt_t ack_pkt = {
        .sof             = OTA_PACKET_SOF,
        .status          = OTA_RESP_ACK,
        .node_id         = my_node_id,
        .ack_frame_index = ack_idx,
        .error_code      = OTA_ERR_NONE,
        .reserved        = 0U
    };

    /* ---------------------------------------------------------
     * MOC 6: Dua ve STANDBY, xoa co cu, bat DIO0 TX_DONE & goi api->send()
     * --------------------------------------------------------- */
    if (api->set_mode(ctx, STNBY_MODE) != LORA_OK) {
        rec.err_step = -60;
        return rec;
    }

    api->write_regs(ctx, RegIrqFlags, &clear_irq, 1U);
    s_dio0_irq_triggered = 0U;
    s_dio0_irq_timestamp = 0UL;

    if (api->set_dio0_irq(ctx, LORA_PHY_DIO0_TX_DONE) != LORA_OK) {
        rec.err_step = -61;
        return rec;
    }

    rec.c_tx_ack_start = dwt_get_cycles();

    api->read_regs(ctx, RegIrqFlagsMask, &irq_msk,1);

    /* Ham send() thuc hien nap FIFO, bat TX, va polling co TxDone trong RegIrqFlags */
    int32_t send_ret = api->send(ctx,
                                 (const uint8_t *)&ack_pkt,
                                 (uint16_t)sizeof(ack_pkt),
                                 TEST_TX_ACK_TIMEOUT_MS);
    api->read_regs(ctx, 0x01, &irq_msk, 1);

    /* ---------------------------------------------------------
     * MOC 7b: Thoat ham api->send()
     * --------------------------------------------------------- */
    rec.c_send_api_return = dwt_get_cycles();

    /* ---------------------------------------------------------
     * MOC 7a: Suon len DIO0 TX_DONE (phan cung vua phat xong)
     * --------------------------------------------------------- */
    rec.c_dio0_tx_done_hw = (s_dio0_irq_triggered != 0U) ? s_dio0_irq_timestamp : rec.c_send_api_return;

    if (send_ret == LORA_OK) {
        rec.success  = true;
        rec.err_step = 0;
    } else {
        rec.err_step = -70;
    }

    api->set_dio0_irq(ctx, LORA_PHY_IRQ_NONE);
    api->set_mode(ctx, STNBY_MODE);

    return rec;
}

/* =========================================================
 * 6. TINH TOAN THOI GIAN & RUT QUEUE RA BIEN TOAN CUC DEBUG
 * ========================================================= */
static void compute_record_metrics(stm32_lora_rx_ack_record_t *rec, uint32_t cycles_per_us)
{
    rec->us_rx_setup = (rec->c_wait_cmd_start - rec->c_rx_setup_start) / cycles_per_us;

    if (rec->success) {
        rec->us_wait_cmd         = (rec->c_rx_done_irq     - rec->c_wait_cmd_start) / cycles_per_us;
        rec->us_fifo_read_parse  = (rec->c_fifo_read_done  - rec->c_rx_done_irq)    / cycles_per_us;
        rec->us_hw_tx_air_time   = (rec->c_dio0_tx_done_hw - rec->c_tx_ack_start)   / cycles_per_us;
        rec->us_sw_poll_overhead = (rec->c_send_api_return - rec->c_dio0_tx_done_hw)/ cycles_per_us;

        rec->cyc_send_total      = (rec->c_send_api_return - rec->c_tx_ack_start);
        rec->us_send_total       = rec->cyc_send_total / cycles_per_us;
        rec->us_turnaround_time  = (rec->c_send_api_return - rec->c_rx_done_irq)    / cycles_per_us;
    }
}

static void store_results_to_global_debug(void)
{
    stm32_lora_rx_ack_record_t rec;
    uint64_t sum_send_cycles = 0ULL;
    uint64_t sum_poll_us     = 0ULL;
    uint32_t ok_count        = 0UL;
    uint32_t fail_count      = 0UL;
    uint32_t data_idx        = 0UL;
    uint32_t cycles_per_us   = SystemCoreClock / 1000000UL;

    if (cycles_per_us == 0UL) {
        cycles_per_us = 1UL;
    }

    /* Phan tu dau tien trong queue la OTA_CMD_START */
    if (queue_pop(&s_rx_queue, &rec)) {
        compute_record_metrics(&rec, cycles_per_us);
        g_lora_rx_ack_debug.start_record = rec;
    }

    /* 10 phan tu tiep theo la OTA_CMD_DATA */
    while (queue_pop(&s_rx_queue, &rec) && (data_idx < STM32_RX_TEST_ITERATIONS)) {
        compute_record_metrics(&rec, cycles_per_us);

        if (rec.success) {
            sum_send_cycles += rec.cyc_send_total;
            sum_poll_us     += rec.us_sw_poll_overhead;
            ok_count++;
        } else {
            fail_count++;
        }

        g_lora_rx_ack_debug.data_records[data_idx] = rec;
        data_idx++;
    }

    g_lora_rx_ack_debug.sys_core_clock_hz = SystemCoreClock;
    g_lora_rx_ack_debug.data_ok_count     = ok_count;
    g_lora_rx_ack_debug.data_fail_count   = fail_count;

    if (ok_count > 0UL) {
        g_lora_rx_ack_debug.avg_send_cycles      = (uint32_t)(sum_send_cycles / ok_count);
        g_lora_rx_ack_debug.avg_send_us          = g_lora_rx_ack_debug.avg_send_cycles / cycles_per_us;
        g_lora_rx_ack_debug.avg_poll_overhead_us = (uint32_t)(sum_poll_us / ok_count);
    }

    g_lora_rx_ack_debug.test_completed = true;
}

/* =========================================================
 * 7. HAM CHINH KICH HOAT BAI TEST DANH GIA HIEU SUAT api->send()
 * ========================================================= */
void STM32_LoRa_RunFullOtaLatencyTest(const lora_phy_api_t *api,
                                      lora_phy_context_t *ctx,
                                      uint8_t my_node_id)
{
    memset((void *)&g_lora_rx_ack_debug, 0, sizeof(g_lora_rx_ack_debug));

    if ((api == NULL) || (ctx == NULL)) {
        g_lora_rx_ack_debug.start_record.err_step = -1;
        return;
    }

    if (!dwt_cyccnt_init()) {
        g_lora_rx_ack_debug.start_record.err_step = -2;
        return;
    }

    queue_reset(&s_rx_queue);

    /* Buoc 1: Cho vo han goi OTA_CMD_START (20B) va gui ACK qua api->send() */
    stm32_lora_rx_ack_record_t start_rec = measure_rx_packet_and_eval_send(
        api, ctx, my_node_id, OTA_CMD_START, 0U, true);
    queue_push(&s_rx_queue, &start_rec);

    if (!start_rec.success) {
        store_results_to_global_debug();
        return;
    }

    /* Buoc 2: Nhan lien tiep 10 goi OTA_CMD_DATA (140B) va gui ACK qua api->send() */
    for (uint8_t i = 0U; i < STM32_RX_TEST_ITERATIONS; i++) {
        stm32_lora_rx_ack_record_t data_rec = measure_rx_packet_and_eval_send(
            api, ctx, my_node_id, OTA_CMD_DATA, (uint8_t)(i + 1U), false);
        queue_push(&s_rx_queue, &data_rec);
    }

    store_results_to_global_debug();
}

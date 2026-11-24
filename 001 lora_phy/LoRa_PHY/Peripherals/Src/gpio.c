/**
 * @file    gpio.c
 * @brief   Trình điều khiển (Driver) cấu hình và quản lý chân GPIO cho STM32F103.
 * @details Cung cấp các hàm cấu hình chế độ hoạt động (Input, Output, Alternate Function, Analog),
 *          tốc độ chuyển mạch, điện trở kéo lên/xuống, ánh xạ chân ngoại vi (AFIO Remap)
 *          và các thao tác đọc, ghi, đảo trạng thái chân nguyên tử (atomic).
 */

#include "gpio.h"
#include "rcc_def.h"
#include <stddef.h>

/* Giá trị mã hóa 4 bit [CNF1:CNF0 | MODE1:MODE0] cho thanh ghi CRL/CRH */
#define GPIO_CF_INPUT_ANALOG        (0x0U)  /* CNF = 00 (Analog), MODE = 00 (Input) */
#define GPIO_CF_INPUT_FLOATING      (0x4U)  /* CNF = 01 (Floating), MODE = 00 (Input) */
#define GPIO_CF_INPUT_PU_PD         (0x8U)  /* CNF = 10 (Pull-up/Pull-down), MODE = 00 (Input) */

#define GPIO_CF_OUTPUT_PP           (0x1U)  /* CNF = 00 (General Push-Pull), MODE = 01 (10MHz mặc định) */
#define GPIO_CF_OUTPUT_OD           (0x5U)  /* CNF = 01 (General Open-Drain), MODE = 01 (10MHz mặc định) */

#define GPIO_CF_AF_OUTPUT_PP        (0x9U)  /* CNF = 10 (Alt-Func Push-Pull), MODE = 01 (10MHz mặc định) */
#define GPIO_CF_AF_OUTPUT_OD        (0xDU)  /* CNF = 11 (Alt-Func Open-Drain), MODE = 01 (10MHz mặc định) */

/* ============================================================================
 * CÁC HÀM NỘI BỘ (STATIC HELPER FUNCTIONS)
 * ============================================================================ */

/**
 * function : gpio_port_clock_enable
 * @input   : port - Con trỏ tới thanh ghi của Port GPIO cần cấp xung nhịp (GPIOA..GPIOE).
 * @output  : None
 */
static void gpio_port_clock_enable(GPIO_TypeDef *port)
{
    /* Bước 1: Kiểm tra địa chỉ Port và bật bit cấp clock tương ứng trên bus APB2 */
    if (port == GPIOA)      { RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; }
    else if (port == GPIOB) { RCC->APB2ENR |= RCC_APB2ENR_IOPBEN; }
    else if (port == GPIOC) { RCC->APB2ENR |= RCC_APB2ENR_IOPCEN; }
    else if (port == GPIOD) { RCC->APB2ENR |= RCC_APB2ENR_IOPDEN; }
    else if (port == GPIOE) { RCC->APB2ENR |= RCC_APB2ENR_IOPEEN; }
}

/**
 * function : gpio_set_pin_mode
 * @input   : port - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin  - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 *            mode - Chế độ hoạt động của chân (thuộc enum gpio_mode_e).
 * @output  : None
 */
static void gpio_set_pin_mode(GPIO_TypeDef *port, gpio_num_e pin, gpio_mode_e mode)
{
    volatile uint32_t *ptr;
    uint32_t shift;
    uint32_t config;

    /* Bước 1: Kiểm tra tính hợp lệ của chỉ số chân */
    if (pin > GPIO_PIN_15)
    {
        return;
    }

    /* Bước 2: Xác định thanh ghi CRL (Pin 0..7) hoặc CRH (Pin 8..15) và vị trí dịch bit */
    if (pin < GPIO_PIN_8)
    {
        ptr = &(port->CRL);
        shift = (uint32_t)pin * 4U;
    }
    else
    {
        ptr = &(port->CRH);
        shift = ((uint32_t)pin - 8U) * 4U;
    }

    /* Bước 3: Ánh xạ chế độ hoạt động sang mã cấu hình 4 bit tương ứng */
    switch (mode)
    {
        case GPIO_MODE_INPUT_ANALOG:
            config = GPIO_CF_INPUT_ANALOG;
            break;

        case GPIO_MODE_INPUT:
        case GPIO_MODE_INPUT_FLOATING:
            config = GPIO_CF_INPUT_FLOATING;
            break;

        case GPIO_MODE_INPUT_PU_PD:
            config = GPIO_CF_INPUT_PU_PD;
            break;

        case GPIO_MODE_OUTPUT_PP:
            config = GPIO_CF_OUTPUT_PP;
            break;

        case GPIO_MODE_OUTPUT_OD:
            config = GPIO_CF_OUTPUT_OD;
            break;

        case GPIO_MODE_ALTFUNC_OUTPUT_PP:
            config = GPIO_CF_AF_OUTPUT_PP;
            break;

        case GPIO_MODE_ALTFUNC_OUTPUT_OD:
            config = GPIO_CF_AF_OUTPUT_OD;
            break;

        default:
            return;
    }

    /* Bước 4: Xóa 4 bit cấu hình cũ và nạp giá trị mới trong một lần ghi duy nhất */
    *ptr = (*ptr & ~(0xFU << shift)) | (config << shift);
}

/**
 * function : gpio_set_pin_speed
 * @input   : port  - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin   - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 *            mode  - Chế độ hoạt động hiện tại của chân (để loại trừ các mode Input).
 *            speed - Tốc độ chuyển mạch đầu ra (2MHz, 10MHz, 50MHz).
 * @output  : None
 */
static void gpio_set_pin_speed(GPIO_TypeDef *port, gpio_num_e pin, gpio_mode_e mode, gpio_speed_e speed)
{
    volatile uint32_t *ptr;
    uint32_t shift;
    uint32_t spd_bits;

    /* Bước 1: Bỏ qua nếu chân đang ở chế độ Input (bắt buộc giữ MODE[1:0] = 00) */
    if (mode <= GPIO_MODE_INPUT_PU_PD)
    {
        return;
    }

    /* Bước 2: Chuẩn hóa tốc độ (nếu truyền 0 ở chế độ Output thì ép về mức thấp nhất 2MHz) */
    spd_bits = (speed == GPIO_SPEED_NONE_INPUT) ? (uint32_t)GPIO_SPEED_LOW : ((uint32_t)speed & 0x3U);

    /* Bước 3: Xác định thanh ghi CRL hoặc CRH và vị trí dịch bit */
    if (pin < GPIO_PIN_8)
    {
        ptr = &(port->CRL);
        shift = (uint32_t)pin * 4U;
    }
    else
    {
        ptr = &(port->CRH);
        shift = ((uint32_t)pin - 8U) * 4U;
    }

    /* Bước 4: Chỉ ghi đè 2 bit thấp MODE[1:0], giữ nguyên 2 bit cao CNF[1:0] */
    *ptr = (*ptr & ~(0x3U << shift)) | (spd_bits << shift);
}

/**
 * function : gpio_set_pin_pull
 * @input   : port - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin  - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 *            mode - Chế độ hoạt động hiện tại của chân.
 *            pull - Kiểu điện trở kéo (GPIO_PULL_NONE, GPIO_PULL_UP, GPIO_PULL_DOWN).
 * @output  : None
 */
static void gpio_set_pin_pull(GPIO_TypeDef *port, gpio_num_e pin, gpio_mode_e mode, gpio_pull_e pull)
{
    /* Bước 1: Chỉ thiết lập điện trở kéo khi chân ở chế độ Input Pull-up/Pull-down */
    if (mode != GPIO_MODE_INPUT_PU_PD)
    {
        return;
    }

    /* Bước 2: Dùng thanh ghi BSRR để set/reset bit ODR tương ứng một cách nguyên tử */
    if (pull == GPIO_PULL_UP)
    {
        port->BSRR = (1U << (uint32_t)pin);             /* ODR = 1 -> Kích hoạt Pull-up */
    }
    else if (pull == GPIO_PULL_DOWN)
    {
        port->BSRR = (1U << ((uint32_t)pin + 16U));     /* ODR = 0 -> Kích hoạt Pull-down */
    }
}

/**
 * function : gpio_set_alt_func
 * @input   : alternate - Cấu hình ánh xạ chân ngoại vi (thuộc enum gpio_alt_e).
 * @output  : None
 */
static void gpio_set_alt_func(gpio_alt_e alternate)
{
    /* Bước 1: Thoát ngay nếu không sử dụng tính năng Remap chân ngoại vi */
    if (alternate == GPIO_AF_REMAP_NONE)
    {
        return;
    }

    /* Bước 2: Bắt buộc bật clock cho bộ AFIO trước khi thao tác thanh ghi MAPR */
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;

    /* Bước 3: Đọc MAPR, xóa vùng bit SWJ_CFG (Write-Only) và giữ lại chuẩn nạp SWD */
    uint32_t mapr = (AFIO->MAPR & ~AFIO_MAPR_SWJ_CFG_Msk) | AFIO_MAPR_SWJ_CFG_JTAGDISABLE;

    /* Bước 4: Thiết lập bit Remap tương ứng với ngoại vi được chọn */
    switch (alternate)
    {
        case GPIO_AF_SPI1_REMAP:   mapr |= AFIO_MAPR_SPI1_REMAP; break;
        case GPIO_AF_I2C1_REMAP:   mapr |= AFIO_MAPR_I2C1_REMAP; break;
        case GPIO_AF_USART1_REMAP: mapr |= AFIO_MAPR_USART1_REMAP; break;
        case GPIO_AF_USART2_REMAP: mapr |= AFIO_MAPR_USART2_REMAP; break;
        case GPIO_AF_USART3_REMAP:
            mapr = (mapr & ~AFIO_MAPR_USART3_REMAP_Msk) | AFIO_MAPR_USART3_REMAP_PARTIALREMAP;
            break;
        case GPIO_AF_TIM1_REMAP:
            mapr = (mapr & ~AFIO_MAPR_TIM1_REMAP_Msk) | AFIO_MAPR_TIM1_REMAP_FULLREMAP;
            break;
        case GPIO_AF_TIM2_REMAP:
            mapr = (mapr & ~AFIO_MAPR_TIM2_REMAP_Msk) | AFIO_MAPR_TIM2_REMAP_FULLREMAP;
            break;
        case GPIO_AF_TIM3_REMAP:
            mapr = (mapr & ~AFIO_MAPR_TIM3_REMAP_Msk) | AFIO_MAPR_TIM3_REMAP_FULLREMAP;
            break;
        case GPIO_AF_TIM4_REMAP:   mapr |= AFIO_MAPR_TIM4_REMAP; break;
        default: break;
    }

    /* Bước 5: Ghi giá trị cấu hình hoàn chỉnh xuống thanh ghi AFIO->MAPR */
    AFIO->MAPR = mapr;
}


/**
 * function : gpio_pin_config
 * @input   : port      - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin       - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 *            mode      - Chế độ hoạt động của chân (Input, Output, AltFunc, Analog).
 *            alternate - Cấu hình chuyển đổi vị trí chân ngoại vi (Remap).
 *            out_type  - Kiểu ngõ ra (Push-Pull hoặc Open-Drain).
 *            speed     - Tốc độ chuyển mạch ngõ ra (2MHz, 10MHz, 50MHz).
 *            pull      - Kiểu điện trở kéo lên/xuống (Pull-up, Pull-down, None).
 * @output  : None
 */


/* ============================================================================
 * CÁC HÀM GIAO TIẾP CÔNG KHAI (PUBLIC API FUNCTIONS)
 * ============================================================================ */


void gpio_pin_config(GPIO_TypeDef *port, gpio_num_e pin, gpio_mode_e mode, gpio_alt_e alternate,
                     gpio_out_type_e out_type, gpio_speed_e speed, gpio_pull_e pull)
{
    /* Bước 1: Kiểm tra con trỏ Port hợp lệ và giới hạn chỉ số chân */
    if ((port == NULL) || (pin > GPIO_PIN_15))
    {
        return;
    }

    /* Bước 2: Đồng bộ tham số mode với out_type và pull để tránh xung đột cấu hình */
    if (mode == GPIO_MODE_INPUT)
    {
        mode = (pull == GPIO_PULL_NONE) ? GPIO_MODE_INPUT_FLOATING : GPIO_MODE_INPUT_PU_PD;
    }
    else if (out_type == GPIO_OTYPE_OD)
    {
        if (mode == GPIO_MODE_OUTPUT_PP)
        {
        	mode = GPIO_MODE_OUTPUT_OD;
        }
        else if (mode == GPIO_MODE_ALTFUNC_OUTPUT_PP)
        {
        	mode = GPIO_MODE_ALTFUNC_OUTPUT_OD;
        }
    }

    /* Bước 3: Cấp xung nhịp cho Port và cấu hình ánh xạ chân ngoại vi (nếu có) */
    gpio_port_clock_enable(port);
    gpio_set_alt_func(alternate);

    /* Bước 4: Cấu hình Mode (CNF), Speed (MODE) và điện trở kéo (ODR) theo đúng trình tự */
    gpio_set_pin_mode(port, pin, mode);
    gpio_set_pin_speed(port, pin, mode, speed);
    gpio_set_pin_pull(port, pin, mode, pull);
}

/**
 * function : gpio_write_pin
 * @input   : port  - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin   - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 *            state - Mức logic cần xuất ra chân (0: mức thấp, khác 0: mức cao).
 * @output  : None
 */
void gpio_write_pin(GPIO_TypeDef *port, gpio_num_e pin, uint8_t state)
{
    /* Bước 1: Kiểm tra tính hợp lệ của tham số đầu vào */
    if ((port == NULL) || (pin > GPIO_PIN_15))
    {
        return;
    }

    /* Bước 2: Sử dụng thanh ghi BSRR để xuất mức logic cao/thấp nguyên tử (atomic) */
    if (state != 0U)
    {
        port->BSRR = (1U << (uint32_t)pin);
    }
    else
    {
        port->BSRR = (1U << ((uint32_t)pin + 16U));
    }
}

/**
 * function : gpio_read_pin
 * @input   : port - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin  - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 * @output  : uint8_t - Trạng thái logic hiện tại của chân (0: mức thấp, 1: mức cao).
 */
uint8_t gpio_read_pin(GPIO_TypeDef *port, gpio_num_e pin)
{
    /* Bước 1: Kiểm tra tính hợp lệ của tham số đầu vào */
    if ((port == NULL) || (pin > GPIO_PIN_15))
    {
        return 0U;
    }

    /* Bước 2: Đọc bit tương ứng trong thanh ghi IDR và chuẩn hóa về 0 hoặc 1 */
    return ((port->IDR & (1U << (uint32_t)pin)) != 0U) ? 1U : 0U;
}

/**
 * function : gpio_toggle_pin
 * @input   : port - Con trỏ tới thanh ghi của Port GPIO (GPIOA..GPIOE).
 *            pin  - Số thứ tự chân trên Port (GPIO_PIN_0 đến GPIO_PIN_15).
 * @output  : None
 */
void gpio_toggle_pin(GPIO_TypeDef *port, gpio_num_e pin)
{
    /* Bước 1: Kiểm tra tính hợp lệ của tham số đầu vào */
    if ((port == NULL) || (pin > GPIO_PIN_15))
    {
        return;
    }

    /* Bước 2: Đọc trạng thái hiện tại từ ODR và dùng BSRR để đảo trạng thái an toàn */
    uint32_t mask = (1U << (uint32_t)pin);
    port->BSRR = ((port->ODR & mask) != 0U) ? (mask << 16U) : mask;
}



void gpio_init(void)
{
	gpio_pin_config(CS_port, CS_pin, GPIO_MODE_OUTPUT_PP, GPIO_AF_REMAP_NONE, GPIO_OTYPE_PP, GPIO_SPEED_LOW, GPIO_PULL_NONE);
	gpio_pin_config(RS_port,RS_pin , GPIO_MODE_OUTPUT_PP, GPIO_AF_REMAP_NONE, GPIO_OTYPE_PP, GPIO_SPEED_LOW, GPIO_PULL_NONE);
	gpio_write_pin(CS_port, CS_pin,1);
	gpio_write_pin(RS_port, RS_pin,1);
}


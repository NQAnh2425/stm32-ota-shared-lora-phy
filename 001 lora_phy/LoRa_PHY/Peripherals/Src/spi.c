/*
 * spi.c
 *
 * Created on: Nov 22, 2026
 * Author: Admin
 */

#include "spi.h"
#include <stddef.h>

/* Baud rate prescaler selections */
#define SPI_CR1_BR_DIV2                  (0x0UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV4                  (0x1UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV8                  (0x2UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV16                 (0x3UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV32                 (0x4UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV64                 (0x5UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV128                (0x6UL << SPI_CR1_BR_Pos)
#define SPI_CR1_BR_DIV256                (0x7UL << SPI_CR1_BR_Pos)

// Enable / Disable SPI peripheral
#define SPI_ENABLE(SPI)                  ((SPI)->CR1 |=  SPI_CR1_SPE_Msk)
#define SPI_DISABLE(SPI)                 ((SPI)->CR1 &= ~SPI_CR1_SPE_Msk)

// Select data frame format macros
#define SPI_DFF_8B(SPI)                  ((SPI)->CR1 &= ~SPI_CR1_DFF_Msk)
#define SPI_DFF_16B(SPI)                 ((SPI)->CR1 |=  SPI_CR1_DFF_Msk)
#define SPI_MSB_FIRST(SPI)               ((SPI)->CR1 &= ~SPI_CR1_LSBFIRST_Msk)
#define SPI_LSB_FIRST(SPI)               ((SPI)->CR1 |=  SPI_CR1_LSBFIRST_Msk)

// Software slave management
#define SPI_SSM_ENABLE(SPI)              ((SPI)->CR1 |=  (SPI_CR1_SSM_Msk | SPI_CR1_SSI_Msk))
#define SPI_SSM_DISABLE(SPI)             ((SPI)->CR1 &= ~(SPI_CR1_SSM_Msk | SPI_CR1_SSI_Msk))

// Slave select output enable (CR2)
#define SPI_SSOE_ENABLE(SPI)             ((SPI)->CR2 |=  SPI_CR2_SSOE_Msk)
#define SPI_SSOE_DISABLE(SPI)            ((SPI)->CR2 &= ~SPI_CR2_SSOE_Msk)

// Clock phase and clock polarity config macros
#define SPI_CPOL_LOW(SPI)                ((SPI)->CR1 &= ~SPI_CR1_CPOL_Msk)
#define SPI_CPOL_HI(SPI)                 ((SPI)->CR1 |=  SPI_CR1_CPOL_Msk)
#define SPI_CPHA_FIRST_EDG(SPI)          ((SPI)->CR1 &= ~SPI_CR1_CPHA_Msk)
#define SPI_CPHA_SECOND_EDG(SPI)         ((SPI)->CR1 |=  SPI_CR1_CPHA_Msk)

// Select mode macro
#define SPI_MODE_MASTER(SPI)             ((SPI)->CR1 |=  SPI_CR1_MSTR_Msk)
#define SPI_MODE_SLAVE(SPI)              ((SPI)->CR1 &= ~SPI_CR1_MSTR_Msk)

/**
 * Pin configure
 */
static void spi_pin_config(void)
{
    // SCK & MOSI: Alternate Function Push-Pull
    gpio_pin_config(SCK_port, SCK_pin, GPIO_MODE_ALTFUNC_OUTPUT_PP, GPIO_AF_REMAP_NONE,
                    GPIO_OTYPE_PP, GPIO_SPEED_HIGH, GPIO_PULL_NONE);
    gpio_pin_config(MOSI_port, MOSI_pin, GPIO_MODE_ALTFUNC_OUTPUT_PP, GPIO_AF_REMAP_NONE,
                    GPIO_OTYPE_PP, GPIO_SPEED_HIGH, GPIO_PULL_NONE);

    // MISO: Input Floating (Master nhan du lieu)
    gpio_pin_config(MISO_port, MISO_pin, GPIO_MODE_INPUT_FLOATING, GPIO_AF_REMAP_NONE,
                    GPIO_OTYPE_PP, GPIO_SPEED_HIGH, GPIO_PULL_NONE);

    // CS: General Purpose Output Push-Pull (quan ly bang phan mem)
    gpio_pin_config(CS_port, CS_pin, GPIO_MODE_OUTPUT_PP, GPIO_AF_REMAP_NONE,
                    GPIO_OTYPE_PP, GPIO_SPEED_HIGH, GPIO_PULL_NONE);

    // Keo CS len muc cao (idle) ngay khi khoi tao
    CS_port->BSRR = (1U << CS_pin);
}

// Configure baudrate <= 10MHz
static void spi_baudrate_config(void)
{
    uint32_t pclk2 = lora_phy_rcc_get_pclk2_freq();
    SPI1->CR1 &= ~SPI_CR1_BR_Msk;

    if (pclk2 > 40000000UL)
    {
        SPI1->CR1 |= SPI_CR1_BR_DIV8;   // VD: 72MHz / 8 = 9MHz <= 10MHz
    }
    else if (pclk2 > 20000000UL)
    {
        SPI1->CR1 |= SPI_CR1_BR_DIV4;   // VD: 36MHz / 4 = 9MHz <= 10MHz
    }
    else
    {
        SPI1->CR1 |= SPI_CR1_BR_DIV2;   // VD: 8MHz / 2 = 4MHz <= 10MHz
    }
}

void spi_init_master(void)
{
    // 1. Bat clock cho SPI1 (APB2)
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // 2. Cau hinh chan GPIO
    spi_pin_config();

    // 3. Dam bao SPI dang tat truoc khi cau hinh
    SPI_DISABLE(SPI1);
    SPI1->CR1 = 0;
    SPI1->CR2 = 0;

    // 4. Cau hinh toc do Baudrate <= 10MHz
    spi_baudrate_config();

    // 5. Cau hinh CPOL = 0, CPHA = 0 (SPI Mode 0 - chuan cho SX1278/W25Q)
    SPI_CPOL_LOW(SPI1);
    SPI_CPHA_FIRST_EDG(SPI1);

    // 6. Khung truyen 8-bit, MSB truoc
    SPI_DFF_8B(SPI1);
    SPI_MSB_FIRST(SPI1);

    // 7. Quan ly NSS bang phan mem (tranh loi MODF)
    SPI_SSM_ENABLE(SPI1);

    // 8. Chon che do Master va bat ngoai vi SPI
    SPI_MODE_MASTER(SPI1);
    SPI_ENABLE(SPI1);
}

// Cap nhat ham truyen 1 byte de tra ve trang thai timeout
spi_status_t spi_master_transfer_byte(uint8_t tx_byte, uint8_t *rx_byte)
{
    uint16_t start_tick = lora_phy_tim_get_tick();

    // Doi bo dem phat TXE trong
    while (!(SPI1->SR & SPI_SR_TXE_Msk))
    {
        if (lora_phy_tim_is_timeout(start_tick, SPI_TIMEOUT_MS))
        {
            return SPI_ERR_TIMEOUT;
        }
    }
    SPI1->DR = tx_byte;

    // Doi bo dem nhan RXNE co du lieu
    start_tick = lora_phy_tim_get_tick();
    while (!(SPI1->SR & SPI_SR_RXNE_Msk))
    {
        if (lora_phy_tim_is_timeout(start_tick, SPI_TIMEOUT_MS))
        {
            return SPI_ERR_TIMEOUT;
        }
    }

    uint8_t data = (uint8_t)SPI1->DR;
    if (rx_byte != NULL)
    {
        *rx_byte = data;
    }

    return SPI_OK;
}

spi_status_t spi_master_transmit_receive(const uint8_t *tx_buf, uint8_t *rx_buf, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++)
    {
        // Neu chi doc (tx_buf == NULL), gui byte rac 0xFF de tao xung SCK
        uint8_t tx_byte = (tx_buf != NULL) ? tx_buf[i] : 0xFF;
        uint8_t rx_byte = 0;

        // Kiem tra ma tra ve; neu timeout thi thoat som va tra ve loi
        spi_status_t status = spi_master_transfer_byte(tx_byte, &rx_byte);
        if (status != SPI_OK)
        {
            return status;
        }

        // Neu chi ghi (rx_buf == NULL), bo qua rx_byte (da duoc doc de xoa RXNE)
        if (rx_buf != NULL)
        {
            rx_buf[i] = rx_byte;
        }
    }

    // Lay moc thoi gian bat dau cho co BSY (don vi: tick 0.5ms)
    uint16_t start_tick = lora_phy_tim_get_tick();

    // Doi SPI hoan tat qua trinh truyen bit cuoi cung truoc khi nha chan CS
    while (SPI1->SR & SPI_SR_BSY_Msk)
    {
        if (lora_phy_tim_is_timeout(start_tick, SPI_TIMEOUT_MS))
        {
            return SPI_ERR_TIMEOUT;
        }
    }

    return SPI_OK;
}


spi_status_t spi_master_receive(uint8_t *rx_buf, uint16_t len)
{
    if (rx_buf == NULL || len == 0)
    {
        return SPI_OK;
    }

    // Truyen tx_buf = NULL de SPI tu dong gui 0xFF tao xung SCK va doc du lieu vao rx_buf
    return spi_master_transmit_receive(NULL, rx_buf, len);
}

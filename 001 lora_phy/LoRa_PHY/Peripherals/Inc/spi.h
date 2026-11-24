/*
 * spi.h
 *
 *  Created on: Nov 22, 2026
 *      Author: Admin
 */

#ifndef PERIPHERALS_INC_SPI_H_
#define PERIPHERALS_INC_SPI_H_

#include "mcu.h"
#include "gpio.h"
#include "rcc.h"
#include "tim.h"

#define SCK_port	GPIOA
#define SCK_pin		GPIO_PIN_5
#define MISO_port	GPIOA
#define MISO_pin	GPIO_PIN_6
#define MOSI_port	GPIOA
#define MOSI_pin	GPIO_PIN_7

#define SPI_TIMEOUT_MS  10U

typedef enum {
    SPI_OK = 0,
    SPI_ERR_TIMEOUT
} spi_status_t;

void spi_init_master(void);

spi_status_t spi_master_transfer_byte(uint8_t tx_byte, uint8_t *rx_byte);
spi_status_t spi_master_transmit_receive(const uint8_t *tx_buf, uint8_t *rx_buf, uint16_t len);
spi_status_t spi_master_receive(uint8_t *rx_buf, uint16_t len);


#endif /* PERIPHERALS_INC_SPI_H_ */

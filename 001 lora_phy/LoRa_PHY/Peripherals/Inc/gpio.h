/*
 * gpio.h
 *
 * Provides macro definitions, data type enumerations, and function prototypes related to
 * General-Purpose Input/Output (GPIO) operations.
 *
 */

#ifndef _GPIO_H_
#define _GPIO_H_

#include "rcc.h"
#include "gpio_def.h"

/**
 * Defines the pin numbers for use in GPIO operations. Each pin number
 * corresponds to a specific pin on the GPIO port, ranging from 0 to 15.
 */
typedef enum
{
  GPIO_PIN_0 = 0,
  GPIO_PIN_1,
  GPIO_PIN_2,
  GPIO_PIN_3,
  GPIO_PIN_4,
  GPIO_PIN_5,
  GPIO_PIN_6,
  GPIO_PIN_7,
  GPIO_PIN_8,
  GPIO_PIN_9,
  GPIO_PIN_10,
  GPIO_PIN_11,
  GPIO_PIN_12,
  GPIO_PIN_13,
  GPIO_PIN_14,
  GPIO_PIN_15
} gpio_num_e;

/**
 * Specifies the operating mode for GPIO pins, including
 * input, output, alternate function, and analog.
 */
typedef enum
{
	GPIO_MODE_INPUT = 0,
	GPIO_MODE_INPUT_ANALOG,
	GPIO_MODE_INPUT_FLOATING,
	GPIO_MODE_INPUT_PU_PD,
	GPIO_MODE_OUTPUT_PP,
	GPIO_MODE_OUTPUT_OD,
	GPIO_MODE_ALTFUNC_OUTPUT_PP,
	GPIO_MODE_ALTFUNC_OUTPUT_OD,
} gpio_mode_e;


/**
 * Specifies the speed of GPIO output operations.
 * Includes options for low, medium, fast, and high speeds,
 * with a special value for input mode where speed setting is not applicable.
 */
typedef enum
{
    GPIO_SPEED_LOW       = 0x2U,  /* Output, max 2 MHz  */
    GPIO_SPEED_MEDIUM    = 0x1U,  /* Output, max 10 MHz */
    GPIO_SPEED_HIGH      = 0x3U,  /* Output, max 50 MHz */
    GPIO_SPEED_NONE_INPUT = 0x0U  /* Input mode        */
} gpio_speed_e;


/**
 * Used to specify or read the state of a GPIO pin.
 * Can be either set (high) or reset (low).
 */
typedef enum
{
  GPIO_PIN_RESET = 0,
  GPIO_PIN_SET
} gpio_pin_state_e;


/**
 * Used to set alternate funtion of GPIO pin.
 */
typedef enum
{
    GPIO_AF_REMAP_NONE = 0U,

    /* SPI */
    GPIO_AF_SPI1_REMAP,

    /* I2C */
    GPIO_AF_I2C1_REMAP,

    /* USART */
    GPIO_AF_USART1_REMAP,
    GPIO_AF_USART2_REMAP,
    GPIO_AF_USART3_REMAP,

    /* Timer */
    GPIO_AF_TIM1_REMAP,
    GPIO_AF_TIM2_REMAP,
    GPIO_AF_TIM3_REMAP,
    GPIO_AF_TIM4_REMAP,

} gpio_alt_e;

typedef enum
{
    GPIO_OTYPE_PP = 0U,
    GPIO_OTYPE_OD = 1U
} gpio_out_type_e;

typedef enum
{
    GPIO_PULL_NONE = 0U,
    GPIO_PULL_UP   = 1U,
    GPIO_PULL_DOWN = 2U
} gpio_pull_e;

/**
 * Macro to set a GPIO pin.
 * Sets the specified GPIO pin to a high state (1).
 * It writes to the Bit Set Reset Register (BSRR) of the GPIO port,
 * which allows atomic pin setting without affecting other pins.
 *
 * @param port Pointer to the GPIOx port.
 * @param pin The number of the pin to be set, using GPIO_Num_e for reference.
 */
#define GPIO_SET_PIN(port, pin)   (((port)->BSRR) = (0x1UL << (pin)))

/**
 * Macro to reset a GPIO pin.
 * Resets the specified GPIO pin to a low state (0).
 * It writes to the high-order 16 bits of the Bit Set Reset Register (BSRR)
 * of the GPIO port, allowing atomic pin resetting without affecting other pins.
 *
 * @param port Pointer to the GPIOx port.
 * @param pin The number of the pin to be reset, using GPIO_Num_e for reference.
 */
#define GPIO_RESET_PIN(port, pin) (((port)->BSRR) = (0x1UL << ((pin) + 16)))

/**
 * Macro to read the current state of a GPIO pin.
 * Reads the state of the specified GPIO pin.
 * It checks the Input Data Register (IDR) of the GPIO port and returns
 * a non-zero value if the pin is high, and zero if the pin is low.
 *
 * @param port Pointer to the GPIOx port.
 * @param pin The number of the pin to be read, using GPIO_Num_e for reference.
 */
#define GPIO_READ_PIN(port, pin)  (((port)->IDR) & (0x1UL << (pin)))

/**
 * Initializes the GPIO configuration for various components of the system.
 * This function sets up GPIO pins for different functionalities including
 * input, output, alternate functions, and analog modes. It includes configurations
 * for the user LED, user button, test pin, internal temperature sensor, FRAM interface,
 * Sensirion temperature & humidity sensor, and Modbus interface.
 *
 * - Enables clocks for all GPIO ports and the SYSCFG module.
 * - Configures the user LED pin as an output.
 * - Sets the user button pin as an input.
 * - Initializes a test pin for output.
 * - Configures the internal temperature sensor pin in analog mode.
 * - Sets up GPIO pins for the FRAM interface with SPI alternate functions.
 * - Configures GPIO pins for the Sensirion sensor with I2C alternate functions.
 * - Initializes GPIO pins for Modbus communication with appropriate alternate functions.
 */
void gpio_pin_config(GPIO_TypeDef *port, gpio_num_e pin, gpio_mode_e mode, gpio_alt_e alternate,
                     gpio_out_type_e out_type, gpio_speed_e speed, gpio_pull_e pull);

/**
 * Sets or resets the state of a specified GPIO pin in a specified GPIO port.
 * Used to turn on or off a pin if it's configured as an output.
 *
 * @Note: This function uses GPIOx_BSRR register to allow atomic read/modify accesses.
 * In this way, there is no risk of an IRQ occurring between the read and the modify access.
 *
 * @param port Pointer to the GPIOx port where the pin is located.
 * @param pin The number of the pin in the specified port to be set or reset.
 *            Should be a value from 0 to 15, corresponding to GPIO_PIN_0 to GPIO_PIN_15.
 * @param pin_state Specifies the desired state of the pin.
 *                  This parameter can be GPIO_PIN_SET to set the pin or GPIO_PIN_RESET to reset the pin.
 *                  The pin is set by writing to the BSRR register (set bits), and reset by writing
 *                  to the higher half of BSRR (bits 16-31, corresponding to reset bits).
 */
void gpio_write_pin(GPIO_TypeDef *port, gpio_num_e pin, gpio_pin_state_e pin_state);

/**
 * Reads the current state of a specified GPIO pin.
 * Checks the status of a pin in a GPIO port, returning whether it is set or reset.
 * It can be used to read the level of a pin configured as an input.
 *
 * @param port Pointer to the GPIOx port where the pin is located.
 * @param pin The number of the pin in the specified port to be read.
 *            Should be a value from 0 to 15, corresponding to GPIO_PIN_0 to GPIO_PIN_15.
 * @return GPIO_PinState_e The current state of the pin.
 *         Returns GPIO_PIN_SET if the pin is in a high state, or GPIO_PIN_RESET if in a low state.
 *         This is determined by reading the IDR (Input Data Register) of the port.
 */
gpio_pin_state_e gpio_read_pin(GPIO_TypeDef *port, gpio_num_e pin);

/**
 * Toggles the state of a specified GPIO pin.
 * If the pin is currently set (high), it will be reset (set to low). If it is reset (low),
 * it will be set (set to high). This is useful for flipping the state of a pin, such as
 * turning an LED on and off.
 *
 * @param port Pointer to the GPIOx port where the pin is located.
 * @param pin The number of the pin in the specified port to be toggled.
 *            Should be a value from 0 to 15, corresponding to GPIO_PIN_0 to GPIO_PIN_15.
 *
 * Note: This function reads the current state of the pin from the IDR (Input Data Register)
 *       and then writes the opposite state back to the pin.
 */
void gpio_toggle_pin(GPIO_TypeDef *port, gpio_num_e pin);

void gpio_init(void);

#endif /* INC_GPIO_H_ */

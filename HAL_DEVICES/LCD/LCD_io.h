#ifndef HAL_LCD_IO_H_
#define HAL_LCD_IO_H_

#include "stm32f1xx_hal.h"

#include "../../HAL_DEVICES/LCD/LCD_cfg.h"

/* --------------------------------------------------------------------------
 * LCD_IO_WritePin
 *
 * Sets one virtual LCD pin (RS, EN, D4-D7) high or low.
 * Implementation is selected at compile time by LCD_USE_I2C in LCD_cfg.h:
 *
 *   LCD_USE_I2C = 0 --> calls HAL_GPIO_WritePin() directly
 *   LCD_USE_I2C = 1 --> updates a shadow byte and sends it via I2C to
 *                       the PCF8574 expander on the LCD backpack
 *
 * Parameters:
 *   pin   : one of LCD_PIN_RS, LCD_PIN_EN, LCD_PIN_D4 .. LCD_PIN_D7
 *   state : 0 = low / reset,  non-zero = high / set
 * -------------------------------------------------------------------------- */
void LCD_IO_WritePin(uint8_t pin, uint8_t state);

#endif /* HAL_LCD_IO_H_ */

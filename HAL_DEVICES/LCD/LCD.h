#ifndef HAL_LCD_H_
#define HAL_LCD_H_

#include <stdint.h>
#include "stm32f1xx_hal.h"

#include "../../HAL_DEVICES/LCD/LCD_cfg.h"


/* --------------------------------------------------------------------------
 * HD44780 Command Bytes
 * -------------------------------------------------------------------------- */
#define LCD_CLEAR_DISPLAY       0x01
#define LCD_RETURN_HOME         0x02
#define LCD_ENTRY_MODE_SET      0x06    /* increment cursor, no display shift  */
#define LCD_DISPLAY_ON          0x0C    /* display on, cursor off, blink off   */
#define LCD_FUNCTION_SET_4BIT   0x28    /* 4-bit, 2 lines, 5x8 font            */
#define LCD_SET_DDRAM_ADDR      0x80    /* OR with address to move cursor      */

/* --------------------------------------------------------------------------
 * Public API
 *
 * Usage:
 *   1. Configure the 6 LCD GPIO pins in CubeMX (Output Push-Pull).
 *   2. Call LCD_Init() once after HAL_Init() and SystemClock_Config().
 *   3. Use LCD_GoTo() + LCD_WriteString() / LCD_WriteNumber() to display.
 * -------------------------------------------------------------------------- */

void     LCD_Init        (void);
void     LCD_Clear       (void);
void     LCD_GoTo        (uint8_t row, uint8_t col);
void     LCD_WriteChar   (char ch);
void     LCD_WriteString (char *str);
void     LCD_WriteNumber (uint32_t num);

#endif /* HAL_LCD_H_ */

#include "../../HAL_DEVICES/LCD/LCD_io.h"

/* ============================================================
 * GPIO MODE  (LCD_USE_I2C = 0)
 * Each virtual pin maps 1-to-1 to a real STM32 GPIO pin.
 * ============================================================ */
#if !LCD_USE_I2C

void LCD_IO_WritePin(uint8_t pin, uint8_t state)
{
    GPIO_PinState s = state ? GPIO_PIN_SET : GPIO_PIN_RESET;

    switch (pin)
    {
        case LCD_PIN_RS: HAL_GPIO_WritePin(LCD_RS_PORT, LCD_RS_PIN, s); break;
        case LCD_PIN_EN: HAL_GPIO_WritePin(LCD_EN_PORT, LCD_EN_PIN, s); break;
        case LCD_PIN_D4: HAL_GPIO_WritePin(LCD_D4_PORT, LCD_D4_PIN, s); break;
        case LCD_PIN_D5: HAL_GPIO_WritePin(LCD_D5_PORT, LCD_D5_PIN, s); break;
        case LCD_PIN_D6: HAL_GPIO_WritePin(LCD_D6_PORT, LCD_D6_PIN, s); break;
        case LCD_PIN_D7: HAL_GPIO_WritePin(LCD_D7_PORT, LCD_D7_PIN, s); break;
        default: break;
    }
}

/* ============================================================
 * I2C MODE  (LCD_USE_I2C = 1)
 *
 * The PCF8574 is an 8-bit I2C I/O expander. Writing one byte
 * to it sets all 8 of its output pins simultaneously, so we
 * keep a "shadow" byte that mirrors the current pin states and
 * update + retransmit it on every pin change.
 *
 * PCF8574 standard backpack bit layout:
 *   bit 7  bit 6  bit 5  bit 4 | bit 3  bit 2  bit 1  bit 0
 *    D7     D6     D5     D4   |  BL     EN     RW     RS
 *
 * Virtual pin ID  -->  PCF8574 bit position:
 *   LCD_PIN_RS (0) --> bit 0
 *   LCD_PIN_EN (1) --> bit 2
 *   LCD_PIN_D4 (2) --> bit 4
 *   LCD_PIN_D5 (3) --> bit 5
 *   LCD_PIN_D6 (4) --> bit 6
 *   LCD_PIN_D7 (5) --> bit 7
 *
 * Bit 1 (RW) is always 0 (write-only mode).
 * Bit 3 (Backlight) is preset to 1 so the backlight stays on.
 * ============================================================ */
#else

/* PCF8574 bit position for each virtual pin ID */
static const uint8_t pcf_bit[6] = {
    0,   /* LCD_PIN_RS --> PCF bit 0 */
    2,   /* LCD_PIN_EN --> PCF bit 2 */
    4,   /* LCD_PIN_D4 --> PCF bit 4 */
    5,   /* LCD_PIN_D5 --> PCF bit 5 */
    6,   /* LCD_PIN_D6 --> PCF bit 6 */
    7    /* LCD_PIN_D7 --> PCF bit 7 */
};

/* Shadow register: bit 3 (backlight) pre-set to 1, all others 0 */
static uint8_t pcf_shadow = 0x08;

void LCD_IO_WritePin(uint8_t pin, uint8_t state)
{
    if (pin > LCD_PIN_D7) return;

    /* Update the shadow byte */
    if (state)
        pcf_shadow |=  (uint8_t)(1u << pcf_bit[pin]);
    else
        pcf_shadow &= (uint8_t)~(1u << pcf_bit[pin]);

    /* Send the full byte to the PCF8574 */
    HAL_I2C_Master_Transmit(LCD_I2C_HANDLE,
                            (uint16_t)(LCD_I2C_ADDR << 1),
                            &pcf_shadow, 1, 10);
}

#endif /* LCD_USE_I2C */

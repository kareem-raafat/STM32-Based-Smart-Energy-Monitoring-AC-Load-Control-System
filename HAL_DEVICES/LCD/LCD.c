 #include "../../HAL_DEVICES/LCD/LCD.h"

#include "delay.h"

#include "../../HAL_DEVICES/LCD/LCD_cfg.h"
#include "../../HAL_DEVICES/LCD/LCD_io.h"

/* --------------------------------------------------------------------------
 * Private helpers
 * -------------------------------------------------------------------------- */
static void LCD_EnablePulse  (void);
static void LCD_Write4Bits   (uint8_t nibble);
static void LCD_WriteCommand (uint8_t command);
static void LCD_WriteData    (uint8_t data);

/* --------------------------------------------------------------------------
 * LCD_Init
 *
 * Runs the HD44780 4-bit power-on reset sequence then configures the display.
 * Call once after HAL_Init() and SystemClock_Config().
 * -------------------------------------------------------------------------- */
void LCD_Init(void)
{
    HAL_Delay(50);  /* wait for LCD internal power-up */

    /* Start with EN and RS low */
    LCD_IO_WritePin(LCD_PIN_EN, 0);
    LCD_IO_WritePin(LCD_PIN_RS, 0);

    /* --- HD44780 4-bit reset sequence (three 0x03 nibbles) --- */
    LCD_Write4Bits(0x03);
    HAL_Delay(5);

    LCD_Write4Bits(0x03);
    HAL_Delay(1);

    LCD_Write4Bits(0x03);
    HAL_Delay(1);

    /* Switch to 4-bit mode */
    LCD_Write4Bits(0x02);
    HAL_Delay(1);

    /* --- Configuration commands --- */

    /* Function set: 4-bit bus, 2 lines, 5x8 dots */
    LCD_WriteCommand(LCD_FUNCTION_SET_4BIT);
    HAL_Delay(1);

    /* Display control: display ON, add cursor/blink from cfg */
    {
        uint8_t disp = LCD_DISPLAY_ON;
        if (LCD_CURSOR_ON) disp |= 0x02;  /* C bit */
        if (LCD_BLINK_ON)  disp |= 0x01;  /* B bit */
        LCD_WriteCommand(disp);
    }
    HAL_Delay(1);

    /* Clear display */
    LCD_WriteCommand(LCD_CLEAR_DISPLAY);
    HAL_Delay(2);  /* clear needs >1.5 ms */

    /* Entry mode: increment cursor, no display shift */
    LCD_WriteCommand(LCD_ENTRY_MODE_SET);
    HAL_Delay(1);
}

/* --------------------------------------------------------------------------
 * Public API
 * -------------------------------------------------------------------------- */

void LCD_Clear(void)
{
    LCD_WriteCommand(LCD_CLEAR_DISPLAY);
    HAL_Delay(2);
}

void LCD_GoTo(uint8_t row, uint8_t col)
{
    uint8_t addr;

    switch (row)
    {
        case 0:  addr = col;        break;  /* row 0: DDRAM 0x00 + col */
        case 1:  addr = 0x40 + col; break;  /* row 1: DDRAM 0x40 + col */
        case 2:  addr = 0x14 + col; break;  /* row 2: DDRAM 0x14 + col */
        case 3:  addr = 0x54 + col; break;  /* row 3: DDRAM 0x54 + col */
        default: return;
    }

    LCD_WriteCommand(LCD_SET_DDRAM_ADDR | addr);
}

void LCD_WriteChar(char ch)
{
    LCD_WriteData((uint8_t)ch);
}

void LCD_WriteString(char *str)
{
    if (str == NULL) return;

    while (*str)
    {
        LCD_WriteData((uint8_t)(*str++));
    }
}

void LCD_WriteNumber(uint32_t num)
{
    char    buf[11];  /* max 10 digits for uint32_t + null terminator */
    uint8_t i = 0;

    if (num == 0)
    {
        LCD_WriteChar('0');
        return;
    }

    while (num > 0)
    {
        buf[i++] = (char)('0' + (num % 10));
        num /= 10;
    }

    /* digits were stored in reverse -- print from end */
    while (i > 0)
    {
        LCD_WriteChar(buf[--i]);
    }
}

/* --------------------------------------------------------------------------
 * Private implementations
 * -------------------------------------------------------------------------- */

/* Generate one EN high->low pulse to latch the nibble on the HD44780 */
static void LCD_EnablePulse(void)
{
    LCD_IO_WritePin(LCD_PIN_EN, 1);
    HAL_Delay(1);
    LCD_IO_WritePin(LCD_PIN_EN, 0);
    HAL_Delay(1);  /* commands need >37 us to settle */
}

/* Drive D4-D7 with the lower 4 bits of nibble, then pulse EN */
static void LCD_Write4Bits(uint8_t nibble)
{
    LCD_IO_WritePin(LCD_PIN_D4, (nibble & 0x01));
    LCD_IO_WritePin(LCD_PIN_D5, (nibble & 0x02));
    LCD_IO_WritePin(LCD_PIN_D6, (nibble & 0x04));
    LCD_IO_WritePin(LCD_PIN_D7, (nibble & 0x08));

    LCD_EnablePulse();
}

/* RS=0: send high nibble then low nibble as a command */
static void LCD_WriteCommand(uint8_t command)
{
    LCD_IO_WritePin(LCD_PIN_RS, 0);

    LCD_Write4Bits(command >> 4);    /* high nibble first */
    LCD_Write4Bits(command & 0x0F);  /* low nibble second */
}

/* RS=1: send high nibble then low nibble as character data */
static void LCD_WriteData(uint8_t data)
{
    LCD_IO_WritePin(LCD_PIN_RS, 1);

    LCD_Write4Bits(data >> 4);    /* high nibble first */
    LCD_Write4Bits(data & 0x0F);  /* low nibble second */
}

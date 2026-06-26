#ifndef BUTTON_CFG_H_
#define BUTTON_CFG_H_

#include "stm32f1xx_hal.h"

/* --------------------------------------------------------------------------
 * Hardware mapping
 * Configure the button GPIO pin here.
 * The pin must be set as Input Pull-Up in CubeMX (active LOW).
 * -------------------------------------------------------------------------- */
#define BTN_PORT          GPIOB
#define BTN_PIN           GPIO_PIN_8

/* --------------------------------------------------------------------------
 * Timing
 *   BTN_DEBOUNCE_MS : minimum press duration to be considered valid
 *   BTN_HOLD_MS     : duration for a long-press (hold) event
 * -------------------------------------------------------------------------- */
#define BTN_DEBOUNCE_MS   50u
#define BTN_HOLD_MS       800u

#endif /* BUTTON_CFG_H_ */

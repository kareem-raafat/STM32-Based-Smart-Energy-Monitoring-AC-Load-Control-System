#ifndef BUTTON_H_
#define BUTTON_H_

#include "../../HAL_DEVICES/BUTTON/Button_cfg.h"

/* --------------------------------------------------------------------------
 * Button events returned by Button_GetEvent()
 *
 *   BTN_EVENT_NONE  : nothing happened
 *   BTN_EVENT_PRESS : short press (released before hold timeout)
 *   BTN_EVENT_HOLD  : long press  (held longer than BTN_HOLD_MS)
 * -------------------------------------------------------------------------- */
typedef enum
{
    BTN_EVENT_NONE  = 0,
    BTN_EVENT_PRESS,
    BTN_EVENT_HOLD
} Button_Event_t;

/* --------------------------------------------------------------------------
 * Public API
 *
 * Usage:
 *   1. Call Button_Init() once after MX_GPIO_Init().
 *   2. Call Button_GetEvent() every loop iteration.
 *   3. Act on the returned event (PRESS or HOLD).
 * -------------------------------------------------------------------------- */
void           Button_Init     (void);
Button_Event_t Button_GetEvent (void);

#endif /* BUTTON_H_ */

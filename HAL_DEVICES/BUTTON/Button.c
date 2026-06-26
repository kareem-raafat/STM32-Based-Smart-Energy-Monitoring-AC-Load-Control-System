#include "../../HAL_DEVICES/BUTTON/Button.h"

/* --------------------------------------------------------------------------
 * Internal state machine
 *
 *   IDLE       : button is released, waiting for a press
 *   DEBOUNCE   : button just went low, waiting for debounce period
 *   DOWN       : confirmed press, waiting for release or hold timeout
 *   HELD       : hold event already fired, waiting for release
 * -------------------------------------------------------------------------- */
typedef enum
{
    BTN_FSM_IDLE = 0,
    BTN_FSM_DEBOUNCE,
    BTN_FSM_DOWN,
    BTN_FSM_HELD
} BtnFsm_t;

static BtnFsm_t  fsm_state = BTN_FSM_IDLE;
static uint32_t  press_tick = 0;

void Button_Init(void)
{
    /* GPIO already configured as Input Pull-Up by CubeMX */
    fsm_state  = BTN_FSM_IDLE;
    press_tick = 0;
}

Button_Event_t Button_GetEvent(void)
{
    Button_Event_t evt = BTN_EVENT_NONE;

    /* Active LOW: pin reads 0 when pressed */
    uint8_t  pressed = (HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == GPIO_PIN_RESET) ? 1u : 0u;
    uint32_t now     = HAL_GetTick();

    switch (fsm_state)
    {
        case BTN_FSM_IDLE:
            if (pressed)
            {
                press_tick = now;
                fsm_state  = BTN_FSM_DEBOUNCE;
            }
            break;

        case BTN_FSM_DEBOUNCE:
            if (!pressed)
            {
                fsm_state = BTN_FSM_IDLE;   /* noise, ignore */
            }
            else if ((now - press_tick) >= BTN_DEBOUNCE_MS)
            {
                fsm_state = BTN_FSM_DOWN;   /* confirmed press */
            }
            break;

        case BTN_FSM_DOWN:
            if (!pressed)
            {
                evt       = BTN_EVENT_PRESS; /* released → short press */
                fsm_state = BTN_FSM_IDLE;
            }
            else if ((now - press_tick) >= BTN_HOLD_MS)
            {
                evt       = BTN_EVENT_HOLD;  /* still held → long press */
                fsm_state = BTN_FSM_HELD;
            }
            break;

        case BTN_FSM_HELD:
            if (!pressed)
            {
                fsm_state = BTN_FSM_IDLE;   /* wait for release */
            }
            break;

        default:
            fsm_state = BTN_FSM_IDLE;
            break;
    }

    return evt;
}

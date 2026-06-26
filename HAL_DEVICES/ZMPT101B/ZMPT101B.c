/*
 * ZMPT101B.c
 *
 * Simplified driver for the ZMPT101B voltage sensor.
 */

#include "ZMPT101B.h"
#include "ZMPT101B_cfg.h"
#include "../../MCAL/ADC/ADC.h"
#include "../../MCAL/ADC/adc_utils.h"

/* 
 * The DC offset (Zero-Crossing voltage) at the pin.
 */
static f32 s_offset_v = ZMPT_DEFAULT_OFFSET_V;

Std_ReturnType ZMPT101B_Init(void)
{
    s_offset_v = ZMPT_DEFAULT_OFFSET_V;
    return E_OK;
}

Std_ReturnType ZMPT101B_Calibrate(void)
{
    /* Find the average voltage at the pin over 1 second */
    s_offset_v = ADC_CalculateOffset(ZMPT_ADC_CHANNEL);
    return E_OK;
}

Std_ReturnType ZMPT101B_ReadInst(f32* voltage_v)
{
    if (voltage_v == NULL_PTR) return E_INVALID;

    u16 raw;
    if (ADC_ReadChannel(ZMPT_ADC_CHANNEL, &raw) != E_OK) return E_NOK;

    /* 1. Get voltage at the pin */
    f32 v_pin = ADC_ToVolts(raw);

    /* 2. Subtract offset and multiply by the Gain we found (281.0) */
    *voltage_v = (v_pin - s_offset_v) * ZMPT_GAIN_V_PER_V;

    return E_OK;
}

f32 ZMPT101B_GetOffset(void)
{
    return s_offset_v;
}

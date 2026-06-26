/*
 * ACS712.c
 *
 * Simplified driver for the ACS712 current sensor.
 */

#include "ACS712.h"
#include "ACS712_cfg.h"
#include "../../MCAL/ADC/ADC.h"
#include "../../MCAL/ADC/adc_utils.h"

/* 
 * The DC offset (Zero-Current voltage) at the sensor output.
 * This is found at boot time by ACS712_Calibrate().
 */
static f32 s_offset_v = ACS712_DEFAULT_OFFSET_V;

Std_ReturnType ACS712_Init(void)
{
    s_offset_v = ACS712_DEFAULT_OFFSET_V;
    return E_OK;
}

Std_ReturnType ACS712_Calibrate(void)
{
    /* Use the global utility to find the average voltage at the pin */
    f32 pin_volts_avg = ADC_CalculateOffset(ACS712_ADC_CHANNEL);
    
    /* 
     * Convert pin voltage back to sensor voltage by reversing the divider.
     * If pin is 1.65V and divider is 1.515 (5V/3.3V), sensor is 2.5V.
     */
    s_offset_v = pin_volts_avg * SYS_ACS712_DIVIDER_RATIO;
    
    return E_OK;
}

Std_ReturnType ACS712_ReadInst(f32* current_a)
{
    if (current_a == NULL_PTR) return E_INVALID;

    u16 raw;
    if (ADC_ReadChannel(ACS712_ADC_CHANNEL, &raw) != E_OK) return E_NOK;

    /* 1. Get voltage at the STM32 pin */
    f32 v_pin = ADC_ToVolts(raw);

    /* 2. Reverse the voltage divider to get the real sensor output voltage */
    f32 v_sensor = v_pin * SYS_ACS712_DIVIDER_RATIO;

    /* 3. Subtract the zero-point (offset) and divide by sensitivity */
    *current_a = (v_sensor - s_offset_v) / ACS712_SENSITIVITY_V_PER_A;

    return E_OK;
}

f32 ACS712_GetOffset(void)
{
    return s_offset_v;
}

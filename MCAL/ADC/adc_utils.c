/*
 * adc_utils.c
 *
 * Implementation of ADC calibration utilities.
 */

#include "adc_utils.h"
#include "ADC.h"
#include "../../SERVICES/system_config.h"
#include "stm32f1xx_hal.h"

f32 ADC_CalculateOffset(u32 channel)
{
    const u16 N = 1000;
    u32 sum = 0;

    for(u16 i = 0; i < N; i++)
    {
        u16 raw = 0;
        
        /* Read the raw 12-bit value */
        if (ADC_ReadChannel(channel, &raw) == E_OK)
        {
            sum += raw;
        }

        /* Wait 1ms between samples to spread the average over 1 second */
        HAL_Delay(1);
    }

    /* 
     * Calculate the average raw value as a float.
     * This keeps the sub-bit precision (e.g. 2048.5 instead of just 2048).
     */
    f32 average_raw = (f32)sum / (f32)N;

    /* Convert that average directly to volts */
    return (average_raw * SYS_ADC_VREF_V) / SYS_ADC_MAX_COUNT;
}

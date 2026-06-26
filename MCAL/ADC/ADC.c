/*
 * ADC.c
 *
 * MCAL layer — STM32F103 ADC driver, polling mode.
 *
 * This file has exactly three jobs:
 *
 *   1. ADC_Init()        — run the built-in self-calibration once at boot.
 *   2. ADC_ReadChannel() — take ONE sample from a given pin, return 0..4095.
 *   3. ADC_ToVolts()     — convert that number to volts (pure math, no HW).
 *
 * ── Sample time: why 71.5 ADC clock cycles? ────────────────────────────────
 *
 * The ADC charges an internal capacitor to the pin voltage before it
 * starts the 12-bit comparison. The charging takes time that depends on
 * the source impedance of your sensor circuit.
 *
 * A ZMPT101B / ACS712 output has moderate impedance (~kΩ), so we give it
 * 71.5 cycles to charge. At our ADC clock of ~10.67 MHz:
 *
 *   sample_time = 71.5 cycles / 10.67 MHz = 6.7 µs  (charging)
 *   convert_time = 12.5 cycles / 10.67 MHz = 1.2 µs  (the 12 bit decisions)
 *   total = ~7.9 µs per sample
 *
 * That is fast enough: we need one sample every ~500 µs for 2 kHz.
 *
 * ── Why Start + PollForConversion + Stop per sample? ────────────────────
 *
 * CubeMX sets the ADC to "software trigger, single conversion" mode.
 * In that mode the ADC does exactly ONE conversion per Start call, then
 * stops and waits. We poll the End-Of-Conversion (EOC) flag to know when
 * it is done. This is the simplest possible flow:
 * no interrupts, no DMA, no ring buffers — just ask and wait.
 *
 * DEPENDENCY: MX_ADC1_Init() in main.c must run before ADC_Init().
 * That is guaranteed by the call order in EnergyApp_Init().
 */

#include "ADC.h"
#include "../../SERVICES/system_config.h"
#include "stm32f1xx_hal.h"

extern ADC_HandleTypeDef hadc1;     /* defined by CubeMX in main.c */

#define ADC_TIMEOUT_MS  10u

/* On the STM32F1 family, ADC_CHANNEL_x macros expand to plain integer
 * indices (0..15), so the SYS_ADC_CH_VOLTAGE / _CURRENT integers in
 * system_config.h can be passed directly through to HAL.              */
static Std_ReturnType select_channel(u32 channel)
{
    ADC_ChannelConfTypeDef cfg = {0};
    cfg.Channel      = channel;
    cfg.Rank         = ADC_REGULAR_RANK_1;
    cfg.SamplingTime = ADC_SAMPLETIME_71CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &cfg) != HAL_OK) return E_NOK;
    return E_OK;
}

Std_ReturnType ADC_Init(void)
{
    /* The F103 ADC has a built-in self-calibration routine.
     * It measures and corrects for internal offset errors in the SAR
     * capacitor bank. Takes ~5 ms. Run it once at boot.
     * Without this, you can have a constant ~10-20 LSB error on every
     * reading, which would shift your calculated RMS values. */
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) return E_NOK;
    return E_OK;
}

Std_ReturnType ADC_ReadChannel(u32 channel, u16* out)
{
    if (out == NULL_PTR) return E_INVALID;

    /* Step 1: Tell the ADC which pin to sample and how long to charge
     * its internal capacitor. This writes to ADC_SMPR and ADC_SQR. */
    if (select_channel(channel) != E_OK) return E_NOK;

    /* Step 2: Pull the software trigger. The ADC starts charging its
     * capacitor, then begins the 12-bit comparison sequence. */
    if (HAL_ADC_Start(&hadc1) != HAL_OK) return E_NOK;

    /* Step 3: Wait (block) until the EOC (End Of Conversion) flag is set
     * in ADC_SR. Should take ~8 µs. 10 ms timeout is very generous. */
    HAL_StatusTypeDef st = HAL_ADC_PollForConversion(&hadc1, ADC_TIMEOUT_MS);
    if (st == HAL_TIMEOUT) { HAL_ADC_Stop(&hadc1); return E_TIMEOUT; }
    if (st != HAL_OK)      { HAL_ADC_Stop(&hadc1); return E_NOK;     }

    /* Step 4: Read the 12-bit result from ADC_DR (data register).
     * Mask to 12 bits to be safe — upper 4 bits are always 0 in
     * right-aligned mode, but masking makes the intent explicit. */
    *out = (u16)(HAL_ADC_GetValue(&hadc1) & 0x0FFFu);

    /* Step 5: Stop the ADC and clear the EOC flag so the next call
     * to HAL_ADC_Start() starts fresh. */
    HAL_ADC_Stop(&hadc1);
    return E_OK;
}


f32 ADC_ToVolts(u16 raw)
{
    if (raw > SYS_ADC_MAX_COUNT) raw = SYS_ADC_MAX_COUNT;
    return (((f32)raw* SYS_ADC_VREF_V)/(f32)SYS_ADC_MAX_COUNT);
}

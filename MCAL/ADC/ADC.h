/*
 * ADC.h
 *
 * MCAL layer — STM32F103 ADC driver, polling mode.
 *
 * ── What is the STM32F103 ADC? ──────────────────────────────────────────────
 *
 * It is a 12-bit SAR (Successive Approximation Register) converter.
 * "12-bit" means the result is a whole number between 0 and 4095.
 * "SAR" means the hardware makes 12 binary guesses (MSB first) to find
 * the closest match between the input pin voltage and its reference.
 *
 * The conversion formula is simple:
 *
 *       V_pin = (raw / 4095.0) × VREF         (VREF = 3.3 V on Blue Pill)
 *
 *   raw =    0  →  0.00 V
 *   raw = 2048  →  1.65 V  (midpoint, where idle sensor outputs sit)
 *   raw = 4095  →  3.30 V
 *
 * ── How a single conversion works (polling mode) ────────────────────────────
 *
 *   Step 1: Tell ADC which pin to sample      → HAL_ADC_ConfigChannel()
 *   Step 2: Pull the software trigger          → HAL_ADC_Start()
 *   Step 3: Wait (block) until conversion done → HAL_ADC_PollForConversion()
 *   Step 4: Read the 12-bit number out         → HAL_ADC_GetValue()
 *   Step 5: Stop and clear flags               → HAL_ADC_Stop()
 *
 * No interrupts, no DMA, no callbacks. The CPU sits and waits (~8 µs).
 * That is perfectly fine for our 50 Hz mains measurement.
 *
 * ── Channel assignments ──────────────────────────────────────────────────────
 *
 *   Channel 0 (PA0) → ZMPT101B voltage sensor output
 *   Channel 1 (PA1) → ACS712  current sensor output
 *
 * ── This layer's job ─────────────────────────────────────────────────────────
 *
 * Wrap the 5 HAL calls above into one clean function: ADC_ReadChannel().
 * Layers above (ACS712, ZMPT101B) never touch the HAL directly.
 * They only see a raw 12-bit number and call ADC_ToVolts() to scale it.
 */

#ifndef MCAL_ADC_ADC_H_
#define MCAL_ADC_ADC_H_

#include "../../SERVICES/StdTypes.h"

/* --------------------------------------------------------------------------
 * ADC_Init
 *
 * Performs ADC self-calibration. Must be called once after the CubeMX-
 * generated MX_ADC1_Init(), before any read.
 *
 * Returns:
 *   E_OK       calibration succeeded
 *   E_NOK      HAL reported failure
 * -------------------------------------------------------------------------- */
Std_ReturnType ADC_Init(void);

/* --------------------------------------------------------------------------
 * ADC_ReadChannel
 *
 * Reads ONE sample from the given channel. Reconfigures the regular group
 * for that single channel each call (so the caller can mix channels
 * freely without worrying about scan order).
 *
 * channel : ADC channel macro from stm32f1xx_hal_adc.h, e.g. ADC_CHANNEL_0.
 *           Wrapped in system_config.h as SYS_ADC_CH_VOLTAGE / _CURRENT
 *           but those expand to integer channel indices, NOT the ST macro.
 *           See ADC.c for how the integer index is mapped to ADC_CHANNEL_x.
 * out     : receives the raw 12-bit count (0..4095). Must not be NULL.
 *
 * Returns:
 *   E_OK       value written to *out
 *   E_INVALID  out == NULL or channel out of range
 *   E_TIMEOUT  HAL_ADC_PollForConversion timed out
 *   E_NOK      HAL reported failure
 *
 * Cost: single conversion ≈ 1–5 µs at ADC clock 12 MHz with 71.5-cycle
 * sample time. Calling code can poll this in a tight loop to achieve
 * ~50–200 kS/s effective sample rate (single channel), which is far above
 * what we need for 50 Hz mains.
 * -------------------------------------------------------------------------- */
Std_ReturnType ADC_ReadChannel(u32 channel, u16* out);


/* --------------------------------------------------------------------------
 * ADC_ToVolts
 *
 * Converts a raw 12-bit count (0..4095) into the actual voltage at the
 * ADC pin (0.0 .. 3.3 V). Pure math — no hardware access.
 *
 *   Formula:  V = (raw / 4095.0) × 3.3
 *
 * This gives you the voltage the sensor is outputting at the pin.
 * It does NOT give you mains voltage or current yet — that conversion
 * is done by the sensor drivers (ZMPT101B.c, ACS712.c) on top of this.
 * -------------------------------------------------------------------------- */
f32 ADC_ToVolts(u16 raw);

#endif /* MCAL_ADC_ADC_H_ */

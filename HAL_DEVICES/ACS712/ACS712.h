/*
 * ACS712.h
 *
 * HAL_DEVICES — driver for the Allegro ACS712 Hall-effect current sensor
 *               module (5/20/30 A versions).
 *
 * Architecture:
 *   APP / SERVICES  -->  ACS712_ReadInst() returns instantaneous amps
 *                ACS712.c
 *                    │
 *                    ▼
 *                MCAL/ADC  ─→  raw 12-bit count
 *                    │
 *                    ▼
 *                ST HAL ADC  (only inside MCAL)
 *
 * The driver does TWO things and only two:
 *   1. Convert raw ADC counts to current in amperes, using calibration
 *      constants from ACS712_cfg.h.
 *   2. Provide a runtime calibration routine that measures the actual
 *      DC zero-offset at boot (with no load).
 *
 * It does NOT do RMS, filtering, or rate-limiting — those are SERVICES.
 *
 * Sign convention: positive current is the direction marked on the
 * module silkscreen. Reverse the wire to flip the sign.
 */

#ifndef HAL_DEVICES_ACS712_ACS712_H_
#define HAL_DEVICES_ACS712_ACS712_H_

#include "../../SERVICES/StdTypes.h"

/* --------------------------------------------------------------------------
 * ACS712_Init
 *
 * Loads default calibration from ACS712_cfg.h. Must be called AFTER
 * ADC_Init().
 *
 * Returns:
 *   E_OK       always (no peripheral access here)
 * -------------------------------------------------------------------------- */
Std_ReturnType ACS712_Init(void);

/* --------------------------------------------------------------------------
 * ACS712_Calibrate
 *
 * MUST be called with NO LOAD on the AC line (relay open).
 *
 * Averages ACS712_CAL_SAMPLES raw ADC samples, converts to volts, and
 * stores the result as the zero-current bias. All subsequent
 * ACS712_ReadInst() calls subtract this bias before applying the V/A
 * conversion.
 *
 * Boot-time cost at SYS_SAMPLE_RATE_HZ = 2000 Hz with default 1024
 * samples: ~512 ms.
 *
 * Returns:
 *   E_OK       calibration done
 *   E_NOK      ADC failure during sampling
 * -------------------------------------------------------------------------- */
Std_ReturnType ACS712_Calibrate(void);

/* --------------------------------------------------------------------------
 * ACS712_ReadInst
 *
 * One ADC sample → instantaneous current (amperes), bias-corrected.
 *
 *      I = (V_pin - V_offset) / SENSITIVITY_V_PER_A
 *
 * Returns:
 *   E_OK       value written to *current_a
 *   E_INVALID  current_a == NULL
 *   E_NOK      ADC failure
 * -------------------------------------------------------------------------- */
Std_ReturnType ACS712_ReadInst(f32* current_a);

/* --------------------------------------------------------------------------
 * ACS712_ReadVolts
 *
 * Diagnostics helper — returns the raw voltage at the ADC pin (NO bias
 * correction, NO scaling). Used by the sample-dumper to plot waveforms.
 * -------------------------------------------------------------------------- */
Std_ReturnType ACS712_ReadVolts(f32* volts);

/* --------------------------------------------------------------------------
 * ACS712_GetOffset
 *
 * Returns the calibrated DC bias (V at ADC pin) for use by the RMS
 * service: SERVICES/rms needs this to subtract the offset before
 * squaring.
 * -------------------------------------------------------------------------- */
f32 ACS712_GetOffset(void);

#endif /* HAL_DEVICES_ACS712_ACS712_H_ */

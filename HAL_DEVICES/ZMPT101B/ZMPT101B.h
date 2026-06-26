/*
 * ZMPT101B.h
 *
 * HAL_DEVICES — driver for the ZMPT101B mains-voltage sensor module.
 *
 * The module isolates mains via a small voltage transformer, then
 * buffers the secondary with an op-amp biased at VCC/2. Net result at
 * the ADC pin: a sinusoid centered on ~VCC/2 with amplitude proportional
 * to mains voltage and the on-board pot setting.
 *
 *      v_pin(t) = OFFSET + GAIN_INV * v_mains(t)
 *
 * where GAIN_INV = 1 / ZMPT_GAIN_V_PER_V.
 *
 * Output of this driver is INSTANTANEOUS mains volts (not RMS). Feed it
 * to SERVICES/rms or SERVICES/power to integrate over a window.
 *
 * Hardware caveat (verify with scope before connecting MCU): if the pot
 * is set high while powered at 5 V, the op-amp output can swing past
 * 3.3 V on the peaks — clamp or divide before the ADC pin.
 */

#ifndef HAL_DEVICES_ZMPT101B_ZMPT101B_H_
#define HAL_DEVICES_ZMPT101B_ZMPT101B_H_

#include "../../SERVICES/StdTypes.h"

/* --------------------------------------------------------------------------
 * ZMPT101B_Init
 *
 * Loads default calibration from ZMPT101B_cfg.h. Must be called AFTER
 * ADC_Init().
 * -------------------------------------------------------------------------- */
Std_ReturnType ZMPT101B_Init(void);

/* --------------------------------------------------------------------------
 * ZMPT101B_Calibrate
 *
 * Measures the DC bias at the ADC pin while NO MAINS is applied to the
 * primary side (or while the meter is in its boot-up transient before
 * any line voltage stabilises in the readings). Updates the stored
 * offset.
 *
 * Note: this calibration only fixes the DC bias. The mains-V/ADC-V GAIN
 * is set by the on-board pot and is configured statically in
 * ZMPT_GAIN_V_PER_V — the firmware cannot self-calibrate gain without a
 * known reference voltage.
 * -------------------------------------------------------------------------- */
Std_ReturnType ZMPT101B_Calibrate(void);

/* --------------------------------------------------------------------------
 * ZMPT101B_ReadInst
 *
 * One ADC sample → instantaneous mains voltage (V), bias-corrected.
 *
 *      v_mains = (v_pin - OFFSET) * ZMPT_GAIN_V_PER_V
 * -------------------------------------------------------------------------- */
Std_ReturnType ZMPT101B_ReadInst(f32* voltage_v);

/* --------------------------------------------------------------------------
 * ZMPT101B_ReadVolts
 *
 * Diagnostics — returns raw voltage at the ADC pin.
 * -------------------------------------------------------------------------- */
Std_ReturnType ZMPT101B_ReadVolts(f32* volts);

/* --------------------------------------------------------------------------
 * ZMPT101B_GetOffset
 *
 * Returns the calibrated DC bias (V at ADC pin) for use by the RMS
 * / power service.
 * -------------------------------------------------------------------------- */
f32 ZMPT101B_GetOffset(void);

#endif /* HAL_DEVICES_ZMPT101B_ZMPT101B_H_ */

/*
 * ZMPT101B_cfg.h
 *
 * Hardware bindings for the ZMPT101B mains-voltage sensor module.
 *
 * The ZMPT101B uses a 1 mA-class voltage transformer plus an op-amp
 * buffer with an adjustable feedback pot. The pot setting determines the
 * gain "mains-V per ADC-V". Two ways to calibrate:
 *
 *   1. Fixed-pot path (recommended for this project):
 *        - Set pot once with a multimeter against known 220 V mains.
 *        - Measure ADC-side V_rms with the firmware's diagnostic mode.
 *        - Compute  gain = mains_V_rms / adc_V_rms.
 *        - Update ZMPT_GAIN_V_PER_V here, recompile.
 *
 *   2. Live calibration path (future work):
 *        - Compare against a Modbus reference meter at runtime.
 *        - Out of scope for the prototyping phase.
 */

#ifndef HAL_DEVICES_ZMPT101B_ZMPT101B_CFG_H_
#define HAL_DEVICES_ZMPT101B_ZMPT101B_CFG_H_

#include "../../SERVICES/system_config.h"

/* ADC channel feeding the ZMPT101B output (PA0 → ADC1_IN0).             */
#define ZMPT_ADC_CHANNEL            SYS_ADC_CH_VOLTAGE

/* Mains-volts per ADC-volt — the fundamental gain of the sensor chain
 * after the on-board pot. This value MUST be empirically calibrated
 * against a multimeter for any meaningful absolute reading.             */
#define ZMPT_GAIN_V_PER_V           SYS_ZMPT_DEFAULT_GAIN_V_V

/* DC bias at the ADC pin under no-mains conditions (V). The op-amp
 * output is centered around VCC/2 by design. ZMPT101B_Calibrate()
 * overwrites this at boot.                                              */
#define ZMPT_DEFAULT_OFFSET_V       SYS_ZMPT_DEFAULT_OFFSET_V

/* Sample count for boot-time bias measurement.                          */
#define ZMPT_CAL_SAMPLES            SYS_CAL_SAMPLES

#endif /* HAL_DEVICES_ZMPT101B_ZMPT101B_CFG_H_ */

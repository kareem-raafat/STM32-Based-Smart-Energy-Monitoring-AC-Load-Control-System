/*
 * ACS712_cfg.h
 *
 * Hardware bindings for the ACS712 current-sensor module.
 *
 * The driver body in ACS712.c is sensor-aware but board-blind. This
 * header is the ONLY place that maps the sensor to a specific ADC channel
 * and sensitivity. Change this file if you switch to a 20 A or 30 A part,
 * or move the sensor to a different ADC channel.
 *
 * Calibration constants here are DEFAULTS — the runtime
 * ACS712_Calibrate() function overwrites the stored zero-offset at boot
 * by averaging samples while the AC line is unloaded.
 */

#ifndef HAL_DEVICES_ACS712_ACS712_CFG_H_
#define HAL_DEVICES_ACS712_ACS712_CFG_H_

#include "../../SERVICES/system_config.h"

/* ADC channel feeding the ACS712 OUT pin (PA1 → ADC1_IN1). */
#define ACS712_ADC_CHANNEL              SYS_ADC_CH_CURRENT

/* Output sensitivity in volts per ampere.
 *   ACS712-05B :  0.185 V/A  (5 A range)
 *   ACS712-20A :  0.100 V/A  (20 A range)
 *   ACS712-30A :  0.066 V/A  (30 A range)
 * Pull from system_config.h so the choice is project-global.            */
#define ACS712_SENSITIVITY_V_PER_A      SYS_ACS712_SENSITIVITY_V_PER_A

/* Default zero-current bias at the ADC pin (V). Overwritten at boot
 * by ACS712_Calibrate(). VCC/2 is the nominal value but real modules
 * drift up to ~30 mV with temperature.                                   */
#define ACS712_DEFAULT_OFFSET_V         SYS_ACS712_DEFAULT_OFFSET_V

/* Number of ADC samples averaged to find the zero-offset at boot.
 * Larger N = lower bias-estimation noise but longer boot delay.          */
#define ACS712_CAL_SAMPLES              SYS_CAL_SAMPLES

#endif /* HAL_DEVICES_ACS712_ACS712_CFG_H_ */

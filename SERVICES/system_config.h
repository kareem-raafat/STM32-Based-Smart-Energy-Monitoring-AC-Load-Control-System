/*
 * system_config.h
 *
 * Centralized project configuration.
 *
 * All "magic numbers" related to the meter live here:
 *   - ADC reference voltage and resolution
 *   - Mains parameters (nominal frequency, expected voltage)
 *   - Sampling parameters (rate, samples per RMS window)
 *   - Sensor calibration constants (gain, zero offset)
 *   - Communication timing (ESP8266, LCD refresh)
 *
 * Rule of thumb: if a number appears in more than one .c file, it belongs
 * here. Driver bodies must NOT contain hard-coded calibration constants.
 *
 * Calibration values below are *defaults*. They are overwritten at boot by
 * ACS712_Calibrate() / ZMPT101B_Calibrate() once the runtime calibration
 * routines run. The defaults exist so the firmware can still produce
 * plausible numbers if calibration is skipped.
 */

#ifndef SERVICES_SYSTEM_CONFIG_H_
#define SERVICES_SYSTEM_CONFIG_H_

/* ==========================================================================
 *  ADC
 * ========================================================================== */

/* VREF+ on the F103 Blue Pill is tied to VDDA (~3.3 V from AMS1117).
 * The AMS1117 is ~2 % accurate; calibrate against a multimeter for
 * absolute readings.                                                        */
#define SYS_ADC_VREF_V          (3.30f)

/* 12-bit SAR on the STM32F103. */
#define SYS_ADC_MAX_COUNT       (4095.0f) /* 4095 */

/* ADC1 channel assignments (must match CubeMX configuration).
 * Remember: F103 ADC1_IN0 = PA0, ADC1_IN1 = PA1, etc.                      */
#define SYS_ADC_CH_VOLTAGE      (0u)   /* PA0  -> ZMPT101B output */
#define SYS_ADC_CH_CURRENT      (1u)   /* PA1  -> ACS712  output */

/* ==========================================================================
 *  Mains
 * ========================================================================== */

#define SYS_MAINS_FREQ_HZ       (50.0f)
#define SYS_MAINS_PERIOD_MS     (20u)     /* 1 / 50 Hz                       */
#define SYS_MAINS_NOMINAL_V     (220.0f)

/* ==========================================================================
 *  Sampling / RMS window
 *
 *  Window must cover an INTEGER number of mains cycles to avoid spectral
 *  leakage in the RMS estimate. With 50 Hz and 2 kHz sample rate, 200
 *  samples = 100 ms = 5 cycles.                                            */
/* ========================================================================== */

#define SYS_SAMPLE_RATE_HZ      (2000u)                          /* per channel */
#define SYS_RMS_WINDOW_MS       (100u)                           /* 5 cycles    */
#define SYS_RMS_WINDOW_SAMPLES  ((SYS_SAMPLE_RATE_HZ * SYS_RMS_WINDOW_MS) / 1000u)

/* Calibration uses many samples averaged at zero load to find the DC bias. */
#define SYS_CAL_SAMPLES         (10000u)

/* ==========================================================================
 *  ZMPT101B (voltage sensor)
 *
 *  The module has an on-board pot that sets gain. Calibrate empirically:
 *    1. Apply a known mains voltage (multimeter reading).
 *    2. Compute V_rms_at_adc using ADC samples (volts at the pin).
 *    3. SYS_ZMPT_GAIN_V_PER_V = mains_v_rms / adc_v_rms.
 *
 *  Default below assumes the pot is set so that 220 V_rms mains -> ~1.0
 *  V_rms at the ADC pin (with the module's internal divider). Adjust after
 *  the first scope check.
 * ========================================================================== */

#define SYS_ZMPT_DEFAULT_OFFSET_V   (SYS_ADC_VREF_V/2.0f)   /* ~VCC/2     */
#define SYS_ZMPT_DEFAULT_GAIN_V_V   (407.4f)                  /* Fine-tuned with caps: 221.0V / 0.5425V */
#define SYS_VOLTAGE_DEADBAND_V  (25.0f)   /* Ignore noise below 25V (noise floor is ~6V) */

/* ==========================================================================
 *  SCT-013-030 (30A/1V Current Transformer)
 *
 *  Outputs 1V RMS at 30A RMS.
 *  Sensitivity: 1V / 30A = 0.03333 V/A
 * ========================================================================== */

#define SYS_ACS712_SENSITIVITY_V_PER_A  (0.03333f)    /* 33.3 mV per Amp */
#define SYS_ACS712_DIVIDER_RATIO        (1.000f)              /* Sensitivity is already at the pin level */
#define SYS_ACS712_DEFAULT_OFFSET_V     (2.1f)              /* voltage divider was applied to the current sensor*/
#define SYS_CURRENT_DEADBAND_A          (5.5f)        /* Temporarily high to ignore the 0.174V noise */
#define SYS_CURRENT_NOISE_FLOOR_A       (0.42f)               /* Calibrated idle current noise subtraction */

/* ==========================================================================
 *  Energy
 * ========================================================================== */

#define SYS_ENERGY_PUBLISH_PERIOD_MS    (1000u)   /* LCD/ESP update rate     */

/* ==========================================================================
 *  ESP8266
 * ========================================================================== */

#define SYS_ESP_BAUD                (115200u)
#define SYS_ESP_AT_TIMEOUT_MS       (2000u)
#define SYS_ESP_CONNECT_TIMEOUT_MS  (15000u)
#define SYS_ESP_RX_BUFFER_SIZE      (256u)

#endif /* SERVICES_SYSTEM_CONFIG_H_ */

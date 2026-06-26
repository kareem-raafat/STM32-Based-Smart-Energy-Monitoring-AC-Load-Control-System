/*
 * adc_utils.h
 *
 * Utility functions for the ADC, including automatic calibration.
 */

#ifndef MCAL_ADC_ADC_UTILS_H_
#define MCAL_ADC_ADC_UTILS_H_

#include "StdTypes.h"

/* 
 * ADC_CalculateOffset
 *
 * Reads 1000 samples from a channel and returns the average voltage.
 * Use this at boot time to find the exact DC bias (Zero-Point) of your 
 * sensors while no current/voltage is being measured.
 *
 * Note: This function takes about 1 second to run (1ms delay between samples).
 */
f32 ADC_CalculateOffset(u32 channel);

#endif /* MCAL_ADC_ADC_UTILS_H_ */

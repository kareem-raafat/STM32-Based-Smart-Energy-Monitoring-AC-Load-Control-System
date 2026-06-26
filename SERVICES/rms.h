/*
 * rms.h
 *
 * ── The "Bucket" for RMS Math ───────────────────────────────────────────────
 *
 * To calculate RMS (Root Mean Square) without saving thousands of samples 
 * in RAM, we use an "accumulator" pattern. 
 * * SERVICES — Root-Mean-Square accumulator (sensor-agnostic, platform-free).
 *
 * Implements the standard discrete RMS:
 *
 *               ┌─────────────────────────────────┐
 *               │           1   N                 │
 *      x_rms =  │  sqrt( ─── × Σ (x[k] - x̄)² )    │
 *               │           N  k=1                │
 *               └─────────────────────────────────┘
 * Instead of storing 200 samples, we just keep the SUM of their squares.
 *
 * ── Why use f64 (double) for the sum? ───────────────────────────────────────
 *
 * This is a common "trap" for beginners! 
 * If you use a standard float (f32) for the sum, after about 10 minutes of 
 * 2000Hz sampling, the sum becomes so large that adding a small squared 
 * sample to it no longer changes the value (precision loss). 
 * Using a double (f64) gives us enough "bits" to run for years without error.
 */

#ifndef SERVICES_RMS_H_
#define SERVICES_RMS_H_

#include "StdTypes.h"

/* This is your measurement bucket */
typedef struct {
    f64 sum_sq;     /* The running total of squared samples */
    u32 n;          /* How many samples have we collected so far? */
    f32 dc_offset;  /* The "center" line of our sensor (usually ~1.65V) */
} Rms_Acc_t;

/* 1. Clear the bucket and set the center line (offset) */
void Rms_Reset(Rms_Acc_t* a, f32 dc_offset);

/* 2. Add a new sample to the bucket: (sample - offset)^2 */
void Rms_Push(Rms_Acc_t* a, f32 sample);

/* 3. Do the final math: sqrt(total / count) */
f32 Rms_Value(const Rms_Acc_t* a);

#endif /* SERVICES_RMS_H_ */

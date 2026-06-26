/*
 * power.h
 *
 * SERVICES — Real / apparent power, power factor, and energy accumulation.
 *
 * Why this module exists separately from rms.h:
 *   - REAL power needs simultaneous v[k]·i[k] sample pairs:
 *
 *           1   N
 *      P = ─── Σ (v[k] - v̄)·(i[k] - ī)
 *           N  k=1
 *
 *   - APPARENT power is just  S = V_rms · I_rms.
 *   - POWER FACTOR  is  PF = P / S.
 *
 *   - Doing this with two independent Rms_Acc_t loses the v×i correlation
 *     and gives PF = 1 always, which is wrong for any reactive load.
 *
 * The accumulator below maintains all three sums in one pass, so the
 * caller pushes (v, i) pairs and gets a coherent PowerResult_t at the
 * end of the window.
 *
 * Energy:
 *      ΔE_Wh   = P_W × Δt_h
 *      ΔE_kWh  = (P_W × Δt_s) / 3.6e6
 *
 * Energy_Accumulate() integrates over wall-clock time supplied by the
 * caller, so this module stays platform-free (no HAL_GetTick).
 */

#ifndef SERVICES_POWER_H_
#define SERVICES_POWER_H_

#include "StdTypes.h"

typedef struct {
    f64 sum_v_sq;   /* Σ (v - v̄)²  for V_rms                 */
    f64 sum_i_sq;   /* Σ (i - ī)²  for I_rms                 */
    f64 sum_v_i;    /* Σ (v - v̄)·(i - ī)  for real power     */
    u32 n;
    f32 v_offset;
    f32 i_offset;
} Power_Acc_t;

typedef struct {
    f32 v_rms;      /* V                                     */
    f32 i_rms;      /* A                                     */
    f32 p_real;     /* W   — real power, time-averaged       */
    f32 s_app;      /* VA  — apparent power = V_rms · I_rms  */
    f32 pf;         /* unitless = P / S, range [-1 .. 1]     */
} PowerResult_t;

/* Reset for a new measurement window. Caller supplies sensor offsets.   */
void Power_Reset(Power_Acc_t* a, f32 v_offset, f32 i_offset);

/* Push one (v, i) sample pair. Both samples MUST be from the same time
 * instant to within a small fraction of a mains period (<100 µs is
 * plenty at 50 Hz). If you alternate-sample with the ADC, that's fine.  */
void Power_Push(Power_Acc_t* a, f32 v_inst, f32 i_inst);

/* Compute V_rms, I_rms, P, S, PF from accumulated sums.
 * Pure function — does not modify the accumulator.                      */
PowerResult_t Power_Compute(const Power_Acc_t* a);

/* --------------------------------------------------------------------------
 * Energy_Accumulate
 *
 * Single-shot energy update. Caller supplies the average power for an
 * elapsed period; this returns the new total in kWh.
 *
 *      kwh_total += (p_real_w × dt_ms) / 3,600,000,000
 *
 * Use a f64 for kwh_total in the calling code if you care about long-
 * running accuracy.
 * -------------------------------------------------------------------------- */
f64 Energy_Accumulate(f64 kwh_total, f32 p_real_w, u32 dt_ms);

#endif /* SERVICES_POWER_H_ */

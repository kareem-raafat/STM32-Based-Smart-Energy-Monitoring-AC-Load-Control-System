/*
 * power.c
 *
 * SERVICES — real / apparent power, power factor, energy accumulator.
 *
 * Three sums, one pass:
 *
 *      sum_v_sq = Σ (v[k] - v̄)²       →  V_rms = sqrt(sum_v_sq / N)
 *      sum_i_sq = Σ (i[k] - ī)²       →  I_rms = sqrt(sum_i_sq / N)
 *      sum_v_i  = Σ (v[k] - v̄)·(i[k] - ī)
 *                                      →  P_real = sum_v_i / N
 *      S_app    = V_rms · I_rms
 *      PF       = P_real / S_app    (clamped when S_app ≈ 0)
 *
 * The single-pass design preserves the v×i correlation. Two independent
 * Rms_Acc_t would compute correct V_rms and I_rms but would always give
 * PF == 1, which is wrong for any reactive load.
 *
 * Energy:
 *      ΔE_kWh = (P_W × Δt_s) / 3.6e6
 *             = (P_W × Δt_ms) / 3.6e9
 *
 * Sign convention: P_real may be negative (current direction reversed,
 * or the meter is on a generation node). PF preserves sign accordingly.
 */

#include "power.h"
#include <math.h>

void Power_Reset(Power_Acc_t* a, f32 v_offset, f32 i_offset)
{
    if (a == NULL_PTR) return;
    a->sum_v_sq = 0.0;
    a->sum_i_sq = 0.0;
    a->sum_v_i  = 0.0;
    a->n        = 0u;
    a->v_offset = v_offset;
    a->i_offset = i_offset;
}

void Power_Push(Power_Acc_t* a, f32 v_inst, f32 i_inst)
{
    if (a == NULL_PTR) return;
    f64 v_ac = (f64)v_inst - (f64)a->v_offset;
    f64 i_ac = (f64)i_inst - (f64)a->i_offset;
    a->sum_v_sq += v_ac * v_ac;
    a->sum_i_sq += i_ac * i_ac;
    a->sum_v_i  += v_ac * i_ac;
    a->n++;
}

PowerResult_t Power_Compute(const Power_Acc_t* a)
{
    PowerResult_t r;
    r.v_rms  = 0.0f;
    r.i_rms  = 0.0f;
    r.p_real = 0.0f;
    r.s_app  = 0.0f;
    r.pf     = 0.0f;

    if ((a == NULL_PTR) || (a->n == 0u)) return r;

    f64 inv_n = 1.0 / (f64)a->n;
    r.v_rms  = (f32)sqrt(a->sum_v_sq * inv_n);
    r.i_rms  = (f32)sqrt(a->sum_i_sq * inv_n);
    r.p_real = (f32)(a->sum_v_i * inv_n);
    r.s_app  = r.v_rms * r.i_rms;
    /* Clamp PF to avoid /0 when load is essentially off. */
    r.pf = (r.s_app > 1e-3f) ? (r.p_real / r.s_app) : 0.0f;
    return r;
}

f64 Energy_Accumulate(f64 kwh_total, f32 p_real_w, u32 dt_ms)
{
    return kwh_total + ((f64)p_real_w * (f64)dt_ms) / 3.6e9;
}

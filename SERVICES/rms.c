/*
 * rms.c
 *
 * This is the implementation of our RMS bucket.
 */

#include "rms.h"
#include <math.h>

void Rms_Reset(Rms_Acc_t* a, f32 dc_offset)
{
    if (a == NULL_PTR) return;

    a->sum_sq    = 0.0;
    a->n         = 0u;
    a->dc_offset = dc_offset;
}

void Rms_Push(Rms_Acc_t* a, f32 sample)
{
     if (a == NULL_PTR)
        return;

    if (isnan(sample) || isinf(sample))
        return;

    f64 ac = (f64)sample - (f64)a->dc_offset;

    if (isnan(ac) || isinf(ac))
        return;

    /* 
     * Step 1: Remove the DC offset to get the "AC part" of the signal.
     * Step 2: Square it (this makes all values positive).
     * Step 3: Add it to our running total.
     */
     
    a->sum_sq += ac * ac;
    a->n++;
}

f32 Rms_Value(const Rms_Acc_t* a)
{
    if ((a == NULL_PTR) || (a->n == 0u))
        return 0.0f;

    f64 mean_sq = a->sum_sq / (f64)a->n;

    /* Protect against invalid values */
    if (mean_sq < 0.0 || isnan(mean_sq) || isinf(mean_sq))
        return 0.0f;

    f64 result = sqrt(mean_sq);

    /* Protect result too */
    if (isnan(result) || isinf(result))
        return 0.0f;

    return (f32)result;
}

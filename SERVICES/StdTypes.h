/*
 * StdTypes.h
 *
 * Project-wide primitive types and the standard driver return contract.
 *
 * Every driver entry point that can fail returns Std_ReturnType so error
 * handling stays uniform across MCAL and HAL_DEVICES layers. Application
 * code never has to remember which driver returns what.
 */

#ifndef SERVICES_STDTYPES_H_
#define SERVICES_STDTYPES_H_

#include <stdint.h>
#include <stdbool.h>

/* --------------------------------------------------------------------------
 * Fixed-width integer aliases
 * -------------------------------------------------------------------------- */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;

typedef float    f32;
typedef double   f64;

typedef enum {
    FALSE = 0,
    TRUE  = 1
} bool_t;

/* --------------------------------------------------------------------------
 * Std_ReturnType
 *
 * Uniform driver return contract. Drivers MUST use these values; they MUST
 * NOT return raw HAL_StatusTypeDef. This keeps higher layers decoupled
 * from the ST HAL.
 * -------------------------------------------------------------------------- */
typedef enum {
    E_OK       = 0,   /* operation succeeded                                */
    E_NOK      = 1,   /* generic failure                                    */
    E_TIMEOUT  = 2,   /* operation did not complete within deadline         */
    E_INVALID  = 3,   /* invalid argument or state                          */
    E_BUSY     = 4,   /* peripheral or driver is busy with another request  */
    E_NOT_INIT = 5    /* function called before _Init()                     */
} Std_ReturnType;

/* --------------------------------------------------------------------------
 * NULL_PTR — not all toolchains define NULL identically in C; use this
 * for explicit pointer-null comparisons in driver code.
 * -------------------------------------------------------------------------- */
#ifndef NULL_PTR
#define NULL_PTR ((void*)0)
#endif

#endif /* SERVICES_STDTYPES_H_ */

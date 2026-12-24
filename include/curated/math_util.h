/* math_util.h - the lookup curve of TU MathUtil.cpp (0x13bb00-0x13c38f;
 * our name), for the curated TUs: piecewise linear over sorted keys, the
 * engine model's torque curve.
 */
#ifndef CURATED_MATH_UTIL_H
#define CURATED_MATH_UTIL_H

#include "types.h"

/* a lookup curve over sorted keys: the segment last found (0x10 B) */
typedef struct Curve {
    u32         count;              /* +0x0 */
    u32         index;              /* +0x4 the key above x (0: at the first) */
    float       frac;               /* +0x8 from keys[index] back toward keys[index - 1] */
    const float *keys;              /* +0xc */
} Curve;

Curve *Curve_ctor(Curve *self);                                                 /* 0x0013c210 */
void  Curve_Set(Curve *self, u32 count, const float *keys);                     /* 0x0013c230 */
void  Curve_Locate(Curve *self, float x);                                       /* 0x0013c250 */
float Curve_Eval(Curve *self, const float *values);                             /* 0x0013c340 */

#endif /* CURATED_MATH_UTIL_H */

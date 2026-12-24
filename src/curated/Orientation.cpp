/* Orientation.cpp - curated reconstruction of the code at 0x140d90-0x1412bf
 * (no asserts; our name): the conversions between an orientation's yaw,
 * pitch and roll (radians) and its forward and up vectors. Motnctrl.cpp
 * ends before it; Parameterblocks.cpp follows at 0x1412c0.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"         /* Vec4 */
#include "curated/vu0.h"
#include "curated/quadzilla_game.h"

/* the game object: it sits in this TU's .bss (the static initializer 0x0044cc40 builds it and registers its
   destructor) */
QuadzillaGame g_quadzillaGame;                  /* 0x00486110 */

extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern float FastAcosPrecise(float x);                                          /* 0x001ab720 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */
extern float fabsf(float x);                                                    /* (abs.s) */

#define PI_2                    1.5707964f
#define TWO_PI                  6.2831855f
#define GIMBAL_RANGE            0.1745f         /* 10 degrees */

/* |(a, b)| (inlined) */
static inline float OR_Len2(float a, float b)
{
    return SQRTF(a * a + b * b);
}

/* 0x00140d90 (956 B) yaw (about y, from +z), pitch (about x) and roll
   (about z) of the frame fwd/up, with the sines and cosines of the last
   two; near +-90 degrees of pitch the roll is folded into the yaw. 0
   without yaw, pitch or roll. */
int Orientation_FromVectors(const Vec4 *fwd, const Vec4 *up, float *yaw, float *pitch,
                            float *roll, float *sinRoll, float *cosRoll, float *cosPitch,
                            float *sinPitch)
{
    Vec4 f, u;
    float len, k, t, fz, ux, uy, uz, fy, cy, sy, fx;

    VEC4_COPY_CTOR2(&f, fwd, &u, up);
    if (yaw == NULL || pitch == NULL || roll == NULL)
        return 0;
    fx = f.x;
    fy = f.y;
    fz = f.z;
    ux = u.x;
    uy = u.y;
    uz = u.z;
    len = OR_Len2(fx, fz);
    sy = 0.0f;
    if (len == 0.0f) {
        cy = 1.0f;
    } else {
        k = 1.0f / len;
        cy = fz * k;
        sy = fx * k;
    }
    *yaw = FastAcosPrecise(cy);
    if (fx < 0.0f)
        *yaw = -*yaw;
    /* turned back by the yaw */
    k = fz * cy + fx * sy;
    t = ux * cy - uz * sy;
    fz = k;
    k = uz * cy + ux * sy;
    ux = t;
    uz = k;
    len = OR_Len2(fz, fy);
    if (len == 0.0f) {
        *cosPitch = 1.0f;
        *sinPitch = 0.0f;
    } else {
        k = 1.0f / len;
        *cosPitch = fz * k;
        *sinPitch = fy * k;
    }
    *pitch = FastAcosPrecise(*cosPitch);
    if (fy < 0.0f)
        *pitch = -*pitch;
    /* and by the pitch */
    fy = uy * *cosPitch - uz * *sinPitch;
    len = OR_Len2(ux, fy);
    if (len == 0.0f) {
        *cosRoll = 1.0f;
        *sinRoll = 0.0f;
    } else {
        k = 1.0f / len;
        *cosRoll = fy * k;
        *sinRoll = ux * k;
    }
    *roll = FastAcosPrecise(*cosRoll);
    if (ux < 0.0f)
        *roll = -*roll;
    if (FABSF(*pitch - PI_2) < GIMBAL_RANGE) {
        *yaw = *yaw - *roll;
        if (*yaw < 0.0f)
            *yaw += TWO_PI;
        *roll = 0.0f;
    } else if (FABSF(*pitch + PI_2) < GIMBAL_RANGE) {
        *yaw = *yaw + *roll;
        if (!(*yaw <= TWO_PI))
            *yaw -= TWO_PI;
        *roll = 0.0f;
    }
    return 1;
}

/* 0x00141150 (368 B) the forward (+z) and up (+y) vectors turned by roll
   (about z), pitch (about x) and yaw (about y), in that order; 0 without
   either vector */
int Orientation_ToVectors(Vec4 *fwd, Vec4 *up, float yaw, float pitch, float roll)
{
    float c, s, a, b;
    float t, u;

    if (up == NULL || fwd == NULL)
        return 0;
    up->x = 0.0f;
    up->y = 1.0f;
    up->z = 0.0f;
    fwd->x = 0.0f;
    fwd->y = 0.0f;
    fwd->z = 1.0f;
    PolySinCos(roll, &s, &c);
    a = up->x * c + up->y * s;
    b = up->y * c - up->x * s;
    up->x = a;
    up->y = b;
    PolySinCos(pitch, &s, &c);
    a = up->y;
    t = up->z * c - a * s;
    u = a * c + up->z * s;
    up->z = t;
    up->y = u;
    t = fwd->z * c - fwd->y * s;
    u = fwd->y * c + fwd->z * s;
    fwd->z = t;
    fwd->y = u;
    PolySinCos(yaw, &s, &c);
    t = up->x * c + up->z * s;
    u = up->z * c - up->x * s;
    up->x = t;
    up->z = u;
    t = fwd->z * c - fwd->x * s;
    u = fwd->x * c + fwd->z * s;
    fwd->x = u;
    fwd->z = t;
    return 1;
}

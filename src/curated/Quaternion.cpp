/* Quaternion.cpp - curated reconstruction of the quaternion slerp
 * (0x2f8650-0x2f87bf). The TU has no asserts and no name in the binary
 * (ours); its two guarded statics sit at gp-0x7984/-0x7980 (0x46156c,
 * 0x461570) with their data at 0x4a9640.
 * QuadzillaUIInfo.cpp ends before it; Jukebox.cpp follows at 0x2f87c0.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"                 /* Vec4 */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9600 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9610 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a9620 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a9630 (not used) */

extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern float fabsf(float x);                                                    /* abs.s */

/* sin x ~ x (1 - x^2/6 + x^4/120 - x^6/5040), by Horner in VU0 (x, y, z
   are three angles at once; w is 1) */
static Vec4 s_sinCoefs;                         /* 0x004a9640 */
static s32  s_mask;                             /* 0x004a9650 -1, never read */
static char s_sinCoefsSet;                      /* 0x0046156c */
static char s_maskSet;                          /* 0x00461570 */

static inline float SinPoly(float x)
{
    float x2 = x * x;

    return x * (s_sinCoefs.w + x2 * (-s_sinCoefs.z + x2 * (s_sinCoefs.y - x2 * s_sinCoefs.x)));
}

static const float s_one = 1.0f;                /* 0x00408a10 */

/* 0x002f8650 (360 B) out = a slerped toward b by t, along the shorter arc
   (b negated when a.b < 0); a itself when a.b is +-1 */
#ifdef __MWERKS__
/* (the original's VU0: a.b, the angle through FastAcos, the three sines at
   once by Horner in vf23, out = (a sin((1-t)th) + b' sin(t th)) / sin th) */
void Quat_Slerp(const Vec4 *a, const Vec4 *b, Vec4 *out, float t)
{
    float *tp;
    const float *one;
    Vec4 *o;
    Vec4 *coefs;

    if (!s_sinCoefsSet) {
        s_sinCoefs.x = 0.0001984127f;          /* 0x39500d01 */
        s_sinCoefs.y = 0.008333333f;           /* 0x3c088888 */
        s_sinCoefs.z = 0.1666667f;             /* 0x3e2aaaad */
        s_sinCoefs.w = 1.0f;
        s_sinCoefsSet = 1;
    }
    if (!s_maskSet) {
        s_mask = -1;
        s_maskSet = 1;
    }
    o = out;
    tp = &t;
    one = &s_one;
    coefs = &s_sinCoefs;
    asm {
        .set noreorder
        lqc2 $vf7, 0(a)
        lqc2 $vf8, 0(b)
        vmaxw.wxyz $vf10, $vf0, $vf0w
        vmul.wxyz $vf9, $vf7, $vf8
        lw $t1, 0(tp)
        lwc1 $f1, 0(one)
        vadday.x $ACC, $vf9, $vf9y
        vmaddaz.x $ACC, $vf10, $vf9z
        vmaddw.x $vf1, $vf10, $vf9w
        qmtc2 $t1, $vf2
        lui $t1, 0x8000
        lui $t2, 0x3f80
        qmfc2 $t0, $vf1
        vaddx.xyz $vf2, $vf0, $vf2x
        mtc1 $t0, $f0
        nop
        abs.s $f12, $f0
        vabs.x $vf1, $vf1
        c.lt.s $f12, $f1
        nop
        bc1f done
        and $t1, $t1, $t0
        or $t1, $t1, $t2
        jal FastAcos
        qmtc2 $t1, $vf3
        nop
        mfc1 $t0, $f0
        nop
        qmtc2 $t0, $vf21
        lqc2 $vf4, 0(coefs)
        vmulx.y $vf21, $vf2, $vf21x
        vaddax.z $ACC, $vf0, $vf21x
        vmsubx.z $vf21, $vf2, $vf21x
        vmul.xyz $vf22, $vf21, $vf21
        vadday.xyz $ACC, $vf0, $vf4y
        vmsubx.xyz $vf23, $vf22, $vf4x
        vmulx.y $vf21, $vf21, $vf3x
        vsubaz.xyz $ACC, $vf0, $vf4z
        vmadd.xyz $vf23, $vf22, $vf23
        vaddaw.xyz $ACC, $vf0, $vf4w
        vmadd.xyz $vf23, $vf22, $vf23
        vmul.xyz $vf23, $vf21, $vf23
        vdiv $Q, $vf0w, $vf23x
        vmulaz.wxyz $ACC, $vf7, $vf23z
        vmaddy.wxyz $vf7, $vf8, $vf23y
        vwaitq
        vmulq.wxyz $vf7, $vf7, $Q
    done:
        sqc2 $vf7, 0(o)
    }
}
#else
void Quat_Slerp(const Vec4 *a, const Vec4 *b, Vec4 *out, float t)
{
    Vec4 r;
    float d, sign, theta, sinTheta, sa, sb, q;

    if (!s_sinCoefsSet) {
        s_sinCoefs.x = 0.0001984127f;          /* 0x39500d01 */
        s_sinCoefs.y = 0.008333333f;           /* 0x3c088888 */
        s_sinCoefs.z = 0.1666667f;             /* 0x3e2aaaad */
        s_sinCoefs.w = 1.0f;
        s_sinCoefsSet = 1;
    }
    if (!s_maskSet) {
        s_mask = -1;
        s_maskSet = 1;
    }
    r = *a;
    d = a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
    if (FABSF_INTR(d) < 1.0f) {                      /* DAT_00408a10 */
        sign = d < 0.0f ? -1.0f : 1.0f;
        theta = FastAcos(FABSF_INTR(d));
        sinTheta = SinPoly(theta);
        sb = sign * SinPoly(t * theta);
        sa = SinPoly(theta - t * theta);
        q = 1.0f / sinTheta;
        VEC4_SET(&r, (a->x * sa + b->x * sb) * q, (a->y * sa + b->y * sb) * q, (a->z * sa + b->z * sb) * q, (a->w * sa + b->w * sb) * q);
    }
    *out = r;
}
#endif

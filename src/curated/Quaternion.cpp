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
#include "curated/vu0_ops.h"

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

static const float s_one = 1.0f;                /* 0x00408a10 */
Vec4 g_quatIdentity = { 1.0f, 0.0f, 0.0f, 0.0f };   /* 0x00408a20 */

/* 0x002f8650 (360 B) out = a slerped toward b by t, along the shorter arc
   (b negated when a.b < 0); a itself when a.b is +-1 */
/* (on VU0: a.b, the angle through FastAcos, the three sines at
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
    VU0_QUAT_SLERP(o, a, b, tp, one, coefs);
}

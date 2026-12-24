/* fastmath.cpp - curated reconstruction of TU "fastmath.cpp"
 * (0x1aab50-0x1abadf, asserts at 0x4223a8): the game's quick trig.
 * SimpleThrillCamera.cpp ends before it; SearchList.cpp follows at
 * 0x1abae0.
 *
 * Two kinds: tables built at start-up (FastMath_Init) and read with
 * linear steps (sin and cos together, 6001 entries over -pi .. pi; acos
 * over -1 .. 1 in 30001; and a precise acos near 1, 25 tables of 401
 * for 1 - x in [2^(k-25), 2^(k-24)), the first from 0), and the Taylor
 * series of sin and cos to x^15 and x^16 (Poly*).
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"                 /* Mem_AllocTemp, Mem_Free, memcpy */

extern double acos(double x);                                                   /* 0x003694a8: j 0x364530 */
extern double cos(double x);                                                    /* 0x003684d0 */
extern double sin(double x);                                                    /* 0x00368d18 */
extern float atanf(float x);                                                    /* 0x00368e50 */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */

static const char kFile[] = "fastmath.cpp";

#define FM_PI                   3.14159274f
#define FM_TWO_PI               6.28318548f
#define FM_ACOS_LEVELS          25

/* an entry of the sin, cos table */
typedef struct SinCosEntry {
    float       cos;                /* +0x0 */
    float       sin;                /* +0x4 */
} SinCosEntry;

/* a table of the precise acos: acos(1 - u) for u from start, scale
   entries per unit */
typedef struct AcosLevel {
    float       start;              /* +0x0 */
    float       scale;              /* +0x4 */
    float      *table;              /* +0x8 */
} AcosLevel;

/* the Taylor terms (each its own constant, 8 apart) */
static float kCos2        = -0.5f;              /* 0x004050c0 -1/2! */
static float kCos4        = 0.0416666679f;      /* 0x004050c8 1/4! */
static float kCos6        = -0.00138888892f;    /* 0x004050d0 */
static float kCos8        = 2.48015876e-05f;    /* 0x004050d8 */
static float kCos10       = -2.75573200e-07f;   /* 0x004050e0 */
static float kCos12       = 2.08767559e-09f;    /* 0x004050e8 */
static float kCos14       = -1.14707462e-11f;   /* 0x004050f0 */
static float kCos16       = 4.77947760e-14f;    /* 0x004050f8 1/16! */
static float kSin3        = -0.166666672f;      /* 0x00405100 -1/3! */
static float kSin5        = 0.00833333377f;     /* 0x00405108 */
static float kSin7        = -0.000198412701f;   /* 0x00405110 */
static float kSin9        = 2.75573188e-06f;    /* 0x00405118 */
static float kSin11       = -2.50521079e-08f;   /* 0x00405120 */
static float kSin13       = 1.60590444e-10f;    /* 0x00405128 */
static float kSin15       = -7.64716415e-13f;   /* 0x00405130 -1/15! */

/* the table sizes (the last entry repeats the one before) */
static s32 s_acosSize = 30001;                  /* 0x00405138 */
static s32 s_sinCosSize = 6001;                 /* 0x00405140 */
static s32 s_acosLevelSize = 401;               /* 0x00405148 */

static float s_acosScale;                       /* 0x004987e0 entries per unit */
static float s_sinCosScale;                     /* 0x004987e8 entries per radian */
static float s_sinCosStep;                      /* 0x004987f0 radians per entry */
static float *s_acosTable;                      /* 0x004987f8 */
static AcosLevel s_acosLevels[FM_ACOS_LEVELS];  /* 0x00498800 */
static SinCosEntry *s_sinCosTable;              /* 0x00498930 */

/* 0x001aab50 (356 B) acos over -1 .. 1; 0 when out of memory */
int FastMath_BuildAcos(void)
{
    s32 i;
    float *p;
    float x, step;

    s_acosScale = 0.5f * (float)(s_acosSize - 2);
    if (s_acosTable != NULL)
        Mem_Free(s_acosTable, kFile, 104);
    if ((s_acosTable = (float *)Mem_AllocTemp(s_acosSize * 4, kFile, 106)) == NULL)
        return 0;
    step = 2.0f / (float)(s_acosSize - 2);
    p = s_acosTable;
    for (i = 0; i < s_acosSize - 1; i++) {
        x = -1.0f + (float)i * step;
        if (!(x <= 1.0f))
            x = 1.0f;
        *p++ = (float)acos((double)x);
    }
    *p = p[-1];
    return 1;
}

/* 0x001aacc0 (392 B) cos and sin over -pi .. pi; 0 when out of memory */
int FastMath_BuildSinCos(void)
{
    s32 i;
    SinCosEntry *e;
    float x, step;

    s_sinCosScale = (float)(s_sinCosSize - 2) / FM_TWO_PI;
    s_sinCosStep = FM_TWO_PI / (float)(s_sinCosSize - 2);
    if (s_sinCosTable != NULL)
        Mem_Free(s_sinCosTable, kFile, 133);
    if ((s_sinCosTable = (SinCosEntry *)Mem_AllocTemp(s_sinCosSize * 8, kFile, 135)) == NULL)
        return 0;
    step = FM_TWO_PI / (float)(s_sinCosSize - 2);
    e = s_sinCosTable;
    for (i = 0; i < s_sinCosSize - 1; i++) {
        x = (float)i * step - FM_PI;
        e->cos = (float)cos((double)x);
        e->sin = (float)sin((double)x);
        e++;
    }
    e->cos = e[-1].cos;
    e->sin = e[-1].sin;
    return 1;
}

/* 0x001aae50 (388 B) the precise acos tables, each twice as wide as the
   one before; 0 when out of memory */
int FastMath_BuildAcosPrecise(void)
{
    float lo, hi;
    s32 k, i;

    lo = 0.0f;
    hi = 5.96046448e-08f;                                   /* 2^-24 */
    for (k = 0; k <= FM_ACOS_LEVELS - 1; k++) {
        float *p;
        float **tp;
        float scale;

        tp = &s_acosLevels[k].table;
        if (*tp != NULL)
            Mem_Free(*tp, kFile, 161);
        if ((*tp = (float *)Mem_AllocTemp(s_acosLevelSize * 4, kFile, 163)) == NULL)
            return 0;
        s_acosLevels[k].start = lo;
        scale = (float)(s_acosLevelSize - 2) / (hi - lo);
        s_acosLevels[k].scale = scale;
        p = *tp;
        for (i = 0; i < s_acosLevelSize - 1; i++)
            *p++ = (float)acos((double)(1.0f - (lo + (float)i / scale)));
        *p = p[-1];
        lo = hi;
        hi *= 2.0f;
    }
    return 1;
}

/* 0x001aafe0 (120 B) sin from the table, -pi .. pi */
float FastSin(float x)
{
    float v = (FM_PI + x) * s_sinCosScale;
    s32 i;

    FTOI_STORE_S(i, v);

    return s_sinCosTable[i].sin + s_sinCosStep * (s_sinCosTable[i].cos * (v - (float)i));
}

/* 0x001ab060 (120 B) cos from the table, -pi .. pi */
float FastCos(float x)
{
    float v = (FM_PI + x) * s_sinCosScale;
    s32 i;

    FTOI_STORE_S(i, v);

    return s_sinCosTable[i].cos - s_sinCosStep * (s_sinCosTable[i].sin * (v - (float)i));
}

/* 0x001ab0e0 (148 B) cos by its series */
float PolyCos(float x)
{
    float x2 = x * x;

    return 1.0f + x2 * (kCos2 + x2 * (kCos4 + x2 * (kCos6 + x2 * (kCos8 + x2 * (kCos10 +
                        x2 * (kCos12 + x2 * (kCos14 + kCos16 * x2)))))));
}

/* 0x001ab180 (132 B) sin by its series */
float PolySin(float x)
{
    float x2 = x * x;

    return x * (1.0f + x2 * (kSin3 + x2 * (kSin5 + x2 * (kSin7 + x2 * (kSin9 + x2 * (kSin11 +
                             x2 * (kSin13 + kSin15 * x2)))))));
}

/* 0x001ab210 (140 B) tan from the table, -pi .. pi */
float FastTan(float x)
{
    float v = (FM_PI + x) * s_sinCosScale;
    s32 i;

    FTOI_STORE_S(i, v);
    float d = s_sinCosStep * (v - (float)i);

    return (s_sinCosTable[i].sin + d * s_sinCosTable[i].cos) / (s_sinCosTable[i].cos - d * s_sinCosTable[i].sin);
}

/* PolySin, inlined in PolyTan, PolySinCos and PolySinCosTan */
static inline float PolySin_In(float x)
{
    float x2 = x * x;

    return x * (1.0f + x2 * (kSin3 + x2 * (kSin5 + x2 * (kSin7 + x2 * (kSin9 + x2 * (kSin11 +
                             x2 * (kSin13 + kSin15 * x2)))))));
}

/* PolyCos, inlined in PolyTan, PolySinCos and PolySinCosTan */
static inline float PolyCos_In(float x)
{
    float x2 = x * x;

    return 1.0f + x2 * (kCos2 + x2 * (kCos4 + x2 * (kCos6 + x2 * (kCos8 + x2 * (kCos10 +
                        x2 * (kCos12 + x2 * (kCos14 + kCos16 * x2)))))));
}

/* 0x001ab2a0 (276 B) tan by the series (both inlined) */
float PolyTan(float x)
{
    float s = PolySin_In(x);
    float c = PolyCos_In(x);

    return s / c;
}

/* 0x001ab3c0 (272 B) sin and cos by their series (inlined) */
void PolySinCos(float x, float *s, float *c)
{
    *s = PolySin_In(x);
    *c = PolyCos_In(x);
}

/* 0x001ab4d0 (164 B) sin and cos from the table */
void FastSinCos(float x, float *s, float *c)
{
    float v = (FM_PI + x) * s_sinCosScale;
    s32 i;

    FTOI_STORE_S(i, v);
    v = s_sinCosStep * (v - (float)i);

    *s = s_sinCosTable[i].sin + v * s_sinCosTable[i].cos;
    *c = s_sinCosTable[i].cos - v * s_sinCosTable[i].sin;
}

/* 0x001ab580 (296 B) sin, cos and tan by the series (inlined) */
void PolySinCosTan(float x, float *s, float *c, float *t)
{
    *s = PolySin_In(x);
    *c = PolyCos_In(x);
    *t = *s / *c;
}

/* 0x001ab6b0 (112 B) acos from the table, -1 .. 1 */
float FastAcos(float x)
{
    float v = (1.0f + x) * s_acosScale;
    s32 i;
    float f;

    FTOI_STORE_S(i, v);
    f = v - (float)i;

    return (1.0f - f) * s_acosTable[i] + f * s_acosTable[i + 1];
}

/* 0x001ab720 (336 B) acos from the precise tables, picked by the exponent
   of 1 - |x| (acos(x) = pi - acos(-x) below 0) */
float FastAcosPrecise(float x)
{
    float base, sign, v;
    u64 bits;
    s32 level, i;

    if (x < 0.0f) {
        x = 1.0f + x;
        base = FM_PI;
        sign = -1.0f;
    } else {
        x = 1.0f - x;
        base = 0.0f;
        sign = 1.0f;
    }
    bits = *(u64 *)&x;                          /* (a 64-bit long read over the float) */
    level = (s32)(((bits & 0x7f800000) >> 23) - 102);
    if (level > FM_ACOS_LEVELS - 1)
        level = FM_ACOS_LEVELS - 1;
    else if (level < 0)
        level = 0;
    v = (x - s_acosLevels[level].start) * s_acosLevels[level].scale;
    FTOI_STORE_S(i, v);
    v -= (float)i;
    return base + sign * ((1.0f - v) * s_acosLevels[level].table[i] + v * s_acosLevels[level].table[i + 1]);
}

/* 0x001ab870 (8 B) the library's atanf (a tail jump) */
float FastAtan(float x)
{
    return atanf(x);
}

#ifdef __MWERKS__
/* rsqrt.s with its inputs ahead of the result address (the original's
   register choice at these two sites) */
static inline float RSQRTF_S(float a, float b)
{
    float r;

    __asm__ __volatile__("rsqrt.s $f8, %0, %1\n" "swc1 $f8, 0(%2)\n" : : "f"(a), "f"(b), "r"(&r) : "memory");
    return r;
}
#else
#define RSQRTF_S(a, b)          ((a) / sqrtf(b))
#endif

/* 0x001ab880 (104 B) the angle of (x, y), from the acos table */
float FastAtan2(float y, float x)
{
    float a;

    x *= RSQRTF_S(1.0f, y * y + x * x);                        /* rsqrt.s */
    a = FastAcos(x);

    if (y < 0.0f)
        a = -a;
    return a;
}

/* 0x001ab8f0 (104 B) the same from the precise acos */
float FastAtan2Precise(float y, float x)
{
    float a;

    x *= RSQRTF_S(1.0f, y * y + x * x);                        /* rsqrt.s */
    a = FastAcosPrecise(x);

    if (y < 0.0f)
        a = -a;
    return a;
}

/* 0x001ab960 (44 B) the tables built (at start-up) */
void FastMath_Init(void)
{
    FastMath_BuildAcos();
    FastMath_BuildAcosPrecise();
    FastMath_BuildSinCos();
}

/* 0x001ab990 (152 B) the tables freed (the pointers kept, as the
   original) */
void FastMath_Shutdown(void)
{
    s32 k;

    if (s_acosTable != NULL)
        Mem_Free(s_acosTable, kFile, 597);
    for (k = 0; k < FM_ACOS_LEVELS; k++) {
        if (s_acosLevels[k].table != NULL)
            Mem_Free(s_acosLevels[k].table, kFile, 601);
    }
    if (s_sinCosTable != NULL)
        Mem_Free(s_sinCosTable, kFile, 605);
}

/* 0x001aba30 (164 B) the angle brought into -pi .. pi */
void Angle_Wrap(float *angle)
{
    float a = fmodf(*angle, FM_TWO_PI);

    *angle = a;
    if (!(a <= FM_PI))
        *angle = a - FM_TWO_PI;
    else if (a < -FM_PI) {
        a += FM_TWO_PI;
        *angle = a;
    }
}

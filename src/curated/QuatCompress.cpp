/* QuatCompress.cpp - curated reconstruction of the TU after
 * MotionLibrary.cpp (0x1cb7e0-0x1cbe0f; its name is unknown, it has no
 * asserts): the rotation keys' quaternion packing (curated/keyframe.h).
 * A quaternion, its scalar first, is kept as its angle and axis: 4 bytes
 * (the angle in 256ths of a turn, the axis times 127) or 4 shorts (4096ths,
 * times 32767). Unpacking reads the half angle's cosine and scaled sine
 * from tables the TU's static initializer builds.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/keyframe.h"
#include "curated/v4.h"

extern float FastSin(float x);                                                  /* 0x001aafe0 */
extern float FastAcosPrecise(float x);                                          /* 0x001ab720 */
extern float cosf(float x);                                                     /* 0x00369120 */
extern float sinf(float x);                                                     /* 0x003693c0 */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */

#define QC_PI                   3.14159274f

static float s_shortTable[4096 * 2];                   /* 0x00499240: sin * k, cos per entry */
static float s_byteTable[256 * 2];                     /* 0x004a1240: sin * k, cos per entry */

/* the vector header's origin (static initializer 0x0044e640; its X, Y and
   Z axes follow, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499200 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499210 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00499220 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00499230 (not used) */

/* the tables' builder: an empty object of the TU whose ctor the static
   initializer runs */
typedef struct QuatTables {
    u8 unused;
    /* the original's constructor (0x001cb7e0, compiled from QuatTables_ctor; config/symbol_aliases.csv):
       the static initializer 0x0044e640 builds s_quatTables after the vector block */
    QuatTables();
} QuatTables;

QuatTables *QuatTables_ctor(QuatTables *self);

static QuatTables s_quatTables;                         /* 0x004612ec (gp-0x7c04) */

/* 0x001cb7e0 (300 B) the tables filled: entry i holds the sine and cosine
   of half of i 4096ths (256ths) of a turn */
QuatTables *QuatTables_ctor(QuatTables *self)
{
    s32 i;
    float a;

    for (i = 0; i < 4096.0f; i++) {                     /* (compared as a float) */
        a = (QC_PI / 4096.0f) * i;
        s_shortTable[i + i] = 3.05185094e-05f * sinf(a);                /* 1 / 32767 */
        s_shortTable[i + i + 1] = cosf(a);
    }
    for (i = 0; i < 256; i++) {
        a = (QC_PI / 256.0f) * i;
        s_byteTable[i + i] = 0.00787401572f * sinf(a);                  /* 1 / 127 */
        s_byteTable[i + i + 1] = cosf(a);
    }
    return self;
}

/* q's angle and unit axis (a macro block) */
#define QUAT_TO_ANGLE_AXIS(res, q, axis) { \
    float half = FastAcosPrecise((q)->x); \
    float s, lenSq, k; \
 \
    if (half != 0.0f) \
        { \
        s = 1.0f / FastSin(half); \
        (axis)->x = (q)->y * s; \
        (axis)->y = (q)->z * s; \
        (axis)->z = (q)->w * s; \
    } \
    else \
        { \
        (axis)->x = 1.0f; \
        (axis)->y = 0.0f; \
        (axis)->z = 0.0f; \
    } \
    half *= 2.0f; \
    lenSq = (axis)->x * (axis)->x + (axis)->y * (axis)->y + (axis)->z * (axis)->z; \
    if (lenSq == 0.0f) { \
        *(axis) = s_origin; \
    } else { \
        { float r_; __asm__ __volatile__("rsqrt.s $f8, %1, %2\n" "swc1 $f8, 0(%0)\n" : : "r"(&r_), "f"(1.0f), "f"(lenSq) : "memory"); k = r_; } \
        (axis)->x = (axis)->x * k; \
        (axis)->y = (axis)->y * k; \
        (axis)->z = (axis)->z * k; \
    } \
    (res) = half; \
}


/* 0x001cb910 (504 B) q packed in 4 bytes: the angle rounded to 256ths of
   a turn, the axis times 127 */
void ByteQuat_Pack(u8 *dst, const Vec4 *q)
{
    Vec4 axis;
    float angle;
    s32 a;
    s8 v[3];

    VU0_SET_DEFAULT(&axis);
    QUAT_TO_ANGLE_AXIS(angle, q, &axis);
    s32 b;
    FTOI_STORE_S(a, 40.5845108f * angle + 0.5f);
    dst[0] = (s8)a;
    FTOI_STORE_S(b, 127.0f * axis.x + 0.5f);
    v[0] = (s8)b;
    FTOI_STORE_S(b, 127.0f * axis.y + 0.5f);
    v[1] = (s8)b;
    FTOI_STORE_S(b, 127.0f * axis.z + 0.5f);
    v[2] = (s8)b;
    dst[1] = v[0];
    dst[2] = v[1];
    dst[3] = v[2];
}


/* 0x001cbb10 (124 B) */
void ByteQuat_Unpack(const u8 *src, Vec4 *q)
{
    s32 k = src[0] + src[0];
    float s = s_byteTable[k];

    q->x = s_byteTable[k + 1];
    q->y = (float)(s8)src[1] * s;
    q->z = (float)(s8)src[2] * s;
    q->w = (float)(s8)src[3] * s;
}

/* 0x001cbb90 (508 B) q packed in 4 shorts: the angle in 4096ths of a turn
   (truncated, not rounded), the axis times 32767 */
void ShortQuat_Pack(s16 *dst, const Vec4 *q)
{
    Vec4 axis;
    float angle;
    s32 a;
    s16 v[3];

    VU0_SET_DEFAULT(&axis);
    QUAT_TO_ANGLE_AXIS(angle, q, &axis);
    FTOI_STORE(a, 651.898621f * angle);
    dst[0] = (s16)a;
    {
        s32 b;

        float k = 32767.0f;
        FTOI_STORE(b, k * axis.x + 0.5f);
        v[0] = (s16)b;
        FTOI_STORE(b, k * axis.y + 0.5f);
        v[1] = (s16)b;
        FTOI_STORE(b, k * axis.z + 0.5f);
        v[2] = (s16)b;
    }
    dst[1] = v[0];
    dst[2] = v[1];
    dst[3] = v[2];
}


/* 0x001cbd90 (124 B) */
void ShortQuat_Unpack(const s16 *src, Vec4 *q)
{
    s32 k = (u16)src[0] + (u16)src[0];
    float s = s_shortTable[k];

    q->x = s_shortTable[k + 1];
    q->y = (float)src[1] * s;
    q->z = (float)src[2] * s;
    q->w = (float)src[3] * s;
}

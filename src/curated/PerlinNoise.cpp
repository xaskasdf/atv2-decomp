/* PerlinNoise.cpp - curated reconstruction of the noise TU (0x3454c0-
 * 0x3458ef, no asserts; our name): Ken Perlin's reference noise in
 * floats, only its 1-D noise used (the rider's idle sway). Its tables are
 * made on the first call from rand(). LineBreaker.cpp ends before it;
 * zlib follows.
 *
 * Checked against the disassembly.
 */
#include "curated/game_random.h"       /* rand, Noise1 */
#include "curated/game_object.h"     /* SQRTF */
#include "curated/collision_object.h"  /* Vec4 */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004f85a0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004f85b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004f85c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004f85d0 (not used) */

extern float sqrtf(float x);                                                    /* sqrt.s */

#define B                       0x100
#define BM                      0xff
#define N                       0x1000

static s32   s_p[B + B + 2];                    /* 0x004f85e0 the permutation */
static float s_g3[B + B + 2][3];                /* 0x004f8df0 */
static float s_g2[B + B + 2][2];                /* 0x004fa610 */
static float s_g1[B + B + 2];                   /* 0x004fb620 the gradients */
static s32   s_cell;                            /* 0x004fbe28 the lattice cell of the last
                                                   noise1 */
static s32   s_start = 1;                       /* 0x00410270 the tables not made yet */

static void Noise_Init(void);

/* 0x003454c0 (252 B) the noise at arg: the gradients of its two lattice
   points blended by an s-curve */
float Noise1(float arg)
{
    float t, rx0, rx1, sx, u, v;
    s32 bx0, bx1;

    if (s_start) {
        s_start = 0;
        Noise_Init();
    }
    t = (float)N + arg;
    FTOI_STORE_S(s_cell, t);
    bx0 = s_cell & BM;
    bx1 = (bx0 + 1) & BM;
    rx0 = t - (float)s_cell;
    rx1 = rx0 - 1.0f;
    v = rx1 * s_g1[s_p[bx1]];
    sx = (3.0f - 2.0f * rx0) * (rx0 * rx0);
    u = rx0 * s_g1[s_p[bx0]];
    return u + sx * (v - u);
}

/* 0x003455c0 (52 B) */
void Noise_Normalize2(float v[2])
{
    float s = SQRTF_INTR(v[0] * v[0] + v[1] * v[1]);

    v[0] = v[0] / s;
    v[1] = v[1] / s;
}

/* 0x00345600 (76 B) */
void Noise_Normalize3(float v[3])
{
    float s = SQRTF_INTR((v[0] * v[0] + v[1] * v[1]) + v[2] * v[2]);

    v[0] = v[0] / s;
    v[1] = v[1] / s;
    v[2] = v[2] / s;
}

/* 0x00345650 (660 B) random gradients -1 .. 1 (the 2-D and 3-D ones at
   length 1), the permutation shuffled, each table repeated past B */
static void Noise_Init(void)
{
    s32 i, j, k;

    for (i = 0; i < B; i++) {
        s_p[i] = i;
        s_g1[i] = (float)((rand() % (B + B)) - B) / (float)B;
        for (j = 0; j < 2; j++)
            s_g2[i][j] = (float)((rand() % (B + B)) - B) / (float)B;
        Noise_Normalize2(s_g2[i]);
        for (j = 0; j < 3; j++)
            s_g3[i][j] = (float)((rand() % (B + B)) - B) / (float)B;
        Noise_Normalize3(s_g3[i]);
    }
    while (--i) {
        k = s_p[i];
        s_p[i] = s_p[j = rand() % B];
        s_p[j] = k;
    }
    for (i = 0; i < B + 2; i++) {
        s_p[B + i] = s_p[i];
        s_g1[B + i] = s_g1[i];
        for (j = 0; j < 2; j++)
            s_g2[B + i][j] = s_g2[i][j];
        for (j = 0; j < 3; j++)
            s_g3[B + i][j] = s_g3[i][j];
    }
}

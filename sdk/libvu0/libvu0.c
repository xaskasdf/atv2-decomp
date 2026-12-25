// cc: 2.9-991111-01+2.96 -O2 -G0
/* libvu0: vectors and matrices with VU0 in macro mode. A matrix is an array of 4 columns.

   The compiler does not know the registers of VU0: each of its instructions is an operation of vu0.h, which gets the numbers of
   its registers by name. 128-bit moves and shuffles are operations of mmi.h. Most functions are so assembly in the form of
   C, instruction by instruction: the original is written by hand, and the variables are bound to its registers. With SDK_PORTABLE each function has a version in plain C.
   VU0 has no infinities and rounds toward zero, so the last bits of the portable results can differ. */

typedef float Vec[4];
typedef float Mat[4][4];

extern const float s_sinTable[4]; /* 0x00410840 the terms of the series of the sine: x^9, x^7, x^5, x^3 */

#ifndef SDK_PORTABLE
#include "../include/mmi.h"
#include "../include/vu0.h"

#define REG(n)      __asm__ ("$" #n)            /* a variable lives in register n */
#define QUAD_AT(a)  (*(volatile Quad *)(a))     /* volatile: in the order in which they are written */

/* the registers of VU0 by their use */
#define C0 4                 /* the columns of a matrix */
#define C1 5
#define C2 6
#define C3 7
#define A  4                 /* the operands of a function on vectors */
#define B  5
#define ZERO 0               /* (0, 0, 0, 1) */
/* One register has several names, one for each use. */
/* the operands of a function on vectors, and its result */
#define RESULT    6
/* a point, and times the matrix; on the screen */
#define POINT     8
#define MOVED     9
#define SCREEN    10
/* sceVu0InversMatrix: the translation, its opposite, the rotation */
#define MOVE      5
#define BACK      4
#define ONLY_W    9
#define R0        6
#define R1        7
#define R2        8
/* a * WEIGHT + b * REST */
#define WEIGHT    6
#define ONE       7
#define REST      8
#define SUM       9
/* the rows of the identity, by the place of the 1 */
#define UNIT_X    7
#define UNIT_Y    6
#define UNIT_Z    5
#define UNIT_W    4
/* sceVu0ClampVector */
#define LOW       4
#define HIGH      5
/* sine and cosine */
#define TERMS     5
#define X         6
#define SINE_COS  4
#define TERM      8
#define ROOT      7
#define ZEROS     5
/* turns: the matrix of the turn, a row of m, the result; rows left */
#define TURN0     6
#define TURN1     7
#define TURN2     8
#define TURN3     9
#define ROW       4
#define TURNED    5
/* clipping: the status flags, the edges of the screen, the points, results of which only the flags count */
#define ORIGIN    4
#define LIMITS    6
#define LIMITS3   7
#define CORNER    7
#define CORNER_A  6
#define CORNER_B  8
#define CORNER_C  9
#define DISCARD   5
#define BOUND_LO  9
#define BOUND_HI  10
#define EDGE_LO   11
#define EDGE_HI   12

#define LOAD_MATRIX(m)      lqc2(C0, (m)[0]); lqc2(C1, (m)[1]); lqc2(C2, (m)[2]); lqc2(C3, (m)[3])
/* out = (C0 C1 C2 C3) * v */
#define TRANSFORM(out, v) \
    vmulax(xyzw, C0, v); vmadday(xyzw, C1, v); vmaddaz(xyzw, C2, v); vmaddw(xyzw, out, C3, v)
#else
#define FLOAT_MAX 3.40282347e+38f

static float Inverse(float d) { return d != 0.0f ? 1.0f / d : FLOAT_MAX; }

static float SquareRoot(float v)
{
    float r = v > 1.0f ? v : 1.0f;
    int i;
    if (v <= 0.0f) return 0.0f;
    for (i = 0; i < 100; i++) {   /* Newton, from above */
        float next = 0.5f * (r + v / r);
        if (next >= r) break;
        r = next;
    }
    return r;
}

static int ToInt(float v)
{
    if (v >= 2147483648.0f) return 0x7fffffff;
    if (v <= -2147483648.0f) return -0x7fffffff - 1;
    return (int)v;
}

static void Transform(float *out, float (*m)[4], const float *v)
{
    float x = v[0], y = v[1], z = v[2], w = v[3];
    int i;
    for (i = 0; i < 4; i++) out[i] = m[0][i] * x + m[1][i] * y + m[2][i] * z + m[3][i] * w;
}

/* the flags of VU0 after a subtraction, as they stay in its status register: 0x40 zero, 0x80 negative */
static int Flags(float difference) { return difference == 0.0f ? 0x40 : difference < 0.0f ? 0x80 : 0; }

static int ClipPoint(const float *v)
{
    return Flags(v[0]) | Flags(v[1]) | Flags(v[3]) | Flags(4096.0f - v[0]) | Flags(4096.0f - v[1]);
}

/* the sine is taken from the cosine, as in the original: near 0 and pi only its first 3 or 4 decimals are good */
static void SinCos(float angle, float *sine, float *cosine)
{
    float x = 1.57079637f - (angle < 0.0f ? -angle : angle), x2 = x * x, x3 = x2 * x, x5 = x3 * x2, x7 = x5 * x2;
    float c = x + s_sinTable[3] * x3 + s_sinTable[2] * x5 + s_sinTable[1] * x7 + s_sinTable[0] * x7 * x2;
    float s = SquareRoot(1.0f - c * c);
    *cosine = c;
    *sine = angle < 0.0f ? -s : s;
}
#endif

extern void sceVu0ApplyMatrix(float *out, float (*m)[4], const float *v);
extern void sceVu0MulMatrix(float (*out)[4], float (*a)[4], float (*b)[4]);
extern void sceVu0OuterProduct(float *out, const float *a, const float *b);
extern float sceVu0InnerProduct(const float *a, const float *b);
extern void sceVu0Normalize(float *out, const float *v);
extern void sceVu0TransposeMatrix(float (*out)[4], float (*m)[4]);
extern void sceVu0InversMatrix(float (*out)[4], float (*m)[4]);
extern void sceVu0DivVector(float *out, const float *v, float d);
extern void sceVu0DivVectorXYZ(float *out, const float *v, float d);
extern void sceVu0InterVector(float *out, const float *a, const float *b, float t);
extern void sceVu0AddVector(float *out, const float *a, const float *b);
extern void sceVu0SubVector(float *out, const float *a, const float *b);
extern void sceVu0MulVector(float *out, const float *a, const float *b);
extern void sceVu0ScaleVector(float *out, const float *v, float s);
extern void sceVu0TransMatrix(float (*out)[4], float (*m)[4], const float *v);
extern void sceVu0CopyVector(float *out, const float *v);
extern void sceVu0CopyMatrix(float (*out)[4], float (*m)[4]);
extern void sceVu0FTOI4Vector(int *out, const float *v);
extern void sceVu0FTOI0Vector(int *out, const float *v);
extern void sceVu0ITOF4Vector(float *out, const int *v);
extern void sceVu0ITOF0Vector(float *out, const int *v);
extern void sceVu0UnitMatrix(float (*m)[4]);
extern void sceVu0RotMatrixZ(float (*out)[4], float (*m)[4], float angle);
extern void sceVu0RotMatrixX(float (*out)[4], float (*m)[4], float angle);
extern void sceVu0RotMatrixY(float (*out)[4], float (*m)[4], float angle);
extern void sceVu0RotMatrix(float (*out)[4], float (*m)[4], const float *angles);
extern void sceVu0ClampVector(float *out, const float *v, float lo, float hi);
extern void sceVu0CameraMatrix(float (*out)[4], const float *pos, const float *dir, const float *up);
extern void sceVu0NormalLightMatrix(float (*out)[4], const float *l0, const float *l1, const float *l2);
extern void sceVu0LightColorMatrix(float (*out)[4], const float *c0, const float *c1, const float *c2, const float *ambient);
extern void sceVu0ViewScreenMatrix(float (*out)[4], float scale, float ax, float ay, float cx, float cy, float zmin, float zmax, float nearz, float farz);
extern void sceVu0DropShadowMatrix(float (*out)[4], const float *light, float a, float b, float c, int mode);
extern void sceVu0RotTransPersN(int (*out)[4], float (*m)[4], float (*v)[4], int n, int zInteger);
extern void sceVu0RotTransPers(int *out, float (*m)[4], const float *v, int zInteger);
extern void sceVu0CopyVectorXYZ(float *out, const float *v);
extern void sceVu0InterVectorXYZ(float *out, const float *a, const float *b, float t);
extern void sceVu0ScaleVectorXYZ(float *out, const float *v, float s);
extern int sceVu0ClipScreen(const float *v);
extern int sceVu0ClipScreen3(const float *a, const float *b, const float *c);
extern int sceVu0ClipAll(const float *lo, const float *hi, float (*m)[4], float (*v)[4], int n);

/* 0x00350f18 (48 B) instruction by instruction: out = m * v */
void sceVu0ApplyMatrix(float *out, float (*m)[4], const float *v)
{
#ifndef SDK_PORTABLE
    LOAD_MATRIX(m);
    lqc2(POINT, v);
    TRANSFORM(MOVED, POINT);
    sqc2(MOVED, out);
#else
    Transform(out, m, v);
#endif
}

/* 0x00350f48 (72 B) instruction by instruction: out = a * b; out may be a or b */
void sceVu0MulMatrix(float (*out)[4], float (*a)[4], float (*b)[4])
{
#ifndef SDK_PORTABLE
    register int left REG(7), zero REG(0);

    LOAD_MATRIX(a);
    left = 4;
next:
    lqc2(POINT, *b);
    TRANSFORM(MOVED, POINT);
    sqc2(MOVED, *out);
    addi(left, left, -1);
    addi(b, b, 16);
    addi(out, out, 16);
    if (zero != left) goto next;
#else
    Mat left;
    int i;
    sceVu0CopyMatrix(left, a);
    for (i = 0; i < 4; i++) Transform(out[i], left, b[i]);
#endif
}

/* 0x00350f90 (32 B) instruction by instruction: cross product, w = 0 */
void sceVu0OuterProduct(float *out, const float *a, const float *b)
{
#ifndef SDK_PORTABLE
    lqc2(A, a);
    lqc2(B, b);
    vopmula(A, B);
    vopmsub(RESULT, B, A);
    vsub(w, RESULT, RESULT, RESULT);
    sqc2(RESULT, out);
#else
    float x = a[1] * b[2] - b[1] * a[2];
    float y = a[2] * b[0] - b[2] * a[0];
    float z = a[0] * b[1] - b[0] * a[1];
    out[0] = x;
    out[1] = y;
    out[2] = z;
    out[3] = 0.0f;
#endif
}

/* 0x00350fb0 (40 B) instruction by instruction: dot product of x, y, z */
float sceVu0InnerProduct(const float *a, const float *b)
{
#ifndef SDK_PORTABLE
    int bits;
    register float dot __asm__ ("$f0");

    lqc2(A, a);
    lqc2(B, b);
    vmul(xyz, B, A, B);
    vaddy(x, B, B, B);
    vaddz(x, B, B, B);
    qmfc2(bits, B);
    mtc1(bits, dot);
    return dot;
#else
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
#endif
}

/* 0x00350fd8 (64 B) instruction by instruction: length 1, w = 0 */
void sceVu0Normalize(float *out, const float *v)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    vmul(xyz, B, A, A);              /* B.x = the length squared */
    vaddy(x, B, B, B);
    vaddz(x, B, B, B);
    vsqrtx(B);                          /* Q = the length */
    vwaitq();
    vaddq(x, B, ZERO);
    vnop();
    vnop();
    vdivwx(ZERO, B);              /* 1 / length */
    vsub(xyzw, RESULT, ZERO, ZERO);
    vwaitq();
    vmulq(xyz, RESULT, A);
    sqc2(RESULT, out);
#else
    float f = Inverse(SquareRoot(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
    out[0] = v[0] * f;
    out[1] = v[1] * f;
    out[2] = v[2] * f;
    out[3] = 0.0f;
#endif
}

/* 0x00351018 (72 B) instruction by instruction: rows become columns; out may be m */
void sceVu0TransposeMatrix(float (*out)[4], float (*m)[4])
{
#ifndef SDK_PORTABLE
    register Quad row0 REG(8), row1 REG(9), row2 REG(10), row3 REG(11), xy01 REG(12), zw01 REG(13), xy23 REG(14), zw23 REG(15);

    row0 = QUAD_AT(m[0]);
    row1 = QUAD_AT(m[1]);
    row2 = QUAD_AT(m[2]);
    row3 = QUAD_AT(m[3]);
    pextlw(xy01, row1, row0);       /* x0 x1 y0 y1 */
    pextuw(zw01, row1, row0);       /* z0 z1 w0 w1 */
    pextlw(xy23, row3, row2);       /* x2 x3 y2 y3 */
    pextuw(zw23, row3, row2);       /* z2 z3 w2 w3 */
    pcpyld(row0, xy23, xy01);
    pcpyud(row1, xy01, xy23);
    pcpyld(row2, zw23, zw01);
    pcpyud(row3, zw01, zw23);
    QUAD_AT(out[0]) = row0;
    QUAD_AT(out[1]) = row1;
    QUAD_AT(out[2]) = row2;
    QUAD_AT(out[3]) = row3;
#else
    Mat t;
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++) t[i][j] = m[j][i];
    sceVu0CopyMatrix(out, t);
#endif
}

/* 0x00351060 (112 B) instruction by instruction: inverse of a rotation R with a translation t: the transpose of R, and -(R^T * t) */
void sceVu0InversMatrix(float (*out)[4], float (*m)[4])
{
#ifndef SDK_PORTABLE
    register Quad row0 REG(8), row1 REG(9), row2 REG(10), row3 REG(11), xy01 REG(12), zw01 REG(13), xy23 REG(14), zw23 REG(15);

    row0 = QUAD_AT(m[0]);
    row1 = QUAD_AT(m[1]);
    row2 = QUAD_AT(m[2]);
    lqc2(BACK, m[3]);
    vmove(xyzw, MOVE, BACK);            /* MOVE = t */
    vsub(xyz, BACK, BACK, BACK);
    vmove(xyzw, ONLY_W, BACK);          /* (0, 0, 0, w) */
    qmfc2(row3, BACK);                 /* the last row of the transpose */
    pextlw(xy01, row1, row0);       /* x0 x1 y0 y1 */
    pextuw(zw01, row1, row0);       /* z0 z1 w0 w1 */
    pextlw(xy23, row3, row2);       /* x2 x3 y2 y3 */
    pextuw(zw23, row3, row2);       /* z2 z3 w2 w3 */
    pcpyld(row0, xy23, xy01);
    pcpyud(row1, xy01, xy23);
    pcpyld(row2, zw23, zw01);
    qmtc2(row0, R0);
    qmtc2(row1, R1);
    qmtc2(row2, R2);
    vmulax(xyz, R0, MOVE);
    vmadday(xyz, R1, MOVE);
    vmaddz(xyz, BACK, R2, MOVE);
    vsub(xyz, BACK, ONLY_W, BACK);
    QUAD_AT(out[0]) = row0;
    QUAD_AT(out[1]) = row1;
    QUAD_AT(out[2]) = row2;
    sqc2(BACK, out[3]);
#else
    Mat t;
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) t[i][j] = m[j][i];
        t[i][3] = 0.0f;
    }
    for (j = 0; j < 3; j++) t[3][j] = 0.0f - (t[0][j] * m[3][0] + t[1][j] * m[3][1] + t[2][j] * m[3][2]);
    t[3][3] = m[3][3];
    sceVu0CopyMatrix(out, t);
#endif
}

/* 0x003510d0 (32 B) instruction by instruction: out = v / d */
void sceVu0DivVector(float *out, const float *v, float d)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    load_x(B, d);
    vdivwx(ZERO, B);
    vwaitq();
    vmulq(xyzw, A, A);
    sqc2(A, out);
#else
    float f = Inverse(d);
    out[0] = v[0] * f;
    out[1] = v[1] * f;
    out[2] = v[2] * f;
    out[3] = v[3] * f;
#endif
}

/* 0x003510f0 (32 B) instruction by instruction: out = v / d, w kept */
void sceVu0DivVectorXYZ(float *out, const float *v, float d)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    load_x(B, d);
    vdivwx(ZERO, B);
    vwaitq();
    vmulq(xyz, A, A);
    sqc2(A, out);
#else
    float f = Inverse(d);
    out[0] = v[0] * f;
    out[1] = v[1] * f;
    out[2] = v[2] * f;
    out[3] = v[3];
#endif
}

/* 0x00351110 (40 B) instruction by instruction: out = a * t + b * (1 - t) */
void sceVu0InterVector(float *out, const float *a, const float *b, float t)
{
#ifndef SDK_PORTABLE
    lqc2(A, a);
    lqc2(B, b);
    load_x(WEIGHT, t);
    vaddw(x, ONE, ZERO, ZERO);   /* 1 */
    vsub(x, REST, ONE, WEIGHT);
    vmulax(xyzw, A, WEIGHT);
    vmaddx(xyzw, SUM, B, REST);
    sqc2(SUM, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = a[i] * t + b[i] * (1.0f - t);
#endif
}

/* 0x00351138 (24 B) instruction by instruction: out = a + b, by component */
void sceVu0AddVector(float *out, const float *a, const float *b)
{
#ifndef SDK_PORTABLE
    lqc2(A, a);
    lqc2(B, b);
    vadd(xyzw, RESULT, A, B);
    sqc2(RESULT, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = a[i] + b[i];
#endif
}

/* 0x00351150 (24 B) instruction by instruction: out = a - b, by component */
void sceVu0SubVector(float *out, const float *a, const float *b)
{
#ifndef SDK_PORTABLE
    lqc2(A, a);
    lqc2(B, b);
    vsub(xyzw, RESULT, A, B);
    sqc2(RESULT, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = a[i] - b[i];
#endif
}

/* 0x00351168 (24 B) instruction by instruction: out = a * b, by component */
void sceVu0MulVector(float *out, const float *a, const float *b)
{
#ifndef SDK_PORTABLE
    lqc2(A, a);
    lqc2(B, b);
    vmul(xyzw, RESULT, A, B);
    sqc2(RESULT, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = a[i] * b[i];
#endif
}

/* 0x00351180 (24 B) instruction by instruction: out = v * s */
void sceVu0ScaleVector(float *out, const float *v, float s)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    load_x(B, s);
    vmulx(xyzw, RESULT, A, B);
    sqc2(RESULT, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = v[i] * s;
#endif
}

/* 0x00351198 (48 B) instruction by instruction: m moved by v */
void sceVu0TransMatrix(float (*out)[4], float (*m)[4], const float *v)
{
#ifndef SDK_PORTABLE
    register Quad column0 REG(7), column1 REG(8), column2 REG(9);

    lqc2(A, v);
    lqc2(B, m[3]);
    column0 = QUAD_AT(m[0]);
    column1 = QUAD_AT(m[1]);
    column2 = QUAD_AT(m[2]);
    vadd(xyz, B, B, A);
    QUAD_AT(out[0]) = column0;
    QUAD_AT(out[1]) = column1;
    QUAD_AT(out[2]) = column2;
    sqc2(B, out[3]);
#else
    float x = m[3][0] + v[0], y = m[3][1] + v[1], z = m[3][2] + v[2];
    sceVu0CopyMatrix(out, m);
    out[3][0] = x;
    out[3][1] = y;
    out[3][2] = z;
#endif
}

/* 0x003511c8 (16 B) instruction by instruction: out = v */
void sceVu0CopyVector(float *out, const float *v)
{
#ifndef SDK_PORTABLE
    register Quad copy REG(6) = QUAD_AT(v);
    QUAD_AT(out) = copy;
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = v[i];
#endif
}

/* 0x003511d8 (40 B) instruction by instruction: out = m */
void sceVu0CopyMatrix(float (*out)[4], float (*m)[4])
{
#ifndef SDK_PORTABLE
    register Quad column0 REG(6) = QUAD_AT(m[0]);
    register Quad column1 REG(7) = QUAD_AT(m[1]);
    register Quad column2 REG(8) = QUAD_AT(m[2]);
    register Quad column3 REG(9) = QUAD_AT(m[3]);
    QUAD_AT(out[0]) = column0;
    QUAD_AT(out[1]) = column1;
    QUAD_AT(out[2]) = column2;
    QUAD_AT(out[3]) = column3;
#else
    int i;
    for (i = 0; i < 4; i++) sceVu0CopyVector(out[i], m[i]);
#endif
}

/* 0x00351200 (16 B) instruction by instruction: to fixed point, 4 bits of fraction */
void sceVu0FTOI4Vector(int *out, const float *v)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    vftoi4(xyzw, B, A);
    sqc2(B, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = ToInt(v[i] * 16.0f);
#endif
}

/* 0x00351210 (16 B) instruction by instruction: to integer */
void sceVu0FTOI0Vector(int *out, const float *v)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    vftoi0(xyzw, B, A);
    sqc2(B, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = ToInt(v[i]);
#endif
}

/* 0x00351220 (16 B) instruction by instruction: from fixed point, 4 bits of fraction */
void sceVu0ITOF4Vector(float *out, const int *v)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    vitof4(xyzw, B, A);
    sqc2(B, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = (float)v[i] * 0.0625f;
#endif
}

/* 0x00351230 (16 B) instruction by instruction: from integer */
void sceVu0ITOF0Vector(float *out, const int *v)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    vitof0(xyzw, B, A);
    sqc2(B, out);
#else
    int i;
    for (i = 0; i < 4; i++) out[i] = (float)v[i];
#endif
}

/* 0x00351240 (40 B) instruction by instruction: identity */
void sceVu0UnitMatrix(float (*m)[4])
{
#ifndef SDK_PORTABLE
    vsub(xyzw, UNIT_W, ZERO, ZERO);
    vadd(w, UNIT_W, UNIT_W, ZERO);   /* (0, 0, 0, 1), then the 1 moves toward x */
    vmr32(xyzw, UNIT_Z, UNIT_W);
    vmr32(xyzw, UNIT_Y, UNIT_Z);
    vmr32(xyzw, UNIT_X, UNIT_Y);
    sqc2(UNIT_W, m[3]);
    sqc2(UNIT_Z, m[2]);
    sqc2(UNIT_Y, m[1]);
    sqc2(UNIT_X, m[0]);
#else
    int i, j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++) m[i][j] = i == j ? 1.0f : 0.0f;
#endif
}

#ifndef SDK_PORTABLE
/* 0x00351268 (120 B) instruction by instruction: called only by the three functions below, with x = pi/2 - |angle| in X.x and NEGATIVE = 1 for a
   negative angle. Gives SINE_COS = (sine, cosine) and ZEROS = 0; the portable version is SinCos above. */
void _sceVu0ecossin(void)
{
    register const float *table REG(8);
    register int negative REG(7);

    table = s_sinTable;
    lqc2(TERMS, table);
    vmr32(w, X, X);                     /* w = x */
    vaddx(x, SINE_COS, ZERO, X);        /* the sum, from the first term, x */
    vmul(x, X, X, X);                   /* x^2 */
    vmulx(yzw, SINE_COS, SINE_COS, ZERO);
    vmulw(xyzw, TERM, TERMS, X);        /* the table times x, */
    vsub(xyzw, ZEROS, ZERO, ZERO);
    vmulx(xyzw, TERM, TERM, X);         /* x^3, */
    vmulx(xyz, TERM, TERM, X);          /* x^5, */
    vaddw(x, SINE_COS, SINE_COS, TERM);
    vmulx(xy, TERM, TERM, X);           /* x^7, */
    vaddz(x, SINE_COS, SINE_COS, TERM);
    vmulx(x, TERM, TERM, X);            /* x^9 */
    vaddy(x, SINE_COS, SINE_COS, TERM);
    vaddx(x, SINE_COS, SINE_COS, TERM);
    vaddx(xy, SINE_COS, ZEROS, SINE_COS);   /* y = the cosine */
    vmul(x, ROOT, SINE_COS, SINE_COS);
    vsubx(w, ROOT, ZERO, ROOT);
    vsqrtw(ROOT);                       /* the sine without its sign */
    vwaitq();
    vaddq(x, ROOT, ZERO);
    if (!negative) vaddx(x, SINE_COS, ZEROS, ROOT);
    else vsubx(x, SINE_COS, ZEROS, ROOT);
    keepOrder();
}

/* The sine and the cosine of an angle into SINE_COS. The functions below save no registers for a call: `back` keeps their own
   return address. */
static __inline__ void SetSinCos(float angle)
{
    register int negative REG(7);
    register long back REG(6);

    quarterMinusAbs(angle, negative);
    load_x(X, angle);
    CALL_KEEPING_RA(_sceVu0ecossin, back, negative);
}

/* out = (TURN0 TURN1 TURN2 TURN3) * m */
static __inline__ void Turn(float (*out)[4], float (*m)[4])
{
    register int left REG(7), zero REG(0);

    left = 4;
next:
    lqc2(ROW, *m);
    vmulax(xyzw, TURN0, ROW);
    vmadday(xyzw, TURN1, ROW);
    vmaddaz(xyzw, TURN2, ROW);
    vmaddw(xyzw, TURNED, TURN3, ROW);
    sqc2(TURNED, *out);
    addi(left, left, -1);
    addi(m, m, 16);
    addi(out, out, 16);
    if (zero != left) goto next;
}
#endif

/* 0x003512e0 (168 B) instruction by instruction: m turned about z */
void sceVu0RotMatrixZ(float (*out)[4], float (*m)[4], float angle)
{
#ifndef SDK_PORTABLE
    SetSinCos(angle);
    vmove(xyzw, TURN0, ZEROS);
    vmove(xyzw, TURN1, ZEROS);
    vmove(xyzw, TURN3, ZERO);           /* (0, 0, 0, 1) */
    vsub(xyz, TURN3, TURN3, TURN3);
    vmr32(xyzw, TURN2, TURN3);          /* (0, 0, 1, 0) */
    vsub(zw, SINE_COS, SINE_COS, SINE_COS);
    vaddx(y, TURN0, ZEROS, SINE_COS); /* (cos, sin, 0, 0) */
    vaddy(x, TURN0, ZEROS, SINE_COS);
    vsubx(x, TURN1, ZEROS, SINE_COS); /* (-sin, cos, 0, 0) */
    vaddy(y, TURN1, ZEROS, SINE_COS);
    Turn(out, m);
#else
    Mat turn;
    float s, c;
    SinCos(angle, &s, &c);
    sceVu0UnitMatrix(turn);
    turn[0][0] = c;
    turn[0][1] = s;
    turn[1][0] = -s;
    turn[1][1] = c;
    sceVu0MulMatrix(out, turn, m);
#endif
}

/* 0x00351388 (168 B) instruction by instruction: m turned about x */
void sceVu0RotMatrixX(float (*out)[4], float (*m)[4], float angle)
{
#ifndef SDK_PORTABLE
    SetSinCos(angle);
    vmove(xyzw, TURN0, ZEROS);
    vmove(xyzw, TURN1, ZEROS);
    vmove(xyzw, TURN2, ZEROS);
    vmove(xyzw, TURN3, ZEROS);
    vaddw(x, TURN0, ZEROS, ZERO); /* (1, 0, 0, 0) */
    vaddw(w, TURN3, ZEROS, ZERO); /* (0, 0, 0, 1) */
    vsub(zw, SINE_COS, SINE_COS, SINE_COS);
    vaddx(z, TURN1, ZEROS, SINE_COS); /* (0, cos, sin, 0) */
    vaddy(y, TURN1, ZEROS, SINE_COS);
    vsubx(y, TURN2, ZEROS, SINE_COS); /* (0, -sin, cos, 0) */
    vaddy(z, TURN2, ZEROS, SINE_COS);
    Turn(out, m);
#else
    Mat turn;
    float s, c;
    SinCos(angle, &s, &c);
    sceVu0UnitMatrix(turn);
    turn[1][1] = c;
    turn[1][2] = s;
    turn[2][1] = -s;
    turn[2][2] = c;
    sceVu0MulMatrix(out, turn, m);
#endif
}

/* 0x00351430 (168 B) instruction by instruction: m turned about y */
void sceVu0RotMatrixY(float (*out)[4], float (*m)[4], float angle)
{
#ifndef SDK_PORTABLE
    SetSinCos(angle);
    vmove(xyzw, TURN0, ZEROS);
    vmove(xyzw, TURN1, ZEROS);
    vmove(xyzw, TURN2, ZEROS);
    vmove(xyzw, TURN3, ZEROS);
    vaddw(y, TURN1, ZEROS, ZERO); /* (0, 1, 0, 0) */
    vaddw(w, TURN3, ZEROS, ZERO); /* (0, 0, 0, 1) */
    vsub(zw, SINE_COS, SINE_COS, SINE_COS);
    vsubx(z, TURN0, ZEROS, SINE_COS); /* (cos, 0, -sin, 0) */
    vaddy(x, TURN0, ZEROS, SINE_COS);
    vaddx(x, TURN2, ZEROS, SINE_COS); /* (sin, 0, cos, 0) */
    vaddy(z, TURN2, ZEROS, SINE_COS);
    Turn(out, m);
#else
    Mat turn;
    float s, c;
    SinCos(angle, &s, &c);
    sceVu0UnitMatrix(turn);
    turn[2][2] = c;
    turn[2][0] = s;
    turn[0][2] = -s;
    turn[0][0] = c;
    sceVu0MulMatrix(out, turn, m);
#endif
}

/* 0x003514d8 (80 B) angles about x, y, z, applied in the order z, y, x */
void sceVu0RotMatrix(float (*out)[4], float (*m)[4], const float *angles)
{
    sceVu0RotMatrixZ(out, m, angles[2]);
    sceVu0RotMatrixY(out, out, angles[1]);
    sceVu0RotMatrixX(out, out, angles[0]);
}

/* 0x00351528 (40 B) instruction by instruction: lo <= component <= hi */
void sceVu0ClampVector(float *out, const float *v, float lo, float hi)
{
#ifndef SDK_PORTABLE
    register int low REG(8), high REG(9);

    mfc1(low, lo);
    mfc1(high, hi);
    lqc2(RESULT, v);
    qmtc2(low, LOW);
    qmtc2(high, HIGH);
    vmaxx(xyzw, RESULT, RESULT, LOW);
    vminix(xyzw, RESULT, RESULT, HIGH);
    sqc2(RESULT, out);
#else
    int i;
    for (i = 0; i < 4; i++) {
        float c = v[i] > lo ? v[i] : lo;
        out[i] = c < hi ? c : hi;
    }
#endif
}

/* 0x00351550 (176 B) world to camera */
void sceVu0CameraMatrix(float (*out)[4], const float *pos, const float *dir, const float *up)
{
    Mat m;
    Vec side;
    sceVu0UnitMatrix(m);
    sceVu0OuterProduct(side, up, dir);
    sceVu0Normalize(m[0], side);
    sceVu0Normalize(m[2], dir);
    sceVu0OuterProduct(m[1], m[2], m[0]);
    sceVu0TransMatrix(m, m, pos);
    sceVu0InversMatrix(out, m);
}

/* 0x00351600 (192 B) from the directions of three lights */
void sceVu0NormalLightMatrix(float (*out)[4], const float *l0, const float *l1, const float *l2)
{
    Vec v;
    sceVu0ScaleVector(v, l0, -1.0f);
    sceVu0Normalize(out[0], v);
    sceVu0ScaleVector(v, l1, -1.0f);
    sceVu0Normalize(out[1], v);
    sceVu0ScaleVector(v, l2, -1.0f);
    sceVu0Normalize(out[2], v);
    out[3][0] = out[3][1] = out[3][2] = 0.0f;
    out[3][3] = 1.0f;
    sceVu0TransposeMatrix(out, out);
}

/* 0x003516c0 (104 B) from the colors of three lights and the ambient one */
void sceVu0LightColorMatrix(float (*out)[4], const float *c0, const float *c1, const float *c2, const float *ambient)
{
    sceVu0CopyVector(out[0], c0);
    sceVu0CopyVector(out[1], c1);
    sceVu0CopyVector(out[2], c2);
    sceVu0CopyVector(out[3], ambient);
}

/* 0x00351728 (264 B) camera to screen: scale of the picture, aspect, centre, z at the near and the far plane */
void sceVu0ViewScreenMatrix(float (*out)[4], float scale, float ax, float ay, float cx, float cy,
                            float zmin, float zmax, float nearz, float farz)
{
    Mat m;
    float cz = (-zmax * nearz + zmin * farz) / (-nearz + farz);
    float az = farz * nearz * (-zmin + zmax) / (-nearz + farz);
    sceVu0UnitMatrix(out);
    out[0][0] = scale;
    out[1][1] = scale;
    out[2][2] = 0.0f;
    out[3][3] = 0.0f;
    out[3][2] = 1.0f;
    out[2][3] = 1.0f;
    sceVu0UnitMatrix(m);
    m[0][0] = ax;
    m[1][1] = ay;
    m[2][2] = az;
    m[3][0] = cx;
    m[3][1] = cy;
    m[3][2] = cz;
    sceVu0MulMatrix(out, m, out);
}

/* 0x00351830 (400 B) onto the plane a x + b y + c z = 1; mode 0: from a direction, else from a point */
void sceVu0DropShadowMatrix(float (*out)[4], const float *light, float a, float b, float c, int mode)
{
    if (mode) {
        float x = light[0], y = light[1], z = light[2];
        float d = 1.0f - (a * x + b * y + c * z);
        out[0][0] = a * x + d;
        out[1][0] = b * x;
        out[2][0] = c * x;
        out[3][0] = -x;
        out[0][1] = a * y;
        out[1][1] = b * y + d;
        out[2][1] = c * y;
        out[3][1] = -y;
        out[0][2] = a * z;
        out[1][2] = b * z;
        out[2][2] = c * z + d;
        out[3][2] = -z;
        out[0][3] = a;
        out[1][3] = b;
        out[2][3] = c;
        out[3][3] = d - 1.0f;
    } else {
        float x = light[0], y = light[1], z = light[2];
        float dot = a * x + b * y + c * z;
        float d = -1.0f / dot;
        out[0][0] = d * (a * x - dot);
        out[1][0] = d * (b * x);
        out[2][0] = d * (c * x);
        out[3][0] = d * -x;
        out[0][1] = d * (a * y);
        out[1][1] = d * (b * y - dot);
        out[2][1] = d * (c * y);
        out[3][1] = d * -y;
        out[0][2] = d * (a * z);
        out[1][2] = d * (b * z);
        out[2][2] = d * (c * z - dot);
        out[3][2] = d * -z;
        out[0][3] = 0.0f;
        out[1][3] = 0.0f;
        out[2][3] = 0.0f;
        out[3][3] = d * -dot;
    }
}

/* 0x003519c0 (88 B) instruction by instruction: n vertices to the screen, in 12.4; zInteger: z and w without fraction */
void sceVu0RotTransPersN(int (*out)[4], float (*m)[4], float (*v)[4], int n, int zInteger)
{
#ifndef SDK_PORTABLE
    register int zero REG(0);

    LOAD_MATRIX(m);
next:
    lqc2(POINT, *v);
    TRANSFORM(MOVED, POINT);
    vdivww(ZERO, MOVED);
    vwaitq();
    vmulq(xyz, MOVED, MOVED);
    vftoi4(xyzw, SCREEN, MOVED);
    if (zInteger) vftoi0(zw, SCREEN, MOVED);
    sqc2(SCREEN, *out);
    addi(n, n, -1);
    addi(v, v, 16);
    addi(out, out, 16);
    if (zero != n) goto next;
#else
    do {
        sceVu0RotTransPers(*out++, m, *v++, zInteger);
    } while (--n);
#endif
}

/* 0x00351a18 (72 B) instruction by instruction: one vertex to the screen, as sceVu0RotTransPersN */
void sceVu0RotTransPers(int *out, float (*m)[4], const float *v, int zInteger)
{
#ifndef SDK_PORTABLE
    LOAD_MATRIX(m);
    lqc2(POINT, v);
    TRANSFORM(MOVED, POINT);
    vdivww(ZERO, MOVED);
    vwaitq();
    vmulq(xyz, MOVED, MOVED);
    vftoi4(xyzw, SCREEN, MOVED);
    if (zInteger) vftoi0(zw, SCREEN, MOVED);
    sqc2(SCREEN, out);
#else
    Vec p;
    float f, zScale = zInteger ? 1.0f : 16.0f;
    Transform(p, m, v);
    f = Inverse(p[3]);
    out[0] = ToInt(p[0] * f * 16.0f);
    out[1] = ToInt(p[1] * f * 16.0f);
    out[2] = ToInt(p[2] * f * zScale);
    out[3] = ToInt(p[3] * zScale);
#endif
}

/* 0x00351a60 (32 B) */
void sceVu0CopyVectorXYZ(float *out, const float *v)
{
    out[0] = v[0];
    out[1] = v[1];
    out[2] = v[2];
}

/* 0x00351a80 (48 B) instruction by instruction: as sceVu0InterVector, w from a */
void sceVu0InterVectorXYZ(float *out, const float *a, const float *b, float t)
{
#ifndef SDK_PORTABLE
    lqc2(A, a);
    lqc2(B, b);
    load_x(WEIGHT, t);
    vmove(w, SUM, A);
    vaddw(x, ONE, ZERO, ZERO);   /* 1 */
    vsub(x, REST, ONE, WEIGHT);
    vmulax(xyz, A, WEIGHT);
    vmaddx(xyz, SUM, B, REST);
    sqc2(SUM, out);
#else
    int i;
    for (i = 0; i < 3; i++) out[i] = a[i] * t + b[i] * (1.0f - t);
    out[3] = a[3];
#endif
}

/* 0x00351ab0 (24 B) instruction by instruction: out = v * s, w kept */
void sceVu0ScaleVectorXYZ(float *out, const float *v, float s)
{
#ifndef SDK_PORTABLE
    lqc2(A, v);
    load_x(B, s);
    vmulx(xyz, A, A, B);
    sqc2(A, out);
#else
    int i;
    for (i = 0; i < 3; i++) out[i] = v[i] * s;
    out[3] = v[3];
#endif
}

/* 0x00351ac8 (72 B) instruction by instruction: is a point off the screen? x, y in 0..4096, w > 0: 0, else 0x40 (on the edge) and 0x80 (beyond) */
int sceVu0ClipScreen(const float *v)
{
#ifndef SDK_PORTABLE
    long limits;
    int flags;

    vsub(xyzw, ORIGIN, ZERO, ZERO);
    limits = 0x4580000045800000;                /* 4096.0f twice */
    lqc2(CORNER, v);
    qmtc2(limits, LIMITS);
    clearFlags();
    vsub(xyw, DISCARD, CORNER, ORIGIN);
    vsub(xy, DISCARD, LIMITS, CORNER);
    vnop(); vnop(); vnop(); vnop(); vnop();     /* until the flags are there */
    getFlags(flags);
    return flags & 0xc0;
#else
    return ClipPoint(v);
#endif
}

/* 0x00351b10 (96 B) instruction by instruction: the same for the three points of a triangle together */
int sceVu0ClipScreen3(const float *a, const float *b, const float *c)
{
#ifndef SDK_PORTABLE
    long limits;
    int flags;

    vsub(xyzw, ORIGIN, ZERO, ZERO);
    limits = 0x4580000045800000;                /* 4096.0f twice */
    lqc2(CORNER_A, a);
    lqc2(CORNER_B, b);
    lqc2(CORNER_C, c);
    qmtc2(limits, LIMITS3);
    clearFlags();
    vsub(xyw, DISCARD, CORNER_A, ORIGIN);
    vsub(xy, DISCARD, LIMITS3, CORNER_A);
    vsub(xyw, DISCARD, CORNER_B, ORIGIN);
    vsub(xy, DISCARD, LIMITS3, CORNER_B);
    vsub(xyw, DISCARD, CORNER_C, ORIGIN);
    vsub(xy, DISCARD, LIMITS3, CORNER_C);
    vnop(); vnop(); vnop(); vnop(); vnop();     /* until the flags are there */
    getFlags(flags);
    return flags & 0xc0;
#else
    return ClipPoint(a) | ClipPoint(b) | ClipPoint(c);
#endif
}

/* 0x00351b70 (144 B) instruction by instruction: 1: each of the n points is out of the bounds in x, y (lo * w .. hi * w) or w (lo.w .. hi.w) */
int sceVu0ClipAll(const float *lo, const float *hi, float (*m)[4], float (*v)[4], int n)
{
#ifndef SDK_PORTABLE
    register int inside REG(2), zero REG(0);

    lqc2(POINT, v[0]);
    LOAD_MATRIX(m);
    lqc2(BOUND_LO, lo);
    lqc2(BOUND_HI, hi);
    lqc2(EDGE_LO, lo);
    lqc2(EDGE_HI, hi);
next:
    TRANSFORM(POINT, POINT);
    vmulw(xyz, EDGE_LO, BOUND_LO, POINT);
    vmulw(xyz, EDGE_HI, BOUND_HI, POINT);
    vnop();
    vnop();
    clearFlags();
    vsub(xyw, EDGE_LO, POINT, EDGE_LO);
    vsub(xyw, EDGE_HI, EDGE_HI, POINT);
    vmove(w, EDGE_LO, BOUND_LO);
    vmove(w, EDGE_HI, BOUND_HI);
    vnop();
    addi(v, v, 16);
    lqc2(POINT, *v);
    addi(n, n, -1);
    getFlags(inside);
    inside &= 0xc0;
    if (inside == 0) return inside;
    if (zero != n) goto next;
    addi(inside, 0, 1);
    return inside;
#else
    do {
        Vec p;
        Transform(p, m, *v++);
        if (!(Flags(p[0] - lo[0] * p[3]) | Flags(p[1] - lo[1] * p[3]) | Flags(p[3] - lo[3]) |
              Flags(hi[0] * p[3] - p[0]) | Flags(hi[1] * p[3] - p[1]) | Flags(hi[3] - p[3]))) return 0;
    } while (--n);
    return 1;
#endif
}

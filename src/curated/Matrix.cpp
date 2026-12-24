/* Matrix.cpp - curated reconstruction of the 4x4 matrix TU
 * (0x325770-0x325f0f, no asserts; our name): curated/matrix.h. The
 * profile's ContainerList instance (QuadzillaUIProfile.cpp) ends before
 * it; BoxCollisionObject.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/matrix.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b80a0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b80b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b80c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b80d0 (not used) */

extern float FastTan(float x);                                                  /* 0x001ab210 */
extern void  FastSinCos(float x, float *s, float *c);                           /* 0x001ab4d0 */

#define M(m, i)                 (((const float *)(m))[i])

/* 0x00325770 (88 B) the determinant of the upper 3x3 */
float Mat4_Det3(const Vec4 *m)
{
    return (M(m, 0) * (M(m, 5) * M(m, 10) - M(m, 6) * M(m, 9)) -
            M(m, 4) * (M(m, 1) * M(m, 10) - M(m, 2) * M(m, 9))) +
           M(m, 8) * (M(m, 1) * M(m, 6) - M(m, 2) * M(m, 5));
}

/* 0x003257d0 (748 B) the cofactors (the last row 0, 0, 0, the 3x3
   determinant), transposed when asked (the adjoint; MMI) */
void Mat4_Adjoint(Vec4 *out, const Vec4 *m, s32 transpose)
{
    float t[16];

    t[0] = M(m, 5) * M(m, 10) - M(m, 6) * M(m, 9);
    t[1] = -(M(m, 4) * M(m, 10) - M(m, 6) * M(m, 8));
    t[2] = M(m, 4) * M(m, 9) - M(m, 5) * M(m, 8);
    t[3] = -((M(m, 4) * (M(m, 9) * M(m, 14) - M(m, 10) * M(m, 13)) -
              M(m, 8) * (M(m, 5) * M(m, 14) - M(m, 6) * M(m, 13))) +
             M(m, 12) * (M(m, 5) * M(m, 10) - M(m, 6) * M(m, 9)));
    t[4] = -(M(m, 1) * M(m, 10) - M(m, 2) * M(m, 9));
    t[5] = M(m, 0) * M(m, 10) - M(m, 2) * M(m, 8);
    t[6] = -(M(m, 0) * M(m, 9) - M(m, 1) * M(m, 8));
    t[7] = (M(m, 0) * (M(m, 9) * M(m, 14) - M(m, 10) * M(m, 13)) -
            M(m, 8) * (M(m, 1) * M(m, 14) - M(m, 2) * M(m, 13))) +
           M(m, 12) * (M(m, 1) * M(m, 10) - M(m, 2) * M(m, 9));
    t[8] = M(m, 1) * M(m, 6) - M(m, 2) * M(m, 5);
    t[9] = -(M(m, 0) * M(m, 6) - M(m, 2) * M(m, 4));
    t[10] = M(m, 0) * M(m, 5) - M(m, 1) * M(m, 4);
    t[11] = -((M(m, 0) * (M(m, 5) * M(m, 14) - M(m, 6) * M(m, 13)) -
               M(m, 4) * (M(m, 1) * M(m, 14) - M(m, 2) * M(m, 13))) +
              M(m, 12) * (M(m, 1) * M(m, 6) - M(m, 2) * M(m, 5)));
    t[12] = 0.0f;
    t[13] = 0.0f;
    t[14] = 0.0f;
    t[15] = (M(m, 0) * (M(m, 5) * M(m, 10) - M(m, 6) * M(m, 9)) -
             M(m, 4) * (M(m, 1) * M(m, 10) - M(m, 2) * M(m, 9))) +
            M(m, 8) * (M(m, 1) * M(m, 6) - M(m, 2) * M(m, 5));
    if (transpose)
        VU0_TRANSPOSE(out, t);
    else
        VU0_MATCOPY(out, (Vec4 *)t);
}

/* 0x00325ac0 (196 B) the adjoint over the 3x3 determinant (VU0); 0 when
   that is 0 (dst left as it was) */
int Mat4_Invert(Vec4 *dst, const Vec4 *src)
{
    float det = Mat4_Det3(src);
    float inv;
    s32 i;

    if (0.0f == det)
        return 0;
    inv = 1.0f / det;
    Mat4_Adjoint(dst, src, 1);
#ifdef __MWERKS__
    VU0_MatScale(dst, inv);
#else
    for (i = 0; i < 4; i++) {
        dst[i].x = dst[i].x * inv;
        dst[i].y = dst[i].y * inv;
        dst[i].z = dst[i].z * inv;
        dst[i].w = dst[i].w * inv;
    }
#endif
    return 1;
}

/* 0x00325b90 (128 B) */
void Mat_RotationZ(Vec4 *m, float angle)
{
    float c, s;
    float sv, cv;

    FastSinCos(angle, &s, &c);
    sv = s;
    cv = c;
    VEC4_SET(&m[0], cv, sv, 0.0f, 0.0f);
    VEC4_SET(&m[1], -sv, cv, 0.0f, 0.0f);
    VEC4_SET(&m[2], 0.0f, 0.0f, 1.0f, 0.0f);
    VEC4_SET(&m[3], 0.0f, 0.0f, 0.0f, 1.0f);
}

/* out = a x b for a rigid a (rows 0-2 without their w; VU0) */
static inline void Mat_MulRigid(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL_RIGID(out, a, b);
#else
    Vec4 r[4];
    s32  i;

    for (i = 0; i < 3; i++) {
        r[i].x = a[i].x * b[0].x + a[i].y * b[1].x + a[i].z * b[2].x;
        r[i].y = a[i].x * b[0].y + a[i].y * b[1].y + a[i].z * b[2].y;
        r[i].z = a[i].x * b[0].z + a[i].y * b[1].z + a[i].z * b[2].z;
        r[i].w = a[i].x * b[0].w + a[i].y * b[1].w + a[i].z * b[2].w;
    }
    r[3].x = a[3].x * b[0].x + a[3].y * b[1].x + a[3].w * b[3].x + a[3].z * b[2].x;
    r[3].y = a[3].x * b[0].y + a[3].y * b[1].y + a[3].w * b[3].y + a[3].z * b[2].y;
    r[3].z = a[3].x * b[0].z + a[3].y * b[1].z + a[3].z * b[2].z + a[3].w * b[3].z;
    r[3].w = a[3].x * b[0].w + a[3].y * b[1].w + a[3].z * b[2].w + a[3].w * b[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* 0x00325c10 (312 B) the view from pos with the axes x, y, z: the move
   by -pos times the axes as columns */
void Mat_View(Vec4 *m, const Vec4 *pos, const Vec4 *x, const Vec4 *y, const Vec4 *z)
{
    Vec4 r[4], t[4];
    float px, py, pz;

    r[0].x = x->x; r[0].y = y->x; r[0].z = z->x; r[0].w = 0.0f;
    r[1].x = x->y; r[1].y = y->y; r[1].z = z->y; r[1].w = 0.0f;
    r[2].x = x->z; r[2].y = y->z; r[2].z = z->z; r[2].w = 0.0f;
    r[3].x = 0.0f; r[3].y = 0.0f; r[3].z = 0.0f; r[3].w = 1.0f;
    pz = -pos->z; py = -pos->y; px = -pos->x;
    t[0].x = 1.0f; t[0].y = 0.0f; t[0].z = 0.0f; t[0].w = 0.0f;
    t[1].x = 0.0f; t[1].y = 1.0f; t[1].z = 0.0f; t[1].w = 0.0f;
    t[2].x = 0.0f; t[2].y = 0.0f; t[2].z = 1.0f; t[2].w = 0.0f;
    t[3].x = px; t[3].y = py; t[3].z = pz; t[3].w = 1.0f;
    Mat_MulRigid(m, t, r);
}

/* 0x00325d50 (292 B) the frustum l .. r, b .. t, n .. f: depth to 0 .. 1
   (zeroToOne) or -1 .. 1 */
void Mat_Frustum(float l, float r, float b, float t, float n, float f, Vec4 *out,
                 s32 zeroToOne)
{
    if (zeroToOne) {
        out[0].x = (2.0f * n) / (r - l);
        out[0].y = 0.0f;
        out[0].z = 0.0f;
        out[0].w = 0.0f;
        out[1].x = 0.0f;
        out[1].y = (2.0f * n) / (t - b);
        out[1].z = 0.0f;
        out[1].w = 0.0f;
        out[2].x = (r + l) / (r - l);
        out[2].y = (t + b) / (t - b);
        out[2].z = f / (f - n);
        out[2].w = 1.0f;
        out[3].x = 0.0f;
        out[3].y = 0.0f;
        out[3].z = (-f * n) / (f - n);
        out[3].w = 0.0f;
    } else {
        out[0].x = (2.0f * n) / (r - l);
        out[0].y = 0.0f;
        out[0].z = 0.0f;
        out[0].w = 0.0f;
        out[1].x = 0.0f;
        out[1].y = (2.0f * n) / (t - b);
        out[1].z = 0.0f;
        out[1].w = 0.0f;
        out[2].x = (r + l) / (r - l);
        out[2].y = (t + b) / (t - b);
        out[2].z = (f + n) / (f - n);
        out[2].w = 1.0f;
        out[3].x = 0.0f;
        out[3].y = 0.0f;
        out[3].z = ((-2.0f * f) * n) / (f - n);
        out[3].w = 0.0f;
    }
}

/* 0x00325e80 (136 B) fov wide (radians) at aspect */
void Mat_Perspective(Vec4 *m, int flag, float fov, float aspect, float zNear, float zFar)
{
    float w = zNear * FastTan(0.5f * fov);
    float h = w / aspect;

    Mat_Frustum(-w, w, -h, h, zNear, zFar, m, flag);
}

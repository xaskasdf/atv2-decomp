/* MathUtil.cpp - curated reconstruction of the code at 0x13bb00-0x13c38f
 * (no asserts; our name): small math helpers - a triangle's plane, a line
 * through it, projection and view matrices, transforming points, the
 * Adams-Bashforth integrator the rigid bodies step with, and the lookup
 * curves (piecewise linear) the engine model reads its torque from. Lzw.cpp
 * ends before it; Motnctrl.cpp follows at 0x13c390.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/psx_render.h"         /* Vec4 */
#include "curated/math_util.h"        /* Curve */
#include "curated/matrix.h"           /* Mat_RotationZ, Mat_View, Mat_Perspective */
#include "curated/game_object.h"
#include "curated/v4.h"                 /* V4: the triangle passed by value */

extern float sqrtf(float x);                                                    /* (rsqrt.s) */

/* the vector header's origin (static initializer 0x44cb40; its axes,
   0x00486070-0x00486090, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486060 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486070 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00486080 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00486090 (not used) */

/* the vector constructor with arguments (evaluated last to first) */
static inline void Vec4_Ctor(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

/* 0x0013bb00 (324 B) the plane of triangle a, b, c: its unit normal (b - a)
   x (c - a) ((0, 0, 0, 1) for a degenerate one) and, given d, its
   distance term -normal . a */
void Math_TrianglePlane(const Vec4 *a, const Vec4 *b, const Vec4 *c, Vec4 *normal, float *d)
{
    Vec4 e2, e1;
    float len2, k;

    Vec4_Ctor(&e1, c->x - a->x, c->y - a->y, c->z - a->z, 1.0f);
    Vec4_Ctor(&e2, b->x - a->x, b->y - a->y, b->z - a->z, 1.0f);
    VU0_Cross(normal, &e2, &e1);
    len2 = normal->x * normal->x + normal->y * normal->y + normal->z * normal->z;
    if (len2 == 0.0f) {
        *normal = s_origin;
    } else {
        k = RSQRTF(1.0f, len2);                 /* (rsqrt.s) */
        normal->x = normal->x * k;
        normal->y = normal->y * k;
        normal->z = normal->z * k;
    }
    if (d != NULL)
        *d = -VU0_DOT3(normal, a);
}

/* 0x0013bc50 (344 B) where the line p0-p1 meets the plane of a, b, c */
void Math_LineTrianglePlane(const Vec4 *p0, const Vec4 *p1, const Vec4 *a, const Vec4 *b, const Vec4 *c, Vec4 *out)
{
    Vec4 n, dir;
    float d, t;

    VU0_SET_DEFAULT(&n);                               /* (the Vec4 defaults) */
    VU0_SET_DEFAULT(&dir);
    Math_TrianglePlane(a, b, c, &n, &d);
    {
        Vec4 e;

        Vec4_Ctor(&e, p1->x - p0->x, p1->y - p0->y, p1->z - p0->z, 1.0f);
        dir = e;
    }
    t = -(d + VU0_DOT3(&n, p0)) / VU0_DOT3(&n, &dir);
    {
        Vec4 r, s;

        Vec4_Ctor(&s, t * dir.x, t * dir.y, t * dir.z, 1.0f);
        Vec4_Ctor(&r, p0->x + s.x, p0->y + s.y, p0->z + s.z, 1.0f);
        *out = r;
    }
}

/* 0x0013bdb0 (104 B) a perspective projection */
void Math_Perspective(Vec4 *m, float zNear, float zFar, float fov, float aspect)
{
    Vec4 t[4];

    Mat_Perspective(t, 1, fov, aspect, zNear, zFar);
    VU0_MATASSIGN(m, t);
}

/* 0x0013be20 (380 B) the view from pos along dir with up (side = up x
   dir), rolled by roll */
void Math_ViewMatrix(Vec4 *out, const Vec4 *pos, const Vec4 *dir, const Vec4 *up, float roll)
{
    Vec4 p, d, u, m[4], side, x[4], t[4], r[4];

    VEC4_COPY_CTOR3(&p, pos, &d, dir, &u, up);
    VU0_SET_DEFAULT(&side);
    VU0_Cross(&side, &u, &d);
    Mat_View(m, &p, &side, &u, &d);
    if (roll != 0.0f) {
        Mat_RotationZ(r, -roll);
        VU0_MATASSIGN(t, r);
        VU0_MATASSIGN(x, t);
        VU0_MATMUL_RIGID(m, m, x);          /* m = m x r (rows as points; the last row affine) */
    }
    VU0_MATASSIGN(out, m);
}

/* 0x0013bfa0 (108 B) count points (w taken as 1) through m; inStride 0:
   the same as outStride (bytes) */
void Mat_TransformPoints(Vec4 *out, const Vec4 *in, const Vec4 *m, s32 count, s32 outStride,
                         s32 inStride)
{
    s32 i;

    if (count == 0)
        return;
    if (inStride == 0)
        inStride = outStride;
#ifdef __MWERKS__
    VU0_LOADMAT(m);                     /* the matrix loaded once */
    for (i = 0; i < count; i++) {
        VU0_XFORM_LOADED(out, in);
        in = (const Vec4 *)((const u8 *)in + inStride);
        out = (Vec4 *)((u8 *)out + outStride);
    }
#else
    {
        Vec4 v;

        for (i = 0; i < count; i++) {
            v = *in;
            out->x = m[0].x * v.x + m[1].x * v.y + m[2].x * v.z + m[3].x;
            out->y = m[0].y * v.x + m[1].y * v.y + m[2].y * v.z + m[3].y;
            out->z = m[0].z * v.x + m[1].z * v.y + m[2].z * v.z + m[3].z;
            out->w = m[0].w * v.x + m[1].w * v.y + m[2].w * v.z + m[3].w;
            in = (const Vec4 *)((const u8 *)in + inStride);
            out = (Vec4 *)((u8 *)out + outStride);
        }
    }
#endif
}

/* 0x0013c010 (504 B) y[i] advanced by dt with the second order
   Adams-Bashforth step from its derivative dydt[i] and the last step's
   dydt[n + i] (kept for the next) */
void Ode_AdamsBashforth2(float dt, s32 n, float *y, float *dydt)
{
    s32 i;
    float *last = dydt + n;
    float h, d;

    for (i = 0; i < n; i++) {
        *y = *y + 0.5f * (h = dt) * (d = 3.0f * *dydt - *last);
        *last = *dydt;
        y++;
        dydt++;
        last++;
    }
}

/* 0x0013c210 (24 B) */
Curve *Curve_ctor(Curve *self)
{
    self->count = 0;
    self->index = 0;
    self->keys = NULL;
    self->frac = 0.0f;
    return self;
}

/* 0x0013c230 (20 B) count sorted keys */
void Curve_Set(Curve *self, u32 count, const float *keys)
{
    self->count = count;
    self->index = 0;
    self->keys = keys;
    self->frac = 0.0f;
}

/* 0x0013c250 (240 B) the segment of x, searched from the last one: past
   the end the last key, before the first the first */
void Curve_Locate(Curve *self, float x)
{
    while (self->index < self->count && !(x < self->keys[self->index]))
        self->index++;
    while (self->index != 0 && x < self->keys[self->index - 1])
        self->index--;
    if (!(self->index < self->count)) {
        self->frac = 0.0f;
        self->index = self->count - 1;
    } else if (self->index == 0) {
        self->frac = 0.0f;
    } else {
        self->frac = (self->keys[self->index] - x) /
                     (self->keys[self->index] - self->keys[self->index - 1]);
    }
}

/* 0x0013c340 (68 B) values (one per key) at the segment found */
float Curve_Eval(Curve *self, const float *values)
{
    if (self->index == 0)
        return values[self->index];
    return values[self->index] -
           self->frac * (values[self->index] - values[self->index - 1]);
}

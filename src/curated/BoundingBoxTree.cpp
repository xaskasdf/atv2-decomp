/* BoundingBoxTree.cpp - curated reconstruction of TU "BoundingBoxTree.cpp"
 * (0x1083c0-0x11a3df, asserts at 0x41dc60 from its source line 3005 on):
 * the box trees of curated/bounding_box_tree.h. The first ~3000 lines (no
 * allocations, so no asserts) are the collision math - the primitive
 * tests and the walks through a tree (0x1083c0-0x11784f); the rest builds
 * the trees (0x117850-0x11a3df), ending with three inline ctors (the
 * shared Vec4 one last). Its switch tables (0x41dba0-0x41dc50) come
 * before the file name string. BlockAllocator.cpp ends before it;
 * Camera.cpp follows at 0x11a3e0.
 *
 * Sections in address order: the primitive tests (0x1083c0-0x10adbf),
 * the walks - a segments' tree against a mesh tree, sphere, box and
 * capsule walks, the segment and ray walks and the segment-triangle test
 * (an inline, also expanded into the ray walk) (0x10adc0-0x11784f) - and
 * the building (0x117850-0x11a3df). Checked against the
 * disassembly (the readable dump drops parts of the latter); the VU0
 * matrix code is written as plain float math, the axis-unrolled copies of
 * the normal blending as loops over an axis.
 */
#define CURATED_FTOI_STORE_N                   /* FTOI_STORE_N (curated/game_object.h) */
#include "curated/vu0.h"
#include "curated/bounding_box_tree.h"
#include "curated/psx_render.h"         /* Mem_*, __construct_new_array */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* the vector header's per-TU block (dynamically initialised: the static initializer 0x0044c2a0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461ce0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x00461cf0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x00461d00 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x00461d10 */

extern void  Math_TrianglePlane(const Vec4 *a, const Vec4 *b, const Vec4 *c, Vec4 *normal,
                                float *d);                                      /* 0x0013bb00 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "BoundingBoxTree.cpp";

#define MIN(a, b)               FMIN(a, b)                          /* min.s */
#define MAX(a, b)               FMAX(a, b)                          /* max.s */

s32   g_collNormalMode;                         /* 0x00461d20 */
CollisionHit *g_collisionHit;                   /* 0x00461d28 the record the tests fill */
V4    g_collResults[128];                       /* 0x00461d30 (constructed by the static
                                                   initializer 0x0044c2a0) */
s32   g_collResultCount;                        /* 0x00462530 */
s32   g_collResultUsed;                         /* 0x00462538 */
static s32 s_treeTestMode;                      /* 0x00462540 BoxTree_TreeHit's: 1 tree A's
                                                   leaves are segments (the only leaf pairs
                                                   tested) */
static Vec4 s_bToA[4];                          /* 0x00462550 tree B's space into A's */
static Vec4 s_aToB[4];                          /* 0x00462590 and A's into B's */
BoxTreeMesh *g_boxTreeContext;                  /* 0x004625d0 */
static const BoxTree *s_treeA;                  /* 0x004625d8 the segments' tree */
static const BoxTree *s_treeB;                  /* 0x004625e0 the mesh's */

static V4   s_sepAxes[15];                              /* 0x004625f0 Box_BoxHit's axes
                                                           (constructed there too) */

/* ============================================================ helpers */

/* (0, 0, 0, 1) (vf0) */
static inline void Vec4_SetW1(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the rows of the identity (VU0) */
static inline void Mat_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    Vec4_SetW1(&m[3]);
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
#endif
}

/* the inverse of a rigid transform: the rotation transposed (the rows'
   w kept), the position -p R^T */
static inline void Mat_InvertRigid(Vec4 *out, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_INVERT_RIGID(out, m);
#else
    Vec4 r[4];
    s32  i;

    r[0].x = m[0].x; r[0].y = m[1].x; r[0].z = m[2].x; r[0].w = m[0].w;
    r[1].x = m[0].y; r[1].y = m[1].y; r[1].z = m[2].y; r[1].w = m[1].w;
    r[2].x = m[0].z; r[2].y = m[1].z; r[2].z = m[2].z; r[2].w = m[2].w;
    {
        Vec4 t_;
        VEC4_SET(&t_, -(m[3].x * r[0].x + m[3].y * r[1].x + m[3].z * r[2].x), -(m[3].x * r[0].y + m[3].y * r[1].y + m[3].z * r[2].y), -(m[3].x * r[0].z + m[3].y * r[1].z + m[3].z * r[2].z), m[3].w);
        r[3] = t_;
    }
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* v.x m[0] + v.y m[1] + v.z m[2] (+ m[3] for a point), w 1 */
static inline void Mat_Apply(Vec4 *out, const Vec4 *v, const Vec4 *m, s32 point)
{
#ifdef __MWERKS__
    if (point)
        VU0_TRANSFORM(out, v, m);
    else
        VU0_ROTATE(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z;
    if (point) {
        r.x += m[3].x;
        r.y += m[3].y;
        r.z += m[3].z;
    }
    r.w = 1.0f;
    *out = r;
#endif
}

/* hi and lo grown to p */
static inline void Bounds_Add(Vec4 *hi, Vec4 *lo, const Vec4 *p)
{
    if (!(p->x <= hi->x))
        hi->x = p->x;
    if (!(p->y <= hi->y))
        hi->y = p->y;
    if (!(p->z <= hi->z))
        hi->z = p->z;
    if (p->x < lo->x)
        lo->x = p->x;
    if (p->y < lo->y)
        lo->y = p->y;
    if (p->z < lo->z)
        lo->z = p->z;
}

/* |v| over x, y, z (0 for a zero vector; 1 / rsqrt.s) (inlined) */
static inline float BBT_Length3(const Vec4 *v)
{
    float r2 = (v->x * v->x + v->y * v->y) + v->z * v->z;

    if (r2 == 0.0f)
        return 0.0f;
    return 1.0f / (RSQRTF(1.0f, r2));
}

/* the box hi .. lo as center, half extents, |half| and volume (each side
   at least 0.01): the centre and the half extents by vector operators */
#define BOUNDS_FINISH(hi, lo, center, half, volume, radius) \
    { \
        float dx_, dy_, dz_; \
 \
        *(V4 *)(center) = (*(const V4 *)(lo) + *(const V4 *)(hi)) / 2.0f; \
        *(V4 *)(half) = (*(const V4 *)(hi) - *(const V4 *)(lo)) / 2.0f; \
        *(radius) = BBT_Length3(half); \
        dz_ = MAX(FABSF(2.0f * (half)->z), 0.01f); \
        dx_ = MAX(FABSF(2.0f * (half)->x), 0.01f); \
        dy_ = MAX(FABSF(2.0f * (half)->y), 0.01f); \
        *(volume) = dz_ * (dx_ * dy_); \
    }


/* the split candidate k (0 .. 19) of twenty along an axis */
static inline float Split_At(const Vec4 *hi, const Vec4 *lo, s32 axis, s32 k, float keep)
{
    switch (axis) {
    case 2:
        return lo->z + (float)(k + 1) * ((hi->z - lo->z) / 20.0f);
    case 1:
        return lo->y + (float)(k + 1) * ((hi->y - lo->y) / 20.0f);
    case 0:
        return lo->x + (float)(k + 1) * ((hi->x - lo->x) / 20.0f);
    }
    return keep;
}

/* the same, stored through split (left as it was for another axis) */
static inline void Split_Set(float *split, const Vec4 *hi, const Vec4 *lo, s32 axis, s32 k)
{
    switch (axis) {
    case 0:
        *split = lo->x + (float)(k + 1) * ((hi->x - lo->x) / 20.0f);
        break;
    case 1:
        *split = lo->y + (float)(k + 1) * ((hi->y - lo->y) / 20.0f);
        break;
    case 2:
        *split = lo->z + (float)(k + 1) * ((hi->z - lo->z) / 20.0f);
        break;
    }
}

struct BuildTriIdx { s32 v[3]; };

/* a triangle record copied (its pad word left) */
static inline void BuildTri_Copy(BuildTri *dst, const BuildTri *src)
{
    *(BuildTriIdx *)dst->v = *(const BuildTriIdx *)src->v;
    dst->normal = src->normal;
    dst->centroid = src->centroid;
    dst->field_30 = src->field_30;
    dst->d = src->d;
}

/* ===================================================== vector helpers */

/* vertex i of the test's mesh */
#define Mesh_Vertex(out, i) \
    do { \
    const BoxTreeMesh *mesh = g_boxTreeContext; \
    const s16 *ps; \
    const float *pf; \
 \
    if (mesh->packed == 0) \
        { \
        pf = (const float *)mesh->verts + (i) * 3; \
        (out)->x = pf[0]; \
        (out)->y = pf[1]; \
        (out)->z = pf[2]; \
    } \
    else \
        { \
        ps = (const s16 *)mesh->verts + (i) * 3; \
        (out)->x = g_meshVertScale * (3.051851e-5f * (float)ps[0]); \
        (out)->y = (3.051851e-5f * (float)ps[1]) * g_meshVertScale; \
        (out)->z = g_meshVertScale * (3.051851e-5f * (float)ps[2]); \
    } \
    (out)->w = 1.0f; \
    } while (0)

/* vertex i's normal */
#define Mesh_Normal(out, i) \
    do { \
    const BoxTreeMesh *mesh = g_boxTreeContext; \
    const s16 *ps; \
    const float *pf; \
 \
    if (mesh->packed != 0) { \
        ps = (const s16 *)mesh->normals + (i) * 3; \
        (out)->x = 3.051851e-5f * (float)ps[0]; \
        (out)->y = 3.051851e-5f * (float)ps[1]; \
        (out)->z = 3.051851e-5f * (float)ps[2]; \
    } else { \
        pf = (const float *)mesh->normals + (i) * 3; \
        (out)->x = pf[0]; \
        (out)->y = pf[1]; \
        (out)->z = pf[2]; \
    } \
    (out)->w = 1.0f; \
    } while (0)

static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
#endif
}

static inline float Vec4_At(const Vec4 *v, s32 axis)
{
    return ((const float *)v)[axis];
}

/* v scaled to unit length (VU0 rsqrt; w kept) */
static inline void Vec4_Normalize(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float k = RSQRTF(1.0f, Dot3(v, v));

    v->x *= k;
    v->y *= k;
    v->z *= k;
#endif
}

/* (1 - f) a + f b, w 1 */
static inline void Vec4_Lerp(Vec4 *out, const Vec4 *a, const Vec4 *b, float f)
{
    float g = 1.0f - f;

    out->x = f * b->x + g * a->x;
    out->y = f * b->y + g * a->y;
    out->z = f * b->z + g * a->z;
    out->w = 1.0f;
}

/* p into the space of the rigid transform m: (p - m[3]) . m[i], w 1 */
static inline void Mat_ToLocal(Vec4 *out, const Vec4 *p, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_TOLOCAL(out, p, m);
#else
    Vec4 r;

    r.x = p->x - m[3].x;
    r.y = p->y - m[3].y;
    r.z = p->z - m[3].z;
    out->x = (r.x * m[0].x + r.y * m[0].y) + r.z * m[0].z;
    out->y = (r.x * m[1].x + r.y * m[1].y) + r.z * m[1].z;
    out->z = (r.z * m[2].z + r.x * m[2].x) + r.y * m[2].y;
    out->w = 1.0f;
#endif
}

/* v rotated likewise: v . m[i], w 1 */
static inline void Mat_ToLocalDir(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_TOLOCALDIR(out, v, m);
#else
    Vec4 r = *v;

    out->x = (r.x * m[0].x + r.y * m[0].y) + r.z * m[0].z;
    out->y = (r.y * m[1].y + r.x * m[1].x) + r.z * m[1].z;
    out->z = (r.z * m[2].z + r.x * m[2].x) + r.y * m[2].y;
    out->w = 1.0f;
#endif
}

/* a x b, w 0 (VU0 outer product) */
static inline void Vec4_Cross(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    {
        Vec4 t_;
        VEC4_SET(&t_, a->y * b->z - b->y * a->z, a->z * b->x - b->z * a->x, a->x * b->y - b->x * a->y, 0.0f);
        r = t_;
    }
    *out = r;
#endif
}

/* a - b, w 1 */
#define Vec4_Sub(out, a, b) \
    do { \
    (out)->x = (a)->x - (b)->x; \
    (out)->y = (a)->y - (b)->y; \
    (out)->z = (a)->z - (b)->z; \
    (out)->w = 1.0f; \
    } while (0)

/* s v + p, w 1 */
#define Vec4_MulAdd(out, s, v, p) \
    do { \
    (out)->x = (s) * (v)->x + (p)->x; \
    (out)->y = (s) * (v)->y + (p)->y; \
    (out)->z = (s) * (v)->z + (p)->z; \
    (out)->w = 1.0f; \
    } while (0)

/* |a - b| (sqrt.s) */
static inline float Vec4_Distance(const Vec4 *a, const Vec4 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;

    return SQRTF((x * x + y * y) + z * z);
}

/* ============================================== the primitive tests */

/* |v|^2 (inlined) */
static inline float Sphere_LenSq(const V4 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

/* 0x001083c0 (424 B) the segment a .. b meets the sphere center, r2 its
   radius squared: an end inside, or the projection of center - a on
   b - a (not divided by its length, as the original) ahead of a, short of
   |b - a| and close enough; unused is not written */
s32 Sphere_SegmentHit(const Vec4 *a, const Vec4 *b, const Vec4 *center, float r2, float *unused)
{
    V4 da = *(V4 *)center - *(V4 *)a;
    float da2 = Sphere_LenSq(da);
    float db2 = Sphere_LenSq(*(V4 *)center - *(V4 *)b);
    float k, kk;

    if (da2 <= r2 || db2 <= r2)
        return 1;
    V4 ab = *(V4 *)b - *(V4 *)a;

    da2 = da2 - r2;
    k = VU0_DOT3(&da, &ab);
    kk = k * k;
    if (k < 0.0f || !(da2 <= kk))
        return 0;
    return Sphere_LenSq(ab) > kk;
}

/* m * v without m[3], v by value, through a result local (inlined) */
static inline void Mat_RotateV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_ROTATE(&r, &v, m);
    *out = r;
}

/* 0x00108570 (1852 B) the boxes cA +- hA (on the axes) and cB +- hB (on
   the rows of m; cB is moved by m in place, as the original) overlap: no
   separating axis among the 15 - the three axes, m's rows and their
   cross products, built in s_sepAxes */
s32 Box_BoxHit(const Vec4 *cA, const Vec4 *hA, Vec4 *cB, const Vec4 *hB, const Vec4 *m)
{
    Mat_Apply(cB, cB, m, 1);
    V4 ax, ay, az, bx, by, bz;
    Vec4 d;
    float t, r, k;
    s32 i;

    ax = V4(hA->x, 0.0f, 0.0f, 1.0f);
    ay = V4(0.0f, hA->y, 0.0f, 1.0f);
    az = V4(0.0f, 0.0f, hA->z, 1.0f);
    bx = V4(hB->x, 0.0f, 0.0f, 1.0f);
    by = V4(0.0f, hB->y, 0.0f, 1.0f);
    bz = V4(0.0f, 0.0f, hB->z, 1.0f);
    Mat_RotateV(&bx, bx, m);
    Mat_RotateV(&by, by, m);
    Mat_RotateV(&bz, bz, m);
    *(V4 *)&d = *(const V4 *)cB - *(const V4 *)cA;
    for (i = 0; i < 15; i++) {
        switch (i) {
        case 0:
            s_sepAxes[i] = s_axisX;
            break;
        case 1:
            s_sepAxes[i] = s_axisY;
            break;
        case 2:
            s_sepAxes[i] = s_axisZ;
            break;
        case 3:
            *(V4 *)&s_sepAxes[i] = V4(m[0].x, m[0].y, m[0].z, 1.0f);
            break;
        case 4:
            *(V4 *)&s_sepAxes[i] = V4(m[1].x, m[1].y, m[1].z, 1.0f);
            break;
        case 5:
            *(V4 *)&s_sepAxes[i] = V4(m[2].x, m[2].y, m[2].z, 1.0f);
            break;
        case 6:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[0], &s_sepAxes[3]);
            break;
        case 7:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[0], &s_sepAxes[4]);
            break;
        case 8:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[0], &s_sepAxes[5]);
            break;
        case 9:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[1], &s_sepAxes[3]);
            break;
        case 10:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[1], &s_sepAxes[4]);
            break;
        case 11:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[1], &s_sepAxes[5]);
            break;
        case 12:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[2], &s_sepAxes[3]);
            break;
        case 13:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[2], &s_sepAxes[4]);
            break;
        case 14:
            Vec4_Cross(&s_sepAxes[i], &s_sepAxes[2], &s_sepAxes[5]);
            break;
        }
        t = FABSF(VU0_DOT3(&d, (&s_sepAxes[i])));
        k = FABSF(VU0_DOT3(&az, (&s_sepAxes[i]))) + (FABSF(VU0_DOT3(&ax, (&s_sepAxes[i]))) + FABSF(VU0_DOT3(&ay, (&s_sepAxes[i]))));
        r = k + (FABSF(VU0_DOT3(&bz, (&s_sepAxes[i]))) + (FABSF(VU0_DOT3(&bx, (&s_sepAxes[i]))) + FABSF(VU0_DOT3(&by, (&s_sepAxes[i])))));
        if (t > r)
            return 0;
    }
    return 1;
}

/* the other box's axes for Box_BoxHitSpr, set up in the scratchpad by the
   caller: R (its rows in this box's frame) and |R| */
#define SPR_R           ((const Vec4 *)0x70000000)
#define SPR_AR          ((const Vec4 *)0x70000030)

/* |v| per component (x, y, z; VU0's vabs) by value: a defaulted result (inlined) */
static inline V4 V4_Abs(const V4 &v)
{
    V4 r;

    __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "vabs.xyz $vf6, $vf4\n" "sqc2 $vf6, 0(%0)\n"
                         : : "r"(&r), "r"(&v) : "memory");
    return r;
}

/* 0x00108cb0 (1824 B) the boxes cA +- hA and cB +- hB (cB moved by m in
   place, as the original; the rotation between them, R and |R|, read
   from the scratchpad) overlap: the 15 axis tests of RAPID's
   obb_disjoint */
s32 Box_BoxHitSpr(const Vec4 *cA, const Vec4 *hA, Vec4 *cB, const Vec4 *hB, const Vec4 *m)
{
    const Vec4 *R0, *R1, *R2;
    const Vec4 *A0, *A1, *A2;
    Vec4 t, at;
    float d, r;

    Mat_Apply(cB, cB, m, 1);
    R0 = SPR_R;
    R1 = SPR_R + 1;
    R2 = SPR_R + 2;
    A0 = SPR_AR;
    A1 = SPR_AR + 1;
    A2 = SPR_AR + 2;
    *(V4 *)&t = *(const V4 *)cB - *(const V4 *)cA;
    *(V4 *)&at = V4_Abs(*(const V4 *)&t);
    /* this box's axes */
    if (!(at.x <= hA->x + ((hB->x * A0->x + hB->y * A1->x) + hB->z * A2->x)))
        return 0;
    if (!(at.y <= hA->y + ((hB->x * A0->y + hB->y * A1->y) + hB->z * A2->y)))
        return 0;
    if (!(at.z <= hA->z + ((hB->x * A0->z + hB->y * A1->z) + hB->z * A2->z)))
        return 0;
    /* the other's */
    d = FABSF(VU0_DOT3(&t, R0));
    r = ((hA->x * A0->x + hA->y * A0->y) + hA->z * A0->z);
    if (!(d <= r + hB->x))
        return 0;
    d = FABSF(VU0_DOT3(&t, R1));
    r = ((hA->x * A1->x + hA->y * A1->y) + hA->z * A1->z);
    if (!(d <= r + hB->y))
        return 0;
    d = FABSF(VU0_DOT3(&t, R2));
    r = ((hA->x * A2->x + hA->y * A2->y) + hA->z * A2->z);
    if (!(d <= r + hB->z))
        return 0;
    /* the cross products */
    d = FABSF(t.y * -R0->z + t.z * R0->y);
    r = (hA->y * A0->z + hA->z * A0->y);
    if (!(d <= r + (hB->y * A2->x + hB->z * A1->x)))
        return 0;
    d = FABSF(t.y * -R1->z + t.z * R1->y);
    r = (hA->y * A1->z + hA->z * A1->y);
    if (!(d <= r + (hB->x * A2->x + hB->z * A0->x)))
        return 0;
    d = FABSF(t.y * -R2->z + t.z * R2->y);
    r = (hA->y * A2->z + hA->z * A2->y);
    if (!(d <= r + (hB->x * A1->x + hB->y * A0->x)))
        return 0;
    d = FABSF(t.x * R0->z + t.z * -R0->x);
    r = (hA->x * A0->z + hA->z * A0->x);
    if (!(d <= r + (hB->y * A2->y + hB->z * A1->y)))
        return 0;
    d = FABSF(t.x * R1->z + t.z * -R1->x);
    r = (hA->x * A1->z + hA->z * A1->x);
    if (!(d <= r + (hB->x * A2->y + hB->z * A0->y)))
        return 0;
    d = FABSF(t.x * R2->z + t.z * -R2->x);
    r = (hA->x * A2->z + hA->z * A2->x);
    if (!(d <= r + (hB->x * A1->y + hB->y * A0->y)))
        return 0;
    d = FABSF(t.x * -R0->y + t.y * R0->x);
    r = (hA->x * A0->y + hA->y * A0->x);
    if (!(d <= r + (hB->y * A2->z + hB->z * A1->z)))
        return 0;
    d = FABSF(t.x * -R1->y + t.y * R1->x);
    r = (hA->x * A1->y + hA->y * A1->x);
    if (!(d <= r + (hB->x * A2->z + hB->z * A0->z)))
        return 0;
    d = FABSF(t.x * -R2->y + t.y * R2->x);
    r = (hA->x * A2->y + hA->y * A2->x);
    if (!(d <= r + (hB->x * A1->z + hB->y * A0->z)))
        return 0;
    return 1;
}

/* |v| per component (VU0's vabs) through the vector class: the sequence
   in a setter, the result by value (inlined) */
struct V4Abs : V4 {
    void SetAbs(const V4 &v)
    {
        __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "vabs.xyz $vf6, $vf4\n" "sqc2 $vf6, 0(%0)\n"
                             : : "r"(this), "r"(&v) : "memory");
    }
};

static inline V4 V4_AbsOf(const V4 &v)
{
    V4Abs r;

    r.SetAbs(v);
    return r;
}

/* a's x, y and z less b's, member by member (inlined) */
static inline void Box_Less(V4 &a, const Vec4 &b)
{
    a.x = a.x - b.x;
    a.y = a.y - b.y;
    a.z = a.z - b.z;
}

/* the segment a .. b, moved by m, against the box center +- half: its
   midpoint's distance per axis, then the three cross axes. The body of both
   copies below (their locals are the functions' own: an inline's would be
   laid out the other way round) */
#define BOX_SEGMENT_TEST_BODY \
        V4 pa, pb, ext, gap; \
 \
        Mat_Apply(&pa, a, m, 1); \
        Mat_Apply(&pb, b, m, 1); \
        Box_Less(pa, *center); \
        Box_Less(pb, *center); \
        V4 mid = (pa + pb) * 0.5f; \
        V4 hl = mid - pa; \
 \
        ext = V4_AbsOf(hl); \
        gap = V4_AbsOf(mid); \
        Box_Less(gap, *half); \
        Box_Less(gap, ext); \
        if (!(gap.x <= 0.0f) || !(gap.y <= 0.0f) || !(gap.z <= 0.0f)) \
            return 0; \
        if (!(FABSF(mid.y * hl.z - mid.z * hl.y) <= half->y * ext.z + half->z * ext.y)) \
            return 0; \
        if (!(FABSF(mid.x * hl.z - mid.z * hl.x) <= half->x * ext.z + half->z * ext.x)) \
            return 0; \
        if (!(FABSF(mid.x * hl.y - mid.y * hl.x) <= half->x * ext.y + half->y * ext.x)) \
            return 0; \
        return 1;

/* 0x001093d0 (888 B) the segment a .. b, moved by m into the box's space,
   meets the box center +- half */
s32 Box_SegmentHit(const Vec4 *center, const Vec4 *half, const Vec4 *a, const Vec4 *b,
                   const Vec4 *m)
{
    BOX_SEGMENT_TEST_BODY
}

/* 0x00109750 (888 B) the same, a second copy (the sphere walk's) */
s32 Box_SegmentHit2(const Vec4 *center, const Vec4 *half, const Vec4 *a, const Vec4 *b,
                    const Vec4 *m)
{
    BOX_SEGMENT_TEST_BODY
}

/* the smaller of a and b per component (VU0's vmini) through the vector
   class: the sequence in a setter, the result by value (inlined) */
struct V4Min : V4 {
    void SetMin(const V4 &a, const V4 &b)
    {
        __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "lqc2 $vf5, 0(%2)\n" "vmini.xyzw $vf6, $vf4, $vf5\n"
                             "sqc2 $vf6, 0(%0)\n"
                             : : "r"(this), "r"(&a), "r"(&b) : "memory");
    }
};

static inline V4 V4_MinOf(const V4 &a, const V4 &b)
{
    V4Min r;

    r.SetMin(a, b);
    return r;
}

/* a's x, y and z less b's, member by member, b of the class (inlined) */
static inline void Box_LessV(V4 &a, const V4 &b)
{
    a.x = a.x - b.x;
    a.y = a.y - b.y;
    a.z = a.z - b.z;
}

/* 0x00109ad0 (492 B) the sphere p (by the inverse of the rigid m) of
   radius (r2 its square) meets the box center +- half: within half +
   radius per axis and nearer than radius to the box */
s32 Box_SphereHit(const Vec4 *center, const Vec4 *half, const Vec4 *p, const Vec4 *m,
                  float radius, float r2)
{
    V4Abs q;
    V4 d;

    Mat_ToLocal(&q, p, m);
    Box_Less(q, *center);
    q.SetAbs(q);
    V4 was = q;                         /* a copy never read */

    d = q - *(V4 *)half;
    Box_LessV(d, V4(radius, radius, radius, 1.0f));
    if (!(d.x <= 0.0f) || !(d.y <= 0.0f) || !(d.z <= 0.0f))
        return 0;
    Box_LessV(q, V4_MinOf(q, *(V4 *)half));
    if (!(r2 <= Sphere_LenSq(q)))
        return 1;
    return 0;
}

/* 0x00109cc0 (252 B) the spheres a (moved by ma when given) of radius ra
   and b (by mb) of rb touch */
s32 Sphere_SphereHit(const Vec4 *a, const Vec4 *ma, const Vec4 *b, const Vec4 *mb, float ra,
                     float rb)
{
    V4 pa, pb;
    const Vec4 *p, *q;

    if (ma != NULL) {
        p = &pa;
        Mat_Apply(&pa, a, ma, 1);
    } else {
        p = a;
    }
    if (mb != NULL) {
        q = &pb;
        Mat_Apply(&pb, b, mb, 1);
    } else {
        q = b;
    }
    return Sphere_LenSq(*(V4 *)q - *(V4 *)p) <= (ra + rb) * (ra + rb);
}

/* (Box_CapsuleHit) the capsule mid +- hl of radius and the box +- hx,
   hy, hz overlap along l */
static inline float Capsule_Reach(const Vec4 *l, const Vec4 *hl, const Vec4 *hx, const Vec4 *hy,
                                  const Vec4 *hz, float radius)
{
    float bz = FABSF(Dot3(hz, l)), bx = FABSF(Dot3(hx, l)), by = FABSF(Dot3(hy, l));
    float s = bz + (bx + by);

    return FABSF(Dot3(hl, l)) + (radius + s);
}

/* the capsule and the box overlap along l (the comparison in the test itself) */
/* |mid . l| (inlined) */
static inline float Capsule_Proj(const Vec4 *mid, const Vec4 *l)
{
    return FABSF(Dot3(mid, l));
}

#define CAPSULE_ONAXIS(l, mid, hl, hx, hy, hz, radius) \
    (t = FABSF(Dot3((mid), (l))), s = FABSF(Dot3((hz), (l))) + (FABSF(Dot3((hx), (l))) + FABSF(Dot3((hy), (l)))), h = FABSF(Dot3((hl), (l))), t <= h + ((radius) + s))

/* (Box_CapsuleHit) the corner direction in the plane of axes i, j: from
   the end nearer to a corner there, the squared gaps to the box's faces
   signed like the end */
/* the axis from the box corner nearer the segment, on the components I and J
   (K zeroed), toward the end that is nearer the face (written out per pair) */
#define CAPSULE_CORNER(I, J, K) \
    if (ga.I + ga.J < gb.I + gb.J) { \
        if (a.I < 0.0f) \
            l.I = -ga.I; \
        else \
            l.I = ga.I; \
        if (a.J < 0.0f) \
            l.J = -ga.J; \
        else \
            l.J = ga.J; \
    } else { \
        if (b.I < 0.0f) \
            l.I = -gb.I; \
        else \
            l.I = gb.I; \
        if (b.J < 0.0f) \
            l.J = -gb.J; \
        else \
            l.J = gb.J; \
    } \
    l.K = 0.0f; \
    Vec4_Normalize(&l);

/* p (taken by copy) in the space of the rigid m (VU0, inlined) */
static inline void V4_ToLocalTo(V4 &out, const V4 &pin, const Vec4 *m)
{
    Vec4 v;

    VEC4_COPY_CTOR(&v, (const Vec4 *)&pin);
    V4 r;

    VU0_TOLOCAL(&r, &v, m);
    out = r;
}

/* 0x00109dc0 (4092 B) the capsule seg[0] .. seg[1] (by the inverse of the
   rigid m) of radius meets the box center +- half: separating axis tests
   on the box's axes, the segment's direction crossed with them, and three
   corner directions */
s32 Box_CapsuleHit(const Vec4 *center, const Vec4 *half, const Vec4 *seg, const Vec4 *m,
                   float radius, float unused)
{
    V4 a, b;
    float t, s, h;

    V4_ToLocalTo(a, *(const V4 *)&seg[0], m);
    V4_ToLocalTo(b, *(const V4 *)&seg[1], m);
    a.x -= center->x;
    a.y -= center->y;
    a.z -= center->z;
    b.x -= center->x;
    b.y -= center->y;
    b.z -= center->z;
    V4 mid = (a + b) * 0.5f;
    V4 hl = mid - a;
    V4 ah;

    ah.x = FABSF(hl.x);
    if (!(FABSF(mid.x) <= half->x + (ah.x + radius)))
        return 0;
    ah.y = FABSF(hl.y);
    if (!(FABSF(mid.y) <= half->y + (ah.y + radius)))
        return 0;
    ah.z = FABSF(hl.z);
    if (!(FABSF(mid.z) <= half->z + (ah.z + radius)))
        return 0;
    V4 hx = V4(half->x, 0.0f, 0.0f, 1.0f);
    V4 hy = V4(0.0f, half->y, 0.0f, 1.0f);
    V4 hz = V4(0.0f, 0.0f, half->z, 1.0f);
    V4 u;

    u.SetNormalized(b - a);
    V4M l;

    l.x = -u.z;
    l.y = 0.0f;
    l.z = u.x;
    Vec4_Normalize(&l);
    if (!CAPSULE_ONAXIS(&l, &mid, &hl, &hx, &hy, &hz, radius))
        return 0;
    l.x = u.y;
    l.y = -u.x;
    l.z = 0.0f;
    Vec4_Normalize(&l);
    if (!CAPSULE_ONAXIS(&l, &mid, &hl, &hx, &hy, &hz, radius))
        return 0;
    l.x = 0.0f;
    l.y = u.z;
    l.z = -u.y;
    Vec4_Normalize(&l);
    if (!CAPSULE_ONAXIS(&l, &mid, &hl, &hx, &hy, &hz, radius))
        return 0;
    V4 ga, gb;

    ga.x = FABSF(half->x) - FABSF(a.x);
    ga.y = FABSF(half->y) - FABSF(a.y);
    ga.z = FABSF(half->z) - FABSF(a.z);
    gb.x = FABSF(half->x) - FABSF(b.x);
    gb.y = FABSF(half->y) - FABSF(b.y);
    gb.z = FABSF(half->z) - FABSF(b.z);
    ga = V4(ga.x * ga.x, ga.y * ga.y, ga.z * ga.z, 1.0f);
    gb = V4(gb.x * gb.x, gb.y * gb.y, gb.z * gb.z, 1.0f);
    CAPSULE_CORNER(x, y, z)
    if (!CAPSULE_ONAXIS(&l, &mid, &hl, &hx, &hy, &hz, radius))
        return 0;
    CAPSULE_CORNER(x, z, y)
    if (!CAPSULE_ONAXIS(&l, &mid, &hl, &hx, &hy, &hz, radius))
        return 0;
    CAPSULE_CORNER(y, z, x)
    if (!CAPSULE_ONAXIS(&l, &mid, &hl, &hx, &hy, &hz, radius))
        return 0;
    return 1;
}

/* ========================================================= the walks */

/* the vector of a packed corner: its three shorts times scale / 32767, w 1,
   each stored as it is computed (a constructor temporary) */
struct V4P : V4 {
    V4P(const s16 *q) : V4(V4_UNSET)
    {
        x = g_meshVertScale * (3.051851e-5f * (float)q[0]);
        y = g_meshVertScale * (3.051851e-5f * (float)q[1]);
        z = g_meshVertScale * (3.051851e-5f * (float)q[2]);
        w = 1.0f;
    }
};

/* the same for a packed normal (no scale) */
struct V4N : V4 {
    V4N(const s16 *q) : V4(V4_UNSET)
    {
        x = 3.051851e-5f * (float)q[0];
        y = 3.051851e-5f * (float)q[1];
        z = 3.051851e-5f * (float)q[2];
        w = 1.0f;
    }
};

/* a . b on xyz (VU0, inlined) */
static inline float V4_Dot(const V4 &a, const V4 &b)
{
    float r;

    VU0_DOT3_TO(r, &a, &b);
    return r;
}

/* the triangle's corners as three vectors, one packing test (inlined) */
static inline void Tri_Corners3(V4 &a, V4 &b, V4 &c, const BoxTreeTri *tri)
{
    const BoxTreeMesh *mesh = g_boxTreeContext;

    if (mesh->packed != 0) {
        const s16 *ps = (const s16 *)mesh->verts;

        a = V4P(ps + tri->v[0] * 3);
        b = V4P(ps + tri->v[1] * 3);
        c = V4P(ps + tri->v[2] * 3);
    } else {
        const float *pf = (const float *)mesh->verts;
        const float *q;

        q = pf + tri->v[0] * 3;
        a.x = q[0];
        a.y = q[1];
        a.z = q[2];
        a.w = 1.0f;
        q = pf + tri->v[1] * 3;
        b.x = q[0];
        b.y = q[1];
        b.z = q[2];
        b.w = 1.0f;
        const float *q3 = pf + tri->v[2] * 3;
        c.x = q3[0];
        c.y = q3[1];
        c.z = q3[2];
        c.w = 1.0f;
    }
}

/* v scaled in place on xyz (inlined) */
static inline V4 &operator*=(V4 &v, float k)
{
    v.x *= k;
    v.y *= k;
    v.z *= k;
    return v;
}


/* the square root of x as 1 / rsqrt (inlined) */
static inline float Seg_Length(float x)
{
    return 1.0f / (RSQRTF(1.0f, x));    /* (rsqrt.s) */
}

/* a segment's hit on a triangle of the test's mesh (the segment moved by
   m into the mesh's space), into g_collisionHit when set: with a segment
   list there, a new entry - or the entry of the same key (0: a lone
   segment's; else the segment's number in its tree), when nearer - and the
   push-out bounds; the nearest hit's segment, point, normal and t in the
   record itself (an inline of the segment walks) */
static inline s32 Seg_TriHit(const Vec4 *seg, u32 key, const BoxTreeTri *tri, const Vec4 *m)
{
    V4 d, point, normal, ab[2];
    CollisionHit *h = g_collisionHit;
    V4N n(tri->normal);
    V4 push;
    s32 added = 0;
    static s32 s_fetchVerts = 0;        /* 0x004626e0, guarded: never set */
    float len, l2, inv, t;
    s32 i, found;

    Mat_Apply(&ab[0], &seg[0], m, 1);
    Mat_Apply(&ab[1], &seg[1], m, 1);
    if (s_fetchVerts != 0) {
        V4 v0, v1, v2;

        Tri_Corners3(v0, v1, v2, tri);
    }
    t = -1.0f;
    d = ab[1] - ab[0];
    len = 0.0f;
    l2 = (d.x * d.x + d.y * d.y) + d.z * d.z;
    if (l2 == 0.0f)
        len = 0.0f;
    else
        len = Seg_Length(l2);
    inv = 1.0f / len;
    d *= inv;
    if (BBT_SegmentTri(len, tri, *(const VecU *)&d, *(const VecU *)&ab[0], &point, &normal, &t)) {
        if (!(h == NULL || h->segs == NULL)) {
            for (i = 0, found = 0; i < h->segCount && !found; ) {
                if (h->field_94[i] == (key & 0xffff))
                    found = 1;
                else
                    i++;
            }
            if (found) {
                if (t < h->dists[i]) {
                    h->field_88[i] = 0;
                    h->dists[i] = t;
                    h->points[i] = point;
                    h->normals[i] = normal;
                }
            } else {
                added = 1;
                h->field_88[h->segCount] = 0;
                h->dists[h->segCount] = t;
                h->field_94[h->segCount] = (u16)key;
                h->segs[h->segCount * 2] = seg[0];
                h->segs[h->segCount * 2 + 1] = seg[1];
                h->points[h->segCount] = point;
                h->normals[h->segCount] = normal;
                h->segCount++;
            }
            if (added) {
                /* what is left of the segment, along the triangle's normal */
                push = n * V4_Dot(d * len * (1.0f - t), n);
                h->field_50.x = FMIN(push.x, h->field_50.x);
                h->field_50.y = FMIN(push.y, h->field_50.y);
                h->field_50.z = FMIN(push.z, h->field_50.z);
                h->field_60.x = FMAX(push.x, h->field_60.x);
                h->field_60.y = FMAX(push.y, h->field_60.y);
                h->field_60.z = FMAX(push.z, h->field_60.z);
            }
            if (t <= h->t) {
                BIT_OF(h->flags, 0, 0) = 0;
                h->t = t;
                h->field_00 = seg[0];
                h->field_10 = seg[1];
                h->point = point;
                h->normal = normal;
                BIT_OF(h->flags, 0, 1) = (g_boxTreeContext->normals != NULL && g_collNormalMode != 0);
            }
        } else if (h != NULL && t < h->t) {
            h->t = t;
            h->normal = normal;
            BIT_OF(h->flags, 0, 1) = (g_boxTreeContext->normals != NULL && g_collNormalMode != 0);
        }
        return 1;
    }
    return 0;
}


/* rows a times b: out[i] = a[i].x b[0] + a[i].y b[1] + a[i].z b[2] (+
   a[3].w b[3] for the last row), all four components (VU0) */
static inline void Mat_MulRows(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL_RIGID(out, a, b);
#else
    Vec4 r[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        {
            Vec4 t_;
            VEC4_SET(&t_, (a[i].x * b[0].x + a[i].y * b[1].x) + a[i].z * b[2].x, (a[i].x * b[0].y + a[i].y * b[1].y) + a[i].z * b[2].y, (a[i].x * b[0].z + a[i].y * b[1].z) + a[i].z * b[2].z, (a[i].x * b[0].w + a[i].y * b[1].w) + a[i].z * b[2].w);
            r[i] = t_;
        }
    }
    r[3].x += a[3].w * b[3].x;
    r[3].y += a[3].w * b[3].y;
    r[3].z += a[3].w * b[3].z;
    r[3].w += a[3].w * b[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* a node's box as Vec4s (w 1) */
static inline void Node_Box(const BoxTreeNode *bn, Vec4 *center, Vec4 *half)
{
    center->x = bn->center[0];
    center->y = bn->center[1];
    center->z = bn->center[2];
    center->w = 1.0f;
    half->x = bn->half[0];
    half->y = bn->half[1];
    half->z = bn->half[2];
    half->w = 1.0f;
}

/* a x b per component, w 1 (inlined) */
static inline V4 V4_MulV(const V4 &a, const V4 &b)
{
    return V4(a.x * b.x, a.y * b.y, a.z * b.z, 1.0f);
}

/* |v| per component (VU0's vabs) on a copy, in place (inlined) */
static inline V4 V4_AbsCopy(const V4 &v)
{
    V4 r = v;

    __asm__ __volatile__("lqc2 $vf4, 0(%0)\n" "vabs.xyz $vf6, $vf4\n" "sqc2 $vf6, 0(%0)\n"
                         : : "r"(&r) : "memory");
    return r;
}

/* |v| per component (VU0's vabs) in place (inlined) */
static inline V4 V4_AbsIn(V4 &v)
{
    __asm__ __volatile__("lqc2 $vf4, 0(%0)
" "vabs.xyz $vf6, $vf4
" "sqc2 $vf6, 0(%0)
"
                         : : "r"(&v) : "memory");
    return v;
}

/* x + y + z of a copy (inlined) */
static inline float V4_Sum3V(V4 v)
{
    return v.x + v.y + v.z;
}

/* x + y + z (inlined) */
static inline float V4_Sum3(const V4 &v)
{
    return v.x + v.y + v.z;
}

/* the three corners into the space of m (points) and the normal (a
   direction; its w 2, as the original), one VU0 sequence */
#ifdef __MWERKS__
#define VU0_APPLY_TRI(t0, t1, t2, tn, v0, v1, v2, n, m) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%8)\n" \
    "lqc2 $vf5, 16(%8)\n" \
    "lqc2 $vf6, 32(%8)\n" \
    "lqc2 $vf7, 48(%8)\n" \
    "lqc2 $vf8, 0(%3)\n" \
    "lqc2 $vf9, 0(%4)\n" \
    "lqc2 $vf10, 0(%5)\n" \
    "lqc2 $vf11, 0(%7)\n" \
    "vmulw.w $vf12, $vf0, $vf0w\n" \
    "vmulax.xyz $ACC, $vf4, $vf8x\n" \
    "vmadday.xyz $ACC, $vf5, $vf8y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf8z\n" \
    "vadd.xyz $vf12, $vf12, $vf7\n" \
    "sqc2 $vf12, 0(%0)\n" \
    "vmulax.xyz $ACC, $vf4, $vf9x\n" \
    "vmadday.xyz $ACC, $vf5, $vf9y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf9z\n" \
    "vadd.xyz $vf12, $vf12, $vf7\n" \
    "sqc2 $vf12, 0(%1)\n" \
    "vmulax.xyz $ACC, $vf4, $vf10x\n" \
    "vmadday.xyz $ACC, $vf5, $vf10y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf10z\n" \
    "vadd.xyz $vf12, $vf12, $vf7\n" \
    "sqc2 $vf12, 0(%2)\n" \
    "vmulax.xyz $ACC, $vf4, $vf11x\n" \
    "vmadday.xyz $ACC, $vf5, $vf11y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf11z\n" \
    "vadd.wxyz $vf12, $vf12, $vf0\n" \
    "sqc2 $vf12, 0(%6)\n" \
        : : "r"(t0), "r"(t1), "r"(t2), "r"(v0), "r"(v1), "r"(v2), "r"(tn), "r"(n), "r"(m) \
        : "memory")
#endif

/* the edge axis a x e for one of the three edges (written out per case) */
#define SEP_EDGE_X(e) l->y = -(e).z; l->z = (e).y
#define SEP_EDGE_Y(e) l->x = (e).z; l->z = -(e).x
#define SEP_EDGE_Z(e) l->x = -(e).y; l->y = (e).x

/* the triangle (in tree B's space; m: B to A) against the box center +-
   half (tree A's): separating axes from the triangle's normal, the box's
   axes and the edges crossed with them, those written over s_sepAxes two
   components each, the third left from before (as the original), and only
   the third edge normalized (an inline of the tree walks; its statics are
   shared, each its own guarded vector) */
static inline s32 Tri_BoxHit(const V4 &center, const V4 &half, const BoxTreeTri *tri,
                             const Vec4 *m)
{
    static V4 s_tv0;                  /* 0x004626f0, guarded */
    static V4 s_tv1;                  /* 0x00462700, guarded */
    static V4 s_tv2;                  /* 0x00462710, guarded */
    static V4 s_tn;                     /* 0x00462720 guarded */
    static V4 s_v0;                  /* 0x00462730, guarded */
    static V4 s_v1;                  /* 0x00462740, guarded */
    static V4 s_v2;                  /* 0x00462750, guarded */
    static V4 s_e0;                  /* 0x00462760, guarded */
    static V4 s_e1;                  /* 0x00462770, guarded */
    static V4 s_e2;                  /* 0x00462780, guarded */
    const BoxTreeTri *t = tri;
    V4N n(t->normal);
    V4 *l;
    float r, p0, p1, p2;
    s32 i;

    Tri_Corners3(s_v0, s_v1, s_v2, t);
    VU0_APPLY_TRI(&s_tv0, &s_tv1, &s_tv2, &s_tn, &s_v0, &s_v1, &s_v2, &n, m);
    V4 d = s_tv0 - center;

    for (l = (V4 *)s_sepAxes, i = 0; i < 13; l++, i++) {
        switch (i) {
        case 0:
            *l = s_tn;
            break;
        case 1:
            *l = *(const V4 *)&s_axisX;
            break;
        case 2:
            *l = *(const V4 *)&s_axisY;
            break;
        case 3:
            *l = *(const V4 *)&s_axisZ;
            break;
        case 4:
            SEP_EDGE_X(s_e0);
            break;
        case 5:
            SEP_EDGE_Y(s_e0);
            break;
        case 6:
            SEP_EDGE_Z(s_e0);
            break;
        case 7:
            SEP_EDGE_X(s_e1);
            break;
        case 8:
            SEP_EDGE_Y(s_e1);
            break;
        case 9:
            SEP_EDGE_Z(s_e1);
            break;
        case 10:
            s_e2.SetNormalized(s_tv2 - s_tv1);
            SEP_EDGE_X(s_e2);
            break;
        case 11:
            SEP_EDGE_Y(s_e2);
            break;
        case 12:
            SEP_EDGE_Z(s_e2);
            break;
        }
        V4 a = V4_MulV(*l, half);

        V4_AbsIn(a);
        r = a.x + a.y + a.z;
        if (i == 0) {
            p0 = FABSF(V4_Dot(d, *l));
            if (p0 <= r) {
                s_e0 = s_tv0 - s_tv1;
                s_e1 = s_tv0 - s_tv2;
            } else {
                goto fail;
            }
        } else {
            p0 = V4_Dot(d, *l);
            p1 = V4_Dot(s_e0, *l);
            p2 = V4_Dot(s_e1, *l);
            float q1 = p0 - p1;
            float q2 = p0 - p2;
            if (r < FMIN(p0, FMIN(q1, q2)))
                goto fail;
            if (!(-r <= FMAX(p0, FMAX(q1, q2))))
                goto fail;
        }
    }
    return 1;
fail:
    return 0;
}

/* the triangle of a leaf node (inlined) */
static inline const BoxTreeTri *Tree_LeafTri(const BoxTree *tree, u32 node)
{
    return &tree->tris[node & 0x7fff];
}

/* 0x0010adc0 (2612 B) the tree-tree walk's node-leaf pair: tree A's node
   a against tree B's triangle b moved into A's space (Tri_BoxHit), or
   tree A's segment a against tree B's node b */
s32 BBT_NodeLeafHit(u16 a, u16 b)
{
    u16 ia = a;

    if (ia & BOXTREE_LEAF) {
        const Vec4 *seg = (const Vec4 *)s_treeA->tris + (ia & 0x7fff) * 2;
        const BoxTree *tree = s_treeB;
        u16 ib = b;
        const BoxTreeNode *bn = &tree->nodes[ib];

        return Box_SegmentHit2((const Vec4 *)bn->center, (const Vec4 *)bn->half, &seg[0], &seg[1],
                               s_aToB);
    } else {
        u16 ib = b;
        V4 center(V4_UNSET), half(V4_UNSET);

        Node_Box(&s_treeA->nodes[ia], &center, &half);
        const BoxTree *tree = s_treeB;
        return Tri_BoxHit(center, half, Tree_LeafTri(tree, ib), s_bToA);
    }
}

/* 0x0010b800 (2356 B) the tree-tree walk's leaf pair: tree A's segment a
   against tree B's triangle b, into g_collisionHit (key a) - only when the
   test is of segments against a mesh (s_treeTestMode 1) */
s32 BBT_LeafLeafHit(u16 a, u16 b)
{
    switch (s_treeTestMode) {
    case 0:
        break;
    case 1: {
        u16 ib = b;
        const BoxTreeTri *tri = Tree_LeafTri(s_treeB, ib);
        V4 seg[2];
        u16 ia = a;
        const V4 *sa = (const V4 *)s_treeA->tris + (ia & 0x7fff) * 2;

        seg[0] = V4(sa[0]);
        seg[1] = V4(sa[1]);
        return Seg_TriHit(seg, a, tri, s_aToB);
    }
    }
    return 0;
}

/* 0x0010c140 (684 B) tree A from node a against tree B from node b: two
   nodes' boxes (A's moved into B's space) by Box_BoxHitSpr, then into the
   one of the larger volume; a node and a leaf by BBT_NodeLeafHit, then
   into the node; two leaves by BBT_LeafLeafHit. Nonzero on a hit (both
   children are always walked) */
s32 BBT_TreeTreeWalk(u16 a, u16 b)
{
    const BoxTreeNode *na, *nb;
    Vec4 ca, ha, cb, hb;
    s32 hit;
    s32 leaf;
    s32 la = a & (leaf = BOXTREE_LEAF), lb = b & leaf;

    if (la && lb)
        return BBT_LeafLeafHit(a, b);
    if (la || lb) {
        if (BBT_NodeLeafHit(a, b)) {
            if (la) {
                hit = 0;
                nb = &((__typeof__(s_treeB->nodes[0]) *)s_treeB->nodes)[b];
                if (BBT_TreeTreeWalk(a, nb->left))
                    hit = 1;
                if (BBT_TreeTreeWalk(a, nb->right))
                    hit = 1;
                return hit;
            } else {
                hit = 0;
                na = &((__typeof__(s_treeA->nodes[0]) *)s_treeA->nodes)[a];
                if (BBT_TreeTreeWalk(na->left, b))
                    hit = 1;
                if (BBT_TreeTreeWalk(na->right, b))
                    hit = 1;
                return hit;
            }
        }
    } else {
        na = &s_treeA->nodes[a];
        nb = &((__typeof__(s_treeB->nodes[0]) *)s_treeB->nodes)[b];
        Node_Box(na, &ca, &ha);
        Node_Box(nb, &cb, &hb);
        if (Box_BoxHitSpr(&cb, &hb, &ca, &ha, s_aToB)) {
            hit = 0;
            if (na->volume > nb->volume) {
                if (BBT_TreeTreeWalk(na->left, b))
                    hit = 1;
                if (BBT_TreeTreeWalk(na->right, b))
                    hit = 1;
            } else {
                if (BBT_TreeTreeWalk(a, nb->left))
                    hit = 1;
                if (BBT_TreeTreeWalk(a, nb->right))
                    hit = 1;
            }
            return hit;
        }
    }
    return 0;
}

/* |v| per component (x, y, z; VU0's vabs), by value: a defaulted result
   (inlined) */
static inline Vec4 Vec4_AbsV(const Vec4 &v)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
#ifdef __MWERKS__
    __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "vabs.xyz $vf6, $vf4\n" "sqc2 $vf6, 0(%0)\n"
                         : : "r"(&r), "r"(&v) : "memory");
#else
    r.x = FABSF(v.x);
    r.y = FABSF(v.y);
    r.z = FABSF(v.z);
#endif
    return r;
}

/* a scratchpad vector */
#define SPR_V4(n)               (*(V4 *)(0x70000000 + (n) * 0x10))

/* 0x0010c3f0 (764 B) the segments' tree A (from node a, placed by mA)
   against the mesh tree B (from b, placed by mB; mesh its vertices):
   s_bToA and s_aToB set, A's rotation in B's space and its absolute
   values put in the scratchpad for Box_BoxHitSpr, then walked */
s32 BoxTree_TreeHit(u16 a, u16 b, const BoxTree *treeA, const BoxTree *treeB, const Vec4 *mA,
                    const Vec4 *mB, s32 mode, BoxTreeMesh *mesh)
{
    g_boxTreeContext = mesh;
    s_treeTestMode = mode;
    VU0_MATCOPY(s_bToA, mA);
    Mat_InvertRigid(s_bToA, s_bToA);
    Mat_MulRows(s_bToA, mB, s_bToA);
    VU0_MATCOPY(s_aToB, mB);
    Mat_InvertRigid(s_aToB, s_aToB);
    Mat_MulRows(s_aToB, mA, s_aToB);
    s_treeA = treeA;
    s_treeB = treeB;
    V4 *r0 = &SPR_V4(0);
    V4 *r1 = &SPR_V4(1);
    V4 *r2 = &SPR_V4(2);
    V4 *b0 = &SPR_V4(3);
    V4 *b1 = &SPR_V4(4);
    V4 *b2 = &SPR_V4(5);
    *r0 = V4(s_aToB[0].x, s_aToB[0].y, s_aToB[0].z, 1.0f);
    *r1 = V4(s_aToB[1].x, s_aToB[1].y, s_aToB[1].z, 1.0f);
    *r2 = V4(s_aToB[2].x, s_aToB[2].y, s_aToB[2].z, 1.0f);
    *b0 = V4_AbsOf(*r0);
    *b1 = V4_AbsOf(*r1);
    *b2 = V4_AbsOf(*r2);
    return BBT_TreeTreeWalk(a, b);
}

/* 0x0010c6f0 (236 B) Box_BoxHitSpr for the boxes cA +- hA placed by mA and
   cB +- hB placed by mB (B moved into A's space; the scratchpad's
   rotation is not set here - the last tree test's, as the original) */
s32 Box_BoxHitMats(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, Vec4 *cB, const Vec4 *hB,
                   const Vec4 *mB)
{
    VU0_MATCOPY(s_bToA, mA);
    Mat_InvertRigid(s_bToA, s_bToA);
    Mat_MulRows(s_bToA, mB, s_bToA);
    return Box_BoxHitSpr(cA, hA, cB, hB, s_bToA);
}


/* the corners' normals, the same way (packed: / 32767) */
static inline void Tri_CornerNormals(V4 &vn0, V4 &vn1, V4 &vn2, const BoxTreeTri *tri)
{
    const BoxTreeMesh *mesh = g_boxTreeContext;

    if (mesh->packed != 0) {
        const s16 *ps = (const s16 *)mesh->normals;

        vn0 = V4N(ps + tri->v[0] * 3);
        vn1 = V4N(ps + tri->v[1] * 3);
        vn2 = V4N(ps + tri->v[2] * 3);
    } else {
        const float *pf = (const float *)mesh->normals;
        const float *q;

        q = pf + tri->v[0] * 3;
        vn0.x = q[0];
        vn0.y = q[1];
        vn0.z = q[2];
        vn0.w = 1.0f;
        q = pf + tri->v[1] * 3;
        vn1.x = q[0];
        vn1.y = q[1];
        vn1.z = q[2];
        vn1.w = 1.0f;
        const float *q3 = pf + tri->v[2] * 3;
        vn2.x = q3[0];
        vn2.y = q3[1];
        vn2.z = q3[2];
        vn2.w = 1.0f;
    }
}

/* (normal mode 1) an edge a .. b spans c: not when flat, both ends count */
#define EDGE_HOLDS(a, b, c) \
    ((a) != (b) && (((a) <= (c) && (b) >= (c)) || ((a) >= (c) && (b) <= (c))))

/* (normal mode 2) no flat test, the far end does not count */
#define EDGE_HOLDS_OPEN(a, b, c) \
    (((a) <= (c) && (b) > (c)) || ((a) >= (c) && (b) < (c)))

/* the edges of v whose span on A holds the hit (HOLDS: the test): ev[c],
   ev[c + 1] their ends, en[c], en[c + 1] the ends' normals. When all three
   edges hold it the third pair's normals land on the first pair's ends (en
   is four long, as the original) */
#define TRI_EDGES_ON(HOLDS, A) \
    if (HOLDS(v0.A, v1.A, point->A)) { \
        ev[c] = &v0; \
        ev[c + 1] = &v1; \
        en[c] = &vn0; \
        en[c + 1] = &vn1; \
        c += 2; \
    } \
    if (HOLDS(v1.A, v2.A, point->A)) { \
        ev[c] = &v1; \
        ev[c + 1] = &v2; \
        en[c] = &vn1; \
        en[c + 1] = &vn2; \
        c += 2; \
    } \
    if (HOLDS(v2.A, v0.A, point->A)) { \
        ev[c] = &v2; \
        ev[c + 1] = &v0; \
        en[c] = &vn2; \
        en[c + 1] = &vn0; \
        c += 2; \
    }

/* (normal mode 1) along A: the two spanning edges lerped at the hit, then
   the two edge points' normals lerped on O or y, whichever the normal is
   less across */
#define TRI_LERP_ON(A, O) \
    TRI_EDGES_ON(EDGE_HOLDS, A) \
    for (c = 0, j = 0, k = 0; k < 2; c += 2, j++, k++) { \
        float d_ = ev[c + 1]->A - ev[c]->A, f = (point->A - ev[c]->A) / d_; \
        pts[j] = *ev[c + 1] * f + *ev[c] * (1.0f - f); \
        nrm[j] = *en[c + 1] * f + *en[c] * (1.0f - f); \
    } \
    if (FABSF(n.y) > FABSF(n.O)) { \
        float d_ = pts[1].O - pts[0].O, f = (point->O - pts[0].O) / d_; \
        *(V4 *)normal = nrm[1] * f + nrm[0] * (1.0f - f); \
        Vec4_Normalize(normal); \
    } else { \
        float d_ = pts[1].y - pts[0].y, f = (point->y - pts[0].y) / d_; \
        *(V4 *)normal = nrm[1] * f + nrm[0] * (1.0f - f); \
        Vec4_Normalize(normal); \
    }

/* (normal mode 1) the hit's normal lerped from the corners' (inlined) */
static inline void Tri_LerpNormal(Vec4 *normal, V4 &v0, V4 &v1, V4 &v2, V4 &vn0, V4 &vn1, V4 &vn2, const V4 &n,
                                  const Vec4 *point)
{
    V4 *ev[4], *en[4];
    V4 nrm[2], pts[2];
    s32 c = 0, j, k;

    if (FABSF(n.x) > FABSF(n.z)) {
        TRI_LERP_ON(z, x)
    } else {
        TRI_LERP_ON(x, z)
    }
}

/* (normal mode 2) the mean of a and b mirrored about n, m = 2 (n . m) n - m,
   and the curve (a + f m) + f (f b) */
#define TRI_BEND(out, a, b, na, nb, f) \
    { \
        V4 m = ((na) + (nb)) * 0.5f; \
 \
        m = n * (2.0f * Dot3(&n, &m)) - m; \
        out = ((a) + m * (f)) + ((b) * (f)) * (f); \
    }

/* (normal mode 2) along A as mode 1, the normals bent: the edge's end (not
   its normal) twice, as the original */
#define TRI_BEND_ON(A, O) \
    TRI_EDGES_ON(EDGE_HOLDS_OPEN, A) \
    for (c = 0, j = 0, k = 0; k < 2; c += 2, j++, k++) { \
        float d_ = ev[c + 1]->A - ev[c]->A, f = (point->A - ev[c]->A) / d_; \
        { \
            V4 m = (*en[c] + *en[c + 1]) * 0.5f; \
 \
            m = n * (2.0f * Dot3(&n, &m)) - m; \
            pts[j] = *ev[c + 1] * f + *ev[c] * (1.0f - f); \
            nrm[j] = (*ev[c + 1] + m * f) + (*ev[c + 1] * f) * f; \
        } \
    } \
    if (FABSF(n.y) > FABSF(n.O)) { \
        float d_ = pts[1].O - pts[0].O, f = (point->O - pts[0].O) / d_; \
        TRI_BEND(*(V4 *)normal, nrm[0], nrm[1], nrm[0], nrm[1], f) \
        Vec4_Normalize(normal); \
    } else { \
        float d_ = pts[1].y - pts[0].y, f = (point->y - pts[0].y) / d_; \
        TRI_BEND(*(V4 *)normal, nrm[0], nrm[1], nrm[0], nrm[1], f) \
        Vec4_Normalize(normal); \
    }

/* (normal mode 2) the hit's normal bent from the corners' (inlined) */
static inline void Tri_BendNormal(Vec4 *normal, const V4 &v0, const V4 &v1, const V4 &v2, const V4 &vn0, const V4 &vn1, const V4 &vn2, const V4 &n,
                                  const Vec4 *point)
{
    const V4 *ev[4], *en[4];
    V4 nrm[2], pts[2];
    s32 c = 0, j, k;

    if (FABSF(n.x) > FABSF(n.z)) {
        TRI_BEND_ON(z, x)
    } else {
        TRI_BEND_ON(x, z)
    }
}

/* |v| (inlined) */
static inline float V4_Length(const V4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* p (on the triangle's plane) inside it: on the inner side of each edge,
   seen from the second corner, then from the third (inlined; the normal
   and the corners are read again) */
static inline s32 Tri_HoldsV(const BoxTreeTri *tri, const V4 &p)
{
    V4 e, f, r;
    V4N n(tri->normal);
    V4 c0, c1, c2;

    Tri_Corners3(c0, c1, c2, tri);
    e = c2 - c1;
    f = c0 - c1;
    r = p - c1;
    V4M c;

    c.SetCross(e, r);
    if (V4_Dot(n, c) < 0.0f)
        return 0;
    c.SetCross(r, f);
    if (V4_Dot(n, c) < 0.0f)
        return 0;
    e = c0 - c2;
    f = c1 - c2;
    r = p - c2;
    c.SetCross(e, r);
    if (V4_Dot(n, c) < 0.0f)
        return 0;
    c.SetCross(r, f);
    if (V4_Dot(n, c) < 0.0f)
        return 0;
    return 1;
}

/* *self = *o, one and two inlines deep (a vector's copy constructor) */
static inline void V4_CopyTo(Vec4 *self, const Vec4 *o)
{
    VEC4_COPY_CTOR(self, o);
}

static inline void V4_CopyTo2(Vec4 *self, const Vec4 *o)
{
    V4_CopyTo(self, o);
}

/* |v| one inline deeper (the edges' distances: their slots after the vectors') */
static inline float Seg_LenD(const V4 &v)
{
    return V4_Length(v);
}

/* a . b, a left in vf4 for the next product (inlined) */
static inline float V4_DotTo(const V4 &n, const V4 &v)
{
    float r;

    VU0_DOT3_TO(r, &n, &v);
    return r;
}

/* v . v with v already in vf4 (VU0) */
#ifdef __MWERKS__
#define VU0_LENSQ_NEXT(r, v) \
    __asm__ __volatile__( \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(r) : : "$2")
#else
#define VU0_LENSQ_NEXT(r, v) ((r) = VU0_DOT3((v), (v)))
#endif

/* the square of the length of v, which the last product left in vf4 */
static inline float V4_LenSqNext(const V4 &v)
{
    float r;

    VU0_LENSQ_NEXT(r, &v);
    return r;
}

/* t in 0 .. 1 */
static inline float Seg_Clamp(float t)
{
    t = FMIN(t, 1.0f);
    t = FMAX(t, 0.0f);
    return t;
}

/* the distance from p to the edge a .. b: to its nearest point on it */
static inline float Sphere_EdgeDistance(const V4 &p, const V4 &a, const V4 &b)
{
    float ew, ee, t;
    V4 e = b - a;

    ew = V4_DotTo(e, p - a);
    ee = V4_LenSqNext(e);
    t = Seg_Clamp(ew / ee);
    return Seg_LenD(p - (e * t + a));
}

/* (the sphere walk) the sphere p against a leaf's triangle, written for each
   record (inlined twice): within radius of the plane (its front with
   record), and inside the triangle or within radius of an edge; with
   record a nearer hit (or the first) is kept in g_collisionHit, a farther
   one is no hit */
static inline s32 Sphere_TriHit(const Vec4 *p, const BoxTreeTri *tri, const Vec4 *m, float radius,
                                s32 record)
{
    const BoxTreeTri *t = tri;
    V4 pl(V4_UNSET);

    Vec4 *ps = &pl;

    V4_CopyTo2(ps, p);
    s32 r = 0;

    V4_ToLocalTo(pl, *(const V4 *)ps, m);
    V4N n(t->normal);
    V4 v0, v1, v2;
    float d;

    Tri_Corners3(v0, v1, v2, t);
    d = V4_Dot(n, pl - v0);
    if (record) {
        if (d < 0.0f || !(d <= radius))
            return 0;
    } else {
        if (FABSF(d) > radius)
            return 0;
    }
    V4 q = pl - n * d;

    if (Tri_HoldsV(t, q)) {
        r = 1;
    } else {
        float dist;

        dist = Sphere_EdgeDistance(pl, v0, v1);
        if (FABSF(dist) < radius) {
            r = 1;
        } else {
            dist = Sphere_EdgeDistance(pl, v1, v2);
            if (FABSF(dist) < radius) {
                r = 1;
            } else {
                dist = Sphere_EdgeDistance(pl, v2, v0);
                if (FABSF(dist) < radius)
                    r = 1;
            }
        }
    }
    if (record && r) {
        SphereHit *h = (SphereHit *)g_collisionHit;

        if (h != NULL && h->count < h->max) {
            if (h->count == 0 || d < h->depth) {
                ((V4 &)h->normals[0]).SetNormalized(n);
                h->points[0] = q;
                h->depth = d;
                h->done[0] = 0;
                h->count = 1;
            } else {
                r = 0;
            }
        }
    }
    return r;
}

static inline s32 Sphere_TriHit0(const Vec4 *p, const BoxTreeTri *tri, const Vec4 *m, float radius,
                                s32 record)
{
    const BoxTreeTri *t = tri;
    V4 pl(V4_UNSET);

    Vec4 *ps = &pl;

    V4_CopyTo2(ps, p);
    s32 r;

    V4_ToLocalTo(pl, *(const V4 *)ps, m);
    V4N n(t->normal);
    V4 v0, v1, v2;
    float d;

    Tri_Corners3(v0, v1, v2, t);
    d = V4_Dot(n, pl - v0);
    if (record) {
        if (d < 0.0f || !(d <= radius))
            return 0;
    } else {
        if (FABSF(d) > radius)
            return 0;
    }
    V4 q = pl - n * d;

    if (Tri_HoldsV(t, q)) {
        r = 1;
    } else {
        float dist;

        dist = Sphere_EdgeDistance(pl, v0, v1);
        if (FABSF(dist) < radius) {
            r = 1;
        } else {
            dist = Sphere_EdgeDistance(pl, v1, v2);
            if (FABSF(dist) < radius) {
                r = 1;
            } else {
                dist = Sphere_EdgeDistance(pl, v2, v0);
                if (FABSF(dist) < radius)
                    r = 1;
                else
                    r = 0;
            }
        }
    }
    if (record && r) {
        SphereHit *h = (SphereHit *)g_collisionHit;

        if (h != NULL && h->count < h->max) {
            if (h->count == 0 || d < h->depth) {
                ((V4 &)h->normals[0]).SetNormalized(n);
                h->points[0] = q;
                h->depth = d;
                h->done[0] = 0;
                h->count = 1;
            } else {
                r = 0;
            }
        }
    }
    return r;
}

/* 0x0010c7e0 (7908 B) the sphere p of radius (r2 its square), brought
   into the tree's space by the inverse of the rigid m, against the tree
   from node down: nonzero on a hit (the first child's stops the search).
   A triangle is hit when the center is within radius of its plane (on
   its front only when record is set) and, projected on it, inside it, or
   within radius of an edge; with record, a hit nearer than the one kept
   (or the first) is kept in g_collisionHit when it wants one - a farther
   one is no hit (as the original) */
s32 BBT_SphereWalk(const Vec4 *p, u32 node, float radius, const BoxTree *tree, float r2,
                   const Vec4 *m, s32 record)
{
    s32 r;
    u32 n = node & 0xffff;

    if (n & BOXTREE_LEAF) {
        const BoxTreeTri *tri = Tree_LeafTri(tree, n);

        if (record)
            return Sphere_TriHit(p, tri, m, radius, 1);
        return Sphere_TriHit0(p, tri, m, radius, 0);
    } else {
        const BoxTreeNode *bn = &tree->nodes[n];
        Vec4 center, half;

        Node_Box(bn, &center, &half);
        if (Box_SphereHit(&center, &half, p, m, radius, r2)) {
            r = BBT_SphereWalk(p, bn->left, radius, tree, r2, m, record);
            if (r == 0)
                r = BBT_SphereWalk(p, bn->right, radius, tree, r2, m, record);
            return r;
        } else {
            return 0;
        }
    }
}

/* 0x0010e6d0 (16 B) BBT_SphereWalk on mesh */
s32 BoxTree_SphereHit(const Vec4 *p, u32 node, const BoxTree *tree, const Vec4 *m,
                      BoxTreeMesh *mesh, s32 record, float radius, float r2)
{
    g_boxTreeContext = mesh;
    return BBT_SphereWalk(p, node, radius, tree, r2, m, record);
}

/* 0x0010e6e0 (448 B) the sphere p of radius (r2 its square) against a
   segments' tree from node down (the segments brought into p's space by
   m): nonzero on a hit, the first child's stopping the search; unused is
   passed down only */
s32 BBT_SphereSegsWalk(const Vec4 *p, u16 node, float radius, const BoxTree *tree, float r2,
                       const Vec4 *m, void *unused)
{
    const BoxTreeNode *bn;
    const Vec4 *seg;
    Vec4 a, b, center, half;
    float t;
    s32 r;

    if (node & BOXTREE_LEAF) {
        seg = (const Vec4 *)tree->tris + (node & 0x7fff) * 2;
        Vec4_SetW1(&a);
        Vec4_SetW1(&b);
        Mat_Apply(&a, &seg[0], m, 1);
        Mat_Apply(&b, &seg[1], m, 1);
        return Sphere_SegmentHit(&a, &b, p, r2, &t);
    }
    bn = &tree->nodes[node];
    Node_Box(bn, &center, &half);
    if (!(!Box_SphereHit(&center, &half, p, m, radius, r2))) {
        r = BBT_SphereSegsWalk(p, bn->left, radius, tree, r2, m, unused);
        if (r == 0)
            r = BBT_SphereSegsWalk(p, bn->right, radius, tree, r2, m, unused);
        return r;
    }
    return 0;
}

/* a matrix as a block of four quadwords (its copy is one block move) */
typedef struct BBT_Mat4 {
    VecU        r[4];
} BBT_Mat4;

/* 0x0010e8a0 (3148 B) the box cA +- hA placed by mA against the mesh tree
   placed by mB, from node down (the tree brought into the box's space):
   node boxes by Box_BoxHitSpr (the scratchpad's rotation is the caller's),
   triangles by Tri_BoxHit; nonzero on a hit, the first child's stopping
   the search */
s32 BBT_BoxMeshWalk(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, u32 node,
                    const BoxTree *tree, const Vec4 *mB)
{
    u16 nd = node;
    s32 r;

    if (nd & BOXTREE_LEAF) {
        BBT_Mat4 toA = *(const BBT_Mat4 *)mA;

        Mat_InvertRigid((Vec4 *)&toA, (const Vec4 *)&toA);
        Mat_MulRows((Vec4 *)&toA, mB, (const Vec4 *)&toA);
        return Tri_BoxHit(*(const V4 *)cA, *(const V4 *)hA, Tree_LeafTri(tree, nd), (const Vec4 *)&toA);
    } else {
        BBT_Mat4 toA = *(const BBT_Mat4 *)mA;
        const BoxTreeNode *bn;
        Vec4 center, half;

        Mat_InvertRigid((Vec4 *)&toA, (const Vec4 *)&toA);
        Mat_MulRows((Vec4 *)&toA, mB, (const Vec4 *)&toA);
        bn = &tree->nodes[nd];
        Node_Box(bn, &center, &half);
        if (Box_BoxHitSpr(cA, hA, &center, &half, (const Vec4 *)&toA)) {
            r = BBT_BoxMeshWalk(cA, hA, mA, bn->left, tree, mB);
            if (r == 0)
                r = BBT_BoxMeshWalk(cA, hA, mA, bn->right, tree, mB);
            return r;
        }
    }
    return 0;
}

/* 0x0010f4f0 (12 B) BBT_BoxMeshWalk on mesh */
s32 BoxTree_BoxMeshHit(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, u32 node,
                       const BoxTree *tree, const Vec4 *mB, BoxTreeMesh *mesh)
{
    g_boxTreeContext = mesh;
    return BBT_BoxMeshWalk(cA, hA, mA, node, tree, mB);
}

/* 0x0010f500 (740 B) the box cA +- hA placed by mA against a segments'
   tree placed by mB, from node down: node boxes by Box_BoxHit, segments
   by Box_SegmentHit; nonzero on a hit, the first child's stopping the
   search */
s32 BBT_BoxSegsWalk(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, u16 node,
                    const BoxTree *tree, const Vec4 *mB)
{
    const BoxTreeNode *bn;
    const Vec4 *seg;
    VU0Mat toLeaf, toA;
    Vec4 center, half;
    s32 r;

    if (node & BOXTREE_LEAF) {
        toLeaf = *(const VU0Mat *)mA;
        Mat_InvertRigid((Vec4 *)&toLeaf, (const Vec4 *)&toLeaf);
        Mat_MulRows((Vec4 *)&toLeaf, mB, (const Vec4 *)&toLeaf);
        seg = (const Vec4 *)tree->tris + (node & 0x7fff) * 2;
        return Box_SegmentHit(cA, hA, &seg[0], &seg[1], (const Vec4 *)&toLeaf);
    }
    toA = *(const VU0Mat *)mA;
    Mat_InvertRigid((Vec4 *)&toA, (const Vec4 *)&toA);
    Mat_MulRows((Vec4 *)&toA, mB, (const Vec4 *)&toA);
    bn = &tree->nodes[node];
    Node_Box(bn, &center, &half);
    if (!(!Box_BoxHit(cA, hA, &center, &half, (const Vec4 *)&toA))) {
        r = BBT_BoxSegsWalk(cA, hA, mA, bn->left, tree, mB);
        if (r == 0)
            r = BBT_BoxSegsWalk(cA, hA, mA, bn->right, tree, mB);
        return r;
    }
    return 0;
}

/* a . b on xyz with a already in vf4 (the VU0_DOT3_TO before it loaded it) */
#ifdef __MWERKS__
#define VU0_DOT3_NEXT(r, b) \
    __asm__ __volatile__( \
    "lqc2 $vf5, 0(%1)\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(r) : "r"(b) : "$2")
#endif

/* This temporary is passed by value and copied with lq/sq. Align it
   here. Changing the shared Vec4 layout moves fields of the ray set. */
struct SegmentDirection : Vec4Diff {
    explicit SegmentDirection(const Vec4 *seg) : Vec4Diff(seg[1], seg[0]) { }
} __attribute__((aligned(16)));

/* v (taken by copy) rotated into the space of the rigid m (VU0, inlined) */
static inline void V4_ToLocalDirTo(V4 &out, SegmentDirection v, const Vec4 *m)
{
    V4 r;

    VU0_TOLOCALDIR(&r, &v, m);
    out = r;
}

static inline float V4_DotNext(const V4 &v)
{
    float r;

    VU0_DOT3_NEXT(r, &v);
    return r;
}

/* the distance between the segment a + s d and the edge p + t e (0 <= s,
   t <= 1): 0 when they are parallel, else that of the lines' nearest
   points when both lie on the pieces, the farther of two clamped
   projections otherwise. As the original: s and t come from the normals
   meant for the other line (n.d and n.e are ~0, so the pieces rarely hold
   them) and the projections are not divided by the lengths (inlined) */
static inline float Seg_EdgeDistanceV(const V4 &a, const V4 &d, const V4 &p, const V4 &e)
{
    V4D c;
    float s, t, d1, d2, xd, xa, xp, dd, dp, da;

    c.SetCross(d, e);
    if (c.x * c.x + c.y * c.y + c.z * c.z == 0.0f)
        return 0.0f;
    V4D n;

    n.SetCross(d, c);
    n.SetNormalized(n);
    xp = -V4_DotTo(n, p);
    xa = V4_DotNext(a);
    xd = V4_DotNext(d);
    s = -(xp + xa) / xd;
    n.SetCross(e, c);
    n.SetNormalized(n);
    da = -V4_DotTo(n, a);
    dp = V4_DotNext(p);
    dd = V4_DotNext(e);
    t = -(da + dp) / dd;
    if (s >= 0.0f && s <= 1.0f && t >= 0.0f && t <= 1.0f)
        return Seg_LenD((d * s + a) - (e * t + p));
    V4 sp = d * s + a;
    V4 tp = e * t + p;

    d1 = Seg_LenD((e * FMAX(FMIN(V4_Dot(sp - p, e), 1.0f), 0.0f) + p) - sp);
    d2 = Seg_LenD((d * FMAX(FMIN(V4_Dot(tp - a, d), 1.0f), 0.0f) + a) - tp);
    if (d1 > d2)
        return d1;
    return d2;
}

/* (the capsule walk) the capsule seg against a leaf's triangle (inlined):
   the segment's point nearest the plane within radius of it, projected
   inside the triangle, or an edge farther than radius from the segment (as
   the original) */
static inline s32 Capsule_TriHit(const Vec4 *seg, const BoxTreeTri *tri, const Vec4 *m,
                                 float radius)
{
    V4 a, dl;
    V4N n(tri->normal);
    V4 v0, v1, v2;
    float s, k, dd, dn;

    Tri_Corners3(v0, v1, v2, tri);
    V4_ToLocalTo(a, *(const V4 *)&seg[0], m);
    V4_ToLocalDirTo(dl, SegmentDirection(seg), m);
    VU0_DOT3_TO(dn, &n, &a);
    VU0_DOT3_NEXT(dd, &dl);
    s = -(tri->d + dn) / dd;
    s = FMIN(s, 1.0f);
    s = FMAX(s, 0.0f);
    V4 q;

    q = dl * s + a;
    k = V4_Dot(q - v0, n);
    if (FABSF(k) > radius)
        return 0;
    V4 q2 = q - n * k;

    if (Tri_HoldsV(tri, q2))
        return 1;
    V4 e = v1 - v0;

    if (radius < Seg_EdgeDistanceV(a, dl, v0, e))
        return 1;
    e = v2 - v1;
    if (radius < Seg_EdgeDistanceV(a, dl, v1, e))
        return 1;
    e = v0 - v2;
    if (radius < Seg_EdgeDistanceV(a, dl, v2, e))
        return 1;
    return 0;
}

/* 0x0010f7f0 (8432 B) the capsule seg[0] .. seg[1] of radius, brought into
   the tree's space by the inverse of the rigid m, against the tree from
   node down: nonzero on a hit (the first child's stops the search). A
   triangle is hit when the segment's point nearest its plane (clamped to
   the segment) is within radius of the plane and, projected on it, inside
   the triangle - or, as the original (the test is reversed), when that
   point is farther than radius from an edge; unused is passed down only */
s32 BBT_CapsuleWalk(const Vec4 *seg, u32 node, float radius, const BoxTree *tree, float unused,
                    const Vec4 *m)
{
    s32 r;
    u32 n = node & 0xffff;

    if (n & BOXTREE_LEAF)
        return Capsule_TriHit(seg, Tree_LeafTri(tree, n), m, radius);
    else {
        const BoxTreeNode *bn = &tree->nodes[n];
        Vec4 center, half;

        Node_Box(bn, &center, &half);
        if (Box_CapsuleHit(&center, &half, seg, m, radius, unused)) {
            r = BBT_CapsuleWalk(seg, bn->left, radius, tree, unused, m);
            if (r == 0)
                r = BBT_CapsuleWalk(seg, bn->right, radius, tree, unused, m);
            return r;
        } else {
            return 0;
        }
    }
}

/* 0x001118e0 (12 B) BBT_CapsuleWalk on mesh */
s32 BoxTree_CapsuleHit(const Vec4 *seg, u32 node, const BoxTree *tree, const Vec4 *m,
                       BoxTreeMesh *mesh, float radius, float unused)
{
    g_boxTreeContext = mesh;
    return BBT_CapsuleWalk(seg, node, radius, tree, unused, m);
}

/* 0x001118f0 (2452 B) the segment seg[0] .. seg[1], moved by m into the
   tree's space, against the tree from node down: 1 on a hit (each into
   g_collisionHit, key 0) */
s32 BBT_SegmentWalk(const Vec4 *seg, u32 node, const BoxTree *tree, const Vec4 *m)
{
    u16 nd = node;
    s32 r;

    if (nd & BOXTREE_LEAF)
        return Seg_TriHit(seg, 0, Tree_LeafTri(tree, nd), m);
    else {
        const BoxTreeNode *bn = &tree->nodes[nd];
        Vec4 center, half;

        Node_Box(bn, &center, &half);
        if (Box_SegmentHit(&center, &half, &seg[0], &seg[1], m)) {
            r = BBT_SegmentWalk(seg, bn->left, tree, m);
            if (BBT_SegmentWalk(seg, bn->right, tree, m))
                r = 1;
            return r;
        }
    }
    return 0;
}

/* 0x00112290 (12 B) BBT_SegmentWalk on mesh */
s32 BoxTree_SegmentHit(const Vec4 *seg, u32 node, const BoxTree *tree, const Vec4 *m,
                       BoxTreeMesh *mesh)
{
    g_boxTreeContext = mesh;
    return BBT_SegmentWalk(seg, node, tree, m);
}

/* a - b, b one of the by-value quadwords (inlined) */
static inline V4 V4_LessU(const V4 & a, const VecU & b)
{
    return V4(a.x - b.f[0], a.y - b.f[1], a.z - b.f[2], 1.0f);
}

/* 0x001122a0 (9756 B) the ray origin + s dir (0 <= s <= len) against a
   triangle of the test's mesh, from its front only: 1 on a hit. When t is
   given a hit counts only if nearer than *t (s / len; *t < 0: none yet),
   which it then becomes, with the point and the normal stored when given:
   the face's, or (mesh vertex normals and g_collNormalMode set) the
   vertex normals' blend at the point - along the two edges crossing the
   point's plane on one axis, then between them on another (the point is
   read back through point: it must be given then) */
inline s32 BBT_SegmentTri(float len, const BoxTreeTri *tri, VecU dir, VecU origin, Vec4 *point,
                   Vec4 *normal, float *t)
{
    static s32 s_unused = -1;           /* 0x00462790, guarded */
    V4 p, n, sq, e1, e2, v0, v1, v2;
    float dn, s, u, det, pa, e1a, pb, e2a, e1b, e2b, f;

    (void)s_unused;
    Tri_Corners3(v0, v1, v2, tri);
    e1 = v1 - v0;
    e2 = v2 - v0;
    VU0_Cross(&n, &e1, &e2);
    Vec4_Normalize(&n);
    dn = Dot3(&n, (const Vec4 *)&dir);
    if (!(dn < 0.0f) || len <= 0.0f)
        return 0;
    s = Dot3(&n, &V4_LessU(v0, origin)) / dn;
    if (s >= 0.0f && s <= len) {
        p = (const V4 &)origin + (const V4 &)dir * s;
        sq.x = n.x * n.x;
        sq.y = n.y * n.y;
        sq.z = n.z * n.z;

        /* inside: on the plane the normal is most across, p - v0 =
           (e1 + f (v2 - v1)) / u with u >= 1 and 0 <= f <= 1 */
        if (sq.x >= sq.y && sq.x >= sq.z) {     /* z, y */
            pa = p.z - v0.z;
            pb = p.y - v0.y;
            e1a = v1.z - v0.z;
            e1b = v1.y - v0.y;
            e2a = v2.z - v1.z;
            e2b = v2.y - v1.y;
        } else if (sq.y >= sq.z) {              /* x, z */
            pa = p.x - v0.x;
            pb = p.z - v0.z;
            e1a = v1.x - v0.x;
            e1b = v1.z - v0.z;
            e2a = v2.x - v1.x;
            e2b = v2.z - v1.z;
        } else {                                /* x, y */
            pa = p.x - v0.x;
            pb = p.y - v0.y;
            e1a = v1.x - v0.x;
            e1b = v1.y - v0.y;
            e2a = v2.x - v1.x;
            e2b = v2.y - v1.y;
        }
        det = pb * e2a - e2b * pa;
        if (det != 0.0f) {
            u = (e2a * e1b - e2b * e1a) / det;
            if (u >= 1.0f) {
                if (e2a * e2a > e2b * e2b)
                    f = (pa * u - e1a) / e2a;
                else
                    f = (pb * u - e1b) / e2b;
            } else {
                f = -1.0f;
            }
        } else {
            f = -1.0f;
        }
        if (f >= 0.0f && f <= 1.0f) {
            if (t != NULL) {
                s = s / len;
                if (s < *t || *t < 0.0f) {
                    *t = s;
                    if (point != NULL)
                        *(V4 *)point = p;
                    if (normal != NULL) {
                        if (g_boxTreeContext->normals == NULL || g_collNormalMode == 0) {
                            *(V4 *)normal = n;
                        } else {
                            V4 vn0, vn1, vn2;

                            Tri_CornerNormals(vn0, vn1, vn2, tri);
                            if (g_collNormalMode == 1)
                                Tri_LerpNormal(normal, v0, v1, v2, vn0, vn1, vn2, n, point);
                            else
                                Tri_BendNormal(normal, v0, v1, v2, vn0, vn1, vn2, n, point);
                        }
                    }
                }
            }
            return 1;
        } else {
            return 0;
        }
    }
    return 0;
}

/* the ray org + t dir (0 <= t <= len) crosses the box's A face toward it and
   meets the box there on B and C (written out per axis) */
#define RAY_SLAB(A, B, C) \
    f = (off.A > 0.0f) ? -org->A - half.A : half.A - org->A; \
    t = (dir->A != 0.0f) ? (center.A + f) / dir->A : -1.0f; \
    if (t >= 0.0f && t <= *len && FABSF((org->B + t * dir->B) - center.B) <= half.B && \
        FABSF((org->C + t * dir->C) - center.C) <= half.C) \
        hit = 1;

/* a - b of plain vectors (inlined) */
static inline V4 V4_Between(const Vec4 &a, const Vec4 &b)
{
    return V4(a.x - b.x, a.y - b.y, a.z - b.z, 1.0f);
}

/* 0x001148c0 (12132 B) a DynamicRayCollisionObject's rays (in the tree's
   space: localOrigins, localDirs, lengths) against the tree from node
   down, those live (NULL: all; the mask is copied) only. A node is
   entered when its box grown by the rays' radius holds their center and
   a live ray meets the box itself - the rays before that one are dropped
   for the children. A leaf's hits go per ray into out (hits, dists,
   points, normals; segCount counts them), the nearest into its t, normal,
   point and push-out (field_40: what is left of the ray, unscaled, along
   the normal). 1 */
s32 BBT_RaysWalk(RaysCollision *rays, u32 node, const BoxTree *tree, CollisionHit *out,
                 s32 a4, const s32 *live)
{
    V4 unused, off, absOff;
    static s32 s_unused = -1;           /* 0x00462798, guarded */
    s32 mask[256];
    const Vec4 *dir, *org;
    const float *len;
    s32 *m;
    s32 n, i, hit;

    (void)s_unused;
    n = rays->count;
    if (live == NULL)
        memset(mask, 0xff, n * 4);
    else
        memcpy(mask, live, n * 4);
    u32 idx = node & 0xffff;
    if (idx & BOXTREE_LEAF) {
        /* a leaf: each live ray against the triangle */
        const BoxTreeTri *tri = Tree_LeafTri(tree, idx);
        s32 *hits;
        Vec4 *pt;
        Vec4 *nm;
        float *dist;
        s32 *segs;

        dir = rays->localDirs;
        org = rays->localOrigins;
        len = rays->lengths;
        m = mask;
        pt = out->points;
        nm = out->normals;
        dist = out->dists;
        segs = &out->segCount;
        hits = out->hits;
        for (i = 0; i < n; dir++, org++, len++, pt++, nm++, dist++, hits++, m++, i++) {
            if (*m != 0 &&
                BBT_SegmentTri(*len, tri, *(const VecU *)dir, *(const VecU *)org, pt, nm, dist)) {
                {                               /* (a check of the mask, left empty) */
                    s32 d_;

                    if (*m != 0)
                        d_ = 0;
                }
                *hits = 1;
                (*segs)++;
                if (*dist < out->t) {
                    out->t = *dist;
                    out->normal = *nm;
                    out->point = *pt;
                    *(V4 *)&out->field_40 = *(const V4 *)nm *
                        V4_Dot(*(const V4 *)dir * (1.0f - *dist), *(const V4 *)nm);
                }
            }
        }
    } else {
        /* a node: entered when its box grown by the radius holds the rays'
           center and a live ray meets the box */
        const BoxTreeNode *bn = &tree->nodes[idx];
        Vec4 center, half;

        Node_Box(bn, &center, &half);
        float f, t;

        hit = 0;
        off = *(const V4 *)&center - *(const V4 *)&rays->localCenter;
        if (FABSF(off.x) <= half.x + rays->radius && FABSF(off.y) <= half.y + rays->radius &&
            FABSF(off.z) <= half.z + rays->radius) {
            dir = rays->localDirs;
            org = rays->localOrigins;
            len = rays->lengths;
            m = mask;
            for (i = 0; i < n; ) {
                if (*m != 0) {
                    off = V4_Between(center, *org);
                    absOff.x = FABSF(off.x);
                    absOff.y = FABSF(off.y);
                    absOff.z = FABSF(off.z);
                    if (absOff.x <= half.x && absOff.y <= half.y && absOff.z <= half.z) {
                        hit = 1;
                    } else {
                        RAY_SLAB(x, y, z)
                        else {
                            RAY_SLAB(z, y, x)
                            else {
                                RAY_SLAB(y, z, x)
                            }
                        }
                    }
                }
                if (hit) {
                    {
                    s32 d_;

                    if (*m != 0)
                        d_ = 0;
                }
                    i = n;
                    BBT_RaysWalk(rays, bn->left, tree, out, a4, mask);
                    BBT_RaysWalk(rays, bn->right, tree, out, a4, mask);
                } else {
                    *m = 0;
                    m++;
                    i++;
                    dir++;
                    org++;
                    len++;
                }
            }
        }
    }
    return 1;
}

/* 0x00117830 (24 B) BBT_RaysWalk on mesh, all rays live */
s32 BoxTree_RaysHit(CollisionObject *rays, u32 node, const BoxTree *tree, BoxTreeMesh *mesh,
                    CollisionHit *out, s32 a5)
{
    g_boxTreeContext = mesh;
    return BBT_RaysWalk((RaysCollision *)rays, node, tree, out, a5, NULL);
}

/* ======================================================= the building */

/* 0x00117850 (664 B) tris split by their centroids against split on axis
   (beyond: left); 0, with the halves of the list instead, when one side
   would be empty */
s32 BBT_PartitionTris(float split, BuildTri *tris, BuildTri *left, BuildTri *right, s32 count,
                      s32 *nl, s32 *nr, s32 axis)
{
    s32 beyond = 0;
    s32 j;

    *nl = 0;
    *nr = 0;
    for (j = 0; j < count; j++) {
        switch (axis) {
        case 0:
            beyond =tris[j].centroid.x > split;
            break;
        case 1:
            beyond =tris[j].centroid.y > split;
            break;
        case 2:
            beyond =tris[j].centroid.z > split;
            break;
        }
        if (beyond) {
            BuildTri_Copy(&left[*nl], &tris[j]);
            (*nl)++;
        } else {
            BuildTri_Copy(&right[*nr], &tris[j]);
            (*nr)++;
        }
    }
    if (!(*nr != 0 && *nl != 0)) {
        *nl = count / 2;
        *nr = count - *nl;
        for (j = 0; j < *nl; j++)
            BuildTri_Copy(&left[j], &tris[j]);
        for (j = 0; j < *nr; j++)
            BuildTri_Copy(&right[j], &tris[j + *nl]);
        return 0;
    }
    return 1;
}

/* 0x00117af0 (512 B) boxes (min, max pairs) split by their centers; 0,
   with only the halves' counts, when one side would be empty */
s32 BBT_PartitionBoxes(const Vec4 *boxes, float split, const Vec4 *centers, Vec4 *leftBoxes,
                       Vec4 *rightBoxes, Vec4 *leftCenters, Vec4 *rightCenters, s32 count,
                       s32 *nl, s32 *nr, s32 axis)
{
    u8 beyond;
    s32 i;

    *nl = 0;
    *nr = 0;
    for (i = 0; i < count; i++) {
        switch (axis) {
        case 0:
            beyond = centers[i].x > split;
            break;
        case 1:
            beyond = centers[i].y > split;
            break;
        case 2:
            beyond = centers[i].z > split;
            break;
        }
        if (beyond) {
            leftBoxes[*nl * 2] = boxes[i * 2];
            leftBoxes[*nl * 2 + 1] = (&boxes[i * 2])[1];
            leftCenters[*nl] = centers[i];
            (*nl)++;
        } else {
            rightBoxes[*nr * 2] = boxes[i * 2];
            rightBoxes[*nr * 2 + 1] = (&boxes[i * 2])[1];
            rightCenters[*nr] = centers[i];
            (*nr)++;
        }
    }
    if (*nr == 0 || *nl == 0) {
        *nl = count / 2;
        *nr = count - *nl;
        return 0;
    }
    return 1;
}

/* 0x00117cf0 (804 B) the box of n points (through m when given) */
void BBT_PointBounds(const Vec4 *pts, s32 n, Vec4 *center, Vec4 *half, float *volume,
                     float *radius, const Vec4 *m)
{
    Vec4 hi, lo, p;
    s32 i;

    Vec4_SetW1(&hi);
    Vec4_SetW1(&lo);
    hi = pts[0];
    lo = pts[0];
    for (i = 0; i < n; i++) {
        Vec4_SetW1(&p);
        p = pts[i];
        if (m != NULL)
            Mat_Apply(&p, &p, m, 1);
        Bounds_Add(&hi, &lo, &p);
    }
    BOUNDS_FINISH(&hi, &lo, center, half, volume, radius);
}

/* 0x00118020 (868 B) the box of n triangles' vertices */
void BBT_TriBounds(const BuildTri *tris, s32 n, const Vec4 *verts, Vec4 *center, Vec4 *half,
                   float *volume, float *radius, const Vec4 *m)
{
    Vec4 hi, lo, p;
    s32 i, j;

    Vec4_SetW1(&hi);
    Vec4_SetW1(&lo);
    hi = verts[tris[0].v[0]];
    lo = verts[tris[0].v[0]];
    for (i = 0; i < n; i++) {
        for (j = 0; j < 3; j++) {
            Vec4_SetW1(&p);
            p = verts[tris[i].v[j]];
            if (m != NULL)
                Mat_Apply(&p, &p, m, 1);
            Bounds_Add(&hi, &lo, &p);
        }
    }
    BOUNDS_FINISH(&hi, &lo, center, half, volume, radius);
}

/* 0x00118390 (68 B) the volume of n triangles' box */
float BBT_TriCost(const BuildTri *tris, const Vec4 *verts, s32 n)
{
    Vec4 half, center;                  /* constructed in this order */
    float volume, radius;

    Vec4_SetW1(&half);
    Vec4_SetW1(&center);
    BBT_TriBounds(tris, n, verts, &center, &half, &volume, &radius, NULL);
    return volume;
}

/* 0x001183e0 (56 B) the volume of n points' box */
float BBT_PointCost(const Vec4 *pts, s32 n)
{
    Vec4 half, center;                  /* constructed in this order */
    float volume, radius;

    Vec4_SetW1(&half);
    Vec4_SetW1(&center);
    BBT_PointBounds(pts, n, &center, &half, &volume, &radius, NULL);
    return volume;
}

/* 0x00118420 (1508 B) the split of tris with the least summed volume of
   the two sides' boxes: 18 positions in twentieths of the centroids'
   range on each axis, from the fourth on the longest */
/* Split_Set written out (the calls outside the loop): the inline's parameter copies would count in the
   spill costs and the allocator would spill axis instead of bestK */
#define SPLIT_SET(split, hi, lo, axis, k) \
    switch (axis) { \
    case 0: \
        *(split) = (lo)->x + (float)((k) + 1) * (((hi)->x - (lo)->x) / 20.0f); \
        break; \
    case 1: \
        *(split) = (lo)->y + (float)((k) + 1) * (((hi)->y - (lo)->y) / 20.0f); \
        break; \
    case 2: \
        *(split) = (lo)->z + (float)((k) + 1) * (((hi)->z - (lo)->z) / 20.0f); \
        break; \
    }

void BBT_ChooseSplitTris(BuildTri *tris, s32 count, const Vec4 *verts, float *split,
                         s32 *axisOut)
{
    Vec4 hi, lo, c;
    s32 i;
    BuildTri *left, *right;
    float ext, d, cost, best;
    s32 bestK; s32 axis, a, nl, nr;

    Vec4_SetW1(&hi);
    Vec4_SetW1(&lo);
    hi = tris[0].centroid;
    lo = tris[0].centroid;
    for (i = 0; i < count; i++) {
        VU0_SET_DEFAULT(&c);
        c = ((Vec4 *)((u8 *)tris + 0x20))[i * 4];
        Bounds_Add(&hi, &lo, &c);
    }
    ext = 0.0f;
    axis = 0;
    d = hi.x - lo.x;
    if (!(d <= ext))
        ext = d;
    d = hi.y - lo.y;
    if (!(d <= ext)) {
        ext = d;
        axis = 1;
    }
    d = hi.z - lo.z;
    if (!(d <= ext))
        axis = 2;
    bestK = 3;
    left = (BuildTri *)Mem_AllocTemp(count << 6, kFile, 0xbbd);
    right = (BuildTri *)Mem_AllocTemp(count << 6, kFile, 0xbbe);
    SPLIT_SET(split, &hi, &lo, axis, bestK)
    BBT_PartitionTris(*split, tris, left, right, count, &nl, &nr, axis);
    best = BBT_TriCost(left, verts, nl);
    best += BBT_TriCost(right, verts, nr);
    for (i = 0; i < 18; i++) {
        for (a = 0; a < 3; a++) {
            Split_Set(split, &hi, &lo, a, i);
            BBT_PartitionTris(*split, tris, left, right, count, &nl, &nr, a);
            cost = BBT_TriCost(left, verts, nl) + BBT_TriCost(right, verts, nr);
            if (cost < best) {
                best = cost;
                bestK = i;
                axis = a;
            }
        }
    }
    *axisOut = axis;
    SPLIT_SET(split, &hi, &lo, *axisOut, bestK)
    Mem_Free(left, kFile, 0xbee);
    Mem_Free(right, kFile, 0xbef);
}

/* 0x00118a10 (1672 B) the same for boxes, by the boxes' corners' range,
   from the tenth position; a split leaving a side empty costs 100 times
   the whole box (the axis is unset when the corners are flat, as the
   original) */
void BBT_ChooseSplitBoxes(const Vec4 *boxes, const Vec4 *centers, s32 count, float *split,
                          s32 *axisOut)
{
    Vec4 hi, lo;
    Vec4 *lb, *rb, *lc, *rc;
    float ext, d, cost, best;
    s32 bestK, axis, i, k, a, nl, nr;
    const Vec4 *c = centers;                /* (unused: its slot shifts the frame, as the original) */

    Vec4_SetW1(&hi);
    Vec4_SetW1(&lo);
    hi = boxes[0];
    lo = boxes[0];
    for (i = 1; i < count * 2; i++) {
        if (!(boxes[i].x <= hi.x))
            hi.x = boxes[i].x;
        else if (boxes[i].x < lo.x)
            lo.x = boxes[i].x;
        if (!(boxes[i].y <= hi.y))
            hi.y = boxes[i].y;
        else if (boxes[i].y < lo.y)
            lo.y = boxes[i].y;
        if (!(boxes[i].z <= hi.z))
            hi.z = boxes[i].z;
        else if (boxes[i].z < lo.z)
            lo.z = boxes[i].z;
    }
    ext = 0.0f;
    d = hi.x - lo.x;
    if (!(d <= ext)) {
        ext = d;
        axis = 0;
    }
    d = hi.y - lo.y;
    if (!(d <= ext)) {
        ext = d;
        axis = 1;
    }
    d = hi.z - lo.z;
    if (!(d <= ext))
        axis = 2;
    bestK = 9;
    lb = (Vec4 *)Mem_AllocTemp(count << 5, kFile, 0xc68);
    rb = (Vec4 *)Mem_AllocTemp(count << 5, kFile, 0xc69);
    lc = (Vec4 *)Mem_AllocTemp(count << 4, kFile, 0xc6a);
    rc = (Vec4 *)Mem_AllocTemp(count << 4, kFile, 0xc6b);
    Split_Set(split, &hi, &lo, axis, bestK);
    if (BBT_PartitionBoxes(boxes, *split, centers, lb, rb, lc, rc, count, &nl, &nr, axis)) {
        best = BBT_PointCost(lb, nl << 1);
        best += BBT_PointCost(rb, nr << 1);
    } else {
        best = 100.0f * BBT_PointCost(boxes, count << 1);
    }
    for (k = 0; k < 18; k++) {
        for (a = 0; a < 3; a++) {
            Split_Set(split, &hi, &lo, a, k);
            if (BBT_PartitionBoxes(boxes, *split, centers, lb, rb, lc, rc, count, &nl, &nr, a)) {
                cost = BBT_PointCost(lb, nl << 1) + BBT_PointCost(rb, nr << 1);
                if (cost < best) {
                    best = cost;
                    bestK = k;
                    axis = a;
                }
            }
        }
    }
    *axisOut = axis;
    Split_Set(split, &hi, &lo, *axisOut, bestK);
    Mem_Free(lb, kFile, 0xc9d);
    Mem_Free(rb, kFile, 0xc9e);
    Mem_Free(lc, kFile, 0xca0);
    Mem_Free(rc, kFile, 0xca1);
}

/* 0x001190a0 (960 B) node over count boxes (min, max pairs) and their
   centers, split down to one box a leaf (its box kept; leaves counted) */
void BBT_BuildBoxNode(BoxNode *node, s32 *nodes, s32 *leaves, Vec4 *boxes, Vec4 *centers,
                      s32 count)
{
    Vec4 *lb, *rb, *lc, *rc;
    float split;
    s32 axis;
    s32 nl, nr;
    s32 i;

    if (count == 1) {
        (*leaves)++;
        node->volume = -1.0f;
        node->center = boxes[0];
        node->half = boxes[1];
        return;
    }
    BBT_PointBounds(boxes, count << 1, &node->center, &node->half, &node->volume, &node->radius,
                    NULL);
    BBT_ChooseSplitBoxes(boxes, centers, count, &split, &axis);
    nl = 0;
    nr = 0;
    lb = (Vec4 *)Mem_AllocTemp(count << 5, kFile, 0xd0d);
    rb = (Vec4 *)Mem_AllocTemp(count << 5, kFile, 0xd0e);
    lc = (Vec4 *)Mem_AllocTemp(count << 4, kFile, 0xd10);
    rc = (Vec4 *)Mem_AllocTemp(count << 4, kFile, 0xd11);
    BBT_PartitionBoxes(boxes, split, centers, lb, rb, lc, rc, count, &nl, &nr, axis);
    for (i = 0; i < nl; i++) {
        boxes[i * 2] = lb[i * 2];
        (&boxes[i * 2])[1] = (&lb[i * 2])[1];
        centers[i] = lc[i];
    }
    for (i = 0; i < nr; i++) {
        boxes[(i + nl) * 2] = rb[i * 2];
        boxes[(i + nl) * 2 + 1] = (&rb[i * 2])[1];
        centers[i + nl] = rc[i];
    }
    Mem_Free(lb, kFile, 0xd22);
    Mem_Free(rb, kFile, 0xd23);
    Mem_Free(lc, kFile, 0xd24);
    Mem_Free(rc, kFile, 0xd25);
    if (nr == 0 || nl == 0) {
        nl = count / 2;
        nr = count - nl;
    }
    if (nl == 1)
        node->left = (BoxNode *)Mem_AllocTemp(0x30, kFile, 0xd2e);
    else
        node->left = (BoxNode *)Mem_AllocTemp(0x40, kFile, 0xd30);
    if (nr == 1)
        node->right = (BoxNode *)Mem_AllocTemp(0x30, kFile, 0xd34);
    else
        node->right = (BoxNode *)Mem_AllocTemp(0x40, kFile, 0xd36);
    (*nodes)++;
    BBT_BuildBoxNode(node->left, nodes, leaves, boxes, centers, nl);
    BBT_BuildBoxNode(node->right, nodes, leaves, boxes + nl * 2, centers + nl, nr);
}

/* 0x00119460 (516 B) a box tree over count boxes taken to m's inverse (the
   centers from the boxes as given, as the original) */
void BBT_BuildBoxes(BoxNode *root, s32 *nodes, s32 *leaves, const Vec4 *m, Vec4 *boxes,
                    s32 count)
{
    Vec4 *centers = (Vec4 *)Mem_AllocTemp(count << 4, kFile, 0xd47);
    Vec4 inv[4];
    s32 i;
    const V4 *b = (const V4 *)boxes;

    for (i = 0; i < count; i++) {
        *(V4 *)&centers[i] = (b[i * 2] + b[i * 2 + 1]) * 0.5f;
    }
    VU0_MATASSIGN(inv, m);
    Mat_InvertRigid(inv, inv);
    for (i = 0; i < count << 1; i++)
        Mat_Apply(&boxes[i], &boxes[i], inv, 1);
    BBT_BuildBoxNode(root, nodes, leaves, boxes, centers, count);
    Mem_Free(centers, kFile, 0xd58);
}

/* 0x00119670 (76 B) */
void BBT_FreeBoxNode(BoxNode *node)
{
    if (!(node->volume < 0.0f)) {
        BBT_FreeBoxNode(node->left);
        BBT_FreeBoxNode(node->right);
    }
    Mem_Delete(node);
}

/* 0x001196c0 (468 B) the built nodes into out (pre-order); a leaf child
   becomes BOXTREE_LEAF | the leaf count after it */
void BBT_FlattenBoxes(BoxTreeNode *out, BoxNode *node, s32 *next, s32 *leaf)
{
    BoxTreeNode *o;
    Vec4 c;

    if (!(node->volume < 0.0f)) {
        o = &out[*next];
        o->volume = node->volume;
        o->radius = node->radius;
        VEC4_SET(&c, node->center.x, node->center.y, node->center.z, 1.0f);    /* (unused) */
        o->center[0] = node->center.x;
        o->center[1] = node->center.y;
        o->center[2] = node->center.z;
        o->half[0] = node->half.x;
        o->half[1] = node->half.y;
        o->half[2] = node->half.z;
        o->radius = BBT_Length3(&node->half);
        (*next)++;
        o->left = (u16)*next;
        BBT_FlattenBoxes(out, node->left, next, leaf);
        if (node->left->volume < 0.0f) {
            o->left = (u16)*leaf;
            o->left |= BOXTREE_LEAF;
        }
        o->right = (u16)*next;
        BBT_FlattenBoxes(out, node->right, next, leaf);
        if (node->right->volume < 0.0f) {
            o->right = (u16)*leaf;
            o->right |= BOXTREE_LEAF;
        }
    } else {
        (*leaf)++;
    }
}

/* 0x001198a0 (148 B) the leaves' boxes, in tree order */
void BBT_CollectBoxes(Vec4 *out, BoxNode *node, s32 *count)
{
    if (!(node->volume < 0.0f)) {
        BBT_CollectBoxes(out, node->left, count);
        BBT_CollectBoxes(out, node->right, count);
        return;
    }
    {
        Vec4 *o = &out[*count * 2];

        o[0] = node->center;
        o[1] = node->half;
    }
    (*count)++;
}

/* three floats (inlined; the node box's corners go through one) */
struct BoxF3 {
    float x, y, z;
    BoxF3(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
};
static inline void Vec4_From3(Vec4 *out, const BoxF3 &v)
{
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    out->w = 1.0f;
}

/* 0x00119940 (1400 B) node *next over count triangles (the first of them
   the mesh's triangle first), split down to single triangles */
void BBT_BuildTriNode(BoxTreeNode *nodes, BuildTri *tris, s32 count, const Vec4 *verts,
                      s32 first, s32 *next)
{
    s32 cur;
    BoxTreeNode *node;
    BuildTri *left, *right;
    Vec4 center, half, boxMin, boxMax;
    float split;
    s32 axis, nl, nr, i;
    u8 beyond;
    const Vec4 *vv = verts;                 /* (unused: its slot shifts the frame, as the original) */

    Vec4_SetW1(&center);
    Vec4_SetW1(&half);
    cur = *next;
    node = &nodes[cur];
    BBT_TriBounds(tris, count, verts, &center, &half, &node->volume, &node->radius, NULL);
    nodes[cur].center[0] = center.x;
    nodes[cur].center[1] = center.y;
    nodes[cur].center[2] = center.z;
    nodes[cur].half[0] = half.x;
    nodes[cur].half[1] = half.y;
    nodes[cur].half[2] = half.z;
    BBT_ChooseSplitTris(tris, count, verts, &split, &axis);
    Vec4_From3(&boxMin, BoxF3(nodes[cur].center[0] - nodes[cur].half[0], nodes[cur].center[1] - nodes[cur].half[1],
                              nodes[cur].center[2] - nodes[cur].half[2]));     /* (unused, as the original) */
    Vec4_From3(&boxMax, BoxF3(nodes[cur].center[0] + nodes[cur].half[0], nodes[cur].center[1] + nodes[cur].half[1],
                              nodes[cur].center[2] + nodes[cur].half[2]));
    (void)boxMin;
    (void)boxMax;
    nl = 0;
    nr = 0;
    beyond = 0;
    left = (BuildTri *)Mem_AllocTemp(count << 6, kFile, 0xdd9);
    right = (BuildTri *)Mem_AllocTemp(count << 6, kFile, 0xdda);
    for (i = 0; i < count; i++) {
        switch (axis) {
        case 0:
            beyond = tris[i].centroid.x > split;
            break;
        case 1:
            beyond = tris[i].centroid.y > split;
            break;
        case 2:
            beyond = tris[i].centroid.z > split;
            break;
        }
        if (beyond)
            { BuildTri_Copy(&left[nl], &tris[i]); nl++; }
        else
            { BuildTri_Copy(&right[nr], &tris[i]); nr++; }
    }
    for (i = 0; i < nl; i++)
        BuildTri_Copy(&tris[i], &left[i]);
    for (i = 0; i < nr; i++)
        BuildTri_Copy(&tris[i + nl], &right[i]);
    Mem_Free(left, kFile, 0xdf3);
    Mem_Free(right, kFile, 0xdf4);
    if (nr == 0 || nl == 0) {
        nl = count / 2;
        nr = count - nl;
    }
    if (nl == 1) {
        nodes[cur].left = (u16)first;
        nodes[cur].left |= BOXTREE_LEAF;
    } else {
        (*next)++;
        nodes[cur].left = (u16)*next;
        BBT_BuildTriNode(nodes, tris, nl, verts, first, next);
    }
    if (nr == 1) {
        nodes[cur].right = (u16)(first + nl);
        nodes[cur].right |= BOXTREE_LEAF;
    } else {
        (*next)++;
        nodes[cur].right = (u16)*next;
        BBT_BuildTriNode(nodes, tris + nl, nr, verts, first + nl, next);
    }
}

/* a vector passed by value as one quadword (copied in with lq / sq) */
typedef unsigned int BbtQ128 __attribute__((mode(TI)));
struct BbtVec4Q { BbtQ128 q; };

/* m * v without m[3], v by value as a quadword, through a result local
   (inlined) */
static inline void Mat_RotateQ(Vec4 *out, BbtVec4Q v, const Vec4 *m)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_Rotate(&r, (const Vec4 *)&v, m);
    *out = r;
}

/* a packed normal's three shorts (copied as one) */
struct BoxS16x3 { s16 v[3]; };

/* 0x00119ec0 (1240 B) a mesh's tree: the triangles' planes and centroids,
   the vertices through frame's inverse (frame is set to the identity
   first, as the original), the nodes (one per triangle) and the packed
   triangles (the normal in 1/32767) */
void BBT_BuildMesh(BoxTreeNode **outNodes, BoxTreeTri **outTris, Vec4 *frame, Vec4 *verts,
                   const s32 *tris, s32 triCount, s32 vertCount)
{
    BuildTri *recs = (BuildTri *)Mem_AllocTemp(triCount << 6, kFile, 0xe15);
    Vec4 inv[4];
    s32 i, next;

    for (i = 0; i < triCount; i++) {
        const s32 *t = &tris[i * 3];

        recs[i].v[0] = t[0];
        recs[i].v[1] = t[1];
        recs[i].v[2] = t[2];
        Math_TrianglePlane(&verts[t[0]], &verts[t[1]], &verts[t[2]], &recs[i].normal, &recs[i].d);
    }
    Mat_Identity(frame);
    VU0_MATASSIGN(inv, frame);
    Mat_InvertRigid(inv, inv);
    for (i = 0; i < vertCount; i++)
        Mat_Apply(&verts[i], &verts[i], inv, 1);
    for (i = 0; i < triCount; i++) {
        Mat_RotateQ(&recs[i].normal, ((BbtVec4Q *)((u8 *)recs + 0x10))[i * 4], inv);
        *(V4 *)&recs[i].centroid = (*(const V4 *)&verts[recs[i].v[0]] + *(const V4 *)&verts[recs[i].v[1]] + *(const V4 *)&verts[recs[i].v[2]]) / 3.0f;
    }
    *outNodes = (BoxTreeNode *)__construct_new_array(
        Mem_Alloc(triCount * 0x24 + 0x10, kFile, 0xe36), (void *)BoxTreeNode_ctor, NULL, 0x24,
        triCount);
    *outTris = (BoxTreeTri *)__construct_new_array(
        Mem_Alloc(triCount * 0x14 + 0x10, kFile, 0xe37), (void *)BoxTreeTri_ctor, NULL, 0x14,
        triCount);
    next = 0;
    BBT_BuildTriNode(*outNodes, recs, triCount, verts, 0, &next);
    for (i = 0; i < triCount; i++) {
        s16 nrm[3];
        s32 q;

        (&(*outTris)[i])->v[0] = (u16)recs[i].v[0];
        (&(*outTris)[i])->v[1] = (u16)recs[i].v[1];
        (&(*outTris)[i])->v[2] = (u16)recs[i].v[2];
        (&(*outTris)[i])->d = recs[i].d;
        FTOI_STORE_N(q, 32767.0f * recs[i].normal.x + 0.5f);
        nrm[0] = (s16)q;
        FTOI_STORE_N(q, 32767.0f * recs[i].normal.y + 0.5f);
        nrm[1] = (s16)q;
        FTOI_STORE_N(q, 32767.0f * recs[i].normal.z + 0.5f);
        nrm[2] = (s16)q;
        {
            BoxTreeTri *o = &(*outTris)[i];

            o->normal[0] = nrm[0];
            o->normal[1] = nrm[1];
            o->normal[2] = nrm[2];
        }
    }
    Mem_Free(recs, kFile, 0xe46);
}

/* 0x0011a3a0 (16 B) (new[]'s ctor) */
BoxTreeTri *BoxTreeTri_ctor(BoxTreeTri *self)
{
    return self;
}

/* 0x0011a3b0 (32 B) (new[]'s ctor) */
BoxTreeNode *BoxTreeNode_ctor(BoxTreeNode *self)
{
    self->center[2] = 0.0f;
    self->center[1] = 0.0f;
    self->center[0] = 0.0f;
    self->half[2] = 0.0f;
    self->half[1] = 0.0f;
    self->half[0] = 0.0f;
    return self;
}

/* 0x0011a3d0 (12 B) Vec4::Vec4: (0, 0, 0, 1) (vf0), the copy every new
   Vec4[] links to */
Vec4 *Vec4_ctor(Vec4 *self)
{
    Vec4_SetW1(self);
    return self;
}

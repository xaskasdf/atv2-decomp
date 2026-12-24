/* Portal.cpp - curated reconstruction of the TU of Portal (0x1a5940-
 * 0x1a690f, no asserts; the name is the class's): Portal (vtable 0x454140
 * : GameObject, 0xd0 B; see curated/search_node.h), the quads joining the
 * search nodes. SearchPlacement.cpp ends before it; TerrainShadow.cpp
 * follows at 0x1a6910.
 *
 * A portal is a planar quad. Projected through the camera (clipped to
 * the view in homogeneous space) it gives the screen quad a node is seen
 * through; a segment crossing it moves an object into the next node; a
 * sphere reaching into it places the object behind it too.
 *
 * Checked against the disassembly.
 */
#define CURATED_SCREEN_QUAD_OWNER               /* g_screenQuad defined here (curated/search_node.h) */
#include "curated/vu0.h"
#include "curated/search_node.h"
#include "curated/vtables.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004985e0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004985f0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498600 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498610 (not used) */

extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */
extern void  Mat_TransformPoints(Vec4 *out, const Vec4 *in, const Vec4 *m, s32 count,
                                 s32 outStride, s32 inStride);                  /* 0x0013bfa0 */
extern int   Poly_ClipHomogeneous(Vec4 *out, Vec4 *in, int count);              /* 0x002d5930: the
                                                                                   points left */

/* the whole view */
/* (a quad object of the original's classes: Vec2 has an out-of-line constructor, Vec2_ctor in Quad2D.cpp,
   and the quad's implicit constructor calls it for each corner - the static initializer 0x0044dc60) */
struct Vec2C : Vec2 {
    Vec2C();
};
struct ScreenQuad {
    Vec2C v[4];
};
ScreenQuad g_screenQuad;                        /* 0x00498640 */

/* a v . b over x, y, z ((x x + y y) + z z, VU0) (inlined) */
static inline float Vec4_Dot3(const Vec4 *a, const Vec4 *b)
{
    return (b->x * a->x + a->y * b->y) + a->z * b->z;
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(r, a, b);
#else
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* v at length 1, its w kept; the VU's 1 / 0 is the largest float, so a
   zero v stays zero (VU0 RSQRT) (inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = !(d <= 0.0f) ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* a - b, w 1 (inlined) */
static inline void Vec4_Sub(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
    r->x = a->x - b->x;
    r->y = a->y - b->y;
    r->z = a->z - b->z;
    r->w = 1.0f;
}

/* VU0 CLIPw.xyz: the sides of the view volume p is out of (+x, -x, +y,
   -y, +z, -z in bits 0 .. 5) (inlined) */
static inline u32 Vec4_ClipFlags(const Vec4 *p)
{
    float w = FABSF(p->w);
    u32 f = 0;

    if (p->x > w)
        f |= 0x01;
    if (p->x < -w)
        f |= 0x02;
    if (p->y > w)
        f |= 0x04;
    if (p->y < -w)
        f |= 0x08;
    if (w < p->z)
        f |= 0x10;
    if (p->z < -w)
        f |= 0x20;
    return f;
}

/* the float's bits as an int: the sign tests below look at them */
static inline s32 FloatBits(float f)
{
    union { float f; s32 i; } u;

    u.f = f;
    return u.i;
}

static void Portal_ComputeSize(Portal *self);
static void Portal_ComputePlanes(Portal *self);

/* 0x001a5940 (128 B) */
Portal *Portal_ctor(Portal *self, int active)
{
    Vec4 *p;

    GameObject_ctor(&self->base, active);
    self->base.vptr = Portal_vtable;
    p = self->corners;
    do {
        VU0_SET_DEFAULT(p);   /* (vf0) */
        p++;
    } while (p < self->corners + 4);
    VU0_SET_DEFAULT(&self->normal);   /* (vf0) */
    p = self->edgeNormals;
    do {
        VU0_SET_DEFAULT(p);   /* (vf0) */
        p++;
    } while (p < self->edgeNormals + 4);
    return self;
}

/* 0x001a59c0 (96 B) vtable slot 0 */
Portal *Portal_dtor(Portal *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = Portal_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a point as the class it is: its constructor runs for every local */
struct Vec2K : Vec2 {
    Vec2K() { Vec2_ctor(this); }
    Vec2K &operator=(const Vec2 &o) { x = o.x; y = o.y; return *this; }
};

/* 0x001a5a20 (300 B) the quad's corners; the whole view's quad is set
   again too */
Portal *Portal_Setup(Portal *self, const Vec4 *corners)
{
    self->corners[0] = corners[0];
    self->corners[1] = corners[1];
    self->corners[2] = corners[2];
    self->corners[3] = corners[3];
    Vec2K quad[4];
    Vec2 t0, t1, t2, t3;
    Vec2_Make(&t0, -1.0f, -1.0f);
    quad[0] = t0;
    Vec2_Make(&t1, -1.0f, 1.0f);
    quad[1] = t1;
    Vec2_Make(&t2, 1.0f, 1.0f);
    quad[2] = t2;
    Vec2_Make(&t3, 1.0f, -1.0f);
    quad[3] = t3;
    Quad_Set(g_screenQuad.v, quad);
    Quad_Sort(g_screenQuad.v);
    Portal_ComputeSize(self);
    Portal_ComputePlanes(self);
    return self;
}

/* 0x001a5b50 (272 B) the longer diagonal */
static void Portal_ComputeSize(Portal *self)
{
    Vec4 d0, d1;
    float a, b;

    VU0_SET_DEFAULT(&d0);
    VU0_SET_DEFAULT(&d1);
    d0 = Vec4Diff(self->corners[2], self->corners[0]);
    d1 = Vec4Diff(self->corners[3], self->corners[1]);
    a = SQRTF(VU0_DOT3(&d0, &d0));
    b = SQRTF(VU0_DOT3(&d1, &d1));
    self->size = FMAX(a, b);                           /* max.s */
}

/* 0x001a5c60 (484 B) the plane's normal and the edges' outward normals */
static void Portal_ComputePlanes(Portal *self)
{
    Vec4 a, b;
    s32 i;

    a = Vec4Diff(self->corners[1], self->corners[0]);
    b = Vec4Diff(self->corners[2], self->corners[0]);
    Vec4_Cross(&self->normal, &a, &b);
    Vec4_Normalize(&self->normal, &self->normal);
    for (i = 0; i < 4; i++) {
        a = Vec4Diff(*(&self->corners[(i + 1) % 4]), self->corners[i]);
        Vec4_Cross(&self->edgeNormals[i], &a, &self->normal);
        Vec4_Normalize(&self->edgeNormals[i], &self->edgeNormals[i]);
    }
}

#ifdef __MWERKS__
/* VU0 CLIPw.xyz: *flags = the sides of the view volume p is out of
   (bits 0 .. 5), through vi18 */
static inline void Vec4_ClipTo(u32 *flags, const Vec4 *p)
{
    __asm__ __volatile__(
    "lqc2 $vf1, 0(%1)\n"
    "vclipw.xyz $vf1, $vf1w\n"
    "vnop\n"
    "vnop\n"
    "vnop\n"
    "vnop\n"
    "cfc2.ni $8, $vi18\n"
    "andi $8, $8, 0x3f\n"
    "sw $8, 0(%0)\n"
        : : "r"(flags), "r"(p) : "$8", "memory");
}
#define VU0_CLIP_FLAGS(flags, p) Vec4_ClipTo((flags), (p))
#else
#define VU0_CLIP_FLAGS(flags, p) (*(flags) = Vec4_ClipFlags(p))
#endif

/* the clip bits of p, through VU0 (inlined) */
static inline u32 Vec4_Clip(const Vec4 *p)
{
    u32 f;

    VU0_CLIP_FLAGS(&f, p);
    return f;
}

/* 0x001a5e50 (836 B) the screen quad the portal covers seen from cam (in
   -1 .. 1): the whole view when cam is within its near distance of the
   plane; the clipped polygon's quad (a triangle's last corner doubled, a
   longer one's bounding box). 0: not in view. */
int Portal_Project(Portal *self, Vec2 *quad, Camera *cam)
{
    Vec4 pts[10];
    s32 i, n;
    Vec4 *p;
    float dist, k, minX, minY, maxX, maxY;
    u32 flags, clipAnd, clipOr;

    VU0_SET_DEFAULT_ARRAY(&pts[0], &pts[10]);
    dist = FABSF(VU0_DOT3(&self->normal, &self->corners[0]) -
                 VU0_DOT3(&self->normal, (const Vec4 *)((u8 *)cam + 0x180)));
    if (dist < CAM_F32(cam, 0x20c)) {
        Quad_Assign(quad, g_screenQuad.v);
        return 1;
    }

    /* into clip space; out when all corners are past one side */
    Mat_TransformPoints(pts, self->corners, (const Vec4 *)((u8 *)cam + 0x100), 4, 0x10, 0x10);
    p = pts;
    clipAnd = 0xffffffff;
    clipOr = 0;
    for (i = 0; i < 4; p++, i++) {
        flags = Vec4_Clip(p);
        clipAnd &= flags;
        clipOr |= flags;
    }
    if (clipOr == 0) {
        n = 4;
    } else {
        if (clipAnd != 0)
            return 0;
        n = Poly_ClipHomogeneous(pts, pts, 4);
        if (n == 0)
            return 0;
    }
    for (p = pts, i = 0; i < n; p++, i++) {
        k = 1.0f / p->w;
        p->x *= k;
        p->y *= k;
    }

    if (n == 4) {
        Quad_SetFromVec4(quad, pts);
        Quad_Sort(quad);
    } else {
        Vec2K q[4];                                         /* (their ctors run here) */

        if (n == 3) {
            q[0].x = pts[0].x;
            q[0].y = pts[0].y;
            q[1].x = pts[1].x;
            q[1].y = pts[1].y;
            q[2].x = pts[2].x;
            q[2].y = pts[2].y;
            q[3] = q[2];
            Quad_Set(quad, q);
            Quad_Sort(quad);
        } else {
            p = pts;
            minX = maxX = p->x;
            minY = maxY = p->y;
            for (i = 1, p++; i < n; p++, i++) {
                if (p->x < minX)
                    minX = p->x;
                if (!(p->x <= maxX))
                    maxX = p->x;
                if (p->y < minY)
                    minY = p->y;
                if (!(p->y <= maxY))
                    maxY = p->y;
            }
            q[0].x = minX;
            q[0].y = maxY;
            q[1].x = maxX;
            q[1].y = maxY;
            q[2].x = maxX;
            q[2].y = minY;
            q[3].x = minX;
            q[3].y = minY;
            Quad_Set(quad, q);
        }
    }
    return 1;
}

#include "curated/v4.h"

/* p on the inner side of each edge (the normal . (edge x (p - its start))
   not negative) (inlined) */
static inline int Portal_Inside(const Portal *self, const Vec4 *p)
{
    Vec4 e, h, c;
    union { float f; s32 i; } d;

    VU0_SET_DEFAULT(&e);
    VU0_SET_DEFAULT(&h);
    VU0_SET_DEFAULT(&c);
    e = Vec4Diff(self->corners[1], self->corners[0]);
    h = Vec4Diff(*p, self->corners[0]);
    Vec4_Cross(&c, &e, &h);
    d.f = VU0_DOT3(&self->normal, &c);
    if (d.i < 0)
        return 0;
    e = Vec4Diff(self->corners[2], self->corners[1]);
    h = Vec4Diff(*p, self->corners[1]);
    Vec4_Cross(&c, &e, &h);
    d.f = VU0_DOT3(&self->normal, &c);
    if (d.i < 0)
        return 0;
    e = Vec4Diff(self->corners[3], self->corners[2]);
    h = Vec4Diff(*p, self->corners[2]);
    Vec4_Cross(&c, &e, &h);
    d.f = VU0_DOT3(&self->normal, &c);
    if (d.i < 0)
        return 0;
    e = Vec4Diff(self->corners[0], self->corners[3]);
    h = Vec4Diff(*p, self->corners[3]);
    Vec4_Cross(&c, &e, &h);
    d.f = VU0_DOT3(&self->normal, &c);
    if (d.i < 0)
        return 0;
    return 1;
}

/* 0x001a61a0 (1452 B) the segment from .. to passes through the quad
   (hit: where it meets the plane, when it does). The ends' sides are
   compared on the dot products' bits, as the original. */
int Portal_Crossed(Portal *self, const Vec4 *from, const Vec4 *to, Vec4 *hit)
{
    Vec4 p, a, b, dir;
    float d, t;
    union { float f; s32 i; } da, db;

    VU0_SET_DEFAULT(&p);
    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    a = Vec4Diff(*from, self->corners[0]);
    b = Vec4Diff(*to, self->corners[0]);
    da.f = VU0_DOT3(&self->normal, &a);
    db.f = VU0_DOT3(&self->normal, &b);
    if ((da.i ^ db.i) > 0)
        return 0;                                           /* the same side */
    dir = Vec4Diff(*to, *from);
    d = -VU0_DOT3(&self->corners[0], &self->normal);      /* the plane's distance term */
    t = -(d + VU0_DOT3(&self->normal, from)) / VU0_DOT3(&self->normal, &dir);
    if (t >= 0.0f) {
        if (t <= 1.0f) {
            *(V4 *)&p = *(const V4 *)from + *(const V4 *)&dir * t;
            if (hit != NULL)
                *hit = p;
            if (Portal_Inside(self, &p))
                return 1;
        }
    }
    return 0;
}

/* 0x001a6750 (416 B) the sphere (center, radius) reaches into the quad's
   slab (dist: its distance from the plane, when asked) */
int Portal_Overlap(Portal *self, const Vec4 *center, float radius, float *dist)
{
    Vec4 v;
    float d;
    s32 i;

    v = Vec4Diff(*center, self->corners[0]);
    d = VU0_DOT3(&v, &self->normal);
    if (dist != NULL)
        *dist = FABSF(d);
    if (!(d <= radius) || d < -radius)
        return 0;
    if (!(VU0_DOT3(&v, &self->edgeNormals[0]) <= radius))
        return 0;
    for (i = 1; i < 4; i++) {
        v = Vec4Diff(*center, self->corners[i]);
        if (!(VU0_DOT3(&v, &self->edgeNormals[i]) <= radius))
            return 0;
    }
    return 1;
}

/* 0x001a6900 (8 B) vtable slot 16 (Render3D): nothing drawn */
int Portal_Render3D(Portal *self)
{
    (void)self;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422110 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00422128 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00422138 */
static const void *Portal_typeinfo_bases[] = {               /* 0x00422140 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Portal_typeinfo[2] = { "Portal", Portal_typeinfo_bases };              /* 0x00422158 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *Portal_vtable[] = {                     /* 0x00454140 */
    (void *)Portal_typeinfo, 0, (void *)Portal_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)Portal_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

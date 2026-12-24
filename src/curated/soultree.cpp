/* soultree.cpp - curated reconstruction of TU "soultree.cpp"
 * (0x164610-0x16829f, asserts at 0x41fe58): SoultreeObject, the node of a
 * soultree model's transform hierarchy (see curated/soultree.h).
 * SkyCube.cpp ends before it; Terrain.cpp follows at 0x1682a0.
 *
 * Part 1 (0x164610-0x16552f): construction, the cached world matrix and
 * its invalidation, setting the matrix or orientation relative to another
 * node, and reading the axes. Part 2 (0x165530-0x16698f): the rotation as
 * a quaternion, position and translation in any node's frame, axis-angle
 * rotations, point and direction transforms, the child links, counting,
 * collecting and finding nodes by name. Part 3 (0x166990-0x16829f): the
 * virtual slots (loading the hierarchy, creating nodes, the node and
 * subtree bounds as a sphere or box, copying a tree, activation), the
 * search-space placement and the three GameObject thunks.
 *
 * It replaces the soultree entries of the legacy SoultreeObject.cpp.
 * Checked against the disassembly; the VU0 matrix code is written as
 * plain float math.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/soultree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"                /* Mem_*, strlen, stricmp, Stream_Read */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00489080 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00489090 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004890a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004890b0 (not used) */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern float sqrtf(float x);
extern float PolyCos(float x);                                                  /* FUN_001ab0e0 */
extern float PolySin(float x);                                                  /* FUN_001ab180 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */


/* the search space (SearchPlacement.c.gen) */
extern SearchPlacement *SearchPlacement_ctor(SearchPlacement *self);            /* 0x001a4eb0 */
extern SearchPlacement *SearchPlacement_dtor(SearchPlacement *self, short flag); /* FUN_001a4f50 */
extern void Search_Insert(SearchPlacement *p, SearchableObject *obj, void *space, s32 mode,
                          const Vec4 *a, const Vec4 *b, float f);              /* FUN_001a4ff0 */
extern void Search_Update(SearchPlacement *p, SearchableObject *obj, const Vec4 *a,
                          const Vec4 *b, float f);                             /* FUN_001a5230 */
extern void Search_Remove(SearchPlacement *p, SearchableObject *obj);           /* FUN_001a58b0 */

/* GameObject.cpp */

static const char kFile[] = "soultree.cpp";

#define ST_CALL(o, slot, T)     VIRTUAL_CALL((o), vptr, (slot), T)

void SoultreeObject_UpdateWorld(SoultreeObject *self);
void SoultreeObject_Invalidate(SoultreeObject *self);
void SoultreeObject_InvalidateList(SoultreeObject *self);
void SoultreeObject_SetLocal(SoultreeObject *self, const Vec4 *m);
void SoultreeObject_RemoveChild(SoultreeObject *self, SoultreeObject *child);
void SoultreeObject_DirToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *v);
void SoultreeObject_DirToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *v);
void SoultreeObject_PointToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *p);
void SoultreeObject_PointToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *p);
void SoultreeObject_AppendSibling(SoultreeObject *self, SoultreeObject *node);
void SoultreeObject_AddChild(SoultreeObject *self, SoultreeObject *child);
void SoultreeObject_GrowSphere(SoultreeObject *self, Vec4 *center, float *radius, s32 recurse);
void SoultreeObject_GrowBox(SoultreeObject *self, s32 *any, Vec4 *lo, Vec4 *hi, const Vec4 *frame,
                            s32 recurse);
SoultreeObject *SoultreeObject_ctor(SoultreeObject *self, int active);
SoultreeObject *SoultreeObject_dtor(SoultreeObject *self, short flag);
void SoultreeObject_MarkDirty(SoultreeObject *self);

/* ------------------------------------------------ VU0 helpers (inlined) */

/* the vector default constructor: VU0 vf0 */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline void Vec4_Set(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

static inline void Mat_Copy(Vec4 *out, const Vec4 *m)
{
    VU0_MATCOPY(out, m);
}

/* out = a x b (row vectors): rows 0-2 of a are directions (their w is not
   read), row 3 a point; out may be a or b */
static inline void Mat_Mul(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL_RIGID(out, a, b);
#else
    Vec4 r[4];
    s32  i;

    for (i = 0; i < 4; i++) {
        {
            Vec4 t_;
            VEC4_SET(&t_, a[i].x * b[0].x + a[i].y * b[1].x + a[i].z * b[2].x, a[i].x * b[0].y + a[i].y * b[1].y + a[i].z * b[2].y, a[i].x * b[0].z + a[i].y * b[1].z + a[i].z * b[2].z, a[i].x * b[0].w + a[i].y * b[1].w + a[i].z * b[2].w);
            r[i] = t_;
        }
    }
    r[3].x += a[3].w * b[3].x;
    r[3].y += a[3].w * b[3].y;
    r[3].z += a[3].w * b[3].z;
    r[3].w += a[3].w * b[3].w;
    Mat_Copy(out, r);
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

    r[0].x = m[0].x; r[0].y = m[1].x; r[0].z = m[2].x; r[0].w = m[0].w;
    r[1].x = m[0].y; r[1].y = m[1].y; r[1].z = m[2].y; r[1].w = m[1].w;
    r[2].x = m[0].z; r[2].y = m[1].z; r[2].z = m[2].z; r[2].w = m[2].w;
    {
        Vec4 t_;
        VEC4_SET(&t_, -(m[3].x * r[0].x + m[3].y * r[1].x + m[3].z * r[2].x), -(m[3].x * r[0].y + m[3].y * r[1].y + m[3].z * r[2].y), -(m[3].x * r[0].z + m[3].y * r[1].z + m[3].z * r[2].z), m[3].w);
        r[3] = t_;
    }
    Mat_Copy(out, r);
#endif
}

static inline void Vec3_Cross(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    out->x = x;
    out->y = y;
    out->z = z;
}

/* xyz / |xyz| (vrsqrt); w kept */
static inline void Vec3_Normalize(Vec4 *out, const Vec4 *v)
{
    float q = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * q;
    out->y = v->y * q;
    out->z = v->z * q;
    out->w = v->w;
}

/* the rotation [up x fwd, up, fwd] with position pos (inlined twice).
   With mode 0 and exact the vectors are taken as they are; otherwise mode 1
   first makes them perpendicular (keep 1: fwd stays, else up stays) and
   both are normalized. */
static inline void BuildBasis(Vec4 *out, const Vec4 *fwd, const Vec4 *up, const Vec4 *pos, s32 mode,
                       s32 keep, s32 exact)
{
    Vec4 y = *up, z = *fwd, x, p = *pos;

    if (mode == 0 && exact != 0) {
        Vec3_Cross(&x, &y, &z);
        x.w = 0.0f;
        y.w = 0.0f;
        z.w = 0.0f;
        p.w = 1.0f;
        out[0] = x;
        out[1] = y;
        out[2] = z;
        out[3] = p;
        return;
    }
    if (mode == 1) {
        Vec3_Cross(&x, &y, &z);
        x.w = 0.0f;
        if (keep == 1) {
            Vec3_Cross(&y, &z, &x);
            y.w = 0.0f;
        } else {
            Vec3_Cross(&z, &x, &y);
            z.w = 0.0f;
        }
    }
    Vec3_Normalize(&y, &y);
    Vec3_Normalize(&z, &z);
    Vec3_Cross(&x, &y, &z);
    x.w = 0.0f;
    y.w = 0.0f;
    z.w = 0.0f;
    p.w = 1.0f;
    out[0] = x;
    out[1] = y;
    out[2] = z;
    out[3] = p;
}

/* --------------------------------------------------------------- part 1 */

/* 0x00164610 (824 B) SoultreeObject::SoultreeObject: identity local
   matrix, no parent, TypeRegistry id of "SoultreeObject" */
SoultreeObject *SoultreeObject_ctor(SoultreeObject *volatile self, int active)
{
    self->search.field_0 = 0;                       /* SearchableObject */
    self->search.field_2 = 0xff;
    BIT_OF(self->search.flags, 0, 0) = 0;
    BIT_OF(self->search.flags, 0, 1) = 0;
    BIT_OF(self->search.flags, 0, 2) = 0;
    GameObject_ctor(&self->go, active);
    self->vptr = (void **)SoultreeObject_vtable;
    self->go.vptr = SoultreeObject_vtable_8;
    Vec4_Default(&self->center);
    Vec4_Default(&self->half);
    Vec4_Default(&self->boundsCenter);
    Vec4_Default(&self->boundsHalf);
    self->parent = NULL;
    self->firstChild = NULL;
    self->prev = NULL;
    self->next = NULL;
    VU0_IDENTITY(self->local);
    VU0_MATZERO(self->world);
    BIT_OF(self->flags150, 0, 0) = 0;
    BIT_OF(self->flags150, 0, 7) = 1;
    self->placement = NULL;
    BIT_OF(self->search.flags, 0, 2) = 0;
    BIT_OF(self->flags150, 0, 1) = 0;
    BIT_OF(self->flags150, 0, 2) = 0;
    BIT_OF(self->flags150, 0, 3) = 0;
    BIT_OF(self->flags150, 0, 4) = 0;
    BIT_OF(self->flags150, 0, 5) = 0;
    self->center.x = 0.0f;
    self->center.y = 0.0f;
    self->center.z = 0.0f;
    self->half.x = 0.0f;
    self->half.y = 0.0f;
    self->half.z = 0.0f;
    BIT_OF(self->flags150, 0, 6) = 0;
    self->boundsCenter.x = 0.0f;
    self->boundsCenter.y = 0.0f;
    self->boundsCenter.z = 0.0f;
    self->boundsHalf.x = 0.0f;
    self->boundsHalf.y = 0.0f;
    self->boundsHalf.z = 0.0f;
    self->name[0] = '\0';
    self->nodeCount = 0;
    self->search.field_2 = TypeRegistry_GetId(g_typeRegistry, "SoultreeObject");
    { SoultreeObject * s_ = self; s_->go.field_28 = s_->search.field_2; }
    BIT_OF(self->flags151, 0, 0) = 1;
    BIT_OF(self->flags151, 0, 1) = 0;
    self->field_164 = 0;
    return self;
}

/* 0x00164950 (224 B) SoultreeObject::~SoultreeObject (slot 0x7c): leaves
   the parent and releases the children (the last first) */
SoultreeObject *SoultreeObject_dtor(SoultreeObject *self, short flag)
{
    SoultreeObject *next;
    SoultreeObject *child;

    if (self != NULL) {
        self->vptr = (void **)SoultreeObject_vtable;
        self->go.vptr = SoultreeObject_vtable_8;
        if (self->parent != NULL)
            SoultreeObject_RemoveChild(self->parent, self);
        if (self->firstChild != NULL) {
            while ((next = (child = self->firstChild)->next) != NULL)
                BASEOBJECT_RELEASE(&next->go);
            BASEOBJECT_RELEASE(&child->go);
        }
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00164a30 (244 B) world = local x the parent's world, unless cached */
void SoultreeObject_UpdateWorld(SoultreeObject *self)
{
    if (!(self->flags150 & STF_WORLD_VALID)) {
        if (self->parent != NULL) {
            SoultreeObject_UpdateWorld(self->parent);
            Mat_Mul(self->world, self->local, self->parent->world);
        } else {
            Mat_Copy(self->world, self->local);
        }
        BIT_OF(self->flags150, 0, 0) = 1;
    }
}

/* 0x00164b30 (88 B) after a change of local: the ancestors are marked
   dirty and the subtree's world matrices stale */
void SoultreeObject_Invalidate(SoultreeObject *self)
{
    SoultreeObject_MarkDirty(self);
    if (self->flags150 & STF_WORLD_VALID) {
        BIT_OF(self->flags150, 0, 0) = 0;
        if (self->firstChild != NULL)
            SoultreeObject_InvalidateList(self->firstChild);
    }
}

/* 0x00164b90 (104 B) the world matrices of self, its later siblings and
   their subtrees go stale (a node already stale stops the descent) */
void SoultreeObject_InvalidateList(SoultreeObject *self)
{
    if (self->next != NULL)
        SoultreeObject_InvalidateList(self->next);
    if (self->flags150 & STF_WORLD_VALID) {
        BIT_OF(self->flags150, 0, 0) = 0;
        if (self->firstChild != NULL)
            SoultreeObject_InvalidateList(self->firstChild);
    }
}

/* 0x00164c00 (456 B) sets the matrix m given in space's frame (NULL: the
   world; self: same as SetLocal). m is overwritten with its world form
   when space is another node. */
void SoultreeObject_SetMatrix(SoultreeObject *self, SoultreeObject *space, Vec4 *m)
{
    Vec4 inv[4];

    if (space == self) {
        SoultreeObject_SetLocal(self, m);
        return;
    }
    if (space != NULL) {
        SoultreeObject_UpdateWorld(space);
        Mat_Mul(m, m, space->world);
    }
    if (self->parent != NULL) {
        SoultreeObject_UpdateWorld(self->parent);
        Mat_InvertRigid(inv, self->parent->world);
        Mat_Mul(self->local, m, inv);
    } else {
        Mat_Copy(self->local, m);
    }
    SoultreeObject_Invalidate(self);
}

/* the rotation [up x fwd, up, fwd] at pos (mode 1 squares them first, keep 1 keeping fwd):
   the matrix class's builder, inlined */
static inline void Mat_Basis(Vec4 *m, const Vec4 *pos, const Vec4 *look, const Vec4 *up, s32 mode, s32 keep)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *look;
    y = *up;
    VU0_BASIS(m, &x, &y, &z, pos, mode, keep);
}

/* out = m * w^-1, w rigid (inlined) */
static inline void Mat_MulInverse(Vec4 *out, const Vec4 *m, const Vec4 *w)
{
    Vec4 inv[4];

    Mat_InvertRigid(inv, w);
    Mat_Mul(out, m, inv);
}

/* 0x00164dd0 (400 B) the local rotation from fwd (z) and up (y), the
   position kept (see BuildBasis for mode, keep and exact) */
void SoultreeObject_SetOrientation(SoultreeObject *self, const Vec4 *fwd, const Vec4 *up, s32 mode,
                                   s32 keep, s32 exact)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004890e0, guarded */

    (void)s_unused;
    if (mode == 0 && exact != 0) {
        VU0_BASIS_EXACT(self->local, fwd, up);
    } else {
        Vec4 pos;

        VU0_SET_DEFAULT(&pos);
        pos.x = self->local[3].x;
        pos.y = self->local[3].y;
        pos.z = self->local[3].z;
        Mat_Basis(self->local, &pos, fwd, up, mode, keep);
    }
    SoultreeObject_Invalidate(self);
}

/* 0x00164f60 (964 B) SetOrientation with fwd and up given in space's
   frame (NULL: the world). For space == self the rotation is applied on
   top of the local matrix (its row 3 included); otherwise the local
   position is kept. */
void SoultreeObject_SetOrientationIn(SoultreeObject *self, SoultreeObject *space, const Vec4 *fwd,
                                     const Vec4 *up, s32 mode, s32 keep, s32 exact)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004890e8, guarded */
    Vec4 pos, m[4];

    (void)s_unused;
    VU0_SET_DEFAULT(&pos);
    pos.x = self->local[3].x;
    pos.y = self->local[3].y;
    pos.z = self->local[3].z;
    if (mode == 0 && exact != 0) {
        VU0_BASIS_EXACT_P(m, fwd, up, &pos);
    } else {
        Mat_Basis(m, &pos, fwd, up, mode, keep);
    }
    if (space == self) {
        Mat_Mul(self->local, m, self->local);
        SoultreeObject_Invalidate(self);
        return;
    }
    if (space != NULL) {
        SoultreeObject_UpdateWorld(space);
        Mat_Mul(m, m, space->world);
    }
    if (self->parent != NULL) {
        SoultreeObject_UpdateWorld(self->parent);
        Mat_MulInverse(self->local, m, self->parent->world);
    } else {
        Mat_Copy(self->local, m);
    }
    self->local[3].x = pos.x;
    self->local[3].y = pos.y;
    self->local[3].z = pos.z;
    SoultreeObject_Invalidate(self);
}

/* 0x00165330 (72 B) the local z (fwd) and y (up) axes; either may be NULL
   (w untouched) */
void SoultreeObject_GetLocalAxes(SoultreeObject *self, Vec4 *fwd, Vec4 *up)
{
    if (fwd != NULL) {
        fwd->x = self->local[2].x;
        fwd->y = self->local[2].y;
        fwd->z = self->local[2].z;
    }
    if (up != NULL) {
        up->x = self->local[1].x;
        up->y = self->local[1].y;
        up->z = self->local[1].z;
    }
}

/* 0x00165380 (152 B) the local rotation from a quaternion, normalized on
   the way; its scalar part is x (vector y, z, w). The position is kept. */
void SoultreeObject_SetRotation(SoultreeObject *self, const Vec4 *q)
{
#ifdef __MWERKS__
    VU0_QUAT_TO_ROT(self->local, q);
#else
    float s = 2.0f / (q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w);
    float x = q->x * s, y = q->y * s, z = q->z * s, w = q->w * s;
    Vec4 *r = self->local;
    r[0].x = 1.0f - (z * q->z + w * q->w);
    r[0].y = z * q->y + x * q->w;
    r[0].z = w * q->y - x * q->z;
    r[0].w = 0.0f;
    r[1].x = z * q->y - x * q->w;
    r[1].y = 1.0f - (y * q->y + w * q->w);
    r[1].z = x * q->y + w * q->z;
    r[1].w = 0.0f;
    r[2].x = x * q->z + w * q->y;
    r[2].y = w * q->z - x * q->y;
    r[2].z = 1.0f - (y * q->y + z * q->z);
    r[2].w = 0.0f;
#endif
    SoultreeObject_Invalidate(self);
}

/* 0x00165420 (260 B) the z (fwd) and y (up) axes in space's frame (NULL:
   the world; self: the unit axes); either may be NULL (w untouched, except
   through space) */
void SoultreeObject_GetAxesIn(SoultreeObject *self, SoultreeObject *space, Vec4 *fwd, Vec4 *up)
{

    if (space == self) {
        if (fwd != NULL) {
            fwd->x = 0.0f;
            fwd->y = 0.0f;
            fwd->z = 1.0f;
        }
        if (up != NULL) {
            up->x = 0.0f;
            up->y = 1.0f;
            up->z = 0.0f;
        }
    } else {
        SoultreeObject_UpdateWorld(self);
        if (fwd != NULL) {
            fwd->x = self->world[2].x;
            fwd->y = self->world[2].y;
            fwd->z = self->world[2].z;
        }
        if (up != NULL) {
            up->x = self->world[1].x;
            up->y = self->world[1].y;
            up->z = self->world[1].z;
        }
        if (space != NULL) {
            if (fwd != NULL) {
                Vec4 tmp;

                SoultreeObject_DirToLocal(&tmp, space, fwd);
                *fwd = tmp;
            }
            if (up != NULL) {
                Vec4 tmp;

                SoultreeObject_DirToLocal(&tmp, space, up);
                *up = tmp;
            }
        }
    }
}

/* --------------------------------------------------------------- part 2 */

/* four floats as a quaternion temporary (w, x, y, z) */
struct SoulQuatK {
    float w, x, y, z;

    SoulQuatK(float a, float b, float c, float d) { w = a; x = b; y = c; z = d; }
};

/* 0x00165530 (628 B) the local rotation as a quaternion (scalar part x,
   vector y, z, w; see SetRotation), from the largest of the four squared
   components */
void SoultreeObject_GetRotation(SoultreeObject *self, Vec4 *q)
{
    float w = 0.25f * (self->local[2].z + ((1.0f + self->local[0].x) + self->local[1].y));
    float x = 0.25f * (((1.0f + self->local[0].x) - self->local[1].y) - self->local[2].z);
    float y = 0.25f * (((1.0f - self->local[0].x) + self->local[1].y) - self->local[2].z);
    float z = 0.25f * (self->local[2].z + ((1.0f - self->local[0].x) - self->local[1].y));
    SoulQuatK t(w, x, y, z);

    if (t.w > t.x && t.w > t.y && t.w > t.z) {
        q->x = SQRTF(w);
        float k = 0.25f / q->x;
        q->y = k * (self->local[1].z - self->local[2].y);
        q->z = k * (self->local[2].x - self->local[0].z);
        q->w = k * (self->local[0].y - self->local[1].x);
    } else if (t.x > t.y && t.x > t.z) {
        q->y = SQRTF(x);
        float k = 0.25f / q->y;
        q->x = k * (self->local[1].z - self->local[2].y);
        q->z = k * (self->local[0].y + self->local[1].x);
        q->w = k * (self->local[0].z + self->local[2].x);
    } else if (t.y > t.z) {
        q->z = SQRTF(y);
        float k = 0.25f / q->z;
        q->x = k * (self->local[2].x - self->local[0].z);
        q->y = k * (self->local[0].y + self->local[1].x);
        q->w = k * (self->local[1].z + self->local[2].y);
    } else {
        q->w = SQRTF(z);
        float k = 0.25f / q->w;
        q->x = k * (self->local[0].y - self->local[1].x);
        q->y = k * (self->local[0].z + self->local[2].x);
        q->z = k * (self->local[1].z + self->local[2].y);
    }
}

/* 0x001657b0 (16 B) */
void SoultreeObject_SetPositionXYZ(SoultreeObject *self, float x, float y, float z)
{
    self->local[3].x = x;
    self->local[3].y = y;
    self->local[3].z = z;
    SoultreeObject_Invalidate(self);
}

/* 0x001657c0 (60 B) the local position (p passed by value) */
void SoultreeObject_SetPositionVal(SoultreeObject *self, const Vec4 *p)
{
    Vec4 v;

    VEC4_COPY_ASM(&v, p);

    self->local[3].x = v.x;
    self->local[3].y = v.y;
    self->local[3].z = v.z;
    SoultreeObject_Invalidate(self);
}

/* 0x00165800 (28 B) the local position */
void SoultreeObject_SetPosition(SoultreeObject *self, const Vec4 *p)
{
    self->local[3].x = p->x;
    self->local[3].y = p->y;
    self->local[3].z = p->z;
    SoultreeObject_Invalidate(self);
}

/* 0x00165820 (180 B) the position given in space's frame (p by value).
   space == self adds p to the local position; NULL sets p unconverted
   (unlike SetPositionIn). */
void SoultreeObject_SetPositionInVal(SoultreeObject *self, SoultreeObject *space, const Vec4 *p)
{
    Vec4 v, t1, t2;

    VEC4_COPY_CTOR(&v, p);
    static u32 s_unused = 0xffffffff;                       /* 0x004890f0, guarded */

    (void)s_unused;
    if (space == self) {
        VU0_TRANSLATE(self->local, &v);   /* (w: a stale register) */
        SoultreeObject_Invalidate(self);
        return;
    }
    if (space != NULL) {
        SoultreeObject_PointToWorld(&t1, space, &v);
        v = t1;
        SoultreeObject_PointToLocal(&t2, self->parent, &v);
        v = t2;
    }
    SoultreeObject_SetPosition(self, &v);
}

/* 0x001658e0 (232 B) the position given in space's frame (NULL: the
   world; self: added to the local position) */
void SoultreeObject_SetPositionIn(SoultreeObject *self, SoultreeObject *space, const Vec4 *p)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004890f8, guarded */
    Vec4 v1, v2, t1, t2, t3;

    (void)s_unused;
    if (space == self) {
        VU0_TRANSLATE(self->local, p);    /* (w: a stale register) */
        SoultreeObject_Invalidate(self);
        return;
    }
    if (space != NULL) {
        Vec4_Default(&v1);
        SoultreeObject_PointToWorld(&t1, space, p);
        v1 = t1;
        SoultreeObject_PointToLocal(&t2, self->parent, &v1);
        v1 = t2;
        SoultreeObject_SetPosition(self, &v1);
        return;
    }
    Vec4_Default(&v2);
    if (self->parent != NULL) {
        SoultreeObject_PointToLocal(&t3, self->parent, p);
        v2 = t3;
    } else {
        v2 = *p;
    }
    SoultreeObject_SetPosition(self, &v2);
}

/* 0x001659d0 (52 B) moves the local position by d */
void SoultreeObject_Translate(SoultreeObject *self, const Vec4 *d)
{
    self->local[3].x += d->x;
    self->local[3].y += d->y;
    self->local[3].z += d->z;
    SoultreeObject_Invalidate(self);
}

/* 0x00165a10 (188 B) moves by d given in space's frame (self: local). For
   NULL, d goes through the parent as a point (as in the original). */
void SoultreeObject_TranslateIn(SoultreeObject *self, SoultreeObject *space, const Vec4 *d)
{
    Vec4 v, w, t1, t2, t3;

    if (space == self) {
        SoultreeObject_Translate(self, d);
        return;
    }
    if (space != NULL) {
        Vec4_Default(&v);
        SoultreeObject_DirToWorld(&t1, space, d);
        v = t1;
        SoultreeObject_DirToLocal(&t2, self->parent, &v);
        v = t2;
        SoultreeObject_Translate(self, &v);
        return;
    }
    Vec4_Default(&w);
    if (self->parent != NULL) {
        SoultreeObject_PointToLocal(&t3, self->parent, d);
        w = t3;
    } else {
        w = *d;
    }
    SoultreeObject_Translate(self, &w);
}

/* 0x00165ad0 (28 B) the local position (w untouched) */
void SoultreeObject_GetPosition(SoultreeObject *self, Vec4 *p)
{
    p->x = self->local[3].x;
    p->y = self->local[3].y;
    p->z = self->local[3].z;
}

/* 0x00165af0 (148 B) the position in space's frame (NULL: the world; self:
   the local position, as in the original) */
void SoultreeObject_GetPositionIn(SoultreeObject *self, SoultreeObject *space, Vec4 *p)
{
    Vec4 t;

    if (space == self) {
        p->x = self->local[3].x;
        p->y = self->local[3].y;
        p->z = self->local[3].z;
        return;
    }
    SoultreeObject_UpdateWorld(self);
    p->x = self->world[3].x;
    p->y = self->world[3].y;
    p->z = self->world[3].z;
    if (space != NULL) {
        SoultreeObject_PointToLocal(&t, space, p);
        *p = t;
    }
}

/* a vector set from its four components, returned (inlined) */
static inline Vec4 *PosIn_Set(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
    return v;
}

/* 0x00165b90 (176 B) GetPositionIn as a whole vector (w 1) */
Vec4 *SoultreeObject_PositionIn(Vec4 *out, SoultreeObject *self, SoultreeObject *space)
{
    Vec4 v, t;

    if (space == self) {
        return PosIn_Set(out, self->local[3].x, self->local[3].y, self->local[3].z, 1.0f);
    }
    Vec4_Default(&v);
    SoultreeObject_UpdateWorld(self);
    v.x = self->world[3].x;
    v.y = self->world[3].y;
    v.z = self->world[3].z;
    if (space != NULL) {
        SoultreeObject_PointToLocal(&t, space, &v);
        v = t;
    }
    *out = v;
}

/* 0x00165c40 (40 B) the local matrix (same as SetLocal) */
void SoultreeObject_SetLocalMatrix(SoultreeObject *self, const Vec4 *m)
{
    Mat_Copy(self->local, m);
    SoultreeObject_Invalidate(self);
}

/* 0x00165c70 (40 B) the local matrix */
void SoultreeObject_SetLocal(SoultreeObject *self, const Vec4 *m)
{
    Mat_Copy(self->local, m);
    SoultreeObject_Invalidate(self);
}

/* 0x00165ca0 (40 B) */
void SoultreeObject_GetLocal(SoultreeObject *self, Vec4 *m)
{
    Mat_Copy(m, self->local);
}

/* 0x00165cd0 (396 B) the world matrix seen from space's parent (NULL:
   the world; self: identity) */
void SoultreeObject_GetMatrixIn(SoultreeObject *self, SoultreeObject *space, Vec4 *m)
{
    Vec4 inv[4];

    if (space == self) {
        VU0_IDENTITY(m);
        return;
    }
    SoultreeObject_UpdateWorld(self);
    Mat_Copy(m, self->world);
    if (space != NULL) {
        if (space->parent != NULL) {
            SoultreeObject_UpdateWorld(space->parent);
            Mat_InvertRigid(inv, space->parent->world);
            Mat_Mul(m, m, inv);
        } else {
            Mat_Copy(m, m);                 /* (the original copies m onto itself) */
        }
    }
}

/* the rotation by an angle (cosine c, sine s) about a unit axis (inlined) */
static inline void Mat_AxisRotation(Vec4 *r, float x, float y, float z, float c, float s)
{
    float u, sx, sy, sz, t, inv;

    inv = RSQRTF(1.0f, x * x + y * y + z * z);
    x *= inv;
    y *= inv;
    z *= inv;
    t = 1.0f - c;
    sx = s * x;
    sy = s * y;
    sz = s * z;

    u = t * x;
    r[0].x = u * x + c;
    r[0].y = u * y + sz;
    r[0].z = u * z - sy;
    r[0].w = 0.0f;
    u = t * y;
    r[1].x = u * x - sz;
    r[1].y = u * y + c;
    r[1].z = u * z + sx;
    r[1].w = 0.0f;
    u = t * z;
    r[2].x = u * x + sy;
    r[2].y = u * y - sx;
    r[2].z = u * z + c;
    r[2].w = 0.0f;
    Vec4_Set(&r[3], 0.0f, 0.0f, 0.0f, 1.0f);
}

/* local = R x local for the rotation about axis (normalized here), the
   position kept (inlined twice) */
static Vec4 s_rotAxis = { 0.0f, 0.0f, 0.0f, 0.0f };      /* 0x004890c0 */
static Vec4 s_rotCS = { 0.0f, 0.0f, 0.0f, 0.0f };        /* 0x004890d0 */

#ifdef __MWERKS__
/* m (its rotation rows) turned about the unit of axis.xyz by cs = (cos, sin, 1 - cos):
   the rotation built in r, then each row of m through it; m[3] kept */
#define VU0_ROTATE_LOCAL(m, axis, cs, r) \
    __asm__ __volatile__( \
    "lqc2 $vf20, 48(%1)\n" \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf30, 0(%3)\n" \
    "vmul.xyz $vf2, $vf1, $vf1\n" \
    "vaddy.x $vf2, $vf2, $vf2y\n" \
    "vaddz.x $vf2, $vf2, $vf2z\n" \
    "vrsqrt $Q, $vf0w, $vf2x\n" \
    "vsub.wxyz $vf3, $vf0, $vf0\n" \
    "vaddw.wxyz $vf3, $vf3, $vf1w\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf3, $vf1, $Q\n" \
    "vmuly.xyz $vf4, $vf3, $vf30y\n" \
    "vmulx.xyz $vf11, $vf3, $vf3x\n" \
    "vmulz.xyz $vf11, $vf11, $vf30z\n" \
    "vaddx.x $vf11, $vf11, $vf30x\n" \
    "vaddz.y $vf11, $vf11, $vf4z\n" \
    "vsuby.z $vf11, $vf11, $vf4y\n" \
    "vsub.w $vf11, $vf11, $vf11\n" \
    "vmuly.xyz $vf12, $vf3, $vf3y\n" \
    "vmulz.xyz $vf12, $vf12, $vf30z\n" \
    "vsubz.x $vf12, $vf12, $vf4z\n" \
    "vaddx.y $vf12, $vf12, $vf30x\n" \
    "vaddx.z $vf12, $vf12, $vf4x\n" \
    "vsub.w $vf12, $vf12, $vf12\n" \
    "vmulz.xyz $vf13, $vf3, $vf3z\n" \
    "vmulz.xyz $vf13, $vf13, $vf30z\n" \
    "vaddy.x $vf13, $vf13, $vf4y\n" \
    "vsubx.y $vf13, $vf13, $vf4x\n" \
    "vaddx.z $vf13, $vf13, $vf30x\n" \
    "vsub.w $vf13, $vf13, $vf13\n" \
    "sqc2 $vf11, 0(%0)\n" \
    "sqc2 $vf12, 16(%0)\n" \
    "sqc2 $vf13, 32(%0)\n" \
    "sqc2 $vf0, 48(%0)\n" \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 16(%1)\n" \
    "lqc2 $vf6, 32(%1)\n" \
    "lqc2 $vf7, 48(%1)\n" \
    "addi $8, %1, 0\n" \
    "addi $9, %0, 0\n" \
    "addi $10, $0, 4\n" \
    "brotl_loop:\n" \
    "lqc2 $vf8, 0($9)\n" \
    "vmulax.wxyz $ACC, $vf4, $vf8x\n" \
    "vmadday.wxyz $ACC, $vf5, $vf8y\n" \
    "vmaddaz.wxyz $ACC, $vf6, $vf8z\n" \
    "vmaddw.wxyz $vf9, $vf7, $vf8w\n" \
    "sqc2 $vf9, 0($8)\n" \
    "addi $10, $10, -1\n" \
    "addi $9, $9, 16\n" \
    "addi $8, $8, 16\n" \
    "bne $0, $10, brotl_loop\n" \
    "sqc2 $vf20, 48(%1)\n" \
        : : "r"(r), "r"(m), "r"(axis), "r"(cs) : "$8", "$9", "$10", "memory")
#endif
static inline void RotateLocal(SoultreeObject *self, const Vec4 *axis, float y, float z, float c, float s)
{
    Vec4 r[4], ax = s_rotAxis;                  /* (the statics' w unused) */

    ax.y = y;
    ax.z = z;
    ax.x = axis->x;
    Vec4 cs = s_rotCS;

    cs.x = c;
    cs.y = s;
    cs.z = 1.0f - c;
#ifdef __MWERKS__
    VU0_ROTATE_LOCAL(self->local, &ax, &cs, r);
#else
    {
        Vec4 pos = self->local[3], a, row;
        float t = cs.z;
        s32 i;

        VU0_Normalize(&a, &ax);
        r[0].x = a.x * a.x * t + cs.x; r[0].y = a.y * t * a.x + a.z * cs.y; r[0].z = a.z * a.x * t - a.y * cs.y; r[0].w = 0.0f;
        r[1].x = a.x * a.y * t - a.z * cs.y; r[1].y = a.y * a.y * t + cs.x; r[1].z = a.z * a.y * t + a.x * cs.y; r[1].w = 0.0f;
        r[2].x = a.x * a.z * t + a.y * cs.y; r[2].y = a.y * t * a.z - a.x * cs.y; r[2].z = a.z * a.z * t + cs.x; r[2].w = 0.0f;
        VU0_SET_DEFAULT(&r[3]);
        for (i = 0; i < 4; i++) {
            VU0_Transform(&row, &r[i], self->local);
            row.w = 0.0f;
            r[i] = row;
        }
        for (i = 0; i < 3; i++)
            self->local[i] = r[i];
        self->local[3] = pos;
    }
#endif
}

/* 0x00165e60 (336 B) turns the local axes about axis (in the local frame)
   by the angle whose cosine and sine are given. (The w of two static
   vectors, 0x4890c0 and 0x4890d0, ride along unused.) */
void SoultreeObject_RotateCS(SoultreeObject *self, const Vec4 *axis, float c, float s)
{
    Vec4 a;

    VEC4_COPY_CTOR(&a, axis);

    RotateLocal(self, &a, a.y, a.z, c, s);
    SoultreeObject_Invalidate(self);
}

/* 0x00165fc0 (400 B) RotateCS by angle (radians) */
void SoultreeObject_Rotate(SoultreeObject *self, const Vec4 *axis, float angle)
{
    Vec4 a;
    VEC4_COPY_CTOR(&a, axis);
    float y, z, c, s;

    z = a.z;
    y = a.y;
    c = PolyCos(angle);
    s = PolySin(angle);
    RotateLocal(self, &a, y, z, c, s);
    SoultreeObject_Invalidate(self);
}

/* 0x00166150 (340 B) the local rotation about (x, y, z) by angle, the
   position kept */
void SoultreeObject_SetAxisAngle(SoultreeObject *self, float x, float y, float z, float angle)
{
    Vec4  pos;
    float c, s;

    Vec4_Default(&pos);
    SoultreeObject_GetPosition(self, &pos);
    c = PolyCos(angle);
    s = PolySin(angle);
    Mat_AxisRotation(self->local, x, y, z, c, s);
    SoultreeObject_SetPosition(self, &pos);
}

/* 0x001662b0 (52 B) SetAxisAngle with the axis as a vector (by value) */
void SoultreeObject_SetAxisAngleV(SoultreeObject *self, const Vec4 *axis, float angle)
{
    Vec4 a;

    VEC4_COPY_SQ(&a, axis);

    SoultreeObject_SetAxisAngle(self, a.x, a.y, a.z, angle);
}

/* 0x001662f0 (124 B) a local direction in world terms (w 1) */
void SoultreeObject_DirToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *v)
{
    const Vec4 *w;
    Vec4 r;

    Vec4_Default(&r);
    SoultreeObject_UpdateWorld(self);
    w = self->world;
    VU0_Rotate(&r, v, w);
    *out = r;
}

/* 0x00166370 (132 B) a local point in world terms (w 1) */
void SoultreeObject_PointToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *p)
{
    const Vec4 *w;
    Vec4 r;

    Vec4_Default(&r);
    SoultreeObject_UpdateWorld(self);
    w = self->world;
    VU0_Transform(&r, p, w);
    *out = r;
}

/* 0x00166400 (260 B) a world direction in local terms (w 1) */
void SoultreeObject_DirToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *v)
{
    Vec4 res, inv[4];

    Vec4_Default(&res);
    SoultreeObject_UpdateWorld(self);
    Mat_Copy(inv, self->world);
    Mat_InvertRigid(inv, inv);
    {
        Vec4 r, d;

        VEC4_COPY_CTOR(&d, v);
        Vec4_Default(&r);
        VU0_Rotate(&r, &d, inv);
        res = r;
    }
    *out = res;
}

/* 0x00166510 (248 B) a world point in local terms (w 1) */
void SoultreeObject_PointToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *p)
{
    Vec4 r, inv[4];

    Vec4_Default(&r);
    SoultreeObject_UpdateWorld(self);
    Mat_Copy(inv, self->world);
    Mat_InvertRigid(inv, inv);
    VU0_Transform(&r, p, inv);
    *out = r;
}

/* 0x00166610 (92 B) makes child the last child. A child that has a parent
   is removed from self's parent first (as in the original). */
void SoultreeObject_AddChild(SoultreeObject *self, SoultreeObject *child)
{
    if (child->parent != NULL)
        SoultreeObject_RemoveChild(self->parent, child);
    child->parent = self;
    if (self->firstChild == NULL)
        self->firstChild = child;
    else
        SoultreeObject_AppendSibling(self->firstChild, child);
}

/* 0x00166670 (52 B) node goes after the last sibling of self */
void SoultreeObject_AppendSibling(SoultreeObject *self, SoultreeObject *node)
{
    if (self->next == NULL) {
        self->next = node;
        node->prev = self;
    } else {
        SoultreeObject_AppendSibling(self->next, node);
    }
}

/* 0x001666b0 (196 B) unlinks child (which must be one of self's children;
   the search does not stop at the end) */
void SoultreeObject_RemoveChild(SoultreeObject *self, SoultreeObject *child)
{
    SoultreeObject *node;

    SoultreeObject_Invalidate(child);
    for (node = self->firstChild; node != child; node = node->next)
        ;
    if (node == self->firstChild)
        self->firstChild = node->next;
    if (node->next != NULL)
        node->next->prev = node->prev;
    if (node->prev != NULL)
        node->prev->next = node->next;
    if (node->parent != NULL)
        node->parent = NULL;
    if (node->next != NULL)
        node->next = NULL;
    if (node->prev != NULL)
        node->prev = NULL;
}

/* 0x00166780 (92 B) the nodes in self, its later siblings and all their
   subtrees */
s32 SoultreeObject_CountNodes(SoultreeObject *self)
{
    s32 n = 0;

    if (self->next != NULL)
        n += SoultreeObject_CountNodes(self->next);
    if (self->firstChild != NULL)
        n += SoultreeObject_CountNodes(self->firstChild);
    return n + 1;
}

/* 0x001667e0 (136 B) appends the descendants to out (*count of them
   already there): each level's children before their subtrees */
void SoultreeObject_CollectChildren(SoultreeObject *self, s32 *count, SoultreeObject **out)
{
    SoultreeObject *child;

    child = self->firstChild;
    while (child != NULL) {
        out[*count] = child;
        child = child->next;
        (*count)++;
    }
    for (child = self->firstChild; child != NULL; child = child->next)
        SoultreeObject_CollectChildren(child, count, out);
}

/* 0x00166870 (64 B) self and its ancestors are marked dirty */
void SoultreeObject_MarkDirty(SoultreeObject *self)
{
    BIT_OF(self->flags150, 0, 7) = 1;
    if (self->parent != NULL)
        SoultreeObject_MarkDirty(self->parent);
}

/* 0x001668b0 (148 B) the node named name (any case) among self, its later
   siblings and their subtrees; NULL if none */
SoultreeObject *SoultreeObject_FindByName(SoultreeObject *self, const char *name)
{
    SoultreeObject *found = NULL;

    if (stricmp(self->name, name) == 0)
        return self;
    if (self->next != NULL)
        found = SoultreeObject_FindByName(self->next, name);
    if (found != NULL)
        return found;
    if (self->firstChild != NULL)
        found = SoultreeObject_FindByName(self->firstChild, name);
    return found;
}

/* 0x00166950 (28 B) sets the hidden bit (bit 2 of the SearchableObject
   flags) */
void SoultreeObject_Hide(SoultreeObject *self)
{
    BIT_OF(self->search.flags, 0, 2) = 1;
}

/* 0x00166970 (32 B) clears it */
void SoultreeObject_Show(SoultreeObject *self)
{
    BIT_OF(self->search.flags, 0, 2) = 0;
}

/* --------------------------------------------------------------- part 3 */

/* a point and a direction through a matrix (VU0, inlined); w 1 */
static inline void Mat_ApplyPoint(Vec4 *out, const Vec4 *m, const Vec4 *p)
{
    VU0_TRANSFORM(out, p, m);
}

static inline void Mat_ApplyDir(Vec4 *out, const Vec4 *m, Vec4 t)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_ROTATE(&r, &t, m);
    VU0_COPY(out, &r);
}

static inline float Absf(float x)
{
    return FABSF(x);
}

/* |v| (inlined) */
static inline float ST_Length(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* 0x00166990 (892 B) slot 0x80: reads the hierarchy from stream: the node
   count, then per node (self first, the others made through slot 0x84, at
   most 256) its name, local matrix, hidden bit, own bounds, the tree
   bounds and their flag (cleared again), and last each node's parent
   index (-1: none) */
void SoultreeObject_Load(SoultreeObject *self, s64 stream)
{
    SoultreeObject *nodes[256];
    char  name[0x80];
    s32   i, n, len, *parents;

    Stream_Read(g_fileReader, stream, &self->nodeCount, 4, 1);
    nodes[0] = self;
    for (i = 0; i < self->nodeCount; i++) {
        u32   bit;
        float r;

        if (i != 0)
            ST_CALL(self, ST_SLOT_CREATE, void (*)(SoultreeObject *, SoultreeObject **))(self,
                                                                                    &nodes[i]);
        Stream_Read(g_fileReader, stream, name, 0x80, 1);
        n = 0x40;
        len = strlen(name);
        n = (n - 1 < len) ? n - 1 : len;
        strncpy(nodes[i]->name, name, n);
        nodes[i]->name[n] = '\0';
        Stream_Read(g_fileReader, stream, nodes[i]->local, 0x40, 1);
        Stream_Read(g_fileReader, stream, &bit, 4, 1);
        BIT_OF(nodes[i]->search.flags, 0, 2) = bit;
        Stream_Read(g_fileReader, stream, &bit, 4, 1);
        BIT_OF(nodes[i]->flags150, 0, 5) = bit;
        Stream_Read(g_fileReader, stream, &nodes[i]->center, 0xc, 1);
        Stream_Read(g_fileReader, stream, &nodes[i]->half, 0xc, 1);
        Stream_Read(g_fileReader, stream, &bit, 4, 1);
        BIT_OF(nodes[i]->flags150, 0, 6) = bit;
        Stream_Read(g_fileReader, stream, &nodes[i]->boundsCenter, 0xc, 1);
        Stream_Read(g_fileReader, stream, &nodes[i]->boundsHalf, 0xc, 1);
        BIT_OF(nodes[i]->flags150, 0, 6) = 0;
        r = ST_Length(&nodes[i]->half);
        nodes[i]->radius = r;
    }
    parents = (s32 *)Mem_Alloc(self->nodeCount * 4, kFile, 1280);
    Stream_Read(g_fileReader, stream, parents, 4, (u32)self->nodeCount);
    for (i = 0; i < self->nodeCount; i++) {
        if (parents[i] != -1)
            SoultreeObject_AddChild(nodes[parents[i]], nodes[i]);
    }
    if (parents != NULL)
        Mem_FreeUntagged(parents);
}

/* 0x00166d10 (648 B) the other format: per node its name, local matrix,
   own bounds with radius and parent index (shown, bounds current); nodes
   gets the nodes. Returns their count. */
s32 SoultreeObject_LoadNodes(SoultreeObject *self, s64 stream, SoultreeObject **nodes)
{
    char name[0x80];
    s32  i, n, *parents;

    Stream_Read(g_fileReader, stream, &self->nodeCount, 4, 1);
    nodes[0] = self;
    parents = (s32 *)Mem_Alloc(self->nodeCount * 4, kFile, 1304);
    for (i = 0; i < self->nodeCount; i++) {
        if (i != 0)
            ST_CALL(self, ST_SLOT_CREATE, void (*)(SoultreeObject *, SoultreeObject **))(self,
                                                                                    &nodes[i]);
        Stream_Read(g_fileReader, stream, name, 0x80, 1);
        n = strlen(name);
        n = (n > 0x3f) ? 0x3f : n;
        strncpy(nodes[i]->name, name, n);
        nodes[i]->name[n] = '\0';
        Stream_Read(g_fileReader, stream, nodes[i]->local, 0x40, 1);
        BIT_OF(nodes[i]->search.flags, 0, 2) = 0;
        BIT_OF(nodes[i]->flags150, 0, 5) = 1;
        BIT_OF(nodes[i]->flags150, 0, 2) = 1;
        Stream_Read(g_fileReader, stream, &nodes[i]->center, 0xc, 1);
        Stream_Read(g_fileReader, stream, &nodes[i]->half, 0xc, 1);
        Stream_Read(g_fileReader, stream, &nodes[i]->radius, 4, 1);
        Stream_Read(g_fileReader, stream, &parents[i], 4, 1);
    }
    for (i = 0; i < self->nodeCount; i++) {
        if (parents[i] != -1)
            SoultreeObject_AddChild(nodes[parents[i]], nodes[i]);
    }
    Mem_FreeUntagged(parents);
    return self->nodeCount;
}

/* 0x00166fa0 (80 B) slot 0x84: a plain SoultreeObject */
void SoultreeObject_Create(SoultreeObject *self, SoultreeObject **out)
{
    void *mem = Mem_New(sizeof(SoultreeObject), kFile, 1347);

    if (mem != NULL)
        mem = (__typeof__(mem))SoultreeObject_ctor((SoultreeObject *)mem, 1);
    *out = (__typeof__(*out))mem;
}

/* 0x00166ff0 (104 B) the node's own box (local), refreshed through slot
   0x88 when not current */
void SoultreeObject_GetBounds(SoultreeObject *self, Vec4 *center, Vec4 *half)
{
    if (!(BIT_OF(self->flags150, 0, 5)))
        ST_CALL(self, ST_SLOT_UPDATE_BOUNDS, void (*)(SoultreeObject *))(self);
    *center = self->center;
    *half = self->half;
}

/* 0x00167060 (8 B, missing from the catalog) slot 0x88: nothing to update */
void SoultreeObject_UpdateBounds(SoultreeObject *self)
{
}

/* the middle and the half size of lo..hi, w 1, as temporaries: member by
   member */
struct Vec4MidM : Vec4 {
    Vec4MidM(const Vec4 &lo, const Vec4 &hi)
    {
        x = 0.5f * (lo.x + hi.x);
        z = 0.5f * (lo.z + hi.z);
        y = 0.5f * (lo.y + hi.y);
        w = 1.0f;
    }
};
struct Vec4HalfM : Vec4 {
    Vec4HalfM(const Vec4 &lo, const Vec4 &hi)
    {
        x = 0.5f * (hi.x - lo.x);
        y = 0.5f * (hi.y - lo.y);
        z = 0.5f * (hi.z - lo.z);
        w = 1.0f;
    }
};

/* a point moved to the world / to the object's space, as a temporary */
struct SoulToWorld : Vec4 {
    SoulToWorld(SoultreeObject *o, const Vec4 *p) { SoultreeObject_PointToWorld(this, o, p); }
};
struct SoulToLocal : Vec4 {
    SoulToLocal(SoultreeObject *o, const Vec4 *p) { SoultreeObject_PointToLocal(this, o, p); }
};

/* 0x00167070 (876 B) slot 0x8c: the subtree's bounds in the local frame:
   a sphere (STF_SPHERE; grown by the children's farthest axis distance)
   or the box around the children's boxes */
void SoultreeObject_UpdateTreeBounds(SoultreeObject *self)
{
    SoultreeObject *child;

    if (BIT_OF(self->flags150, 0, 4)) {
        static u32 s_unused = 0xffffffff;                   /* 0x00489100, guarded */

        (void)s_unused;
        SoultreeObject_UpdateWorld(self);
        V4 c;
        float r = 0.0f;
        if (BIT_OF(self->flags150, 0, 2)) {
            *(Vec4 *)&c = SoulToWorld(self, &self->center);
            r = self->radius;
        }
        for (child = self->firstChild; child != NULL; child = child->next)
            SoultreeObject_GrowSphere(child, &c, &r, 1);
        self->boundsCenter = SoulToLocal(self, &c);
        self->boundsHalf.x = r;
        self->boundsHalf.y = r;
        self->boundsHalf.z = r;
        if (!((self->boundsRadius = r) <= 0.0f))
            BIT_OF(self->flags150, 0, 6) = 1;
    } else {
        static u32 s_unused2 = 0xffffffff;                  /* 0x00489108, guarded */

        (void)s_unused2;
        SoultreeObject_UpdateWorld(self);
        Vec4 lo_, hi_;
#define lo (*(V4 *)&lo_)
#define hi (*(V4 *)&hi_)
        lo_.x = lo_.y = lo_.z = 0.0f;
        lo_.w = 1.0f;
        hi_.x = hi_.y = hi_.z = 0.0f;
        hi_.w = 1.0f;
        s32 any = 0;
        float len;
        if (BIT_OF(self->flags150, 0, 2)) {
            any = 1;
            lo = *(V4 *)&self->center - *(V4 *)&self->half;
            hi = *(V4 *)&self->center + *(V4 *)&self->half;
        }
        for (child = self->firstChild; child != NULL; child = child->next)
            SoultreeObject_GrowBox(child, &any, &lo, &hi, self->world, 1);
        *(V4 *)&self->boundsCenter = (lo + hi) * 0.5f;
        *(V4 *)&self->boundsHalf = (hi - lo) * 0.5f;
        len = SQRTF(self->boundsHalf.x * self->boundsHalf.x +
                    self->boundsHalf.y * self->boundsHalf.y +
                    self->boundsHalf.z * self->boundsHalf.z);
        self->boundsRadius = len;
        if (!(len <= 0.0f))
            BIT_OF(self->flags150, 0, 6) = 1;
    }
}
#undef lo
#undef hi

struct Vec4MidT : Vec4 {
    Vec4MidT(const Vec4 &lo, const Vec4 &hi)
    {
        x = 0.5f * (lo.x + hi.x);
        y = 0.5f * (lo.y + hi.y);
        z = 0.5f * (lo.z + hi.z);
        w = 1.0f;
    }
};

/* 0x001673e0 (540 B) the subtree's box in the local frame (center and half
   extents, w 1; either may be NULL), computed afresh */
void SoultreeObject_GetTreeBox(SoultreeObject *self, Vec4 *center, Vec4 *half)
{
    SoultreeObject *child;
    Vec4 lo, hi;
    s32  any;

    SoultreeObject_UpdateWorld(self);
    lo.x = lo.y = lo.z = 0.0f;
    lo.w = 1.0f;
    hi.x = hi.y = hi.z = 0.0f;
    hi.w = 1.0f;
    /* (nothing reads this sum; it only sets the order the compiler numbers
       the fields in, the original's source here is unknown) */
    any = (s32)((lo.y + hi.y) + (lo.z + hi.z));
    any = 0;
    if (BIT_OF(self->flags150, 0, 2)) {
        any = 1;
        lo = Vec4DiffM(self->center, self->half);
        hi = Vec4SumM(self->center, self->half);
    }
    for (child = self->firstChild; child != NULL; child = child->next)
        SoultreeObject_GrowBox(child, &any, &lo, &hi, self->world, 1);
    if (center != NULL)
        *center = Vec4MidT(lo, hi);
    if (half != NULL)
        *half = Vec4HalfM(lo, hi);
}

/* 0x00167600 (292 B) grows the sphere (center, *radius; world terms) by
   the node's own sphere (the largest axis distance of the centers plus its
   radius) or starts it there when empty; with recurse its subtree too */
void SoultreeObject_GrowSphere(SoultreeObject *self, Vec4 *center, float *radius, s32 recurse)
{
    SoultreeObject *child;
    Vec4  p;
    float d;

    if (BIT_OF(self->flags150, 0, 2)) {
        if (!(*radius <= 0.0f)) {
            Vec4 t;

            Vec4_Default(&p);
            SoultreeObject_PointToWorld(&t, self, &self->center);
            p = t;
            d = VU0_MaxDist(&p, center);
            d += self->radius;
            if (!(d <= *radius))
                *radius = d;
        } else {
            Vec4 t;

            *radius = self->radius;
            SoultreeObject_PointToWorld(&t, self, &self->center);
            *center = t;
        }
    }
    if (recurse) {
        for (child = self->firstChild; child != NULL; child = child->next)
            SoultreeObject_GrowSphere(child, center, radius, 1);
    }
}

static inline void Mat_RotateDir(Vec4 *out, const Vec4 *m, const Vec4 *v)
{
    VU0_ROTATE(out, v, m);
}

/* 0x00167730 (716 B) grows the box lo..hi (in frame's terms; *any: not
   empty) by the node's own box turned into frame, as an axis-aligned box;
   with recurse its subtree too */
void SoultreeObject_GrowBox(SoultreeObject *self, s32 *any, Vec4 *lo, Vec4 *hi, const Vec4 *frame,
                            s32 recurse)
{
    SoultreeObject *child;
    Vec4 c, ex, ey, ez, inv[4], m[4];

    if (BIT_OF(self->flags150, 0, 2)) {
        Vec4_Default(&c);
        ex = Vec4Make(self->half.x, 0.0f, 0.0f, 1.0f);
        ey = Vec4Make(0.0f, self->half.y, 0.0f, 1.0f);
        ez = Vec4Make(0.0f, 0.0f, self->half.z, 1.0f);
        SoultreeObject_UpdateWorld(self);
        Mat_InvertRigid(inv, frame);
        Mat_Mul(m, self->world, inv);
        Mat_ApplyPoint(&c, m, &self->center);
        Mat_RotateDir(&ex, m, &ex);
        Mat_RotateDir(&ey, m, &ey);
        Mat_RotateDir(&ez, m, &ez);
        __asm__ __volatile__(
            "lqc2 $vf1, 0(%0)\n" "lqc2 $vf2, 0(%1)\n" "lqc2 $vf3, 0(%2)\n"
            "vabs.xyz $vf4, $vf1\n" "vabs.xyz $vf5, $vf2\n" "vabs.xyz $vf6, $vf3\n"
            "lqc2 $vf8, 0(%3)\n" "lw $8, 0(%4)\n"
            "vadda.xyz $ACC, $vf4, $vf5\n" "vmaddw.xyz $vf7, $vf6, $vf0w\n"
            "lqc2 $vf11, 0(%5)\n" "lqc2 $vf12, 0(%6)\n"
            "vsub.xyz $vf9, $vf8, $vf7\n" "vadd.xyz $vf10, $vf8, $vf7\n" "beqz $8, 1f\n" "nop\n"
            "vmini.wxyz $vf9, $vf9, $vf11\n" "vmax.wxyz $vf10, $vf10, $vf12\n"
            "1:\n" "addi $9, $0, 1\n" "sqc2 $vf9, 0(%5)\n" "sqc2 $vf10, 0(%6)\n" "sw $9, 0(%4)\n"
            : : "r"(&ex), "r"(&ey), "r"(&ez), "r"(&c), "r"(any), "r"(lo), "r"(hi) : "memory", "$8", "$9");
    }
    if (recurse) {
        for (child = self->firstChild; child != NULL; child = child->next)
            SoultreeObject_GrowBox(child, any, lo, hi, frame, 1);
    }
}

/* the tree bounds, recomputed (slot 0x8c) when dirty and forced or empty;
   otherwise only the world matrix (inlined twice) */
static inline void RefreshTreeBounds(SoultreeObject *self)
{
    if (!(!(BIT_OF(self->flags150, 0, 7)))) {
        if (BIT_OF(self->flags150, 0, 3) || !(BIT_OF(self->flags150, 0, 6)))
            ST_CALL(self, ST_SLOT_UPDATE_TREE_BOUNDS, void (*)(SoultreeObject *))(self);
        else
            SoultreeObject_UpdateWorld(self);
    }
}

/* 0x00167a00 (164 B) the subtree's bounds (local frame); either may be
   NULL */
void SoultreeObject_GetTreeBounds(SoultreeObject *self, Vec4 *center, Vec4 *half)
{
    RefreshTreeBounds(self);
    if (center != NULL)
        *center = self->boundsCenter;
    if (half != NULL)
        *half = self->boundsHalf;
}

/* 0x00167ab0 (724 B) the subtree's bounds as an axis-aligned world box,
   the one the search space uses (half: xyz only) */
void SoultreeObject_GetSearchBox(SoultreeObject *self, Vec4 *center, Vec4 *half)
{
    Vec4 ex, ey, ez;

    RefreshTreeBounds(self);
    VU0_SET_DEFAULT(&ex);
    VU0_SET_DEFAULT(&ey);
    VU0_SET_DEFAULT(&ez);
    ex = Vec4Make(self->boundsHalf.x, 0.0f, 0.0f, 1.0f);
    ey = Vec4Make(0.0f, self->boundsHalf.y, 0.0f, 1.0f);
    ez = Vec4Make(0.0f, 0.0f, self->boundsHalf.z, 1.0f);
    SoultreeObject_UpdateWorld(self);
    Mat_ApplyPoint(center, self->world, &self->boundsCenter);
    Mat_ApplyDir(&ex, self->world, ex);
    Mat_ApplyDir(&ey, self->world, ey);
    Mat_ApplyDir(&ez, self->world, ez);
    half->x = Absf(ez.x) + (Absf(ex.x) + Absf(ey.x));
    half->y = Absf(ez.y) + (Absf(ex.y) + Absf(ey.y));
    half->z = Absf(ez.z) + (Absf(ex.z) + Absf(ey.z));
}

/* 0x00167d90 (24 B, missing from the catalog) slot 0x94: self becomes a
   copy of src's tree (with src's later siblings), with no parent */
void SoultreeObject_Clone(SoultreeObject *self, SoultreeObject *src)
{
    self->parent = NULL;
    ST_CALL(self, ST_SLOT_COPY_TREE,
            void (*)(SoultreeObject *, SoultreeObject *, SoultreeObject *))(self, src, self);
}

/* 0x00167db0 (556 B, missing from the catalog) slot 0x98: copies src's
   name, matrix, hidden bit and bounds into dst, then src's later siblings
   and children into new nodes (through self's slot 0x84) */
void SoultreeObject_CopyTree(SoultreeObject *self, SoultreeObject *src, SoultreeObject *dst)
{
    s32 n = 0x40;
    s32 len = strlen(src->name);

    if (n - 1 < len)
        len = n - 1;
    n = len;
    strncpy(dst->name, src->name, n);
    dst->name[n] = '\0';
    Mat_Copy(dst->local, src->local);
    BIT_OF(dst->flags150, 0, 0) = 0;
    BIT_OF(dst->search.flags, 0, 2) = BIT_OF(src->search.flags, 0, 2);
    BIT_OF(dst->flags150, 0, 2) = BIT_OF(src->flags150, 0, 2);
    BIT_OF(dst->flags150, 0, 5) = BIT_OF(src->flags150, 0, 5);
    dst->center = src->center;
    dst->half = src->half;
    dst->radius = src->radius;
    dst->boundsCenter = src->boundsCenter;
    dst->boundsHalf = src->boundsHalf;
    dst->boundsRadius = src->boundsRadius;
    BIT_OF(dst->flags150, 0, 6) = BIT_OF(src->flags150, 0, 6);
    if (src->next != NULL) {
        ST_CALL(self, ST_SLOT_CREATE, void (*)(SoultreeObject *, SoultreeObject **))(self,
                                                                                &dst->next);
        dst->next->parent = dst->parent;
        dst->next->prev = dst;
        {
            SoultreeObject *s = src->next;

            ST_CALL(self, ST_SLOT_COPY_TREE,
                    void (*)(SoultreeObject *, SoultreeObject *, SoultreeObject *))(self, s, dst->next);
        }
    } else {
        dst->next = NULL;
    }
    if (src->firstChild != NULL) {
        ST_CALL(self, ST_SLOT_CREATE, void (*)(SoultreeObject *, SoultreeObject **))(self,
                                                                                &dst->firstChild);
        dst->firstChild->parent = dst;
        {
            SoultreeObject *s = src->firstChild;

            ST_CALL(self, ST_SLOT_COPY_TREE,
                    void (*)(SoultreeObject *, SoultreeObject *, SoultreeObject *))(self, s, dst->firstChild);
        }
    } else {
        dst->firstChild = NULL;
    }
}

/* 0x00167fe0 (152 B) slot 0x90: identity local matrices for self, its
   later siblings and their subtrees */
void SoultreeObject_Reset(SoultreeObject *self)
{
    BIT_OF(self->flags150, 0, 0) = 0;
    VU0_IDENTITY(self->local);
    if (self->next != NULL)
        ST_CALL(self->next, ST_SLOT_RESET, void (*)(SoultreeObject *))(self->next);
    if (self->firstChild != NULL)
        ST_CALL(self->firstChild, ST_SLOT_RESET, void (*)(SoultreeObject *))(self->firstChild);
}

/* 0x00168080 (152 B) enters space with the search box, through a new
   placement */
void SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode)
{
    void *mem = Mem_New(0x30, kFile, 1782);
    Vec4  c, h;

    if (mem != NULL)
        mem = (__typeof__(mem))SearchPlacement_ctor((SearchPlacement *)mem);
    self->placement = (__typeof__(self->placement))mem;
    Vec4_Default(&c);
    Vec4_Default(&h);
    SoultreeObject_GetSearchBox(self, &c, &h);
    Search_Insert(self->placement, &self->search, space, mode, &c, &h, 0.0f);
}

/* 0x00168120 (84 B) moves the placement to the current search box */
void SoultreeObject_UpdateSearch(SoultreeObject *self)
{
    Vec4 c, h;

    if (self->placement != NULL) {
        Vec4_Default(&c);
        Vec4_Default(&h);
        SoultreeObject_GetSearchBox(self, &c, &h);
        Search_Update(self->placement, &self->search, &c, &h, self->boundsRadius);
    }
}

/* 0x00168180 (68 B) leaves the space and deletes the placement */
void SoultreeObject_RemoveFromSpace(SoultreeObject *self)
{
    if (self->placement != NULL) {
        Search_Remove(self->placement, &self->search);
        SearchPlacement_dtor(self->placement, 1);
        self->placement = NULL;
    }
}

/* 0x001681d0 (64 B, missing from the catalog) slot 0x9c: the hidden bit
   saved by Deactivate comes back */
void SoultreeObject_Activate(SoultreeObject *self)
{
    if (!(self->go.flags & GOFLAG_ACTIVE))
        BIT_OF(self->search.flags, 0, 2) = BIT_OF(self->flags150, 0, 1);
    GameObject_Activate(&self->go);
}

/* 0x00168210 (88 B, missing from the catalog) slot 0xa0: an inactive tree
   is hidden (its hidden bit saved) */
void SoultreeObject_Deactivate(SoultreeObject *self)
{
    if (self->go.flags & GOFLAG_ACTIVE) {
        BIT_OF(self->flags150, 0, 1) = BIT_OF(self->search.flags, 0, 2);
        BIT_OF(self->search.flags, 0, 2) = 1;
    }
    GameObject_Deactivate(&self->go);
}

/* 0x00168270 (8 B, missing from the catalog) GameObject vtable slot 6:
   this - 8 */
void SoultreeObject_ActivateThunk(GameObject *go)
{
    SoultreeObject_Activate((SoultreeObject *)((u8 *)go - 8));
}

/* 0x00168280 (8 B, missing from the catalog) GameObject vtable slot 4 */
void SoultreeObject_DeactivateThunk(GameObject *go)
{
    SoultreeObject_Deactivate((SoultreeObject *)((u8 *)go - 8));
}

/* 0x00168290 (8 B, missing from the catalog) GameObject vtable slot 0 */
SoultreeObject *SoultreeObject_DtorThunk(GameObject *go, short flag)
{
    return SoultreeObject_dtor((SoultreeObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041fe78 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041fe90 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041fea0 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041fec8 */
static const void *SoultreeObject_typeinfo_bases[] = {       /* 0x0041fed0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeObject_typeinfo[2] = { "SoultreeObject", SoultreeObject_typeinfo_bases };      /* 0x0041fef0 */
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
void *SoultreeObject_vtable_8[] = {           /* 0x00452f08 */
    (void *)SoultreeObject_typeinfo, (void *)-8, (void *)SoultreeObject_DtorThunk, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)SoultreeObject_DeactivateThunk,
    (void *)GameObject_DeactivateTree, (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoultreeObject_dtor, (void *)SoultreeObject_Load,
    (void *)SoultreeObject_Create, (void *)SoultreeObject_UpdateBounds,
    (void *)SoultreeObject_UpdateTreeBounds, (void *)SoultreeObject_Reset, (void *)SoultreeObject_Clone,
    (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate, (void *)SoultreeObject_Deactivate,
};

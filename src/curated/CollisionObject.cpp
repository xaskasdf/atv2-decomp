/* CollisionObject.cpp - curated reconstruction of TU "CollisionObject.cpp"
 * (0x11e6e0-0x121c3f, asserts at 0x41e050): the collision groups, the
 * CollisionObject base (see curated/collision_object.h) - placement in the
 * search nodes, the collide passes over the objects near (or given, or
 * gathered in a CollisionList) and the filters deciding who collides with
 * whom - the ".col" loader making the mesh and ray shapes, a segment cast
 * through the search nodes, the sphere distances, and the ray-bundle test
 * of a DynamicRayCollisionObject against a mesh. CollisionCharacter.cpp
 * ends before it (with three this-adjusting thunks); ControlInterface.cpp
 * follows at 0x121c40, after this TU's own three thunks.
 *
 * The shapes (0x325f10-) are not curated; the fields of theirs read here
 * are named in local views. Checked against the disassembly (and the
 * readable dump's control flow); the VU0 matrix code is written as plain
 * float math.
 */
#define CURATED_COLLISION_GROUPS_CLASS         /* CollisionGroups' ctor (curated/collision_object.h) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/eco_system.h"         /* EcoInstance, g_ecoSystem; CollisionObject,
                                           CollisionList */
#include "curated/search_node.h"        /* SearchPlacement, NodeSearch, Search_* */
#include "curated/data_access.h"        /* File_OpenShared, File_Close */
#include "curated/bounding_box_tree.h"  /* Box_SegmentHit, BoxTree_*, BoxTree, BoxTreeMesh,
                                           the shapes */
#include "curated/psx_render.h"         /* Mem_*, Stream_Read, g_fileReader, string */
#include "curated/v4.h"                 /* V4: the vector class */

extern "C" char *strncat(char *dst, const char *src, u32 n);                       /* FUN_0036fdf8 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern char  g_collisionDir[];                  /* |v.xyz| (inlined) */
static inline float V4_Length(const V4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* a.b and a.a, one load of a (VU0). (The length's output is declared first:
   an asm's operands are numbered last highest, and the dot takes the lower
   register) */
#ifdef __MWERKS__
#define VU0_DOT_LENSQ(dab, daa, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 0(%3)\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %1\n" \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(daa), "=f"(dab) : "r"(a), "r"(b) : "$2", "memory")
#else
#define VU0_DOT_LENSQ(dab, daa, a, b) \
    do { (dab) = VU0_DOT3((a), (b)); (daa) = VU0_DOT3((a), (a)); } while (0)
#endif

/* the same as a function. (Its call is a statement, which the inliner expands
   before the calls in its arguments: the subtraction passed as b gets its
   objects after this function's, and b's address is coloured before a's) */
static inline void V4_DotLenSq(float &dab, float &daa, const V4 &a, const V4 &b)
{
    VU0_DOT_LENSQ(dab, daa, &a, &b);
}

/* how far p is from the segment (inlined) */
static inline float Seg_Distance(const Vec4 *seg, const Vec4 *p)
{
    V4 d = (const V4 &)seg[1] - (const V4 &)seg[0];
    float dw, dd, t;

    V4_DotLenSq(dw, dd, d, (const V4 &)*p - (const V4 &)seg[0]);
    t = dw / dd;
    t = FMIN(t, 1.0f);
    t = FMAX(t, 0.0f);
    return V4_Length((const V4 &)*p - (d * t + (const V4 &)seg[0]));
}

/* a vector passed by value as one quadword (copied in with lq / sq) */
typedef unsigned int RaysQ128 __attribute__((mode(TI)));
struct Vec4Q { RaysQ128 q; };

/* m's rotation of v, as a vector (inlined). v is taken by value as one quadword: the copy is then a
   block move through both addresses (addiu, addiu, lq, sq), where a reference read the record's
   normal straight from the frame */
static inline void V4_RotateTo(Vec4 *out, Vec4Q v, const Vec4 *m)
{
    V4 r;

    VU0_ROTATE(&r, &v, m);
    *(V4 *)out = r;
}

/* seg against a mesh's tree, in its space (inv) (inlined) */
static inline s32 Mesh_SegmentHit(const Vec4 *seg, const Vec4 *inv, MeshCollision *m)
{
    BoxTree root;

    BoxTree_Init(&root, m->tree.nodes, m->tree.tris);
    return BoxTree_SegmentHit(seg, 0, &root, inv, &m->mesh);
}

/* 0x00405ae0 "geometry\" */

static const char kFile[] = "CollisionObject.cpp";

#define COLLISIONOBJECT_VTABLE  ((void **)CollisionObject_vtable)   /* the shape interface */
#define COLLISIONOBJECT_GO_VTABLE (CollisionObject_vtable_8) /* the GameObject part's */
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)
#define SHAPE_RESET_HIT(o)      SHAPE_FN(o, SHAPE_SLOT_RESET_HIT, void (*)(CollisionObject *))(o)
#define SHAPE_COLLIDE(o, x)     SHAPE_FN(o, SHAPE_SLOT_COLLIDE, \
                                         int (*)(CollisionObject *, CollisionObject *))(o, x)
#define SHAPE_GET_BOUNDS(o, c, h) SHAPE_FN(o, SHAPE_SLOT_GET_BOUNDS, \
                                           void (*)(CollisionObject *, Vec4 *, Vec4 *))(o, c, h)
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */

/* the vector header's origin (static initializer 0x0044c4f0; its axes,
   0x004628d0-0x004628f0, are set there too and not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004628c0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004628d0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004628e0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004628f0 (not used) */

s32   g_collMarkTested = 1;                     /* 0x00404780 the objects tested get COLLF_40 */
s32   g_collMarkHits;                           /* 0x00462900 the objects hit get it */
u8    g_collisionObjectType = 0xff;             /* 0x00460f00 (gp-0x7ff0) */
u8    g_vegetationType = 0xff;                  /* 0x00460f04 (gp-0x7fec) */
u8    g_collFlagsSet[16];                       /* 0x00462d60 [0] cleared by SetFlags, never read (not small data) */

int   Collision_SegmentHit(const Vec4 *seg, CollisionObject *obj, Vec4 *hit, Vec4 *normal);

/* ============================================================ helpers */

/* the inverse of a rigid transform: the rotation transposed (the rows'
   w kept), the position -p R^T */
static inline void Mat_InvertRigid(Vec4 *out, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_MATCOPY(out, m);                /* copied, then inverted in place */
    VU0_INVERT_RIGID(out, out);
#else
    Vec4 r[4];
    s32  i;

    r[0].x = m[0].x; r[0].y = m[1].x; r[0].z = m[2].x; r[0].w = m[0].w;
    r[1].x = m[0].y; r[1].y = m[1].y; r[1].z = m[2].y; r[1].w = m[1].w;
    r[2].x = m[0].z; r[2].y = m[1].z; r[2].z = m[2].z; r[2].w = m[2].w;
    r[3].x = -(m[3].x * r[0].x + m[3].y * r[1].x + m[3].z * r[2].x);
    r[3].y = -(m[3].x * r[0].y + m[3].y * r[1].y + m[3].z * r[2].y);
    r[3].z = -(m[3].x * r[0].z + m[3].y * r[1].z + m[3].z * r[2].z);
    r[3].w = m[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* v.x m[0] + v.y m[1] + v.z m[2], w 1 (a direction) */
static inline void Mat_RotateVec(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_Rotate(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    VEC4_SET(&r, m[0].x * a.x + m[1].x * a.y + m[2].x * a.z, m[0].y * a.x + m[1].y * a.y + m[2].y * a.z,
             m[0].z * a.x + m[1].z * a.y + m[2].z * a.z, 1.0f);
    *out = r;
#endif
}

/* the same plus m[3] (a point), w 1 */
static inline void Mat_TransformPoint(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_TRANSFORM(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    VEC4_SET(&r, m[0].x * a.x + m[1].x * a.y + m[2].x * a.z + m[3].x, m[0].y * a.x + m[1].y * a.y + m[2].y * a.z + m[3].y,
             m[0].z * a.x + m[1].z * a.y + m[2].z * a.z + m[3].z, 1.0f);
    *out = r;
#endif
}

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
}

/* the hit record's ctor, inlined */
/* (a block in the caller: its temporary is the caller's) */
#define CollisionHit_Init(h) \
    { \
    VU0_SET_DEFAULT_ARRAY(&(h)->field_00, &(h)->field_00 + 2); \
    VU0_SET_DEFAULT(&(h)->normal); \
    VU0_SET_DEFAULT(&(h)->point); \
    VU0_SET_DEFAULT(&(h)->field_40); \
    VU0_SET_DEFAULT(&(h)->field_50); \
    VU0_SET_DEFAULT(&(h)->field_60); \
    (h)->field_00 = s_origin; \
    (h)->field_10 = s_origin; \
    (V4 &)(h)->normal = V4(0.0f, 0.0f, 0.0f, 1.0f); \
    (h)->segCount = 0; \
    (h)->field_94 = NULL; \
    (h)->segs = NULL; \
    (h)->dists = NULL; \
    (h)->normals = NULL; \
    (h)->field_88 = NULL; \
    (h)->hits = NULL; \
    (h)->points = NULL; \
    (h)->t = 1.0f; \
    } 

/* (0, 0, 0, 1) (vf0) */
static inline void Vec4_SetW1(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a hit on obj: COLLF_HIT, the callbacks of both */
static inline void CollisionObject_Hit(CollisionObject *self, CollisionObject *obj)
{
    BIT_OF(self->collFlags, 0, 5) = 1;
    if (self->onContact != NULL)
        self->onContact(self, obj);
    if (obj->onHit != NULL)
        obj->onHit(obj, self);
}

/* the same, marking obj with g_collMarkHits */
static inline void CollisionObject_HitMarked(CollisionObject *self, CollisionObject *obj)
{
    BIT_OF(self->collFlags, 0, 5) = 1;
    if (g_collMarkHits)
        BIT_OF(obj->collFlags, 0, 6) = 1;
    if (self->onContact != NULL)
        self->onContact(self, obj);
    if (obj->onHit != NULL)
        obj->onHit(obj, self);
}

/* eco's x and z on a (0, 0, 0, 1) vector (inlined) */
static inline void EcoInstance_GroundXZ(EcoInstance *eco, Vec4 *pos)
{
    Vec4_SetW1(pos);
    pos->x = (float)eco->pos[0] * g_ecoSystem->posScale;
    pos->z = (float)eco->pos[2] * g_ecoSystem->posScale;
}

/* an instance's position, on the ground plane */
static inline void EcoInstance_GroundPos(EcoInstance *eco, Vec4 *pos)
{
    Vec4_SetW1(pos);
    pos->x = (float)eco->pos[0] * g_ecoSystem->posScale;
    pos->y = 0.0f;
    pos->z = (float)eco->pos[2] * g_ecoSystem->posScale;
}

/* obj is in the list (an inline of the filters) */
static inline s32 List_Has(CollisionObject **list, s32 count, CollisionObject *obj)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if (list[i] == obj)
            return 1;
    }
    return 0;
}

/* ========================================================== the groups */

static CollisionGroups s_collisionGroups;       /* 0x00462910 */

/* 0x0011e6e0 (12 B) */
CollisionGroups *CollisionGroups_ctor(CollisionGroups *self)
{
    self->count = 0;
    return self;
}

/* 0x0011e6f0 (168 B) name's bit, added when new (no check against 32) */
u32 CollisionGroups_Add(CollisionGroups *self, const char *name)
{
    s32 i;
    u32 bit;
    char *n;

    for (i = 0, n = self->names[0]; i < self->count; n += sizeof(self->names[0]), i++) {
        if (stricmp(name, n) == 0)
            return 1 << i;
    }
    bit = 1;
    bit <<= self->count;
    strcpy(self->names[self->count], name);
    self->count++;
    return bit;
}

/* the groups, made by the static initializer (0x0044c4f0) with the bits
   in this order (g_collisionGroups is &s_collisionGroups statically; the
   initializer constructs the object) */
CollisionGroups *g_collisionGroups = &s_collisionGroups;  /* 0x00404788 */
u32   g_collSoftFoliage = CollisionGroups_Add(g_collisionGroups, "SOFTFOLIAGE");     /* 0x00462d18 */
u32   g_collSolidFoliage = CollisionGroups_Add(g_collisionGroups, "SOLIDFOLIAGE");   /* 0x00462d20 */
u32   g_collPhysicsBody = CollisionGroups_Add(g_collisionGroups, "PHYSICSBODY");     /* 0x00462d28 */
u32   g_collPhysicsObject = CollisionGroups_Add(g_collisionGroups, "PHYSICSOBJECT"); /* 0x00462d30 */
u32   g_collStaticObject = CollisionGroups_Add(g_collisionGroups, "STATICOBJECT");   /* 0x00462d38 */
u32   g_collTrigger = CollisionGroups_Add(g_collisionGroups, "TRIGGER");             /* 0x00462d40 */
u32   g_collCharacter = CollisionGroups_Add(g_collisionGroups, "CHARACTER");         /* 0x00462d48 */
u32   g_collVehicle = CollisionGroups_Add(g_collisionGroups, "VEHICLE");             /* 0x00462d50 */
u32   g_collRider = CollisionGroups_Add(g_collisionGroups, "RIDER");                 /* 0x00462d58 */

/* 0x0011e7a0 (56 B) a word of the file (also used by the shapes' loaders) */
int Collision_ReadS32(s64 file, s32 *out)
{
    Stream_Read(g_fileReader, file, out, 4, 1);
    return 1;
}

/* ===================================================== the object */

/* 0x0011e7e0 (736 B) (built without optimization) */
CollisionObject *CollisionObject_ctor(CollisionObject *volatile self, int active)
{
    Vec4 far;

    self->search.field_0 = 0;                   /* (the SearchableObject ctor) */
    self->search.field_2 = 0xff;
    BIT_OF(self->search.flags, 0, 0) = 0;
    BIT_OF(self->search.flags, 0, 1) = 0;
    BIT_OF(self->search.flags, 0, 2) = 0;
    GameObject_ctor(&self->node, active);
    self->shapeVptr = COLLISIONOBJECT_VTABLE;
    self->node.vptr = COLLISIONOBJECT_GO_VTABLE;
    Vec4_SetW1(&self->center);
    Vec4_SetW1(&self->prevCenter);
    if (g_collisionObjectType == 0xff)
        g_collisionObjectType = TypeRegistry_GetId(g_typeRegistry, "CollisionObject");
    if (g_vegetationType == 0xff)
        g_vegetationType = TypeRegistry_GetId(g_typeRegistry, "Vegetation");
    self->search.field_2 = TypeRegistry_GetId(g_typeRegistry, "CollisionObject");
    self->type = 0;
    self->hit = NULL;
    BIT_OF(self->collFlags, 0, 5) = 0;
    self->onContact = NULL;
    self->onHit = NULL;
    self->field_bc = 0;
    self->field_be = 0;
    BIT_OF(self->collFlags, 0, 6) = 0;
    BIT_OF(self->collFlags, 0, 0) = 0;
    BIT_OF(self->collFlags, 0, 1) = 1;
    BIT_OF(self->collFlags, 0, 2) = 1;
    self->mask = 0xffffffff;
    self->paired = 1;
    self->contactMode = 1;
    self->groupMode = 1;
    self->pairs = NULL;
    self->contacts = NULL;
    self->pairCount = 0;
    self->contactCount = 0;
    self->groups = NULL;
    self->groupCount = 0;
    self->field_70 = 0;
    self->field_74 = 0;
    self->owner = NULL;
    self->field_7c = NULL;
    self->field_80 = 0;
    self->field_84 = 0;
    self->field_85 = 0;
    BIT_OF(self->collFlags, 0, 4) = 0;
    self->clearance = 0.0f;
    far.x = 0.0f;
    far.y = -10000.0f;
    far.z = 0.0f;
    far.w = 1.0f;
    self->prevCenter = far;
    self->placement = NULL;
    return self;
}

/* 0x0011eac0 (204 B) shape slot DTOR, GameObject slot 0 (thunk 0x121c30):
   the placement and the lists freed (the hit is the shape's) */
CollisionObject *CollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = COLLISIONOBJECT_VTABLE;
        self->node.vptr = COLLISIONOBJECT_GO_VTABLE;
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        if (self->pairs != NULL)
            Mem_Free(self->pairs, kFile, 200);
        if (self->contacts != NULL)
            Mem_Free(self->contacts, kFile, 204);
        if (self->groups != NULL)
            Mem_Free(self->groups, kFile, 208);
        GameObject_dtor(&self->node, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0011eb90 (136 B) the flags 2, 4, 8: COLLF_ACTIVE, _TARGET, _STATIC */
GameObject *CollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    BIT_OF(self->collFlags, 0, 3) = (flags & 8) ? 1 : 0;
    BIT_OF(self->collFlags, 0, 1) = (flags & 2) ? 1 : 0;
    BIT_OF(self->collFlags, 0, 2) = (flags & 4) ? 1 : 0;
    g_collFlagsSet[0] = 0;
    return GameObject_Self(&self->node);
}

/* 0x0011ec20 (56 B) shape slot FREE_HIT */
void CollisionObject_FreeHit(CollisionObject *self)
{
    if (self->hit != NULL)
        Mem_Delete(self->hit);
    self->hit = NULL;
}

/* 0x0011ec60 (8 B) shape slot KEYDOWN, GameObject slot 23 (thunk 0x121c10) */
int CollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->node, a, b);
}

/* 0x0011ec70 (48 B) shape slot RESET_HIT */
void CollisionObject_ResetHit(CollisionObject *self)
{
    BIT_OF(self->collFlags, 0, 5) = 0;
    g_collResultCount = 0;
    g_collResultUsed = 0;
}

/* 0x0011eca0 (52 B) the shape updated, then re-placed */
void CollisionObject_Update(CollisionObject *self)
{
    SHAPE_FN(self, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(self);
    CollisionObject_Replace(self);
}

/* 0x0011ece0 (52 B) the shape's matrix set, then re-placed */
void CollisionObject_UpdateMatrix(CollisionObject *self, const Vec4 *m)
{
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, m);
    CollisionObject_Replace(self);
}

/* 0x0011ed20 (216 B) placed into space by its method mode; a static one
   through a placement dropped at once (not tracked) */
void CollisionObject_Place(CollisionObject *self, void *space, s32 mode)
{
    u8 tmp[0x30];                               /* a SearchPlacement */
    SearchPlacement *p;
    Vec4 center, half;

    SearchPlacement_ctor((SearchPlacement *)tmp);
    if (BIT_OF(self->collFlags, 0, 3)) {
        p = (SearchPlacement *)tmp;
    } else {
        SearchPlacement *q = (SearchPlacement *)Mem_New(0x30, kFile, 0x12e);

        if (q != NULL)
            q = SearchPlacement_ctor(q);
        p = self->placement = q;
    }
    Vec4_SetW1(&center);
    Vec4_SetW1(&half);
    SHAPE_GET_BOUNDS(self, &center, &half);
    Search_Insert(p, &self->search, space, mode, &center, &half, 0.0f);
    SearchPlacement_dtor((SearchPlacement *)tmp, -1);
}

/* 0x0011ee00 (96 B) moved to its bounds now */
void CollisionObject_Replace(CollisionObject *self)
{
    Vec4 center, half;

    if (self->placement != NULL) {
        Vec4_SetW1(&center);
        Vec4_SetW1(&half);
        SHAPE_GET_BOUNDS(self, &center, &half);
        Search_Update(self->placement, &self->search, &center, &half, self->radius);
    }
}

/* 0x0011ee60 (68 B) */
void CollisionObject_Remove(CollisionObject *self)
{
    if (self->placement != NULL) {
        Search_Remove(self->placement, &self->search);
        SearchPlacement_dtor(self->placement, 1);
        self->placement = NULL;
    }
}

#define LIST_HAS(in, list, count, obj) \
    do { \
        in = 0; \
        for (i = 0; i < (count); i++) { \
            if ((list)[i] == (obj)) { \
                in = 1; \
                break; \
            } \
        } \
    } while (0)

/* 0x0011eeb0 (1024 B) self may collide with other: other a target and
   active, in self's mask; both sides' pair and contact lists, then their
   group lists */
int CollisionObject_CanCollide(CollisionObject *self, CollisionObject *other)
{
    u32 group;
    s32 in, i;

    if (other == self)
        return 0;
    if (!BIT_OF(other->collFlags, 0, 2))
        return 0;
    if (!BIT_OF(other->node.flags, 0, 0))
        return 0;
    group = other->field_80;
    if (!(self->mask & group))
        return 0;
    if (self->pairCount > 0) {
        LIST_HAS(in, self->pairs, self->pairCount, other);
        if (in && self->paired == 1)
            return 0;
        if (!in && self->paired == 0)
            return 0;
    }
    if (other->pairCount > 0) {
        LIST_HAS(in, other->pairs, other->pairCount, self);
        if (in && other->paired == 1)
            return 0;
        if (!in && other->paired == 0)
            return 0;
    }
    if (self->contactCount > 0) {
        LIST_HAS(in, self->contacts, self->contactCount, other);
        if (in && self->contactMode == 1)
            return 0;
        if (!in && self->contactMode == 0)
            return 0;
    }
    if (other->contactCount > 0) {
        LIST_HAS(in, other->contacts, other->contactCount, self);
        if (in && other->contactMode == 1)
            return 0;
        if (!in && other->contactMode == 0)
            return 0;
    }
    if (self->groupMode == 1) {
        for (i = 0; i < self->groupCount; i++) {
            if (group & self->groups[i])
                return 0;
        }
    } else {
        in = 0;
        for (i = 0; i < self->groupCount; i++) {
            if (group & self->groups[i])
                in = 1;
        }
        if (!in)
            return 0;
    }
    if (other->groupMode == 1) {
        for (i = 0; i < other->groupCount; i++) {
            if (self->field_80 & other->groups[i])
                return 0;
        }
    } else {
        in = 0;
        for (i = 0; i < other->groupCount; i++) {
            if (self->field_80 & other->groups[i])
                in = 1;
        }
        if (!in)
            return 0;
    }
    return 1;
}

/* 0x0011f2b0 (8 B) shape slot COLLIDE */
int CollisionObject_Touches(CollisionObject *self, CollisionObject *other)
{
    return 0;
}

/* sqrt(x) as 1 / rsqrt(1, x) (inlined: its temporary goes above the
   caller's min/max ones) */
static inline float CollisionObject_Sqrt(float x)
{
    return 1.0f / (RSQRTF(1.0f, x));
}

/* 0x0011f2c0 (1756 B) the objects near tested (vegetation too, unless
   COLLF_01): each one touched is a hit. The distance to the nearest
   other is kept as the clearance; with lazy nothing is tested while the
   moves since have not used it up. That distance (0 after a hit, FLT_MAX
   when not COLLF_ACTIVE) */
float CollisionObject_Collide(CollisionObject *self, s32 lazy)
{
    Vec4 center, half, areaMin, areaMax;
    NodeSearch search;
    Vec4 pos, move, far;
    EcoInstance *eco;
    CollisionObject *obj;
    float len2, moved, nearest, d;
    s32 i, twoMethods;
    SearchExtra *e;

    if (!BIT_OF(self->collFlags, 0, 1)) {
        BIT_OF(self->collFlags, 0, 5) = 0;
        return 3.4028235e38f;
    }
    static s32 s_unused = -1;                   /* 0x00462e68, guarded */

    (void)s_unused;
    VEC4_SET(&move, self->center.x - self->prevCenter.x, self->center.y - self->prevCenter.y, self->center.z - self->prevCenter.z, 1.0f);
    len2 = (move.x * move.x + move.y * move.y) + move.z * move.z;
    if (len2 == 0.0f)
        moved = 0.0f;
    else
        moved = CollisionObject_Sqrt(len2);    /* (rsqrt.s) */
    self->clearance -= moved;
    self->prevCenter = self->center;
    if (lazy != 0 && !(self->clearance <= 0.0f))
        return self->clearance;
    self->clearance = 0.0f;
    Vec4_SetW1(&center);
    Vec4_SetW1(&half);
    Vec4_SetW1(&areaMin);
    Vec4_SetW1(&areaMax);
    NodeSearch_Init(&search);
    SHAPE_RESET_HIT(self);
    BIT_OF(self->collFlags, 0, 4) = 1;
    SHAPE_GET_BOUNDS(self, &center, &half);
    NodeSearch_Begin(&search, self->placement, 1, &center, &half, &areaMin, &areaMax, 1);
    /* the nearest edge of the area searched */
    {
        float x0 = center.x - half.x - areaMin.x;
        float z0 = center.z - half.z - areaMin.z;
        float x1 = areaMax.x - (center.x + half.x);
        float z1 = areaMax.z - (center.z + half.z);

        nearest = FMIN(FMIN(FMIN(x0, z0), x1), z1);
    }
    while ((obj = (CollisionObject *)NodeSearch_Next(&search)) != NULL) {
        if (obj->search.field_2 == g_collisionObjectType) {
            BIT_OF(obj->collFlags, 0, 4) = 1;
            d = CollisionObject_Distance(self, obj);
            if (d == 0.0f) {
                nearest = 0.0f;
                if (CollisionObject_CanCollide(self, obj) && SHAPE_COLLIDE(self, obj))
                    CollisionObject_Hit(self, obj);
            } else if (d < nearest) {
                nearest = d;
                if (lazy != 0 && nearest < self->clearance)
                    lazy <<= 1;                 /* (as the original: only its being nonzero
                                                   is read) */
            }
        } else if (!BIT_OF(self->collFlags, 0, 0) && obj->search.field_2 == g_vegetationType) {
            eco = (EcoInstance *)obj;
            EcoInstance_GroundXZ(eco, &pos);
            d = CollisionObject_DistanceXZ(self, &pos, EcoInstance_Width(eco));
            if (d == 0.0f) {
                for (i = 0; i < EcoInstance_ShapeCount(eco); i++) {
                    obj = EcoInstance_PlaceCollider(eco, i);
                    if (obj != NULL) {
                        BIT_OF(obj->collFlags, 0, 4) = 1;
                        nearest = 0.0f;
                        if (SHAPE_COLLIDE(self, obj))
                            CollisionObject_Hit(self, obj);
                    }
                }
            } else if (lazy != 0 && d < nearest) {
                nearest = d;
                if (lazy != 0 && nearest < self->clearance)
                    lazy <<= 1;
            }
        }
    }
    /* the nodes with a second method: searched again, for the objects
       touching only */
    twoMethods = 0;
    for (e = (SearchExtra *)self->placement; e != NULL; e = e->next) {
        if (e->node->method1 != e->node->method2)
            twoMethods = 1;
    }
    if (twoMethods) {
        NodeSearch_Begin(&search, self->placement, 2, &center, &half, NULL, NULL, 0);
        while ((obj = (CollisionObject *)NodeSearch_Next(&search)) != NULL) {
            if (obj->search.field_2 != g_collisionObjectType)
                continue;
            BIT_OF(obj->collFlags, 0, 4) = 1;
            if (CollisionObject_Distance(self, obj) == 0.0f &&
                CollisionObject_CanCollide(self, obj) && SHAPE_COLLIDE(self, obj))
                CollisionObject_Hit(self, obj);
        }
    }
    if (BIT_OF(self->collFlags, 0, 5)) {
        VEC4_SET(&far, 0.0f, -10000.0f, 0.0f, 1.0f);
        self->prevCenter = far;                 /* (the next Collide tests again) */
        nearest = 0.0f;
    }
    self->clearance = nearest;
    return nearest;
}

/* 0x0011f9a0 (904 B) the same against objs only (no clearance): hit */
int CollisionObject_CollideWith(CollisionObject *self, s32 count, CollisionObject **objs)
{
    s32 i;
    CollisionObject *obj;
    Vec4 pos;
    EcoInstance *eco;
    s32 k;

    BIT_OF(self->collFlags, 0, 4) = 1;
    SHAPE_RESET_HIT(self);
    for (i = 0; i < count; i++) {
        if ((obj = objs[i])->search.field_2 == g_collisionObjectType) {
            BIT_OF(obj->collFlags, 0, 4) = 1;
            if (g_collMarkTested)
                BIT_OF(obj->collFlags, 0, 6) = 1;
            if (CollisionObject_Distance(self, obj) == 0.0f &&
                CollisionObject_CanCollide(self, obj) && SHAPE_COLLIDE(self, obj))
                CollisionObject_HitMarked(self, obj);
        } else if (!(self->collFlags & COLLF_01) && g_vegetationType == obj->search.field_2) {
            eco = (EcoInstance *)obj;
            EcoInstance_GroundPos(eco, &pos);
            if (CollisionObject_DistanceXZ(self, &pos, EcoInstance_Width(eco)) == 0.0f) {
                for (k = 0; k < EcoInstance_ShapeCount(eco); k++) {
                    obj = EcoInstance_PlaceCollider(eco, k);
                    BIT_OF(obj->collFlags, 0, 4) = 1;
                    if (SHAPE_COLLIDE(self, obj))
                        CollisionObject_HitMarked(self, obj);
                }
            }
        }
    }
    return BIT_OF(self->collFlags, 0, 5);
}

/* 0x0011fd30 (856 B) the same against the objects list gathers near it
   (within the radius; no distance test): hit */
int CollisionObject_CollideList(CollisionObject *self, CollisionList *list)
{
    s32 i;
    CollisionObject *obj;
    Vec4 pos;
    EcoInstance *eco;
    s32 k;

    BIT_OF(self->collFlags, 0, 4) = 1;
    SHAPE_RESET_HIT(self);
    CollisionList_Gather(list, self, 3);
    for (i = 0; i < list->count; i++) {
        if (!(list->entries[i].dist <= self->radius))
            continue;
        obj = list->entries[i].obj;
        if (obj->search.field_2 == g_collisionObjectType) {
            BIT_OF(obj->collFlags, 0, 4) = 1;
            if (g_collMarkTested)
                BIT_OF(obj->collFlags, 0, 6) = 1;
            if (CollisionObject_CanCollide(self, obj) && SHAPE_COLLIDE(self, obj))
                CollisionObject_HitMarked(self, obj);
        } else if (!(self->collFlags & COLLF_01) && obj->search.field_2 == g_vegetationType) {
            eco = (EcoInstance *)obj;
            EcoInstance_GroundPos(eco, &pos);   /* (unused, as the original) */
            for (k = 0; k < EcoInstance_ShapeCount(eco); k++) {
                obj = EcoInstance_PlaceCollider(eco, k);
                BIT_OF(obj->collFlags, 0, 4) = 1;
                if (SHAPE_COLLIDE(self, obj))
                    CollisionObject_HitMarked(self, obj);
            }
        }
    }
    return BIT_OF(self->collFlags, 0, 5);
}

/* 0x00120090 (36 B) shape slot TICK, GameObject slot 12 (thunk 0x121c20) */
int CollisionObject_Tick(CollisionObject *self, float dt)
{
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* ============================================================ the lists */

/* 0x001200c0 (8 B) */
void CollisionObject_SetPaired(CollisionObject *self, s32 paired)
{
    self->paired = paired;
}

/* 0x001200d0 (232 B) once; into a cleared entry when there is one */
void CollisionObject_AddPair(CollisionObject *self, CollisionObject *other)
{
    s32 i;

    for (i = 0; i < self->pairCount; i++) {
        if (self->pairs[i] == other)
            return;
    }
    for (i = 0; i < self->pairCount; i++) {
        if (self->pairs[i] == NULL) {
            self->pairs[i] = other;
            return;
        }
    }
    self->pairs = (CollisionObject **)Mem_Realloc(self->pairs, (self->pairCount + 1) * 4, kFile, 0x425);
    self->pairs[self->pairCount] = other;
    self->pairCount++;
}

/* 0x001201c0 (76 B) its entry cleared */
void CollisionObject_RemovePair(CollisionObject *self, CollisionObject *other)
{
    s32 i;

    for (i = 0; i < self->pairCount; i++) {
        if (self->pairs[i] == other) {
            self->pairs[i] = NULL;
            return;
        }
    }
}

/* 0x00120210 (8 B) */
void CollisionObject_SetContactMode(CollisionObject *self, s32 mode)
{
    self->contactMode = mode;
}

/* 0x00120220 (232 B) */
void CollisionObject_AddContact(CollisionObject *self, CollisionObject *other)
{
    s32 i;

    for (i = 0; i < self->contactCount; i++) {
        if (self->contacts[i] == other)
            return;
    }
    for (i = 0; i < self->contactCount; i++) {
        if (self->contacts[i] == NULL) {
            self->contacts[i] = other;
            return;
        }
    }
    self->contacts = (CollisionObject **)Mem_Realloc(self->contacts, (self->contactCount + 1) * 4, kFile, 0x453);
    self->contacts[self->contactCount] = other;
    self->contactCount++;
}

/* 0x00120310 (76 B) */
void CollisionObject_RemoveContact(CollisionObject *self, CollisionObject *other)
{
    s32 i;

    for (i = 0; i < self->contactCount; i++) {
        if (self->contacts[i] == other) {
            self->contacts[i] = NULL;
            return;
        }
    }
}

/* 0x00120360 (64 B) */
void CollisionObject_ClearContacts(CollisionObject *self)
{
    if (self->contacts != NULL) {
        Mem_Free(self->contacts, kFile, 0x466);
        self->contacts = NULL;
    }
    self->contactCount = 0;
}

/* 0x001203a0 (8 B) */
void CollisionObject_SetGroupMode(CollisionObject *self, s32 mode)
{
    self->groupMode = mode;
}

/* 0x001203b0 (232 B) */
void CollisionObject_AddGroup(CollisionObject *self, u32 groups)
{
    s32 i;

    for (i = 0; i < self->groupCount; i++) {
        if (groups == self->groups[i])
            return;
    }
    for (i = 0; i < self->groupCount; i++) {
        if (self->groups[i] == 0) {
            self->groups[i] = groups;
            return;
        }
    }
    self->groups = (u32 *)Mem_Realloc(self->groups, (self->groupCount + 1) * 4, kFile, 0x489);
    self->groups[self->groupCount] = groups;
    self->groupCount++;
}

/* 0x001204a0 (64 B) */
void CollisionObject_ClearGroups(CollisionObject *self)
{
    if (self->groups != NULL) {
        Mem_Free(self->groups, kFile, 0x4a4);
        self->groups = NULL;
    }
    self->groupCount = 0;
}

/* 0x001204e0 (12 B) */
void CollisionObject_SetOwner(CollisionObject *self, void *owner, u32 groups)
{
    self->owner = owner;
    self->field_80 = groups;
}

/* 0x001204f0 (8 B) shape slot UPDATE */
void CollisionObject_UpdateShape(CollisionObject *self)
{
}

/* 0x00120500 (8 B) shape slot SET_MATRIX */
void CollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m)
{
}

/* ============================================================ loading */

/* 0x00120510 (932 B) name (in the collision folder) as a ".col" file:
   the shape its type says - 0 a mesh, 1 meshes, 2 segments - with flags
   (SetFlags), loaded for owner (or shared with the object holding the
   file already). NULL when the file is missing or not a version 1 "col" */
CollisionObject *CollisionObject_Load(void *owner, const char *name, u32 flags)
{
    char path[0x110];
    char *ext;
    s64 file;
    void *shared;
    s32 type;
    s32 magic;
    char tag[4];
    s32 version;
    CollisionObject *obj = NULL;

    if (g_collisionDir[0] != '\0') {
        strcpy(path, g_collisionDir);
        if (g_collisionDir[strlen(g_collisionDir) - 1] != '\\')
            strncat(path, "\\", 0x7f);
        strcat(path, name);
    } else {
        strcpy(path, name);
    }
    ext = strrchr(path, '.');
    if (ext != NULL)
        strcpy(ext, ".col");
    else
        strcat(path, ".col");
    file = -1;
    shared = NULL;
    if (!File_OpenShared(g_fileReader, path, "rb", &file, (struct TextureMap **)&shared, 1))
        return NULL;
    if (shared != NULL) {
        type = ((s32 *)shared)[1];
    } else {
        Stream_Read(g_fileReader, file, &magic, 1, 4);
        Stream_Read(g_fileReader, file, tag, 4, 1);
        Stream_Read(g_fileReader, file, &version, 4, 1);
        if (magic != 1234 || stricmp(tag, "col") != 0 || version != 1) {
            File_Close(g_fileReader, file);
            return NULL;
        }
        Collision_ReadS32(file, &type);
    }
    switch (type) {
    case COLLTYPE_SOULTREE: {
        CollisionObject *o;

        o = (CollisionObject *)Mem_New(0x200, kFile, 0x4f2);
        if (o != NULL)
            o = SoultreeCollisionObject_ctor(o, 1);
        SoultreeCollisionObject_SetFlags(o, flags);
        if (shared != NULL)
            SoultreeCollisionObject_Share(o, (SoultreeNode *)owner, (MeshShared *)shared);
        else
            SoultreeCollisionObject_LoadCol(o, (SoultreeNode *)owner, file);
        obj = o;
        break;
    }
    case COLLTYPE_HIERARCHY: {
        CollisionObject *o;

        o = (CollisionObject *)Mem_New(0x1d0, kFile, 0x506);
        if (o != NULL)
            o = SoultreeHierarchyCollisionObject_ctor(o, 1);
        SoultreeHierarchyCollisionObject_SetFlags(o, flags);
        if (shared != NULL)
            SoultreeHierarchyCollisionObject_Share(o, (SoultreeNode *)owner,
                                                   (HierarchyShared *)shared);
        else
            SoultreeHierarchyCollisionObject_LoadCol(o, (SoultreeNode *)owner, file);
        obj = o;
        break;
    }
    case COLLTYPE_RAY: {
        CollisionObject *o;

        o = (CollisionObject *)Mem_New(0x130, kFile, 0x513);
        if (o != NULL)
            o = RayCollisionObject_ctor(o, 1);
        RayCollisionObject_SetFlags(o, flags);
        RayCollisionObject_LoadCol(o, (SoultreeNode *)owner, file);
        obj = o;
        break;
    }
    }
    File_Close(g_fileReader, file);
    return obj;
}

/* =========================================================== the casts */

/* p = seg[0] + t (seg[1] - seg[0]), w 1 */
static inline void Seg_Point(Vec4 *out, const Vec4 *seg, float t)
{
    Vec4 d, s;

    VEC4_SET(&d, seg[1].x - seg[0].x, seg[1].y - seg[0].y, seg[1].z - seg[0].z, 1.0f);
    VEC4_SET(&s, t * d.x, t * d.y, t * d.z, 1.0f);
    out->x = s.x + seg[0].x;
    out->y = s.y + seg[0].y;
    out->z = s.z + seg[0].z;
    out->w = 1.0f;
}

/* 0x001208c0 (1812 B) the segment seg[0] .. seg[1] against obj's meshes
   (when its sphere is near enough): nonzero with the first hit's point
   and normal, in world space */
int Collision_SegmentHit(const Vec4 *seg, CollisionObject *obj, Vec4 *hit, Vec4 *normal)
{
    CollisionHit rec;
    Vec4 inv[4];
    float t;
    MeshCollision *m;
    MeshHierarchyCollision *h;
    s32 i, r;

    if (!(obj->node.flags & GOFLAG_ACTIVE))
        return 0;
    if (Seg_Distance(seg, &obj->center) < obj->radius) {
        CollisionHit_Init(&rec);
        switch (obj->type) {
        case COLLTYPE_SOULTREE:
            m = (MeshCollision *)obj;
            Collision_SetHit(&rec);
            Mat_InvertRigid(inv, m->world);
            r = Mesh_SegmentHit(seg, inv, m);
            if (r != 0) {
                *(V4 *)hit = ((const V4 &)seg[1] - (const V4 &)seg[0]) * rec.t + (const V4 &)seg[0];
                V4_RotateTo(normal, *(const Vec4Q *)&rec.normal, m->world);
            }
            return r;
        case COLLTYPE_HIERARCHY:
            h = (MeshHierarchyCollision *)obj;
            Collision_SetHit(&rec);
            Mat_InvertRigid(inv, h->world);
            if (Box_SegmentHit(&h->boxCenter, &h->boxHalf, &seg[0], &seg[1], inv)) {
                for (i = 0; i < h->childCount; i++) {
                    m = h->children[i];
                    Mat_InvertRigid(inv, m->world);
                    if (Mesh_SegmentHit(seg, inv, m)) {
                        *(V4 *)hit = ((const V4 &)seg[1] - (const V4 &)seg[0]) * rec.t + (const V4 &)seg[0];
                        V4_RotateTo(normal, *(const Vec4Q *)&rec.normal, m->world);
                        return 1;
                    }
                }
            }
            return 0;
        case COLLTYPE_RAY:
        case COLLTYPE_DYNAMIC_RAY:
            return 0;
        }
    }
    return 0;
}

/* 0x00120fe0 (692 B) the segment cast through the nodes around it (from
   from, the default placement when NULL; mode 1 searches the second
   methods too): the objects in groups, but not in ignore, and the
   vegetation unless objectsOnly. seg[1] is pulled back to each hit;
   nonzero with the nearest one's point and normal */
int Collision_RayCast(Vec4 *seg, Vec4 *hit, Vec4 *normal, s32 objectsOnly,
                      s32 ignoreCount, CollisionObject **ignore, u32 groups,
                      SearchPlacement *from, s32 mode)
{
    Vec4 center, half;
    NodeSearch search;
    CollisionObject *obj;
    EcoInstance *eco;
    s32 any = 0, skip, i, j;
    u32 mask;

    Vec4_SetW1(&center);
    Vec4_SetW1(&half);
    center.x = (seg[0].x + seg[1].x) * 0.5f;
    center.y = 0.0f;
    center.z = (seg[0].z + seg[1].z) * 0.5f;
    half.x = (seg[0].x - seg[1].x) * 0.5f;
    half.y = 1.7014117e38f;                     /* 0x7effffff */
    half.z = (seg[0].z - seg[1].z) * 0.5f;
    if (half.x < 0.0f)
        half.x = -half.x;
    if (half.z < 0.0f)
        half.z = -half.z;
    NodeSearch_Init(&search);
    mask = 1;
    if (mode == 1)
        mask |= 2;
    NodeSearch_Begin(&search, from, mask, &center, &half, NULL, NULL, 1);
    while ((obj = (CollisionObject *)NodeSearch_Next(&search)) != NULL) {
        if (obj->search.field_2 == g_collisionObjectType) {
            skip = 0;
            for (j = 0; j < ignoreCount; j++) {
                if (obj == ignore[j])
                    skip = 1;
            }
            if (!(obj->field_80 & groups))
                skip = 1;
            if (skip)
                continue;
            BIT_OF(obj->collFlags, 0, 4) = 1;
            if (Collision_SegmentHit(seg, obj, hit, normal)) {
                seg[1] = *hit;
                any = 1;
            }
        } else if (!objectsOnly && obj->search.field_2 == g_vegetationType) {
            eco = (EcoInstance *)obj;
            for (i = 0; i < EcoInstance_ShapeCount(eco); i++) {
                obj = EcoInstance_PlaceCollider(eco, i);
                if (Collision_SegmentHit(seg, obj, hit, normal)) {
                    seg[1] = *hit;
                    any = 1;
                }
            }
        }
    }
    NodeSearch_End(&search);
    return any;
}

/* 0x001212a0 (12 B) the record the next box tree tests fill */
void Collision_SetHit(CollisionHit *hit)
{
    g_collisionHit = hit;
}

/* 0x001212b0 (132 B) the gap between the sphere and (p, r), 0 when they
   overlap */
float CollisionObject_SphereDistance(CollisionObject *self, const Vec4 *p, float r)
{
    float rr = self->radius + r;
    float dx = self->center.x - p->x;
    float dy = self->center.y - p->y;
    float dz = self->center.z - p->z;
    float d = SQRTF((dx * dx + dy * dy) + dz * dz) - rr;

    return (d > 0.0f) ? d : 0.0f;
}

/* 0x00121340 (112 B) the same on the ground plane */
float CollisionObject_DistanceXZ(CollisionObject *self, const Vec4 *p, float r)
{
    float rr = self->radius + r;
    float dx = self->center.x - p->x;
    float dz = self->center.z - p->z;
    float d = SQRTF(dx * dx + dz * dz) - rr;

    return (d > 0.0f) ? d : 0.0f;
}

/* 0x001213b0 (144 B) the gap between the two spheres */
float CollisionObject_Distance(CollisionObject *self, CollisionObject *other)
{
    float r = self->radius + other->radius;
    float dx = self->center.x - other->center.x;
    float dy = self->center.y - other->center.y;
    float dz = self->center.z - other->center.z;
    float d = SQRTF((dx * dx + dy * dy) + dz * dz) - r;

    return (d > 0.0f) ? d : 0.0f;
}

/* m * v without m[3], v by value: the result through a local (inlined) */
static inline void Mat_RotateVU(Vec4 *out, Vec4Q v, const Vec4 *m)
{
    Vec4 r;

    Vec4_SetW1(&r);
    Mat_RotateVec(&r, (const Vec4 *)&v, m);
    *out = r;
}

/* the rays into m's space, and there against its box tree, the hits back
   in world space (written out per case in RaysHit). hit 1 on a hit; the
   record's hits from before are moved again (as the original) */
#define RAYS_TO_LOCAL(rays, m) \
    Mat_InvertRigid(inv, (m)->world); \
    for (k = 0; k < n; k++) { \
        Mat_RotateVU(&(rays)->localDirs[k], *(const Vec4Q *)&(rays)->dirs[k], inv); \
        Mat_TransformPoint(&(rays)->localOrigins[k], &(rays)->origins[k], inv); \
    }

#define RAYS_HIT_MESH(rays, m) \
    { \
        BoxTree root; \
 \
        BoxTree_Init(&root, (m)->tree.nodes, (m)->tree.tris); \
        BoxTree_RaysHit(&(rays)->base, 0, &root, &(m)->mesh, out, 1); \
        hits = out->hits; \
        points = out->points; \
        normals = out->normals; \
        for (k = 0; k < n; k++) { \
            if (*hits != 0) { \
                hit = 1; \
                Mat_TransformPoint(points, points, (m)->world); \
                Mat_RotateVU(normals, *(const Vec4Q *)normals, (m)->world); \
            } \
            hits++; \
            points++; \
            normals++; \
        } \
        if (hit) { \
            Mat_TransformPoint(&out->point, &out->point, (m)->world); \
            Mat_RotateVU(&out->normal, *(const Vec4Q *)&out->normal, (m)->world); \
            Mat_RotateVU(&out->field_40, *(const Vec4Q *)&out->field_40, (m)->world); \
        } \
    }

/* 0x00121440 (2000 B) a DynamicRayCollisionObject's rays against obj's
   meshes (when the spheres overlap): the hits per ray in out; nonzero
   when any ray hit */
int CollisionObject_RaysHit(CollisionObject *self, CollisionObject *obj, CollisionHit *out)
{
    s32 k;
    float *dists;
    MeshHierarchyCollision *h;
    Vec4 *points, *normals;
    s32 *hits;
    s32 hit = 0, i, cnt, n;
    Vec4 unused0, d;
    Vec4 inv[4];
    Vec4 unused1, unused2;
    float r;

    Vec4_SetW1(&unused0);
    Vec4_SetW1(&d);
    Vec4_SetW1(&unused1);
    Vec4_SetW1(&unused2);
    static s32 s_unused = -1;                   /* 0x00462e70, guarded */

    (void)s_unused;
    if (obj == NULL || !(obj->node.flags & GOFLAG_ACTIVE))
        return hit;
    n = ((RaysCollision *)self)->count;
    memset(out->hits, 0, n * 4);
    {
        Vec4 t_;
        VEC4_SET(&t_, ((RaysCollision *)self)->center.x - obj->center.x, ((RaysCollision *)self)->center.y - obj->center.y, ((RaysCollision *)self)->center.z - obj->center.z, 1.0f);
        d = t_;
    }
    r = obj->radius + ((RaysCollision *)self)->radius;
    r = r * r;
    if (!(!(VU0_DOT3(&d, &d) < r))) {
        out->t = 1.0f;
        dists = out->dists;
        for (k = 0; k < n; k++, dists++)
            *dists = -1.0f;
        out->segCount = 0;
        switch (obj->type) {
        case COLLTYPE_SOULTREE:
            RAYS_TO_LOCAL((RaysCollision *)self, (MeshCollision *)obj)
            Mat_TransformPoint(&((RaysCollision *)self)->localCenter, &((RaysCollision *)self)->center, inv);
            RAYS_HIT_MESH((RaysCollision *)self, (MeshCollision *)obj)
            return hit;
        case COLLTYPE_HIERARCHY:
            h = (MeshHierarchyCollision *)obj;
            cnt = h->childCount;
            for (i = 0; i < cnt; i++) {
                obj = (CollisionObject *)h->children[i];
                RAYS_TO_LOCAL((RaysCollision *)self, (MeshCollision *)obj)
                RAYS_HIT_MESH((RaysCollision *)self, (MeshCollision *)obj)
            }
            return hit;
        case COLLTYPE_RAY:
        case COLLTYPE_DYNAMIC_RAY:
            return hit;
        }
    }
    return 0;
}

/* ============================================================ thunks */

/* 0x00121c10 (8 B) GameObject vtable slot 23: this - 8 */
int CollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return CollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x00121c20 (8 B) GameObject vtable slot 12 */
int CollisionObject_TickThunk(GameObject *go, float dt)
{
    return CollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x00121c30 (8 B) GameObject vtable slot 0 */
CollisionObject *CollisionObject_DtorThunk(GameObject *go, short flag)
{
    return CollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041e078 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041e090 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041e0a0 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041e0c8 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x0041e0d0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x0041e0f0 */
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
void *CollisionObject_vtable_8[] = {          /* 0x00451eb8 */
    (void *)CollisionObject_typeinfo, (void *)-8, (void *)CollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)CollisionObject_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)CollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)CollisionObject_dtor,
    (void *)CollisionObject_FreeHit, (void *)CollisionObject_ResetHit, (void *)CollisionObject_Touches,
    (void *)CollisionObject_KeyDown, (void *)CollisionObject_Tick, 0, (void *)CollisionObject_UpdateShape,
    (void *)CollisionObject_SetMatrix,
};

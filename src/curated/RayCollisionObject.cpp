/* RayCollisionObject.cpp - curated reconstruction of TU
 * "RayCollisionObject.cpp" (0x328730-0x32aa4f, asserts at 0x4457a0):
 * RayCollisionObject (RayCollision in curated/bounding_box_tree.h; shape
 * vtable 0x460210, node vtable 0x460218 : CollisionObject), segments in
 * a box tree (a ".col" of segments, or given ones). DynamicRayCollision
 * Object.cpp ends before it; RadiusLineCollisionObject follows at
 * 0x32aa50.
 *
 * Its tree tests against a mesh's (or each tested child of a hierarchy's,
 * once the boxes overlap) tree, a sphere's or a box's; a mesh's hits come
 * back from the mesh's space, each segment's once, with the object hit.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/bounding_box_tree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/data_access.h"        /* File_OpenShared, Stream_Read, File_Close */
#include "curated/psx_render.h"         /* Mem_*, string */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern "C" char *strncat(char *dst, const char *src, u32 n);                       /* FUN_0036fdf8 */
extern void  SoultreeObject_GetMatrixIn(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00165cd0 */
extern char  g_collisionDir[];                  /* 0x00405ae0 "geometry\" */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "RayCollisionObject.cpp";

#define RAY_SHAPE_VTABLE        ((void **)RayCollisionObject_vtable)
#define RAY_VTABLE              (RayCollisionObject_vtable_8)
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)
#define SPHERE_RADIUS(o)        (*(float *)((u8 *)(o) + 0x120))   /* SphereCollisionObject's */
#define SPHERE_RADIUS2(o)       (*(float *)((u8 *)(o) + 0x124))
#define BOX_CENTER(o)           (&((BoxCollision *)(o))->center)
#define BOX_HALF(o)             (&((BoxCollision *)(o))->half)
#define BOX_WORLD(o)            (((BoxCollision *)(o))->world)
#define OBJ_WORLD150(o)         ((Vec4 *)((u8 *)(o) + 0x150))      /* a hierarchy's world */

/* a segment's two ends (0x20 B; the new[] of the leaves) */
typedef struct RaySegment {
    Vec4        a;                  /* +0x00 */
    Vec4        b;                  /* +0x10 */
} RaySegment;

/* the vector header (static initializer 0x00450e70) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8160 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8170 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8180 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8190 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the rows of the identity (VU0) */
static inline void Mat_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    Vec4_Default(&m[3]);
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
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

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z;
    r.w = 1.0f;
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

    r.x = m[0].x * a.x + m[1].x * a.y + m[3].x + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[3].y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z + m[3].z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* the box of the tree's root, or of the one segment: centre and half
   extents, w 1 */
static inline void Ray_RootBox(RayCollision *self, Vec4 *c, Vec4 *h)
{
    const float *s;

    if (self->nodes != NULL)
        {
        c->x = self->nodes[0].center[0];
        c->y = self->nodes[0].center[1];
        c->z = self->nodes[0].center[2];
        h->x = self->nodes[0].half[0];
        h->y = self->nodes[0].half[1];
        h->z = self->nodes[0].half[2];
    }
    else
        {
        s = (const float *)self->segs;
        c->x = (s[4] + s[0]) * 0.5f;
        c->y = (s[5] + s[1]) * 0.5f;
        c->z = (s[6] + s[2]) * 0.5f;
        h->x = (s[4] - s[0]) * 0.5f;
        h->y = (s[5] - s[1]) * 0.5f;
        h->z = (s[6] - s[2]) * 0.5f;
    }
    c->w = 1.0f;
    h->w = 1.0f;
}

/* the original's vector type is 16-byte aligned (its by-value copies are
   lq / sq); our Vec4 is not, as the collision classes hold it unaligned */
typedef struct Vec4Q : Vec4 {
} __attribute__((aligned(16))) Vec4Q;

/* self rotated by m, through the original's temporaries: a copy of self
   (copy-constructed) and a default-built result */
static inline void Vec4_RotateBy(Vec4 *self, const Vec4 *m)
{
    Vec4Q a = *(const Vec4Q *)self;
    Vec4 r;

    Vec4_Default(&r);
    Mat_RotateVec(&r, &a, m);
    *self = r;
}

/* the hit record's nearest result from obj's space (m) to world space,
   once (HIT_WORLD) */
static inline void Hit_NearestToWorld(CollisionHit *out, const Vec4 *m, s32 hit)
{
    Vec4_RotateBy(&out->normal, m);
    Vec4_RotateBy(&out->field_50, m);
    Vec4_RotateBy(&out->field_60, m);
    Mat_TransformPoint(&out->point, &out->point, m);
    BIT_OF(out->flags, 0, 0) = hit;
}

/* each segment's result not yet moved: from obj's space (m), with obj */
static inline void Hit_SegmentsToWorld(CollisionHit *out, CollisionObject *obj, const Vec4 *m)
{
    s32 i;

    for (i = 0; i < out->segCount; i++) {
        if (out->field_88[i] != 0)
            continue;
        Vec4_RotateBy(&out->normals[i], m);
        Mat_TransformPoint(&out->points[i], &out->points[i], m);
        out->objects[i] = obj;
        out->field_88[i] = 1;
    }
}

/* 0x00328730 (96 B) */
CollisionObject *RayCollisionObject_ctor(CollisionObject *self, int active)
{
    RayCollision *r = (RayCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = RAY_SHAPE_VTABLE;
    self->node.vptr = RAY_VTABLE;
    r->root = 0;
    r->space = NULL;
    r->segCount = 0;
    r->nodes = NULL;
    r->segs = NULL;
    r->normalMode = 0;
    self->type = COLLTYPE_RAY;
    return self;
}

/* 0x00328790 (128 B) */
CollisionObject *RayCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = RAY_SHAPE_VTABLE;
        self->node.vptr = RAY_VTABLE;
        SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00328810 (28 B) COLLF_40 too */
GameObject *RayCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    BIT_OF(self->collFlags, 0, 6) = 1;
    return CollisionObject_SetFlags(self, flags);
}

/* 0x00328830 (340 B) shape slot 0x80: the tree, the segments, the hit
   record and its arrays. The dists' pointer is left and the t cleared
   instead (as the original) */
void RayCollisionObject_FreeHit(CollisionObject *self)
{
    RayCollision *r = (RayCollision *)self;
    CollisionHit *h;

    if (r->nodes != NULL) {
        if (r->nodes != NULL)
            Mem_FreeUntagged((u8 *)r->nodes - 0x10);        /* (delete[]) */
        r->nodes = NULL;
    }
    if (r->segs != NULL) {
        if (r->segs != NULL)
            Mem_FreeUntagged((u8 *)r->segs - 0x10);
        r->segs = NULL;
    }
    h = (CollisionHit *)self->hit;
    if (h == NULL)
        return;
    if (h->dists != NULL) {
        Mem_FreeUntagged(h->dists);
        h->t = 0.0f;
    }
    if (h->segs != NULL) {
        if (h->segs != NULL)
            Mem_FreeUntagged((u8 *)h->segs - 0x10);
        h->segs = NULL;
    }
    if (h->field_94 != NULL) {
        Mem_FreeUntagged(h->field_94);
        h->field_94 = NULL;
    }
    if (h->normals != NULL) {
        if (h->normals != NULL)
            Mem_FreeUntagged((u8 *)h->normals - 0x10);
        h->normals = NULL;
    }
    if (h->hits != NULL) {
        Mem_FreeUntagged(h->hits);
        h->hits = NULL;
    }
    if (h->field_88 != NULL) {
        Mem_FreeUntagged(h->field_88);
        h->field_88 = NULL;
    }
    if (h->points != NULL) {
        if (h->points != NULL)
            Mem_FreeUntagged((u8 *)h->points - 0x10);
        h->points = NULL;
    }
    if (h->objects != NULL) {
        Mem_FreeUntagged(h->objects);
        h->objects = NULL;
    }
    Mem_Delete(self->hit);
    self->hit = NULL;
}

/* a hit record for n segments (inlined twice) */
static inline CollisionHit *Ray_NewHit(s32 n, s32 line)
{
    CollisionHit *h;
    Vec4 *v;
    s32 k;

    h = (CollisionHit *)Mem_New(sizeof(CollisionHit), kFile, line);
    if (h != NULL) {
        VU0_SET_DEFAULT_ARRAY(&h->field_00, &h->normal);
        Vec4_Default(&h->normal);
        Vec4_Default(&h->point);
        Vec4_Default(&h->field_40);
        Vec4_Default(&h->field_50);
        Vec4_Default(&h->field_60);
    }
    h->rayCount = n;
    h->field_88 = (s32 *)Mem_Alloc(h->rayCount * 4, kFile, line + 4);
    h->hits = (s32 *)Mem_Alloc(h->rayCount * 4, kFile, line + 5);
    h->dists = (float *)Mem_Alloc(h->rayCount * 4, kFile, line + 6);
    h->field_94 = (u16 *)Mem_Alloc(h->rayCount * 2, kFile, line + 7);
    k = h->rayCount;
    h->segs = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x20 + 0x10, kFile, line + 8),
                                            (void *)Vec4_ctor, NULL, 0x10, k * 2);
    k = h->rayCount;
    h->normals = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x10 + 0x10, kFile, line + 9),
                                               (void *)Vec4_ctor, NULL, 0x10, k);
    k = h->rayCount;
    h->points = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x10 + 0x10, kFile, line + 10),
                                              (void *)Vec4_ctor, NULL, 0x10, k);
    h->objects = (CollisionObject **)Mem_Alloc(h->rayCount * 4, kFile, line + 11);
    return h;
}

/* a hit record, its vectors constructed (inlined) */
static inline CollisionHit *CollisionHit_New(s32 line)
{
    CollisionHit *h;

    h = (CollisionHit *)Mem_New(sizeof(CollisionHit), kFile, line);
    if (h != NULL) {
        VU0_SET_DEFAULT_ARRAY(&h->field_00, &h->normal);
        Vec4_Default(&h->normal);
        Vec4_Default(&h->point);
        Vec4_Default(&h->field_40);
        Vec4_Default(&h->field_50);
        Vec4_Default(&h->field_60);
    }
    return h;
}

/* its arrays for n rays (inlined) */
static inline void CollisionHit_Alloc(CollisionHit *h, s32 n, s32 line)
{
    s32 k;

    h->rayCount = n;
    h->field_88 = (s32 *)Mem_Alloc(h->rayCount * 4, kFile, line + 4);
    h->hits = (s32 *)Mem_Alloc(h->rayCount * 4, kFile, line + 5);
    h->dists = (float *)Mem_Alloc(h->rayCount * 4, kFile, line + 6);
    h->field_94 = (u16 *)Mem_Alloc(h->rayCount * 2, kFile, line + 7);
    k = h->rayCount * 2;
    h->segs = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x10 + 0x10, kFile, line + 8),
                                            (void *)Vec4_ctor, NULL, 0x10, k);
    k = h->rayCount;
    h->normals = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x10 + 0x10, kFile, line + 9),
                                               (void *)Vec4_ctor, NULL, 0x10, k);
    k = h->rayCount;
    h->points = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x10 + 0x10, kFile, line + 10),
                                              (void *)Vec4_ctor, NULL, 0x10, k);
    h->objects = (CollisionObject **)Mem_Alloc(h->rayCount * 4, kFile, line + 11);
}

/* 0x00328d60 (44 B) the segments' new[] ctor */
RaySegment *RaySegment_ctor(RaySegment *self)
{
    Vec4 *v;

    VU0_SET_DEFAULT_ARRAY(&self->a, &self->a + 2);
    return self;
}

/* a box node's constructors: one segment's (three vectors) and a tree's (inlined) */
static inline BoxNode *BoxLeaf_ctor(BoxNode *n)
{
    VU0_SET_DEFAULT_ARRAY(&n->center, (Vec4 *)((u8 *)n + 0x30));
    return n;
}

static inline BoxNode *BoxNode_ctor(BoxNode *n)
{
    Vec4_Default(&n->center);
    Vec4_Default(&n->half);
    return n;
}

/* 0x00328990 (972 B) count segments (2 ends each) in a box tree (one
   segment: none), at the identity; the hit record for 3 per segment */
void RayCollisionObject_SetSegments(CollisionObject *self, s32 count, const Vec4 *segs,
                                    s32 normalMode, SoultreeNode *space)
{
    BoxNode *root;
    Vec4 *v;
    s32 nodeCount, leafCount, next, leaf;
    s32 k;
    void *mem;

    SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
    if (count == 1) {
        mem = Mem_New(0x30, kFile, 116);
        if (mem != NULL)
            mem = BoxLeaf_ctor((BoxNode *)mem);
        root = (BoxNode *)mem;
    } else {
        mem = Mem_New(sizeof(BoxNode), kFile, 119);
        if (mem != NULL)
            mem = BoxNode_ctor((BoxNode *)mem);
        root = (BoxNode *)mem;
    }
    Mat_Identity(((RayCollision *)self)->world);
    nodeCount = 0;
    leafCount = 0;
    BBT_BuildBoxes(root, &nodeCount, &leafCount, ((RayCollision *)self)->world, (Vec4 *)segs, count);
    ((RayCollision *)self)->nodes = NULL;
    ((RayCollision *)self)->root = BOXTREE_LEAF;
    ((RayCollision *)self)->space = space;
    ((RayCollision *)self)->normalMode = normalMode;
    ((RayCollision *)self)->segCount = count;
    leaf = -1;
    if (nodeCount > 0) {
        ((RayCollision *)self)->root = 0;
        k = nodeCount;
        ((RayCollision *)self)->nodes = (BoxTreeNode *)__construct_new_array(
            Mem_Alloc(k * 0x24 + 0x10, kFile, 140), (void *)BoxTreeNode_ctor, NULL, 0x24, k);
        next = 0;
        BBT_FlattenBoxes(((RayCollision *)self)->nodes, root, &next, &leaf);
    }
    next = 0;
    k = leafCount;
    ((RayCollision *)self)->segs = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x20 + 0x10, kFile, 147),
                                            (void *)RaySegment_ctor, NULL, 0x20, k);
    BBT_CollectBoxes(((RayCollision *)self)->segs, root, &next);
    BBT_FreeBoxNode(root);
    {
        CollisionHit *h = CollisionHit_New(154);

        CollisionHit_Alloc(h, count * 3, 154);
        self->hit = h;
    }
}

/* 0x00328d90 (1024 B) the segments of model's "<file>.col" (under
   g_collisionDir); a bad header closes the file and reads on (as the
   original). 0 when there is no file */
int RayCollisionObject_Load(CollisionObject *self, SoultreeNode *model, const char *file,
                            s32 normalMode)
{
    char path[0x104];
    char *ext;
    s64 f;
    void *shared;
    s32 magic;
    char tag[4];
    s32 version;
    s32 type;

    if (g_collisionDir[0] != '\0') {
        strcpy(path, g_collisionDir);
        if (g_collisionDir[strlen(g_collisionDir) - 1] != '\\')
            strncat(path, "\\", 0x7f);
        strcat(path, file);
    } else {
        strcpy(path, file);
    }
    ext = strrchr(path, '.');
    if (ext != NULL)
        strcpy(ext, ".col");
    else
        strcat(path, ".col");
    f = -1;
    shared = NULL;
    if (!File_OpenShared(g_fileReader, path, "rb", &f, (struct TextureMap **)&shared, 1))
        return 0;
    Stream_Read(g_fileReader, f, &magic, 1, 4);
    Stream_Read(g_fileReader, f, tag, 4, 1);
    Stream_Read(g_fileReader, f, &version, 4, 1);
    if (magic != 1234 || stricmp(tag, "col") != 0 || version != 1)
        File_Close(g_fileReader, f);
    Collision_ReadS32(f, &type);
    RayCollisionObject_LoadCol(self, model, f);
    File_Close(g_fileReader, f);
    ((RayCollision *)self)->normalMode = normalMode;
    {
        CollisionHit *h = CollisionHit_New(234);

        CollisionHit_Alloc(h, ((RayCollision *)self)->segCount, 234);
        self->hit = h;
    }
    return 1;
}

/* 0x00329190 (160 B) shape slot 0x84 (before a collide): COLLF_HIT off,
   the result counts cleared, the hit record selected and cleared */
void RayCollisionObject_ResetHit(CollisionObject *self)
{
    CollisionHit *h;

    BIT_OF(self->collFlags, 0, 5) = 0;
    g_collResultCount = 0;
    g_collResultUsed = 0;
    Collision_SetHit((CollisionHit *)self->hit);
    h = (CollisionHit *)self->hit;
    h->field_00 = s_origin;
    h->field_10 = s_origin;
    h->t = 1.0f;
    h->segCount = 0;
    h->field_40 = s_origin;
    h->field_50 = s_origin;
    h->field_60 = s_origin;
}

/* a point or extent from three floats, w 1 (inlined: each read after the
   last store, the floats may be the vector's own) */
static inline void Vec4_From3(Vec4 *v, const float *f)
{
    v->x = f[0];
    v->y = f[1];
    v->z = f[2];
    v->w = 1.0f;
}

/* a point or extent from three floats, w 1, as a temporary (member by
   member) */
struct Vec4From3T : Vec4 {
    Vec4From3T(const float *f) { x = f[0]; y = f[1]; z = f[2]; w = 1.0f; }
};

/* 0x00329230 (528 B) its box against obj's (a hierarchy's bounds or a
   mesh's root box; other shapes: 0) */
static s32 Ray_BoxesOverlap(CollisionObject *self, CollisionObject *obj)
{
    RayCollision *r = (RayCollision *)self;
    Vec4 c, oc, h, oh;
    MeshCollision *m;
    const Vec4 *rw;
    const Vec4 *ow;

    VU0_SET_DEFAULT(&c);
    VU0_SET_DEFAULT(&oc);
    VU0_SET_DEFAULT(&h);
    VU0_SET_DEFAULT(&oh);
    if (r->nodes != NULL) {
        c = Vec4From3T(r->nodes[0].center);
        h = Vec4From3T(r->nodes[0].half);
    } else {
        c = Vec4Scaled(Vec4Make(((const float *)r->segs)[4] + ((const float *)r->segs)[0], ((const float *)r->segs)[5] + ((const float *)r->segs)[1], ((const float *)r->segs)[6] + ((const float *)r->segs)[2], 1.0f), 0.5f);
        h = Vec4Scaled(Vec4Make(((const float *)r->segs)[4] - ((const float *)r->segs)[0], ((const float *)r->segs)[5] - ((const float *)r->segs)[1], ((const float *)r->segs)[6] - ((const float *)r->segs)[2], 1.0f), 0.5f);
    }
    rw = r->world;
    switch (obj->type) {
    case COLLTYPE_SOULTREE:
        m = (MeshCollision *)obj;
        Vec4_From3(&oc, m->tree.nodes[0].center);
        Vec4_From3(&oh, m->tree.nodes[0].half);
        ow = OBJ_WORLD150(obj);
        break;
    case COLLTYPE_HIERARCHY:
        oc = ((MeshHierarchyCollision *)obj)->boxCenter;
        oh = ((MeshHierarchyCollision *)obj)->boxHalf;
        ow = OBJ_WORLD150(obj);
        break;
    default:
        return 0;
    }
    return Box_BoxHitMats(&c, &h, rw, &oc, &oh, ow);
}

/* 0x00329450 (1840 B) the tree against obj: a mesh's tree, each tested
   child's of a hierarchy (the boxes overlapping; the push-outs' bounds
   over the children, the max cleared as the min instead, as the
   original), a sphere, a box */
static int Ray_SegmentsHit(CollisionObject *self, CollisionObject *obj)
{
    MeshHierarchyCollision *hier;
    s32 hit;
    MeshCollision *m;
    s32 i;
    CollisionHit *out;
    MeshCollision *mesh;
    BoxTree mine, theirs, mine2, theirs2, mine5, mine6;
    Vec4 lo, hi;

    switch (obj->type) {
    case COLLTYPE_SOULTREE:
        mesh = (MeshCollision *)obj;
        BoxTree_Init(&mine, ((RayCollision *)self)->nodes, (BoxTreeTri *)((RayCollision *)self)->segs);
        BoxTree_Init(&theirs, mesh->tree.nodes, mesh->tree.tris);
        if (!BoxTree_TreeHit(((RayCollision *)self)->root, mesh->mesh.root, &mine, &theirs, ((RayCollision *)self)->world, mesh->world, 1,
                             &mesh->mesh))
            break;
        out = g_collisionHit;
        if (!(out->flags & 1))
            Hit_NearestToWorld(out, mesh->world, 1);
        {
            Vec4 t;

            VEC4_SET(&t, out->field_50.x + out->field_60.x, out->field_50.y + out->field_60.y, out->field_50.z + out->field_60.z, 1.0f);
            out->field_40 = t;
        }
        Hit_SegmentsToWorld(out, obj, mesh->world);
        return 1;

    VU0_SET_DEFAULT(&lo);
    VU0_SET_DEFAULT(&hi);
    case COLLTYPE_HIERARCHY:
        hier = (MeshHierarchyCollision *)obj;
        hit = 0;
        lo = s_origin;
        hi = s_origin;
        if (Ray_BoxesOverlap(self, obj)) {
            for (i = 0; i < hier->childCount; i++) {
                m = hier->children[i];
                BoxTree_Init(&mine2, ((RayCollision *)self)->nodes, (BoxTreeTri *)((RayCollision *)self)->segs);
                BoxTree_Init(&theirs2, m->tree.nodes, m->tree.tris);
                if (!hier->childOn[i])
                    continue;
                if (!BoxTree_TreeHit(((RayCollision *)self)->root, m->mesh.root, &mine2, &theirs2, ((RayCollision *)self)->world, m->world, 1,
                                     &m->mesh))
                    continue;
                out = g_collisionHit;
                hit = 1;
                if (!(out->flags & 1))
                    Hit_NearestToWorld(out, m->world, hit);
                lo.x = FMIN(lo.x, out->field_50.x);
                lo.y = FMIN(lo.y, out->field_50.y);
                lo.z = FMIN(lo.z, out->field_50.z);
                hi.x = FMAX(hi.x, out->field_50.x);
                hi.y = FMAX(hi.y, out->field_50.y);
                hi.z = FMAX(hi.z, out->field_50.z);
                out->field_50 = s_origin;
                out->field_50 = s_origin;
                {
                    Vec4 t;

                    VEC4_SET(&t, lo.x + hi.x, lo.y + hi.y, lo.z + hi.z, 1.0f);
                    out->field_40 = t;
                }
                Hit_SegmentsToWorld(out, obj, m->world);
            }
        }
        return hit;

    case COLLTYPE_RAY:
    case COLLTYPE_DYNAMIC_RAY:
    case COLLTYPE_RADIUS_LINE:
        break;
    case COLL_SPHERE:
        BoxTree_Init(&mine5, ((RayCollision *)self)->nodes, (BoxTreeTri *)((RayCollision *)self)->segs);
        return BBT_SphereSegsWalk(&obj->center, ((RayCollision *)self)->root, SPHERE_RADIUS(obj), &mine5,
                                  SPHERE_RADIUS2(obj), ((RayCollision *)self)->world, NULL);

    case COLL_BOX:
        BoxTree_Init(&mine6, ((RayCollision *)self)->nodes, (BoxTreeTri *)((RayCollision *)self)->segs);
        return BBT_BoxSegsWalk(BOX_CENTER(obj), BOX_HALF(obj), BOX_WORLD(obj), ((RayCollision *)self)->root, &mine6,
                               ((RayCollision *)self)->world);
    }
    return 0;
}

/* 0x00329440 (16 B) shape slot 0x88: with its normal mode */
int RayCollisionObject_Collide(CollisionObject *self, CollisionObject *obj)
{
    g_collNormalMode = ((RayCollision *)self)->normalMode;
    return Ray_SegmentsHit(self, obj);
}

/* a segment as vectors of the class */
struct RaySegmentV {
    V4 a;
    V4 b;
    V4 A() const { return a; }
    V4 B() const { return b; }
};

/* 0x00329b80 (320 B) the tree drawn down to depth (the right children
   only): nothing left of the drawing */
static void Ray_DrawDepth(CollisionObject *self, u16 node, const BoxTree *tree, s32 depth,
                          const Vec4 *m)
{
    s32 leaf = node & BOXTREE_LEAF;

    if (depth == 0) {
        if (!leaf) {
            const BoxTreeNode *n = &tree->nodes[node];
            Vec4 c, h;

            c.x = n->center[0];
            c.y = n->center[1];
            c.z = n->center[2];
            c.w = 1.0f;
            h.x = n->half[0];
            h.y = n->half[1];
            h.z = n->half[2];
            h.w = 1.0f;
        } else {
            V4 a, b;
            const RaySegmentV *s = &((const RaySegmentV *)tree->tris)[node & 0x7fff];
            V4 p = s->A();
            V4 q = s->B();

            Mat_TransformPoint(&a, &p, m);
            Mat_TransformPoint(&b, &q, m);
        }
    } else {
        if (!leaf) {
            const BoxTreeNode *n = &tree->nodes[node];

            Ray_DrawDepth(self, n->right, tree, depth - 1, m);
        }
        return;
    }
}

/* 0x00329cc0 (280 B) the whole tree drawn: nothing left of the drawing */
static void Ray_DrawTree(CollisionObject *self, u16 node, const BoxTree *tree, const Vec4 *m)
{
    const BoxTreeNode *n;

    if (node & BOXTREE_LEAF) {
        V4 a, b;
        const RaySegmentV *s = &((const RaySegmentV *)tree->tris)[node & 0x7fff];
        V4 p = s->A();
        V4 q = s->B();

        Mat_TransformPoint(&a, &p, m);
        Mat_TransformPoint(&b, &q, m);
    } else {
        n = &tree->nodes[node];
        Ray_DrawTree(self, n->left, tree, m);
        Ray_DrawTree(self, n->right, tree, m);
    }
}

/* 0x00329de0 (8 B) shape slot 0x8c */
int RayCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* a box tree made from its nodes and triangles (the original's
   constructor: its arguments evaluated last to first) */
static inline void BoxTree_Set(BoxTree *t, void *nodes, BoxTreeTri *tris)
{
    t->nodes = (__typeof__(t->nodes))nodes;
    t->tris = tris;
}

/* 0x00329df0 (176 B) shape slot 0x90: drawn when shown (field_bc: down to
   that depth); COLLF_TESTED off */
int RayCollisionObject_Tick(CollisionObject *self, float dt)
{
    RayCollision *r = (RayCollision *)self;
    BoxTree tree;
    Vec4 unused;

    Vec4_Default(&unused);
    if (self->field_be != 0) {
        BoxTree_Set(&tree, r->nodes, (BoxTreeTri *)r->segs);
        if (self->field_bc == 0)
            Ray_DrawTree(self, r->root, &tree, r->world);
        else
            Ray_DrawDepth(self, r->root, &tree, self->field_bc - 1, r->world);
    }
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* 0x00329ea0 (16 B) the shape placed (its slot 0x98) */
void RayCollisionObject_Update(CollisionObject *self)
{
    SHAPE_FN(self, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(self);
}

/* d = (s[0], s[1], s[2], 1) (inlined) */
static inline void Ray_SetFromFloats(Vec4 *d, const float *s)
{
    d->x = s[0];
    d->y = s[1];
    d->z = s[2];
    d->w = 1.0f;
}

/* 0x00329eb0 (456 B) shape slot 0x9c: placed at m; the bounding sphere
   about the root box (one segment: its radius 0, the half extents kept
   aside, as the original) */
void RayCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m)
{
    VU0_MATCOPY(((RayCollision *)self)->world, m);
    V4 half;
    Vec4 aside;                     /* the segment's half: set and never read */

    if (((RayCollision *)self)->nodes != NULL) {
        Ray_SetFromFloats(&self->center, ((RayCollision *)self)->nodes[0].center);
        Ray_SetFromFloats(&half, ((RayCollision *)self)->nodes[0].half);
    } else {
        *(V4 *)&self->center = (*(V4 *)&((RayCollision *)self)->segs[1] + *(V4 *)&((RayCollision *)self)->segs[0]) * 0.5f;
        *(V4 *)&aside = (*(V4 *)&((RayCollision *)self)->segs[1] - *(V4 *)&((RayCollision *)self)->segs[0]) * 0.5f;
    }
    self->radius = SQRTF((half.x * half.x + half.y * half.y) + half.z * half.z);
    Mat_TransformPoint(&self->center, &self->center, ((RayCollision *)self)->world);
}

/* 0x0032a080 (68 B) shape slot 0x98: at its space's matrix */
void RayCollisionObject_Place(CollisionObject *self)
{
    Vec4 m[4];

    SoultreeObject_GetMatrixIn(((RayCollision *)self)->space, NULL, m);
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, m);
}

/* a direction rotated by m: v taken by value, the result built in a
   local and copied out (inlined) */
static inline void Mat_RotateV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_RotateVec(&r, &v, m);
    *out = r;
}

/* 0x0032a0d0 (944 B) shape slot 0x94: the root box through world */
void RayCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    RayCollision *r = (RayCollision *)self;
    Vec4 xr, yr, zr, c, h, a, b, lo, hi;

    VU0_SET_DEFAULT(&xr);
    VU0_SET_DEFAULT(&yr);
    VU0_SET_DEFAULT(&zr);
    VU0_SET_DEFAULT(&c);
    VU0_SET_DEFAULT(&h);
    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    VU0_SET_DEFAULT(&lo);
    VU0_SET_DEFAULT(&hi);
    if (r->nodes != NULL) {
        Vec4_From3(&c, r->nodes[0].center);
        Vec4_From3(&h, r->nodes[0].half);
    } else {
        c = Vec4Scaled(Vec4Make(((const float *)r->segs)[4] + ((const float *)r->segs)[0], ((const float *)r->segs)[5] + ((const float *)r->segs)[1], ((const float *)r->segs)[6] + ((const float *)r->segs)[2], 1.0f), 0.5f);
        h = Vec4Scaled(Vec4Make(((const float *)r->segs)[4] - ((const float *)r->segs)[0], ((const float *)r->segs)[5] - ((const float *)r->segs)[1], ((const float *)r->segs)[6] - ((const float *)r->segs)[2], 1.0f), 0.5f);
    }
    xr = Vec4Make(h.x, 0.0f, 0.0f, 1.0f);
    yr = Vec4Make(0.0f, h.y, 0.0f, 1.0f);
    zr = Vec4Make(0.0f, 0.0f, h.z, 1.0f);
    Mat_TransformPoint(center, &c, r->world);
    Mat_RotateV(&xr, xr, r->world);
    Mat_RotateV(&yr, yr, r->world);
    Mat_RotateV(&zr, zr, r->world);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

struct Vec3F { float x, y, z; };

struct Vec3K : Vec3F {
    Vec3K(float a, float b, float c) { x = a; y = b; z = c; }
};

/* 0x0032a480 (1440 B) its part of a .col (file at it; -1: none): the
   placement, the root, the tree and the segments */
void RayCollisionObject_LoadCol(CollisionObject *self, SoultreeNode *space, s64 file)
{
    Vec4 lv;
    BoxTreeNode *n;
    float *s;
    s32 nodeCount, segCount, i;
    s32 k;
    float x, y, z;

    switch (file) {
    case -1:
        return;
        break;
    }
    SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
    ((RayCollision *)self)->space = space;
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[0], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[1], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[2], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[3], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[4], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[5], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[6], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[7], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[8], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[9], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[10], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[11], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[12], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[13], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[14], 4, 1);
    Stream_Read(g_fileReader, file, &((float *)((RayCollision *)self)->world)[15], 4, 1);
    Stream_Read(g_fileReader, file, &((RayCollision *)self)->segCount, 4, 1);
    Stream_Read(g_fileReader, file, &nodeCount, 4, 1);
    File_ReadBytes(g_fileReader, file, &segCount, 4);
    k = nodeCount;
    ((RayCollision *)self)->nodes = (BoxTreeNode *)__construct_new_array(
        Mem_Alloc(k * 0x24 + 0x10, kFile, 714), (void *)BoxTreeNode_ctor, NULL, 0x24, k);
    for (i = 0; i < nodeCount; i++) {
        n = &((RayCollision *)self)->nodes[i];
        Stream_Read(g_fileReader, file, n, 4, 1);
        Stream_Read(g_fileReader, file, &x, 4, 1);
        Stream_Read(g_fileReader, file, &y, 4, 1);
        Stream_Read(g_fileReader, file, &z, 4, 1);
        *(Vec3F *)n->center = Vec3K(x, y, z);
        Stream_Read(g_fileReader, file, &x, 4, 1);
        Stream_Read(g_fileReader, file, &y, 4, 1);
        Stream_Read(g_fileReader, file, &z, 4, 1);
        *(Vec3F *)n->half = Vec3K(x, y, z);
        lv.x = n->half[0];
        lv.y = n->half[1];
        lv.z = n->half[2];
        lv.w = 1.0f;
        n->radius = SQRTF(lv.x * lv.x + lv.y * lv.y + lv.z * lv.z);
        Stream_Read(g_fileReader, file, &n->left, 2, 1);
        Stream_Read(g_fileReader, file, &n->right, 2, 1);
    }
    k = segCount;
    ((RayCollision *)self)->segs = (Vec4 *)__construct_new_array(Mem_Alloc(k * 0x20 + 0x10, kFile, 747),
                                            (void *)RaySegment_ctor, NULL, 0x20, k);
    for (i = 0; i < segCount; i++) {
        s = (float *)&((RayCollision *)self)->segs[i * 2];
        Stream_Read(g_fileReader, file, &s[0], 1, 4);
        Stream_Read(g_fileReader, file, &s[1], 1, 4);
        Stream_Read(g_fileReader, file, &s[2], 1, 4);
        Stream_Read(g_fileReader, file, &s[4], 1, 4);
        Stream_Read(g_fileReader, file, &s[5], 1, 4);
        Stream_Read(g_fileReader, file, &s[6], 1, 4);
    }
    ((RayCollision *)self)->root = 0;
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
}

/* ============================================================ thunks */

/* 0x0032aa20 (8 B) GameObject vtable slot 23: this - 8 */
int RayCollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return RayCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x0032aa30 (8 B) GameObject vtable slot 12 */
int RayCollisionObject_TickThunk(GameObject *go, float dt)
{
    return RayCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x0032aa40 (8 B) GameObject vtable slot 0 */
CollisionObject *RayCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return RayCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00445828 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00445840 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445850 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445878 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445890 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x004458b0 */
static const void *RayCollisionObject_typeinfo_bases[] = {   /* 0x004458c0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *RayCollisionObject_typeinfo[2] = { "RayCollisionObject", RayCollisionObject_typeinfo_bases };  /* 0x004458e8 */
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
void *RayCollisionObject_vtable_8[] = {       /* 0x00460218 */
    (void *)RayCollisionObject_typeinfo, (void *)-8, (void *)RayCollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)RayCollisionObject_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)RayCollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)RayCollisionObject_dtor,
    (void *)RayCollisionObject_FreeHit, (void *)RayCollisionObject_ResetHit,
    (void *)RayCollisionObject_Collide, (void *)RayCollisionObject_KeyDown, (void *)RayCollisionObject_Tick,
    (void *)RayCollisionObject_GetBounds, (void *)RayCollisionObject_Place,
    (void *)RayCollisionObject_SetMatrix,
};

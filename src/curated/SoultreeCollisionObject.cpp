/* SoultreeCollisionObject.cpp - curated reconstruction of TU
 * "SoultreeCollisionObject.cpp" (0x32e670-0x3313af, asserts at 0x445c40):
 * SoultreeCollisionObject (MeshCollision in curated/bounding_box_tree.h;
 * shape vtable 0x460490, node vtable 0x460498 : CollisionObject), a mesh:
 * a box tree of triangles over float or packed vertices, read from a
 * ".col" (its arrays shared between the meshes of one file) or built from
 * given triangles. SphereCollisionObject.cpp ends before it;
 * QuadzillaUIHallOfFame.cpp's code follows.
 *
 * Its own tests are against boxes only (the push-out from the results);
 * the others test against it. The draw walks are emptied.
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

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

#ifndef CURATED_VEC3_DEFINED
#define CURATED_VEC3_DEFINED
typedef struct Vec3 { float x, y, z; } Vec3;
#endif

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern "C" char *strncat(char *dst, const char *src, u32 n);                       /* FUN_0036fdf8 */
extern int   DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner);    /* 0x00182ca0 */
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);               /* 0x00182cc0 */
extern void  SoultreeObject_GetMatrixIn(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00165cd0 */
extern Vec3 *Vec3_ctor(Vec3 *self);                                             /* 0x001af900 */
extern int   isnan(double x);                                                   /* 0x003688b0 */
extern char  g_collisionDir[];                  /* 0x00405ae0 "geometry\" */
extern float g_meshVertScale;                   /* 0x00408608: 32767, packed vertices' scale */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "SoultreeCollisionObject.cpp";

#define MESH_SHAPE_VTABLE       ((void **)SoultreeCollisionObject_vtable)
#define MESH_VTABLE             (SoultreeCollisionObject_vtable_8)
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)

/* the vector header (static initializer 0x00451070) */
#include "curated/v4.h"
extern V4 g_collResults[128];                   /* 0x00461d30 the shapes' results (BoundingBoxTree.cpp) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8260 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8270 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8280 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8290 (not used) */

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
    r[3].x = a[3].x * b[0].x + a[3].y * b[1].x + a[3].z * b[2].x + a[3].w * b[3].x;
    r[3].y = a[3].x * b[0].y + a[3].y * b[1].y + a[3].z * b[2].y + a[3].w * b[3].y;
    r[3].z = a[3].x * b[0].z + a[3].y * b[1].z + a[3].z * b[2].z + a[3].w * b[3].z;
    r[3].w = a[3].x * b[0].w + a[3].y * b[1].w + a[3].z * b[2].w + a[3].w * b[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* v.x m[0] + v.y m[1] + v.z m[2], w 1 (a direction) */
static inline void Mat_RotateVec(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_ROTATE(out, v, m);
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

/* a point transformed by m: v taken by value, the result built in a
   local and copied out (inlined) */
static inline void Mat_TransformV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_TransformPoint(&r, &v, m);
    *out = r;
}

/* v at length 1 (VU0 rsqrt), w kept */
static inline void Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float inv = 1.0f / SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z);

    v->x = v->x * inv;
    v->y = v->y * inv;
    v->z = v->z * inv;
#endif
}

/* the root box's radius into a caller buffer: |half| */
static inline float Mesh_RootRadius_In(const MeshCollision *m, Vec4 *h)
{
    const BoxTreeNode *n = &m->tree.nodes[0];

    h->x = n->half[0];
    h->y = n->half[1];
    h->z = n->half[2];
    h->w = 1.0f;
    return SQRTF((h->x * h->x + h->y * h->y) + h->z * h->z);
}

/* vertex i (float, or packed x the scale / 32767), w 1 */
#define Mesh_Vertex(m, i, out) \
    do { \
    const s16 *ps; \
    const float *pf; \
 \
    if ((m)->mesh.packed == 0) { \
        pf = (const float *)(m)->mesh.verts + (i) * 3; \
        (out)->x = pf[0]; \
        (out)->y = pf[1]; \
        (out)->z = pf[2]; \
    } else { \
        ps = (const s16 *)(m)->mesh.verts + (i) * 3; \
        (out)->x = g_meshVertScale * (float)ps[0] * 3.051851e-5f; \
        (out)->y = g_meshVertScale * (float)ps[1] * 3.051851e-5f; \
        (out)->z = g_meshVertScale * 3.051851e-5f * (float)ps[2]; \
    } \
    (out)->w = 1.0f; \
    } while (0)

/* 0x0032e670 (108 B) */
CollisionObject *SoultreeCollisionObject_ctor(CollisionObject *self, int active)
{
    MeshCollision *m = (MeshCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = MESH_SHAPE_VTABLE;
    self->node.vptr = MESH_VTABLE;
    m->mesh.root = 0;
    m->mesh.space = NULL;
    m->tree.nodes = NULL;
    m->tree.tris = NULL;
    m->mesh.verts = NULL;
    m->mesh.normals = NULL;
    m->vertCount = 0;
    m->triCount = 0;
    m->radius = 0.0f;
    m->shared = NULL;
    self->type = COLLTYPE_SOULTREE;
    return self;
}

/* 0x0032e6e0 (128 B) */
CollisionObject *SoultreeCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = MESH_SHAPE_VTABLE;
        self->node.vptr = MESH_VTABLE;
        SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0032e760 (8 B) */
GameObject *SoultreeCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    return CollisionObject_SetFlags(self, flags);
}

/* the mesh's arrays (inlined twice) */
static inline void Mesh_FreeArrays(MeshCollision *m)
{
    if (m->tree.nodes != NULL) {
        if (m->tree.nodes != NULL)
            Mem_FreeUntagged((u8 *)m->tree.nodes - 0x10);
        m->tree.nodes = NULL;
    }
    if (m->tree.tris != NULL) {
        if (m->tree.tris != NULL)
            Mem_FreeUntagged((u8 *)m->tree.tris - 0x10);
        m->tree.tris = NULL;
    }
    if (m->mesh.verts != NULL) {
        if (m->mesh.verts != NULL)
            Mem_FreeUntagged((u8 *)m->mesh.verts - 0x10);
        m->mesh.verts = NULL;
    }
    if (m->mesh.normals != NULL) {
        if (m->mesh.normals != NULL)
            Mem_FreeUntagged((u8 *)m->mesh.normals - 0x10);
        m->mesh.normals = NULL;
    }
}

/* 0x0032e770 (388 B) shape slot 0x80: its arrays (shared: once the last
   mesh lets go, with the file's ownership) and the record */
void SoultreeCollisionObject_FreeHit(CollisionObject *self)
{
    MeshCollision *m = (MeshCollision *)self;

    if (m->shared != NULL) {
        m->shared->refs--;
        if (m->shared->refs < 1) {
            DataAccess_DropOwner((DataAccess *)g_fileReader, m->shared);
            Mesh_FreeArrays(m);
            Mem_Free(m->shared, kFile, 81);
            m->shared = NULL;
        }
    } else {
        Mesh_FreeArrays(m);
    }
    if (self->hit != NULL) {
        Mem_Delete(self->hit);
        self->hit = NULL;
    }
}

/* 0x0032e900 (612 B) model's "<file>.col" (under g_collisionDir): read,
   or shared from the file's record; a bad header closes the file and
   reads on (as the original). 0 when there is no file */
int SoultreeCollisionObject_Load(CollisionObject *self, SoultreeNode *model, const char *file)
{
    char path[0x104];
    char *ext;
    s64 f;
    MeshShared *shared;
    s32 type, magic;
    char tag[4];
    s32 version;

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
    if (shared != NULL)
        {
        type = shared->type;
        SoultreeCollisionObject_Share(self, model, shared);
    }
    else
        {
        Stream_Read(g_fileReader, f, &magic, 1, 4);
        Stream_Read(g_fileReader, f, tag, 4, 1);
        Stream_Read(g_fileReader, f, &version, 4, 1);
        if (magic != 1234 || stricmp(tag, "col") != 0 || version != 1)
            File_Close(g_fileReader, f);
        Collision_ReadS32(f, &type);
        SoultreeCollisionObject_LoadCol(self, model, f);
    }
    File_Close(g_fileReader, f);
    return 1;
}

/* 0x0032eb70 (684 B) a mesh of triCount triangles (tris: 3 indices
   each) over vertCount vertices, its own record of the arrays; all four
   frames the identity */
void SoultreeCollisionObject_SetMesh(CollisionObject *self, const Vec4 *verts, const s32 *tris,
                                     s32 triCount, s32 vertCount)
{
    float *v;
    s32 i;

    SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
    Mat_Identity(((MeshCollision *)self)->world);
    Mat_Identity(((MeshCollision *)self)->local);
    Mat_Identity(((MeshCollision *)self)->placement);
    Mat_Identity(((MeshCollision *)self)->lastPlacement);
    ((MeshCollision *)self)->mesh.root = 0;
    ((MeshCollision *)self)->mesh.space = NULL;
    ((MeshCollision *)self)->tree.nodes = NULL;
    ((MeshCollision *)self)->tree.tris = NULL;
    ((MeshCollision *)self)->vertCount = (u16)vertCount;
    ((MeshCollision *)self)->shared = (MeshShared *)Mem_AllocTemp(0x80, kFile, 193);
    ((MeshCollision *)self)->triCount = (u16)triCount;
    ((MeshCollision *)self)->mesh.packed = 0;
    ((MeshCollision *)self)->mesh.verts = __construct_new_array(Mem_Alloc(vertCount * 0xc + 0x10, kFile, 197),
                                          (void *)Vec3_ctor, NULL, 0xc, vertCount);
    ((MeshCollision *)self)->mesh.normals = NULL;
    for (i = 0; i < vertCount; i++) {
        v = (float *)((MeshCollision *)self)->mesh.verts + i * 3;
        v[0] = verts[i].x;
        v[1] = verts[i].y;
        v[2] = verts[i].z;
    }
    BBT_BuildMesh(&((MeshCollision *)self)->tree.nodes, &((MeshCollision *)self)->tree.tris, ((MeshCollision *)self)->local, (Vec4 *)verts, tris, triCount,
                  vertCount);
    ((MeshCollision *)self)->shared->field_0 = 0;
    ((MeshCollision *)self)->shared->vertCount = ((MeshCollision *)self)->vertCount;
    ((MeshCollision *)self)->shared->triCount = ((MeshCollision *)self)->triCount;
    ((MeshCollision *)self)->shared->nodes = ((MeshCollision *)self)->tree.nodes;
    ((MeshCollision *)self)->shared->tris = ((MeshCollision *)self)->tree.tris;
    ((MeshCollision *)self)->shared->root = 0;
    ((MeshCollision *)self)->shared->refs = 1;
    *(MeshArrays *)&((MeshCollision *)self)->shared->verts = *(MeshArrays *)&((MeshCollision *)self)->mesh.verts;
    {
        const BoxTreeNode *n = &((MeshCollision *)self)->tree.nodes[((MeshCollision *)self)->mesh.root];
        Vec4 lv;

        lv.x = n->half[0];
        lv.y = n->half[1];
        lv.z = n->half[2];
        lv.w = 1.0f;
        ((MeshCollision *)self)->radius = SQRTF(lv.x * lv.x + lv.y * lv.y + lv.z * lv.z);
    }
}

/* 0x0032ee20 (180 B) shape slot 0x84 (before a collide): the result
   counters cleared; the record (made the first time) selected and
   cleared */
void SoultreeCollisionObject_ResetHit(CollisionObject *self)
{
    MeshHit *h;

    g_collResultCount = 0;
    g_collResultUsed = 0;
    if (self->hit == NULL) {
        MeshHit *n = (MeshHit *)Mem_New(sizeof(MeshHit), kFile, 258);

        if (n != NULL) {
            Vec4_Default(&n->push);
            Vec4_Default(&n->normal);
            Vec4_Default(&n->field_20);
        }
        self->hit = n;
    }
    Collision_SetHit((CollisionHit *)self->hit);
    h = (MeshHit *)self->hit;
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        h->push = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        h->normal = t;
    }
    h->count = 0;
    h->t = 1.0f;
}

/* c += a (x, y, z), a behind a reference (inlined) */
static inline void Vec4_AddTo(Vec4 *c, const Vec4 &a)
{
    c->x += a.x;
    c->y += a.y;
    c->z += a.z;
}

/* 0x0032eee0 (376 B) the normal: all the results' sum at length 1; the
   push-out nudged 0.075 along itself */
void Mesh_FinishHit(CollisionObject *self)
{
    MeshHit *h = (MeshHit *)self->hit;
    Vec4 d;
    s32 i;

    h->normal = Vec4Make(0.0f, 0.0f, 0.0f, 1.0f);
    if (g_collResultCount > 0) {
        for (i = 0; i < g_collResultCount; i++) {
            h->normal.x += g_collResults[i].x;
            h->normal.y += g_collResults[i].y;
            h->normal.z += g_collResults[i].z;
        }
        Normalize3(&h->normal);
    }
    VU0_SET_DEFAULT(&d);
    VU0_NORMALIZE(&d, &h->push);
    Vec4_AddTo(&h->push, Vec4Scaled(d, 0.075f));
}

/* 0x0032f060 (240 B) the normal: the new results' sum at length 1 (all
   used now) */
void Mesh_SumNewResults(CollisionObject *self)
{
    MeshHit *h = (MeshHit *)self->hit;
    Vec4 was;
    Vec4 now;
    s32 i;

    was = h->field_20;
    h->normal = Vec4Make(0.0f, 0.0f, 0.0f, 1.0f);
    for (i = g_collResultUsed; i < g_collResultCount; i++) {
        h->normal.x += g_collResults[i].x;
        h->normal.y += g_collResults[i].y;
        h->normal.z += g_collResults[i].z;
    }
    Normalize3(&h->normal);
    now = h->normal;
    g_collResultUsed = g_collResultCount;
}

/* 0x0032f1e0 (72 B) the box obj against the tree (also a box's own test) */
s32 SoultreeCollisionObject_BoxHit(CollisionObject *self, CollisionObject *obj)
{
    BoxTree tree;

    BoxTree_Init(&tree, ((MeshCollision *)self)->tree.nodes, ((MeshCollision *)self)->tree.tris);
    return BoxTree_BoxMeshHit(&((BoxCollision *)obj)->center, &((BoxCollision *)obj)->half, ((BoxCollision *)obj)->world, 0, &tree, ((MeshCollision *)self)->world, &((MeshCollision *)self)->mesh);
}

/* 0x0032f1a0 (52 B) boxes only */
s32 Mesh_Hit(CollisionObject *self, CollisionObject *obj)
{
    switch (obj->type) {
    case COLL_BOX:
        return SoultreeCollisionObject_BoxHit(self, obj);
        break;
    }
    return 0;
}

/* 0x0032f150 (76 B) shape slot 0x88: on a hit the record's normal and
   push-out from the results */
int SoultreeCollisionObject_Collide(CollisionObject *self, CollisionObject *obj)
{
    s32 hit = Mesh_Hit(self, obj);

    if (hit) {
        Mesh_SumNewResults(self);
        Mesh_FinishHit(self);
    }
    return hit;
}

/* the triangle's three vertices into v: packed (s16 x, y, z x the scale /
   32767, each built in a local and copied) or float; w 1 (inlined) */
static inline void Mesh_TriVertices(Vec4 *v, const BoxTreeTri *t, const BoxTreeMesh *mesh)
{
    if (mesh->packed != 0) {
        const s16 *ps = (const s16 *)mesh->verts;

        {
            const s16 *p = ps + t->v[0] * 3;
            Vec4 q;

            q.x = g_meshVertScale * (3.051851e-5f * (float)p[0]);
            q.y = g_meshVertScale * (3.051851e-5f * (float)p[1]);
            q.z = g_meshVertScale * (3.051851e-5f * (float)p[2]);
            q.w = 1.0f;
            v[0] = q;
        }
        {
            const s16 *p = ps + t->v[1] * 3;
            Vec4 q;

            q.x = g_meshVertScale * (3.051851e-5f * (float)p[0]);
            q.y = g_meshVertScale * (3.051851e-5f * (float)p[1]);
            q.z = g_meshVertScale * (3.051851e-5f * (float)p[2]);
            q.w = 1.0f;
            v[1] = q;
        }
        {
            const s16 *p = ps + t->v[2] * 3;
            Vec4 q;

            q.x = g_meshVertScale * (3.051851e-5f * (float)p[0]);
            q.y = g_meshVertScale * (3.051851e-5f * (float)p[1]);
            q.z = g_meshVertScale * (3.051851e-5f * (float)p[2]);
            q.w = 1.0f;
            v[2] = q;
        }
    } else {
        const float *pf = (const float *)mesh->verts;

        {
            const float *p = pf + t->v[0] * 3;

            v[0].x = p[0];
            v[0].y = p[1];
            v[0].z = p[2];
            v[0].w = 1.0f;
        }
        {
            const float *p = pf + t->v[1] * 3;

            v[1].x = p[0];
            v[1].y = p[1];
            v[1].z = p[2];
            v[1].w = 1.0f;
        }
        {
            const float *p = pf + t->v[2] * 3;

            v[2].x = p[0];
            v[2].y = p[1];
            v[2].z = p[2];
            v[2].w = 1.0f;
        }
    }
}

/* a leaf's triangle (inlined) */
static inline const BoxTreeTri *Mesh_LeafTri(const BoxTree *tree, u16 node)
{
    return &tree->tris[node & 0x7fff];
}

/* 0x0032f2e0 (1020 B) the tree drawn down to depth (a leaf's triangle at
   depth 0): nothing left of the drawing */
void Mesh_DrawDepth(CollisionObject *self, u16 node, const BoxTree *tree, s32 depth,
                    const Vec4 *m, const BoxTreeMesh *mesh)
{
    if (depth == 0) {
        if (!(node & BOXTREE_LEAF)) {
            const BoxTreeNode *n = &tree->nodes[node];
            Vec4 c, h;                          /* the node's box (its drawing compiled out) */

            c.x = n->center[0];
            c.y = n->center[1];
            c.z = n->center[2];
            c.w = 1.0f;
            h.x = n->half[0];
            h.y = n->half[1];
            h.z = n->half[2];
            h.w = 1.0f;
        } else {
            const BoxTreeTri *t = Mesh_LeafTri(tree, node);
            Vec4 v[3];
            Vec4 w[3];

            VU0_SET_DEFAULT(&v[0]);
            VU0_SET_DEFAULT(&v[1]);
            VU0_SET_DEFAULT(&v[2]);
            Mesh_TriVertices(v, t, mesh);
            VU0_SET_DEFAULT(&w[0]);
            VU0_SET_DEFAULT(&w[1]);
            VU0_SET_DEFAULT(&w[2]);
            VU0_Transform(&w[0], &v[0], m);
            VU0_Transform(&w[1], &v[1], m);
            VU0_Transform(&w[2], &v[2], m);
        }
    } else if (!(node & BOXTREE_LEAF)) {
        const BoxTreeNode *n = &tree->nodes[node];

        Mesh_DrawDepth(self, n->left, tree, depth - 1, m, mesh);
        Mesh_DrawDepth(self, n->right, tree, depth - 1, m, mesh);
    }
}

#include "curated/v4.h"

/* a direction rotated by m: v taken by value, the result built in a
   local and copied out (inlined) */
static inline void Mat_RotateV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_RotateVec(&r, &v, m);
    *out = r;
}

/* the triangle's three vertex normals into n: packed (s16 x, y, z / 32767, each
   built in a local and copied) or float; w 1 (inlined) */
static inline void Mesh_TriNormals(Vec4 *n, const BoxTreeTri *t, const BoxTreeMesh *mesh)
{
    if (mesh->packed != 0) {
        const s16 *ps = (const s16 *)mesh->normals;
        {
            const s16 *p = ps + t->v[0] * 3;
            Vec4 q;

            q.x = 3.051851e-5f * (float)p[0];
            q.y = 3.051851e-5f * (float)p[1];
            q.z = 3.051851e-5f * (float)p[2];
            q.w = 1.0f;
            n[0] = q;
        }
        {
            const s16 *p = ps + t->v[1] * 3;
            Vec4 q;

            q.x = 3.051851e-5f * (float)p[0];
            q.y = 3.051851e-5f * (float)p[1];
            q.z = 3.051851e-5f * (float)p[2];
            q.w = 1.0f;
            n[1] = q;
        }
        {
            const s16 *p = ps + t->v[2] * 3;
            Vec4 q;

            q.x = 3.051851e-5f * (float)p[0];
            q.y = 3.051851e-5f * (float)p[1];
            q.z = 3.051851e-5f * (float)p[2];
            q.w = 1.0f;
            n[2] = q;
        }
    } else {
        const float *pf = (const float *)mesh->normals;
        {
            const float *p = pf + t->v[0] * 3;

            n[0].x = p[0];
            n[0].y = p[1];
            n[0].z = p[2];
            n[0].w = 1.0f;
        }
        {
            const float *p = pf + t->v[1] * 3;

            n[1].x = p[0];
            n[1].y = p[1];
            n[1].z = p[2];
            n[1].w = 1.0f;
        }
        {
            const float *p = pf + t->v[2] * 3;

            n[2].x = p[0];
            n[2].y = p[1];
            n[2].z = p[2];
            n[2].w = 1.0f;
        }
    }
}

/* a *= k, a += b over x, y, z (inlined) */
static inline V4 &operator*=(V4 &a, float k)
{
    a.x *= k;
    a.y *= k;
    a.z *= k;
    return a;
}

static inline V4 &operator+=(V4 &a, const V4 &b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}

/* 0x0032f6e0 (2384 B) every triangle drawn (with its normal; normals
   too when shown): nothing left of the drawing */
void Mesh_DrawTris(CollisionObject *self, u16 node, const BoxTree *tree,
                   const BoxTreeMesh *mesh, const Vec4 *m, s32 withNormals)
{
    if (node & BOXTREE_LEAF) {
        const BoxTreeTri *t = Mesh_LeafTri(tree, node);
        V4 n(V4_UNSET);
        V4 v[3] = { V4_UNSET, V4_UNSET, V4_UNSET };
        V4 c(V4_UNSET), n3(V4_UNSET);
        Vec4 vn[3];
        V4 e(V4_UNSET);

        n.x = 3.051851e-5f * (float)t->normal[0];
        n.y = 3.051851e-5f * (float)t->normal[1];
        n.z = 3.051851e-5f * (float)t->normal[2];
        n.w = 1.0f;
        VU0_SET_DEFAULT(&v[0]);
        VU0_SET_DEFAULT(&v[1]);
        VU0_SET_DEFAULT(&v[2]);
        Mesh_TriVertices(v, t, mesh);
        c = (v[0] + v[1] + v[2]) / 3.0f;
        n3 = n * 3.0f;
        Mat_RotateV(&n3, n3, m);
        VU0_TRANSFORM(&v[0], &v[0], m);
        VU0_TRANSFORM(&v[1], &v[1], m);
        VU0_TRANSFORM(&v[2], &v[2], m);
        VU0_TRANSFORM(&c, &c, m);
        if (mesh->normals != NULL) {
            VU0_SET_DEFAULT(&vn[0]);
            VU0_SET_DEFAULT(&vn[1]);
            VU0_SET_DEFAULT(&vn[2]);
            Mesh_TriNormals(vn, t, mesh);
            VU0_SET_DEFAULT(&e);
            e = *(const V4 *)&vn[0];
            Mat_RotateV(&e, e, m);
            e *= 13.0f;
            e += v[0];
            e = *(const V4 *)&vn[1];
            Mat_RotateV(&e, e, m);
            e *= 13.0f;
            e += v[1];
            e = *(const V4 *)&vn[2];
            Mat_RotateV(&e, e, m);
            e *= 13.0f;
            e += v[2];
        }
        if (!withNormals)
            n3 = c + n3;
    } else {
        const BoxTreeNode *bn = &tree->nodes[node];

        Mesh_DrawTris(self, bn->left, tree, mesh, m, withNormals);
        Mesh_DrawTris(self, bn->right, tree, mesh, m, withNormals);
    }
}

/* 0x0032f230 (168 B) drawn by field_be's mode: 1 the tree to a depth, 6
   the triangles with the vertex normals, 7 without (also a hierarchy's
   meshes) */
void SoultreeCollisionObject_Draw(CollisionObject *self, s32 depth, u8 mode)
{
    MeshCollision *m = (MeshCollision *)self;
    BoxTreeTri *tris = m->tree.tris;
    BoxTreeNode *nodes = m->tree.nodes;
    BoxTree tree;

    tree.nodes = nodes;
    tree.tris = tris;

    (void)mode;
    switch (self->field_be) {
    case 1:
        Mesh_DrawDepth(self, m->mesh.root, &tree, depth, m->world, &m->mesh);
        return;
    case 6:
        Mesh_DrawTris(self, m->mesh.root, &tree, &m->mesh, m->world, 1);
        break;
    case 7:
        Mesh_DrawTris(self, m->mesh.root, &tree, &m->mesh, m->world, 0);
        break;
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
        break;
    }
}

/* 0x00330030 (8 B) shape slot 0x8c */
int SoultreeCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* 0x00330040 (160 B) shape slot 0x90: drawn when marked and shown;
   COLLF_40 and COLLF_TESTED off */
int SoultreeCollisionObject_Tick(CollisionObject *self, float dt)
{
    Vec4 unused;
    s32 mode;

    Vec4_Default(&unused);
    if (BIT_OF(self->collFlags, 0, 6) && (mode = self->field_be) != 0)
        SoultreeCollisionObject_Draw(self, self->field_bc, mode);
    BIT_OF(self->collFlags, 0, 6) = 0;
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* 0x003300e0 (392 B) placed at m afresh (the last placement too); the
   sphere about m's position (as the original), then SetMatrix */
void SoultreeCollisionObject_ResetMatrix(CollisionObject *self, const Vec4 *m)
{
    Vec4 h;
    Vec4 t;
    Vec4 p;
    s32 i;

    VU0_MATCOPY(((MeshCollision *)self)->lastPlacement, m);
    VU0_MATCOPY(((MeshCollision *)self)->placement, m);
    Mat_MulRigid(((MeshCollision *)self)->world, ((MeshCollision *)self)->local, m);
    Vec4_Default(&p);
    p.x = m[3].x;
    p.y = m[3].y;
    p.z = m[3].z;
    t = p;
    self->center = t;
    self->radius = Mesh_RootRadius_In(((MeshCollision *)self), &h);
    Mat_TransformPoint(&self->center, &self->center, m);
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, m);
}

/* 0x00330270 (60 B) placed afresh at its node's matrix */
void SoultreeCollisionObject_00330270(CollisionObject *self)
{
    Vec4 m[4];

    SoultreeObject_GetMatrixIn(((MeshCollision *)self)->mesh.space, NULL, m);
    SoultreeCollisionObject_ResetMatrix(self, m);
}

/* 0x003302b0 (356 B) shape slot 0x9c: placed at m (the last placement
   kept); the sphere about the root box (through m). (The matrix blocks'
   volatile asm leaves the function unoptimized, compiled as written: the
   centre's w is set through an integer local holding 1.0f's bits, declared
   after n. As a float constant its register would be a temporary, coloured
   before both node pointers) */
void SoultreeCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m)
{
    const BoxTreeNode *n;
    u32 one;
    Vec4 h;
    s32 i;

    VU0_MATCOPY_S(((MeshCollision *)self)->lastPlacement, ((MeshCollision *)self)->placement);
    VU0_MATCOPY(((MeshCollision *)self)->placement, m);
    Mat_MulRigid(((MeshCollision *)self)->world, ((MeshCollision *)self)->local, m);
    n = &((MeshCollision *)self)->tree.nodes[0];
    self->center.x = n->center[0];
    self->center.y = n->center[1];
    self->center.z = n->center[2];
    one = 0x3f800000;
    *(u32 *)&self->center.w = one;
    self->radius = Mesh_RootRadius_In(((MeshCollision *)self), &h);
    Mat_TransformPoint(&self->center, &self->center, m);
}

/* 0x00330420 (68 B) shape slot 0x98: at its node's matrix */
void SoultreeCollisionObject_Place(CollisionObject *self)
{
    Vec4 m[4];

    SoultreeObject_GetMatrixIn(((MeshCollision *)self)->mesh.space, NULL, m);
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, m);
}

/* 0x00330470 (28 B) the placement's position */
void SoultreeCollisionObject_SetPosition(CollisionObject *self, const Vec4 *p)
{
    MeshCollision *m = (MeshCollision *)self;

    m->placement[3].x = p->x;
    m->placement[3].y = p->y;
    m->placement[3].z = p->z;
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

/* 0x00330490 (648 B) shape slot 0x94: the root box through world */
void SoultreeCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    MeshCollision *m = (MeshCollision *)self;
    Vec4 e, c, xr, yr, zr;

    Vec4_From3(&e, m->tree.nodes[0].half);
    Vec4_From3(&c, m->tree.nodes[0].center);
    VU0_SET_DEFAULT(&xr);
    VU0_SET_DEFAULT(&yr);
    VU0_SET_DEFAULT(&zr);
    xr = Vec4Make(e.x, 0.0f, 0.0f, 1.0f);
    yr = Vec4Make(0.0f, e.y, 0.0f, 1.0f);
    zr = Vec4Make(0.0f, 0.0f, e.z, 1.0f);
    Mat_TransformPoint(center, &c, m->world);
    Mat_RotateV(&xr, xr, m->world);
    Mat_RotateV(&yr, yr, m->world);
    Mat_RotateV(&zr, zr, m->world);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

/* three floats and three shorts as the file has them; the classes the
   reader builds them through (inlined constructors) */
struct Vec3F { float x, y, z; };
struct Vec3K : Vec3F {
    Vec3K(float a, float b, float c) { x = a; y = b; z = c; }
};
struct Vec4K : Vec4 {
    Vec4K(float a, float b, float c) { x = a; y = b; z = c; w = 1.0f; }
};
struct PackedS3 { s16 x, y, z; };

/* 0x00330850 (2736 B) its part of a .col: the frame, the vertices (float
   or packed) and their normals, the tree and the triangles (their
   normals packed x 32767). The last vertex read is checked against NaN
   (unused, as the original). A hierarchy reads its meshes with it */
void SoultreeCollisionObject_ParseCol(CollisionObject *self, s64 file)
{
    PackedS3 pv;
    PackedS3 pn;
    s32 unused, nodeCount, triCount, count;
    float x, y, z;
    s32 packed, hasNormals, i;
    s32 tmp;

    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[0].x, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[0].y, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[0].z, 4, 1);
    ((MeshCollision *)self)->local[0].w = (0 == 3) ? 1.0f : 0.0f;
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[1].x, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[1].y, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[1].z, 4, 1);
    ((MeshCollision *)self)->local[1].w = (1 == 3) ? 1.0f : 0.0f;
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[2].x, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[2].y, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[2].z, 4, 1);
    ((MeshCollision *)self)->local[2].w = (2 == 3) ? 1.0f : 0.0f;
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[3].x, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[3].y, 4, 1);
    Stream_Read(g_fileReader, file, &((MeshCollision *)self)->local[3].z, 4, 1);
    ((MeshCollision *)self)->local[3].w = (3 == 3) ? 1.0f : 0.0f;
    Stream_Read(g_fileReader, file, &unused, 4, 1);
    Stream_Read(g_fileReader, file, &count, 4, 1);
    ((MeshCollision *)self)->vertCount = (u16)count;
    Stream_Read(g_fileReader, file, &nodeCount, 4, 1);
    Stream_Read(g_fileReader, file, &triCount, 4, 1);
    packed = 1;
    Stream_Read(g_fileReader, file, &packed, 4, 1);
    ((MeshCollision *)self)->mesh.packed = packed;
    if (packed != 0) {
        {
            s32 cnt = ((MeshCollision *)self)->vertCount;

            ((MeshCollision *)self)->mesh.verts = __construct_new_array(Mem_Alloc(cnt * 6 + 0x10, kFile, 695),
                                              (void *)PackedVec3_ctor, NULL, 6, cnt);
        }
        for (i = 0; i < ((MeshCollision *)self)->vertCount; i++) {
            pv.x = pv.y = pv.z = 0;
            Stream_Read(g_fileReader, file, &pv.x, 2, 1);
            Stream_Read(g_fileReader, file, &pv.y, 2, 1);
            Stream_Read(g_fileReader, file, &pv.z, 2, 1);
            ((PackedS3 *)((MeshCollision *)self)->mesh.verts)[i] = pv;
        }
    } else {
        {
            s32 cnt = ((MeshCollision *)self)->vertCount;

            ((MeshCollision *)self)->mesh.verts = __construct_new_array(Mem_Alloc(cnt * 0xc + 0x10, kFile, 710),
                                              (void *)Vec3_ctor, NULL, 0xc, cnt);
        }
        for (i = 0; i < ((MeshCollision *)self)->vertCount; i++) {
            Stream_Read(g_fileReader, file, &x, 4, 1);
            Stream_Read(g_fileReader, file, &y, 4, 1);
            Stream_Read(g_fileReader, file, &z, 4, 1);
            {
                Vec3K v(x, y, z);

                ((Vec3F *)((MeshCollision *)self)->mesh.verts)[i] = v;
            }
        }
    }
    Stream_Read(g_fileReader, file, &hasNormals, 4, 1);
    if (hasNormals != 0) {
        if (packed != 0) {
            {
                s32 cnt = ((MeshCollision *)self)->vertCount;

                ((MeshCollision *)self)->mesh.normals = __construct_new_array(Mem_Alloc(cnt * 6 + 0x10, kFile, 730),
                                                    (void *)PackedNormal_ctor, NULL, 6,
                                                    cnt);
            }
            for (i = 0; i < ((MeshCollision *)self)->vertCount; i++) {
                Stream_Read(g_fileReader, file, &pn.x, 2, 1);
                Stream_Read(g_fileReader, file, &pn.y, 2, 1);
                Stream_Read(g_fileReader, file, &pn.z, 2, 1);
                ((PackedS3 *)((MeshCollision *)self)->mesh.normals)[i] = pn;
            }
        } else {
            {
                s32 cnt = ((MeshCollision *)self)->vertCount;

                ((MeshCollision *)self)->mesh.normals = __construct_new_array(Mem_Alloc(cnt * 0xc + 0x10, kFile, 745),
                                                    (void *)Vec3_ctor, NULL, 0xc, cnt);
            }
            (void)isnan(x);
            (void)isnan(y);
            (void)isnan(z);
            for (i = 0; i < ((MeshCollision *)self)->vertCount; i++) {
                Stream_Read(g_fileReader, file, &x, 4, 1);
                Stream_Read(g_fileReader, file, &y, 4, 1);
                Stream_Read(g_fileReader, file, &z, 4, 1);
                {
                    Vec3K v(x, y, z);

                    ((Vec3F *)((MeshCollision *)self)->mesh.normals)[i] = v;
                }
            }
        }
    } else {
        ((MeshCollision *)self)->mesh.normals = NULL;
    }
    {
        s32 cnt = nodeCount;

        ((MeshCollision *)self)->tree.nodes = (BoxTreeNode *)__construct_new_array(
            Mem_Alloc(cnt * 0x24 + 0x10, kFile, 772), (void *)BoxTreeNode_ctor, NULL, 0x24, cnt);
    }
    for (i = 0; i < nodeCount; i++) {
        BoxTreeNode *n;

        n = &((MeshCollision *)self)->tree.nodes[i];
        Stream_Read(g_fileReader, file, n, 4, 1);
        Stream_Read(g_fileReader, file, &x, 4, 1);
        Stream_Read(g_fileReader, file, &y, 4, 1);
        Stream_Read(g_fileReader, file, &z, 4, 1);
        {
            Vec4K c4(x, y, z);

            Vec3K c3(x, y, z);

            *(Vec3F *)n->center = c3;
        }
        Stream_Read(g_fileReader, file, &x, 4, 1);
        Stream_Read(g_fileReader, file, &y, 4, 1);
        Stream_Read(g_fileReader, file, &z, 4, 1);
        {
            Vec4K h4(x, y, z);

            Vec3K h3(x, y, z);

            *(Vec3F *)n->half = h3;
            n->radius = SQRTF(h4.x * h4.x + h4.y * h4.y + h4.z * h4.z);
        }
        Stream_Read(g_fileReader, file, &n->left, 2, 1);
        Stream_Read(g_fileReader, file, &n->right, 2, 1);
    }
    ((MeshCollision *)self)->triCount = (u16)triCount;
    {
        s32 cnt = triCount;

        ((MeshCollision *)self)->tree.tris = (BoxTreeTri *)__construct_new_array(
            Mem_Alloc(cnt * 0x14 + 0x10, kFile, 811), (void *)BoxTreeTri_ctor, NULL, 0x14, cnt);
    }
    for (i = 0; i < triCount; i++) {
        BoxTreeTri *t;

        t = &((MeshCollision *)self)->tree.tris[i];
        Stream_Read(g_fileReader, file, &t->d, 4, 1);
        Stream_Read(g_fileReader, file, &x, 4, 1);
        Stream_Read(g_fileReader, file, &y, 4, 1);
        Stream_Read(g_fileReader, file, &z, 4, 1);
        {
            Vec4K n4(x, y, z);
            PackedS3 pk;

            FTOI_STORE(tmp, (float)n4.x * 32767.0f + 0.5f);
            pk.x = (s16)tmp;
            FTOI_STORE(tmp, (float)n4.y * 32767.0f + 0.5f);
            pk.y = (s16)tmp;
            FTOI_STORE(tmp, (float)n4.z * 32767.0f + 0.5f);
            pk.z = (s16)tmp;
            *(PackedS3 *)t->normal = pk;
        }
        Stream_Read(g_fileReader, file, &t->v[0], 2, 1);
        Stream_Read(g_fileReader, file, &t->v[1], 2, 1);
        Stream_Read(g_fileReader, file, &t->v[2], 2, 1);
    }
    ((MeshCollision *)self)->mesh.root = 0;
}

/* 0x00330720 (292 B) its part of a .col at file, placed at space; the
   arrays recorded for the meshes sharing the file */
void SoultreeCollisionObject_LoadCol(CollisionObject *self, SoultreeNode *space, s64 file)
{
    (void)s_origin;
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
    ((MeshCollision *)self)->mesh.space = space;
    SoultreeCollisionObject_ParseCol(self, file);
    ((MeshCollision *)self)->shared = (MeshShared *)Mem_AllocTemp(0x80, kFile, 620);
    ((MeshCollision *)self)->shared->field_0 = 0;
    ((MeshCollision *)self)->shared->type = self->type;
    ((MeshCollision *)self)->shared->nodes = ((MeshCollision *)self)->tree.nodes;
    ((MeshCollision *)self)->shared->tris = ((MeshCollision *)self)->tree.tris;
    ((MeshCollision *)self)->shared->vertCount = ((MeshCollision *)self)->vertCount;
    ((MeshCollision *)self)->shared->triCount = ((MeshCollision *)self)->triCount;
    {
        MeshShared *sh = ((MeshCollision *)self)->shared;

        sh->verts = ((MeshCollision *)self)->mesh.verts;
        sh->normals = ((MeshCollision *)self)->mesh.normals;
        sh->packed = ((MeshCollision *)self)->mesh.packed;
    }
    ((MeshCollision *)self)->shared->root = ((MeshCollision *)self)->mesh.root;
    VU0_MATCOPY(((MeshCollision *)self)->shared->local, ((MeshCollision *)self)->local);
    ((MeshCollision *)self)->shared->refs = 1;
    DataAccess_SetOwner((DataAccess *)g_fileReader, file, ((MeshCollision *)self)->shared);
}

/* 0x00331300 (128 B) a .col's mesh read before: its arrays shared */
void SoultreeCollisionObject_Share(CollisionObject *self, SoultreeNode *space,
                                   MeshShared *shared)
{
    MeshCollision *m = (MeshCollision *)self;

    m->mesh.space = space;
    m->tree.nodes = shared->nodes;
    m->tree.tris = shared->tris;
    m->vertCount = shared->vertCount;
    m->triCount = shared->triCount;
    m->mesh.verts = shared->verts;
    m->mesh.normals = shared->normals;
    m->mesh.packed = shared->packed;
    m->mesh.root = shared->root;
    VU0_MATCOPY_S(m->local, shared->local);
    m->shared = shared;
    shared->refs++;
}

/* ============================================================ thunks */

/* 0x00331380 (8 B) GameObject vtable slot 23: this - 8 */
int SoultreeCollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return SoultreeCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x00331390 (8 B) GameObject vtable slot 12 */
int SoultreeCollisionObject_TickThunk(GameObject *go, float dt)
{
    return SoultreeCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x003313a0 (8 B) GameObject vtable slot 0 */
CollisionObject *SoultreeCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return SoultreeCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00445cc8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00445ce0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445cf0 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445d18 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445d30 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x00445d50 */
static const void *SoultreeCollisionObject_typeinfo_bases[] = { /* 0x00445d60 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeCollisionObject_typeinfo[2] = { "SoultreeCollisionObject", SoultreeCollisionObject_typeinfo_bases }; /* 0x00445d88 */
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
void *SoultreeCollisionObject_vtable_8[] = {  /* 0x00460498 */
    (void *)SoultreeCollisionObject_typeinfo, (void *)-8, (void *)SoultreeCollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)SoultreeCollisionObject_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)SoultreeCollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SoultreeCollisionObject_dtor,
    (void *)SoultreeCollisionObject_FreeHit, (void *)SoultreeCollisionObject_ResetHit,
    (void *)SoultreeCollisionObject_Collide, (void *)SoultreeCollisionObject_KeyDown,
    (void *)SoultreeCollisionObject_Tick, (void *)SoultreeCollisionObject_GetBounds,
    (void *)SoultreeCollisionObject_Place, (void *)SoultreeCollisionObject_SetMatrix,
};

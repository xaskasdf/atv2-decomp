/* EcoSystem.cpp - curated reconstruction of TU "EcoSystem.cpp"
 * (0x127bd0-0x12b10f, asserts at 0x41e478): the vegetation (see
 * curated/eco_system.h). DmaRenderItem.cpp ends before it; fog.cpp follows
 * at 0x12b110.
 *
 * Part 1 (0x127bd0-0x1286ef): the types (ctor, dtor, the height and width
 * codes, the model's load), the instances (ctor, placing, their colliders
 * moved to them) and the EcoSystem's ctor and dtor.
 * Part 2 (0x1286f0-0x129f8f): the types' colliders, the ".esb" file (the
 * types, then the instances, put in the visibility quadtree) and Init.
 * Part 3 (0x129f90-0x12b10f): the drawn lists, PrepareGeom (the visible
 * instances sorted by depth into models, sprites and fading sprites),
 * Render3D and KeyDown.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/eco_system.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/bounding_box_tree.h"  /* SphereCollisionObject_* */
#include "curated/data_access.h"       /* File_Open, File_Exists, File_Close */
#include "curated/quadtree.h"          /* g_visibilityQuadTree, SM_SLOT_* */
#include "curated/vec4_make.h"         /* Vec4Sum */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00463b70 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00463b80 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00463b90 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00463ba0 (not used) */

extern GameObject *SearchableGameObject_ctor(GameObject *self, int active);     /* 0x001c7760 */
extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *node, int active);  /* 0x001b10d0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */
extern int   Culler_TestBox(void *self, const void *planes, const Vec4 *center, const Vec4 *half,
                            s32 *partial);                                      /* 0x0016f030 */
extern void *g_culler;                          /* 0x00404dd8 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern int   QuadzillaScene_IsOffTerrain(struct QuadzillaScene *self, float margin,
                                         const Vec4 *p);                       /* 0x0020aec0
                                                                                   (game layer) */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern char  g_geometryPath[];                  /* 0x004068b0 "geometry\" */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern char  g_ecoGeometryPath[];               /* 0x00405d00 "eco\" */
extern char  g_ecoTexturePath[];                /* 0x00405e10 "eco\textures\" */

static const char kFile[] = "EcoSystem.cpp";

#define ECOSYSTEM_VTABLE        (EcoSystem_vtable)
#define SEARCHABLEGAMEOBJECT_VTABLE (SearchableGameObject_vtable)
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define GEOM_SLOT_DTOR          0x08    /* (short flag) */
#define COLL_SOULTREE           0       /* a mesh: its matrix at +0x150 */
#define COLL_CAPSULE            4       /* its position at +0x100, its scales at +0x138 */
#define CO_F32(o, off)          (*(float *)((u8 *)(o) + (off)))
#define STREAM(file)            ((void *)(u32)(file))

EcoSystem *g_ecoSystem;                         /* 0x00463bb0 */
static s32 s_field_463bb8;                      /* 0x00463bb8 cleared by the type dtor */

/* ============================== the types */

/* 0x00127bd0 (156 B) */
EcoType *EcoType_ctor(EcoType *self)
{
    DmaRenderItem_ctor(&self->packet);
    self->name[0] = 0;
    self->sprite[0] = 0;
    self->name100[0] = 0;
    self->height0 = 0.0f;
    self->heightLo = 0.0f;
    self->field_188 = 0.0f;
    self->width0 = 0.0f;
    self->field_190 = 0.0f;
    self->widthHi = 0.0f;
    self->field_198[0] = 0.0f;
    self->field_198[1] = 0.0f;
    self->field_198[2] = 0.0f;
    self->field_198[3] = 0.0f;
    self->field_198[4] = 0.0f;
    self->field_198[5] = 0.0f;
    self->field_198[6] = 0.0f;
    self->field_198[7] = 0.0f;
    self->field_1b8 = 0.0f;
    self->field_1bc = 1.0f;
    self->field_1c0 = 1.0f;
    self->field_1c4 = 0.0f;
    self->field_1c8 = 0.5f;
    self->shapeCount = 0;
    self->colliders = NULL;
    self->shapes = NULL;
    self->model = NULL;
    return self;
}

/* 0x00127c70 (176 B) the model released, the shapes and colliders freed */
EcoType *EcoType_dtor(EcoType *self, short flag)
{
    if (self != NULL) {
        if (self->model != NULL)
            VIRTUAL_CALL(MODEL_NODE(self->model), vptr, GO_SLOT_RELEASE, s32 (*)(GameObject *))(
                MODEL_NODE(self->model));
        if (self->shapes != NULL)
            Mem_Free(self->shapes, kFile, 101);
        if (self->colliders != NULL)
            Mem_Free(self->colliders, kFile, 105);
        s_field_463bb8 = 0;
        DmaRenderItem_dtor(&self->packet, -1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00127d20 (64 B) the height of code (0: height0, -128: heightLo) */
float EcoType_Height(EcoType *self, s32 code)
{
    return self->height0 + (float)(s8)code * (self->height0 - self->heightLo) / 128.0f;
}

/* 0x00127d60 (64 B) the width of code (0: width0, 128: widthHi) */
float EcoType_Width(EcoType *self, s32 code)
{
    return self->width0 + (float)(s8)code * (self->widthHi - self->width0) / 128.0f;
}

/* 0x00127da0 (544 B) the type's model and sprite loaded from the "eco\"
   folders: the sprites' geometry (made once, from the first type with a
   sprite, its extension cut off), the model and its proportions (format,
   8888, not used) */
int EcoType_Load(EcoType *self, s32 format)
{
    char geometryPath[0x110];
    char texturePath[0x110];
    char sprite[0x80];
    char *p;

    strcpy(geometryPath, g_geometryPath);
    strcpy(g_geometryPath, g_ecoGeometryPath);
    strcpy(texturePath, g_texturePath);
    strcpy(g_texturePath, g_ecoTexturePath);
    if (self->sprite[0] != 0 && g_ecoSystem->spriteGeom == NULL) {
        strcpy(sprite, self->sprite);
        p = strrchr(sprite, '.');
        if (p != NULL)
            memset(p, 0, strlen(p));
        g_ecoSystem->spriteGeom = PSXEcoSystem_MakeGeometry(g_ecoSystem, sprite);
        g_ecoSystem->fadingGeom = PSXEcoSystem_MakeGeometry(g_ecoSystem, sprite);
    }
    if (self->name[0] != 0) {
        PSXRenderableObject *m = (PSXRenderableObject *)Mem_New(0x1d0, kFile, 180);
        if (m != NULL)
            m = (__typeof__(m))(PSXRenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)m, 0);
        self->model = (__typeof__(self->model))m;
        VIRTUAL_CALL_AT(0x168, RO_SLOT_LOAD, void (*)(PSXRenderableObject *, const char *, s32, s32))(self->model, self->name, 0, 0);
        self->lods = self->model->base.data->levels;
        self->invHeight = 0.5f / self->model->base.node.half.y;
        self->invWidth = 1.0f / self->model->base.node.half.x;
        self->baseOffset = self->invHeight *
                           (self->model->base.node.center.y - self->model->base.node.half.y);
        self->loaded = 1;
    }
    strcpy(g_geometryPath, geometryPath);
    strcpy(g_texturePath, texturePath);
    return 1;
}

/* ============================== the instances */

/* 0x00127fc0 (132 B) a "Vegetation" searchable */
EcoInstance *EcoInstance_ctor(EcoInstance *self)
{
    self->search.field_0 = 0;
    self->search.field_2 = 0xff;
    BIT_OF(self->search.flags, 0, 0) = 0;
    BIT_OF(self->search.flags, 0, 1) = 0;
    BIT_OF(self->search.flags, 0, 2) = 0;
    self->pos[0] = 0;
    self->pos[1] = 0;
    self->pos[2] = 0;
    self->height = 0;
    self->width = 0;
    self->type = 0;
    self->search.field_2 = g_ecoSystem->searchType;
    return self;
}

/* 0x00128050 (64 B) */
void EcoInstance_Set(EcoInstance *self, s32 type, const u16 *pos, s8 height, s8 width)
{
    self->type = type;
    self->pos[0] = pos[0];
    self->pos[1] = pos[1];
    self->pos[2] = pos[2];
    self->width = width;
    self->height = height;
    BIT_OF(self->flags, 0, 0) = 1;
}

/* 0x00128090 (32 B) */
s32 EcoInstance_ShapeCount(EcoInstance *self)
{
    return g_ecoSystem->types[self->type]->shapeCount;
}

/* 0x001280b0 (604 B) the type's collider i moved to the instance and
   scaled by its size codes (relative to the type's base size); a mesh
   collider given its matrix with the position */
CollisionObject *EcoInstance_PlaceCollider(EcoInstance *self, s32 i)
{
    CollisionObject *c = g_ecoSystem->types[self->type]->colliders[i];
    EcoType *t;
    float x, w, h, y, z;
    Vec4 m[4];

    if (c == NULL)
        return NULL;
    x = (float)self->pos[0] * g_ecoSystem->posScale;
    y = (float)self->pos[1] * g_ecoSystem->posScale;
    z = (float)self->pos[2] * g_ecoSystem->posScale;
    t = g_ecoSystem->types[self->type];
    w = EcoType_Width(t, self->width) / g_ecoSystem->types[self->type]->width0;
    h = EcoType_Height(g_ecoSystem->types[self->type], self->height) /
        g_ecoSystem->types[self->type]->height0;
    if (c->type == COLL_SPHERE) {
        CO_F32(c, 0x128) = w;
        CO_F32(c, 0x12c) = h;
        CO_F32(c, 0x110) = x;
        CO_F32(c, 0x114) = y;
        CO_F32(c, 0x118) = z;
    } else if (c->type == COLL_CAPSULE) {
        CO_F32(c, 0x138) = w;
        CO_F32(c, 0x13c) = h;
        CO_F32(c, 0x100) = x;
        CO_F32(c, 0x104) = y;
        CO_F32(c, 0x108) = z;
    } else if (c->type == COLL_SOULTREE) {
        VU0_MATCOPY(m, (Vec4 *)((u8 *)c + 0x150));
        m[3].x = x;
        m[3].y = y;
        m[3].z = z;
        CO_F32(c, 0x180) = x;
        CO_F32(c, 0x184) = y;
        CO_F32(c, 0x188) = z;
        VIRTUAL_CALL(c, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(c, m);
    }
    return c;
}

/* 0x00128310 (32 B) its width (CollisionObject.cpp's collide passes) */
float EcoInstance_Width(EcoInstance *self)
{
    return EcoType_Width(g_ecoSystem->types[self->type], self->width);
}

/* ============================== the EcoSystem */

/* 0x00128330 (388 B) (built without optimization) the system made
   g_ecoSystem */
EcoSystem *EcoSystem_ctor(EcoSystem *volatile self, int active)
{
    s32 i;

    SearchableGameObject_ctor(&self->base, active);
    self->base.vptr = ECOSYSTEM_VTABLE;
    VU0_SET_DEFAULT(&self->field_40);   /* (vf0) */
    BIT_OF(self->search.flags, 0, 0) = 1;
    BIT_OF(self->search.flags, 0, 1) = 1;
    self->field_54 = 0;
    self->instances = NULL;
    self->spriteList = NULL;
    self->modelList = NULL;
    self->fadingList = NULL;
    self->terrain = NULL;
    self->version = 0;
    self->instanceCount = 0;
    self->field_574 = 0x22b;
    { EcoSystem * s_ = self; memset(s_->types, 0, sizeof(s_->types)); }
    (g_ecoSystem = self)->posScale = 1.0f;
    self->invPosScale = 1.0f;
    self->typeCount = 0;
    self->typeRemap = NULL;
    self->packets = NULL;
    self->packetCount = 0;
    self->spritePacket = NULL;
    self->fadePacket = NULL;
    self->spriteGeom = NULL;
    self->fadingGeom = NULL;
    self->spriteShader = 0;
    self->frame = 0;
    for (i = 0; i < ECO_BUCKETS; i++) {
        self->buckets[i].frame = 0;
        self->buckets[i].head = NULL;
    }
    return self;
}

/* 0x001284c0 (560 B) vtable slot 0: the types deleted, the instances and
   tables freed, the sprites' geometry deleted */
EcoSystem *EcoSystem_dtor(EcoSystem *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = ECOSYSTEM_VTABLE;
        for (i = 0; i < ECO_TYPES; i++) {
            if (self->types[i] != NULL)
                EcoType_dtor(self->types[i], 1);
        }
        if (self->instances != NULL)
            if (self->instances != NULL)                 /* delete: its own test */
                Mem_FreeUntagged((u8 *)self->instances - 0x10);     /* (delete[]) */
        if (self->spriteList != NULL)
            Mem_Free(self->spriteList, kFile, 470);
        if (self->modelList != NULL)
            Mem_Free(self->modelList, kFile, 471);
        if (self->fadingList != NULL)
            Mem_Free(self->fadingList, kFile, 472);
        if (self->typeRemap != NULL)
            Mem_Free(self->typeRemap, kFile, 473);
        g_ecoSystem = NULL;
        for (i = 0; i < self->packetCount; i++)
            Mem_Free(self->packets[i], kFile, 478);
        if (self->packets != NULL)
            Mem_Free(self->packets, kFile, 480);
        if (self->fadePacket != NULL)
            Mem_Free(self->fadePacket, kFile, 482);
        if (self->spriteGeom != NULL) {
            DmaRenderItem_dtor((DmaRenderItem *)self->spriteGeom->packet, 1);
            if (self->spriteGeom != NULL)
                VIRTUAL_CALL(self->spriteGeom, vptr, GEOM_SLOT_DTOR, void (*)(PSXSurfaceGeometry *, short))(
                    self->spriteGeom, 1);
        }
        if (self->fadingGeom != NULL) {
            DmaRenderItem_dtor((DmaRenderItem *)self->fadingGeom->packet, 1);
            if (self->fadingGeom != NULL)
                VIRTUAL_CALL(self->fadingGeom, vptr, GEOM_SLOT_DTOR, void (*)(PSXSurfaceGeometry *, short))(
                    self->fadingGeom, 1);
        }
        if (self->spritePacket != NULL)
            Mem_Free(self->spritePacket, kFile, 493);
        if (self != NULL) {
            self->base.vptr = SEARCHABLEGAMEOBJECT_VTABLE;
            GameObject_dtor(&self->base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ============================== loading (part 2) */

/* a collider made a child of the system, as a GameObject (inlined) */
static inline void EcoSystem_AdoptCollider(EcoSystem *self, CollisionObject *c)
{
    GameObject_AddChild(&self->base, (__typeof__(&c->node))UPCASTV(8, c), (u32)-1);
}

/* a into -pi .. pi (one turn either way) (inlined) */
static inline float Eco_WrapAngle(float a)
{
    if (a > 3.1415927f)
        return a - 6.2831855f;
    if (a < -3.1415927f)
        return 6.2831855f + a;
    return a;
}

/* 0x001286f0 (1452 B) a type's colliders made from its shapes: the
   model's mesh, a 16-sided cylinder mesh, a sphere or a capsule; the
   meshes paired */
void EcoSystem_BuildCollision(EcoSystem *self, EcoType *t)
{
    Vec4 verts[32];
    s32 tris[96];
    EcoShape *sh;
    s32 i;
    CollisionObject *c;
    void *m;
    float a, s, co;
    s32 k, n;

    if (t->shapeCount == 0) {
        t->colliders = NULL;
        return;
    }
    t->colliders = (CollisionObject **)Mem_AllocTemp(t->shapeCount * 4, kFile, 541);
    for (i = 0; i < t->shapeCount; i++) {
        sh = &t->shapes[i];
        if (sh->kind == ECOSHAPE_MODEL) {
            m = Mem_New(0x200, kFile, 549);
            if (m != NULL)
                m = (__typeof__(m))SoultreeCollisionObject_ctor((CollisionObject *)m, 1);
            CollisionObject *c2 = (__typeof__(c2))m;
            SoultreeCollisionObject_SetFlags(c2, 4);
            SoultreeCollisionObject_Load(c2, (SoultreeNode *)t->model, t->name);
            t->colliders[i] = c2;
            t->colliders[i]->field_80 = g_collSolidFoliage;
            CollisionObject_SetPaired(t->colliders[i], 1);
            t->colliders[i]->owner = NULL;
            t->colliders[i]->field_7c = NULL;
            EcoSystem_AdoptCollider(self, t->colliders[i]);
        } else if (sh->kind == ECOSHAPE_SPHERE) {
            m = Mem_New(0x140, kFile, 562);
            if (m != NULL)
                m = (__typeof__(m))SphereCollisionObject_ctor((CollisionObject *)m, 1);
            c = (__typeof__(c))m;
            SphereCollisionObject_SetFlags(c, 4);
            SphereCollisionObject_Set(c, sh->radius, &sh->a, 0);
            t->colliders[i] = c;
            t->colliders[i]->field_80 = g_collSoftFoliage;
            EcoSystem_AdoptCollider(self, t->colliders[i]);
        } else if (sh->kind == ECOSHAPE_CAPSULE) {
            m = Mem_New(0x140, kFile, 572);
            if (m != NULL)
                m = (__typeof__(m))RadiusLineCollisionObject_ctor((CollisionObject *)m, 1);
            c = (__typeof__(c))m;
            RadiusLineCollisionObject_SetFlags(c, 4);
            RadiusLineCollisionObject_Set(c, sh->radius, &sh->a, &sh->b);
            t->colliders[i] = c;
            t->colliders[i]->field_80 = g_collSoftFoliage;
            EcoSystem_AdoptCollider(self, t->colliders[i]);
        } else if (sh->kind == ECOSHAPE_CYLINDER) {
            m = Mem_New(0x200, kFile, 583);
            if (m != NULL)
                m = (__typeof__(m))SoultreeCollisionObject_ctor((CollisionObject *)m, 1);
            c = (__typeof__(c))m;
            SoultreeCollisionObject_SetFlags(c, 4);
            VU0_SET_DEFAULT_ARRAY(&verts[0], &verts[32]);
            for (k = 0; k < 16; k++) {
                a = Eco_WrapAngle((float)k * 0.3926991f);               /* pi / 8 */
                PolySinCos(a, &s, &co);
                verts[k].x = verts[k + 16].x = co * sh->radius;
                verts[k].z = verts[k + 16].z = s * sh->radius;
                verts[k].y = sh->height;
                verts[k + 16].y = 0.0f;
            }
            for (k = 0; k < 32; k++)
                verts[k] = Vec4Sum(verts[k], sh->a);
            for (k = 0; k < 16; k++) {
                n = k + 1;
                if (n >= 16)
                    n = 0;
                tris[k * 6] = k;
                tris[k * 6 + 1] = n;
                tris[k * 6 + 2] = n + 16;
                tris[k * 6 + 3] = k;
                tris[k * 6 + 4] = n + 16;
                tris[k * 6 + 5] = k + 16;
            }
            SoultreeCollisionObject_SetMesh(c, verts, tris, 32, 32);
            VU0_IDENTITY((Vec4 *)((u8 *)c + 0x150));
            t->colliders[i] = c;
            t->colliders[i]->field_80 = g_collSolidFoliage;
            CollisionObject_SetPaired(t->colliders[i], 1);
            t->colliders[i]->owner = NULL;
            t->colliders[i]->field_7c = NULL;
            EcoSystem_AdoptCollider(self, t->colliders[i]);
        }
    }
}

/* a byte-counted string read (inlined) */
static inline void EcoSystem_ReadString(s64 file, char *dst)
{
    u8 len;

    Stream_Read(g_fileReader, file, &len, 1, 1);
    Stream_Read(g_fileReader, file, dst, len, 1);
}

/* 0x00128ca0 (2464 B) the ".esb" file opened (*file) and its types read:
   the version, then for each of 256 numbers present a type (remapped to the
   next of types[]) - its model and sprite names, its size ranges and
   settings, its shapes - then the system's names and the instance count */
/* a string: its length byte, then its characters (through the caller's len) */
#define ECO_READ_STRING(dst) \
    (Stream_Read(g_fileReader, f, &len, 1, 1), Stream_Read(g_fileReader, f, (dst), len, 1))

int EcoSystem_LoadTypes(EcoSystem *self, const char *path, s64 *file)
{
    s64 f;
    u8 present;
    u8 len;
    s32 i, k;

    f = (s64)File_Open(g_fileReader, path, "rb");
    *file = f;
    if (f == -1)
        return 0;
    Stream_Read(g_fileReader, f, &self->version, 4, 1);
    self->typeRemap = (u8 *)Mem_AllocTemp(ECO_TYPES, kFile, 758);
    self->typeCount = 0;
    for (i = 0; i < ECO_TYPES; i++)
        self->typeRemap[i] = i;
    for (i = 0; i < ECO_TYPES; i++) {
        Stream_Read(g_fileReader, f, &present, 1, 1);
        if (present == 0)
            continue;
        Stream_Read(g_fileReader, f, &len, 1, 1);           /* the name's */
        self->typeRemap[i] = self->typeCount;
        {
            EcoType *m = (EcoType *)Mem_New(sizeof(EcoType), kFile, 769);
            if (m != NULL)
                m = (__typeof__(m))EcoType_ctor(m);
            self->types[self->typeCount] = (__typeof__(self->types[self->typeCount]))m;
        }
        Stream_Read(g_fileReader, f, self->types[self->typeCount]->name, len, 1);
        ECO_READ_STRING(self->types[self->typeCount]->sprite);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->height0, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->heightLo, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_188, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->width0, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_190, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->widthHi, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1b8, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1bc, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1c4, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1c0, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1c8, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1e0, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1e4, 4, 1);
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1dc, 4, 1);
        if (self->version == 2) {
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_1e8, 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[0], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[1], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[2], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[3], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[4], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[5], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[6], 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->field_198[7], 4, 1);
            Stream_Read(g_fileReader, f, &present, 1, 1);
            if (present != 0)
                ECO_READ_STRING(self->types[self->typeCount]->name100);
        }
        Stream_Read(g_fileReader, f, &self->types[self->typeCount]->shapeCount, 4, 1);
        self->types[self->typeCount]->shapes = (EcoShape *)Mem_AllocTemp(self->types[self->typeCount]->shapeCount * sizeof(EcoShape), kFile, 831);
        for (k = 0; k < self->types[self->typeCount]->shapeCount; k++) {
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->shapes[k].kind, 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->shapes[k].a, 12, 1);
            self->types[self->typeCount]->shapes[k].a.w = 1.0f;
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->shapes[k].b, 12, 1);
            self->types[self->typeCount]->shapes[k].b.w = 1.0f;
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->shapes[k].radius, 4, 1);
            Stream_Read(g_fileReader, f, &self->types[self->typeCount]->shapes[k].height, 4, 1);
        }
        self->typeCount++;
    }
    Stream_Read(g_fileReader, f, &present, 1, 1);
    if (present != 0)
        ECO_READ_STRING(self->name470);
    if (self->version == 2) {
        Stream_Read(g_fileReader, f, &self->field_46c, 4, 1);
        Stream_Read(g_fileReader, f, &present, 1, 1);
        if (present != 0)
            ECO_READ_STRING(self->name4f0);
    }
    Stream_Read(g_fileReader, f, &self->instanceCount, 4, 1);
    self->field_54 = self->instanceCount;
    return 1;
}

/* the last c in s, NULL when none (the engine's inline: the start kept beside the cursor) */
static inline char *Str_FindLast(char *s, char c)
{
    char *start = s;

    while (*s++ != '\0')
        ;
    do {
        s--;
    } while (s != start && *s != c);
    return (*s == c) ? s : NULL;
}

/* the extension at path's last '.' made ".esb", or added (inlined) */
static inline void EcoSystem_SetExtension(char *path)
{
    char *p = Str_FindLast(path, '.');

    if (p != NULL)
        strcpy(p, ".esb");
    else
        strcat(path, ".esb");
}

/* 0x00129640 (1320 B) the system loaded from path (an ".est" name read as
   its ".esb" when that exists): the types and their models (and
   colliders), the instance and packet tables, the instances; the system
   put in the visibility quadtree; NULL (released) on failure */
EcoSystem *EcoSystem_Init(EcoSystem *self, struct Terrain *terrain, char *path, s32 field574,
                          s32 buildCollision, s32 unused, s32 snap, float spriteDistance,
                          float fadeDistance)
{
    char buf[0x104];
    s64 file;
    Vec4 c, h;
    void *key;
    s32 i, n;
    s32 j;

    GameObject_Self(&self->base);
    self->spriteDistance = spriteDistance;
    self->fadeDistance = fadeDistance;
    self->terrain = terrain;
    self->field_574 = field574;
    {
        float sx = g_visibilityQuadTree->base.sizeX, sz = g_visibilityQuadTree->base.sizeZ;
        float size = FMAX(sx, sz);
        self->invPosScale = 65536.0f / size;
        self->posScale = size / 65536.0f;
    }
    switch ((s32)strstr(path, ".esb")) {   /* (a one-case switch: beqz to the case, b past it) */
    case 0:
        if (strstr(path, ".est") != NULL) {
            s32 len;

            n = 0x104;
            len = strlen(path);
            if (n - 1 < len)
                len = n - 1;
            n = len;
            strncpy(buf, path, n);
            buf[n] = 0;
            EcoSystem_SetExtension(buf);
            if (File_Exists(g_fileReader, buf))
                EcoSystem_SetExtension(path);
        }
    }
    file = -1;
    if (!EcoSystem_LoadTypes(self, path, &file)) {
        VIRTUAL_CALL(self, base.vptr, GO_SLOT_RELEASE, s32 (*)(EcoSystem *))(self);
        return NULL;
    }
    for (j = 0; j < ECO_TYPES; j++) {
        if (self->types[j] == NULL)
            continue;
        EcoType_Load(self->types[j], 8888);
        if (buildCollision)
            EcoSystem_BuildCollision(self, self->types[j]);
        else
            self->types[j]->shapeCount = 0;
    }
    self->searchType = TypeRegistry_GetId(g_typeRegistry, "Vegetation");
    n = self->field_54;
    self->instances = (EcoInstance *)__construct_new_array(
        Mem_Alloc(n * sizeof(EcoInstance) + 0x10, kFile, 977), (void *)EcoInstance_ctor, NULL,
        sizeof(EcoInstance), n);
    self->spriteCapacity = 1500;
    self->modelCapacity = 60;
    self->fadingCapacity = 60;
    self->packetCount = 60;
    self->spriteList = (EcoInstance **)Mem_AllocTemp(self->spriteCapacity * 4, kFile, 982);
    self->modelList = (EcoInstance **)Mem_AllocTemp(self->modelCapacity * 4, kFile, 983);
    self->fadingList = (EcoInstance **)Mem_AllocTemp(self->fadingCapacity * 4, kFile, 984);
    self->packets = (void **)Mem_AllocTemp(self->packetCount * 4, kFile, 985);
    if (self->instances == NULL || self->spriteList == NULL || self->modelList == NULL ||
        self->fadingList == NULL || self->packets == NULL) {
        VIRTUAL_CALL(self, base.vptr, GO_SLOT_RELEASE, s32 (*)(EcoSystem *))(self);
        return NULL;
    }
    for (i = 0; i < 60; i++)
        self->packets[i] = PSXEcoSystem_MakeModelPacket();
    self->spritePacket = PSXEcoSystem_MakeSpritePacket(self);
    self->fadePacket = PSXEcoSystem_MakeFadePacket();
    EcoSystem_ReadInstances(self, file, snap);
    File_Close(g_fileReader, file);
    VU0_SET_DEFAULT(&c);   /* (vf0) */
    VU0_SET_DEFAULT(&h);
    c.x = g_visibilityQuadTree->base.sizeX / 2.0f;
    c.y = 0.0f;
    c.z = g_visibilityQuadTree->base.sizeZ / 2.0f;
    h.y = 1000.0f;
    h.x = c.x / 2.0f;                                               /* (as the original) */
    h.z = c.z / 2.0f;
    key = VIRTUAL_CALL_AT(8, SM_SLOT_KEY_BOX, void *(*)(void *, Vec4 *, Vec4 *, s32))(g_visibilityQuadTree, &c, &h, 0);
    VIRTUAL_CALL_AT(8, SM_SLOT_INSERT, void (*)(void *, SearchableObject *, void *, Vec4 *, Vec4 *))(
        g_visibilityQuadTree, UPCAST(SearchableObject, 0x30, self), key, &c, &h);
    return self;
}

static inline float EcoScale(const EcoInstance *e, s32 k)
{
    return e->pos[k] * g_ecoSystem->posScale;
}

/* 0x00129b70 (1048 B) the instances read: each its type (bit 7: snap it to
   the ground; remapped), position, height and width codes; snapped ones
   (all with snap) get the ground's height; each put in the visibility
   quadtree with its box */
int EcoSystem_ReadInstances(EcoSystem *self, s64 file, s32 snap)
{
    Vec4 d;                 /* (never read) */
    Vec4 p, c, h;
    u16 pos[3];
    void *key;
    float w, ht;
    s32 type, i, snapOne, iy;
    s8 height, width;
    u8 t;

    VU0_SET_DEFAULT(&d);
    for (i = 0; i < self->instanceCount; i++) {
        snapOne = 0;
        Stream_Read(g_fileReader, file, &t, 1, 1);
        if (t & 0x80) {
            snapOne = 1;
            t &= 0x7f;
        }
        if (self->typeRemap != NULL)
            type = self->typeRemap[t];
        else
            type = t;
        Stream_Read(g_fileReader, file, pos, 6, 1);
        Stream_Read(g_fileReader, file, &height, 1, 1);
        Stream_Read(g_fileReader, file, &width, 1, 1);
        if (snap != 0 || snapOne) {
            VU0_SET_DEFAULT(&p);   /* (vf0) */
            p.x = (float)pos[0] * self->posScale;
            p.y = (float)pos[1] * self->posScale;
            p.z = (float)pos[2] * self->posScale;
            Terrain_GetGround(self->terrain, &p, NULL, 0, NULL);
            FTOI_STORE(iy, p.y * self->invPosScale);
            pos[1] = iy;
        }
        EcoInstance_Set(&self->instances[i], type, pos, height, width);
        VU0_SET_DEFAULT(&c);   /* (vf0) */
        VU0_SET_DEFAULT(&h);   /* (vf0: constructed, not copied) */
        w = EcoType_Width(self->types[type], width);
        h.x = h.z = w;
        ht = EcoType_Height(self->types[type], height);
        h.y = ht * 0.5f;
        c.x = EcoScale(&self->instances[i], 0);
        c.y = h.y + EcoScale(&self->instances[i], 1);
        c.z = EcoScale(&self->instances[i], 2);
        key = VIRTUAL_CALL_AT(8, SM_SLOT_KEY_BOX, void *(*)(void *, Vec4 *, Vec4 *, s32))(g_visibilityQuadTree, &c, &h, 0);
        VIRTUAL_CALL_AT(8, SM_SLOT_INSERT, void (*)(void *, SearchableObject *, void *, Vec4 *, Vec4 *))(
            g_visibilityQuadTree, &self->instances[i].search, key, &c, &h);
    }
    return 1;
}

/* ============================== drawing (part 3) */

/* 0x00129f90 (140 B) (the list grown by 100 when full; nothing added when
   that fails) */
void EcoSystem_AddSprite(EcoSystem *self, EcoInstance *in)
{
    if (self->spriteCount == self->spriteCapacity) {
        self->spriteList = (EcoInstance **)Mem_Realloc(self->spriteList,
                                                       (self->spriteCapacity + 100) * 4, kFile,
                                                       1138);
        if (self->spriteList == NULL)
            return;
        self->spriteCapacity += 100;
    }
    self->spriteList[self->spriteCount++] = in;
}

/* 0x0012a020 (268 B) (grown by 20; the packets with it, 20 more made) */
void EcoSystem_AddModel(EcoSystem *self, EcoInstance *in)
{
    s32 k;

    if (self->modelCount == self->modelCapacity) {
        self->modelList = (EcoInstance **)Mem_Realloc(self->modelList,
                                                      (self->modelCapacity + 20) * 4, kFile,
                                                      1155);
        if (self->modelList == NULL)
            return;
        self->modelCapacity += 20;
    }
    self->modelList[self->modelCount++] = in;
    if (self->modelCount - 1 == self->packetCount) {
        self->packets = (void **)Mem_Realloc(self->packets, (self->packetCount + 20) * 4, kFile,
                                             1167);
        if (self->packets != NULL) {
            self->packetCount += 20;
            for (k = 0; k < 20; k++)
                self->packets[self->modelCount - 1 + k] = PSXEcoSystem_MakeModelPacket();
        }
    }
}

/* 0x0012a130 (140 B) (grown by 20) */
void EcoSystem_AddFading(EcoSystem *self, EcoInstance *in)
{
    if (self->fadingCount == self->fadingCapacity) {
        self->fadingList = (EcoInstance **)Mem_Realloc(self->fadingList,
                                                       (self->fadingCapacity + 20) * 4, kFile,
                                                       1187);
        if (self->fadingList == NULL)
            return;
        self->fadingCapacity += 20;
    }
    self->fadingList[self->fadingCount++] = in;
}

#define VQT_SLOT_COLLECT        0x3c    /* 13: this frame's visible objects into results */
#define ECO_LINK_END            0xffff
#define ECO_INDEX(self, in)     ((u32)((u8 *)(in) - (u8 *)(self)->instances) / sizeof(EcoInstance))

s32   g_ecoEnabled = 1;                         /* 0x004047b8 */
s32   g_ecoDrawModels = 1;                      /* 0x004047c0 */
s32   g_ecoDrawSprites = 1;                     /* 0x004047c8 */
s32   g_ecoDrawFading = 1;                      /* 0x004047d0 */
static s32 s_spriteDist;                        /* 0x00463bc0 the distances in position steps */
static s32 s_fadeDist;                          /* 0x00463bc8 */
static s32 s_fadeDist2;                         /* 0x00463bd0 */
static s32 s_spriteDist2;                       /* 0x00463bd8 */
static s32 s_camX;                              /* 0x00463be0 */
static s32 s_camZ;                              /* 0x00463be8 */
static float s_alphaScale;                      /* 0x00463bf0 64 over the fade's length */
static float *s_viewMatrix;                     /* 0x00463c00 the camera's */
static s32 s_modelsDrawn;                       /* 0x00463c08 */
static s32 s_field_463c10;                      /* 0x00463c10 */
static float s_faceScale;                       /* 0x00463c18 32767 / |the camera's xz facing| */

/* the material of an index */
static inline PSXSurfaceMaterial *Eco_Material(__typeof__(g_materialTable) t, s32 id)
{
    return (PSXSurfaceMaterial *)t->entries[id].object;
}

/* x as an integer; the vector is only addressed (it keeps the stack slot the original has for each
   conversion here) (inlined) */
static inline void Eco_ToInt(s32 &r, float x)
{
    Vec4 unused;
    Vec4 *unusedAt = &unused;

    FTOI_STORE(r, x);
}

/* 0x0012a1c0 (3360 B) vtable slot 14 (PrepareGeom): the visible objects
   that are vegetation taken out of the quadtree's results (the others kept
   in place); each instance a model (within the fade distance), a sprite
   (beyond the sprite distance) or both, fading, between; models near the
   track's line view-tested; all sorted into 600 depth buckets (farthest
   first in each) and listed nearest bucket last; the types' shaders
   noted */
int EcoSystem_PrepareGeom(EcoSystem *self)
{
    VisibilityQuadTree *vqt;
    Camera *cam;
    u8 *view0, *view1;
    float farZ, one;
    Camera *c0;
    EcoInstance *in, *prev, *cur;
    void **kept;
    s32 i, kept_n, sprite, alpha, n, vis;
    EcoType *t;
    void *res;
    float bucketScale, zx, zz, z0, d, z, w, h;
    float fx, fz;
    Vec4 center, half;

    if (g_ecoEnabled == 0)
        return 1;
    if (self->field_54 == 0)
        return 1;
    static s32 s_unused20 = -1;                 /* 0x00463c20, guarded */
    static s32 s_unused28 = -1;                 /* 0x00463c28, guarded */
    (void)s_unused20;
    (void)s_unused28;
    c0 = g_renderer->camera;
    farZ = CAM_F32(c0, 0x210);
    s_viewMatrix = (float *)((u8 *)c0 + 0xc0);
    self->depthScale = 65535.0f / farZ;
    self->invDepthScale = farZ / 65535.0f;
    bucketScale = 600.0f * self->invDepthScale / farZ;
    self->modelCount = self->spriteCount = 0;
    self->fadingCount = 0;
    vqt = g_visibilityQuadTree;
    {

        ((VCall0<8, (VQT_SLOT_COLLECT - 8) / 4, void> *)vqt)->call();
        Eco_ToInt(s_spriteDist, self->spriteDistance * self->invPosScale);
        Eco_ToInt(s_fadeDist, self->fadeDistance * self->invPosScale);
        s_fadeDist2 = s_fadeDist * s_fadeDist;
        s_spriteDist2 = s_spriteDist * s_spriteDist;
        Eco_ToInt(s_camX, CAM_F32(g_renderer->camera, 0x180) * self->invPosScale);
        Eco_ToInt(s_camZ, CAM_F32(g_renderer->camera, 0x188) * self->invPosScale);
        s_alphaScale = 64.0f / (float)(s_spriteDist - s_fadeDist);
        cam = g_renderer->camera;
        view0 = (u8 *)cam + 0x100;
        view1 = (u8 *)cam + 0x2e0;
        kept = g_visibilityQuadTree->base.results;
        i = 0;
        kept_n = 0;
        /* the camera's depth axis (read from the static each time) */
        zx = s_viewMatrix[2] * self->depthScale;
        zz = s_viewMatrix[10] * self->depthScale;
        z0 = s_viewMatrix[14] * self->depthScale;
        one = 1.0f;
        s_faceScale = 32767.0f * (RSQRTF(one, CAM_F32(cam, 0x190) * CAM_F32(cam, 0x190) +
                                              CAM_F32(cam, 0x198) * CAM_F32(cam, 0x198))); /* rsqrt.s */
        self->minBucket = 0x7fffffff;
        self->maxBucket = 0;
        self->frame++;
        for (;;) {
            if (g_visibilityQuadTree->base.results == NULL ||
                !(i < g_visibilityQuadTree->base.resultCount))
                break;
            res = g_visibilityQuadTree->base.results[i++];
            in = (EcoInstance *)((u32)res & ~1);
            if (in == NULL)
                break;
            if (in->search.field_2 != self->searchType) {
                *kept++ = res;
                kept_n++;
                continue;
            }

            /* model, sprite or both, by the distance */
            {
                s32 dx = s_camX - in->pos[0];
                s32 dz = s_camZ - in->pos[2];
                s32 d2 = dx * dx + dz * dz;

                if (s_spriteDist2 < d2) {
                    sprite = 1;
                    alpha = 64;
                } else {
                    sprite = 0;
                    if (d2 < s_fadeDist2) {
                        alpha = 0;
                    } else {
                        d = SQRTF((float)d2);
                        Eco_ToInt(alpha, s_alphaScale * (d - (float)s_fadeDist));
                    }
                }
            }
            {
                EcoType *et = self->types[in->type];
                vis = 1;
                VU0_SET_DEFAULT(&center);   /* (vf0) */
                VU0_SET_DEFAULT(&half);   /* (vf0: constructed, not copied) */
                center.x = (float)in->pos[0] * g_ecoSystem->posScale;
                center.z = (float)in->pos[2] * g_ecoSystem->posScale;

                /* a model near the track's line is view-tested */
                if (sprite == 0) {
                    static s32 s_lineTest = 1;              /* 0x00463c30, guarded */
                    static float s_lineDistance = 210.0f;   /* 0x00463c38, guarded */

                    s32 off = QuadzillaScene_IsOffTerrain(*(struct QuadzillaScene **)((u8 *)g_gameConfig + 0x2a0),
                                       s_lineDistance,
                                       (Vec4 *)((u8 *)g_renderer->camera + 0x180));

                    if (s_lineTest != 0 && off != 0)
                        res = (void *)((u32)res | 1);
                if (!((u32)res & 1)) {
                    in->partial = 0;
                    if (sprite != (in->flags & 1)) {
                        EcoType_Width(et, in->width);                /* (unused) */
                        EcoType_Height(et, in->height);
                    }
                } else {
                    static s32 s_unused40 = -1;             /* 0x00463c40, guarded */

                    (void)s_unused40;
                    w = EcoType_Width(et, in->width);
                    h = EcoType_Height(et, in->height);
                    {
                        float hy = 0.5f * h;
                        float py = (float)in->pos[1] * g_ecoSystem->posScale;

                        center.y = py + h * (et->model->base.node.center.y * et->invHeight);
                        half.x = w;
                        half.y = hy;
                        half.z = w;
                    }
                    in->partial = 0;
                    if ((vis = Culler_TestBox(g_culler, view0, &center, &half, NULL)))
                        Culler_TestBox(g_culler, view1, &center, &half, &in->partial);
                }
                }
                if (!vis)
                    continue;

                /* becoming a model: the camera's facing noted */
                if (sprite != (in->flags & 1) && sprite < et->loaded) {
                    if (CAM_F32(cam, 0x198) != 0.0f) {
                        fx = CAM_F32(cam, 0x198) * s_faceScale;
                        fz = -CAM_F32(cam, 0x190) * s_faceScale;
                    } else {
                        fx = 32767.0f;
                        fz = 0.0f;
                    }
                    {
                        s32 t_;

                        Eco_ToInt(t_, fx);
                        in->faceX = (s16)t_;
                    }
                    {
                        s32 t_;

                        Eco_ToInt(t_, fz);
                        in->faceZ = (s16)t_;
                    }
                }
            }
            BIT_OF(in->flags, 0, 0) = sprite;
            in->alpha = alpha;
            if (sprite == 0 && alpha != 0 && !((s32)((u16)self->frame - in->link) < 4)) {
                alpha = 0;                              /* not drawn lately: no fade in */
                in->alpha = 0;
            }

            /* the depth and its bucket */
            z = center.x * zx + center.z * zz + z0;
            if (z < 0.0f)
                in->depth = 0;
            else if (!(z < 65535.0f))
                in->depth = 0xffff;
            else
                {
                    s32 t_;

                    Eco_ToInt(t_, z);
                    in->depth = (s16)t_;
                }
            s32 b;

            Eco_ToInt(b, z * bucketScale);
            {
                s32 c_ = (b < ECO_BUCKETS - 1) ? b : ECO_BUCKETS - 1;

                b = (c_ > 0) ? c_ : 0;
            }
            if (self->buckets[b].frame < self->frame) {
                self->buckets[b].frame = self->frame;
                self->buckets[b].head = in;
                self->buckets[b].count = 1;
                in->link = ECO_LINK_END;
                self->minBucket = (b > self->minBucket) ? self->minBucket : b;
                self->maxBucket = (b < self->maxBucket) ? self->maxBucket : b;
                continue;
            }
            if (!(in->depth < self->buckets[b].head->depth)) {
                n = ECO_INDEX(self, self->buckets[b].head);
                in->link = n;
                self->buckets[b].head = in;
            } else {
                {
                    EcoInstance *prevIt = cur = self->buckets[b].head;
                    while (in->depth < cur->depth) {
                        if (cur->link == ECO_LINK_END) {
                            cur->link = ECO_INDEX(self, in);
                            in->link = ECO_LINK_END;
                            cur = NULL;
                            break;
                        }
                        prevIt = cur;
                        cur = &self->instances[cur->link];
                    }
                    if (cur != NULL) {
                        in->link = prevIt->link;
                        n = ECO_INDEX(self, in);
                        prevIt->link = n;
                    }
                }
            }
            self->buckets[b].count++;
        }
    }
    g_visibilityQuadTree->base.resultCount = kept_n;

    /* the lists, the buckets' running counts first */
    {
        static s32 s_unused48 = -1;                     /* 0x00463c48, guarded */

        (void)s_unused48;
        if (self->minBucket != 0x7fffffff) {
            n = 0;
            for (i = self->minBucket; i <= self->maxBucket; i++) {
                if (self->buckets[i].frame == self->frame) {
                    n = self->buckets[i].count + n;
                    self->buckets[i].count = n;
                }
            }
            for (i = self->maxBucket; i >= self->minBucket; i--) {
                if (self->buckets[i].frame != self->frame || !(self->buckets[i].count < 1500))
                    continue;
                for (in = self->buckets[i].head; in != NULL; ) {
                    if (in->alpha == 64) {
                        EcoSystem_AddSprite(self, in);
                    } else if (in->alpha == 0) {
                        EcoSystem_AddModel(self, in);
                    } else {
                        if (!(in->alpha <= 48))
                            EcoSystem_AddSprite(self, in);
                        else
                            EcoSystem_AddFading(self, in);
                        EcoSystem_AddModel(self, in);
                    }
                    if (in->link == ECO_LINK_END) {
                        in->link = (u16)self->frame;
                        break;
                    }
                    n = in->link;
                    in->link = (u16)self->frame;
                    in = &self->instances[n];
                }
            }
        }
    }

    /* the types' and the sprites' shaders */
    {
        static s32 s_unused50 = -1;                     /* 0x00463c50, guarded */
        PSXSurfaceMaterial *m;

        (void)s_unused50;
        for (i = 0; i < ECO_TYPES; i++) {
            {
                EcoType *ty = self->types[i];
                if (ty == NULL)
                    continue;
                m = Eco_Material(g_materialTable, ty->model->base.materialIds[ty->lods->parts[0].materialId]);
                SurfaceMaterial_ClampLod(m);
            }
            self->types[i]->shader = g_surfaceShaderList->instances[m->shaderIndex[0]];
            self->types[i]->parts = self->types[i]->lods->parts;
        }
        m = Eco_Material(g_materialTable, self->spriteGeom->materialId);
        SurfaceMaterial_ClampLod(m);
        self->spriteShader = g_surfaceShaderList->instances[m->shaderIndex[0]];
    }
    return 1;
}

/* 0x0012aee0 (148 B) each listed model drawn through its packet */
void EcoSystem_DrawModels(EcoSystem *self, EcoInstance **list, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++)
        PSXEcoSystem_DrawModel(list[i], self->packets[i]);
    s_modelsDrawn += n;
}

/* 0x0012af80 (368 B) vtable slot 16 (Render3D): the sprites, the fading
   sprites and the models drawn (each kind when enabled), the renderer
   synced */
int EcoSystem_Render3D(EcoSystem *self)
{
    if (g_ecoEnabled == 0)
        return 1;
    s_modelsDrawn = 0;
    s_field_463c10 = 0;
    if (self->spriteCount != 0 || self->fadingCount != 0)
        PSXEcoSystem_BeginSprites(self);
    if (g_ecoDrawSprites != 0 && self->spriteCount != 0) {
        static s32 s_unused58 = -1;                     /* 0x00463c58, guarded */

        (void)s_unused58;
        PSXEcoSystem_DrawSprites(self, self->spriteList, self->spriteCount, self->spriteGeom,
                                 self->spritePacket, NULL);
    }
    if (g_ecoDrawFading != 0 && self->fadingCount != 0) {
        static s32 s_unused60 = -1;                     /* 0x00463c60, guarded */

        (void)s_unused60;
        PSXEcoSystem_DrawSprites(self, self->fadingList, self->fadingCount, self->fadingGeom,
                                 self->spritePacket, self->fadePacket);
    }
    if (g_ecoDrawModels != 0 && self->modelCount != 0) {
        static s32 s_unused68 = -1;                     /* 0x00463c68, guarded */

        (void)s_unused68;
        EcoSystem_DrawModels(self, self->modelList, self->modelCount);
    }
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 0);
    return 1;
}

/* 0x0012b0f0 (32 B) vtable slot 23 (KeyDown) */
int EcoSystem_KeyDown(EcoSystem *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b) != 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041e4d8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041e4f0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041e508 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041e518 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x0041e540 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x0041e560 */
static const void *EcoSystem_typeinfo_bases[] = {            /* 0x0041e570 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *EcoSystem_typeinfo[2] = { "EcoSystem", EcoSystem_typeinfo_bases };           /* 0x0041e598 */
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
void *EcoSystem_vtable[] = {                  /* 0x004520a0 */
    (void *)EcoSystem_typeinfo, 0, (void *)EcoSystem_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)EcoSystem_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)EcoSystem_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)EcoSystem_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

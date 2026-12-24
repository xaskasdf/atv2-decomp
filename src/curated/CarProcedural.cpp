/* CarProcedural.cpp - curated reconstruction of TU "CarProcedural.cpp"
 * (0x11b650-0x11e02f, asserts at 0x41dd20): CarProcedural (see
 * curated/car_procedural.h), a vehicle driven along a recorded path - its
 * creation (model, wheels, collision meshes, the ground ray), the path's
 * loading (".cpb" binary or ".vue" text, shared by file), the Hermite
 * spline through the keys and the lookups along it, and Tick (position,
 * ground, lean, wheels). After it, inline virtuals of PhysicsBody and
 * PhysicsAnimatedBody emitted here first. Camera.cpp ends before it;
 * CollisionCharacter.cpp follows at 0x11e030.
 *
 * Checked against the disassembly (the readable dump has four of its
 * functions); the VU0 vector code is written as plain float math.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/car_procedural.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/bounding_box_tree.h"  /* RayCollisionObject_* */
#include "curated/renderable_object.h"  /* PSXRenderableObject_ctor */
#include "curated/data_access.h"        /* File_* */
#include "curated/psx_render.h"         /* Mem_*, Stream_Read, g_fileReader, string */
#include "curated/v4.h"

extern void  SoultreeObject_GetPosition(SoultreeObject *self, Vec4 *p);         /* 0x00165ad0 */
extern void  SoultreeObject_GetPositionIn(SoultreeObject *self, SoultreeObject *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_SetOrientation(SoultreeObject *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_SetPositionIn(SoultreeObject *self, SoultreeObject *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_GetBounds(SoultreeObject *self, Vec4 *center, Vec4 *half); /* 0x00166ff0 */
extern SoultreeObject *SoultreeObject_FindByName(SoultreeObject *self, const char *name); /* 0x001668b0 */
extern int   Orientation_ToVectors(Vec4 *fwd, Vec4 *up, float yaw, float pitch, float roll); /* 0x00141150 */
extern float FastAtan2(float y, float x);                                       /* 0x001ab880 */
extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern int   DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner);    /* 0x00182ca0 */
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);               /* 0x00182cc0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern "C" int   strncmp(const char *a, const char *b, u32 n);                      /* 0x0036ffa8 */
extern int   sscanf(const char *s, const char *fmt, ...);                       /* 0x0036f498 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float fabsf(float x);                                                    /* abs.s */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */
extern char  g_collisionDir[];                  /* 0x00405ae0 "geometry\" */

static const char kFile[] = "CarProcedural.cpp";

#define CARPROCEDURAL_VTABLE    (CarProcedural_vtable)
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define CP_FN(c, slot, T)       VIRTUAL_CALL((c), base.vptr, (slot), T)
#define CP_TIME_AT(c, t, d)     CP_FN(c, CP_SLOT_TIME_AT, \
                                      float (*)(CarProcedural *, float, float))(c, t, d)
#define CP_POSITION_AT(o, c, t) (*(o) = CP_FN(c, CP_SLOT_POSITION_AT, \
                                      Vec4 (*)(CarProcedural *, float))(c, t))
#define CP_POSITION(c, t)       CP_FN(c, CP_SLOT_POSITION_AT, V4 (*)(CarProcedural *, float))(c, t)
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */

/* the vector header (static initializer 0x0044c3f0-) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004627f0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462800 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x00462810 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x00462820 (its X axis, 0x00462800,
                                                           is not used) */

/* ============================================================ helpers */

/* (0, 0, 0, 1) (vf0) */
static inline void Vec4_SetW1(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
}

/* v in the frame whose rows are m[0..2] (the dots with them), w 1 */
static inline void Mat_InvRotate(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_SetW1(&r);
    VU0_TOLOCALDIR(&r, &v, m);
    *out = r;
}

/* v.x m[0] + v.y m[1] + v.z m[2], w 1 */
/* a vector passed by value as one quadword (copied in with lq / sq) */
typedef unsigned int CpQ128 __attribute__((mode(TI)));
struct Vec4Q { CpQ128 q; };

static inline void Mat_Rotate(Vec4 *out, Vec4Q v, const Vec4 *m)
{
    Vec4 r;

    Vec4_SetW1(&r);
    VU0_ROTATE(&r, (const Vec4 *)&v, m);
    *out = r;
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
    float q = RSQRTF(1.0f, v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * q;
    out->y = v->y * q;
    out->z = v->z * q;
    out->w = v->w;
}

/* v / |v| over x, y and z, the origin when it is zero (inlined) */
static inline void Vec4_Normalize3(Vec4 *v)
{
    float l = (v->x * v->x + v->y * v->y) + v->z * v->z;

    if (l == 0.0f) {
        *v = s_origin;
    } else {
        float k = RSQRTF(1.0f, l);           /* (rsqrt.s) */

        v->x *= k;
        v->y *= k;
        v->z *= k;
    }
}

/* soultree.cpp's matrix builder: the rotation [up x look, up, look] at pos (mode 1 squares
   them first, keep 1 keeping look), the original's VU0 block (inlined) */
static inline void Mat_Basis(Vec4 *m, const Vec4 *pos, const Vec4 *look, const Vec4 *up, s32 mode, s32 keep)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *look;
    y = *up;
    VU0_BASIS_C(m, &x, &y, &z, pos, mode, keep);
}

/* the last '.' of path, NULL with none (inlined) */
static inline char *Path_FindExtension(char *path)
{
    return strrchr(path, '.');
}

/* path's extension replaced by (or given) ext */
static inline void Path_SetExtension(char *path, const char *ext)
{
    char *s = path;
    char *e = Path_FindExtension(s);

    if (e != NULL)
        strcpy(e, ext);
    else
        strcat(path, ext);
}

/* ============================================================ the car */

/* 0x0011b650 (8 B) the ray mesh's onHit */
static void CarProcedural_OnRayHit(CollisionObject *self, CollisionObject *other)
{
}

/* 0x0011b660 (544 B) (built without optimization) */
CarProcedural *CarProcedural_ctor(CarProcedural *volatile self, int active)
{
    PhysicsAnimatedBody_ctor(CP_BODY(self), active);
    self->base.vptr = CARPROCEDURAL_VTABLE;
    Vec4_SetW1(&self->field_450);
    Vec4_SetW1(&self->prevPos);
    Vec4_SetW1(&self->pos);
    Vec4_SetW1(&self->offset);
    Vec4_SetW1(&self->dir);
    Vec4_SetW1(&self->up);
    Vec4_SetW1(&self->field_4b0);
    Vec4_SetW1(&self->field_4c0);
    self->castRay = 1;
    self->initialized = 0;
    self->pathLoaded = 0;
    self->keepHeight = 0;
    self->heightFrozen = 0;
    self->turnWheels = 1;
    self->field_4e0 = 0;
    self->wheelCount = 0;
    self->cursor = 0;
    self->field_4f4 = 0;
    self->duration = 120.0f;
    self->field_500 = 0.0f;
    self->field_504 = 0.0f;
    self->field_508 = 0.0f;
    self->dirSmoothing = 0.5f;
    self->upSmoothing = 0.2f;
    self->wheelAngle = 0.0f;
    self->steer = 0.0f;
    self->wheelbase = 0.0f;
    self->lag = 0.0f;
    self->field_524 = 0.0f;
    self->lastGroundY = -3.4028235e38f;
    self->field_450 = s_origin;
    self->prevPos = s_origin;
    self->pos = s_origin;
    self->offset = s_origin;
    self->dir = s_origin;
    self->up = s_axisY;
    self->terrain = NULL;
    self->model = NULL;
    self->wheels = NULL;
    self->ray = NULL;
    self->mesh = NULL;
    self->rayMesh = NULL;
    self->path = NULL;
    self->fixedDir = 0;
    VIRTUAL_CALL(self, base.vptr, RB_SLOT_SET_MASS, void (*)(PhysicsRigidBody *, float))(CP_BODY(self),
                                                                                10000.0f);
    return self;
}

/* 0x0011b880 (200 B) vtable slot 0: the path let go (deleted by the last
   car using it) */
CarProcedural *CarProcedural_dtor(CarProcedural *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = CARPROCEDURAL_VTABLE;
        if (self->wheels != NULL)
            Mem_FreeUntagged(self->wheels);
        if (self->path != NULL) {
            self->path->refs--;
            if (self->path->refs == 0) {
                DataAccess_DropOwner((DataAccess *)g_fileReader, self->path);
                if (self->path->keys != NULL)
                    Mem_FreeUntagged((u8 *)self->path->keys - 0x10);    /* (delete[]) */
                Mem_Delete(self->path);
            }
        }
        PhysicsAnimatedBody_dtor(CP_BODY(self), 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* src copied into a buffer of n bytes, cut to fit (inlined; n is the
   buffer's size on entry and the length copied after) */
static inline void Str_CopyFit(char *dst, const char *src, s32 n)
{
    s32 len = strlen(src);

    if (n - 1 < len)
        len = n - 1;
    n = len;
    strncpy(dst, src, n);
    dst[n] = '\0';
}

/* the model's node, NULL for none (inlined) */
static inline GameObject *CarModel_Node(void *m)
{
    GameObject *n = (GameObject *)m;

    if (n != NULL)
        n = MODEL_NODE(n);
    return n;
}

/* 0x0011b950 (1888 B) slot CREATE: the model, its wheels and its inertia
   (a box of the "Body" node's bounds), the ground ray, the ".col" mesh
   (and with withRayMesh its "m.col" rays), then the path
   ("anim\<pathName>"). The car, or NULL (released) without a path */
CarProcedural *CarProcedural_Create(CarProcedural *self, const char *modelName, char *colName,
                                    struct Terrain *terrain, const char *pathName,
                                    const Vec4 *offset, s32 keepHeight, s32 turnWheels,
                                    float duration, float lag, float unused, float f500,
                                    float f504, float f508, u32 wheelCount, s32 castRay,
                                    s32 withRayMesh)
{
    Vec4 center, half;
    char colPath[0x110];
    char pathPath[0x110];
    Vec4 inertia[4];
    char rayPath[0x110];
    Vec4 ident[4];
    SoultreeNode *model, *body;
    void *mem;

    Vec4_SetW1(&center);
    Vec4_SetW1(&half);
    self->castRay = castRay;
    GameObject_Self(&self->base);
    snprintf(colPath, 0x104, "%s%s", g_collisionDir, colName);
    if (!File_Exists(g_fileReader, colPath))
        *colName = '\0';
    snprintf(pathPath, 0x104, "%s%s", g_animPath, pathName);
    Str_CopyFit(self->name, modelName, 0x100);
    mem = Mem_New(0x1d0, kFile, 0x97);
    model = (mem != NULL) ? PSXRenderableObject_ctor((SoultreeNode *)mem, 1) : (SoultreeNode *)mem;
    VIRTUAL_CALL_AT(0x168, MODEL_SLOT2_LOAD, void (*)(SoultreeNode *, const char *, s32, s32))(
        model, modelName, 0, 1);
    GameObject_AddChild(&self->base, CarModel_Node(model), 0);
    self->model = model;
    if ((body = SoultreeObject_FindByName(self->model, "Body")) == NULL)
        body = self->model;
    CP_BODY(self)->model = self->model;
    /* on the object itself: through the forwarder the block after the call weighs double and other registers are taken */
    VIRTUAL_CALL_ON1(self, CarProcedural, base.vptr, RB_SLOT_SET_MODEL, void, SoultreeNode *)(CP_BODY(self)->model);
    self->offset = *offset;
    self->lag = lag;
    self->dir = s_origin;
    self->wheelAngle = 0.0f;
    self->keepHeight = keepHeight;
    self->turnWheels = turnWheels;
    SoultreeObject_GetPosition(body, &CP_BODY(self)->centreOfMass);
    SoultreeObject_GetBounds(body, &center, &half);
    /* the inertia of a box (its half extents taken as its sides) */
    {
        Vec4 t[4];

        VU0_IDENTITY(t);
        VU0_MATASSIGN(ident, t);
    }
    VU0_MATASSIGN(inertia, ident);
    inertia[0].x = (CP_BODY(self)->mass / 12.0f) * (half.y * half.y + half.z * half.z);
    inertia[1].y = (CP_BODY(self)->mass / 12.0f) * (half.x * half.x + half.z * half.z);
    inertia[2].z = (CP_BODY(self)->mass / 12.0f) * (half.x * half.x + half.y * half.y);
    VIRTUAL_CALL(self, base.vptr, RB_SLOT_SET_INERTIA, void (*)(PhysicsRigidBody *, const Vec4 *))(
        CP_BODY(self), inertia);
    self->wheelCount = wheelCount;
    if (self->wheelCount != 0) {
        self->wheels = (SoultreeNode **)Mem_Alloc(self->wheelCount * 4, kFile, 0xca);
        if (self->wheelCount != 0)
            self->wheels[0] = SoultreeObject_FindByName(self->model, "TireFrontL");
        if (self->wheelCount > 1)
            self->wheels[1] = SoultreeObject_FindByName(self->model, "TireFrontR");
        if (self->wheelCount > 2)
            self->wheels[2] = SoultreeObject_FindByName(self->model, "TireBackL");
        if (self->wheelCount > 3)
            self->wheels[3] = SoultreeObject_FindByName(self->model, "TireBackR");
        if (self->wheelCount > 4)
            self->wheels[4] = SoultreeObject_FindByName(self->model, "TireMidL");
        if (self->wheelCount > 5)
            self->wheels[5] = SoultreeObject_FindByName(self->model, "TireMidR");
        SoultreeObject_GetBounds(self->wheels[0], &center, &half);
        if (!(half.y <= 0.0f))
            self->invWheelRadius = 1.0f / half.y;
        else
            self->invWheelRadius = 1.0f;
    }
    self->terrain = terrain;
    mem = Mem_New(0x130, kFile, 0xe7);
    if (mem != NULL)
        mem = (void *)RayCollisionObject_ctor((CollisionObject *)mem, 1);
    self->ray = (__typeof__(self->ray))mem;
    RayCollisionObject_SetFlags(self->ray, 3);
    BIT_OF(self->ray->collFlags, 0, 0) = 1;
    GameObject_AddChild(&self->base, UPCAST_M(self->ray, node), 0xffffffff);
    self->rayHeight = 5.0f;
    mem = Mem_New(0x200, kFile, 0xf1);
    if (mem != NULL)
        mem = (void *)SoultreeCollisionObject_ctor((CollisionObject *)mem, 1);
    self->mesh = (__typeof__(self->mesh))mem;
    SoultreeCollisionObject_SetFlags(self->mesh, 5);
    self->mesh->owner = self;
    self->mesh->field_7c = self;
    self->mesh->field_80 = g_collPhysicsBody;
    BIT_OF(self->mesh->collFlags, 0, 0) = 1;
    GameObject_AddChild(&self->base, UPCAST_M(self->mesh, node), 0xffffffff);
    if (colName != NULL && *colName != '\0') {
        if (withRayMesh) {
            strcpy(rayPath, colName);
            Path_SetExtension(rayPath, "m.col");
            mem = Mem_New(0x130, kFile, 0x101);
            if (mem != NULL)
                mem = (void *)RayCollisionObject_ctor((CollisionObject *)mem, 1);
            self->rayMesh = (__typeof__(self->rayMesh))mem;
            RayCollisionObject_SetFlags(self->rayMesh, 3);
            self->rayMesh->field_80 = g_collPhysicsBody;
            CollisionObject_SetPaired(self->rayMesh, 1);
            RayCollisionObject_Load(self->rayMesh, CP_BODY(self)->model, rayPath, 0);
            self->rayMesh->onHit = CarProcedural_OnRayHit;
            self->rayMesh->owner = CP_BODY(self)->model;
            self->rayMesh->field_7c = self;
            GameObject_AddChild(&self->base,
                                UPCAST_M(self->rayMesh, node), 2);
        }
        SoultreeCollisionObject_Load(self->mesh, self->model, colName);
    }
    CollisionObject_AddPair(self->ray, self->mesh);
    self->duration = duration;
    if (!(duration <= 0.0f))
        self->invDuration = 1.0f / duration;
    self->field_500 = f500;
    self->field_504 = f504;
    self->field_508 = f508;
    if (!CP_FN(self, CP_SLOT_LOAD_PATH, int (*)(CarProcedural *, char *, const char *))(
            self, pathPath, self->model->name)) {
        VIRTUAL_CALL(&(self)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->base);
        return NULL;
    }
    return self;
}

/* 0x0011c0b0 (1308 B) slot LOAD_PATH: file's ".cpb" (binary, slot
   READ_PATH), else its ".vue" (text: "FRAME <n>" lines and "transform"
   lines of the nodes, the one named name - or "Body" - giving the key's
   position, y and z read swapped); a path already read is shared. 0 when
   neither file exists */
int CarProcedural_LoadPath(CarProcedural *self, char *file, const char *name)
{
    char line[0x400];
    char quoted[0x100];
    char frameWord[0x400];
    char word[0x100];
    char node[0x100];
    float rot[9];
    Vec4 pos;
    s64 handle;
    CarPath *shared;
    u32 frame;
    s32 k;

    snprintf(quoted, 0x100, "\"%s\"", name);
    Path_SetExtension(file, ".cpb");
    handle = -1;
    shared = NULL;
    if (File_OpenShared(g_fileReader, file, "rb", &handle, (struct TextureMap **)&shared, 1)) {
        if (shared != NULL) {
            self->path = shared;
            self->path->refs++;
        } else {
            CP_FN(self, CP_SLOT_READ_PATH, void (*)(CarProcedural *, s64))(self, handle);
            DataAccess_SetOwner((DataAccess *)g_fileReader, handle, self->path);
            File_Close(g_fileReader, handle);
            self->pathLoaded = 1;
        }
    } else {
        Path_SetExtension(file, ".vue");
        handle = -1;
        shared = NULL;
        if (!(!File_OpenShared(g_fileReader, file, "r", &handle, (struct TextureMap **)&shared, 1))) {
            if (shared != NULL) {
                self->path = shared;
                self->path->refs++;
            } else {
                self->path = (CarPath *)Mem_New(0x18, kFile, 0x163);
                self->path->count = 0;
                self->path->groundY = 0.0f;
                self->path->time = 0.0f;
                while (!File_Eof(g_fileReader, handle)) {           /* the keys counted */
                    File_Gets(g_fileReader, handle, line, 0x400);
                    if (strncmp(line, "FRAME", strlen("FRAME")) == 0)
                        self->path->count++;
                }
                File_Seek(g_fileReader, handle, 0, 0);
                {
                    __typeof__(self->path->count) n_ = self->path->count;

                    self->path->keys = (CarPathKey *)__construct_new_array(
                        Mem_Alloc(n_ * 0x20 + 0x10, kFile, 0x177), (void *)CarPathKey_ctor, NULL,
                        0x20, n_);
                }
                k = -1;
                while (!File_Eof(g_fileReader, handle)) {
                    File_Gets(g_fileReader, handle, line, 0x400);
                    if (strncmp(line, "FRAME", strlen("FRAME")) == 0) {
                        k++;
                        sscanf(line, "%s %d", frameWord, &frame);
                        self->path->keys[k].time = (float)frame;
                    } else if (strncmp(line, "transform", strlen("transform")) == 0) {
                        Vec4_SetW1(&pos);
                        sscanf(line, "%s %s %f %f %f %f %f %f %f %f %f %f %f %f", word, node, &rot[0], &rot[1],
                               &rot[2], &rot[3], &rot[4], &rot[5], &rot[6], &rot[7], &rot[8], &pos.x, &pos.z,
                               &pos.y);
                        if (strstr(node, quoted) != NULL || strstr(node, "Body") != NULL)
                            self->path->keys[k].pos = pos;
                    }
                }
                CP_FN(self, CP_SLOT_COMPUTE_LENGTHS, void (*)(CarProcedural *))(self);
                self->path->refs = 1;
                DataAccess_SetOwner((DataAccess *)g_fileReader, handle, self->path);
                File_Close(g_fileReader, handle);
                self->pathLoaded = 1;
            }
        } else
            return 0;
    }
    return 1;
}

/* 0x0011c5d0 (16 B) (new[]'s ctor) */
CarPathKey *CarPathKey_ctor(CarPathKey *self)
{
    Vec4_SetW1(&self->pos);
    return self;
}

/* |d| over x, y and z, 0 for a zero vector (inlined) */
static inline float V4_Length3(const V4 &d)
{
    float l2 = (d.x * d.x + d.y * d.y) + d.z * d.z;

    return (l2 == 0.0f) ? 0.0f : 1.0f / (RSQRTF(1.0f, l2));    /* (rsqrt.s) */
}

/* 0x0011c5e0 (568 B) slot COMPUTE_LENGTHS: each key's length to the next,
   summed over 10 steps along the spline; the last one's 0 */
void CarProcedural_ComputeLengths(CarProcedural *self)
{
    u32 i, j;
    u32 steps = 10;
    float inv = 1.0f / (float)steps;
    float t0, span;
    Vec4 prev, cur;
    CarPathKey *key;

    for (i = 0; i < self->path->count - 1; i++) {
        key = &self->path->keys[i];
        t0 = self->invDuration * key->time;
        span = self->invDuration * key[1].time - t0;
        key->length = 0.0f;
        *(V4 *)&prev = CP_POSITION(self, t0);
        Vec4_SetW1(&cur);
        for (j = 1; j <= steps; j++) {
            *(V4 *)&cur = CP_POSITION(self, t0 + span * ((float)j * inv));
            self->path->keys[i].length += V4_Length3(*(const V4 *)&cur - *(const V4 *)&prev);
            prev = cur;
        }
    }
    self->path->keys[self->path->count - 1].length = 0.0f;
}

/* 0x0011c820 (24 B) slot SET_TIME */
void CarProcedural_SetTime(CarProcedural *self, float time, s32 fixedDir)
{
    if (self->path != NULL)
        self->path->time = time;
    self->fixedDir = fixedDir;
}

/* a and b at the same point: the chain evaluated as a bool (an inline operator==) */
static inline int Vec3_Eq(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* 0x0011c840 (3472 B) GameObject slot 12: along the path by dt (lag
   behind it), the ground under it (and its normal), the lean, the
   position, the wheels' spin and steering, the collision meshes */
int CarProcedural_Tick(CarProcedural *self, float dt)
{
    static s32 s_unused830 = -1;                /* 0x00462830, guarded */
    Vec4 wheelFwd, wheelUp, ray[2], p, move, local, fwd, d, local2, world, ground, normal;
    Vec4 m[4], hitPos, proj, place, q;
    CollisionHit *h;
    CarPath *path;
    float t, len2, k, a, s, steer;
    u32 i;

    (void)s_unused830;
    Vec4_SetW1(&wheelFwd);
    Vec4_SetW1(&wheelUp);
    if (dt <= 0.0f)
        return 1;
    if (self->pathLoaded) {
        self->path->rate = 1.0f / dt;
        self->path->time = fmodf(self->path->time + dt, self->invDuration * self->path->keys[self->path->count - 1].time);
    }
    if (!self->initialized) {                   /* the ray and the wheelbase, once */
        Vec4_SetW1(&ray[0]);
        Vec4_SetW1(&ray[1]);
        ray[0] = s_origin;
        ray[1] = s_origin;
        ray[0].y += self->rayHeight;
        ray[1].y -= self->rayHeight;
        RayCollisionObject_SetSegments(self->ray, 1, ray, 0, NULL);
        Vec4_SetW1(&p);
        for (i = 0; i < self->wheelCount; i++) {
            SoultreeObject_GetPosition(self->wheels[i], &p);
            if (!(p.z <= 0.0f))
                self->wheelbase = p.z;
        }
        self->initialized = 1;
    }
    {
        static s32 s_unused838 = -1;            /* 0x00462838, guarded */

        (void)s_unused838;
    }
    if (!(self->lag <= 0.0f)) {
        t = CP_TIME_AT(self, self->path->time, self->lag);
    } else {
        self->field_524 = 0.0f;
        t = self->path->time;
    }
    CP_POSITION_AT(&self->pos, self, t);
    *(V4 *)&move = *(const V4 *)&self->pos - *(const V4 *)&self->prevPos;
    self->prevPos = self->pos;
    move.y = 0.0f;
    if (self->wheelCount != 0) {                /* the wheels' spin by the distance */
        Vec4_SetW1(&local);
        Mat_InvRotate(&local, move, self->model->world);
        self->wheelAngle += dt * (local.z * self->invWheelRadius);
        self->wheelAngle = fmodf(self->wheelAngle, 6.2831855f);
    }
    fwd = move;
    Vec4_Normalize3(&fwd);
    if (self->fixedDir) {
        self->dir = fwd;
    } else {
        *(V4 *)&self->dir = *(const V4 *)&self->dir * self->dirSmoothing + *(const V4 *)&fwd * (1.0f - self->dirSmoothing);
    }
    if (self->turnWheels && self->wheelCount != 0) {    /* toward the self->path a wheelbase on */
        *(V4 *)&d = CP_POSITION(self, CP_TIME_AT(self, t, -self->wheelbase)) - *(const V4 *)&self->pos;
        Vec4_SetW1(&local2);
        Mat_InvRotate(&local2, d, self->model->world);
        steer = FastAtan2(local2.x, local2.z);
        self->steer = steer;
        self->steer = FMIN(FMAX(steer, -0.52359873f), 0.52359873f);
    }
    {
        static s32 s_unused840 = -1;            /* 0x00462840, guarded */

        (void)s_unused840;
    }
    Vec4_SetW1(&world);
    SoultreeObject_GetPositionIn(self->model, NULL, &world);
    ground = world;
    Vec4_SetW1(&normal);
    if (self->heightFrozen == 0 && (self->keepHeight == 0 || self->pathLoaded != 0)) {
        if (self->terrain != NULL)
            Terrain_GetGround(self->terrain, &ground, &normal, 0, NULL);
        else
            ground.y = self->pos.y;
        if (self->castRay) {                    /* the meshes under it too */
            Mat_Basis(m, &world, &s_axisZ, &s_axisY, 1, 1);
            VIRTUAL_CALL(self->ray, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(
                self->ray, m);
            CollisionObject_Collide(self->ray, 0);
            if (BIT_OF(self->ray->collFlags, 0, 5)) {
                h = (CollisionHit *)self->ray->hit;
                s = 2.0f * (1.0f - h->t) * self->rayHeight - self->rayHeight;
                *(V4 *)&hitPos = *(const V4 *)&world + *(const V4 *)&s_axisY * s;
                if (!(hitPos.y <= ground.y)) {
                    ground = hitPos;
                    normal = h->normal;
                }
            }
        }
        if (self->pathLoaded) {
            self->path->groundY = ground.y;
            if (self->path->groundY == self->lastGroundY) {
                if (self->keepHeight)
                    self->heightFrozen = 1;
            } else {
                self->lastGroundY = self->path->groundY;
            }
        }
    } else {
        ground.y = self->path->groundY;
        normal = s_axisY;
    }
    {
        static s32 s_unused848 = -1;            /* 0x00462848, guarded */

        (void)s_unused848;
    }
    if (self->keepHeight) {
        SoultreeObject_SetOrientation(self->model, &self->dir, &normal, 0, 1, 0);
    } else {
        if (self->fixedDir) {
            self->up = normal;
        } else if (!(VU0_DOT3(&self->up, &normal) <= 0.707f)) {
            *(V4 *)&self->up = *(const V4 *)&self->up * self->upSmoothing + *(const V4 *)&normal * (1.0f - self->upSmoothing);
        }
        k = VU0_DOT3(&self->dir, &self->up);        /* dir without its part along up */
        *(V4 *)&proj = *(const V4 *)&self->up * k;
        *(V4 *)&wheelFwd = *(const V4 *)&self->dir - *(const V4 *)&proj;
        SoultreeObject_SetOrientation(self->model, &wheelFwd, &self->up, 0, 1, 0);
    }
    Vec4_SetW1(&place);
    place.x = self->pos.x + self->offset.x;
    place.z = self->pos.z + self->offset.z;
    place.y = ground.y;
    Vec4_SetW1(&q);
    if (Vec3_Eq(&CP_BODY(self)->centreOfMass, &s_origin)) {
        SoultreeObject_SetPositionIn(self->model, NULL, &place);
    } else {                                    /* the model placed by its centre of mass */
        Mat_Rotate(&CP_BODY(self)->position, *(const Vec4Q *)&CP_BODY(self)->centreOfMass, self->model->world);
        *(V4 *)&q = *(const V4 *)&place - *(const V4 *)&CP_BODY(self)->position;
        SoultreeObject_SetPositionIn(self->model, NULL, &q);
    }
    {
        static s32 s_unused850 = -1;            /* 0x00462850, guarded */

        (void)s_unused850;
    }
    for (i = 0; i < self->wheelCount; i++) {
        if (self->turnWheels && i < 2) {        /* the front wheels steer */
            Orientation_ToVectors(&wheelFwd, &wheelUp, self->steer, -self->wheelAngle, 0.0f);
        } else {
            wheelFwd.x = 0.0f;
            static s32 s_unused858 = -1;        /* 0x00462858, guarded */

            (void)s_unused858;
            PolySinCos(-self->wheelAngle, &wheelFwd.y, &wheelFwd.z);
            wheelUp.x = 0.0f;
            wheelUp.y = wheelFwd.z;
            wheelUp.z = -wheelFwd.y;
        }
        SoultreeObject_SetOrientation(self->wheels[i], &wheelFwd, &wheelUp, 0, 1, 0);
    }
    {
        static s32 s_unused860 = -1;            /* 0x00462860, guarded */

        (void)s_unused860;
    }
    CollisionObject_Update(self->mesh);
    if (self->rayMesh != NULL) {
        CollisionObject_Update(self->rayMesh);
        CollisionObject_Collide(self->rayMesh, 0);
    }
    {
        static s32 s_unused868 = -1;            /* 0x00462868, guarded */

        (void)s_unused868;
    }
    SoultreeObject_UpdateSearch(self->model);
    return PhysicsAnimatedBody_Tick(CP_BODY(self), dt);
}

/* the key at or before time t x duration: the cursor moved to it from
   where it was (inlined twice); the key after it */
static inline u32 CarProcedural_Seek(CarProcedural *self, float T)
{
    u32 i = self->cursor + 1;

    while (i < self->path->count && !(T <= self->path->keys[i].time)) {
        self->cursor++;
        i++;
    }
    while (self->cursor != 0 && T < self->path->keys[self->cursor].time) {
        i--;
        self->cursor--;
    }
    return i;
}

/* 0x0011d5d0 (716 B) slot TIME_AT: the time (seconds) dist behind time
   along the spline (ahead for dist <= 0; that branch lands one key late,
   as the original); 0 at a key of no length */
float CarProcedural_TimeAt(CarProcedural *self, float time, float dist)
{
    float T = time * self->duration;
    float run, frac, rem;
    s32 k;
    u32 i, next;

    i = CarProcedural_Seek(self, T);
    if (!(dist <= 0.0f)) {
        s32 k2;

        run = (T - self->path->keys[self->cursor].time) / (self->path->keys[i].time - self->path->keys[self->cursor].time);
        run *= self->path->keys[self->cursor].length;
        k2 = self->cursor;
        while (run < dist) {
            k2--;
            if (k2 < 0)
                k2 += self->path->count;
            run += self->path->keys[k2].length;
        }
        rem = run - dist;
        if (self->path->keys[k2].length != 0.0f) {
            frac = rem / self->path->keys[k2].length;
            next = (u32)(k2 + 1) % self->path->count;
            run = self->path->keys[k2].time + frac * (self->path->keys[next].time - self->path->keys[k2].time);
            return run * self->invDuration;
        }
        return 0.0f;
    }
    run = (self->path->keys[i].time - T) / (self->path->keys[i].time - self->path->keys[self->cursor].time);
    run *= self->path->keys[self->cursor].length;
    k = self->cursor;
    while (run < FABSF(dist)) {
        k = (u32)(k + 1) % self->path->count;
        run += self->path->keys[k].length;
    }
    rem = run + dist;
    if (self->path->keys[k].length != 0.0f) {
        frac = rem / self->path->keys[k].length;
        next = (u32)(k + 1) % self->path->count;
        run = self->path->keys[next].time + (1.0f - frac) * (self->path->keys[next].time - self->path->keys[k].time);
        return run * self->invDuration;
    }
    return 0.0f;
}

/* 0x0011d8a0 (1400 B) slot POSITION_AT: the path's point at time (wrapped
   to the path's length): a Hermite spline through the keys, its tangents
   from the neighbouring keys (Catmull-Rom by time) */
V4 CarProcedural_PositionAt(CarProcedural *self, float time)
{
    CarPath *path = self->path;
    CarPathKey *keys;
    V4 chord(V4_UNSET), t0(V4_UNSET), t1(V4_UNSET);
    float T, u, h00, h01, h10, h11, f;
    u32 i;

    time = fmodf(time, self->invDuration * path->keys[path->count - 1].time);
    if (time < 0.0f)
        time += self->invDuration * self->path->keys[self->path->count - 1].time;
    if (self->path->count != 0) {
        T = time * self->duration;
        i = CarProcedural_Seek(self, T);
        keys = self->path->keys;
        u = (T - keys[self->cursor].time) / (keys[i].time - keys[self->cursor].time);
        CarProcedural_HermiteBasis(self, u, &h00, &h01, &h10, &h11);
        chord = *(const V4 *)&self->path->keys[i].pos - *(const V4 *)&self->path->keys[self->cursor].pos;
        Vec4_SetW1(&t0);
        Vec4_SetW1(&t1);
        if (self->cursor == 0) {
            t0 = chord;
        } else {
            f = (self->path->keys[i].time - self->path->keys[self->cursor].time) /
                (self->path->keys[i].time - self->path->keys[self->cursor - 1].time);
            t0 = ((*(const V4 *)&self->path->keys[self->cursor].pos - *(const V4 *)&self->path->keys[self->cursor - 1].pos) +
                  chord) * f;
        }
        if (i == self->path->count - 1) {
            t1 = chord;
        } else {
            f = (self->path->keys[i].time - self->path->keys[self->cursor].time) /
                (self->path->keys[i + 1].time - self->path->keys[self->cursor].time);
            t1 = (chord + (*(const V4 *)&self->path->keys[i + 1].pos - *(const V4 *)&self->path->keys[i].pos)) * f;
        }
        return *(const V4 *)&self->path->keys[self->cursor].pos * h00 + *(const V4 *)&self->path->keys[i].pos * h01 +
               t0 * h10 + t1 * h11;
    }
    return *(const V4 *)&s_origin;
}

/* 0x0011de20 (72 B) the cubic Hermite basis at u */
void CarProcedural_HermiteBasis(CarProcedural *self, float u, float *h00, float *h01,
                                float *h10, float *h11)
{
    float u2 = u * u;
    float u3 = u * u2;
    float s = (3.0f * u2 - u3) - u3;

    *h00 = 1.0f - s;
    *h01 = s;
    *h10 = u + ((u3 - u2) - u2);
    *h11 = u3 - u2;
}

/* 0x0011de70 (232 B) slot READ_PATH: the ".cpb" (the count, then the keys) */
void CarProcedural_ReadPath(CarProcedural *self, s64 file)
{
    u32 n;

    self->path = (CarPath *)Mem_New(0x18, kFile, 0x468);
    Stream_Read(g_fileReader, file, self->path, 4, 1);
    n = self->path->count;
    self->path->keys = (CarPathKey *)__construct_new_array(
        Mem_Alloc(n * 0x20 + 0x10, kFile, 0x46c), (void *)CarPathKey_ctor, NULL, 0x20, n);
    Stream_Read(g_fileReader, file, self->path->keys, 0x20, self->path->count);
    self->path->refs = 1;
    self->path->groundY = 0.0f;
    self->path->time = 0.0f;
}

/* 0x0011df60 (100 B) slot WRITE_PATH: the same, written */
void CarProcedural_WritePath(CarProcedural *self, s64 file)
{
    File_Write(g_fileReader, file, self->path, 4, 1);
    File_Write(g_fileReader, file, self->path->keys, 0x20, self->path->count);
}

/* ====================== inlines of the bodies, emitted here first */

/* 0x0011dfd0 (8 B) PhysicsAnimatedBody's slot 42 (CLEAR_HISTORY) */
void PhysicsAnimatedBody_ClearHistory(PhysicsRigidBody *self)
{
}

/* 0x0011dfe0 (8 B) PhysicsBody's slot 32 */
void PhysicsBody_SetField260(PhysicsRigidBody *self, float v)
{
    self->field_260 = v;
}

/* 0x0011dff0 (32 B) PhysicsBody's slot 33 (through a copy) */
void PhysicsBody_SetFieldB0(PhysicsRigidBody *self, const Vec4 *v)
{
    Vec4 t;
    VEC4_COPY_SQ(&t, v);

    self->field_b0 = t;
}

/* 0x0011e010 (12 B) PhysicsBody's slot 34 */
void PhysicsBody_SetField40(PhysicsRigidBody *self, const Vec4 *v)
{
    self->field_40 = *v;
}

/* 0x0011e020 (12 B) PhysicsBody's slot 35 */
void PhysicsBody_SetField50(PhysicsRigidBody *self, const Vec4 *v)
{
    self->field_50 = *v;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041de40 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041de58 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041de68 */
static const void *PhysicsBody_typeinfo_bases[] = {          /* 0x0041de80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsBody_typeinfo[2] = { "PhysicsBody", PhysicsBody_typeinfo_bases };         /* 0x0041de98 */
static const void *PhysicsAnimatedBody_typeinfo_bases[] = {  /* 0x0041dec0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)PhysicsBody_typeinfo, 0, 0, 0,
};
static const void *PhysicsAnimatedBody_typeinfo[2] = { "PhysicsAnimatedBody", PhysicsAnimatedBody_typeinfo_bases }; /* 0x0041dee0 */
static const void *CarProcedural_typeinfo_bases[] = {        /* 0x0041def0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)PhysicsBody_typeinfo, 0, (void *)PhysicsAnimatedBody_typeinfo, 0, 0, 0,
};
static const void *CarProcedural_typeinfo[2] = { "CarProcedural", CarProcedural_typeinfo_bases };       /* 0x0041df18 */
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
void PhysicsBody_AddHandled(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
void PhysicsBody_AddTouching(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
void PhysicsBody_ClearHandled(struct PhysicsRigidBody *);
void PhysicsBody_ClearTouching(struct PhysicsRigidBody *);
int PhysicsBody_IsHandled(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
int PhysicsBody_Render3D(struct PhysicsRigidBody *);
void PhysicsBody_SetAwake(struct PhysicsRigidBody *, int);
void PhysicsBody_SetInertia(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetMass(struct PhysicsRigidBody *, float);
void PhysicsBody_SetMaxSpeed(struct PhysicsRigidBody *, float);
void PhysicsBody_SetMaxSpin(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetModel(struct PhysicsRigidBody *, struct SoultreeNode *);
void *CarProcedural_vtable[] = {              /* 0x00451d30 */
    (void *)CarProcedural_typeinfo, 0, (void *)CarProcedural_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)CarProcedural_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)PhysicsBody_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PhysicsBody_SetModel, (void *)PhysicsBody_SetMass,
    (void *)PhysicsBody_SetInertia, (void *)PhysicsBody_SetMaxSpeed, (void *)PhysicsBody_SetMaxSpin,
    (void *)PhysicsBody_SetField260, (void *)PhysicsBody_SetFieldB0, (void *)PhysicsBody_SetField40,
    (void *)PhysicsBody_SetField50, (void *)PhysicsBody_SetAwake, (void *)PhysicsBody_ClearTouching,
    (void *)PhysicsBody_AddTouching, (void *)PhysicsBody_ClearHandled, (void *)PhysicsBody_AddHandled,
    (void *)PhysicsBody_IsHandled, (void *)PhysicsAnimatedBody_ClearHistory,
    (void *)PhysicsAnimatedBody_GetLocalVelocity, (void *)PhysicsAnimatedBody_GetVelocity,
    (void *)PhysicsAnimatedBody_GetLocalSpin, (void *)PhysicsAnimatedBody_GetSpin,
    (void *)CarProcedural_Create, (void *)CarProcedural_SetTime, (void *)CarProcedural_LoadPath,
    (void *)CarProcedural_ReadPath, (void *)CarProcedural_WritePath, (void *)CarProcedural_ComputeLengths,
    (void *)CarProcedural_TimeAt, (void *)(void (*)(struct CarProcedural *, float))CarProcedural_PositionAt,
};

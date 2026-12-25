/* LightFlare.cpp - curated reconstruction of TU "LightFlare.cpp"
 * (0x1c65d0-0x1c7a3f, asserts at 0x4258a8): LightFlare (vtable 0x455070 :
 * SearchableGameObject), a light's glow: a camera-facing quad drawn with
 * a PSXMesh. PSXMesh.cpp ends before it; KeyFrameController.cpp follows at
 * 0x1c7a40. SearchableGameObject's inline ctor is emitted here, and two
 * BaseTextureMap inlines follow the TU's code (0x1c7880-0x1c7a3f).
 *
 * Each frame the quad's corners are rebuilt around the light from the
 * camera's up and right axes (scaled by size). A rotating flare turns
 * them about the line of sight by the angle of its place on the screen;
 * with g_flareDistanceScale its size grows less than the distance.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/mesh.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/search_node.h"                /* SearchPlacement, Search_* */
#include "curated/physics_object.h"             /* SearchableObject */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern int   GameObject_PrepareGeom(GameObject *self);                          /* 0x00106240 */
extern float PolyCos(float x);                                                  /* 0x001ab0e0 */
extern float PolySin(float x);                                                  /* 0x001ab180 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */
s32 g_dat_00408380 = 1;                             /* 0x00408380 1: flares drawn */
/* the flare's one part: 4 vertices (copied whole) */
typedef struct LightFlareParts { s32 verts[1]; } LightFlareParts;
LightFlareParts g_dat_00408388 = { { 4 } };         /* 0x00408388 */


static const char kFile[] = "LightFlare.cpp";

/* SearchableGameObject (vtable 0x452020 : GameObject, a SearchableObject
   at +0x30) */
typedef struct SearchableGameObject {
    GameObject  base;               /* +0x00 */
    SearchableObject search;        /* +0x30 */
} SearchableGameObject;

/* LightFlare (vtable 0x455070 : SearchableGameObject, 0xa0 B) */
typedef struct LightFlare {
    SearchableGameObject base;      /* +0x00 (0x38: GameObject's s64 makes it 8-aligned) */
    u8          pad38[8];
    Vec4        pos;                /* +0x40 */
    Vec4        corner[4];          /* +0x50 the quad, set by PrepareGeom (strip order
                                       +0x60, +0x50, +0x80, +0x70) */
    PSXMesh    *mesh;               /* +0x90 */
    SearchPlacement *placement;     /* +0x94 */
    float       size;               /* +0x98 */
    s32         rotate;             /* +0x9c turned by its place on the screen */
} LightFlare;

#define MESH_CALL(m, slot, T)   VIRTUAL_CALL((m), base.base.vptr, (slot), T)
#define PSXMESH_SLOT_SET_COLOR  0x9c    /* 37 (u32 argb) */

/* s32 g_flareDistanceScale: the flares' size grows less than the
   distance */
s32 g_flareDistanceScale;                       /* 0x00499140 */

/* the vector header's origin and Y axis (static initializer; X and Z
   follow, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499100 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499110 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x00499120 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00499130 (not used) */

void  LightFlare_SetColor(LightFlare *self, const u32 *argb);
void  LightFlare_Unplace(LightFlare *self);
GameObject *SearchableGameObject_ctor(GameObject *self, int active);

/* 0x001c65d0 (156 B) */
LightFlare *LightFlare_ctor(LightFlare *self, int active)
{
    SearchableGameObject_ctor(&self->base.base, active);
    self->base.base.vptr = LightFlare_vtable;
    VU0_SET_DEFAULT(&self->pos);   /* (vf0) */
    VU0_SET_DEFAULT(&self->corner[0]);   /* (vf0: constructed, not copied) */
    VU0_SET_DEFAULT(&self->corner[1]);
    VU0_SET_DEFAULT(&self->corner[2]);
    VU0_SET_DEFAULT(&self->corner[3]);
    BIT_OF(self->base.search.flags, 0, 0) = 1;
    BIT_OF(self->base.search.flags, 0, 1) = 1;
    self->mesh = NULL;
    self->placement = NULL;
    self->rotate = 1;
    return self;
}

/* 0x001c6670 (124 B) vtable slot 0: out of its search space */
LightFlare *LightFlare_dtor(LightFlare *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = LightFlare_vtable;
        LightFlare_Unplace(self);
        if (self != NULL) {                                     /* ~SearchableGameObject (inlined) */
            self->base.base.vptr = SearchableGameObject_vtable;
            GameObject_dtor(&self->base.base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c66f0 (456 B) the flare at pos: a one-part mesh of 4 vertices
   (positions, normals, UVs) of material, a child of the flare, facing up
   until drawn; its colour */
void LightFlare_Init(LightFlare *self, const Vec4 *pos, const u32 *argb, const char *material,
                     s32 rotate, float size)
{
    LightFlareParts parts = g_dat_00408388;
    PSXMesh *mem;
    s32 i;

    GameObject_Self(&self->base.base);
    self->size = size;
    self->pos = *pos;
    self->rotate = rotate;
    if ((mem = (PSXMesh *)Mem_New(0x70, kFile, 50)) != NULL)
        mem = (__typeof__(mem))PSXMesh_ctor(mem, 1);
    self->mesh = (__typeof__(self->mesh))mem;
    MESH_CALL(self->mesh, MESH_SLOT_BUILD,
              PSXMesh *(*)(PSXMesh *, const char *, u8, s32, const s32 *, s32))(
        self->mesh, material, MESH_VF_POSITION | MESH_VF_NORMAL | MESH_VF_UV, 1, parts.verts, 0);
    GameObject_AddChild(&self->base.base, &self->mesh->base.base, 8);
    MESH_CALL(self->mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
        self->mesh, 0, 0, 0.0f, 0.0f);
    MESH_CALL(self->mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, float, s32, float, s32))(
        self->mesh, 0.0f, 0, 1.0f, 1);
    MESH_CALL(self->mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
        self->mesh, 0, 2, 1.0f, 0.0f);
    MESH_CALL(self->mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
        self->mesh, 0, 3, 1.0f, 1.0f);
    for (i = 0; i < 4; i++) {
        MESH_CALL(self->mesh, MESH_SLOT_SET_NORMAL, void (*)(PSXMesh *, s32, s32, const float *))(
            self->mesh, 0, i, &s_axisY.x);
        MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION,
                  void (*)(PSXMesh *, s32, s32, const float *))(self->mesh, 0, i, &s_origin.x);
    }
    LightFlare_SetColor(self, argb);
}

/* 0x001c68c0 (24 B) the mesh's colour (a tail call) */
void LightFlare_SetColor(LightFlare *self, const u32 *argb)
{
    MESH_CALL(self->mesh, PSXMESH_SLOT_SET_COLOR, void (*)(PSXMesh *, u32))(self->mesh, *argb);
}

/* atan(t) for t in 0 .. 1 by a polynomial (inlined) */
/* (a macro over the caller's t and t2: their registers are the function's) */
#define ATAN_POLY(r) (t = (r), t2 = t * t, t * (0.999215f + t2 * (-0.3211819f + t2 * (0.1462766f - 0.0389929f * t2))))

/* 0x001c68e0 (1432 B) atan2(y, x) by the polynomial, octant by octant;
   y / x when both are about 0, as the original */
float LightFlare_Atan2(float y, float x)
{
    float ax = FABSF(x), ay = FABSF(y);
    float t, t2;

    if (ax < 1e-05f && ay < 1e-05f)
        return y / x;
    if (ax < 1e-05f && !(ay <= 1e-05f))
        if (!(y <= 0.0f))
            return 1.57079637f;
        else
            return -1.57079637f;
    if (ay < 1e-05f && !(ax <= 1e-05f))
        if (!(x <= 0.0f))
            return 0.0f;
        else
            return 3.14159274f;
    if (!(x <= 0.0f) && !(y <= 0.0f))
        if (ay < ax)
            return ATAN_POLY(ay / ax);
        else
            return 1.57079637f - ATAN_POLY(ax / ay);
    if (x < 0.0f && !(y <= 0.0f))
        if (ay < ax)
            return 3.14159274f - ATAN_POLY(ay / ax);
        else
            return 1.57079637f + ATAN_POLY(ax / ay);
    if (x < 0.0f && y < 0.0f)
        if (ay < ax)
            return -3.14159274f + ATAN_POLY(ay / ax);
        else
            return -1.57079637f - ATAN_POLY(ax / ay);
    if (!(x <= 0.0f) && y < 0.0f)
        if (ay < ax)
            return -ATAN_POLY(ay / ax);
        else
            return -1.57079637f + ATAN_POLY(ax / ay);
    return 0.0f;
}

/* v.x r0 + v.y r1 + v.z r2 + r3, w 1 (VU0) (inlined) */
static inline void Vec4_MulMat(Vec4 *out, const Vec4 *v, const Vec4 *r)
{
    Vec4 t;

    VEC4_SET(&t, v->x * r[0].x + v->y * r[1].x + r[3].x + v->z * r[2].x, v->x * r[0].y + v->y * r[1].y + r[3].y + v->z * r[2].y,
             v->x * r[0].z + v->y * r[1].z + v->z * r[2].z + r[3].z, 1.0f);
    *out = t;
}

/* the camera's rotation rows (read again at each use) */
#define LF_V    ((const Vec4 *)(((const u8 *)g_renderer->camera) + 0xc0))

/* sqrt and 1 / sqrt (inlined) */
static inline float LF_Sqrt(float x)
{
    return SQRTF(x);
}
static inline float LF_RSqrt(float x)
{
    return RSQRTF(1.0f, x);
}

/* |v| (x, y, z) (inlined) */
static inline float LF_Length(const Vec4 &v)
{
    return LF_Sqrt((v.x * v.x + v.y * v.y) + v.z * v.z);
}

/* 1 / |(x, y, z)| (inlined) */
static inline float LF_InvLength(float x, float y, float z)
{
    return LF_RSqrt((x * x + y * y) + z * z);
}

/* 0x001c6e80 (1832 B) GameObject slot 14 (PrepareGeom): the quad's
   corners from the camera's axes, turned and scaled; the material's LOD
   clamped */
int LightFlare_PrepareGeom(LightFlare *self)
{
    Vec4 a, b, d, dir, R[4], p, t;
    float ang, s, nx, ny, nz, c, inv;
    s32 matId;

    if (g_dat_00408380 == 0)
        return 1;
    static s32 s_unused = -1;                               /* 0x00499148, guarded */

    (void)s_unused;
    VU0_SET_DEFAULT(&a);
    VEC4_SET(&b, self->size * LF_V[0].y, self->size * LF_V[1].y, self->size * LF_V[2].y, 1.0f);
    d = Vec4Diff(self->pos, *(const Vec4 *)(((const u8 *)g_renderer->camera) + 0x180));
    if (self->rotate != 0) {
        VEC4_SET(&dir, LF_V[0].z, LF_V[1].z, LF_V[2].z, 1.0f);
        VU0_SET_DEFAULT(&p);
        VU0_Transform(&p, &self->pos, (const Vec4 *)(((const u8 *)g_renderer->camera) + 0x100));
        ang = LightFlare_Atan2(p.y, p.x);
        nz = d.z;
        ny = d.y;
        nx = d.x;
        c = PolyCos(ang);
        s = PolySin(ang);
        inv = LF_InvLength(nx, ny, nz);
        nx *= inv;
        ny *= inv;
        nz *= inv;
        {
            float omc = 1.0f - c, sz, sy, sx, q;

            sx = s * nx;
            sy = s * ny;
            sz = s * nz;
            q = omc * nx;
            VEC4_SET(&R[0], c + q * nx, sz + q * ny, q * nz - sy, 0.0f);
            q = omc * ny;
            VEC4_SET(&R[1], q * nx - sz, c + q * ny, sx + q * nz, 0.0f);
            q = omc * nz;
            VEC4_SET(&R[2], sy + q * nx, q * ny - sx, c + q * nz, 0.0f);
        }
        VEC4_SET(&R[3], 0.0f, 0.0f, 0.0f, 1.0f);
        VU0_Transform(&b, &b, R);                           /* about the line of sight */
        VU0_Cross(&a, &dir, &b);
    } else {
        a = Vec4Make(self->size * LF_V[0].x, self->size * LF_V[1].x, self->size * LF_V[2].x, 1.0f);
    }

    /* the corners, the size kept on screen when the distance scales it */
    VU0_SET_DEFAULT(&t);
    if (g_flareDistanceScale != 0) {
        float k = 1.0f;
        static float s_distScale = k;                       /* 0x00499150, guarded */
        static float s_minScale = 1.0f;                     /* 0x00499158, guarded */

        k = 1.0f / FMAX(s_minScale, s_distScale * LF_Length(d));

        t = Vec4Scaled(Vec4Diff(a, b), k);
        self->corner[0] = Vec4Diff(self->pos, t);
        self->corner[3] = Vec4Sum(self->pos, t);
        t = Vec4Scaled(Vec4Sum(a, b), k);
        self->corner[1] = Vec4Diff(self->pos, t);
        self->corner[2] = Vec4Sum(self->pos, t);
    } else {
        t = Vec4Diff(a, b);
        self->corner[0] = Vec4Diff(self->pos, t);
        self->corner[3] = Vec4Sum(self->pos, t);
        t = Vec4Sum(a, b);
        self->corner[1] = Vec4Diff(self->pos, t);
        self->corner[2] = Vec4Sum(self->pos, t);
    }

    matId = self->mesh->base.geom->materialId;
    if (matId != -1)
        SurfaceMaterial_ClampLod((PSXSurfaceMaterial *)g_materialTable->entries[matId].object);
    GameObject_PrepareGeom(&self->base.base);
    return 1;
}

/* 0x001c75b0 (204 B) GameObject slot 16 (Render3D): the corners into the
   mesh, then the children */
int LightFlare_Render3D(LightFlare *self)
{
    if (g_dat_00408380 == 0)
        return 1;
    static s32 s_unused = -1;                               /* 0x00499160, guarded */

    (void)s_unused;
    MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION, void (*)(PSXMesh *, s32, s32, const float *))(
        self->mesh, 0, 0, &self->corner[1].x);
    MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION, void (*)(PSXMesh *, s32, s32, const float *))(
        self->mesh, 0, 1, &self->corner[0].x);
    MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION, void (*)(PSXMesh *, s32, s32, const float *))(
        self->mesh, 0, 2, &self->corner[3].x);
    MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION, void (*)(PSXMesh *, s32, s32, const float *))(
        self->mesh, 0, 3, &self->corner[2].x);
    GameObject_Render3D(&self->base.base);
    return 1;
}

/* 0x001c7680 (80 B) out of its search space */
void LightFlare_Unplace(LightFlare *self)
{
    if (self->placement != NULL) {
        Search_Remove(self->placement, (SearchableObject *)Base_Of(self, OFFSET_OF(LightFlare, base.search)));
        SearchPlacement_dtor(self->placement, 1);
        self->placement = NULL;
    }
}

/* 0x001c76d0 (140 B) into space, a point at pos */
void LightFlare_Place(LightFlare *self, void *space, s32 mode)
{
    SearchPlacement *mem = (SearchPlacement *)Mem_New(0x30, kFile, 261);

    mem = (mem != NULL) ? (__typeof__(mem))SearchPlacement_ctor(mem) : mem;
    self->placement = (__typeof__(self->placement))mem;
    Search_Insert(self->placement, (SearchableObject *)Base_Of(self, 0x30), space, mode,
                  &self->pos, &s_origin, 0.0f);
}

static u8 s_typeId = 0xff;                                  /* gp-0x7fe4 */

/* 0x001c7760 (288 B) SearchableGameObject::SearchableGameObject (an
   inline, emitted here without optimization): its search part cleared,
   typed "SearchableGameObject" (the id looked up once) */
GameObject *SearchableGameObject_ctor(GameObject *volatile self, int active)
{
    GameObject_ctor(self, active);
    ((SearchableGameObject *)self)->search.field_0 = 0;
    ((SearchableGameObject *)self)->search.field_2 = 0xff;
    BIT_OF(((SearchableGameObject *)self)->search.flags, 0, 0) = 0;
    BIT_OF(((SearchableGameObject *)self)->search.flags, 0, 1) = 0;
    BIT_OF(((SearchableGameObject *)self)->search.flags, 0, 2) = 0;
    self->vptr = SearchableGameObject_vtable;
    if (s_typeId == 0xff)
        s_typeId = TypeRegistry_GetId(g_typeRegistry, "SearchableGameObject");
    ((SearchableGameObject *)self)->search.field_2 = s_typeId;
    BIT_OF(((SearchableGameObject *)self)->search.flags, 0, 0) = 1;
    BIT_OF(((SearchableGameObject *)self)->search.flags, 0, 1) = 0;
    BIT_OF(((SearchableGameObject *)self)->search.flags, 0, 2) = 0;
    return self;
}

/* ============================== BaseTextureMap inlines emitted after the TU */

/* 0x001c7880 (96 B) BaseTextureMap::BaseTextureMap (unoptimized): no
   flags, no size, the LOD range reset (slot 5) */
TextureMap *BaseTextureMap_ctor(TextureMap *volatile self)
{
    BaseObject_ctor(self);
    self->vtbl = BaseTextureMap_vtable;
    self->flags = 0;
    self->width = 0;
    self->height = 0;
    VIRTUAL_CALL(self, vtbl, 0x1c, void (*)(TextureMap *))(self);  /* ResetLod */
    return self;
}

/* 0x001c78e0 (348 B) the LOD level of image drawn size pixels across (at
   most twice its width): 4 below 32 up to 8 from 256 (the fraction is an
   integer division, so 0 below twice the step, as the original); image's
   LOD range widened to it. The level. */
float TexImage_LodForSize(PSXTexMap *image, float size)
{
    s32 s, level, base;
    float frac;

    FTOI_STORE_S(s, size);
    s = (s > image->width * 2) ? image->width * 2 : s;
    if (!(s < 0x100)) {
        base = 0x100;
        level = 8;
    } else if (!(s < 0x80)) {
        base = 0x80;
        level = 7;
    } else if (!(s < 0x40)) {
        base = 0x40;
        level = 6;
    } else if (!(s < 0x20)) {
        base = 0x20;
        level = 5;
    } else {
        base = 0x10;
        level = 4;
    }
    frac = (float)((s - base) / base);
    frac = FMAX(frac, 0.0f);
    if (!((float)level + frac <= image->lodMin))
        image->lodMin = (float)level + frac;
    if ((float)level + frac < image->lodMax || !(image->lodMax <= image->lodMin))
        image->lodMax = (float)level + frac;
    return (float)level + frac;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x004258e8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425900 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00425918 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00425928 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x00425950 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const char kSearchableGameObjectTypeName[] = "SearchableGameObject";          /* 0x00425930 */
static const void *SearchableGameObject_typeinfo[2] = { kSearchableGameObjectTypeName, SearchableGameObject_typeinfo_bases }; /* 0x00425970 */
static const void *LightFlare_typeinfo_bases[] = {           /* 0x00425980 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *LightFlare_typeinfo[2] = { "LightFlare", LightFlare_typeinfo_bases };          /* 0x004259a8 */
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
void *LightFlare_vtable[] = {                 /* 0x00455070 */
    (void *)LightFlare_typeinfo, 0, (void *)LightFlare_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)LightFlare_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)LightFlare_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

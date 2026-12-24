/* TireTrack.cpp - curated reconstruction of TU "TireTrack.cpp"
 * (0x31fc80-0x320d7f, asserts at 0x445220): TireTrack (vtable 0x460050 :
 * GameObject; curated/tire_track.h), the marks a tire leaves - a ribbon
 * laid two vertices a point into the strips of a PSXMesh, round robin,
 * its texture running along it, faded by the alpha given.
 * QuadzillaCameraFirstPerson.cpp ends before it.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/tire_track.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/mesh.h"               /* PSXMesh, MESH_SLOT_* */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/v4.h"                 /* V4: the vector class */

extern GameObject *GameObject_AddChild(GameObject *self, GameObject *child, u32 events); /* 0x00105fa0 */
extern float sqrtf(float x);                                                    /* rsqrt.s, VU0 */

static const char kFile[] = "TireTrack.cpp";

#define TIRETRACK_VTABLE        (TireTrack_vtable)
#define RAND_UNIT               4.656613e-10f   /* 1 / 2^31 */
#define MESH_CALL(m, slot, T)   VIRTUAL_CALL((m), base.base.vptr, (slot), T)
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */

/* the vector header (static initializer 0x00450bf0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8020 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8030 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8040 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8050 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = 1.0f / SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* the mesh's vertex v of the current strip (inlined) */
static inline void Track_SetPos(TireTrack *self, s32 v, const Vec4 *p)
{
    MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION, void (*)(struct PSXMesh *, s32, s32, const float *))(
        self->mesh, self->strip, v, &p->x);
}

static inline void Track_SetNormal(TireTrack *self, s32 v, const Vec4 *n)
{
    MESH_CALL(self->mesh, MESH_SLOT_SET_NORMAL, void (*)(struct PSXMesh *, s32, s32, const float *))(
        self->mesh, self->strip, v, &n->x);
}

static inline void Track_SetColor(TireTrack *self, s32 v, u32 argb)
{
    MESH_CALL(self->mesh, MESH_SLOT_SET_COLOR, void (*)(struct PSXMesh *, s32, s32, u32))(
        self->mesh, self->strip, v, argb);
}

static inline void Track_SetUV(TireTrack *self, s32 v, float s, float t)
{
    MESH_CALL(self->mesh, MESH_SLOT_SET_UV, void (*)(struct PSXMesh *, s32, s32, float, float))(
        self->mesh, self->strip, v, s, t);
}

/* the current strip started at this point: its other pairs collapsed on
   it, unseen; its first pair laid (inlined twice) */
#define TT_ARGB(t, a) ((((a) & 0xff) << 24) | ((t)->r << 16) | ((t)->g << 8) | (t)->b)
#define TT_RGB(t)     (((t)->r << 16) | ((t)->g << 8) | (t)->b)

static inline void Track_StartStrip(TireTrack *self, u32 a, float t1, s32 &k)
{
    for (k = 2; k < TIRETRACK_STRIP_VERTS; k += 2) {
        Track_SetNormal(self, k, &self->normal);
        Track_SetPos(self, k, &self->left);
        Track_SetColor(self, k, 0);
        Track_SetNormal(self, k + 1, &self->normal);
        Track_SetPos(self, k + 1, &self->right);
        Track_SetColor(self, k + 1, 0);
    }
    Track_SetNormal(self, 0, &self->normal);
    Track_SetPos(self, 0, &self->left);
    Track_SetColor(self, 0, TT_ARGB(self, a));
    Track_SetUV(self, 0, 0.0f, 0.0f);
    Track_SetNormal(self, 1, &self->normal);
    Track_SetPos(self, 1, &self->right);
    Track_SetColor(self, 1, TT_ARGB(self, a));
    Track_SetUV(self, 1, 0.0f, t1);
}

/* the distance from the last point kept to this one (inlined twice) */
static inline float TT_LenSq(const V4 &d)
{
    return (d.x * d.x + d.y * d.y) + d.z * d.z;
}

static inline float Track_Step(TireTrack *self)
{
    V4 d(self->lastPos.x - self->pos.x, self->lastPos.y - self->pos.y,
         self->lastPos.z - self->pos.z, 1.0f);
    float len2 = (d.x * d.x + d.y * d.y) + d.z * d.z;

    if (0.0f == len2)
        return 0.0f;
    return 1.0f / RSQRTF(1.0f, len2);
}

/* 0x0031fc80 (228 B) */
TireTrack *TireTrack_ctor(TireTrack *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = TIRETRACK_VTABLE;
    Vec4_Default(&self->lastPos);
    Vec4_Default(&self->lastNormal);
    Vec4_Default(&self->pos);
    Vec4_Default(&self->normal);
    Vec4_Default(&self->left);
    Vec4_Default(&self->right);
    self->mesh = NULL;
    self->stripCount = 0;
    self->strip = 0;
    self->vertCount = 0;
    self->restart = 1;
    self->first = 1;
    self->lastPos = s_origin;
    self->pos = s_origin;
    self->normal = s_origin;
    self->lastNormal = s_origin;
    self->left = s_origin;
    self->right = s_origin;
    self->vAccum = 0.0f;
    self->lift = 0.0f;
    self->r = 0x80;
    self->g = 0x80;
    self->b = 0x80;
    self->clear = 1;
    return self;
}

/* 0x0031fd70 (348 B) the marks' height above the ground and colour
   (0xRRGGBB); strips of 16 vertices of material in a mesh (its child) */
TireTrack *TireTrack_Init(TireTrack *self, const char *material, s32 strips, u32 color, float lift)
{
    s32 *verts;
    struct PSXMesh *m;
    s32 i;

    self->lift = lift;
    self->r = (u8)((s32)color >> 16);
    self->g = (u8)((s32)color >> 8);
    self->b = (u8)color;
    verts = (s32 *)Mem_Alloc(strips << 2, kFile, 62);
    for (i = 0; i < strips; i++)
        verts[i] = TIRETRACK_STRIP_VERTS;
    self->stripCount = strips;
    m = (struct PSXMesh *)Mem_New(0x70, kFile, 69);
    if (m != NULL)
        m = PSXMesh_ctor(m, 1);
    self->mesh = m;
    MESH_CALL(self->mesh, MESH_SLOT_BUILD,
              void (*)(struct PSXMesh *, const char *, s32, s32, s32 *, s32))(self->mesh, material,
                                                                             15, strips, verts, 0);
    GameObject_AddChild(&self->base, &self->mesh->base.base, 8);
    Mem_FreeUntagged(verts);
    return self;
}

/* 0x0031fed0 (3312 B) a point of the marks at at on the ground of normal
   (halfWidth each side, alpha 0 .. 1 a quarter opaque at most): the pair
   of vertices square to the ribbon, a little above the ground (with a
   jitter); a new strip started after a break (its first pair laid again
   at the next point); the pair laid after the last one kept and the rest
   of the strip collapsed on this point; the point kept once minDist from
   the last; the next strip when this one is full (tire not used) */
void TireTrack_AddPoint(TireTrack *self, const Vec4 *at, const Vec4 *normal,
                        struct TireModel *tire, float halfWidth, float minDist, float alpha)
{
    float lift, len, one, v, segLen, step;
    u32 a;
    s32 i, j, k2;

    (void)tire;
    alpha = FMAX(FMIN(alpha, 1.0f), 0.0f);
    a = (u32)(64.0f * alpha) & 0xff;
    if (self->restart != 0) {
        self->lastPos = *at;
        self->lastNormal = *normal;
        self->restart = 0;
    }
    self->pos = *at;
    self->normal = *normal;
    lift = self->lift;
    lift += 0.01f * (RAND_UNIT * (float)rand());
    {
        float len2 = TT_LenSq(V4(self->lastPos.x - self->pos.x, self->lastPos.y - self->pos.y,
                                 self->lastPos.z - self->pos.z, 1.0f));

        if (0.0f == len2)
            len = 0.0f;
        else
            len = 1.0f / RSQRTF(1.0f, len2);
    }
    segLen = len / halfWidth;
    one = 1.0f;
    v = 0.0f;
    if (self->vertCount > 0)
        v = v + (self->vAccum + segLen);
    V4M dir, side;

    dir.SetNormalized((V4 &)self->lastPos - (V4 &)self->pos);
    side.SetCross(dir, (V4 &)self->normal);
    (V4 &)self->left = -side * halfWidth + (V4 &)self->normal * lift + (V4 &)self->pos;
    (V4 &)self->right = side * halfWidth + (V4 &)self->normal * lift + (V4 &)self->pos;
    i = self->vertCount;
    j = i + 1;
    k2 = i + 2;
    if (i == 0) {
        Track_StartStrip(self, a, one, k2);
        self->vertCount = self->vertCount + 2;
        self->lastPos = self->pos;
        return;
    }
    if (i == 2 && self->first != 0) {
        Vec4 left0, right0;

        (V4 &)left0 = -side * halfWidth + (V4 &)self->lastNormal * lift + (V4 &)self->lastPos;
        (V4 &)right0 = side * halfWidth + (V4 &)self->lastNormal * lift + (V4 &)self->lastPos;
        Track_SetPos(self, 0, &left0);
        Track_SetPos(self, 1, &right0);
        self->first = 0;
    }
    Track_SetNormal(self, i, &self->normal);
    Track_SetNormal(self, j, &self->normal);
    Track_SetPos(self, i, &self->left);
    Track_SetPos(self, j, &self->right);
    Track_SetColor(self, i, TT_ARGB(self, a));
    Track_SetColor(self, j, TT_ARGB(self, a));
    Track_SetUV(self, i, v, 0.0f);
    Track_SetUV(self, j, v, one);
    for (; k2 < TIRETRACK_STRIP_VERTS; k2++) {
        Track_SetPos(self, k2, &self->pos);
        Track_SetColor(self, k2, TT_RGB(self));
    }
    {
        float len2 = TT_LenSq(V4(self->lastPos.x - self->pos.x, self->lastPos.y - self->pos.y,
                                 self->lastPos.z - self->pos.z, 1.0f));

        if (0.0f == len2)
            step = 0.0f;
        else
            step = 1.0f / RSQRTF(1.0f, len2);
    }
    if (!(step <= minDist)) {
        self->vertCount = self->vertCount + 2;
        self->vAccum = self->vAccum + segLen;
        self->lastPos = self->pos;
        self->lastNormal = self->normal;
    }
    if (!(self->vertCount < TIRETRACK_STRIP_VERTS)) {
        self->vertCount = 0;
        self->vAccum = 0.0f;
        self->strip = self->strip + 1;
        if (!(self->strip < self->stripCount))
            self->strip = 0;
        Track_StartStrip(self, a, one, k2);
        self->vertCount = self->vertCount + 2;
    }
}

/* 0x00320bc0 (68 B) the ribbon broken (the tire off the marking ground):
   the next point starts the next strip */
void TireTrack_Break(TireTrack *self)
{
    if (self->restart == 0) {
        self->vertCount = 0;
        self->vAccum = 0.0f;
        self->strip = self->strip + 1;
        if (!(self->strip < self->stripCount))
            self->strip = 0;
        self->first = 1;
        self->restart = 1;
    }
}

/* 0x00320c10 (196 B) every strip's vertices at the origin, unseen */
void TireTrack_Clear(TireTrack *self)
{
    s32 i, j;

    for (i = 0; i < self->stripCount; i++) {
        for (j = 0; j < TIRETRACK_STRIP_VERTS; j++) {
            MESH_CALL(self->mesh, MESH_SLOT_SET_COLOR, void (*)(struct PSXMesh *, s32, s32, u32))(
                self->mesh, i, j, 0);
            MESH_CALL(self->mesh, MESH_SLOT_SET_NORMAL,
                      void (*)(struct PSXMesh *, s32, s32, const float *))(self->mesh, i, j,
                                                                           &s_axisY.x);
            MESH_CALL(self->mesh, MESH_SLOT_SET_POSITION,
                      void (*)(struct PSXMesh *, s32, s32, const float *))(self->mesh, i, j,
                                                                           &s_origin.x);
        }
    }
    self->vertCount = 0;
    self->vAccum = 0.0f;
    self->strip = 0;
}

/* 0x00320ce0 (60 B) GameObject vtable slot 16: cleared the first time */
int TireTrack_Render3D(TireTrack *self)
{
    if (self->clear != 0) {
        TireTrack_Clear(self);
        self->clear = 0;
    }
    return GameObject_Render3D(&self->base);
}

/* 0x00320d20 (96 B) GameObject vtable slot 0 */
TireTrack *TireTrack_dtor(TireTrack *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TIRETRACK_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    (void)s_axisX;
    (void)s_axisZ;
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00445250 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00445268 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445278 */
static const void *TireTrack_typeinfo_bases[] = {            /* 0x00445280 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TireTrack_typeinfo[2] = { "TireTrack", TireTrack_typeinfo_bases };           /* 0x00445298 */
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
void *TireTrack_vtable[] = {                  /* 0x00460050 */
    (void *)TireTrack_typeinfo, 0, (void *)TireTrack_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)TireTrack_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

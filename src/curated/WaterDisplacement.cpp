/* WaterDisplacement.cpp - curated reconstruction of the WaterDisplacement
 * TU (0x18d650-0x18e90f, no asserts; its typeinfo names follow
 * PSXMpegVideo.cpp's at 0x420d10): WaterDisplacement (vtable 0x453720 :
 * GameObject, 0xf0 B; see curated/water.h). PSXMpegVideo.cpp ends before
 * it; PSXWaterDisplacement.cpp follows at 0x18e910.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/water.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/camera.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497700 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497710 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00497720 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00497730 (not used) */

extern void  Camera_SetClip(Camera *cam, float nearZ, float farZ);              /* FUN_0011ad20 */
extern int   Camera_ResetClip(Camera *cam);                                     /* 0x0011ab50 */
extern int   GameObject_PrepareGeom(GameObject *self);                          /* 0x00106240 */
extern int   PSXSignatureWave_Tick(PSXSignatureWave *self, float dt, u32 *frame); /* 0x00198080 */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float PolyTan(float x);                                                  /* FUN_001ab2a0 */
extern float sqrtf(float x);                                                    /* sqrt.s */

extern float g_waterLevel;                      /* 0x00497794 */
extern PSXWater *g_water;                       /* 0x00497ad0 (Water.cpp) */

/* "AdditionalFov", read by Water.cpp */
float g_waterAdditionalFov = 4.0f;              /* 0x00404eb8 */

/* the camera's position, forward vector, and its frustum */
#define CAM_POSV(c)             (*(const V4 *)((u8 *)(c) + 0x180))
#define CAM_DIRV(c)             (*(const V4 *)((u8 *)(c) + 0x190))
#define CAM_POS_X(c)            CAM_F32(c, 0x180)
#define CAM_POS_Y(c)            CAM_F32(c, 0x184)
#define CAM_POS_Z(c)            CAM_F32(c, 0x188)
#define CAM_DIR_X(c)            CAM_F32(c, 0x190)
#define CAM_DIR_Y(c)            CAM_F32(c, 0x194)
#define CAM_DIR_Z(c)            CAM_F32(c, 0x198)
#define CAM_FOV(c)              CAM_F32(c, 0x1e0)       /* degrees */
#define CAM_ASPECT(c)           CAM_F32(c, 0x208)
#define CAM_NEAR(c)             CAM_F32(c, 0x20c)
#define CAM_FAR(c)              CAM_F32(c, 0x210)
#define CAM_SLOT_UPDATE         0x78                    /* the projection rebuilt */

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline void Vec4_Set(Vec4 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = 1.0f;
}

/* the xyz dot product (vmul.xyz, vadday.x, vmaddz.x) */
static inline float Vec4_Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + 1.0f * (a->z * b->z);
}

/* 0x0018d650 (156 B) */
WaterDisplacement *WaterDisplacement_ctor(WaterDisplacement *self)
{
    s32 i;

    GameObject_ctor(&self->base, 1);
    self->base.vptr = WaterDisplacement_vtable;
    Vec4_Default(&self->side);
    Vec4_Default(&self->up);
    VU0_SET_DEFAULT_ARRAY(&self->quad[0], &self->quad[4]);
    Vec4_Default(&self->savedCam1a0);
    self->field_38 = NULL;
    self->field_34 = 0;
    for (i = 0; i < 4; i++)
        self->field_3c[i] = 0;
    self->time = 0.0f;
    return self;
}

/* 0x0018d6f0 (96 B) vtable slot 0 */
WaterDisplacement *WaterDisplacement_dtor(WaterDisplacement *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = WaterDisplacement_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0018d750 (16 B) vtable slot 27 */
WaterDisplacement *WaterDisplacement_Init(WaterDisplacement *self, s32 a, s32 unused, s32 b)
{
    (void)unused;
    self->field_30 = a;
    self->field_64 = b;
    return self;
}

/* 0x0018d760 (276 B) vtable slot 12: the animation frame from the time
   (Water's rate), each displacement object ticked with it */
int WaterDisplacement_Tick(WaterDisplacement *self, float dt)
{
    u32   frame[8];
    float f;
    s32   i;
    void *item;

    if (GAMECFG_S32(0x120) != 0)
        return 1;
    self->time += dt;
    f = self->time * *(float *)((u8 *)g_water + 0xac);
    frame[0] = (u32)f;
    f = fmodf(f, 1.0f);
    self->blend = f;
    self->blend2 = 1.0f - f;
    i = 0;
    while ((item = self->items[i++]) != NULL)
        PSXSignatureWave_Tick((PSXSignatureWave *)item, dt, frame);
    return GameObject_Tick(&self->base, dt);
}

/* 0x0018d880 (344 B) vtable slot 14: the displacement objects prepared
   (and listed) with the camera's far plane at field_38's and its field of
   view widened by g_waterAdditionalFov, the camera restored after */
int WaterDisplacement_PrepareGeom(WaterDisplacement *self)
{
    Camera     *cam = g_renderer->camera;
    u8        **p;
    GameObject *item;
    s32         i, n;

    Camera_SetClip(cam, cam->nearZ, *(float *)(self->field_38 + 0x38));
    self->savedFov = cam->fov;
    self->savedAspect = cam->aspect;
    cam->fov = self->savedFov + g_waterAdditionalFov;
    VIRTUAL_CALL_AT(8, CAM_SLOT_UPDATE, void (*)(Camera *))(cam);
    p = self->field_60;
    if (p != NULL) {
        while (*(u32 *)p != 0)
            VIRTUAL_CALL_AT(0x168, 0xb4, void (*)(u8 *))(*p++);
    }
    i = 0;
    n = 0;
    while ((item = self->items[i++]) != NULL) {
        self->prepared[n++] = item;
        VIRTUAL_CALL(item, vptr, GO_SLOT_PREPARE_GEOM, int (*)(GameObject *))(item);
    }
    self->prepared[n] = NULL;
    Camera_ResetClip(cam);
    cam->fov = self->savedFov;
    cam->aspect = self->savedAspect;
    VIRTUAL_CALL_AT(8, CAM_SLOT_UPDATE, void (*)(Camera *))(cam);
    return GameObject_PrepareGeom(&self->base);
}

/* where the segment a -> a + d meets the plane through point with normal
   n: 1 and the point in hit when it does (inlined four times) */
static inline s32 WaterDisplacement_Cross(const Vec4 *n, const Vec4 *point, const V4 &a,
                                   const V4 &b, V4 &hit)
{
    V4 d = b - a;
    float den, t;

    den = VU0_DOT3(n, &d);
    if (den != 0.0f) {
        V4 ap = (const V4 &)*point - a;

        t = VU0_DOT3(n, &ap) / den;
        if (!(t < 0.0f) && t <= 1.0f) {
            hit = a + d * t;
            return 1;
        }
    }
    return 0;
}

/* 0x0018d9e0 (3880 B) the camera frustum against the water plane (point,
   normal): where the water's strips start, their step across and their
   half height (Water +0x110: the near plane's top centre less its side
   extent, +0xf0, +0x100), and the quad of the water seen: where the near
   and far planes' vertical centre lines and the lines joining their ends
   (top to top, bottom to bottom) cross it, widened by the frustum's side
   extent (scaled to the distance on the joining lines); 1 when anything
   crossed */
s32 WaterDisplacement_ClipFrustum(WaterDisplacement *self, const Vec4 *point, const Vec4 *normal)
{
    Camera *cam = g_renderer->camera;
    V4      fd, hd, c, vn, vf, sn, sf, sk, hit[4], nearTop, farTop, nearBot, farBot;
    s32     crossed[4];
    float   t, k, f;
    s32     any;
    u8      below;

    any = 0;
    below = CAM_POS_Y(cam) < g_waterLevel;
    t = PolyTan(0.01745329f * (0.5f * CAM_FOV(cam)));

    /* the near plane */
    c = CAM_DIRV(cam) * CAM_NEAR(cam) + CAM_POSV(cam);
    vn = (const V4 &)self->up * (t * CAM_NEAR(cam)) * CAM_ASPECT(cam);
    sn = (const V4 &)self->side * (t * CAM_NEAR(cam));
    nearTop = c + vn;
    nearBot = c - vn;
    *(V4 *)((u8 *)g_water + 0x110) = c + vn - sn;
    *(V4 *)((u8 *)g_water + 0xf0) = sn * 2.0f / (float)(g_water->strips * 19 - 2);
    *(V4 *)((u8 *)g_water + 0x100) = vn;

    /* the far plane */
    f = CAM_FAR(cam);
    c = CAM_DIRV(cam) * f + CAM_POSV(cam);
    vf = (const V4 &)self->up * (t * f) * CAM_ASPECT(cam);
    sf = (const V4 &)self->side * (t * f);
    farTop = c + vf;
    farBot = c - vf;

    /* the four edges */
    crossed[0] = WaterDisplacement_Cross(normal, point, nearTop, nearBot, hit[0]);
    crossed[1] = WaterDisplacement_Cross(normal, point, farTop, farBot, hit[1]);
    crossed[2] = WaterDisplacement_Cross(normal, point, nearTop, farTop, hit[2]);
    crossed[3] = WaterDisplacement_Cross(normal, point, nearBot, farBot, hit[3]);

    if (crossed[0]) {
        any = 1;
        (V4 &)self->quad[1] = hit[0] - sn;
        (V4 &)self->quad[3] = hit[0] + sn;
    }
    if (crossed[1]) {
        any = 1;
        (V4 &)self->quad[0] = hit[1] - sf;
        (V4 &)self->quad[2] = hit[1] + sf;
    }
    if (crossed[2]) {
        any = 1;
        fd = farTop - CAM_POSV(cam);
        hd = hit[2] - CAM_POSV(cam);
        k = SQRTF(hd.x * hd.x + hd.y * hd.y + hd.z * hd.z) / SQRTF(fd.x * fd.x + fd.y * fd.y + fd.z * fd.z);
        sk = sf * k;
        ((V4 *)self->quad)[below ? 1 : 0] = hit[2] - sk;
        ((V4 *)self->quad)[below ? 3 : 2] = hit[2] + sk;
    }
    if (crossed[3]) {
        any = 1;
        fd = farBot - CAM_POSV(cam);
        hd = hit[3] - CAM_POSV(cam);
        k = SQRTF(hd.x * hd.x + hd.y * hd.y + hd.z * hd.z) / SQRTF(fd.x * fd.x + fd.y * fd.y + fd.z * fd.z);
        sk = sf * k;
        ((V4 *)self->quad)[below ? 0 : 1] = hit[3] - sk;
        ((V4 *)self->quad)[below ? 2 : 3] = hit[3] + sk;
    }
    return any;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420d38 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420d50 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420d60 */
static const void *WaterDisplacement_typeinfo_bases[] = {    /* 0x00420d70 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *WaterDisplacement_typeinfo[2] = { "WaterDisplacement", WaterDisplacement_typeinfo_bases };   /* 0x00420d88 */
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
void *WaterDisplacement_vtable[] = {          /* 0x00453720 */
    (void *)WaterDisplacement_typeinfo, 0, (void *)WaterDisplacement_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)WaterDisplacement_Tick, (void *)GameObject_Slot13,
    (void *)WaterDisplacement_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)WaterDisplacement_Init,
};

/* PSXCamera.cpp - curated reconstruction of TU "PSXCamera.cpp"
 * (0x152320-0x152daf, asserts at 0x41f358): PSXCamera (vtable 0x452a40
 * : Camera : GameObject, see curated/psx_camera.h). The previous TU ends at 0x152318;
 * PSXControl.cpp follows at 0x152db0. (The legacy PSXControl.cpp stubs
 * listed 0x152840-0x152d50 as PSXControl's; they are this camera's.)
 *
 * The screen sits in the middle of the GS's 4096 square: x0 .. x1 and
 * y0 .. y1 about 2048. The screen matrix takes the projection's -1 .. 1
 * there (y down), z from near .. far; ratioX and ratioY are how far the
 * screen's half extent may grow before it leaves the square, scaling the
 * perspective for the guard band clip. Slot 27 saves the frame buffer as
 * image<n>.tga.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/psx_camera.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/texture_cache.h"     /* g_textureCache */
#include "curated/psx_video_card.h"    /* PSXVideoCard.fbp1 */
#include "curated/psx_file_io.h"       /* fopen, fclose */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004866b0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004866c0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004866d0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004866e0 (not used) */

extern float FastAtan2(float y, float x);                                       /* FUN_001ab880 */
extern float fabsf(float x);                                                    /* abs.s */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */
extern void  FlushCache(int mode);                                              /* 0x0035a420 */
extern s32   PSXVideoCard_GetDisplayFbp(PSXVideoCard *self);                    /* 0x00161300 */
extern void  TextureTransfer_ReadVramSync(TextureTransfer *self, void *dst, s32 sbp, s32 bufWidth,
                                          s32 width, s32 height, s32 x, s32 y, u32 psm,
                                          s32 bytes);                           /* 0x00186ca0 */
extern void  Tga_Save(u8 *pixels, s16 width, s16 height, s32 stride, const char *path,
                      u8 descriptor);                                           /* 0x0016cf90 */

static const char kFile[] = "PSXCamera.cpp";

#define PSXCAMERA_VTABLE        (PSXCamera_vtable)
#define GS_CENTRE               2048.0f
#define GS_MAX                  4095.0f
#define RT_CALL(o, slot, T)     VIRTUAL_CALL((o), vtbl50, (slot), T)

/* out = a x b, row vectors (VU0) (inlined) */
static inline void Mat_Mul(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL(out, a, b);
#else
    Vec4 r[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        r[i].x = b[0].x * a[i].x + b[1].x * a[i].y + b[2].x * a[i].z + b[3].x * a[i].w;
        r[i].y = b[0].y * a[i].x + b[1].y * a[i].y + b[2].y * a[i].z + b[3].y * a[i].w;
        r[i].z = b[0].z * a[i].x + b[1].z * a[i].y + b[2].z * a[i].z + b[3].z * a[i].w;
        r[i].w = b[0].w * a[i].x + b[1].w * a[i].y + b[2].w * a[i].z + b[3].w * a[i].w;
    }
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* the identity (VU0 vf0 and its rotations) (inlined) */
/* out = m (inlined) */
static inline void Mat_Copy(Vec4 *out, const Vec4 *m)
{
    VU0_MATCOPY(out, m);
}

static inline void Mat_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[3].x = 0.0f; m[3].y = 0.0f; m[3].z = 0.0f; m[3].w = 1.0f;
#endif
}

void  PSXCamera_CalcAngle(PSXCamera *self);
void  PSXCamera_CalcRatios(PSXCamera *self);

/* 0x00152320 (64 B) */
PSXCamera *PSXCamera_ctor(PSXCamera *self, int active)
{
    Camera_ctor(&self->base, active);
    self->base.base.vptr = PSXCAMERA_VTABLE;
    self->scaleX = 1.0f;
    self->scaleY = 1.0f;
    return self;
}

/* 0x00152360 (416 B) the camera for a width x height screen: the screen
   in the middle of the GS square, near 1, far 8388591 */
PSXCamera *PSXCamera_Init(PSXCamera *self, s32 width, s32 height, float aspectScale)
{
    float w, h, aspect, depth, halfY, y, halfX, x, far;
    float k;

    Camera_Init(&self->base, width, height, aspectScale);
    self->near = 1.0f;
    self->far = 8388591.0f;
    w = (float)width;
    h = (float)height;
    self->x0 = GS_CENTRE - 0.5f * w;
    self->x1 = GS_CENTRE + 0.5f * w;
    self->y0 = GS_CENTRE - 0.5f * h;
    self->y1 = GS_CENTRE + 0.5f * h;
    aspect = h / w;
    k = self->base.aspectScale * aspect;
    self->base.aspect = ((self->y1 - self->y0) / (self->x1 - self->x0)) / k;

    halfX = 0.5f * (self->x1 - self->x0);
    halfY = 0.5f * (self->y0 - self->y1);
    depth = self->near - self->far;
    far = self->far;
    x = halfX + self->x0;
    y = halfY + self->y1;
    Mat_Identity(self->base.screen);
    self->base.screen[0].x = halfX;
    self->base.screen[3].x = x;
    self->base.screen[1].y = halfY;
    self->base.screen[3].y = y;
    self->base.screen[2].z = depth;
    self->base.screen[3].z = far;
    Mat_Identity(self->projScreen);
    Mat_Identity(self->field_2e0);
    PSXCamera_CalcRatios(self);
    return self;
}

/* 0x00152500 (8 B) vtable slot 12: the base's (a tail call) */
int PSXCamera_Tick(PSXCamera *self, float dt)
{
    return Camera_Tick(&self->base, dt);
}

/* 0x00152510 (800 B) vtable slot 27: the frame buffer read back (both
   fields, 640 x 224 each, one after the other) and saved as the first
   image<n>.tga not on the disk */
void PSXCamera_Screenshot(PSXCamera *self)
{
    TextureTransfer *xfer;
    char name[0x104];
    s32 sbp;
    void *f;
    u8 *field0, *field1;
    s32 i;
    u8 *image, *row;

    RT_CALL(g_renderer, RT_SLOT_SYNC, int (*)(Renderer *, s32))(g_renderer, 1);
    RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    static s32 s_shot = 0;                      /* 0x004866f0, guarded */
    sbp = PSXVideoCard_GetDisplayFbp(g_videoCard) << 5;
    field0 = (u8 *)Mem_AllocAligned(0x10, 0x8c000, kFile, 176);
    field1 = (u8 *)Mem_AllocAligned(0x10, 0x8c000, kFile, 177);
    row = image = (u8 *)Mem_AllocTemp(0x118000, kFile, 180);
    xfer = g_textureCache->readXfer;
    TextureTransfer_ReadVramSync(xfer, field0, sbp, self->base.width, 640, 224, 0, 0, 0, 4);
    FlushCache(0);
    RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    TextureTransfer_ReadVramSync(g_textureCache->readXfer, field1,
                                 sbp + g_videoCard->fbp1 * 16, self->base.width, 640, 224, 0, 0, 0, 4);
    FlushCache(0);
    RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    for (i = 0; i < 224; i++) {
        memcpy(row, field0 + ((i * 640) / 4) * 16, 0xa00);
        row += 0xa00;
    }
    for (i = 0; i < 224; i++) {
        memcpy(row, field1 + ((i * 640) / 4) * 16, 0xa00);
        row += 0xa00;
    }
    snprintf(name, 0x104, "image%05d.tga", s_shot);
    while ((f = fopen(name, "r")) != NULL) {
        fclose(f);
        s_shot++;
        snprintf(name, 0x104, "image%05d.tga", s_shot);
    }
    Tga_Save(image, 640, 448, 0, name, 32);
    Mem_Free(image, kFile, 230);
    Mem_Free(field0, kFile, 232);
    Mem_Free(field1, kFile, 233);
}

/* 0x00152840 (544 B) vtable slot 28: the base's matrices, then the
   screen's scale (scaleX, scaleY), the angle and the ratios, and the
   products: projScreen = viewProj x screen, viewScaled (proj with its x
   and y columns times ratioX and ratioY), field_2e0 = view x viewScaled */
void PSXCamera_Update(PSXCamera *self)
{
    Camera_Update(&self->base);
    self->base.screen[0].x = 0.5f * (self->x1 - self->x0);
    self->base.screen[1].y = 0.5f * (self->y0 - self->y1);
    self->base.screen[0].x = self->base.screen[0].x * self->scaleX;
    self->base.screen[1].y = self->base.screen[1].y * self->scaleY;
    PSXCamera_CalcAngle(self);
    PSXCamera_CalcRatios(self);
    Mat_Mul(self->projScreen, self->base.viewProj, self->base.screen);
    Mat_Copy(self->viewScaled, self->base.proj);
    self->viewScaled[0].x = self->viewScaled[0].x * self->ratioX;
    self->viewScaled[1].x = self->viewScaled[1].x * self->ratioX;
    self->viewScaled[2].x = self->viewScaled[2].x * self->ratioX;
    self->viewScaled[3].x = self->viewScaled[3].x * self->ratioX;
    self->viewScaled[0].y = self->viewScaled[0].y * self->ratioY;
    self->viewScaled[1].y = self->viewScaled[1].y * self->ratioY;
    self->viewScaled[2].y = self->viewScaled[2].y * self->ratioY;
    self->viewScaled[3].y = self->viewScaled[3].y * self->ratioY;
    VU0_MATMUL_S(self->field_2e0, self->base.view, self->viewScaled);
}

/* 0x00152a60 (448 B) vtable slot 29: the base's (near and far into the
   perspective), then the products as slot 28 (the screen, angle and
   ratios kept) */
void PSXCamera_SetDepth(PSXCamera *self, float nearZ, float farZ)
{
    Camera_SetDepth(&self->base, nearZ, farZ);
    Mat_Mul(self->projScreen, self->base.viewProj, self->base.screen);
    Mat_Copy(self->viewScaled, self->base.proj);
    self->viewScaled[0].x = self->viewScaled[0].x * self->ratioX;
    self->viewScaled[1].x = self->viewScaled[1].x * self->ratioX;
    self->viewScaled[2].x = self->viewScaled[2].x * self->ratioX;
    self->viewScaled[3].x = self->viewScaled[3].x * self->ratioX;
    self->viewScaled[0].y = self->viewScaled[0].y * self->ratioY;
    self->viewScaled[1].y = self->viewScaled[1].y * self->ratioY;
    self->viewScaled[2].y = self->viewScaled[2].y * self->ratioY;
    self->viewScaled[3].y = self->viewScaled[3].y * self->ratioY;
    VU0_MATMUL_S(self->field_2e0, self->base.view, self->viewScaled);
}

/* 0x00152c20 (100 B) the angle of field_1e8 against 2048, in whole
   degrees, doubled */
void PSXCamera_CalcAngle(PSXCamera *self)
{
    self->angle = (float)((s32)(57.29578f * FastAtan2(GS_CENTRE, self->base.focal)) << 1);
}

/* 0x00152c90 (188 B) the ratios: the screen's half extent over the
   room left to the square's nearer edge */
void PSXCamera_CalcRatios(PSXCamera *self)
{
    float right, bottom, roomX, roomY;

    right = self->base.screen[3].x + FABSF(self->base.screen[0].x);
    bottom = self->base.screen[3].y + FABSF(self->base.screen[1].y);
    roomX = GS_MAX - right;
    roomY = GS_MAX - bottom;
    self->ratioX = FABSF(self->base.screen[0].x) / FMIN(right, roomX);
    self->ratioY = FABSF(self->base.screen[1].y) / FMIN(bottom, roomY);
}

/* 0x00152d50 (96 B) vtable slot 0 */
PSXCamera *PSXCamera_dtor(PSXCamera *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXCAMERA_VTABLE;
        Camera_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041f3a8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041f3c0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041f3d8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041f3e8 */
static const void *Camera_typeinfo_bases[] = {               /* 0x0041f400 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Camera_typeinfo[2] = { "Camera", Camera_typeinfo_bases };              /* 0x0041f420 */
static const void *PSXCamera_typeinfo_bases[] = {            /* 0x0041f430 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)Camera_typeinfo, 0, 0, 0,
};
static const void *PSXCamera_typeinfo[2] = { "PSXCamera", PSXCamera_typeinfo_bases };           /* 0x0041f458 */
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
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *PSXCamera_vtable[] = {                  /* 0x00452a40 */
    (void *)PSXCamera_typeinfo, 0, (void *)PSXCamera_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)Camera_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)Camera_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXCamera_Tick, (void *)GameObject_Slot13,
    (void *)Camera_PrepareGeom, (void *)Camera_RenderPre3D, (void *)Camera_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)Camera_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)Camera_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)PSXCamera_Screenshot, (void *)PSXCamera_Update, (void *)PSXCamera_SetDepth, (void *)Camera_LookAt,
};

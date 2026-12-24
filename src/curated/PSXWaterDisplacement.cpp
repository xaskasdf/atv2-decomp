/* PSXWaterDisplacement.cpp - curated reconstruction of TU
 * "PSXWaterDisplacement.cpp" (0x18e910-0x19305f, asserts at 0x420d90):
 * PSXWaterDisplacement (vtable 0x4537a0 : WaterDisplacement, 0x360 B; see
 * curated/water.h). The WaterDisplacement TU ends before it;
 * SpringCollisionDetectionModel.cpp follows at 0x193060.
 *
 * The displacement of the water is drawn by VU1 into the Z buffer's VRAM
 * as a height map: viewport packets aim the camera at it, the wakes and
 * displacement objects are drawn there, strips of the frame are copied
 * locally. Most packets are built once by Load (VIF codes, GIF tags as
 * sceGifTag bitfields) and patched each frame.
 *
 * Part 1: everything but Load (0x18eeb0), Render3D (0x190aa0) and
 * DrawWakes (0x192370). Part 2: DrawWakes. Part 3: Load. Part 4: Render3D.
 * The TU's static initializer (0x0044d6c0, with the others past the code)
 * sets the vectors and colours below.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/water.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_video_card.h"
#include "curated/soultree.h"                   /* SoultreeNode */
#include "curated/texture_cache.h"              /* PSXTextureMapManager, g_textureCache */
#include "curated/camera.h"
#include "curated/v4.h"                         /* V4: the vector class */

extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count);   /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);       /* 0x0034d060 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* 0x00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* 0x00187330 */
extern int   PSXVideoCard_ClearView(PSXVideoCard *self, float z, s32 *rect, u32 rgb,
                                    s32 what);                                  /* 0x0015ee60 */
extern void  PSXSurfaceShaderList_RenderAll(PSXSurfaceShaderList *self);        /* 0x001bac30 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p);
struct RenderableObject;
extern s32   RenderableObject_ReplaceMaterial(RenderableObject *self, s32 oldId,
                                              s32 newId);                       /* 0x001b3d20 */

extern s32   g_waterSimEnabled;                 /* 0x00404f30: 1 */
extern float g_waterTime;                       /* 0x00497b08 */
extern PSXWater *g_water;                       /* 0x00497ad0 (Water.cpp) */
extern float g_wakeMinSpeed;                    /* 0x00404f48 */
extern float g_wakeSizeScale;                   /* 0x00497af8 (Water.cpp) */
extern float g_wakeSizeBase;                    /* 0x00497b00 (Water.cpp) */
extern s32   g_scissorTrim;                     /* 0x00404ed0: lines off the scissor's bottom */

/* the viewport presets (0x18 B each), set by Load */
typedef struct WaterViewport {
    s32         x, y;               /* +0x00 */
    u32         w, h;               /* +0x08 */
    s32         field_10;           /* +0x10 */
    s32         field_14;           /* +0x14 */
} WaterViewport;

/* the water's level (PSXWater's Init and this Load) and vertex data (PSXWater) */
float g_waterLevel;                             /* 0x00497794 */
u8   *g_waterVerts;                             /* 0x00497878 */

/* the vector header's per-TU block (the static initializer 0x0044d6c0; only the y axis is used here) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497740 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x00497750 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x00497760 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x00497770 (not used) */
/* nothing sets it (a debugger would): 2 * layer + 1 shows the layer's
   displacement on screen, 2 * layer + 2 its Z buffer */
static s32   s_showLayer;                       /* 0x00497780 */
/* the water plane (its point's y is g_waterLevel's word) and two constants, constructed in place
   (direct initialisation: the static initializer's word stores) */
static V4    s_planePoint(0.0f, 0.0f, 0.0f, 1.0f);    /* 0x00497790 */
static V4    s_planeNormal(0.0f, 1.0f, 0.0f, 1.0f);   /* 0x004977a0 */
static V4    s_ones(1.0f, 1.0f, 1.0f, 1.0f);          /* 0x004977b0 (not used) */
static V4    s_zero(0.0f, 0.0f, 0.0f, 0.0f);          /* 0x004977c0 */
static WaterViewport s_viewports[4];            /* 0x004977d0 */
static V4    s_vectors[4];                      /* 0x00497820 (V4's constructor, __construct_array) */
static GifTag s_quadTag;                        /* 0x00497860 */
static void *s_heightPixels;                    /* 0x00497870 the layer's height map texels
                                                   (Render3D), read back into */
/* RGBA (0x80 full), each colour an object constructed in place: black, red, green, blue, grey,
   grey, cyan, grey */
struct WaterRgba {
    u32 c[4];
    WaterRgba(u32 r, u32 g, u32 b, u32 a) { c[0] = r; c[1] = g; c[2] = b; c[3] = a; }
};
static WaterRgba s_color0(0, 0, 0, 0x40);             /* 0x00497890 */
static WaterRgba s_color1(0x80, 0, 0, 0x40);          /* 0x004978a0 */
static WaterRgba s_color2(0, 0x80, 0, 0x40);          /* 0x004978b0 */
static WaterRgba s_color3(0, 0, 0x80, 0x40);          /* 0x004978c0 */
static WaterRgba s_color4(0x80, 0x80, 0x80, 0x40);    /* 0x004978d0 */
static WaterRgba s_color5(0x80, 0x80, 0x80, 0x40);    /* 0x004978e0 */
static WaterRgba s_color6(0, 0x80, 0x80, 0x40);       /* 0x004978f0 */
static WaterRgba s_color7(0x80, 0x80, 0x80, 0x40);    /* 0x00497900 */
/* the colours and viewport presets of the signature waves' modes
   (PSXSignatureWave_Draw) */
const u32 *g_waveColors[4] = { s_color1.c, s_color2.c, s_color3.c, s_color2.c };  /* 0x00404f00 */
s32   g_waveViewports[4] = { 0, 0, 0, 1 };      /* 0x00404ee0 */
static Camera *s_camera;                        /* 0x00497910 Render3D's */
static void *s_packets;                         /* 0x00497918 a PacketBuffer */

static const char kFile[] = "PSXWaterDisplacement.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_renderInfinitePlane = 1;                      /* 0x00404ec0 */
s32 g_waterObjectsEnabled = 1;                      /* 0x00404ec8 */
s32 g_scissorTrim = 2;                              /* 0x00404ed0 */

void  PSXWaterDisplacement_SetViewport(PSXWaterDisplacement *self, const WaterViewport *vp,
                                       u8 *pkt);
WaterWake *PSXWaterDisplacement_WakeCtor(WaterWake *self);
u8   *PSXWaterDisplacement_BuildClearPacket(u8 *pkt);

#define UCAB(p)                 ((u8 *)((u32)(p) | 0x30000000))    /* uncached accelerated */
#define CAM_SLOT_UPDATE         0x78
#define CAM_UPDATE(cam)         VIRTUAL_CALL_AT(8, CAM_SLOT_UPDATE, void (*)(Camera *))(cam)
#define VP_X(cam)               ((cam)->vpX)
#define VP_Y(cam)               ((cam)->vpY)
#define VP_W(cam)               CAM_U32(cam, 0x1f8)
#define VP_H(cam)               CAM_U32(cam, 0x1fc)
#define TEX_RELEASE(t)          VIRTUAL_CALL_AT(8, 0x10, void (*)(void *))(t)

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a REF tag to qwc qwords at addr sent into the frame's chain */
static inline void PSXWaterDisplacement_Ref(void *addr, u16 qwc)
{
    DmaTag tag;

    tag.qwc = qwc;
    tag.pad2 = 0;
    tag.id = DMA_ID_REF;
    tag.addr = addr;
    tag.vif[0] = 0;
    tag.vif[1] = 0;
    Dma_AddRef(g_renderer, &tag, 1);
}

/* 0x0018e910 (848 B) */
PSXWaterDisplacement *PSXWaterDisplacement_ctor(PSXWaterDisplacement *volatile self)
{
    void *mem;

    WaterDisplacement_ctor(&self->base);
    self->base.base.vptr = PSXWaterDisplacement_vtable;
    DmaRenderItem_ctor(&self->item100);
    DmaRenderItem_ctor(&self->item130);
    __construct_array(self->items160, (void *)DmaRenderItem_ctor, (void *)DmaRenderItem_dtor,
                      sizeof(DmaRenderItem), 2);
    if (s_packets == NULL) {
        mem = Mem_New(0x20, kFile, 186);
        if (mem != NULL)
            mem = (__typeof__(mem))PacketBuffer_ctor(mem, 0x40, 1);
        s_packets = (__typeof__(s_packets))mem;
    }
    *(VU0Qword *)&s_quadTag = 0;
    s_quadTag.EOP = 1;
    s_quadTag.PRE = 1;
    s_quadTag.FLG = 0;                                      /* PACKED */
    s_quadTag.NREG = 3;
    s_quadTag.REGS0 = 2;                                    /* ST */
    s_quadTag.REGS1 = 1;                                    /* RGBAQ */
    s_quadTag.REGS2 = 4;                                    /* XYZF2 */
    s_quadTag.NLOOP = 4;
    s_quadTag.PRIM = 0x5c;                                  /* TRISTRIP, IIP, TME, ABE */
    self->base.prepared = NULL;
    self->quads = NULL;
    self->base.field_60 = NULL;
    self->screenPacket = NULL;
    self->clearPacket = NULL;
    self->base.blend = 1.0f;
    self->base.blend2 = 0.0f;
    self->wakeCount = 0;
    self->wakes = (WaterWake *)__construct_new_array(
        Mem_Alloc(WATER_MAX_WAKES * sizeof(WaterWake) + 0x10, kFile, 210),
        (void *)PSXWaterDisplacement_WakeCtor, NULL, sizeof(WaterWake), WATER_MAX_WAKES);
    self->wakeItems = (DmaRenderItem *)__construct_new_array(
        Mem_Alloc(WATER_MAX_WAKES * sizeof(DmaRenderItem) + 0x10, kFile, 211),
        (void *)DmaRenderItem_ctor, (void *)DmaRenderItem_dtor, sizeof(DmaRenderItem),
        WATER_MAX_WAKES);
    self->count = 0;
    s_vectors[0] = s_zero;
    self->copyPackets[0] = NULL;
    s_vectors[1] = s_zero;
    self->copyPackets[1] = NULL;
    s_vectors[2] = s_zero;
    self->copyPackets[2] = NULL;
    s_vectors[3] = s_zero;
    self->copyPackets[3] = NULL;
    self->layer = -1;
    self->lastSlot = 0;
    mem = Mem_New(sizeof(DmaRenderItem), kFile, 223);
    if (mem != NULL)
        mem = (__typeof__(mem))DmaRenderItem_ctor((DmaRenderItem *)mem);
    { PSXWaterDisplacement * s_ = self; s_->item330 = (__typeof__(s_->item330))mem; }
    return self;
}

/* 0x0018ec60 (32 B) */
WaterWake *PSXWaterDisplacement_WakeCtor(WaterWake *self)
{
    self->time = 0.0f;
    self->field_c = 0.0f;
    self->size = 0.0f;
    self->z = 0.0f;
    self->x = 0.0f;
    return self;
}

/* 0x0018ec80 (560 B) vtable slot 0 */
PSXWaterDisplacement *PSXWaterDisplacement_dtor(PSXWaterDisplacement *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = PSXWaterDisplacement_vtable;
        if (self->quads != NULL) {
            __destroy_new_array(self->quads, (void *)DmaRenderItem_dtor);
            self->quads = NULL;
        }
        if (self->clearPacket != NULL)
            Mem_Free(self->clearPacket, kFile, 239);
        if (self->base.prepared != NULL) {
            Mem_FreeUntagged(self->base.prepared);
            self->base.prepared = NULL;
        }
        if (self->base.field_34 != 0) {
            TEX_RELEASE((void *)self->base.field_34);
            self->base.field_34 = 0;
        }
        if (self->wakeTex != NULL) {
            TEX_RELEASE(self->wakeTex);
            self->wakeTex = NULL;
        }
        if (self->wakes != NULL)
            Mem_FreeUntagged((u8 *)self->wakes - 0x10);
        self->wakes = NULL;
        __destroy_new_array(self->wakeItems, (void *)DmaRenderItem_dtor);
        self->wakeItems = NULL;
        self->base.field_60 = NULL;
        Mem_Free(self->packets31c, kFile, 268);
        Mem_Free(self->viewportPackets, kFile, 269);
        Mem_Free(self->screenPacket, kFile, 270);
        Mem_Free(self->packets318, kFile, 271);
        for (i = 0; i < 4; i++) {
            if (self->copyPackets[i] != NULL) {
                Mem_Free(self->copyPackets[i], kFile, 276);
                self->copyPackets[i] = NULL;
            }
        }
        if (s_packets != NULL) {
            PacketBuffer_dtor(s_packets, 1);
            s_packets = NULL;
        }
        if (self->item330 != NULL)
            DmaRenderItem_dtor(self->item330, 1);
        __destroy_arr(self->items160, (void *)DmaRenderItem_dtor, sizeof(DmaRenderItem), 2);
        DmaRenderItem_dtor(&self->item130, -1);
        DmaRenderItem_dtor(&self->item100, -1);
        WaterDisplacement_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001901d0 (656 B) the screen packet's sprites placed over the water's
   strip of the screen and sent; then each strip's copy packet (frame
   buffer into the Z buffer's VRAM, both 384 wide) */
void PSXWaterDisplacement_SendCopies(PSXWaterDisplacement *self)
{
    u8     *pkt = UCAB(self->screenPacket);
    Camera *cam = g_renderer->camera;
    s32     y0 = (0x800 - (cam->vpH >> 1)) * 16;
    s32     y1 = y0;
    s32     x0;
    y1 += g_water->stripLen2 * 16;
    x0 = (0x800 - (cam->vpW >> 1) + g_water->field_260 * 2) * 16;
    u64     z = 0x0fffffffULL << 32;
    u64     top = (u64)(s64)y0 << 16, bottom = (u64)(s64)y1 << 16;
    u64     bitblt;
    s32     fbp, zbp;
    u32     i;
    u8     *p;

    *(u64 *)(pkt + 0x40) = (u64)(s64)x0 | top | z;
    *(u64 *)(pkt + 0x50) = (u64)(s64)(x0 + 0xd0) | bottom | z;
    *(u64 *)(pkt + 0x80) = (u64)(s64)(x0 + 0x30) | top | z;
    *(u64 *)(pkt + 0x90) = (u64)(s64)(x0 + 0x40) | bottom | z;
    *(u64 *)(pkt + 0xb0) = (u64)(s64)(x0 + 0x70) | top | z;
    *(u64 *)(pkt + 0xc0) = (u64)(s64)(x0 + 0x80) | bottom | z;
    *(u64 *)(pkt + 0xe0) = (u64)(s64)(x0 + 0x80) | top | z;
    *(u64 *)(pkt + 0xf0) = (u64)(s64)(x0 + 0x90) | bottom | z;
    *(u64 *)(pkt + 0x110) = (u64)(s64)(x0 + 0x90) | top | z;
    *(u64 *)(pkt + 0x120) = (u64)(s64)(x0 + 0xa0) | bottom | z;
    PSXWaterDisplacement_Ref(self->screenPacket, 0x14);
    fbp = PSXVideoCard_GetDrawFbp(g_videoCard);
    zbp = PSXVideoCard_GetZbp(g_videoCard);
    bitblt = (u64)(zbp << 5) << 32 |
             ((u64)(s64)g_videoCard->psm << 24 | ((u64)(fbp << 5) | 0x60000)) |
             0x3006000000000000ULL;                         /* SBW 6, DBW 6, PSMZ32 */
    for (i = 0, p = NULL; i < (u32)g_water->strips; i++) {
        p = self->copyPackets[self->layer] + i * 0x160;
        *(u64 *)(p + 0x20) = bitblt;
        PSXWaterDisplacement_Ref(p, 0x16);
    }
}

/* 0x00190460 (688 B) item rebuilt as the VU1 packet of the displacement
   quad (base.quad) projected by the camera's matrix: texture coordinates
   from the water layer's origin (cx, cz) and its scale, rgba for all
   four corners; added to the frame's chain */
void PSXWaterDisplacement_BuildQuad(PSXWaterDisplacement *self, DmaRenderItem *item,
                                    const void *rgba, float scale, float cx, float cz)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497920, guarded */
    Camera *cam = g_renderer->camera;
    Vec4    screen;
    s32     xyz[4];
    Vec4    uv;
    float   inv = 1.0f / scale;
    float   z, w, q, k, t;
    s32     i;

    (void)s_unused;
    DmaRenderItem_Init(item, 1, 0x80);
    DmaRenderItem_AddWord(item, 0x11000000);                /* FLUSH */
    DmaRenderItem_AddWord(item, 0x03000000);                /* BASE 0 */
    DmaRenderItem_AddWord(item, 0x02000000);                /* OFFSET 0 */
    DmaRenderItem_BeginBlock(item, 0x320, 0xc);
    DmaRenderItem_AddQword(item, &s_quadTag);
    Vec4_Default(&screen);
    VEC4_SET(&uv, 0.0f, 0.0f, 1.0f, 1.0f);
    for (i = 0; i < 4; i++) {
        VU0_Transform4(&screen, &self->base.quad[i], CAM_MAT(cam, 0x260));
        screen.z = FMAX(FMIN(screen.z, 16776960.0f), 0.0f);
        w = FMAX(screen.w, 1.0f);
        q = 1.0f / w;
        k = 16.0f * q;
        xyz[0] = (s32)(screen.x * k) - 0x10;
        xyz[1] = (s32)(screen.y * k);
        xyz[2] = (s32)(screen.z * k);
        xyz[3] = 0;
        screen.w = w;
        t = q * inv;
        uv.x = t * (self->base.quad[i].x - cx);
        uv.y = t * (self->base.quad[i].z - cz);
        uv.z = q;
        DmaRenderItem_AddSTQ(item, &uv);
        DmaRenderItem_AddRGBAQ(item, rgba);
        DmaRenderItem_AddAD(item, (const u64 *)xyz);
    }
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_AddWord(item, 0x14000000);                /* MSCAL 0 */
    DmaRenderItem_AddWord(item, 0x10000000);                /* FLUSHE */
    DmaRenderItem_Close(item);
    Dma_AddTag(g_renderer, item);
}

/* 0x00190710 (124 B) the viewport preset idx set (a new viewport packet),
   unless it is already */
void PSXWaterDisplacement_SelectViewport(PSXWaterDisplacement *self, s32 idx)
{
    if (idx == self->viewport)
        return;
    {
        static u32 s_unused = 0xffffffff;                   /* 0x00497928, guarded */

        (void)s_unused;
    }
    self->viewport = idx;
    PSXWaterDisplacement_SetViewport(self, &s_viewports[idx], self->viewportPackets + self->viewportCount++ * 0x50);
}

/* 0x00190790 (464 B) the camera's viewport set to vp (its projection
   rebuilt), and pkt's XYOFFSET and SCISSOR to match, sent */
void PSXWaterDisplacement_SetViewport(PSXWaterDisplacement *self, const WaterViewport *vp,
                                      u8 *pkt)
{
    Camera *cam = g_renderer->camera;
    float   sy, sx;
    s32     ox, oy;

    (void)self;
    sy = (float)vp->h / (CAM_F32(cam, 0x334) - CAM_F32(cam, 0x330));
    sx = (float)vp->w / (CAM_F32(cam, 0x32c) - CAM_F32(cam, 0x328));
    CAM_F32(cam, 0x338) = sx;
    CAM_F32(cam, 0x33c) = sy;
    VP_X(cam) = vp->x;
    VP_Y(cam) = vp->y;
    VP_W(cam) = vp->w;
    VP_H(cam) = vp->h;
    CAM_UPDATE(cam);
    ox = ((0x800 - (vp->w >> 1)) - vp->x) * 16;
    oy = ((0x800 - (vp->h >> 1)) - vp->y) * 16;
    *(u64 *)(pkt + 0x20) = (u64)ox | (u64)oy << 32;                     /* XYOFFSET */
    *(u64 *)(pkt + 0x30) = (u64)(s32)((vp->y + vp->h) - g_scissorTrim) << 48 |
                           ((u64)(s32)vp->y << 32 |
                            ((u64)(s32)vp->x | (u64)(s32)(vp->x + vp->w) << 16));  /* SCISSOR */
    PSXWaterDisplacement_Ref(pkt, 5);
}

/* 0x00190960 (208 B) the camera restored (saved by WaterDisplacement) and
   given the full 384 x 384 viewport, no scissor trim */
void PSXWaterDisplacement_RestoreCamera(PSXWaterDisplacement *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497930, guarded */
    Camera       *cam;
    WaterViewport vp;
    s32           saved, n;

    (void)s_unused;
    cam = g_renderer->camera;
    CAM_F32(cam, 0x1e0) = self->base.savedFov;
    CAM_F32(cam, 0x208) = self->base.savedAspect;
    *(Vec4 *)((u8 *)cam + 0x1a0) = self->base.savedCam1a0;
    CAM_F32(cam, 0x1e4) = self->base.savedCam1e4;
    CAM_F32(cam, 0x1ec) = self->base.savedCam1ec;
    saved = g_scissorTrim;
    vp.x = 0;
    vp.y = 0;
    vp.w = 0x180;
    vp.h = 0x180;
    g_scissorTrim = 0;
    n = self->viewportCount++;
    PSXWaterDisplacement_SetViewport(self, &vp, self->viewportPackets + n * 0x50);
    g_scissorTrim = saved;
}

/* 0x00190a30 (104 B) the objects of field_60 drawn (each one's first material
   swapped for arg: +0x188 is its materialIds), then the shader lists */
void PSXWaterDisplacement_DrawObjects(PSXWaterDisplacement *self, s32 arg)
{
    u8 **p;

    for (p = self->base.field_60; *p != NULL;) {
        RenderableObject_ReplaceMaterial((RenderableObject *)*p, **(s32 **)(*p + 0x188), arg);
        VIRTUAL_CALL_AT(0x168, 0xc4, void (*)(u8 *))(*p++);
    }
    PSXSurfaceShaderList_RenderAll(g_surfaceShaderList);
}

/* 0x00191f40 (180 B) the viewport's strip the water uses cleared to rgb */
void PSXWaterDisplacement_ClearStrip(PSXWaterDisplacement *self, u32 rgb)
{
    Camera *cam;
    s32     rect[4], h;

    (void)self;
    static u32 s_unused = 0xffffffff;                       /* 0x00497980, guarded */

    (void)s_unused;
    cam = g_renderer->camera;
    rect[0] = VP_X(cam);
    rect[2] = VP_X(cam) + g_water->field_260 * 3 + 0x8e;
    rect[1] = VP_Y(cam);
    h = g_water->stripLen2;
    h = (h > 0x7e) ? h : 0x7e;
    rect[3] = VP_Y(cam) + h;
    PSXVideoCard_ClearView(g_videoCard, 0.0f, rect, rgb, 1);
}

/* 0x00192000 (136 B) the viewport cleared to rgb */
void PSXWaterDisplacement_ClearViewport(PSXWaterDisplacement *self, u32 rgb)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497988, guarded */
    Camera *cam;
    s32     rect[4];

    (void)self;
    (void)s_unused;
    cam = g_renderer->camera;
    rect[0] = VP_X(cam);
    rect[2] = VP_X(cam) + VP_W(cam);
    rect[1] = VP_Y(cam);
    rect[3] = VP_Y(cam) + VP_H(cam);
    PSXVideoCard_ClearView(g_videoCard, 0.0f, rect, rgb, 1);
}

/* 0x00192090 (736 B) vtable slot 29: the displacement at x, z: each enabled
   mode 0 signature wave covering it adds (or subtracts) its two frames'
   heights, blended by the animation time; *physicsType the last one's
   that has one */
float PSXWaterDisplacement_Sample(PSXWaterDisplacement *self, s32 *physicsType, float x, float z)
{
    SignatureWave *a;
    float      h0 = 0.0f, h1 = 0.0f, dx, dz, res, fu, fv;
    u8        *p0, *p1;
    s32        i, in, u, v, idx;

    if (physicsType != NULL)
        *physicsType = 0;
    for (i = 0; (a = (SignatureWave *)self->base.items[i]) != NULL; i++) {
        if (a->mode != 0)
            continue;
        if (!a->unbounded) {
            dx = x - a->originX;
            dz = z - a->originZ;
            in = dx >= 0.0f && dx <= a->sizeX && dz >= 0.0f && dz <= a->sizeZ;
        } else {
            in = 1;
        }
        {
            u32 rr = a->res;

            p0 = a->pixels0;
            p1 = a->pixels1;
            if (!in)
                continue;
            res = (float)rr;
        }
        fu = a->scaleX * (res * (x - a->originX));
        fv = a->scaleZ * (res * (z - a->originZ));
        u = (s32)((u32)(s32)fu % a->res);
        if (u < 0)
            u += a->res;
        v = (s32)((u32)(s32)fv % a->res);
        if (v < 0)
            v += a->res;
        idx = v * a->rowStride + a->colStride * u;
        if (a->additive) {
            h0 += a->amplitude * (float)p0[idx];
            h1 += a->amplitude * (float)p1[idx];
        } else {
            h0 -= a->amplitude * (float)p0[idx];
            h1 -= a->amplitude * (float)p1[idx];
        }
        if (physicsType != NULL && a->physicsType != 0)
            *physicsType = a->physicsType;
    }
    return h0 * self->base.blend2 + h1 * self->base.blend;
}

/* 0x00192cd0 (192 B) vtable slot 28: a wake at pos, sized by speed (the
   squared velocity times scale) when it is fast enough; at most
   WATER_MAX_WAKES a frame */
void PSXWaterDisplacement_AddWake(PSXWaterDisplacement *self, const Vec4 *pos, const Vec4 *vel,
                                  float scale)
{
    WaterWake *w;
    float      v;
    u32        n;

    if (g_waterSimEnabled) {
        n = self->wakeCount;
        if (!(n < WATER_MAX_WAKES))
            return;
        v = scale * (vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);
        if (v < g_wakeMinSpeed)
            return;
        self->wakeCount = n + 1;
        w = &self->wakes[n];
        w->x = pos->x;
        w->z = pos->z;
        w->size = g_wakeSizeBase + g_wakeSizeScale * v;
        w->time = g_waterTime;
    }
}

/* 0x00192d90 (8 B) vtable slot 23 */
int PSXWaterDisplacement_KeyDown(PSXWaterDisplacement *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base.base, a, b);
}

/* 0x00192da0 (368 B) the packet setting TEX1_1 and TEX1_2 through VU1 (made
   when pkt is NULL, with its REF tag) */
u8 *PSXWaterDisplacement_BuildClearPacket(u8 *pkt)
{
    DmaTag *tag;
    GifTag *gif;

    if (pkt == NULL) {
        pkt = (u8 *)Mem_AllocAligned(0x40, 0x60, kFile, 1869);
        memset(pkt, 0, 0x60);
        tag = (DmaTag *)pkt;
        tag->qwc = 5;
        tag->pad2 = 0;
        tag->id = DMA_ID_REF;
        tag->addr = pkt + 0x10;
        tag->vif[0] = 0;
        tag->vif[1] = 0;
    }
    *(u32 *)(pkt + 0x10) = 0x11000000;                      /* FLUSH */
    *(u32 *)(pkt + 0x14) = 0x03000000;                      /* BASE 0 */
    *(u32 *)(pkt + 0x18) = 0x02000000;                      /* OFFSET 0 */
    *(u32 *)(pkt + 0x1c) = 0x6c038320;                      /* UNPACK V4-32, 3 qwords to 0x320 */
    gif = (GifTag *)(pkt + 0x20);
    *(VU0Qword *)(gif) = 0;
    gif->FLG = 0;
    gif->EOP = 1;
    gif->NREG = 1;
    gif->NLOOP = 2;
    gif->REGS0 = 0xe;                                       /* A+D */
    *(u64 *)(pkt + 0x30) = 0xffffffb500000120ULL;
    *(u64 *)(pkt + 0x38) = SCE_GS_TEX1_1;
    *(u64 *)(pkt + 0x40) = 0xffffffb500000120ULL;
    *(u64 *)(pkt + 0x48) = SCE_GS_TEX1_2;
    *(u32 *)(pkt + 0x50) = 0x14000000;                      /* MSCAL 0 */
    *(u32 *)(pkt + 0x54) = 0x10000000;                      /* FLUSHE */
    *(u32 *)(pkt + 0x58) = 0x03000000;
    *(u32 *)(pkt + 0x5c) = 0x02000000;
    return pkt;
}

/* the texture matrix rows of a shader pass's callback data */
typedef struct PassTexData {
    u8          pad0[4];
    u32         shader;             /* +0x04 */
    u8          pad8[0x10];
    float      *row0;               /* +0x18 */
    float      *field_1c;           /* +0x1c */
    float      *row1;               /* +0x20 */
    float      *offset;             /* +0x24 */
} PassTexData;

/* 0x00192f10 (160 B) the pass callback of the layer's first shader: its
   texture mapped over the water layer (128 texels a cell); 1 when the
   pass is another shader's */
int PSXWaterDisplacement_LayerPass(PSXWaterDisplacement *self, u8 *ctx)
{
    float       *r0;
    float       *r1;
    float       *off;
    WaterLayer  *l;
    PassTexData *d = *(PassTexData **)(ctx + 0x14);
    float        s;

    if (d->shader == self->shaderA[self->layer]) {
        l = &g_water->water.layers[self->layer];
        s = 1.0f / (128.0f * l->scale);
        r0 = d->row0;
        r1 = d->row1;
        off = d->offset;

        d->field_1c[1] = 0.0f;
        off[0] = -l->pos.x * s;
        off[1] = -l->pos.z * s;
        r0[0] = s;
        r1[1] = s;
        return 0;
    }
    return 1;
}

/* the pass's texture data, read through the context at each use */
#define PASS_TEX(ctx)   (*(PassTexData **)((ctx) + 0x14))

/* 0x00192fb0 (176 B) the pass callback of the layer's second shader: its
   texture centred (128 texels) on the layer's object. (The default vector's
   volatile asm stops the optimizer's propagation and common subexpressions
   here, so the function is compiled as written: every local is a real
   register variable numbered by its declaration, the constants live in the
   float locals, and the texture data read four times is merged by the back
   end into one temporary. The twin LayerPass has no asm and is optimized) */
int PSXWaterDisplacement_ObjectPass(PSXWaterDisplacement *self, u8 *ctx)
{
    float       *r0;
    float       *x;
    float       *r1;
    float       *off;
    Vec4         p;
    float        s, half;
    s32          layer = self->layer;

    if (PASS_TEX(ctx)->shader == self->shaderB[layer]) {
        VU0_SET_DEFAULT(&p);
        SoultreeObject_GetPositionIn((SoultreeNode *)self->base.field_3c[layer], NULL, &p);
        s = 0.0078125f;
        half = 64.5f;
        r0 = PASS_TEX(ctx)->row0;
        x = PASS_TEX(ctx)->field_1c;
        r1 = PASS_TEX(ctx)->row1;
        off = PASS_TEX(ctx)->offset;

        x[1] = 0.0f;
        off[0] = (-p.x + half) * s;
        off[1] = (-p.z + half) * s;
        r0[0] = s;
        r1[1] = s;
        return 0;
    }
    return 1;
}

/* --------------------------------------------------------------- part 2 */

extern void  PSXTextureMapManager_AddDraw(PSXTextureMapManager *self, PSXTexMap *tex);  /* 0x00177c40 */
extern DmaTag *PSXTextureMapManager_FlushLists(PSXTextureMapManager *self);    /* 0x001781e0 */
extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *self);                           /* FUN_00159e80 */

/* the layers' material indices (WaterDisplacement::field_30) */
typedef struct WaterMaterials {
    u8  pad0[0x68];
    s32 layerMat[2];                                        /* +0x68 */
    s32 objectMat[2];                                       /* +0x70 */
} WaterMaterials;

/* a texture's packet (0xa0 B) */
typedef struct WaterTexPacket {
    u8  pad0[0x20];
    u64 tex0;                                               /* +0x20 */
    u8  pad28[0x58];
    u64 alphaReg;                                           /* +0x80 */
    u8  pad88[0x18];
} WaterTexPacket;

/* tex drawn, its TEX0 written at p (inlined) */
static inline void PSXWaterDisplacement_PutTex0(u64 *p, PSXTexMap *tex)
{
    TexLevel *lv;
    u8  psm;
    s16 cbp;
    u8  cpsm, cld;
    u8  csm, csa;

    PSXTextureMapManager_AddDraw(g_textureCache, tex);
    PSXTextureMapManager_FlushLists(g_textureCache);
    lv = PSXTexMap_GetLevel(tex);
    csm = 0;
    csa = 0;
    switch (tex->format) {
    case TEXFMT_8888:
    case TEXFMT_4444:
        psm = 0;                                            /* PSMCT32 */
        cbp = 0;
        cpsm = cld = 0;
        break;
    case TEXFMT_1555:
    case TEXFMT_555:
    case TEXFMT_565:
        psm = 2;                                            /* PSMCT16 */
        cbp = 0;
        cpsm = cld = 0;
        break;
    case TEXFMT_8BIT:
        psm = 0x13;                                         /* PSMT8 */
        cbp = (s16)tex->cbp;
        cpsm = 0;
        cld = 1;
        break;
    case TEXFMT_4BIT:
        psm = 0x14;                                         /* PSMT4 */
        cbp = (s16)tex->cbp;
        cpsm = 0;
        cld = 1;
        break;
    }
    *p = (u64)(s64)tex->tbp | (u64)(s64)lv->tbw << 14 | (u64)(u8)psm << 20 |
         (u64)(s64)lv->tw << 26 | (u64)(s64)lv->th << 30 | 4ULL << 32 |  /* TCC */
         (u64)(s64)(s16)cbp << 37 | (u64)(u8)cpsm << 51 | (u64)(u8)csm << 55 |
         (u64)(u8)csa << 56 | (u64)(u8)cld << 61;
}

/* tx drawn with the next texture packet */
#define WATER_DRAW_TEXTURE(self, tx)                                                        \
    {                                                                                       \
        DmaTag tag;                                                                         \
        void  *addr;                                                                        \
                                                                                            \
        tex = (tx);                                                                         \
        PSXWaterDisplacement_PutTex0((u64 *)((self)->packets31c + (self)->texPacketsUsed * 0xa0 + 0x20), tex);\
        addr = (self)->packets31c + (self)->texPacketsUsed * 0xa0;                          \
        tag.qwc = 10;                                                                       \
        tag.pad2 = 0;                                                                       \
        tag.id = DMA_ID_REF;                                                                \
        tag.addr = addr;                                                                    \
        tag.vif[0] = 0;                                                                     \
        tag.vif[1] = 0;                                                                     \
        Dma_AddRef(g_renderer, &tag, 1);                                                    \
        (self)->texPacketsUsed++;                                                           \
    }

/* v set to (x, y, z, 1) through a temporary (inlined) */
static inline void Water_SetVec(Vec4 *v, float x, float y, float z)
{
    Vec4 t_;

    VEC4_SET(&t_, x, y, z, 1.0f);
    *v = t_;
}

/* item started as a VU1 sprite packet (inlined twice) */
static inline void PSXWaterDisplacement_BeginSprite(PSXWaterDisplacement *self, DmaRenderItem *item)
{
    DmaRenderItem_Init(item, 1, 0x80);
    DmaRenderItem_AddWord(item, 0x11000000);
    DmaRenderItem_AddWord(item, 0x03000000);
    DmaRenderItem_AddWord(item, 0x02000000);
    DmaRenderItem_BeginBlock(item, 0x320, 0xc);
    DmaRenderItem_AddQword(item, &self->stripTag);
}

/* 0x00192370 (2400 B) the wake viewport (preset 2): the layer's height map
   drawn back shifted by how far its object moved since the last frame (the
   waves stay put while the map follows the object), then each wake within
   64 of the object drawn as a sprite of the wake texture; the wakes are
   dropped after the last layer */
void PSXWaterDisplacement_DrawWakes(PSXWaterDisplacement *self)
{
    u32 i;
    float          stq0[4], stq1[4];
    s32            xyz[4];
    Vec4           pos, delta;
    WaterWake     *w;
    DmaRenderItem *item;
    PSXTexMap     *tex;
    float          dx, dz, half, lim, size;
    s32            layer, d;
    u32            off;
    float halfX;

    static u32 s_unused = 0xffffffff;                       /* 0x00497990, guarded */

    (void)s_unused;
    PSXWaterDisplacement_SelectViewport(self, 2);
    stq0[0] = 0.0f;
    stq0[1] = 0.0f;
    stq0[2] = 0.5f;
    stq0[3] = 1.0f;
    stq1[0] = 0.5f;
    stq1[1] = 0.5f;
    stq1[2] = 0.5f;
    stq1[3] = 1.0f;
    xyz[0] = 0;
    xyz[1] = 0;
    xyz[2] = 0x7fc7180;
    xyz[3] = 0x20;
    item = &self->items160[0];
    *(u64 *)(self->packets31c + 0x1c0) = 0x4000000068ULL;
    *(u64 *)(self->packets31c + 0x120) = 0x4000000068ULL;
    layer = self->layer;
    Vec4_Default(&pos);
    SoultreeObject_GetPositionIn((SoultreeNode *)self->base.field_3c[layer], NULL, &pos);
    Water_SetVec(&delta, s_vectors[layer].x - pos.x, s_vectors[layer].y - pos.y, s_vectors[layer].z - pos.z);
    (Vec4 &)s_vectors[layer] = pos;

    /* the height map, shifted */
    WaterLayer *wl = &g_water->water.layers[self->layer];
    WATER_DRAW_TEXTURE(self, wl->tex2);
    PSXWaterDisplacement_BeginSprite(self, item);              /* inlined */
    off = 0x7c0;
    xyz[0] = (u32)(16.0f * ((float)off + delta.x));
    xyz[1] = (u32)(16.0f * ((float)off + delta.z));
    DmaRenderItem_AddSTQ(item, stq0);
    DmaRenderItem_AddRGBAQ(item, s_color5.c);
    DmaRenderItem_AddRGBAQ(item, xyz);
    off = 0x7f0;
    xyz[0] += off;
    xyz[1] += off;
    DmaRenderItem_AddSTQ(item, stq1);
    DmaRenderItem_AddRGBAQ(item, s_color5.c);
    DmaRenderItem_AddRGBAQ(item, xyz);
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_AddWord(item, 0x14000000);                /* MSCAL 0 */
    DmaRenderItem_Close(item);
    Dma_AddTag(g_renderer, item);

    /* the wakes */
    WATER_DRAW_TEXTURE(self, self->wakeTex);   /* inlined */
    for (i = 0; i < self->wakeCount; i++) {
        w = &self->wakes[i];
        dx = w->x - pos.x;
        lim = 64.0f;
        dz = w->z - pos.z;
        if (!(dx <= lim) || dx < -lim || !(dz <= lim) || dz < -lim)
            continue;
        item = &self->wakeItems[i + 1];
        PSXWaterDisplacement_BeginSprite(self, item);          /* inlined */
        size = w->size;
        d = (s32)(16.0f * size);
        half = 8.0f * size;
        halfX = half;
        xyz[0] = (s32)(16.0f * (2048.0f + dx) - halfX);
        xyz[1] = (s32)(16.0f * (2048.0f + dz) - half);
        DmaRenderItem_AddSTQ(item, stq0);
        DmaRenderItem_AddRGBAQ(item, s_color5.c);
        DmaRenderItem_AddRGBAQ(item, xyz);
        xyz[0] += d;
        xyz[1] += d;
        DmaRenderItem_AddSTQ(item, stq1);
        DmaRenderItem_AddRGBAQ(item, s_color5.c);
        DmaRenderItem_AddRGBAQ(item, xyz);
        DmaRenderItem_EndBlock(item);
        DmaRenderItem_AddWord(item, 0x14000000);
        DmaRenderItem_Close(item);
        Dma_AddTag(g_renderer, item);
    }
    if (self->layer == (s32)self->count - 1)
        self->wakeCount = 0;
}

/* --------------------------------------------------------------- part 3 */

extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern s32   g_texSwizzle8;                     /* 0x00404868 */

static u32 s_white[4];                          /* 0x00497880 */

WaterDisplacement *WaterDisplacement_Init(WaterDisplacement *self, s32 a, s32 unused, s32 b);

#define MATERIAL_SHADER(id)     (*(u8 **)(*(u8 **)((u8 *)g_materialTable + 0x1c) + (id) * 0x10 + 4))

/* the VIF codes heading a VU1 packet: FLUSH, BASE 0, OFFSET 0, UNPACK
   (inlined) */
static inline void PSXWaterDisplacement_VifHead(u8 *p, u32 unpack)
{
    ((u32 *)p)[0] = 0x11000000;
    ((u32 *)p)[1] = 0x03000000;
    ((u32 *)p)[2] = 0x02000000;
    ((u32 *)p)[3] = unpack;
}

/* MSCAL 0, FLUSHE and two NOPs closing one (inlined) */
static inline void PSXWaterDisplacement_VifTail(u8 *p)
{
    ((u32 *)p)[0] = 0x14000000;
    ((u32 *)p)[1] = 0x10000000;
    ((u32 *)p)[3] = 0;
    ((u32 *)p)[2] = 0;
}

/* an A+D GIF tag of n registers (the chained REGSn = .. = 0xe) */
static inline void PSXWaterDisplacement_AdTag(GifTag *t, s32 eop, s32 pre, s32 n)
{
    memset(t, 0, sizeof(*t));
    t->EOP = eop;
    t->PRE = pre;
    t->FLG = 0;
    t->NREG = n;
    t->REGS0 = 0xe;
    if (n > 1) t->REGS1 = 0xe;
    if (n > 2) t->REGS2 = 0xe;
    if (n > 3) t->REGS3 = 0xe;
    if (n > 4) t->REGS4 = 0xe;
    if (n > 5) t->REGS5 = 0xe;
    if (n > 6) t->REGS6 = 0xe;
    if (n > 7) t->REGS7 = 0xe;
    if (n > 8) t->REGS8 = 0xe;
    if (n > 9) t->REGS9 = 0xe;
    if (n > 10) t->REGS10 = 0xe;
    if (n > 11) t->REGS11 = 0xe;
    t->NLOOP = 1;
}

static inline void PSXWaterDisplacement_SetAD(u8 *p, u64 value, u64 reg)
{
    ((u64 *)p)[1] = reg;
    ((u64 *)p)[0] = value;
}

/* 0x0018eeb0 (4896 B) vtable slot 30: set up for water (count layers):
   the displacement objects and their shaders' pass callbacks, the
   texture at texPath (when the water wants one) and the wake texture, the
   three viewport presets, and the VU1 packets (texture, viewport, sprite,
   screen and per-layer copy packets) */
PSXWaterDisplacement *PSXWaterDisplacement_Load(PSXWaterDisplacement *self, PSXWater *water,
                                                const char *texPath, s32 arg3, s32 arg4,
                                                u32 count)
{
    u8  *shader, *p;
    s32  n, s2, zbp, x;
    u32  layer, j;
    u32 ly;
    s32  saved;
    __typeof__(p) pkt;

    (void)arg4;
    WaterDisplacement_Init(&self->base, (s32)water, (s32)texPath, arg3);
    g_waterLevel = water->water.level;
    self->count = count;
    self->base.prepared = (GameObject **)Mem_Alloc((water->water.waveCount + 1) * 4, kFile, 311);
    n = water->water.waveCount;
    self->quads = (DmaRenderItem *)__construct_new_array(
        Mem_Alloc(n * 4 * sizeof(DmaRenderItem) + 0x10, kFile, 315), (void *)DmaRenderItem_ctor,
        (void *)DmaRenderItem_dtor, sizeof(DmaRenderItem), n * 4);
    self->base.items = *(GameObject ***)((u8 *)water + 0xe4);
    self->base.field_60 = *(u8 ***)((u8 *)water + 0x64);
    if (self->base.field_60 != NULL) {
        for (layer = 0; layer < self->count; layer++) {
            shader = MATERIAL_SHADER(((WaterMaterials *)self->base.field_30)->layerMat[layer]);
            SurfaceMaterial_SetAnimCallback((PSXSurfaceMaterial *)shader,
                                            (ShaderAnimCallback)PSXWaterDisplacement_LayerPass,
                                            self);
            self->shaderA[layer] = *(u32 *)(shader + 0x5c);
            shader = MATERIAL_SHADER(((WaterMaterials *)self->base.field_30)->objectMat[layer]);
            SurfaceMaterial_SetAnimCallback((PSXSurfaceMaterial *)shader,
                                            (ShaderAnimCallback)PSXWaterDisplacement_ObjectPass,
                                            self);
            self->shaderB[layer] = *(u32 *)(shader + 0x5c);
        }
    }
    if (texPath != NULL && *texPath != '\0' && *(s32 *)((u8 *)water + 0x22c) != 0) {
        saved = g_texSwizzle8;
        g_texSwizzle8 = 0;
        self->base.field_34 = (s32)PSXTexMap_Load(texPath, TEXFMT_8888, 0);
        g_texSwizzle8 = saved;
    }
    snprintf(self->wakePath, sizeof(self->wakePath), "%swakeAdditive.tga", g_dataDir);
    self->wakeTex = (PSXTexMap *)PSXTexMap_Load(self->wakePath, TEXFMT_8888, 0);

    /* the viewport presets: the strips, the strips beside them, the wakes */
    s_viewports[0].x = 0;
    s_viewports[1].x = g_water->field_260;
    s_viewports[2].x = g_water->field_260 * 2 + 0x10;
    s_viewports[0].y = s_viewports[1].y = 0;
    s_viewports[2].y = 1;
    s_viewports[0].w = s_viewports[1].w = g_water->strips2 * 19 + 1;
    s_viewports[2].w = 0x7e;
    s_viewports[0].h = s_viewports[1].h = g_water->stripLen2;
    s_viewports[2].h = 0x7e;
    s2 = g_water->strips2 * 20 + 0x10;

    /* the texture packets: TEX0, TEXFLUSH, TEX1, TEXA, TEST, CLAMP, ALPHA */
    self->packets31c = (u8 *)Mem_AllocAligned(0x80, 0x280, kFile, 378);
    for (j = 0; j < 4; j++) {
        p = self->packets31c + j * 0xa0;
        PSXWaterDisplacement_VifHead(p, 0x6c08c320);        /* UNPACK V4-32, 8 to 0x320 */
        {
            GifTag *t = (GifTag *)((pkt = p) + 0x10);

            *(VU0Qword *)(t) = 0;
            t->FLG = 0;
            t->EOP = 1;
            t->NREG = 7;
            t->NLOOP = 1;
            t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = t->REGS4 = t->REGS5 = t->REGS6 = 0xe;
        }
        ((u64 *)p)[5] = SCE_GS_TEX0_1;
        ((u64 *)p)[7] = SCE_GS_TEXFLUSH;
        ((u64 *)p)[6] = 0;
        ((u64 *)p)[15] = 8;                                 /* CLAMP_1 */
        ((u64 *)p)[14] = 5;
        ((u64 *)p)[13] = SCE_GS_TEST_1;
        ((u64 *)p)[12] = 0x3000c;
        ((u64 *)p)[9] = SCE_GS_TEX1_1;
        ((u64 *)p)[8] = 0xffffffb500000060ULL;
        ((u64 *)p)[11] = 0x3b;                              /* TEXA */
        ((u64 *)p)[10] = 0x7f8000;
        ((u64 *)p)[17] = SCE_GS_ALPHA_1;
        ((u64 *)p)[16] = 0x80000000a8ULL;
        PSXWaterDisplacement_VifTail(p + 0x90);
    }

    /* the viewport packets: XYOFFSET, SCISSOR (SetViewport) */
    self->viewportPackets = (u8 *)Mem_AllocAligned(0x80, 0x640, kFile, 454);
    for (j = 0; j < 20; j++) {
        u8 *p = self->viewportPackets + j * 0x50;
        PSXWaterDisplacement_VifHead(p, 0x6c03c320);
        {
            GifTag *t = (GifTag *)(p + 0x10);

            *(VU0Qword *)(t) = 0;
            t->FLG = 0;
            t->EOP = 1;
            t->NREG = 2;
            t->NLOOP = 1;
            t->REGS0 = t->REGS1 = 0xe;
        }
        ((u64 *)p)[5] = SCE_GS_XYOFFSET_1;
        ((u64 *)p)[7] = SCE_GS_SCISSOR_1;
        PSXWaterDisplacement_VifTail(p + 0x40);
    }

    /* the sprite packets */
    self->packets318 = (u8 *)Mem_AllocAligned(0x80, 0x1e0, kFile, 491);
    for (j = 0; j < 2; j++) {
        u8     *p = self->packets318 + j * 0xf0;
        GifTag *t;

        PSXWaterDisplacement_VifHead(p, 0x6c0dc320);
        t = (GifTag *)(p + 0x10);
        *(VU0Qword *)(t) = 0;
        t->EOP = 1;
        t->PRE = 1;
        t->FLG = 0;
        t->NREG = 3;
        t->REGS0 = 2;                                       /* ST */
        t->REGS1 = 1;                                       /* RGBAQ */
        t->REGS2 = 4;                                       /* XYZF2 */
        t->NLOOP = 4;
        t->PRIM = 0x5c;
        PSXWaterDisplacement_VifTail(p + 0xe0);
    }

    /* the screen packet: a flat sprite, then four coloured ones (their
       corners set by SendCopies) */
    self->screenPacket = (u8 *)Mem_AllocAligned(0x80, 0x140, kFile, 528);
    u8 *sp = self->screenPacket;
    PSXWaterDisplacement_VifHead(sp, 0x6c12c320);
    {
        GifTag *t = (GifTag *)(self->screenPacket + 0x10);

        memset(t, 0, sizeof(*t));
        t->EOP = 0;
        t->PRE = 1;
        t->FLG = 0;
        t->NREG = 4;
        t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = 0xe;
        t->NLOOP = 1;
        t->PRIM = GS_PRIM_SPRITE;
    }
    PSXWaterDisplacement_SetAD(sp + 0x20, 0x30002, SCE_GS_TEST_1);
    PSXWaterDisplacement_SetAD(sp + 0x30, 0x3f80000000000000ULL, SCE_GS_RGBAQ);
    ((u64 *)sp)[11] = SCE_GS_XYZF2;
    ((u64 *)sp)[9] = SCE_GS_XYZF2;
    {
        GifTag *t = (GifTag *)(self->screenPacket + 0x60);

        memset(t, 0, sizeof(*t));
        t->EOP = 1;
        t->PRE = 1;
        t->FLG = 0;
        t->NREG = 12;
        t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = t->REGS4 = t->REGS5 = t->REGS6 = t->REGS7 = t->REGS8 = t->REGS9 = t->REGS10 = t->REGS11 = 0xe;
        t->NLOOP = 1;
        t->PRIM = GS_PRIM_SPRITE;
    }
    PSXWaterDisplacement_SetAD(sp + 0x70, 0x3f8000006e28c04eULL, SCE_GS_RGBAQ);
    PSXWaterDisplacement_SetAD(sp + 0xa0, 0x3f8000006c05c076ULL, SCE_GS_RGBAQ);
    PSXWaterDisplacement_SetAD(sp + 0xd0, 0x3f80000017000000ULL, SCE_GS_RGBAQ);
    PSXWaterDisplacement_SetAD(sp + 0x100, 0x3f80000010000000ULL, SCE_GS_RGBAQ);
    ((u64 *)sp)[0x25] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x23] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x1f] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x1d] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x19] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x17] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x13] = SCE_GS_XYZF2;
    ((u64 *)sp)[0x11] = SCE_GS_XYZF2;
    PSXWaterDisplacement_VifTail(sp + 0x130);

    /* each layer's copy packets: per strip, the frame strip copied (local to
       local) beside itself, three pieces across, and back */
    zbp = PSXVideoCard_GetZbp(g_videoCard) + 0x48;
    x = g_water->field_260 * 2;
    for (ly = 0; ly < self->count; ly++) {
        u8 *p;
        s32 sx, off, ofs, dy;                               /* the strip's column, row and packet */
        u64 value;

        self->copyPackets[ly] = (u8 *)Mem_AllocAligned(0x80, g_water->strips2 * 0x160, kFile,
                                                          629);
        for (u32 j = 0, ofs = 0, sx = 0, off = 0; j < (u32)g_water->strips; ofs += 0x160, j++, sx += 0x13, off += 0x48) {
            p = self->copyPackets[ly] + ofs;
            PSXWaterDisplacement_VifHead(p, 0x6c14c320);
            {
                GifTag *t = (GifTag *)(p + 0x10);

                memset(t, 0, sizeof(*t));
                t->EOP = 0;
                t->PRE = 0;
                t->FLG = 0;
                t->NREG = 6;
                t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = t->REGS4 = t->REGS5 = 0xe;
                t->NLOOP = 1;
            }
            {
                GifTag *t = (GifTag *)(p + 0x80);

                memset(t, 0, sizeof(*t));
                t->EOP = 0;
                t->PRE = 0;
                t->FLG = 0;
                t->NREG = 7;
                t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = t->REGS4 = t->REGS5 = t->REGS6 = 0xe;
                t->NLOOP = 1;
            }
            {
                GifTag *t = (GifTag *)(p + 0x100);

                memset(t, 0, sizeof(*t));
                t->EOP = 1;
                t->PRE = 0;
                t->FLG = 0;
                t->NREG = 4;
                t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = 0xe;
                t->NLOOP = 1;
            }
            ((u64 *)p)[0x23] = SCE_GS_BITBLTBUF;
            ((u64 *)p)[5] = SCE_GS_BITBLTBUF;
            ((u64 *)p)[0x22] = (u64)(zbp * 0x20) << 32 | ((u64)(zbp * 0x20) | 0x30060000) | 0x3006000000000000ULL;
            ((u64 *)p)[0x25] = SCE_GS_TRXREG;
            ((u64 *)p)[0x13] = SCE_GS_TRXREG;
            ((u64 *)p)[7] = SCE_GS_TRXREG;
            ((u64 *)p)[0x27] = SCE_GS_TRXPOS;
            ((u64 *)p)[0x1d] = SCE_GS_TRXPOS;
            ((u64 *)p)[0x19] = SCE_GS_TRXPOS;
            ((u64 *)p)[0x15] = SCE_GS_TRXPOS;
            ((u64 *)p)[0xd] = SCE_GS_TRXPOS;
            ((u64 *)p)[9] = SCE_GS_TRXPOS;
            ((u64 *)p)[0x29] = SCE_GS_TRXDIR;
            ((u64 *)p)[0x1f] = SCE_GS_TRXDIR;
            ((u64 *)p)[0x1b] = SCE_GS_TRXDIR;
            ((u64 *)p)[0x17] = SCE_GS_TRXDIR;
            ((u64 *)p)[0xf] = SCE_GS_TRXDIR;
            ((u64 *)p)[0xb] = SCE_GS_TRXDIR;
            ((u64 *)p)[0x28] = 2;                           /* local to local */
            ((u64 *)p)[0x1e] = 2;
            ((u64 *)p)[0x1a] = 2;
            ((u64 *)p)[0x16] = 2;
            ((u64 *)p)[0xe] = 2;
            ((u64 *)p)[0xa] = 2;
            dy = s2 + off;
            ((u64 *)p)[8] = (u64)(u32)(dy + 4) << 32 | (u32)sx;
            value = (u32)(sx + g_water->field_260);
            ((u64 *)p)[0xc] = value | (u64)(u32)(dy + 0x18) << 32;
            ((u64 *)p)[0x14] = (u64)(u32)dy << 32 | (u32)x;
            ((u64 *)p)[0x18] = (u64)(u32)(dy + 0x2c) << 32 | (u32)(x + 4);
            ((u64 *)p)[0x1c] = (u64)(u32)(dy + 0x44) << 32 | (u32)(x + 8);
            ((u64 *)p)[0x26] = (u64)(u32)(dy + 0x30) << 32 | (u32)sx;
            value = (u64)(s64)g_water->stripLen2 << 32 | 0x14;
            ((u64 *)p)[0x24] = value;
            ((u64 *)p)[6] = value;
            ((u64 *)p)[0x12] = (u64)(s64)g_water->stripLen2 << 32 | 4;
            PSXWaterDisplacement_VifTail(p + 0x150);
        }
    }

    /* the strip tag of the sprites */
    memset(&self->stripTag, 0, sizeof(GifTag));
    self->stripTag.EOP = 1;
    self->stripTag.PRE = 1;
    self->stripTag.FLG = 0;
    self->stripTag.NREG = 3;
    self->stripTag.REGS0 = 2;
    self->stripTag.REGS1 = 1;
    self->stripTag.REGS2 = 4;
    self->stripTag.NLOOP = 2;
    self->stripTag.PRIM = 0x5e;                             /* SPRITE, IIP, TME, ABE */
    s_white[3] = 0xfffff;
    s_white[2] = 0xfffff;
    s_white[1] = 0xfffff;
    s_white[0] = 0xfffff;
    self->clearPacket = PSXWaterDisplacement_BuildClearPacket(self->clearPacket);
    return self;
}

/* --------------------------------------------------------------- part 4 */

extern void  Camera_SetViewport(Camera *cam, const s32 *vp, s32 *saved);       /* FUN_0011b5d0: x, y,
                                                                                   w, h, +0x200, +0x204 */
extern int   PSXVideoCard_SetDrawTarget(PSXVideoCard *self, s32 fbp, s32 width,
                                        s32 height);                            /* 0x00161470 */
extern int   PSXVideoCard_ResetDrawTarget(PSXVideoCard *self);                  /* 0x00161570 */
extern void  PSXVideoCard_DrawVramImage(PSXVideoCard *self, s32 tbp, s32 width, s32 height,
                                        s32 u, s32 v, s32 psm);                 /* 0x00160f30 */
extern void  PSXSignatureWave_Draw(PSXSignatureWave *self, PSXWaterDisplacement *disp); /* 0x00197f10 */
extern float PolyCos(float x);                                                  /* 0x001ab0e0 */
extern float PolySin(float x);                                                  /* 0x001ab180 */
extern float FastTan(float x);                                                  /* FUN_001ab210: from
                                                                                   a sin, cos table */
extern float FastAtan(float x);                                                 /* FUN_001ab870, a
                                                                                   thunk of 0x00368e50 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

extern s32   g_renderInfinitePlane;             /* 0x00404ec0: 1, "RenderInfinitePlane" */
extern s32   g_waterObjectsEnabled;             /* 0x00404ec8: 1 */
extern s32   g_waterRenderEnabled;              /* 0x00404f28: 1 */
extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */
extern float g_waterAdditionalFov;              /* 0x00404eb8 (WaterDisplacement.cpp) */
extern float g_wakeScale;                       /* 0x00497ad8 "WakeScale" x 16 (Water.cpp) */

s32 WaterDisplacement_ClipFrustum(WaterDisplacement *self, const Vec4 *point, const Vec4 *normal);

#define RENDERER_SYNC(arg)  (VIRTUAL_CALL(g_renderer, vtbl50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, (arg)))
#define RENDERER_WAIT_DMA()  (VIRTUAL_CALL(g_renderer, vtbl50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer))
#define RENDERER_SET_VIEWPORT(rect)  (VIRTUAL_CALL(g_renderer, vtbl50, RT_SLOT_SET_VIEWPORT, int (*)(Renderer *, s32 *))(g_renderer, (rect)))
#define CAM_DIR(cam)            ((const Vec4 *)((u8 *)(cam) + 0x190))
#define CAM_UP(cam)             (*(Vec4 *)((u8 *)(cam) + 0x1a0))
#define CAM_FOV(cam)            CAM_F32(cam, 0x1e0)     /* degrees */
#define CAM_ROLL(cam)           CAM_F32(cam, 0x1e4)     /* radians */
#define CAM_ASPECT(cam)         CAM_F32(cam, 0x208)
#define CAM_INV_ASPECT(cam)     CAM_F32(cam, 0x1ec)

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS2(r, a, b);
#else
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* v at length 1, its w kept; the VU's 1 / 0 is the largest float, so a
   zero v stays zero (VU0 RSQRT) (inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = !(d <= 0.0f) ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

static inline float Vec4_Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* the sine of the angle whose cosine is c (inlined) */
static inline float Water_SinOf(float c)
{
    return SQRTF(1.0f - c * c);
}

/* tx drawn with the next texture packet, blended by alpha (ALPHA_1). The packet count is left to the
   caller: the original steps it after the first use only */
#define WATER_USE_TEXTURE(self, tx, alpha)                                                  \
    {                                                                                       \
        DmaTag tag;                                                                         \
        void  *addr;                                                                        \
                                                                                            \
        tex = (tx);                                                                         \
        PSXWaterDisplacement_PutTex0(                                                       \
            (u64 *)((self)->packets31c + (self)->texPacketsUsed * 0xa0 + 0x20), tex);       \
        (*(WaterTexPacket **)&(self)->packets31c)[(self)->texPacketsUsed].alphaReg = (alpha);\
        addr = (self)->packets31c + (self)->texPacketsUsed * 0xa0;                          \
        tag.qwc = 10;                                                                       \
        tag.pad2 = 0;                                                                       \
        tag.id = DMA_ID_REF;                                                                \
        tag.addr = addr;                                                                    \
        tag.vif[0] = 0;                                                                     \
        tag.vif[1] = 0;                                                                     \
        Dma_AddRef(g_renderer, &tag, 1);                                                    \
    }

/* 0x00190aa0 (5276 B) vtable slot 16: the displacement drawn into the Z
   buffer's VRAM (a 384 x 384 draw target) and read back into the water's
   vertices. The layer steps with the frame slot; the water's strips are
   sized for the viewport, the camera saved and turned level (no roll; the
   field of view and aspect widened over the view it had). The wakes are
   drawn (the height map read back into the layer's texture); where the
   frustum meets the water, the layer's normal map and height map as
   quads and the displacement animations; the displacement objects into
   both viewports. Then the camera is restored, the strips copied and
   read back, the frame's buffers and viewport restored and its Z cleared */
int PSXWaterDisplacement_Render3D(PSXWaterDisplacement *self)
{
    Camera       *cam;
    s32           x0, x, dy, crossed, show, tbp, i;
    PSXTexMap    *tex;
    WaterLayer   *layer;
    GameObject   *anim;
    WaterViewport vp;
    s32 n;
    u32           strips, stride, rgb, j;
    s32           stripW;
    float         d, a, s, cr, sr, w, h, t, ca, aspect, k, sx, sy;
    u8           *p;

    s_camera = g_renderer->camera;
    cam = s_camera;
    if (GAMECFG_S32(CFG_FRAME_SLOT) <= self->lastSlot)
        self->layer = 0;
    else
        self->layer++;
    self->lastSlot = GAMECFG_S32(CFG_FRAME_SLOT);
    if (!g_waterRenderEnabled || !g_water->water.visible)
        return GameObject_Render3D(&self->base.base);
    if (g_terrainSync) {
        RENDERER_SYNC(1);
        RENDERER_WAIT_DMA();
    }
    static u32 s_unused1 = 0xffffffff;                      /* 0x00497938, guarded */
    static u32 s_unused0 = 0xffffffff;                      /* 0x00497940, guarded */

    (void)s_unused0;
    (void)s_unused1;

    /* the strips for the viewport */
    sx = (float)VP_W(cam) / 640.0f;
    sy = (float)VP_H(cam) / 448.0f;
    FTOI_STORE_S(g_water->strips, 0.5f + g_water->water.scale * ((float)g_water->strips2 * sx));
    FTOI_STORE_S(g_water->vertsPerStrip, 0.5f + g_water->water.scale * ((float)g_water->stripLen * sy));
    g_water->strips = (g_water->strips > 1) ? g_water->strips : 1;
    g_water->vertsPerStrip = (g_water->vertsPerStrip > 8) ? g_water->vertsPerStrip : 8;
    g_water->stripQwc = g_water->vertsPerStrip * 18;
    g_water->field_260 = g_water->strips * 20;
    g_water->stripLen2 = g_water->vertsPerStrip;

    /* the camera saved, drawing into the draw target */
    self->viewport = -1;
    self->viewportCount = 0;
    self->base.savedFov = CAM_FOV(cam);
    self->base.savedAspect = CAM_ASPECT(cam);
    self->base.savedCam1e4 = CAM_ROLL(cam);
    self->base.savedCam1ec = CAM_INV_ASPECT(cam);
    self->base.savedCam1a0 = CAM_UP(cam);
    self->savedViewport[0] = VP_X(cam);
    self->savedViewport[1] = VP_Y(cam);
    self->savedViewport[2] = VP_W(cam);
    self->savedViewport[3] = VP_H(cam);
    RENDERER_SYNC(1);
    RENDERER_WAIT_DMA();
    PSXVideoCard_SetDrawTarget(g_videoCard, PSXVideoCard_GetZbp(g_videoCard), 0x180, 0x180);
    vp.w = 0x180;                                           /* field_10, field_14 left unset */
    vp.h = 0x180;
    vp.x = 0;
    vp.y = 0;
    Camera_SetViewport(cam, (const s32 *)&vp, NULL);
    RENDERER_SET_VIEWPORT((s32 *)&vp);
    CAM_UPDATE(cam);

    /* the viewport presets: the strips, the strips beside them, the wakes */
    s_viewports[0].x = 0;
    s_viewports[1].x = g_water->field_260;
    s_viewports[2].x = g_water->field_260 * 2 + 0x10;
    s_viewports[0].y = s_viewports[1].y = 0;
    s_viewports[2].y = 1;
    s_viewports[0].w = s_viewports[1].w = g_water->strips * 19 + 1;
    s_viewports[2].w = 0x7e;
    s_viewports[0].h = s_viewports[1].h = g_water->stripLen2;
    s_viewports[2].h = 0x7e;
    x0 = g_water->strips * 20 + 0x10;

    /* the camera turned level: side square to the view and the Y axis, up
       square to both (looking straight up or down, up is the camera's and
       side square to it); no roll, the field of view and aspect widened
       over the view as it was, rolled and tilted (5% more on the aspect,
       g_waterAdditionalFov degrees on the field of view) */
    if (FABSF(CAM_DIR(cam)->y) > 0.99f) {
        self->base.up = CAM_UP(cam);
        (V4 &)self->base.side = V4_Normalized(V4_Cross2((V4 &)self->base.up, *(const V4 *)CAM_DIR(cam)));
    } else {
        (V4 &)self->base.side = V4_Normalized(V4_Cross2(s_axisY, *(const V4 *)CAM_DIR(cam)));
        (V4 &)self->base.up = V4_Normalized(V4_Cross2(*(const V4 *)CAM_DIR(cam), (V4 &)self->base.side));
    }
    a = FABSF(FMIN(1.0f, FMAX(-1.0f, VU0_DOT3(&self->base.up, &self->base.savedCam1a0))));
    s = Water_SinOf(a);
    cr = FABSF(PolyCos(self->base.savedCam1e4));
    sr = FABSF(PolySin(self->base.savedCam1e4));
    w = cr * a - sr * s;
    h = sr * a + cr * s;
    ca = w + self->base.savedAspect * h;
    aspect = h + self->base.savedAspect * w;
    aspect *= 1.05f;
    t = FastTan(0.01745329f * (0.5f * self->base.savedFov));
    CAM_FOV(cam) = g_waterAdditionalFov + 114.59156f * FastAtan(t * ca);
    CAM_UP(cam) = self->base.up;
    CAM_ROLL(cam) = 0.0f;
    CAM_ASPECT(cam) = aspect;
    CAM_INV_ASPECT(cam) = 1.0f / aspect;
    CAM_UPDATE(cam);

    s_planePoint.y = g_water->water.level;                          /* the same word in the original */
    if (WaterDisplacement_ClipFrustum(&self->base, &s_planePoint, &s_planeNormal))
        crossed = 1;
    else
        crossed = 0;
    PSXWaterDisplacement_ClearStrip(self, 0);
    self->texPacketsUsed = 0;
    layer = &g_water->water.layers[self->layer];
    if (g_waterSimEnabled) {
        tex = layer->tex2;
        s_heightPixels = PSXTEXMAP_CALL(tex, PSXTEXMAP_SLOT_GET_PIXELS,
                                        void *(*)(PSXTexMap *, s32, s64 *, s32))(tex, 0, NULL, 0);
        PSXWaterDisplacement_DrawWakes(self);
    }

    /* the water seen: the strips' viewport cleared to the level faded by
       the wake scale, the normal map added over it; the height map into
       the strips beside; the displacement animations */
    if (crossed && g_renderInfinitePlane) {
        PSXWaterDisplacement_SelectViewport(self, 0);
        k = g_wakeScale / g_waveAmplitudeMax;
        rgb = (u32)(127.0f * (1.0f - k)) << 16;
        s_color7.c[0] = (u32)(127.0f * k);
        PSXWaterDisplacement_ClearViewport(self, rgb);
        WATER_USE_TEXTURE(self, layer->normals, 0x8000000068ULL);
        self->texPacketsUsed++;
        PSXWaterDisplacement_BuildQuad(self, &self->item100, s_color7.c, 128.0f * layer->scale,
                                       layer->pos.x, layer->pos.z);
        if (g_waterSimEnabled) {
            PSXWaterDisplacement_SelectViewport(self, 1);
            WATER_USE_TEXTURE(self, layer->tex2, 0x2000000068ULL);
            PSXWaterDisplacement_BuildQuad(self, &self->item130, s_color2.c, 128.0f,
                                           s_vectors[self->layer].x - 64.0f,
                                           s_vectors[self->layer].z - 64.0f);
        }
        for (n = 0; (anim = self->base.prepared[n]) != NULL; n++)
            PSXSignatureWave_Draw((PSXSignatureWave *)anim, self);
    }

    /* the displacement objects, with the layer's materials */
    if (g_waterObjectsEnabled && self->base.field_60 != NULL) {
        PSXWaterDisplacement_SelectViewport(self, 1);
        PSXWaterDisplacement_DrawObjects(self,
                                         ((s32 *)((u8 *)self->base.field_30 + 0x70))[self->layer]);
        PSXWaterDisplacement_SelectViewport(self, 0);
        PSXWaterDisplacement_DrawObjects(self,
                                         ((s32 *)((u8 *)self->base.field_30 + 0x68))[self->layer]);
    }
    PSXWaterDisplacement_RestoreCamera(self);

    /* the layer's copy packets placed for this frame's strips (as Load) */
    u8 *base = self->copyPackets[self->layer];
    x = g_water->field_260 * 2;
    for (s32 i = 0; i < g_water->strips; i++) {
        u8 *p = base + i * 0x160;
        s32 sx = i * 19;
        s32 dy = x0 + i * 0x48;
        s32 off = i * 0x48;

        ((u64 *)p)[8] = (u32)sx | (u64)(u32)(dy + 4) << 32;
        ((u64 *)p)[0xc] = (u32)(sx + g_water->field_260) | (u64)(u32)((x0 + off) + 0x18) << 32;
        ((u64 *)p)[0x14] = (u32)x | (u64)(u32)dy << 32;
        ((u64 *)p)[0x18] = (u32)(x + 4) | (u64)(u32)(dy + 0x2c) << 32;
        ((u64 *)p)[0x1c] = (u32)(x + 8) | (u64)(u32)(dy + 0x44) << 32;
        ((u64 *)p)[0x26] = (u32)sx | (u64)(u32)(dy + 0x30) << 32;
    }
    PSXWaterDisplacement_SendCopies(self);
    static u32 s_unused2 = 0xffffffff;                      /* 0x00497948, guarded */
    (void)s_unused2;
    if (g_terrainSync) {
        static u32 s_unused3 = 0xffffffff;                  /* 0x00497950, guarded */

        (void)s_unused3;
        RENDERER_SYNC(1);
        RENDERER_WAIT_DMA();
    }

    /* the read backs (each rect copied from a zero static first, 0x00497960
       and 0x00497970): the wakes' viewport into the height map, each strip
       into the water's vertices (stride: qwords a strip) */
    s16 sbp = PSXVideoCard_GetDrawFbp(g_videoCard) << 5;
    s32 rx, ry, rx1, ry1;
    strips = g_water->strips;
    s32 rows = g_water->stripLen2;
    stride = (((u32)(rows * 9 * 32) >> 2) + 3) >> 2;
    stripW = 0x48;
    if (g_waterSimEnabled && !GAMECFG_S32(CFG_PAUSED)) {
        s32 cx;
        Camera *c = s_camera;

        cx = VP_X(c);
        rx = cx + s_viewports[2].x - 1;
        ry = VP_Y(c);
        rx1 = rx + 0x80;
        ry1 = ry + 0x80;
        VramRect rect = { rx, ry, rx1, ry1 };

        PSXTextureMapManager_QueueReadback(g_textureCache, 0x180, &rect, 0, sbp,
                                           s_heightPixels, NULL, NULL);
    }
    RENDERER_SYNC(1);
    RENDERER_WAIT_DMA();
    for (j = 0; j < strips; j++) {
        rx = VP_X(s_camera) + x0 + j * stripW;
        ry = VP_Y(s_camera);
        rx1 = rx + 0x48;
        ry1 = ry + (g_water->stripLen2 + 3) / 4 * 4;
        VramRect rect = { rx, ry, rx1, ry1 };

        PSXTextureMapManager_QueueReadback(g_textureCache, 0x180, &rect, 0x30,
                                           PSXVideoCard_GetZbp(g_videoCard) << 5,
                                           g_waterVerts + j * stride * 16, NULL, NULL);
    }
    if (g_terrainSync) {
        RENDERER_SYNC(1);
        RENDERER_WAIT_DMA();
    }

    /* the frame's buffers and viewport back (the layer shown when asked),
       its Z cleared */
    s32 clear[4];
    WaterViewport vp2;

    clear[0] = self->savedViewport[0];
    clear[1] = self->savedViewport[1];
    clear[2] = self->savedViewport[0] + self->savedViewport[2];
    clear[3] = self->savedViewport[1] + self->savedViewport[3];
    vp2.x = self->savedViewport[0];
    vp2.y = self->savedViewport[1];
    vp2.w = self->savedViewport[2];
    vp2.h = self->savedViewport[3];
    show = 0;
    RENDERER_SYNC(1);
    RENDERER_WAIT_DMA();
    if (s_showLayer != 0) {
        if (s_showLayer == self->layer * 2 + 1) {
            tbp = PSXVideoCard_GetDrawFbp(g_videoCard) << 5;
            show = 1;
        } else if (s_showLayer == self->layer * 2 + 2) {
            tbp = (PSXVideoCard_GetDrawFbp(g_videoCard) << 5) + 0x900;
            show = 1;
        }
    }
    PSXVideoCard_ResetDrawTarget(g_videoCard);
    if (show) {
        if (s_showLayer == self->layer * 2 + 1)
            PSXVideoCard_DrawVramImage(g_videoCard, tbp, 0x180, 0x180, 0, 0, 0);
        else if (s_showLayer == self->layer * 2 + 2)
            PSXVideoCard_DrawVramImage(g_videoCard, tbp, 0x180, 0x180, 0, 0, 0x30);
    }
    Camera_SetViewport(cam, (const s32 *)&vp2, NULL);
    RENDERER_SET_VIEWPORT((s32 *)&vp2);
    CAM_UPDATE(cam);
    PSXVideoCard_ClearView(g_videoCard, 0.0f, clear, g_renderer->fogColor, 2);
    if (show) {
        s32 whole[4];

        whole[2] = 0x180;
        whole[3] = 0x180;
        whole[1] = 0;
        whole[0] = 0;
        PSXVideoCard_ClearView(g_videoCard, 1.0f, whole, 0, 2);
    }
    Dma_AddRef(g_renderer, (DmaTag *)self->clearPacket, 1);
    return GameObject_Render3D(&self->base.base);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420df8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420e10 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420e20 */
static const void *WaterDisplacement_typeinfo_bases[] = {    /* 0x00420e50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *WaterDisplacement_typeinfo[2] = { "WaterDisplacement", WaterDisplacement_typeinfo_bases };   /* 0x00420e68 */
static const void *PSXWaterDisplacement_typeinfo_bases[] = { /* 0x00420e70 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)WaterDisplacement_typeinfo, 0, 0, 0,
};
static const void *PSXWaterDisplacement_typeinfo[2] = { "PSXWaterDisplacement", PSXWaterDisplacement_typeinfo_bases }; /* 0x00420e90 */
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
int WaterDisplacement_PrepareGeom(struct WaterDisplacement *);
int WaterDisplacement_Tick(struct WaterDisplacement *, float);
void *PSXWaterDisplacement_vtable[] = {       /* 0x004537a0 */
    (void *)PSXWaterDisplacement_typeinfo, 0, (void *)PSXWaterDisplacement_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)WaterDisplacement_Tick, (void *)GameObject_Slot13,
    (void *)WaterDisplacement_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)PSXWaterDisplacement_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)PSXWaterDisplacement_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)WaterDisplacement_Init,
    (void *)PSXWaterDisplacement_AddWake, (void *)PSXWaterDisplacement_Sample,
    (void *)PSXWaterDisplacement_Load,
};

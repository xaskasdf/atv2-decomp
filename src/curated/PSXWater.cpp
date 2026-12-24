/* PSXWater.cpp - curated reconstruction of TU "PSXWater.cpp"
 * (0x187a10-0x188e9f, asserts at 0x4209c0): PSXWater (vtable 0x4534c0 :
 * Water, 0x450 B; see curated/water.h). ZLibCompression.cpp ends before
 * it; TextOverlay.cpp follows at 0x188ea0.
 *
 * Each layer of waves is a grid of WaterCells (8 points each) simulated
 * on the EE with MMI: a point accelerates towards its four neighbours,
 * damped, and small motions settle to rest. The step writes the heights,
 * biased by 127, to a 128 x 128 map from which the layer's normal map is
 * rebuilt (height and the x and z slopes in each 32-bit texel); the VU1
 * microprogram draws the surface from the constants at +0x270 (sent by
 * constTag) and the vertex data (vertexTag).
 *
 * The two loops of Tick are inline MMI assembly in the binary (paddsh,
 * pmulth/pmaddh with pmfhl.sh, qfsrv with mtsah/mtsab); they are written
 * out here a lane at a time with the same saturations.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/water.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/v4.h"

extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern float PolySin(float x);                                                  /* FUN_001ab180 */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float fabsf(float x);                                                    /* abs.s */

extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */
extern s32   g_waterRenderEnabled;              /* 0x00404f28: 1 */
extern s32   g_waterSimEnabled;                 /* 0x00404f30: 1 */
extern float g_wakeTexCoordScale;               /* 0x00404f40: 0.1 (Water.cpp) */
extern float g_waterLevel;                      /* 0x00497794 (PSXWaterDisplacement) */
extern u8   *g_waterVerts;                      /* 0x00497878 (PSXWaterDisplacement) */
extern float g_waterTime;                       /* 0x00497b08 */
struct WaterColors {                            /* Water.cpp: built by its static initializer */
    s32 c[8];
};
extern WaterColors g_waterColors;                  /* 0x00497b20 "EnvColorRed", "EnvColorGreen", ..
                                                   (Water.cpp) */

/* the swell, read by Water.cpp from its parameters */
float g_waterSwellHeight;                       /* 0x00497620 "WaterBaseSwellHeight" */
float g_waterSwellPeriod;                       /* 0x00497628 "WaterBaseSwellPeriod" */
float g_waterBaseHeight;                        /* 0x00497630 Water.level as loaded */

/* set by the TU's static initializer (0x0044d510): the vector header's
   origin (its X, Y and Z axes follow at 0x004975f0-0x00497610, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004975e0 the zero step */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004975f0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x00497600 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x00497610 (not used) */
static s16  *s_heights;                         /* 0x00497638 128 x 128, h + 127 */
static V4    s_heightConst(0.0f, 32.0f, 32.0f, 0.5f);     /* 0x00497640 vertsPerStrip, base
                                                   opacity, opacity range (static
                                                   initializer) */
static u32   s_byteBias[4];                     /* 0x00497660 0x00800080: 0x80 in each even
                                                   byte */
static u8   *s_verts;                           /* 0x00497670 */

static const char kFile[] = "PSXWater.cpp";

#define RT_CALL(o, slot, T)     VIRTUAL_CALL((o), vtbl50, (slot), T)
#define UCAB(p)                 ((u32)(p) | 0x30000000)  /* the uncached accelerated
                                                            mirror */
#define WATER_PI                3.1415927f
#define WATER_2PI               6.2831855f

/* PSXTexMap vtable slots 16, 17 */
#define TEX_SLOT_GET_PIXELS     0x48            /* (this, 0, s64 *pitch) */
#define TEX_SLOT_PUT_PIXELS     0x4c            /* (this, 0) */

/* the frame buffer the camera's target draws into */
#define CAM_FRAME(cam)          (*(s32 *)(*(u8 **)((u8 *)(cam) + 0x38) + 0x48))
#define E0_F32(w, off)          (*(float *)((w)->field_e0 + (off)))
#define E0_RANGE_F32(w, off)    (*(float *)(*(u8 **)((w)->field_e0 + 0x38) + (off)))

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a halfword lane saturated (paddsh, pmfhl.sh) */
static inline s32 Sat16(s32 v)
{
    if (v > 0x7fff)
        return 0x7fff;
    if (v < -0x8000)
        return -0x8000;
    return v;
}

static inline s32 Clamp(s32 v, s32 lo, s32 hi)        /* pmaxh, pminh */
{
    if (v < lo)
        v = lo;
    if (v > hi)
        v = hi;
    return v;
}

/* 0x00187a10 (260 B) */
PSXWater *PSXWater_ctor(PSXWater *self, int active)
{
    s32 i;

    Water_ctor(&self->water, active);
    self->water.base.vptr = PSXWater_vtable;
    Vec4_Default(&self->cameraPos);
    VU0_SET_DEFAULT_ARRAY(&self->vuScale, &self->heightConst + 1);   /* a 2-vector array in the original */
    Vec4_Default(&self->field_340);
    Vec4_Default(&self->field_350);
    Vec4_Default(&self->field_360);
    {
        u32 *c_ = &self->colors[0];             /* two 4-word colours, constructed zero */

        do {
            c_[0] = c_[1] = c_[2] = c_[3] = 0;
            c_ += 4;
        } while (c_ < &self->colors[8]);
    }
    Vec4_Default(&self->fog);
    Vec4_Default(&self->scroll);
    self->vertsPerStrip = 0;
    self->strips = 0;
    self->stripQwc = 0;
    self->field_260 = 0;
    self->stripLen2 = 0;
    self->strips2 = 0;
    self->stripLen = 0;
    self->field_264 = 0;
    self->field_268 = 0;
    self->verts = NULL;
    s_heights = NULL;
    s_byteBias[3] = 0x800080;
    s_byteBias[2] = 0x800080;
    s_byteBias[1] = 0x800080;
    s_byteBias[0] = 0x800080;
    return self;
}

/* 0x00187b20 (156 B) vtable slot 0 */
PSXWater *PSXWater_dtor(PSXWater *self, short flag)
{
    if (self != NULL) {
        self->water.base.vptr = PSXWater_vtable;
        if (self->verts != NULL)
            Mem_Free(self->verts, kFile, 125);
        if (s_heights != NULL)
            Mem_Free(s_heights, kFile, 128);
        Water_dtor(&self->water, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00187bc0 (1704 B) vtable slot 27: the strips sized by scale, Water's
   Init, then the vertex buffer, the VU1 constants and GIF tags, and the
   height map (flat) */
PSXWater *PSXWater_Init(PSXWater *self, const char *path, void *arg2, s32 layers, s32 size,
                        s32 arg5, float arg6, float scale)
{
    s32 len, strips, i;
    s16 *p, *end;

    FTOI_STORE_F(len, (scale * 111.0f + 0.5f));
    FTOI_STORE_F(strips, (scale * 3.0f + 0.5f));
    self->vertsPerStrip = len * 3 + 1;
    self->strips = strips;
    self->stripQwc = self->vertsPerStrip * 18;
    self->field_260 = self->strips * 20;
    self->stripLen2 = self->vertsPerStrip;
    self->stripLen = self->vertsPerStrip;
    self->strips2 = self->strips;
    self->field_268 = self->field_260;
    self->field_264 = self->stripLen2;
    s_heightConst.x = (float)self->stripLen;
    Water_Init(&self->water, path, arg2, layers, size, arg5, arg6, scale);
    self->verts = (u8 *)Mem_AllocAligned(0x80, (self->stripLen + 1) * self->strips2 * 0x120,
                                         kFile, 174);
    s_heightConst.y = self->water.baseOpacity;
    s_heightConst.z = self->water.maxOpacity - self->water.baseOpacity;
    for (i = 0; i < 8; i++)
        self->colors[i] = g_waterColors.c[i];
    self->heightConst = s_heightConst;
    g_waterVerts = self->verts;
    s_verts = self->verts;

    memset(&self->stripTag, 0, sizeof(GifTag));
    self->stripTag.EOP = 0;
    self->stripTag.PRE = 1;
    self->stripTag.FLG = 0;                                 /* PACKED */
    self->stripTag.NREG = 3;
    self->stripTag.REGS0 = 2;                               /* ST */
    self->stripTag.REGS1 = 1;                               /* RGBAQ */
    self->stripTag.REGS2 = 4;                               /* XYZF2 */
    self->stripTag.NLOOP = 40;
    self->stripTag.PRIM = 4;                                /* TRISTRIP */
    memset(&self->lastStripTag, 0, sizeof(GifTag));
    self->lastStripTag.EOP = 1;
    self->lastStripTag.PRE = 1;
    self->lastStripTag.FLG = 0;
    self->lastStripTag.NREG = 3;
    self->lastStripTag.REGS0 = 2;
    self->lastStripTag.REGS1 = 1;
    self->lastStripTag.REGS2 = 4;
    self->lastStripTag.NLOOP = 40;
    self->lastStripTag.PRIM = 0x204;                        /* TRISTRIP, context 2 */
    memset(&self->endTag, 0, sizeof(GifTag));
    self->endTag.EOP = 1;
    self->endTag.PRE = 1;
    self->endTag.FLG = 0;
    self->endTag.NREG = 0;
    self->endTag.NLOOP = 0;
    self->waveScroll = 0.0f;
    self->wave[3] = 0.0f;
    self->wave[2] = 0.0f;
    self->wave[1] = 0.0f;
    self->wave[0] = 0.0f;
    g_waterLevel = self->water.level;
    memset(&self->adTag, 0, sizeof(GifTag));
    self->adTag.NLOOP = 1;
    self->adTag.EOP = 0;
    self->adTag.PRE = 1;
    self->adTag.FLG = 0;
    self->adTag.NREG = 4;
    self->adTag.REGS0 = 0xe;                                /* A+D */
    self->adTag.REGS1 = 0xe;
    self->adTag.REGS2 = 0xe;
    self->adTag.REGS3 = 0xe;
    self->vif[0] = 0x11000000;                              /* FLUSH */
    self->vif[1] = 0x03000000;                              /* BASE 0 */
    self->vif[2] = 0x02000000;                              /* OFFSET 0 */
    self->vif[3] = 0x6c13c03a;                              /* UNPACK V4-32, 0x13 qwords to
                                                               0x3a (FLG, USN) */
    self->vuScale.x = -2.0f / (float)self->stripLen;
    self->heightConst = s_heightConst;
    self->vuTags[0] = self->stripTag;
    self->vuTags[1] = self->lastStripTag;
    self->vuTags[2] = self->endTag;
    for (i = 0; i < 8; i++)
        self->colors[i] = g_waterColors.c[i];

    s_heights = (s16 *)Mem_AllocAligned(0x80, 0x8000, kFile, 266);
    for (p = s_heights, end = s_heights + 0x4000; p < end; p++)
        *p = 0x7f;
    return self;
}

/* 0x00188270 (280 B) vtable slot 28: a layer reset at pos, its points
   scale apart; both buffers still, the normal map flat */
#pragma optimization_level 4
void PSXWater_InitLayer(PSXWater *self, WaterLayer *layer, const Vec4 *pos, float scale)
{
    Vec4 p;
    VEC4_COPY_SQD(&p, pos);
    u32  *pixels;
    s32   i;

    layer->index = 0;
    layer->pos = p;
    layer->target = p;
    layer->scale = scale;
    layer->invScale = 1.0f / layer->scale;
    memset(layer->buf[0], 0, self->water.cells * self->water.size * sizeof(WaterCell));
    memset(layer->buf[1], 0, self->water.cells * self->water.size * sizeof(WaterCell));
    pixels = PSXTEXMAP_CALL(layer->normals, TEX_SLOT_GET_PIXELS,
                            u32 *(*)(PSXTexMap *, s32, s32, s32))(layer->normals, 0, 0, 0);
    if (pixels != NULL) {
        for (i = 0; i < 0x4000; i++)
            pixels[i] = 0xff7f7f7f;                         /* level, flat */
    }
    PSXTEXMAP_CALL(layer->normals, TEX_SLOT_PUT_PIXELS, int (*)(PSXTexMap *, s32))(layer->normals,
                                                                                   0);
}
#pragma optimization_level reset

/* a REF tag to qwc qwords at addr (inlined) */
static inline void Water_RefTag(DmaTag *t, void *addr, s32 qwc)
{
    t->qwc = qwc;
    t->pad2 = 0;
    t->id = DMA_ID_REF;
    t->addr = addr;
    t->vif[0] = 0;
    t->vif[1] = 0;
}

/* 0x00188390 (728 B) vtable slot 16: the VU1 constants from the camera and
   the surface queued with the shader */
int PSXWater_Render3D(PSXWater *self)
{
    Camera *cam;
    Vec4    scroll, fog;
    float   k, range, hi, lo, zofs;
    s32     frame;

    if (!g_waterRenderEnabled || !self->water.visible)
        return GameObject_Render3D(&self->water.base);
    if (g_terrainSync) {
        RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        RT_CALL(g_renderer, RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 0);
        RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    static u32 s_unused = 0xffffffff;                       /* 0x00497678, guarded */

    (void)s_unused;
    self->wave[1] = g_waveAmplitudeMax;
    self->waveStrips = self->strips;
    self->waveScroll = -0.031005859f * g_waveAmplitudeMax;
    cam = g_renderer->camera;
    frame = CAM_FRAME(cam);
    Vec4_Default(&scroll);
    scroll.x = (float)(s32)(E0_F32(&self->water, 0xa0) * g_wakeTexCoordScale);
    scroll.y = (float)(s32)(E0_F32(&self->water, 0xa8) * g_wakeTexCoordScale);
    scroll.w = g_wakeTexCoordScale;
    k = 1.0f - CAM_F32(cam, 0x20c) / CAM_F32(cam, 0x210);
    Vec4_Default(&fog);
    fog.y = 1.0f - k;
    fog.z = k / CAM_F32(cam, 0x324);
    hi = E0_RANGE_F32(&self->water, 0x34);
    lo = E0_RANGE_F32(&self->water, 0x38);
    range = 255.0f / (hi - lo);
    s_heightConst.x = (float)self->vertsPerStrip;
    self->heightConst = s_heightConst;
    zofs = -lo * range;
    VEC2_SET(&self->vuScale, -2.0f / (float)self->vertsPerStrip, 256.0f);
    self->vuScale.w = range;
    self->vuScale.z = zofs;
    VU0_MATCOPY_S(&self->view, CAM_MAT(cam, 0x260));
    VU0_COPY(&self->vuWave[0], self->wave);
    VU0_COPY(&self->vuWave[4], &self->waveScroll);
    self->cameraPos = *(Vec4 *)((u8 *)cam + 0x180);
    self->field_340 = self->water.field_100;
    self->field_350 = self->water.field_f0;
    self->field_360 = self->water.field_110;
    self->fog = fog;
    self->scroll = scroll;
    Water_RefTag(&self->constTag, self->vif, 0x14);
    Water_RefTag(&self->vertexTag, self->verts, self->stripQwc * self->strips);
    PSXSurfaceShaderList_Queue(self->water.shader, &self->water.geometry[frame], &self->constTag,
                               NULL, NULL, NULL);
    return GameObject_Render3D(&self->water.base);
}

/* 0x00188670 (12 B) vtable slot 29: geom draws the vertex data */
void PSXWater_SetGeometry(PSXWater *self, PSXSurfaceGeometry *geom)
{
    geom->packet = &self->vertexTag;
}

/* a step of a layer's waves from src into dst, the grid moved by dx cells
   and dz8 rows (inline asm in the binary): rows 9 on of the grid, cells 1
   to cells - 2 of a row; the heights also to s_heights (row 8 on). A
   point's acceleration is 75 x its four neighbours - 301 x its height -
   velocity / 64, a quarter of it added to the velocity */
#define PSXWater_Step(self, src, dst, dx, dz8) \
    do { \
    s32        w = (self)->water.cells; \
    s32        first = 9 * w + 1; \
    WaterCell *row = (WaterCell *)UCAB((WaterCell *)UCAB((dst)) + first); \
    WaterCell *end = (WaterCell *)UCAB((WaterCell *)UCAB((dst)) + w * (self)->water.size) - first; \
    WaterCell *in = (src) + first + (dz8) * w + (dx); \
    s16       *hrow = (s16 *)(UCAB(s_heights) + 0x810); \
    WaterCell *c, *p, *last; \
    s16       *hp; \
    s16        prev[8]; \
    s32        i, sum, acc, v, h; \
 \
    for (; row < end; row += w, in += w, hrow += 0x80) { \
        last = (WaterCell *)UCAB(row + w - 2); \
        for (i = 0; i < 8; i++) \
            prev[i] = 0; \
        for (c = row, p = in, hp = hrow; c < last; c++, p++, hp += 8) { \
            for (i = 0; i < 8; i++) { \
                sum = Sat16(Sat16(p->west[i] + p->east[i]) + Sat16(p[w].h[i] + p[-w].h[i])); \
                acc = sum * 75 + (p->vel[i] >> 6) * -1 + p->h[i] * -301; \
                v = Clamp(Sat16(p->vel[i] + (Sat16(acc) >> 2)), -16000, 16000); \
                h = Clamp(Sat16(p->h[i] + (v >> 8)), -127, 127); \
                if (h > -5 && h < 5 && v > -80 && v < 80) { \
                    h = 0;                                  /* at rest */ \
                    v = 0; \
                } \
                c->h[i] = h; \
                c->vel[i] = v; \
                hp[i] = Sat16(h + 127); \
            } \
            for (i = 0; i < 7; i++)                         /* qfsrv, 1 halfword */ \
                c[-1].east[i] = prev[i + 1]; \
            c[-1].east[7] = c->h[0]; \
            c->west[0] = prev[7];                           /* qfsrv, 7 halfwords */ \
            for (i = 1; i < 8; i++) \
                c->west[i] = c->h[i - 1]; \
            if (c == row) \
                c[-1].east[7] = 0; \
            for (i = 0; i < 8; i++) \
                prev[i] = c->h[i]; \
        } \
        for (i = 0; i < 7; i++) \
            c[-1].east[i] = prev[i + 1]; \
        c[-1].east[7] = 0; \
    } \
    } while (0)

/* the slope between the low bytes of two heights: their difference,
   saturated, plus the bias (paddb, psubsb, paddb) */
static inline u32 PSXWater_Slope(s32 a, s32 b, u8 bias)
{
    s32 d = (s8)(u8)((u8)a + bias) - (s8)(u8)((u8)b + bias);

    return (u8)(Clamp(d, -128, 127) + bias);
}

/* the normal map of rows 8 to 119 from s_heights (inline asm in the
   binary): height, the slope along x (2 points left minus 1 right) and
   along z (the row above minus the row below) */
static inline void PSXWater_BuildNormals(u32 *pixels)
{
    const s16 *f = s_heights + 0x400;
    u32       *out = (u32 *)UCAB(pixels) + 0x400;
    u8         bias = (u8)s_byteBias[0];
    s32        i;

    for (i = 0; i < 0x700 * 8; i++)
        out[i] = (u16)f[i] | PSXWater_Slope(f[i - 2], f[i + 1], bias) << 8 |
                 PSXWater_Slope(f[i - 0x80], f[i + 0x80], bias) << 16;
}

extern s16 g_waterStepK[11][8];     /* 0x00404e00 the step's halfword constants, 8 of each: -127,
                                       127, -16000, 16000, -5, 5, -80, 80, -1, 75, -301 */

/* p += m (inlined) */
static inline void Water_MoveBy(Vec4 *p, V4 m)
{
    p->x += m.x;
    p->y += m.y;
    p->z += m.z;
}

/* x wrapped to -PI .. PI (inlined) */
static inline float Water_Wrap(float x)
{
    if (!(x <= WATER_PI))
        return x - WATER_2PI;
    if (x < -WATER_PI)
        return x + WATER_2PI;
    return x;
}

/* 0x00188680 (2076 B) vtable slot 12: the swell, then each layer's waves
   stepped (the grid following its target in 8-point steps) and its normal
   map rebuilt */
int PSXWater_Tick(PSXWater *self, float dt)
{
    WaterLayer *layer;
    V4          step(V4_UNSET);
    Vec4        prev;
    float       phase;
    s32         dx, dz, next;
    u32        *pixels;
    s32         idx;

    if (GAMECFG_S32(0x120) != 0)
        return 1;
    if (!g_waterSimEnabled)
        return GameObject_Tick(&self->water.base, dt);
    static u32 s_unused = 0xffffffff;                       /* 0x00497680, guarded */

    (void)s_unused;
    g_waterTime += dt;
    phase = Water_Wrap(fmodf(g_waterTime / g_waterSwellPeriod, WATER_2PI));
    self->water.level = g_waterBaseHeight + g_waterSwellHeight * PolySin(phase);
    Vec4_Default(&step);
    layer = self->water.firstLayer;
    do {
        step = ((V4 &)layer->target - (V4 &)layer->pos) * layer->invScale;
        if (!(FABSF(step.x) <= (float)self->water.size) ||
            !(FABSF(step.z) <= (float)self->water.size)) {
            step = s_origin;                              /* too far: jump there */
            layer->pos = layer->target;
        }
        dx = (s32)step.x >> 3;
        dz = (s32)step.z >> 3;
        dx = (dx > -1) ? dx : -1;
        dx = (dx <= 0) ? dx : 1;
        dz = (dz > -1) ? dz : -1;
        dz = (dz <= 0) ? dz : 1;
        dz <<= 3;
#ifdef __MWERKS__
        /* the step (the original's MMI block; PSXWater_Step is the same in C) */
        {
            const s16 *k75;
            const s16 *km301;
            const s16 *km127;
            const s16 *km1;
            const s16 *km16000;
            const s16 *k16000;
            const s16 *km5;
            const s16 *k5;
            const s16 *km80;
            s16 *hrow;
            WaterCell *in;
            WaterCell *end;
            WaterCell *row;
            WaterCell *last;
            WaterCell *p;
            WaterCell *pn;
            WaterCell *ps;
            WaterCell *c;
            const s16 *k127;
            s16 *hp;
            const s16 *k80;
            WaterCell *cm1;
            Vec4 *pp;
            s32 w;
            s32 first;
            s32 n;
            hp = (s16 *)UCAB(s_heights);
            idx = layer->index;
            next = (idx + 1) % 2;
            p = layer->buf[idx];
            c = (WaterCell *)UCAB(layer->buf[next]);
            w = self->water.cells;
            n = w * self->water.size;
            first = 9 * w + 1;
            pp = &prev;
            end = (WaterCell *)UCAB(c + n) - first;
            row = (WaterCell *)UCAB(c + first);
            in = p + first + dz * w;
            in += dx;
            last = (WaterCell *)UCAB(row + w - 2);
            k127 = g_waterStepK[1];
            k75 = g_waterStepK[9];
            km301 = g_waterStepK[10];
            km127 = g_waterStepK[0];
            km1 = g_waterStepK[8];
            km16000 = g_waterStepK[2];
            k16000 = g_waterStepK[3];
            km5 = g_waterStepK[4];
            k5 = g_waterStepK[5];
            km80 = g_waterStepK[6];
            k80 = g_waterStepK[7];
            hrow = hp + 0x408;

            for (; row < end; hrow += 0x80, in += self->water.cells, row += self->water.cells,
                              last += self->water.cells) {
                p = in;
                c = row;
                cm1 = row - 1;
                hp = hrow;
                pn = in + self->water.cells;
                ps = in - self->water.cells;
                asm { sq $zero, 0(pp) }
                for (; c < last; hp += 8, pn++, ps++, cm1++, p++, c++) {
                    asm {
                        lq $t0, 16(p)
                        lq $t1, 32(p)
                        lq $t2, 0(pn)
                        lq $t3, 0(ps)
                        paddsh $t4, $t0, $t1
                        paddsh $t5, $t2, $t3
                        paddsh $t0, $t4, $t5
                        lq $t1, 0(k75)
                        pmulth $t2, $t0, $t1
                        lq $t4, 0(p)
                        lq $t5, 0(km301)
                        pmaddh $t2, $t4, $t5
                        lq $t6, 48(p)
                        psrah $t5, $t6, 6
                        lq $t1, 0(km1)
                        pmaddh $t2, $t5, $t1
                        pmflo $t0
                        pmfhi $t1
                        pmfhl.sh $t0
                        psrah $t0, $t0, 2
                        paddsh $t6, $t0, $t6
                        lq $t2, 0(km16000)
                        lq $t3, 0(k16000)
                        pmaxh $t6, $t6, $t2
                        pminh $t6, $t6, $t3
                        psrah $t0, $t6, 8
                        paddsh $t4, $t4, $t0
                        lq $t0, 0(km127)
                        lq $t1, 0(k127)
                        pmaxh $t4, $t4, $t0
                        pminh $t4, $t4, $t1
                        lq $t0, 0(km5)
                        lq $t1, 0(k5)
                        pcgth $t0, $t4, $t0
                        pcgth $t1, $t1, $t4
                        pmulth $t0, $t0, $t1
                        pmfhl.sh $t0
                        lq $t2, 0(km80)
                        lq $t3, 0(k80)
                        pcgth $t2, $t6, $t2
                        pcgth $t3, $t3, $t6
                        pmulth $t2, $t2, $t3
                        pmfhl.sh $t2
                        pmulth $t0, $t0, $t2
                        pmfhl.sh $t0
                        pmulth $t1, $t0, $t4
                        nop
                        nop
                        .word 0x70004930
                        psubh $t4, $t4, $t1
                        pmulth $t1, $t0, $t6
                        nop
                        nop
                        .word 0x70004930
                        psubh $t6, $t6, $t1
                        sq $t4, 0(c)
                        sq $t6, 48(c)
                        lq $t1, 0(k127)
                        paddsh $t1, $t4, $t1
                        sq $t1, 0(hp)
                        lq $t3, 0(pp)
                        mtsah $zero, 1
                        qfsrv $t2, $t4, $t3
                        sq $t2, 32(cm1)
                        mtsah $zero, 15
                        qfsrv $t2, $t4, $t3
                        sq $t2, 16(c)
                        sq $t4, 0(pp)
                    }
                    if (c == row)
                        cm1->east[7] = 0;
                }
                asm {
                    mtsah $zero, 1
                    lq $t3, 0(pp)
                    qfsrv $t2, $zero, $t3
                    sq $t2, 32(cm1)
                }
            }
        }
#else
        next = (layer->index + 1) % 2;
        PSXWater_Step(self, layer->buf[layer->index], layer->buf[next], dx, dz);
#endif
        Water_MoveBy(&layer->pos, V4((float)(dx << 3), 0.0f, (float)dz, 1.0f) * layer->scale);
        layer->index = next;
#ifdef __MWERKS__
        /* the normal map (the original's MMI block; PSXWater_BuildNormals in C) */
        {
            const s16 *f = s_heights + 0x400;
            u32 *out;
            u32 *pb;

            pixels = PSXTEXMAP_CALL(layer->normals, TEX_SLOT_GET_PIXELS,
                                    u32 *(*)(PSXTexMap *, s32, s32, s32))(layer->normals, 0, 0, 0);
            out = (u32 *)UCAB(pixels) + 0x400;
            pb = s_byteBias;
            asm {
                addu $t8, $zero, f
                addu $t9, $zero, out
                lq $s1, 0(pb)
                addiu $s0, $zero, 1792
                lq $t0, 0($t8)
                lq $t1, -256($t8)
                lq $t2, 256($t8)
                lq $t3, -16($t8)
                lq $t4, 16($t8)
                nop
                L_nrm:
                lq $zero, 384($t8)
                lq $zero, 128($t8)
                mtsah $zero, 6
                qfsrv $t5, $t0, $t3
                mtsah $zero, 1
                qfsrv $t6, $t4, $t0
                paddb $t5, $t5, $s1
                paddb $t6, $t6, $s1
                psubsb $t5, $t5, $t6
                paddb $t5, $t5, $s1
                pextlh $t6, $zero, $t5
                pextuh $t5, $zero, $t5
                mtsab $zero, 15
                qfsrv $t6, $t6, $zero
                qfsrv $t5, $t5, $zero
                paddb $t1, $t1, $s1
                paddb $t2, $t2, $s1
                psubsb $t1, $t1, $t2
                paddb $t1, $t1, $s1
                pextlh $t2, $zero, $t1
                pextuh $t1, $zero, $t1
                mtsab $zero, 14
                qfsrv $t2, $t2, $zero
                qfsrv $t1, $t1, $zero
                pextlh $t4, $zero, $t0
                pextuh $t3, $zero, $t0
                paddb $t1, $t1, $t5
                paddb $t2, $t2, $t6
                paddb $t1, $t1, $t3
                paddb $t2, $t2, $t4
                sq $t2, 0($t9)
                sq $t1, 16($t9)
                addiu $t8, $t8, 16
                addiu $t9, $t9, 32
                paddb $t3, $zero, $t0
                lq $t0, 0($t8)
                lq $t1, -256($t8)
                lq $t2, 256($t8)
                lq $t4, 16($t8)
                addi $s0, $s0, -1
                bnez $s0, L_nrm
                nop
            }
        }
#else
        pixels = PSXTEXMAP_CALL(layer->normals, TEX_SLOT_GET_PIXELS,
                                u32 *(*)(PSXTexMap *, s32, s32, s32))(layer->normals, 0, 0, 0);
        PSXWater_BuildNormals(pixels);
#endif
        PSXTEXMAP_CALL(layer->normals, TEX_SLOT_PUT_PIXELS,
                       int (*)(PSXTexMap *, s32))(layer->normals, 0);
        layer++;
    } while (layer <= self->water.lastLayer);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x004209f8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420a10 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420a28 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420a38 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x00420a60 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x00420a80 */
static const void *Water_typeinfo_bases[] = {                /* 0x00420a90 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *Water_typeinfo[2] = { "Water", Water_typeinfo_bases };               /* 0x00420ab8 */
static const void *PSXWater_typeinfo_bases[] = {             /* 0x00420ac0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, (void *)Water_typeinfo, 0, 0, 0,
};
static const void *PSXWater_typeinfo[2] = { "PSXWater", PSXWater_typeinfo_bases };            /* 0x00420af0 */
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
int Water_KeyDown(struct Water *, int, int);
int Water_PrepareGeom(struct Water *);
void *PSXWater_vtable[] = {                   /* 0x004534c0 */
    (void *)PSXWater_typeinfo, 0, (void *)PSXWater_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXWater_Tick, (void *)GameObject_Slot13,
    (void *)Water_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)PSXWater_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)Water_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXWater_Init, (void *)PSXWater_InitLayer,
    (void *)PSXWater_SetGeometry,
};

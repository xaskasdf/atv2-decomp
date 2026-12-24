/* PSXSignatureWave.cpp - curated reconstruction of TU "PSXSignatureWave.cpp"
 * (0x196eb0-0x19816f, asserts at 0x420ff0): PSXSignatureWave (vtable
 * 0x453930 : SignatureWave, 0x110 B; see curated/water.h).
 * SpringCollisionModel.cpp ends before it; Water.cpp follows at 0x198170.
 *
 * The wave is drawn into PSXWaterDisplacement's viewports (the height
 * map), on the displacement quad: a texture packet (TEX0, TEX1 and the
 * mip addresses for its frame, ZBUF, CLAMP for a bounded wave, ALPHA
 * adding or subtracting the wave's weight) and a strip of four vertices
 * projected by the camera. Two layers when the frames animate.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/water.h"
#include "curated/vtables.h"
#include "curated/psx_video_card.h"
#include "curated/texture_cache.h"              /* PSXTextureMapManager, g_textureCache */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497a40 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497a50 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00497a60 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00497a70 (not used) */

extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *self);                           /* FUN_00159e80 */
extern TexLevel *PSXTexMap_GetLevelAt(PSXTexMap *image, s32 level);             /* 0x00159eb0 */
extern TexLevel *PSXTexMap_GetImage(PSXTexMap *tex);                            /* 0x00159e70 */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern s32   Tex_LayoutBytes(s32 layout);                                       /* 0x0016bd90 */
extern s32   PSXVideoCard_GetZpsm(PSXVideoCard *self);                          /* 0x00161330 */
extern void  PSXWaterDisplacement_SelectViewport(PSXWaterDisplacement *self, s32 idx); /* 0x00190710 */
extern SignatureWave *SignatureWave_ctor(SignatureWave *self, const Vec4 *pos, const Vec4 *v,
                                         u32 frames, s32 unbounded, s32 mode, s32 physicsType,
                                         s32 additive, float sizeX, float sizeZ, float speedX,
                                         float speedZ, float rotation, float tileX, float tileZ,
                                         float amplitude, float rate, s32 lodK,
                                         float lodBias);                             /* 0x0030a9c0 */
extern SignatureWave *SignatureWave_dtor(SignatureWave *self, short flag);      /* 0x0030abc0 */
extern int   SignatureWave_Tick(SignatureWave *self, float dt);                 /* 0x0030af00 */
extern s32   g_texSwizzle8;                     /* 0x00404868 */

/* TEX1's MMIN and MMAG, and L (nothing sets it) */
static s32 s_texMmin = 5;                       /* 0x00404f18 linear, mipmaps linear */
static s32 s_texMmag = 1;                       /* 0x00404f20 linear */
static s32 s_texL;                              /* 0x00497a80 */

static const char kFile[] = "PSXSignatureWave.cpp";

void PSXSignatureWave_SetTexture(PSXSignatureWave *self, PSXTexMap *tex, u64 *tex0, u64 *tex1,
                                 u64 *miptbp1, u64 *miptbp2);

#define GET_PIXELS(t, pitch) \
    PSXTEXMAP_CALL(t, PSXTEXMAP_SLOT_GET_PIXELS, void *(*)(PSXTexMap *, s32, s64 *, s32))(t, 0, \
                                                                                    (pitch), 0)
#define UNLOCK(t)               PSXTEXMAP_CALL(t, PSXTEXMAP_SLOT_UNLOCK, int (*)(PSXTexMap *, s32))(t, 0)

/* the vector default constructor: VU0 vf0 (inlined) */
#define Vec4_Default(v) \
    do { \
    VU0_SET_DEFAULT((v)); \
    } while (0)

/* a GS qword (an RGBAQ colour) copied whole, lq/sq */
typedef union GsQword {
    u32      w[4];
    VU0Qword q;
} GsQword;

/* a REF tag to qwc qwords at addr sent into the frame's chain (a block in
   the caller, so its tag takes a stack slot where it is written) */
#define PSXSIGWAVE_REF(a_, n_) \
    { \
        void *ad = (a_); \
        DmaTag tag; \
        \
        tag.qwc = (n_); \
        tag.pad2 = 0; \
        tag.id = DMA_ID_REF; \
        tag.addr = ad; \
        tag.vif[0] = 0; \
        tag.vif[1] = 0; \
        Dma_AddRef(g_renderer, &tag, 1); \
    }

/* the VIF codes heading a VU1 packet: FLUSH, BASE 0, OFFSET 0, UNPACK
   (inlined) */
static inline void PSXSignatureWave_VifHead(u8 *p, u32 unpack)
{
    ((u32 *)p)[0] = 0x11000000;
    ((u32 *)p)[1] = 0x03000000;
    ((u32 *)p)[2] = 0x02000000;
    ((u32 *)p)[3] = unpack;
}

/* MSCAL 0, FLUSHE and two NOPs closing one (inlined) */
static inline void PSXSignatureWave_VifTail(u8 *p)
{
    ((u32 *)p)[0] = 0x14000000;
    ((u32 *)p)[1] = 0x10000000;
    ((u32 *)p)[3] = 0;
    ((u32 *)p)[2] = 0;
}

/* 0x00196eb0 (1212 B) the six texture packets (A+D x 10; CLAMP repeats
   for an unbounded wave, else clamps) and the six strip packets */
#pragma opt_lifetimes off
PSXSignatureWave *PSXSignatureWave_ctor(PSXSignatureWave *volatile self, const Vec4 *pos, const Vec4 *v,
                                        float sizeX, float sizeZ, float speedX, float speedZ,
                                        float rotation, float tileX, float tileZ, float amplitude,
                                        u32 frames, s32 unbounded, s32 mode, s32 physicsType,
                                        s32 additive, float rate, s32 lodK, float lodBias)
{
    GifTag *t;
    u8     *p;
    u32     off;
    u32     i;
    u32 j;

    SignatureWave_ctor(&self->base, pos, v, frames, unbounded, mode, physicsType, additive, sizeX,
                       sizeZ, speedX, speedZ, rotation, tileX, tileZ, amplitude, rate, lodK, lodBias);
    self->base.base.vptr = PSXSignatureWave_vtable;
    self->base.pixels0 = NULL;
    self->base.pixels1 = NULL;
    self->texPackets = NULL;
    self->quadPackets = NULL;
    self->texPackets = (u8 *)Mem_AllocAligned(0x80, 0x4e0, kFile, 76);
    for (j = 0; j < 6; j++) {
        u8 *p = self->texPackets + j * 0xd0;
        PSXSignatureWave_VifHead(p, 0x6c0bc320);            /* UNPACK V4-32, 11 to 0x320 */
        t = (GifTag *)(p + 0x10);
        *(VU0Qword *)(t) = 0;
        t->FLG = 0;
        t->EOP = 1;
        t->NREG = 10;
        t->NLOOP = 1;
        t->REGS0 = t->REGS1 = t->REGS2 = t->REGS3 = t->REGS4 = t->REGS5 = t->REGS6 = t->REGS7 =
            t->REGS8 = t->REGS9 = GIF_REG_AD;
        ((u64 *)p)[5] = SCE_GS_TEX0_1;
        ((u64 *)p)[0xf] = SCE_GS_ZBUF_1;
        ((u64 *)p)[7] = SCE_GS_TEXFLUSH;
        ((u64 *)p)[6] = 0;
        ((u64 *)p)[0x11] = SCE_GS_CLAMP_1;
        if (unbounded)
            ((u64 *)p)[0x10] = 0;                           /* repeat */
        else
            ((u64 *)p)[0x10] = 5;                           /* clamp */
        ((u64 *)p)[0xd] = SCE_GS_TEST_1;
        ((u64 *)p)[0xc] = 0x3000c;
        ((u64 *)p)[9] = SCE_GS_TEX1_1;
        ((u64 *)p)[8] = 0xffffffb500000060ULL;
        ((u64 *)p)[0xb] = SCE_GS_TEXA;
        ((u64 *)p)[0xa] = 0x7f8000;
        ((u64 *)p)[0x13] = SCE_GS_ALPHA_1;
        ((u64 *)p)[0x12] = 0x4000000068ULL;
        ((u64 *)p)[0x15] = SCE_GS_MIPTBP1_1;
        ((u64 *)p)[0x17] = SCE_GS_MIPTBP2_1;
        PSXSignatureWave_VifTail(p + 0xc0);
    }
    self->quadPackets = (u8 *)Mem_AllocAligned(0x80, 0x5a0, kFile, 156);
    for (i = 0, off = 0; i < 6; i++, off += 0xf0) {
        p = self->quadPackets + off;
        PSXSignatureWave_VifHead(p, 0x6c0dc320);            /* UNPACK V4-32, 13 to 0x320 */
        t = (GifTag *)(p + 0x10);
        *(VU0Qword *)(t) = 0;
        t->EOP = 1;
        t->PRE = 1;
        t->FLG = 0;
        t->NREG = 3;
        t->REGS0 = GIF_REG_ST;
        t->REGS1 = GIF_REG_RGBAQ;
        t->REGS2 = GIF_REG_XYZF2;
        t->NLOOP = 4;
        t->PRIM = 0x5c;                                     /* TRISTRIP, IIP, TME, ABE */
        PSXSignatureWave_VifTail(p + 0xe0);
    }
    return self;
}
#pragma opt_lifetimes reset

/* 0x00197370 (156 B) vtable slot 0 */
PSXSignatureWave *PSXSignatureWave_dtor(PSXSignatureWave *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXSignatureWave_vtable;
        if (self->texPackets != NULL) {
            Mem_Free(self->texPackets, kFile, 191);
            self->texPackets = NULL;
        }
        if (self->quadPackets != NULL) {
            Mem_Free(self->quadPackets, kFile, 195);
            self->quadPackets = NULL;
        }
        SignatureWave_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00197410 (608 B) the frames "<base><nnnn><ext>" (8888, not swizzled):
   res and colStride from their pitch (the drift speed turned to texels),
   frame 0's texels shown. 1 */
int PSXSignatureWave_Load(PSXSignatureWave *self, const char *base, const char *ext)
{
    SignatureWave *w = &self->base;
    char  path[0x84];
    s64   pitch;
    void *pixels;
    s32   saved;
    u32   i;

    if (!g_signatureWavesAll && w->mode == 3)
        return 1;
    saved = g_texSwizzle8;
    g_texSwizzle8 = 0;
    w->textures = (PSXTexMap **)Mem_Alloc(w->frames * 4, kFile, 218);
    for (i = 0; i < w->frames; i++) {
        snprintf(path, sizeof(path), "%s%04d%s", base, i, ext);
        w->textures[i] = (PSXTexMap *)PSXTexMap_Load(path, TEXFMT_8888, 0x12);
        GET_PIXELS(w->textures[i], &pitch);
        w->colStride = Tex_LayoutBytes(w->textures[i]->format);
        w->res = (u32)(s32)(pitch / (s64)(u32)w->colStride);
        PSXTexMap_GetImage(w->textures[i]);
    }
    pixels = GET_PIXELS(w->textures[0], &pitch);
    w->colStride = Tex_LayoutBytes(w->textures[0]->format);
    w->res = (u32)(s32)(pitch / (s64)(u32)w->colStride);
    w->speedX = w->speedX / (float)w->res;
    w->speedZ = w->speedZ / (float)w->res;
    w->pixels1 = (u8 *)pixels;
    w->pixels0 = (u8 *)pixels;
    UNLOCK(w->textures[0]);
    g_texSwizzle8 = saved;
    return 1;
}

/* 0x00197670 (772 B) tex (at LOD 10) made ready to draw: TEX0, TEX1 (K
   lodK, the levels, s_texMmin, s_texMmag) and the mip levels' addresses */
void PSXSignatureWave_SetTexture(PSXSignatureWave *self, PSXTexMap *tex, u64 *tex0, u64 *tex1,
                                 u64 *miptbp1, u64 *miptbp2)
{
    TexLevel *lv;
    TexLevel *l;
    s32       tbp[6], tbw[6];
    u8 psm;
    s16 cbp;
    u8 cpsm;
    u8 cld;
    s32 n;
    s32 k;

    if (!g_signatureWavesAll && self->base.mode == 3)
        return;
    BIT_OF(tex->cacheFlags, 0, 2) = 1;
    tex->lodMin = 10.0f;
    PSXTextureMapManager_AddDraw(g_textureCache, tex);
    PSXTextureMapManager_FlushLists(g_textureCache);
    lv = PSXTexMap_GetLevel(tex);
    switch (tex->format) {
    case TEXFMT_8888:
    case TEXFMT_4444:
        psm = 0;
        cbp = 0;
        cpsm = cld = 0;
        break;
    case TEXFMT_1555:
    case TEXFMT_555:
    case TEXFMT_565:
        psm = 2;
        cbp = 0;
        cpsm = cld = 0;
        break;
    case TEXFMT_8BIT:
        cbp = (s16)tex->cbp;
        psm = 0x13;
        cpsm = 0;
        cld = 1;
        break;
    case TEXFMT_4BIT:
        cbp = (s16)tex->cbp;
        psm = 0x14;
        cpsm = 0;
        cld = 1;
        break;
    }
    *tex0 = (u64)(s64)tex->tbp | (u64)(s64)lv->tbw << 14 | (u64)(u8)psm << 20 | (u64)(s64)lv->tw << 26 | (u64)(s64)lv->th << 30 | 4ULL << 32 | (u64)(s64)(s16)cbp << 37 | (u64)(u8)cpsm << 51 | (u64)(u8)cld << 61;
    *tex1 = (u64)(s64)(tex->levelCount - 1) << 2 | (u64)(s64)s_texMmag << 5 | (u64)(s64)s_texMmin << 6 | (u64)(s64)s_texL << 19 | (u64)(s64)self->base.lodK << 32;
    for (n = tex->level + 1, k = 0; n < tex->levelCount; k++, n++) {
        l = PSXTexMap_GetLevelAt(tex, n);
        tbp[k] = l->tbp;
        tbw[k] = l->tbw;
    }
    *miptbp1 = (u64)(s64)tbp[0] | (u64)(s64)tbw[0] << 14 | (u64)(s64)tbp[1] << 20 | (u64)(s64)tbw[1] << 34 | (u64)(s64)tbp[2] << 40 | (u64)(s64)tbw[2] << 54;
    *miptbp2 = (u64)(s64)tbp[3] | (u64)(s64)tbw[3] << 14 | (u64)(s64)tbp[4] << 20 | (u64)(s64)tbw[4] << 34 | (u64)(s64)tbp[5] << 40 | (u64)(s64)tbw[5] << 54;
}


/* 0x00197980 (1420 B) a layer of the wave (tex, weighted by blend) into
   disp's viewport: the alpha from the mode (mode 3 by weight; 1 and 2 by
   amplitude; 0 by amplitude over g_waveAmplitudeMax), added or (not
   additive) subtracted; the texture packet; the strip over the
   displacement quad, its texture coordinates from the wave's origin (an
   unbounded wave's shifted by whole tiles to the second corner's),
   perspective divided, in rgba */
void PSXSignatureWave_DrawLayer(PSXSignatureWave *self, PSXWaterDisplacement *disp, const u32 *rgba,
                                PSXTexMap *tex, s32 viewport, float blend, s32 unused)
{
    SignatureWave *w = &self->base;
    const float   *m;
    const Vec4    *c;
    GsQword            color;
    GifTag        *tag;
    float          z, q, k;
    s32           *xyz;
    float         *st;
    u8            *p;
    s32            a;
    u32            i;

    (void)unused;
    m = (const float *)CAM_MAT(g_renderer->camera, 0x260);
    PSXWaterDisplacement_SelectViewport(disp, viewport);
    tag = (GifTag *)(self->quadPackets + w->packet * 0xf0 + 0x10);
    color = *(const GsQword *)rgba;
    switch (w->mode) {
    case 0:
        FTOI_STORE_S(a, 0.5f + 128.0f * blend * w->amplitude / g_waveAmplitudeMax);
        break;
    case 1:
    case 2:
        FTOI_STORE_S(a, 0.5f + 128.0f * blend * w->amplitude);
        break;
    case 3:
        FTOI_STORE_S(a, 0.5f + 128.0f * w->weight * blend);
        break;
    }
    if (w->additive == 1)                                   /* Cs x FIX + Cd */
        ((u64 *)(self->texPackets + 0x90))[w->packet * 26] = (u64)a << 32 | 0x68;
    else                                                    /* Cs x FIX - Cd */
        ((u64 *)(self->texPackets + 0x90))[w->packet * 26] = (u64)a << 32 | 0x62;
    PSXSignatureWave_SetTexture(self, tex, (u64 *)(self->texPackets + w->packet * 0xd0 + 0x20),
                                (u64 *)(self->texPackets + w->packet * 0xd0 + 0x40),
                                (u64 *)(self->texPackets + w->packet * 0xd0 + 0xa0),
                                (u64 *)(self->texPackets + w->packet * 0xd0 + 0xb0));
    tag->PRIM = 0x5c;
    ((u64 *)(self->texPackets + 0x70))[w->packet * 26] =
        (u64)(s64)PSXVideoCard_GetZbp(g_videoCard) |
        (u64)(s64)PSXVideoCard_GetZpsm(g_videoCard) << 24;
    PSXSIGWAVE_REF(self->texPackets + w->packet * 0xd0, 0xd);
    {
        Vec4 offs, s;

        Vec4_Default(&offs);
        if (w->unbounded != 0) {
            offs.x = (float)(s32)(w->scaleX * (w->corners[1]->x - w->originX));
            offs.y = (float)(s32)(w->scaleZ * (w->corners[1]->z - w->originZ));
        }
        Vec4_Default(&s);
        for (i = 0; i < 4; i++) {
            c = w->corners[i];
            p = self->quadPackets + w->packet * 0xf0;
            st = (float *)(p + i * 0x30 + 0x20);
            xyz = (s32 *)(p + i * 0x30 + 0x40);
            VU0_Transform4N(&s, c, m);
            z = FMIN(s.z, 16776960.0f);          /* min.s */
            s.z = z;
            z = FMAX(s.z, 0.0f);                        /* max.s */
            s.z = z;
            s.w = FMAX(s.w, 1.0f);
            q = 1.0f / s.w;
            k = 16.0f * q;
            xyz[0] = (s32)(s.x * k);
            xyz[1] = (s32)(s.y * k);
            xyz[2] = (s32)(s.z * k);
            xyz[3] = 0;
            st[0] = w->scaleX * (c->x - w->originX);
            st[1] = w->scaleZ * (c->z - w->originZ);
            st[2] = q;
            if (w->unbounded != 0) {
                st[0] = st[0] - offs.x;
                st[1] = st[1] - offs.y;
            }
            st[0] = st[0] * q;
            st[1] = st[1] * q;
            ((GsQword *)(p + 0x30))[i * 3] = color;
        }
    }
    PSXSIGWAVE_REF(self->quadPackets + w->packet * 0xf0, 0xf);
    w->packet++;
}

/* 0x00197f10 (368 B) the wave drawn on disp's quad: frame 0 with blend,
   and frame 1 with the rest when the frames animate; the colour and
   viewport by mode */
void PSXSignatureWave_Draw(PSXSignatureWave *self, PSXWaterDisplacement *disp)
{
    SignatureWave *w = &self->base;

    if (!g_signatureWavesAll) {
        if (w->mode == 3) {
            return;
        }
    }
    static u32 s_unused = 0xffffffff;                       /* 0x00497a88, guarded */

    (void)s_unused;
    w->originX = w->pos.x + w->scrollX;
    w->originZ = w->pos.z + w->scrollZ;
    w->packet = 0;
    w->corners[0] = &disp->base.quad[0];
    w->corners[1] = &disp->base.quad[1];
    w->corners[2] = &disp->base.quad[2];
    w->corners[3] = &disp->base.quad[3];
    PSXSignatureWave_DrawLayer(self, disp, g_waveColors[w->mode], w->textures[w->frame0],
                               g_waveViewports[w->mode], w->blend, 0);
    if (w->rate != 0.0f)
        PSXSignatureWave_DrawLayer(self, disp, g_waveColors[w->mode], w->textures[w->frame1],
                                   g_waveViewports[w->mode], 1.0f - w->blend, 0);
}

/* 0x00198080 (240 B) SignatureWave_Tick, then the two frames' texels
   (frame is not used). 1 */
int PSXSignatureWave_Tick(PSXSignatureWave *self, float dt, u32 *frame)
{
    SignatureWave *w = &self->base;
    PSXTexMap     *t;
    s64            pitch;

    (void)frame;
    SignatureWave_Tick(w, dt);
    if (!g_signatureWavesAll && w->mode == 3)
        return 1;
    t = w->textures[w->frame0];
    w->pixels0 = (u8 *)GET_PIXELS(t, &pitch);
    w->rowStride = (s32)pitch;
    UNLOCK(t);
    t = w->textures[w->frame1];
    w->pixels1 = (u8 *)GET_PIXELS(t, NULL);
    UNLOCK(t);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00421048 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00421060 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00421070 */
static const void *SignatureWave_typeinfo_bases[] = {        /* 0x00421090 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SignatureWave_typeinfo[2] = { "SignatureWave", SignatureWave_typeinfo_bases };       /* 0x004210a8 */
static const void *PSXSignatureWave_typeinfo_bases[] = {     /* 0x004210b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SignatureWave_typeinfo, 0, 0, 0,
};
static const void *PSXSignatureWave_typeinfo[2] = { "PSXSignatureWave", PSXSignatureWave_typeinfo_bases };    /* 0x004210d0 */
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
int SignatureWave_PrepareGeom(struct SignatureWave *);
void *PSXSignatureWave_vtable[] = {           /* 0x00453930 */
    (void *)PSXSignatureWave_typeinfo, 0, (void *)PSXSignatureWave_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)SignatureWave_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

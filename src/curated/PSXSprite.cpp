/* PSXSprite.cpp - curated reconstruction of TU "PSXSprite.cpp"
 * (0x2ce7d0-0x2d01bf, its name at 0x439400): the screen sprites (see
 * curated/psx_sprite.h). SpriteImage uploads an image in memory (or a
 * palettized texture) to VRAM block 0x37f6 and draws it straight to the
 * frame, a sprite or a four-colour strip, with a packet of its own sent
 * at once (the lens drops of ScreenRain). SpriteTweak (vtable 0x45e4d0 :
 * PSXRenderQueueTweak) builds its sprite as a VU1 list queued with the
 * surfaces; when its geometry's material's prologue has an occlusion
 * flare, the flare sets its size, scale and alpha and has its sample and
 * first halving moved to the sprite's centre (the sun's glare,
 * sunflare.cpp). PSXShadowCaster.cpp (our name) ends before it;
 * QuadzillaEventTreasure.cpp follows at 0x2d01c0.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/psx_sprite.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* g_renderer, g_videoCard, g_materialTable,
                                           g_surfaceShaderList, Mem_*, SCE_GS_*, VIF_* */
#include "curated/psx_video_card.h"     /* PSXVideoCard */
#include "curated/texture_cache.h"      /* g_textureCache */
#include "curated/camera.h"             /* Camera_GetViewportRect */

extern double ldexp(double x, int e);                                           /* 0x003688f0 */
extern void  iFlushCache(int mode);                                             /* syscall stub
                                                                                   0x0035a450 */
extern TexLevel *PSXTexMap_GetImage(PSXTexMap *tex);                            /* 0x00159e70 */
extern TextureTransfer *PSXTexMap_PrepareTransfer(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv,
                                                  void *data);                  /* 0x0015c700 */
extern void  TextureTransfer_LoadImage(TextureTransfer *xfer, void *data, s32 tbp, s32 width,
                                       s32 height, s32 x, s32 y, s32 psm, s32 bpp); /* 0x001861a0 */
extern void  TextureTransfer_Send(TextureTransfer *self, s32 wait);             /* 0x00187110 */
extern s32   PSXVideoCard_GetXYOffsetX(PSXVideoCard *self);                     /* 0x00161340 */
extern s32   PSXVideoCard_GetXYOffsetY(PSXVideoCard *self);                     /* 0x00161350 */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* 0x00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* 0x00187330 */
extern void  PacketBuffer_Reset(void *pb);                                      /* 0x001873a0 */
extern void  PacketBuffer_OpenCnt(void *pb);                                    /* 0x001873c0 */
extern void  PacketBuffer_OpenAD(void *pb, s32 eop);                            /* 0x00187430 */
extern u64  *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);                  /* 0x001874c0 */
extern void  PacketBuffer_Close(void *pb);                                      /* 0x001875e0 */
extern void  PacketBuffer_Send(void *pb, s32 wait, s32 unused);                 /* 0x00187650 */

static const char kFile[] = "PSXSprite.cpp";

#define SPRITE_TWEAK_VTABLE     (SpriteTweak_vtable)
#define GS_PSMT8                0x13
#define GS_PSMT4                0x14
#define GS_PRIM_STRIP_TEX       0x11c   /* TRISTRIP, IIP, TME, FST */
#define GS_PRIM_SPRITE_TEX      0x116   /* SPRITE, TME, FST */
#define GS_TEST_ALPHA           0xd     /* ATE, ATST GREATER (alpha over 0) */
#define GS_TEST_ALPHA_Z         0x7000d /* and ZTE, ZTST GREATER */
#define GS_TEX1_SPRITE          0xffffffb500000160ULL   /* MMAG, MMIN LINEAR_MIPMAP_LINEAR,
                                                           the original's K bits */
#define RGBAQ_Q1                0x3f80000000000000ULL   /* Q 1.0 */

/* an RGBAQ of a colour (0xAARRGGBB), its alpha given (0 .. 255, halved
   twice for the GS's 0 .. 0x40) */
/* the SDK's eestruct.h register builder (its u_long, the EE's 64 bits) */
#define GS_SET_FRAME(fbp, fbw, psm, fbmask) \
    ((u64)(fbp) | ((u64)(fbw) << 16) | ((u64)(psm) << 24) | ((u64)(fbmask) << 32))

#define SPRITE_RGBAQ(c, a)                                                 \
    ((u64)(((s32)(c) >> 16) & 0xff) | (u64)(((s32)(c) >> 8) & 0xff) << 8 | \
     (u64)((s32)(c) & 0xff) << 16 | (u64)((s32)(a) >> 2) << 24 | RGBAQ_Q1)

/* the screen's offset in the GS's 12.4 coordinates: the camera's viewport
   centred on 2048, else the video card's */
static const float s_gsCentre = 2048.0f;

#define SPRITE_SCREEN_OFFSET(ox, oy)                                               \
    if (g_renderer->camera != NULL) {                                              \
        s32 r_[4];                                                                 \
        Camera_GetViewportRect(g_renderer->camera, r_);                            \
        ox = (s32)((s_gsCentre - (float)(r_[2] - r_[0]) * 0.5f) - (float)r_[0]) << 4; \
        oy = (s32)((s_gsCentre - (float)(r_[3] - r_[1]) * 0.5f) - (float)r_[1]) << 4; \
    } else {                                                                       \
        ox = PSXVideoCard_GetXYOffsetX(g_videoCard);                               \
        oy = PSXVideoCard_GetXYOffsetY(g_videoCard);                               \
    }

/* 0x002ce7d0 (240 B) a white sprite, opaque, of the whole image, blended
   (Cs - Cd) * As + Cd, depth tested but not written */
SpriteImage *SpriteImage_ctor(SpriteImage *self)
{
    self->prim = GS_PRIM_SPRITE;
    self->pixels = NULL;
    self->tex = NULL;
    self->packets = NULL;
    self->height = 0;
    self->width = 0;
    self->scaleY = 1.0f;
    self->scaleX = 1.0f;
    self->v0 = 0.0f;
    self->u0 = 0.0f;
    self->v1 = 1.0f;
    self->u1 = 1.0f;
    self->depth = 0;
    self->alpha = 0xff;
    BIT_OF(self->flags, 0, 0) = 1;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 0;
    self->rgba[0] = self->rgba[1] = self->rgba[2] = self->rgba[3] = 0x80808080;
    self->cbp = 0;
    self->cpsm = 0;
    self->csm = 0;
    self->csa = 0;
    self->cld = 0;
    self->blend = 1;
    self->bpp = 0x20;
    self->psm = 0;
    self->blendA = 0;
    self->blendB = 1;
    self->blendC = 0;
    self->blendD = 1;
    self->blendFix = 0x80;
    return self;
}

/* 0x002ce8c0 (100 B) */
SpriteImage *SpriteImage_dtor(SpriteImage *self, short flag)
{
    if (self != NULL) {
        if (self->packets != NULL) {
            PacketBuffer_dtor(self->packets, 1);
            self->packets = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the levels of a size: its whole log2 (inlined) */
static inline s32 Sprite_Log2(s32 v)
{
    s32 n = 0;

    for (v >>= 1; v != 0; v >>= 1)
        n++;
    return n;
}

/* 0x002ce930 (248 B) TEX0's TW and TH: log2 of the width and height,
   rounded up - as the original has it, the log taken modulo 2 to its power
   (always itself), so any log but 0 is one more */
void SpriteImage_ComputeLevels(SpriteImage *self)
{
    self->tw = Sprite_Log2(self->width);
    self->th = Sprite_Log2(self->height);
    if (self->tw % (s32)ldexp(1.0, self->tw) != 0)
        self->tw++;
    if (self->th % (s32)ldexp(1.0, self->th) != 0)
        self->th++;
}

/* 0x002cea30 (128 B) the image, unscaled, opaque, at depth 0; its packet
   made the first time */
void SpriteImage_Init(SpriteImage *self, u8 *pixels, s32 width, s32 height)
{
    void *pb;

    self->pixels = pixels;
    self->width = width;
    self->height = height;
    SpriteImage_ComputeLevels(self);
    self->scaleY = 1.0f;
    self->scaleX = 1.0f;
    self->alpha = 0xff;
    self->depth = 0;
    if (self->packets == NULL) {
        pb = Mem_New(0x20, kFile, 0x58);
        if (pb != NULL)
            pb = (__typeof__(pb))PacketBuffer_ctor(pb, 0x19, 1);
        self->packets = (__typeof__(self->packets))pb;
    }
}

/* 0x002ceab0 (56 B) the image uploaded (when it has one) and drawn */
void SpriteImage_Update(SpriteImage *self)
{
    if (self->pixels != NULL)
        SpriteImage_Upload(self);
    SpriteImage_Draw(self);
}

/* 0x002ceaf0 (236 B) the image to SPRITE_TBP, the DMA waited for before
   and after: a palettized one from its texture (its CLUT to SPRITE_CBP),
   else the pixels through the texture cache's transfer */
void SpriteImage_Upload(SpriteImage *self)
{
    TexLevel *lv;

    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    if (self->psm == GS_PSMT8 || self->psm == GS_PSMT4) {
        self->cbp = SPRITE_CBP;
        lv = PSXTexMap_GetImage(self->tex);
        TextureTransfer_Send(PSXTexMap_PrepareTransfer(self->tex, SPRITE_TBP, SPRITE_CBP, lv,
                                                       lv->data),
                             1);
    } else {
        TextureTransfer_LoadImage(g_textureCache->readXfer, self->pixels, SPRITE_TBP, self->width,
                                  self->height, 0, 0, self->psm, self->bpp);
        TextureTransfer_Send(g_textureCache->readXfer, 1);
    }
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
}

/* the sprites' corners and A+D pairs: structs, not arrays (the
   original keeps the address of every field after the first in a register
   of its own) */
struct SpriteCorners { s32 x0, y0, x1, y1; };
struct SpriteAD { u64 data, reg; };

/* 0x002cebe0 (2840 B) the packet built and sent: the frame (alpha only),
   the test and the depth buffer (masked) set as the flags say, the
   primitive, the blend, the texture (when there is an image), then a
   sprite's two corners or a strip's four, the state put back after */
void SpriteImage_Draw(SpriteImage *self)
{
    s32 tbw, x1, y1, ox, oy;

    tbw = self->width >> 6;
    tbw = (tbw > 1) ? tbw : 1;
    FTOI_STORE_S(x1, ((float)self->x + self->scaleX * (float)self->width + 0.5f));
    FTOI_STORE_S(y1, ((float)self->y + self->scaleY * (float)self->height + 0.5f));
    SpriteCorners r = { self->x, self->y, x1, y1 };

    SPRITE_SCREEN_OFFSET(ox, oy);
    SpriteCorners s = { ox + r.x0 * 16, oy + r.y0 * 16, ox + r.x1 * 16, oy + r.y1 * 16 };

    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    if (BIT_OF(self->flags, 0, 2))
        PacketBuffer_AddAD(self->packets, SCE_GS_FRAME_1,
                           GS_SET_FRAME(PSXVideoCard_GetDrawFbp(g_videoCard), 10, g_videoCard->psm, 0xffffff));
    if (BIT_OF(self->flags, 0, 0))
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, GS_TEST_ALPHA_Z);
    else
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, GS_TEST_ALPHA);
    if (!BIT_OF(self->flags, 0, 1))
        PacketBuffer_AddAD(self->packets, SCE_GS_ZBUF_1,
                           (u64)(s64)PSXVideoCard_GetZbp(g_videoCard) |
                               (u64)(s64)PSXVideoCard_GetZpsm(g_videoCard) << 24 | 0x100000000ULL);
    if (self->prim == GS_PRIM_SPRITE)
        PacketBuffer_AddAD(self->packets, SCE_GS_PRIM,
                           (u64)self->blend << 6 | GS_PRIM_SPRITE_TEX);
    else if (self->prim == SPRITE_STRIP)
        PacketBuffer_AddAD(self->packets, SCE_GS_PRIM, (u64)self->blend << 6 | GS_PRIM_STRIP_TEX);
    PacketBuffer_AddAD(self->packets, SCE_GS_ALPHA_1,
                       (u64)self->blendA | (u64)self->blendB << 2 | (u64)self->blendC << 4 | (u64)self->blendD << 6 | (u64)self->blendFix << 32);
    if (self->pixels != NULL) {
        PacketBuffer_AddAD(self->packets, SCE_GS_TEX0_1,
                           (u64)self->psm << 20 | (SPRITE_TBP | (u64)(s64)tbw << 14) | (u64)(s64)self->tw << 26 | (u64)(s64)self->th << 30 | (u64)self->blend << 34 | (u64)(s64)self->cbp << 37 | (u64)(s64)self->cpsm << 51 | (u64)(s64)self->csm << 55 | (u64)(s64)self->csa << 56 | (u64)(s64)self->cld << 61);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEX1_1, GS_TEX1_SPRITE);
    }

    if (self->prim == GS_PRIM_SPRITE) {
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           (u64)(s64)(((s32)(self->u0 * (float)self->width) + 1) * 16) |
                               (u64)(s64)(((s32)(self->v0 * (float)self->height) + 1) * 16) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, SPRITE_RGBAQ(self->rgba[0], self->alpha));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2,
                           (u64)(s64)s.x0 | (u64)(s64)s.y0 << 16 | (u64)(s64)self->depth << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           (u64)(s64)((s32)(self->u1 * (float)self->width) << 4) |
                               (u64)(s64)((s32)(self->v1 * (float)self->height) << 4) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, SPRITE_RGBAQ(self->rgba[0], self->alpha));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2,
                           (u64)s.x1 | (u64)s.y1 << 16 | (u64)self->depth << 32);
    } else if (self->prim == SPRITE_STRIP) {
        /* (x0, y0), (x0, y1), (x1, y0), (x1, y1), each its corner's colour */
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           (u64)(s64)(((s32)(self->u0 * (float)self->width) + 1) * 16) |
                               (u64)(s64)(((s32)(self->v0 * (float)self->height) + 1) * 16) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, SPRITE_RGBAQ(self->rgba[0], ((s32)self->rgba[0] >> 24) & 0xff));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2,
                           (u64)(s64)s.x0 | (u64)(s64)s.y0 << 16 | (u64)(s64)self->depth << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           (u64)(s64)((s32)(self->u0 * (float)self->width) << 4) |
                               (u64)(s64)((s32)(self->v1 * (float)self->height) << 4) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, SPRITE_RGBAQ(self->rgba[1], ((s32)self->rgba[1] >> 24) & 0xff));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2,
                           (u64)(s64)s.x0 | (u64)(s64)s.y1 << 16 | (u64)(s64)self->depth << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           (u64)(s64)(((s32)(self->u1 * (float)self->width) + 1) * 16) |
                               (u64)(s64)(((s32)(self->v0 * (float)self->height) + 1) * 16) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, SPRITE_RGBAQ(self->rgba[2], ((s32)self->rgba[2] >> 24) & 0xff));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2,
                           (u64)(s64)s.x1 | (u64)(s64)s.y0 << 16 | (u64)(s64)self->depth << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           (u64)(s64)((s32)(self->u1 * (float)self->width) << 4) |
                               (u64)(s64)((s32)(self->v1 * (float)self->height) << 4) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, SPRITE_RGBAQ(self->rgba[3], ((s32)self->rgba[3] >> 24) & 0xff));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2,
                           (u64)(s64)s.x1 | (u64)(s64)s.y1 << 16 | (u64)(s64)self->depth << 32);
    }

    if (!BIT_OF(self->flags, 0, 0))
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, GS_TEST_ALPHA_Z);
    if (!BIT_OF(self->flags, 0, 1))
        PacketBuffer_AddAD(self->packets, SCE_GS_ZBUF_1,
                           (u64)(s64)PSXVideoCard_GetZbp(g_videoCard) |
                               (u64)(s64)PSXVideoCard_GetZpsm(g_videoCard) << 24);
    if (BIT_OF(self->flags, 0, 2))
        PacketBuffer_AddAD(self->packets, SCE_GS_FRAME_1,
                           GS_SET_FRAME(PSXVideoCard_GetDrawFbp(g_videoCard), 10, g_videoCard->psm, 0));
    PacketBuffer_Close(self->packets);
    PacketBuffer_Send(self->packets, 1, 1);
}

/* 0x002cf700 (128 B) a white sprite, opaque, of the whole texture */
SpriteTweak *SpriteTweak_ctor(SpriteTweak *self)
{
    PSXRenderQueueTweak_ctor(&self->base);
    self->base.vptr = SPRITE_TWEAK_VTABLE;
    self->height = 0;
    self->width = 0;
    self->scaleY = 1.0f;
    self->scaleX = 1.0f;
    self->v0 = 0.0f;
    self->u0 = 0.0f;
    self->v1 = 1.0f;
    self->u1 = 1.0f;
    self->depth = 0;
    self->alpha = 0xff;
    self->rgba[0] = self->rgba[1] = self->rgba[2] = self->rgba[3] = 0x80808080;
    self->sampleDepth = 0;
    return self;
}

/* 0x002cf780 (16 B) vtable slot 1: PSXRenderQueueTweak's */
void SpriteTweak_Init(SpriteTweak *self, const char *name)
{
    PSXRenderQueueTweak_Init(&self->base, name);
}

/* 0x002cf790 (56 B) */
void SpriteTweak_SetColor(SpriteTweak *self, s32 corner, u32 r, u32 g, u32 b, u32 a)
{
    self->rgba[corner] = (a & 0xff) << 24 | (r & 0xff) << 16 | (g & 0xff) << 8 | (b & 0xff);
}

/* 0x002cf7d0 (12 B) */
void SpriteTweak_SetSize(SpriteTweak *self, s32 w, s32 h)
{
    self->width = w;
    self->height = h;
}

/* 0x002cf7e0 (12 B) */
void SpriteTweak_SetScale(SpriteTweak *self, float scale)
{
    self->scaleX = scale;
    self->scaleY = scale;
}

/* 0x002cf7f0 (12 B) */
void SpriteTweak_SetPosition(SpriteTweak *self, s32 x, s32 y)
{
    self->x = x;
    self->y = y;
}



/* 0x002cf800 (100 B) the sprite's and the corners' alpha */
void SpriteTweak_SetAlpha(SpriteTweak *self, s32 a)
{
    u32 top, m;

    self->alpha = (u8)a;
    self->rgba[0] = (top = (u32)(u8)a << 24) | (m = self->rgba[0] & 0xffffff);
    self->rgba[1] = top | (self->rgba[1] & 0xffffff);
    self->rgba[2] = top | (self->rgba[2] & 0xffffff);
    self->rgba[3] = top | (self->rgba[3] & 0xffffff);
}

/* 0x002cf870 (8 B) */
void SpriteTweak_SetDepth(SpriteTweak *self, s32 z)
{
    self->depth = z;
}

/* 0x002cf880 (8 B) */
s32 SpriteTweak_Width(SpriteTweak *self)
{
    return self->width;
}

/* 0x002cf890 (8 B) */
s32 SpriteTweak_Height(SpriteTweak *self)
{
    return self->height;
}

/* 0x002cf8a0 (8 B) */
float SpriteTweak_ScaleX(SpriteTweak *self)
{
    return self->scaleX;
}

/* 0x002cf8b0 (8 B) */
float SpriteTweak_ScaleY(SpriteTweak *self)
{
    return self->scaleY;
}

/* 0x002cf8c0 (2300 B) the list rebuilt: with an occlusion flare (its
   geometry's material's first shader's prologue's) the size its width,
   the scale its largest, the alpha scaled by its largest (at least 0x50)
   over 0x80, its sample moved to the centre (kept on the screen) and its
   first halving after it; then the sprite clamped to the GS's range,
   textured, with its first corner's colour, as a GIF packet of A+D pairs
   kicked by MSCAL 0; the cache flushed when flush */
void SpriteTweak_Build(SpriteTweak *self, int flush)
{
    PSXRenderPrologue *prologue = NULL;
    PSXSurfaceMaterial *m;
    OcclusionFlare *flare;
    u32 idx;
    s32 x1, y1, ox, oy, cx, cy, px, py, half, a, maxA;
    OcclusionFlare *f;
    SpriteAD ad;

    if (self->base.geometry != NULL &&
        (m = (PSXSurfaceMaterial *)g_materialTable->entries[self->base.geometry->materialId].object) !=
            NULL &&
        (idx = (u32)m->shaderIndex[0], (u32)g_surfaceShaderList->count >= idx) &&
        g_surfaceShaderList->instances[idx] != NULL &&
        g_surfaceShaderList->instances[idx]->prologue != NULL)
        prologue = g_surfaceShaderList->instances[idx]->prologue;
    if (prologue != NULL && (flare = prologue->flare) != NULL) {
        self->width = self->height = flare->width;
        self->scaleX = self->scaleY = flare->maxScale;
        /* 0x004a9180: a guarded local (initialised the first time through) */
        static s32 s_minAlpha = (s32)80.0f;

        maxA = flare->maxAlpha;
        maxA = (s_minAlpha < maxA) ? maxA : s_minAlpha;
        a = (s32)(self->alpha * maxA) >> 7;
        a = (a < 0xff) ? a : 0xff;
        if (0 > a)
            a = 0;
        self->alpha = (u8)a;
    }

    FTOI_STORE_S(x1, ((float)self->x + self->scaleX * (float)self->width + 0.5f));
    FTOI_STORE_S(y1, ((float)self->y + self->scaleY * (float)self->height + 0.5f));
    SpriteCorners r = { self->x, self->y, x1, y1 };

    SPRITE_SCREEN_OFFSET(ox, oy);
    SpriteCorners s = { ox + r.x0 * 16, oy + r.y0 * 16, ox + r.x1 * 16, oy + r.y1 * 16 };

    if (prologue != NULL && (f = prologue->flare) != NULL) {
        half = f->sampleSize >> 1;
        px = ((s.x1 + s.x0) >> 4) / 2;
        cx = px;
        py = ((s.y1 + s.y0) >> 4) / 2;
        cy = py;
        if (px < half + 0x6c0)
            px = half + 0x6c0;
        if (0x940 - half < px)
            px = 0x940 - half;
        if (py < half + 0x720)
            py = half + 0x720;
        if (0x8e0 - half < py)
            py = 0x8e0 - half;
        PSXOcclusionFlare_SetSample(f->packets[0], px, py, cx, cy, self->sampleDepth, half,
                                    (s64)PSXVideoCard_GetDrawFbp(g_videoCard));
        PSXOcclusionFlare_SetHalving(f->packets[1], (px - 0x6c0) - half, (py - 0x720) - half,
                                     half * 2, half * 2, 0, 0x20, 0x20, 0x20);
    }
    s.x0 = (s.x0 < 1) ? 1 : s.x0;
    s.y0 = (s.y0 < 1) ? 1 : s.y0;
    {
        s32 t = s.x1;

        if (0xfff0 < t)
            t = 0xfff0;
        s.x1 = t;
    }
    s.y1 = (0xfff0 < s.y1) ? 0xfff0 : s.y1;

    DmaRenderItem_Init(self->base.list, 1, 0x80);
    DmaRenderItem_AddWord(self->base.list, VIF_FLUSH);
    DmaRenderItem_AddWord(self->base.list, VIF_BASE(0));
    DmaRenderItem_AddWord(self->base.list, VIF_OFFSET(0));
    DmaRenderItem_BeginBlock(self->base.list, 800, 0xc);
    GifTag tag;

    GIFTAG_CLEAR(&tag);
    tag.FLG = GIF_PACKED;
    tag.EOP = 1;
    tag.NREG = 8;
    tag.NLOOP = 1;
    tag.REGS0 = GIF_REG_AD;
    tag.REGS1 = GIF_REG_AD;
    tag.REGS2 = GIF_REG_AD;
    tag.REGS3 = GIF_REG_AD;
    tag.REGS4 = GIF_REG_AD;
    tag.REGS5 = GIF_REG_AD;
    tag.REGS6 = GIF_REG_AD;
    tag.REGS7 = GIF_REG_AD;
    tag.REGS8 = GIF_REG_AD;
    tag.REGS9 = GIF_REG_AD;
    tag.REGS10 = GIF_REG_AD;
    tag.REGS11 = GIF_REG_AD;
    tag.REGS12 = GIF_REG_AD;
    tag.REGS13 = GIF_REG_AD;
    DmaRenderItem_AddQword(self->base.list, &tag);
    ad.data = 0;
    ad.reg = SCE_GS_TEXFLUSH;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = 0x11e;                                          /* SPRITE, IIP, TME, FST */
    ad.reg = SCE_GS_PRIM;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = (u64)(s64)(((s32)(self->u0 * (float)self->width) + 1) * 16) |
            (u64)(s64)(((s32)(self->v0 * (float)self->height) + 1) * 16) << 16;
    ad.reg = SCE_GS_UV;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = SPRITE_RGBAQ(self->rgba[0], self->alpha);
    ad.reg = SCE_GS_RGBAQ;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = (u64)(s64)s.x0 | (u64)(s64)s.y0 << 16 | (u64)(s64)self->depth << 32;
    ad.reg = SCE_GS_XYZ2;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = (u64)(s64)((s32)(self->u1 * (float)self->width) << 4) |
            (u64)(s64)((s32)(self->v1 * (float)self->height) << 4) << 16;
    ad.reg = SCE_GS_UV;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = SPRITE_RGBAQ(self->rgba[0], self->alpha);
    ad.reg = SCE_GS_RGBAQ;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    ad.data = (u64)s.x1 | (u64)s.y1 << 16 | (u64)self->depth << 32;
    ad.reg = SCE_GS_XYZ2;
    DmaRenderItem_AddAD(self->base.list, &ad.data);
    DmaRenderItem_EndBlock(self->base.list);
    DmaRenderItem_AddWord(self->base.list, VIF_MSCAL(0));
    DmaRenderItem_Close(self->base.list);
    if (flush != 0)
        iFlushCache(0);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *PSXRenderQueueTweak_typeinfo[2] = { "PSXRenderQueueTweak", 0 }; /* 0x00439438 */
static const void *SpriteTweak_typeinfo_bases[] = {          /* 0x00439440 */
    (void *)PSXRenderQueueTweak_typeinfo, 0, 0, 0,
};
static const void *SpriteTweak_typeinfo[2] = { "SpriteTweak", SpriteTweak_typeinfo_bases };         /* 0x00439450 */
void *SpriteTweak_vtable[] = {                /* 0x0045e4d0 */
    (void *)SpriteTweak_typeinfo, 0, (void *)SpriteTweak_dtor, (void *)SpriteTweak_Init,
};

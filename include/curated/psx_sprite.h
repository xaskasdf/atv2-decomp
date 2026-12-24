/* psx_sprite.h - the screen sprites (TU PSXSprite.cpp, 0x2ce7d0-0x2d01bf),
 * for the curated TUs: SpriteImage, an image in memory (or a palettized
 * texture) uploaded to a fixed spot in VRAM and drawn straight to the
 * frame with a packet of its own (the lens drops of curated/screen_rain.h),
 * and SpriteTweak, a sprite queued with the surfaces as a VU1 list of its
 * own (a PSXRenderQueueTweak) that can sample the occlusion flare at its
 * centre (the sun's glare, curated/scene.h).
 */
#ifndef CURATED_PSX_SPRITE_H
#define CURATED_PSX_SPRITE_H

#include "curated/psx_render.h"         /* PSXRenderQueueTweak, DmaRenderItem */

struct PSXTexMap;

/* a sprite of an image in memory (no vtable, 0x78 B) */
typedef struct SpriteImage {
    u8          prim;               /* +0x00 GS_PRIM_SPRITE, or SPRITE_STRIP (a colour a
                                       corner) */
    u8          pad01[3];
    s32         x;                  /* +0x04 its corner on the screen */
    s32         y;                  /* +0x08 */
    s32         width;              /* +0x0c */
    s32         height;             /* +0x10 */
    float       scaleX;             /* +0x14 */
    float       scaleY;             /* +0x18 */
    float       u0;                 /* +0x1c the image's part drawn (0 .. 1) */
    float       u1;                 /* +0x20 */
    float       v0;                 /* +0x24 */
    float       v1;                 /* +0x28 */
    u8          blendA;             /* +0x2c ALPHA.A (0 the source) */
    u8          blendB;             /* +0x2d ALPHA.B (1 the frame) */
    u8          blendC;             /* +0x2e ALPHA.C (0 the source's alpha) */
    u8          blendD;             /* +0x2f ALPHA.D (1 the frame) */
    u8          blendFix;           /* +0x30 ALPHA.FIX (0x80) */
    u8          pad31[3];
    s32         depth;              /* +0x34 its z */
    u8         *pixels;             /* +0x38 the image (none: drawn untextured) */
    struct PSXTexMap *tex;          /* +0x3c a palettized image's texture */
    void       *packets;            /* +0x40 a PacketBuffer (0x20 B, 0x19 qwords), made by Init */
    u8          alpha;              /* +0x44 a sprite's (a strip's are the corners') */
    u8          pad45[3];
    u32         rgba[4];            /* +0x48 the corners' (0xAARRGGBB; a sprite's the first) */
    s32         tw;                 /* +0x58 TEX0.TW (see ComputeLevels) */
    s32         th;                 /* +0x5c TEX0.TH */
    s32         cbp;                /* +0x60 TEX0.CBP (SPRITE_CBP when palettized) */
    s32         cpsm;               /* +0x64 TEX0.CPSM */
    s32         csm;                /* +0x68 TEX0.CSM */
    s32         csa;                /* +0x6c TEX0.CSA */
    s32         cld;                /* +0x70 TEX0.CLD */
    u8          blend;              /* +0x74 PRIM.ABE and TEX0.TCC (1) */
    u8          bpp;                /* +0x75 the upload's bits a pixel (32) */
    u8          psm;                /* +0x76 the image's pixel format */
    u8          flags;              /* +0x77 SIF_* */
} SpriteImage;

#define SPRITE_STRIP            4       /* GS TRISTRIP: the four corners, gouraud */

#define SIF_ZTEST               0x01    /* depth tested (else only the alpha, the test
                                           put back after) */
#define SIF_ZWRITE              0x02    /* depth written (else ZBUF masked, then unmasked) */
#define SIF_ALPHA_ONLY          0x04    /* only the frame's alpha written (FBMSK, then
                                           unmasked) */

#define SPRITE_TBP              0x37f6  /* the image's VRAM block */
#define SPRITE_CBP              0x3aa0  /* a palettized image's CLUT's */

SpriteImage *SpriteImage_ctor(SpriteImage *self);                               /* 0x002ce7d0 */
SpriteImage *SpriteImage_dtor(SpriteImage *self, short flag);                   /* 0x002ce8c0 */
void  SpriteImage_ComputeLevels(SpriteImage *self);                             /* 0x002ce930 */
void  SpriteImage_Init(SpriteImage *self, u8 *pixels, s32 width, s32 height);   /* 0x002cea30 */
void  SpriteImage_Update(SpriteImage *self);                                    /* 0x002ceab0 */
void  SpriteImage_Upload(SpriteImage *self);                                    /* 0x002ceaf0 */
void  SpriteImage_Draw(SpriteImage *self);                                      /* 0x002cebe0 */

/* SpriteTweak (vtable 0x45e4d0 : PSXRenderQueueTweak, 0x50 B): a screen
   sprite drawn as a VU1 list queued with the surfaces; its geometry's
   material's prologue's occlusion flare (when it has one) sets its size,
   scale and alpha and is sampled at its centre */
typedef struct SpriteTweak {
    PSXRenderQueueTweak base;       /* +0x00 slot 1: Init(texture) */
    s32         x;                  /* +0x0c its corner on the screen */
    s32         y;                  /* +0x10 */
    s32         width;              /* +0x14 */
    s32         height;             /* +0x18 */
    float       scaleX;             /* +0x1c */
    float       scaleY;             /* +0x20 */
    float       u0;                 /* +0x24 the texture's part drawn (0 .. 1) */
    float       u1;                 /* +0x28 */
    float       v0;                 /* +0x2c */
    float       v1;                 /* +0x30 */
    s32         depth;              /* +0x34 its z */
    u32         rgba[4];            /* +0x38 the corners' (0xAARRGGBB; drawn with the first) */
    u8          alpha;              /* +0x48 */
    u8          pad49[3];
    s32         sampleDepth;        /* +0x4c the z the flare's sample tests at */
} SpriteTweak;

SpriteTweak *SpriteTweak_ctor(SpriteTweak *self);                               /* 0x002cf700 */
void  SpriteTweak_Init(SpriteTweak *self, const char *name);                    /* 0x002cf780 */
void  SpriteTweak_SetColor(SpriteTweak *self, s32 corner, u32 r, u32 g, u32 b, u32 a); /* 0x002cf790 */
void  SpriteTweak_SetSize(SpriteTweak *self, s32 w, s32 h);                     /* 0x002cf7d0 */
void  SpriteTweak_SetScale(SpriteTweak *self, float scale);                     /* 0x002cf7e0 */
void  SpriteTweak_SetPosition(SpriteTweak *self, s32 x, s32 y);                 /* 0x002cf7f0 */
void  SpriteTweak_SetAlpha(SpriteTweak *self, s32 a);                           /* 0x002cf800 */
void  SpriteTweak_SetDepth(SpriteTweak *self, s32 z);                           /* 0x002cf870 */
s32   SpriteTweak_Width(SpriteTweak *self);                                     /* 0x002cf880 */
s32   SpriteTweak_Height(SpriteTweak *self);                                    /* 0x002cf890 */
float SpriteTweak_ScaleX(SpriteTweak *self);                                    /* 0x002cf8a0 */
float SpriteTweak_ScaleY(SpriteTweak *self);                                    /* 0x002cf8b0 */
void  SpriteTweak_Build(SpriteTweak *self, int flush);                          /* 0x002cf8c0 */
SpriteTweak *SpriteTweak_dtor(SpriteTweak *self, short flag);                   /* 0x0020dc70 (a weak
                                                                                   copy, sunflare.cpp) */

#endif /* CURATED_PSX_SPRITE_H */

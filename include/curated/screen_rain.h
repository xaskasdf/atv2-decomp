/* screen_rain.h - the rain on the lens (TU ScreenRain.cpp,
 * 0x218880-0x21adcf), for the curated TUs: ScreenRain, the drops running
 * down the screen (screen objects drawn with the 3D) and the drops on the
 * lens (the screen under them read back before the flip, bent by a mask,
 * drawn as sprites), made by QuadzillaScene in rain ("screenrain").
 */
#ifndef CURATED_SCREEN_RAIN_H
#define CURATED_SCREEN_RAIN_H

#include "curated/psx_render.h"         /* Vec4, GameObject */
#include "curated/vtables.h"
#include "curated/psx_video_card.h"     /* VideoPreFlipObject */
#include "curated/text_overlay.h"       /* PSXScreenObject */
#include "curated/psx_sprite.h"         /* SpriteImage */

struct PSXTexMap;

/* the drops are PSXScreenObjects (curated/text_overlay.h) */

/* a drop running down the screen (0x40 B): a three-point screen object,
   its tail a lighter shade */
typedef struct Droplet {
    PSXScreenObject *obj;              /* +0x00 "Droplet" */
    float       fall;               /* +0x04 the speed down the screen (10 .. 40) */
    float       trail;              /* +0x08 its tail's length (10 .. 60) */
    float       driftX;             /* +0x0c */
    float       driftY;             /* +0x10 */
    u8          pad14[0xc];
    Vec4        color;              /* +0x20 (204, 204, 204) */
    s32         offsetStart;        /* +0x30 "ColorOffsetStart": the colour's random range */
    s32         offsetEnd;          /* +0x34 "ColorOffsetEnd": the tail's offset */
    u8          pad38[8];
} Droplet;

/* a drop on the lens (0x88 B): the screen under it read back and bent */
typedef struct LensDrop {
    s32         x;                  /* +0x00 its centre */
    s32         y;                  /* +0x04 */
    s32         size;               /* +0x08 its side (16) */
    u8         *pixels;             /* +0x0c size * size RGBA (64-aligned) */
    SpriteImage sprite;             /* +0x10 */
} LensDrop;

/* ScreenRain (vtable 0x4577a0 : GameObject, VideoPreFlipObject at +0x30
   (0x457814); 0xc0 B) */
typedef struct ScreenRain {
    GameObject  base;               /* +0x00 */
    VideoPreFlipObject preFlip;     /* +0x30 */
    s32         maskCount;          /* +0x34 4 */
    u8        **masksAlpha;         /* +0x38 [maskCount] 16 x 16: the splat's alpha */
    u8        **masksLight;         /* +0x3c brightened */
    u8        **masksDark;          /* +0x40 darkened */
    u8          pad44[0xc];
    Vec4        lastCameraPos;      /* +0x50 */
    float       cameraMove;         /* +0x60 the camera's this frame */
    s32         field_64;           /* +0x64 */
    u8          pad68[8];
    Vec4        wind;               /* +0x70 (0.707, -0.707, 0) */
    s32         field_80;           /* +0x80 */
    s32         lensMax;            /* +0x84 "MaxLensDrops" */
    s32         lensCount;          /* +0x88 */
    s32         lensTarget;         /* +0x8c */
    s32         field_90;           /* +0x90 */
    s32         dropMax;            /* +0x94 "MaxWorldDrops" */
    s32         dropCount;          /* +0x98 */
    s32         dropTarget;         /* +0x9c */
    LensDrop   *lens;               /* +0xa0 new[lensMax] */
    Droplet    *drops;              /* +0xa4 new[dropMax] */
    struct PSXTexMap *maskTextures[4]; /* +0xa8 "<dir>drip", "drop", "ring", "splat" */
    u8          padb8[8];
} ScreenRain;

#define SCREENRAIN_VTABLE       (ScreenRain_vtable)
#define SCREENRAIN_VTABLE2      (ScreenRain_vtable_30)

extern s32   g_screenRainOff;           /* 0x004a75d0 */

Droplet *Droplet_ctor(Droplet *self);                                        /* 0x00218880 */
Droplet *Droplet_dtor(Droplet *self, short flag);                            /* 0x002188d0 */
void  Droplet_Init(Droplet *self, const Vec4 *color, s32 offsetStart, s32 offsetEnd); /* 0x00218940 */
void  Droplet_Reset(Droplet *self);                                           /* 0x00218ad0 */
LensDrop *LensDrop_ctor(LensDrop *self);                                     /* 0x00218fd0 */
LensDrop *LensDrop_dtor(LensDrop *self, short flag);                         /* 0x00219000 */
void  LensDrop_Init(LensDrop *self, s32 size);                                /* 0x00219070 */
void  LensDrop_SetPos(LensDrop *self, s32 x, s32 y);                          /* 0x002190f0 */
void  LensDrop_Bend(LensDrop *self, const u8 *alpha, const u8 *light, const u8 *dark); /* 0x00219100 */
void  LensDrop_Place(LensDrop *self);                                         /* 0x00219290 */
ScreenRain *ScreenRain_ctor(ScreenRain *self, int active);                      /* 0x00219300 */
ScreenRain *ScreenRain_dtor(ScreenRain *self, short flag);                      /* 0x00219430 */
ScreenRain *ScreenRain_Init(ScreenRain *self, s32 lensDrops, s32 worldDrops,
                            const Vec4 *color, s32 offsetStart, s32 offsetEnd); /* 0x00219650 */
int   ScreenRain_LoadMask(ScreenRain *self, s32 i, const char *path);          /* 0x00219920 */
int   ScreenRain_MakeMask(ScreenRain *self, s32 i);                            /* 0x00219b50 */
int   ScreenRain_Tick(ScreenRain *self, float dt);                             /* 0x00219da0 */
int   ScreenRain_Render3D(ScreenRain *self);                                   /* 0x0021a420 */
int   ScreenRain_PreFlip(ScreenRain *self);                                    /* 0x0021ac10 */
int   ScreenRain_PreFlipThunk(VideoPreFlipObject *preFlip);                    /* 0x0021adb0 */
ScreenRain *ScreenRain_DtorThunk(VideoPreFlipObject *preFlip, short flag);     /* 0x0021adc0 */

#endif /* CURATED_SCREEN_RAIN_H */

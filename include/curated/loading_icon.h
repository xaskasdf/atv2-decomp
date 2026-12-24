/* loading_icon.h - the loading screen's animated icon, for the curated
 * TUs: LoadingIcon (in TU Localization.cpp, 0x1d2700-0x1d279f; vtable
 * 0x455340) and PSXLoadingIcon (TU PSXLoadingIcon.cpp, 0x30fcd0-
 * 0x31308f; vtable 0x45fab0). An icon is a set of frames ("frame<nn>.pst"
 * of an .lsi archive, uploaded to VRAM once) and animations
 * ("icon_info.ini"): sprites cycling the frames, moving, sizing and
 * fading, each way or to and fro. A GS packet draws them over the screen
 * (a copy of the frame drawn first, RefreshDisplay); at each vertical
 * blank an interrupt handler steps them and sends it again, so the icon
 * moves while the game loads.
 */
#ifndef CURATED_LOADING_ICON_H
#define CURATED_LOADING_ICON_H

#include "types.h"
#include "curated/vtables.h"

struct PSXTexMap;

/* a frame (0x14 B): its texture in VRAM */
typedef struct IconFrame {
    struct PSXTexMap *tex;          /* +0x00 (released after the upload when Load says so) */
    s16         tbp;                /* +0x04 its blocks, from 0x3480 on */
    s16         cbp;                /* +0x06 its CLUT's (4 blocks, palettized), else 0 */
    s16         width;              /* +0x08 */
    s16         height;             /* +0x0a */
    s16         tw;                 /* +0x0c TEX0.TW */
    s16         th;                 /* +0x0e TEX0.TH */
    u8          psm;                /* +0x10 PSMT8, PSMT4, PSMCT16 or PSMCT32 */
    u8          pad11[3];
} IconFrame;

/* an animation (0x88 B; section "Animation<n>"): a sprite whose frame,
   position, size and opacity each go from one end of a range to the
   other at a step a vertical blank (Start/End<x> give the range, the
   way and the start; <x>Time the steps) */
typedef struct IconAnim {
    char       *refName;            /* +0x00 "ReferenceName" (NULL for "none") */
    s16         frame0;             /* +0x04 the frames' range, from 0 */
    s16         frame1;             /* +0x06 */
    s16         x0;                 /* +0x08 the positions' (the sprite's center) */
    s16         y0;                 /* +0x0a */
    s16         x1;                 /* +0x0c */
    s16         y1;                 /* +0x0e */
    s16         w0;                 /* +0x10 the sizes' (32) */
    s16         h0;                 /* +0x12 */
    s16         w1;                 /* +0x14 */
    s16         h1;                 /* +0x16 */
    float       alpha0;             /* +0x18 the opacities' (0 .. 1; times 64 or 128 once built) */
    float       alpha1;             /* +0x1c */
    u8          flags;              /* +0x20 ICONF_* */
    u8          dirs;               /* +0x21 ICONC_*: the channels going back; ICON_BLEND */
    u8          pad22[6];
    u64         alphaReg;           /* +0x28 ALPHA_1 ("InputColorA" .. "FixedAlphaValue") */
    s16         done;               /* +0x30 ICONC_*: the channels stopped (0x3f: all) */
    u8          pad32[2];
    float       frameStep;          /* +0x34 per vertical blank */
    float       xStep;              /* +0x38 */
    float       yStep;              /* +0x3c */
    float       wStep;              /* +0x40 */
    float       hStep;              /* +0x44 */
    float       alphaStep;          /* +0x48 */
    float       frame;              /* +0x4c */
    float       x;                  /* +0x50 */
    float       y;                  /* +0x54 */
    float       w;                  /* +0x58 */
    float       h;                  /* +0x5c */
    float       alpha;              /* +0x60 */
    u8          pad64[4];
    u64         tex0;               /* +0x68 TEX0_1 of its first frame */
    u64        *tex0Slot;           /* +0x70 the packet's A+D data it rewrites: TEX0_1 */
    u64        *xyz0Slot;           /* +0x74 XYZ2, top left */
    u64        *xyz1Slot;           /* +0x78 XYZ2, bottom right */
    u64        *rgbaSlot;           /* +0x7c RGBAQ */
    u64        *uv0Slot;            /* +0x80 UV */
    u64        *uv1Slot;            /* +0x84 UV */
} IconAnim;

/* IconAnim.flags */
#define ICONF_LOOP_FRAMES       0x01    /* "LoopAnimation" (else it stops at the end) */
#define ICONF_LOOP_MOVE         0x02    /* "LoopMovement" */
#define ICONF_LOOP_SIZE         0x04    /* "LoopSizing" */
#define ICONF_LOOP_ALPHA        0x08    /* "LoopOpacity" */
#define ICONF_REV_FRAMES        0x10    /* "ReversableAnimation": a loop turns round */
#define ICONF_REV_MOVE          0x20    /* "ReversableMovement" */
#define ICONF_REV_SIZE          0x40    /* "ReversableSizing" */
#define ICONF_REV_ALPHA         0x80    /* "ReversableOpacity" */

/* the channels (IconAnim.dirs, IconAnim.done) */
#define ICONC_FRAME             0x01
#define ICONC_X                 0x02
#define ICONC_Y                 0x04
#define ICONC_W                 0x08
#define ICONC_H                 0x10
#define ICONC_ALPHA             0x20
#define ICON_BLEND              0x40    /* dirs: "AlphaBlendingOn" */

/* LoadingIcon (vtable 0x455340, 0x1c B; its slots 2-6 pure) */
typedef struct LoadingIcon {
    s32         frameCount;         /* +0x00 "NumberOfFrames" */
    s32         animCount;          /* +0x04 "NumberOfAnimations" */
    u8          refresh;            /* +0x08 (1) "RefreshDisplay": the frame drawn copied under
                                       the icon */
    u8          pad09[3];
    IconAnim   *anims;              /* +0x0c new[animCount] */
    IconFrame  *frames;             /* +0x10 [frameCount] */
    s32         running;            /* +0x14 Start .. Stop */
    void      **vptr;               /* +0x18 */
} LoadingIcon;

/* LoadingIcon vtable slots (byte offsets from the vptr) */
#define LICON_SLOT_0            0x08    /* 0 empty */
#define LICON_SLOT_UPLOAD       0x0c    /* 1 the frames to VRAM, the packet built */
#define LICON_SLOT_SET_POSITION 0x10    /* 2 (name, x, y) */
#define LICON_SLOT_SET_SIZE     0x14    /* 3 (name, w, h) */
#define LICON_SLOT_SET_OPACITY  0x18    /* 4 (name, alpha) */
#define LICON_SLOT_START        0x1c    /* 5 animated at each vertical blank */
#define LICON_SLOT_STOP         0x20    /* 6 */

#define LOADINGICON_VTABLE      (LoadingIcon_vtable)

LoadingIcon *LoadingIcon_ctor(LoadingIcon *self);                               /* 0x001d2700 */
LoadingIcon *LoadingIcon_dtor(LoadingIcon *self, short flag);                   /* 0x001d2730 */
void  LoadingIcon_Slot0(LoadingIcon *self);                                     /* 0x001d2780 */
void  LoadingIcon_Slot1(LoadingIcon *self);                                     /* 0x001d2790 */

/* PSXLoadingIcon (vtable 0x45fab0 : LoadingIcon, 0x20 B) */
typedef struct PSXLoadingIcon {
    LoadingIcon base;               /* +0x00 */
    void       *packets;            /* +0x1c a PacketBuffer: the screen's copy and the sprites */
} PSXLoadingIcon;

int   PSXLoadingIcon_VblankHandler(int cause);                                  /* 0x0030fcd0 */
PSXLoadingIcon *PSXLoadingIcon_ctor(PSXLoadingIcon *self);                      /* 0x0030feb0 */
PSXLoadingIcon *PSXLoadingIcon_dtor(PSXLoadingIcon *self, short flag);          /* 0x0030fef0 */
IconAnim *IconAnim_dtor(IconAnim *self, short flag);                            /* 0x00310030 */
void  PSXLoadingIcon_Load(PSXLoadingIcon *self, const char *name, s32 freeTextures,
                          s32 start);                                           /* 0x00310090 */
void  PSXLoadingIcon_Upload(PSXLoadingIcon *self);                              /* 0x00310420 */
void  PSXLoadingIcon_BuildPacket(PSXLoadingIcon *self);                         /* 0x00310510 */
int   PSXLoadingIcon_ReadInfo(PSXLoadingIcon *self);                            /* 0x00310db0 */
IconAnim *IconAnim_ctor(IconAnim *self);                                        /* 0x003119c0 */
void  PSXLoadingIcon_Start(PSXLoadingIcon *self);                               /* 0x003119d0 */
void  PSXLoadingIcon_Stop(PSXLoadingIcon *self);                                /* 0x00311a10 */
void  PSXLoadingIcon_SetPosition(PSXLoadingIcon *self, const char *name, s32 x,
                                 s32 y);                                        /* 0x00311a50 */
void  PSXLoadingIcon_SetSize(PSXLoadingIcon *self, const char *name, s32 w, s32 h); /* 0x00311b70 */
void  PSXLoadingIcon_SetOpacity(PSXLoadingIcon *self, const char *name, s32 alpha); /* 0x00311c90 */
void  PSXLoadingIcon_Animate(PSXLoadingIcon *self);                             /* 0x00311d90 */
void  PSXLoadingIcon_SetTiming(PSXLoadingIcon *self, s32 anim, float frameTime, float moveTime,
                               float sizeTime, float alphaTime);                /* 0x00312d00 */

#endif /* CURATED_LOADING_ICON_H */

/* psx_video_card.h - VideoCard (TU VideoCard.cpp) and PSXVideoCard (TU
 * PSXVideoCard.cpp), the display: video modes, frame buffers, VSync, for
 * the curated TUs. g_videoCard (psx_render.h) is the PSXVideoCard.
 */
#ifndef CURATED_PSX_VIDEO_CARD_H
#define CURATED_PSX_VIDEO_CARD_H

#include "curated/game_object.h"              /* ContainerList */

/* VideoCard (vtable 0x453160, no base, 0x40 B) */
typedef struct VideoCard {
    s32         bpp;                /* +0x00 of the mode set (32 at first) */
    s32         field_4;            /* +0x04 */
    s32         frame;              /* +0x08 slot 3's result */
    s32         field_c;            /* +0x0c */
    s32         field_10;           /* +0x10 2; 1 after 0x0016da40 */
    s32         field_14;           /* +0x14 2 */
    s32         width;              /* +0x18 of the frame buffers */
    s32         height;             /* +0x1c */
    s32         vramSize;           /* +0x20 0x400000 (PSXVideoCard_Init) */
    s32         field_24;           /* +0x24 */
    ContainerList preFlip;          /* +0x28 VideoPreFlipObject * */
    void      **vptr;               /* +0x3c */
} VideoCard;

/* VideoPreFlipObject (vtable 0x453190): joins the video card's list while
   it lives */
typedef struct VideoPreFlipObject {
    void      **vptr;               /* +0x0 slot 1 (pure): before the flip */
} VideoPreFlipObject;

/* a display mode of the PSXVideoCard (0x14 B) */
typedef struct VideoMode {
    s32         width;              /* +0x00 256, 320, 384, 512 or 640 */
    s32         height;             /* +0x04 448 */
    s32         bpp;                /* +0x08 32 or 16 */
    s32         vramLeft;           /* +0x0c 4 MB less three frame buffers */
    s32         field_10;           /* +0x10 0 */
} VideoMode;

/* PSXVideoCard (vtable 0x452d20 : VideoCard, 0x330 B) */
typedef struct PSXVideoCard {
    VideoCard   base;               /* +0x000 */
    s32         modeCount;          /* +0x040 10 */
    s32         modeIndex;          /* +0x044 the mode set (4 at first) */
    VideoMode  *modes;              /* +0x048 */
    s32         displayBuffer;      /* +0x04c the frame buffer shown (frameCount & 1, 1 at
                                       first, passed on as a short); drawing goes to the other */
    s32         frameCount;         /* +0x050 flips so far */
    s32         viewRect[4];        /* +0x054 x0, y0, x1, y1: 0, 0, width, height */
    s32         psm;                /* +0x064 the frame buffers' pixel format */
    s32         zpsm;               /* +0x068 0x31 */
    s32         zmask;              /* +0x06c 0xffffff (0xffff at 16 bits): the depth range */
    s32         fpsFrame;           /* +0x070 frameCount when fps was last worked out */
    float       fpsTime;            /* +0x074 ms since then */
    float       lastFlipMs;         /* +0x078 */
    float       flipMs;             /* +0x07c the time of the last flip (ms) */
    float       fps;                /* +0x080 frames per second, over about a second */
    float       flipFps;            /* +0x084 1000 / the last frame's ms, before the VSync wait */
    float       frameFps;           /* +0x088 the same, after it */
    s32         displayX;           /* +0x08c the display offset in use */
    s32         displayY;           /* +0x090 */
    s32         tvOffsetX;          /* +0x094 the NTSC display offset, -50 .. 50 */
    s32         tvOffsetY;          /* +0x098 */
    s32         dtvOffsetX;         /* +0x09c the 480p one, -200 .. 200 (-163) */
    s32         dtvOffsetY;         /* +0x0a0 (480p takes tvOffsetY, kept here) */
    void       *packetBuffer;       /* +0x0a4 (0x20 B, 0x00187270) */
    u8          padA8[0x238];
    s32         magh;               /* +0x2e0 the horizontal pixel magnification of the mode */
    u8          pad2e4[0x10];
    s32         field_2f4;          /* +0x2f4 */
    s32         xyOffsetX;          /* +0x2f8 XYOFFSET: (0x800 - width / 2) * 16 */
    s32         xyOffsetY;          /* +0x2fc */
    s32         zbp;                /* +0x300 the Z buffer's page, after both frame buffers */
    s32         fbp1;               /* +0x304 the second frame buffer's page (the first is 0) */
    s16         interlace;          /* +0x308 */
    u8          pad30a[2];
    s32         ntsc;               /* +0x30c 1: NTSC, 0: 480p */
    s16         ffmode;             /* +0x310 FIELD (0) or FRAME */
    u8          field_312;          /* +0x312 */
    u8          field_313;          /* +0x313 */
    u8          field_314;          /* +0x314 0x7f */
    u8          flags315;           /* +0x315 bit 0: PMODE written (set by the ctor); bit 1:
                                       Z writes masked; bit 2: circuit 2 only, at pmodeAlpha */
    u8          pad316[2];
    s32         pmodeAlpha;         /* +0x318 0x80 */
    u8          flags31c;           /* +0x31c bit 0: faded out (Flip blacks each frame); bit 1:
                                       FadeIn (fadeInMs) at the next flip */
    u8          pad31d[3];
    s32         fadeInMs;           /* +0x320 500 */
    s32         customTarget;       /* +0x324 SetDrawTarget: drawing goes to fbp1 */
    u8          pad328[8];
} PSXVideoCard;

/* VideoCard vtable slots (byte offsets) */
#define VC_SLOT_SHUTDOWN        0x0c    /* 1 */
#define VC_SLOT_SET_MODE        0x10    /* 2 (w, h, bpp, ...) */
#define VC_SLOT_FADE_OUT        0x20    /* 6 (this, ms) */
#define VC_SLOT_FADE_IN         0x24    /* 7 (this, ms) */

/* what PSXVideoCard_Clear clears */
#define VC_CLEAR_COLOR          1
#define VC_CLEAR_Z              2
#define VC_CLEAR_ALL            3

#endif /* CURATED_PSX_VIDEO_CARD_H */

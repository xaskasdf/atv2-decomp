/* media_control.h - MediaControl (TU MediaControl.cpp, vtable 0x4535c0 :
 * GameObject, 0x48 B), the base of the movie player PSXMediaControl: a
 * GameObject that pauses itself (vtable slot 18, pure here) whenever it
 * is deactivated or loses the focus, and resumes with it.
 */
#ifndef CURATED_MEDIA_CONTROL_H
#define CURATED_MEDIA_CONTROL_H

#include "curated/psx_render.h"         /* GameObject, TextureTransfer */
#include "curated/mpeg_video.h"          /* MpegVideo, MovieFrame, .. */

typedef struct MediaControl {
    GameObject  base;               /* +0x00 */
    s32         field_30;           /* +0x30 */
    s32         field_34;           /* +0x34 */
    s32         field_38;           /* +0x38 vtable slot 39 sets it */
    s32         field_3c;           /* +0x3c Init */
    s32         field_40;           /* +0x40 Init */
    u8          flags;              /* +0x44 bit 0 cleared by the ctor */
    u8          pad45[3];
} MediaControl;

/* MediaControl vtable slots past GameObject's (byte offsets) */
#define MC_SLOT_INIT            0x74    /* 27 (this, arg, a, b) */
#define MC_SLOT_SET_38          0xa4    /* 39 (this, value) */
#define MC_SLOT_40              0xa8    /* 40: 0 */

MediaControl *MediaControl_ctor(MediaControl *self, int active);                /* 0x00189fa0 */
MediaControl *MediaControl_dtor(MediaControl *self, short flag);                /* 0x0018a000 */
MediaControl *MediaControl_Init(MediaControl *self, s32 arg, s32 a, s32 b);    /* 0x0018a060 */

/* PSXMediaControl (TU PSXMediaControl.cpp, vtable 0x453670 : MediaControl,
   0x208 B): the movie player. Load sets it up, Open/Play start the file;
   PrepareGeom starts decoding, RenderPre3D shows each frame (through the Z
   buffer's VRAM, TextureTransfer_ShowFrame) and feeds the reader till the
   blank, Tick notices the end. */
typedef struct PSXMediaControl {
    MediaControl base;              /* +0x000 */
    s32         loop;               /* +0x048 */
    MpegFile   *file;               /* +0x04c */
    MpegReader *reader;             /* +0x050 */
    MpegVideo  *video;              /* +0x054 */
    MpegAudio  *audio;              /* +0x058 */
    s32         ready;              /* +0x05c Load done; the dtor closes */
    s32         opened;             /* +0x060 the file is open */
    s32         field_64;           /* +0x064 1 */
    s32         field_68;           /* +0x068 */
    s32         paused;             /* +0x06c */
    s32         finished;           /* +0x070 */
    char        path[0x34];         /* +0x074 */
    s32         width;              /* +0x0a8 at most 640 */
    s32         height;             /* +0x0ac at most 448 */
    TextureTransfer *xfer;          /* +0x0b0 */
    s32         playing;            /* +0x0b4 decoding started */
    s32         audioStarted;       /* +0x0b8 */
    s32         ended;              /* +0x0bc */
    s32         videoDone;          /* +0x0c0 */
    s32         closePending;       /* +0x0c4 */
    MovieFrame *lastFrame;          /* +0x0c8 shown again when no new one */
    s32         field_cc;           /* +0x0cc */
    u8          padd0[4];
    s32         x;                  /* +0x0d4 */
    s32         y;                  /* +0x0d8 */
    s32         frameWidth;         /* +0x0dc from the stream */
    s32         frameHeight;        /* +0x0e0 */
    s32         hidden;             /* +0x0e4 */
    u8          blend[5];           /* +0x0e8 ALPHA A, B, C, D, FIX */
    u8          paded[3];
    s32         firstFrame;         /* +0x0f0 */
    s32         field_f4;           /* +0x0f4 */
    u8          field_f8;           /* +0x0f8 */
    u8          padf9[0xff];
    float       z;                  /* +0x1f8 the Z buffer cleared to under the frame */
    float       scaleX;             /* +0x1fc */
    float       scaleY;             /* +0x200 */
    u8          pad204[4];
} PSXMediaControl;

PSXMediaControl *PSXMediaControl_ctor(PSXMediaControl *self, int active);      /* 0x0018a260 */
PSXMediaControl *PSXMediaControl_dtor(PSXMediaControl *self, short flag);      /* 0x0018a410 */

#endif

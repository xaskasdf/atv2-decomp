/* simple_vcr.h - SimpleVCR (TU SimpleVCR.cpp, 0x1ce1a0-0x1d077f), for the
 * curated TUs: a GameObject recording registered variables ("channels")
 * into a buffer over time and playing them back, interpolated.
 */
#ifndef CURATED_SIMPLE_VCR_H
#define CURATED_SIMPLE_VCR_H

#include "curated/game_object.h"

/* SimpleVCR (vtable 0x455280 : GameObject, 0xdc B). The recording is a
   run of blocks, each a header {float time; u32 the previous block's
   bytes, bit 31 for a key block} and one value per channel: a key block
   the values whole, a delta block each float or int as a signed byte of
   steps from the last value written (0x7f: the value whole follows). An
   end marker {-999, bytes | bit 31} follows the last block. */
typedef struct SimpleVCR {
    GameObject  base;               /* +0x00 */
    float       recTime;            /* +0x30 the recording's clock */
    float       playTime;           /* +0x34 */
    float       lastPlayTime;       /* +0x38 */
    float       prevBlockTime;      /* +0x3c the block before the one read last */
    float       recStarted;         /* +0x40 1 once the first key block is written */
    float       countdown;          /* +0x44 to the next delta block */
    float       field_48;           /* +0x48 1 */
    float       interval;           /* +0x4c between delta blocks (1/15 s) */
    float       speed;              /* +0x50 playback */
    float       blockTime;          /* +0x54 the block read last: its time */
    u32         blockLink;          /* +0x58 and the previous block's bytes | key bit */
    u8         *data;               /* +0x5c dataSize bytes */
    u8         *writePtr;           /* +0x60 */
    u8         *readPtr;            /* +0x64 */
    u32         keyBytes;           /* +0x68 at most a key block's: 4 per channel + 8 */
    u32         deltaBytes;         /* +0x6c at most a delta block's: 5 per channel + 8 */
    u32         blockBytes;         /* +0x70 the block being written */
    u32         used;               /* +0x74 */
    u32         maxChannels;        /* +0x78 */
    s32         addCalls;           /* +0x7c */
    u32         channelCount;       /* +0x80 */
    void      **src;                /* +0x84 per channel: the variable recorded */
    void      **dst;                /* +0x88 the variable played back into */
    s32        *mode;               /* +0x8c VCR_FLOAT, VCR_INT, VCR_BYTE */
    s32        *enabled;            /* +0x90 played back */
    s32        *interp;             /* +0x94 VCR_INTERP_* */
    s32        *snap;               /* +0x98 played back without interpolation */
    float      *scale;              /* +0x9c delta steps per unit */
    float      *invScale;           /* +0xa0 */
    float      *lastF;              /* +0xa4 the float as recorded last */
    float      *prevF;              /* +0xa8 the floats of the blocks around playTime */
    float      *curF;               /* +0xac */
    float      *lo;                 /* +0xb0 a wrapping channel's range */
    float      *hi;                 /* +0xb4 */
    s32        *lastI;              /* +0xb8 */
    s32        *prevI;              /* +0xbc */
    s32        *curI;               /* +0xc0 */
    u8         *curB;               /* +0xc4 */
    u8         *prevB;              /* +0xc8 */
    u8          dual : 1;           /* +0xcc bit 0: a second buffer (backup) */
    u8          recording : 1;      /* bit 1 */
    u8          playing : 1;        /* bit 2 */
    u8          rewind : 1;         /* bit 3: played back from the start */
    u8          locked : 1;         /* bit 4: ticked; no channel may be added */
    u8          ended : 1;          /* bit 5: the end marker read */
    u8          unused6 : 1;
    u8          full : 1;           /* bit 7: a block did not fit */
    s32         forceSample;        /* +0xd0 a delta block at the next tick */
    u32         dataSize;           /* +0xd4 */
    u8         *backup;             /* +0xd8 dataSize bytes when dual */
} SimpleVCR;

#define VCR_FLOAT               0
#define VCR_INT                 1
#define VCR_BYTE                2

#define VCR_INTERP_LINEAR       0
#define VCR_INTERP_WRAP_UP      1       /* increasing, wrapping from hi to lo */
#define VCR_INTERP_WRAP_DOWN    2       /* decreasing, wrapping from lo to hi */
#define VCR_INTERP_QUAT         3       /* this and the next 3 float channels, slerped */

SimpleVCR *SimpleVCR_ctor(SimpleVCR *self);                                     /* 0x001ce1a0 */
SimpleVCR *SimpleVCR_dtor(SimpleVCR *self, short flag);                         /* 0x001ce330 */
SimpleVCR *SimpleVCR_Init(SimpleVCR *self, u32 maxChannels, u32 dataSize, int dual); /* 0x001ce530 */
s32   SimpleVCR_AddFloat(float scale, float lo, float hi, SimpleVCR *self, float *src,
                         float *dst, s32 interp, s32 enabled);                      /* 0x001ce8e0 */
s32   SimpleVCR_AddInt(SimpleVCR *self, s32 *src, s32 *dst, s32 interp, float scale, s32 lo,
                       s32 hi, s32 enabled);                                    /* 0x001cea20 */
s32   SimpleVCR_AddByte(SimpleVCR *self, u8 *src, u8 *dst, s32 enabled);        /* 0x001ceb80 */
void  SimpleVCR_Stop(SimpleVCR *self);                                          /* 0x001cec90 */
void  SimpleVCR_Reset(SimpleVCR *self);                                         /* 0x001ced10 */
void  SimpleVCR_SetSpeed(SimpleVCR *self, float speed);                         /* 0x001cee20 */
void  SimpleVCR_Record(SimpleVCR *self, float dt);                              /* 0x001cef50 */
void  SimpleVCR_Play(SimpleVCR *self, float dt);                                /* 0x001cfd70 */
void  SimpleVCR_SaveBackup(SimpleVCR *self);                                    /* 0x001cfb90 */
int   SimpleVCR_LoadBackup(SimpleVCR *self, const char *path);                  /* 0x001cfbd0 */
void  SimpleVCR_GetData(SimpleVCR *self, s8 *out, s32 max, s32 *outLen, int current); /* 0x001cfc70 */
int   SimpleVCR_SetData(SimpleVCR *self, const s8 *in, u32 len);                /* 0x001cfd00 */
int   SimpleVCR_CopyTo(SimpleVCR *self, SimpleVCR *other);                      /* 0x001d06d0 */

#endif /* CURATED_SIMPLE_VCR_H */

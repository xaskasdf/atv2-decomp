/* SimpleVCR.cpp - curated reconstruction of TU "SimpleVCR.cpp"
 * (0x1ce1a0-0x1d077f, asserts at 0x425d90): SimpleVCR (vtable 0x455280 :
 * GameObject), recording registered variables into a buffer as it ticks
 * and playing them back (see curated/simple_vcr.h). Clut.cpp ends before
 * it; ManagedTextureGroup follows at 0x1d0780. (This file replaces the
 * legacy SimpleVCR.cpp stubs, whose entries were those of the five TUs
 * before it.)
 *
 * Recording writes a key block first, then a delta block each interval
 * (or when forced): floats and ints as signed bytes of scaled steps from
 * the last value written, falling back to the whole value. Playback reads
 * blocks until one is later than playTime and interpolates each enabled
 * channel between the two blocks around it: linearly, across a wrap of
 * its lo..hi range, or (4 floats) as a quaternion slerp.
 *
 * Checked against the disassembly.
 */
#include "curated/simple_vcr.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Vec4, Mem_*, memcpy */
#include "curated/data_access.h"        /* File_* */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a23b0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a23c0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a23d0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a23e0 (not used) */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern void  Quat_Slerp(const Vec4 *a, const Vec4 *b, Vec4 *out, float t);      /* 0x002f8650 */

static const char kFile[] = "SimpleVCR.cpp";

#define VCR_VTABLE              (SimpleVCR_vtable)
#define VCR_KEY                 0x80000000u     /* blockLink: a key block */
#define VCR_END_TIME            (-999.0f)       /* the end marker's time */
#define VCR_ESCAPE              0x7f            /* a delta byte: the whole value follows */

/* a block's header */
typedef struct VcrHeader {
    float       time;
    u32         link;
} VcrHeader;

/* max.s (inlined) */
static inline float FMax(float a, float b)
{
    return (!(a <= b)) ? a : b;
}

/* ============================================================== set-up */

/* 0x001ce1a0 (388 B) */
SimpleVCR *SimpleVCR_ctor(SimpleVCR *self)
{
    GameObject_ctor(&self->base, 1);
    self->base.vptr = VCR_VTABLE;
    self->channelCount = 0;
    self->maxChannels = 0;
    self->addCalls = 0;
    self->used = 0;
    self->dataSize = 0;
    self->data = NULL;
    self->backup = NULL;
    self->src = NULL;
    self->dst = NULL;
    self->mode = NULL;
    self->writePtr = NULL;
    self->readPtr = NULL;
    self->locked = 0;
    self->full = 0;
    self->forceSample = 0;
    self->recording = 0;
    self->playing = 0;
    self->rewind = 0;
    self->ended = 0;
    self->recTime = 0.0f;
    self->playTime = 0.0f;
    self->lastPlayTime = 0.0f;
    self->prevBlockTime = 0.0f;
    self->recStarted = 0.0f;
    self->countdown = 0.0f;
    self->speed = 1.0f;
    self->blockTime = 0.0f;
    self->blockLink = VCR_KEY;
    self->keyBytes = 0;
    self->deltaBytes = 0;
    self->blockBytes = 0;
    self->enabled = NULL;
    self->interp = NULL;
    self->scale = NULL;
    self->invScale = NULL;
    self->lastF = NULL;
    self->curF = NULL;
    self->prevF = NULL;
    self->lastI = NULL;
    self->prevI = NULL;
    self->curI = NULL;
    self->lo = NULL;
    self->hi = NULL;
    self->curB = NULL;
    self->field_48 = 1.0f;
    self->interval = 1.0f / 15.0f;
    return self;
}

/* 0x001ce330 (500 B) vtable slot 0 (snap and prevB are freed though the
   ctor leaves them unset, as the original) */
SimpleVCR *SimpleVCR_dtor(SimpleVCR *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = VCR_VTABLE;
        if (self->data != NULL)
            Mem_FreeUntagged(self->data);
        if (self->src != NULL)
            Mem_FreeUntagged(self->src);
        if (self->backup != NULL)
            Mem_FreeUntagged(self->backup);
        if (self->dst != NULL)
            Mem_FreeUntagged(self->dst);
        if (self->mode != NULL)
            Mem_FreeUntagged(self->mode);
        if (self->enabled != NULL)
            Mem_FreeUntagged(self->enabled);
        if (self->interp != NULL)
            Mem_FreeUntagged(self->interp);
        if (self->snap != NULL)
            Mem_FreeUntagged(self->snap);
        if (self->scale != NULL)
            Mem_FreeUntagged(self->scale);
        if (self->invScale != NULL)
            Mem_FreeUntagged(self->invScale);
        if (self->lastF != NULL)
            Mem_FreeUntagged(self->lastF);
        if (self->curF != NULL)
            Mem_FreeUntagged(self->curF);
        if (self->prevF != NULL)
            Mem_FreeUntagged(self->prevF);
        if (self->lastI != NULL)
            Mem_FreeUntagged(self->lastI);
        if (self->prevI != NULL)
            Mem_FreeUntagged(self->prevI);
        if (self->curI != NULL)
            Mem_FreeUntagged(self->curI);
        if (self->lo != NULL)
            Mem_FreeUntagged(self->lo);
        if (self->hi != NULL)
            Mem_FreeUntagged(self->hi);
        if (self->curB != NULL)
            Mem_FreeUntagged(self->curB);
        if (self->prevB != NULL)
            Mem_FreeUntagged(self->prevB);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ce530 (932 B) room for maxChannels channels and dataSize bytes
   (twice when dual), then Reset */
SimpleVCR *SimpleVCR_Init(SimpleVCR *self, u32 maxChannels, u32 dataSize, int dual)
{
    u32 i;

    self->dual = dual;
    self->dataSize = dataSize;
    self->maxChannels = maxChannels;
    self->data = (u8 *)Mem_Alloc(self->dataSize, kFile, 234);
    self->src = (void **)Mem_Alloc(self->maxChannels * 4, kFile, 236);
    self->dst = (void **)Mem_Alloc(self->maxChannels * 4, kFile, 237);
    self->mode = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 238);
    memset(self->data, 0, self->dataSize);
    if (self->dual) {
        self->backup = (u8 *)Mem_Alloc(self->dataSize, kFile, 249);
        memset(self->backup, 0, self->dataSize);
    }
    self->enabled = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 255);
    self->interp = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 256);
    self->snap = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 257);
    for (i = 0; i < self->maxChannels; i++)
        self->snap[i] = 0;
    self->scale = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 262);
    self->invScale = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 263);
    self->lastF = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 265);
    self->curF = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 266);
    self->prevF = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 267);
    self->lastI = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 269);
    self->prevI = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 270);
    self->curI = (s32 *)Mem_Alloc(self->maxChannels * 4, kFile, 271);
    self->lo = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 273);
    self->hi = (float *)Mem_Alloc(self->maxChannels * 4, kFile, 274);
    self->curB = (u8 *)Mem_Alloc(self->maxChannels, kFile, 276);
    self->prevB = (u8 *)Mem_Alloc(self->maxChannels, kFile, 277);
    for (i = 0; i < self->maxChannels; i++) {
        self->src[i] = NULL;
        self->dst[i] = NULL;
        self->enabled[i] = 1;
        self->interp[i] = 0;
        self->scale[i] = 0.0f;
        self->invScale[i] = 0.0f;
        self->lastF[i] = 0.0f;
        self->curF[i] = 0.0f;
        self->prevF[i] = 0.0f;
        self->lastI[i] = 0;
        self->curI[i] = 0;
        self->prevI[i] = 0;
        self->lo[i] = 0.0f;
        self->hi[i] = 0.0f;
        self->curB[i] = 0;
    }
    SimpleVCR_Reset(self);
    return self;
}

/* 0x001ce8e0 (320 B) a float channel: its index, -1 when the scale is not
   positive, the channels are full or the VCR has ticked (dst NULL: src
   played back into) */
s32 SimpleVCR_AddFloat(float scale, float lo, float hi, SimpleVCR *self, float *src, float *dst,
                       s32 interp, s32 enabled)
{
    u32 n;

    self->addCalls++;
    if (!(scale <= 0.0f)) {
        n = self->channelCount;
        if (self->maxChannels > n) {
            if (!(self->locked)) {
                self->src[n] = src;
                if (dst != NULL)
                    self->dst[self->channelCount] = dst;
                else
                    self->dst[self->channelCount] = src;
                self->mode[self->channelCount] = VCR_FLOAT;
                self->enabled[self->channelCount] = enabled;
                self->interp[self->channelCount] = interp;
                self->scale[self->channelCount] = scale;
                self->invScale[self->channelCount] = 1.0f / scale;
                self->lo[self->channelCount] = lo;
                self->hi[self->channelCount] = hi;
                self->channelCount++;
                return self->channelCount - 1;
            }
        }
    }
    return -1;
}

/* 0x001cea20 (340 B) an int channel (as AddFloat) */
s32 SimpleVCR_AddInt(SimpleVCR *self, s32 *src, s32 *dst, s32 interp, float scale, s32 lo,
                     s32 hi, s32 enabled)
{
    u32 n;

    self->addCalls++;
    if (scale > 0.0f) {
        n = self->channelCount;
        if (self->maxChannels > n) {
            if (!self->locked) {
                self->src[n] = src;
                if (dst != NULL)
                    self->dst[self->channelCount] = dst;
                else
                    self->dst[self->channelCount] = src;
                self->mode[self->channelCount] = VCR_INT;
                self->enabled[self->channelCount] = enabled;
                self->interp[self->channelCount] = interp;
                self->scale[self->channelCount] = scale;
                self->invScale[self->channelCount] = 1.0f / scale;
                self->lo[self->channelCount] = (float)lo;
                self->hi[self->channelCount] = (float)hi;
                self->channelCount++;
                return self->channelCount - 1;
            }
        }
    }
    return -1;
}

/* 0x001ceb80 (264 B) a byte channel (recorded whole, not interpolated) */
s32 SimpleVCR_AddByte(SimpleVCR *self, u8 *src, u8 *dst, s32 enabled)
{
    u32 n;

    self->addCalls++;
    n = self->channelCount;
    if (self->maxChannels > n) {
        if (!(self->locked)) {
            self->src[n] = src;
            if (dst != NULL)
                self->dst[self->channelCount] = dst;
            else
                self->dst[self->channelCount] = src;
            self->mode[self->channelCount] = VCR_BYTE;
            self->enabled[self->channelCount] = enabled;
            self->interp[self->channelCount] = 4;
            self->scale[self->channelCount] = 1.0f;
            self->invScale[self->channelCount] = 1.0f;
            self->channelCount++;
            return self->channelCount - 1;
        }
    }
    return -1;
}

/* 0x001cec90 (128 B) recording and playback stopped, then Reset (a tail
   call) */
void SimpleVCR_Stop(SimpleVCR *self)
{
    self->ended = 0;
    self->recording = 0;
    self->playing = 0;
    self->rewind = 0;
    self->full = 0;
    SimpleVCR_Reset(self);
}

/* 0x001ced10 (272 B) both clocks and both buffers' positions back to the
   start, the channels' values cleared */
void SimpleVCR_Reset(SimpleVCR *self)
{
    u32 i;

    self->ended = 0;
    self->used = 0;
    self->recTime = 0.0f;
    self->recStarted = 0.0f;
    self->countdown = 0.0f;
    self->playTime = 0.0f;
    self->blockTime = 0.0f;
    self->blockLink = VCR_KEY;
    self->keyBytes = self->maxChannels * 4 + 8;
    self->deltaBytes = self->maxChannels * 5 + 8;
    self->blockBytes = 0;
    self->writePtr = self->data;
    if (self->dual)
        self->readPtr = self->backup;
    else
        self->readPtr = self->data;
    for (i = 0; i < self->maxChannels; i++) {
        self->lastF[i] = 0.0f;
        self->curF[i] = 0.0f;
        self->prevF[i] = 0.0f;
        self->lastI[i] = 0;
        self->curI[i] = 0;
        self->prevI[i] = 0;
        self->curB[i] = 0;
    }
}

/* 0x001cee20 (8 B) */
void SimpleVCR_SetSpeed(SimpleVCR *self, float speed)
{
    self->speed = speed;
}

/* 0x001cee30 (68 B) n bytes of the recording read */
void SimpleVCR_ReadBytes(SimpleVCR *self, void *dst, u32 n)
{
    memcpy(dst, self->readPtr, n);
    self->readPtr += n;
}

void  SimpleVCR_WriteKeyFrame(SimpleVCR *self);
void  SimpleVCR_WriteDelta(SimpleVCR *self);

/* 0x001cee80 (204 B) vtable slot 12: recording and playback advanced
   (nothing while the game is paused) */
int SimpleVCR_Tick(SimpleVCR *self, float dt)
{
    static s32 s_unused = -1;                   /* 0x004a23f0, guarded */

    (void)s_unused;
    if (GAMECFG_S32(CFG_PAUSED) != 0)
        return 1;
    self->locked = 1;
    if (self->recording)
        SimpleVCR_Record(self, dt);
    if (self->playing)
        SimpleVCR_Play(self, dt);
    self->forceSample = 0;
    GameObject_Tick(&self->base, dt);
    return 1;
}

/* ============================================================ recording */

/* 0x001cef50 (164 B) a key block first, then a delta block each interval
   or when forced */
void SimpleVCR_Record(SimpleVCR *self, float dt)
{
    self->recTime += dt;
    if (self->recStarted == 0.0f) {
        SimpleVCR_WriteKeyFrame(self);
        self->countdown = self->interval;
        self->recStarted = 1.0f;
    } else if (self->countdown <= 0.0f || self->forceSample != 0) {
        SimpleVCR_WriteDelta(self);
        self->countdown = self->interval;
    }
    self->countdown -= dt;
}

/* n bytes appended (inlined, copied byte by byte) */
static inline void SimpleVCR_Put(SimpleVCR *self, const void *src, u32 n)
{
    u32 i;

    for (i = 0; i < n; i++)
        self->writePtr[i] = ((const u8 *)src)[i];
    self->writePtr += n;
    self->used += n;
    self->blockBytes += n;
}

/* the end marker after the last block (not counted: the next block
   overwrites it) (inlined) */
static inline void SimpleVCR_PutEnd(SimpleVCR *self)
{
    VcrHeader end;

    end.time = VCR_END_TIME;
    end.link = self->blockBytes | VCR_KEY;
    memcpy(self->writePtr, &end, 8);
}

/* 0x001cf000 (708 B) every channel's value whole; full set when it does
   not fit */
void SimpleVCR_WriteKeyFrame(SimpleVCR *self)
{
    VcrHeader h;
    VcrHeader *hp;
    u32 i;

    if (self->used + self->keyBytes + 8 < self->dataSize) {
        hp = &h;
        hp->time = self->recTime;
        hp->link = self->blockBytes | VCR_KEY;
        self->blockBytes = 0;
        SimpleVCR_Put(self, hp, 8);
        for (i = 0; i < self->channelCount; i++) {
            if (self->mode[i] == VCR_FLOAT) {
                SimpleVCR_Put(self, self->src[i], 4);
                self->lastF[i] = *(float *)self->src[i];
            } else if (self->mode[i] == VCR_INT) {
                SimpleVCR_Put(self, self->src[i], 4);
                self->lastI[i] = *(s32 *)self->src[i];
            } else if (self->mode[i] == VCR_BYTE) {
                SimpleVCR_Put(self, self->src[i], 1);
            }
        }
        SimpleVCR_PutEnd(self);
    } else {
        if (!self->full)
            self->full = 1;
    }
}

/* 0x001cf2d0 (1324 B) each float or int as the signed byte of its scaled
   change since the last value written (rounded away from zero), the last
   value then the one playback rebuilds; 0x7f and the value whole when the
   change is out of -127..126 */
void SimpleVCR_WriteDelta(SimpleVCR *self)
{
    VcrHeader h;
    VcrHeader *hp;
    s32 id, q;
    float v, d;
    s32 iv;
    s8 b;
    float *vp;
    s32 *ivp;
    u32 i;

    if (self->used + self->deltaBytes + 8 < self->dataSize) {
        hp = &h;
        hp->time = self->recTime;
        hp->link = self->blockBytes;
        self->blockBytes = 0;
        SimpleVCR_Put(self, hp, 8);
        for (i = 0; i < self->channelCount; i++) {
            if (self->mode[i] == VCR_FLOAT) {
                v = *(float *)self->src[i];
                d = v - self->lastF[i];
                q = (s32)(d * self->scale[i] + 0.5f * (float)((d < 0.0f) ? -1 : 1));
                if (q >= 127 || q < -127) {
                    b = VCR_ESCAPE;
                    SimpleVCR_Put(self, &b, 1);
                    vp = &v;
                    SimpleVCR_Put(self, vp, 4);
                    self->lastF[i] = v;
                } else {
                    b = (s8)q;
                    SimpleVCR_Put(self, &b, 1);
                    self->lastF[i] = v + (float)b * self->invScale[i] - d;
                }
            } else if (self->mode[i] == VCR_INT) {
                iv = *(s32 *)self->src[i];
                id = iv - self->lastI[i];
                FTOI_STORE_S(q, (float)id * self->scale[i] + 0.5f * (float)(((float)id < 0.0f) ? -1 : 1));
                if (q >= 127 || q < -127) {
                    b = VCR_ESCAPE;
                    SimpleVCR_Put(self, &b, 1);
                    ivp = &iv;
                    SimpleVCR_Put(self, ivp, 4);
                    self->lastI[i] = iv;
                } else {
                    b = (s8)q;
                    SimpleVCR_Put(self, &b, 1);
                    self->lastI[i] = iv + FTOI_N((float)b * self->invScale[i]) - id;
                }
            } else if (self->mode[i] == VCR_BYTE) {
                SimpleVCR_Put(self, self->src[i], 1);
            }
        }
        SimpleVCR_PutEnd(self);
    } else {
        if (!self->full)
            self->full = 1;
    }
}

/* ============================================================= playback */

/* 0x001cf800 (900 B) the next block read into the channels' current
   values (the previous ones kept; both the same after the first block);
   1 at the end marker. A delta block leaves the bytes' previous values
   (as the original). */
int SimpleVCR_ReadBlock(SimpleVCR *self)
{
    VcrHeader h;
    s8 b;
    u32 i;

    memcpy(&h, self->readPtr, 8);
    if (h.time == VCR_END_TIME)
        return 1;
    self->prevBlockTime = self->blockTime;
    SimpleVCR_ReadBytes(self, &self->blockTime, 8);
    if ((self->blockLink & VCR_KEY) == VCR_KEY) {
        for (i = 0; i < self->channelCount; i++) {
            if (self->mode[i] == VCR_FLOAT) {
                self->prevF[i] = self->curF[i];
                SimpleVCR_ReadBytes(self, &self->curF[i], 4);
                if ((self->blockLink & ~VCR_KEY) == 0)
                    self->prevF[i] = self->curF[i];
            } else if (self->mode[i] == VCR_INT) {
                self->prevI[i] = self->curI[i];
                SimpleVCR_ReadBytes(self, &self->curI[i], 4);
                if ((self->blockLink & ~VCR_KEY) == 0)
                    self->prevI[i] = self->curI[i];
            } else if (self->mode[i] == VCR_BYTE) {
                self->prevB[i] = self->curB[i];
                SimpleVCR_ReadBytes(self, &self->curB[i], 1);
                if ((self->blockLink & ~VCR_KEY) == 0)
                    self->prevB[i] = self->curB[i];
            }
        }
    } else {
        for (i = 0; i < self->channelCount; i++) {
            if (self->mode[i] == VCR_FLOAT) {
                self->prevF[i] = self->curF[i];
                SimpleVCR_ReadBytes(self, &b, 1);
                if (b == VCR_ESCAPE)
                    SimpleVCR_ReadBytes(self, &self->curF[i], 4);
                else
                    self->curF[i] += (float)b * self->invScale[i];
            } else if (self->mode[i] == VCR_INT) {
                self->prevI[i] = self->curI[i];
                SimpleVCR_ReadBytes(self, &b, 1);
                if (b == VCR_ESCAPE)
                    SimpleVCR_ReadBytes(self, &self->curI[i], 4);
                else
                    self->curI[i] += FTOI_N((float)b * self->invScale[i]);
            } else if (self->mode[i] == VCR_BYTE) {
                SimpleVCR_ReadBytes(self, &self->curB[i], 1);
            }
        }
    }
    return 0;
}

/* 0x001cfb90 (52 B) the recording copied to the backup buffer */
void SimpleVCR_SaveBackup(SimpleVCR *self)
{
    if (self->dual)
        memcpy(self->backup, self->data, self->dataSize);
}

/* 0x001cfbd0 (148 B) the backup buffer read from a file; 0 without one or
   when it does not open */
int SimpleVCR_LoadBackup(SimpleVCR *self, const char *path)
{
    s64 file;

    if (self->dual) {
        file = File_Open(g_fileReader, path, "rb");
        if (file == -1)
            return 0;
        Stream_Read(g_fileReader, file, self->backup, self->dataSize, 1);
        File_Close(g_fileReader, file);
        return 1;
    }
    return 0;
}

/* 0x001cfc70 (132 B) up to max bytes: a flag (1 the backup) then the
   recording (the backup unless current or single) */
void SimpleVCR_GetData(SimpleVCR *self, s8 *out, s32 max, s32 *outLen, int current)
{
    max = (!((s32)self->dataSize + 1 > max)) ? self->dataSize + 1 : max;
    *outLen = max;
    if (current != 0 || !self->dual) {
        memcpy(out + 1, self->data, *outLen - 1);
        out[0] = 0;
    } else {
        memcpy(out + 1, self->backup, *outLen - 1);
        out[0] = 1;
    }
}

/* 0x001cfd00 (100 B) GetData's bytes back into the buffer they name; 0
   when too long */
int SimpleVCR_SetData(SimpleVCR *self, const s8 *in, u32 len)
{
    if (!(self->dataSize < len))
        return 0;
    if (in[0] == 0)
        memcpy(self->data, in + 1, len - 1);
    else
        memcpy(self->backup, in + 1, len - 1);
    return 1;
}

/* a quaternion as the channels store it: a plain aligned struct (its
   assignment copies member by member, unlike Vec4's 128-bit operator=) */
typedef struct VcrQuat { float x, y, z, w; } __attribute__((aligned(16))) VcrQuat;

static inline VcrQuat SimpleVCR_Quat4(float x, float y, float z, float w)
{
    VcrQuat t_;

    t_.x = x;
    t_.y = y;
    t_.z = z;
    t_.w = w;
    return t_;
}

/* 0x001cfd70 (2388 B) playTime advanced (rewinding: from the start, the
   blocks read again) and the enabled channels set between the blocks
   around it. A WRAP_DOWN channel's wrap is never taken (the test repeats
   the plain case's, as the original). */
void SimpleVCR_Play(SimpleVCR *self, float dt)
{
    VcrQuat qa, qb;
    Vec4 q;
    float f, t, range, v;
    u32 i;

    VAssign_(&self->lastPlayTime, &self->playTime);
    if (self->rewind) {
        t = self->playTime;
        SimpleVCR_Reset(self);
        self->playTime = t - dt * self->speed;
        self->playTime = FMAX(self->playTime, 0.0f);
    } else {
        self->playTime += dt * self->speed;
    }
    if (self->ended)
        return;
    while (!self->ended && !(self->playTime < self->blockTime))
        self->ended = SimpleVCR_ReadBlock(self);
    if (self->blockTime == self->prevBlockTime)
        return;
    f = (self->playTime - self->prevBlockTime) / (self->blockTime - self->prevBlockTime);

    for (i = 0; i < self->channelCount; i++) {
        if (self->dst[i] == NULL || self->enabled[i] == 0)
            continue;
        if (self->mode[i] == VCR_FLOAT) {
            if (self->snap[i] != 0) {
                *(float *)self->dst[i] = self->curF[i];
                continue;
            }
            if (self->interp[i] == VCR_INTERP_QUAT) {
                {
                    VcrQuat *pa = &qa, *pb = &qb;

                    {
                        const VcrQuat &ra = SimpleVCR_Quat4(self->prevF[i], self->prevF[i + 1], self->prevF[i + 2], self->prevF[i + 3]);
                        float w_, z_, y_, x_;

                        x_ = ra.x;
                        y_ = ra.y;
                        z_ = ra.z;
                        w_ = ra.w;
                        pa->x = x_;
                        pa->y = y_;
                        pa->z = z_;
                        pa->w = w_;
                    }
                    {
                        const VcrQuat &rb = SimpleVCR_Quat4(self->curF[i], self->curF[i + 1], self->curF[i + 2], self->curF[i + 3]);
                        float w_, z_, y_, x_;

                        x_ = rb.x;
                        y_ = rb.y;
                        z_ = rb.z;
                        w_ = rb.w;
                        pb->x = x_;
                        pb->y = y_;
                        pb->z = z_;
                        pb->w = w_;
                    }
                    Quat_Slerp((Vec4 *)pa, (Vec4 *)pb, &q, f);
                }
                *(float *)self->dst[i] = q.x;
                *(float *)self->dst[i + 1] = q.y;
                *(float *)self->dst[i + 2] = q.z;
                *(float *)self->dst[i + 3] = q.w;
                i += 3;
                continue;
            }
            if (self->interp[i] == VCR_INTERP_LINEAR ||
                (self->interp[i] == VCR_INTERP_WRAP_UP && self->curF[i] > self->prevF[i]) ||
                (self->interp[i] == VCR_INTERP_WRAP_DOWN && self->curF[i] < self->prevF[i])) {
                *(float *)self->dst[i] = self->prevF[i] + f * (self->curF[i] - self->prevF[i]);
            } else if (self->interp[i] == VCR_INTERP_WRAP_UP && self->curF[i] < self->prevF[i] &&
                       (self->lo[i] != 0.0f || self->hi[i] != 0.0f)) {
                range = self->hi[i] - self->lo[i];
                v = self->prevF[i] + f * ((range + self->curF[i]) - self->prevF[i]);
                if (!(v <= self->hi[i]))
                    v -= range;
                *(float *)self->dst[i] = v;
            } else if (self->interp[i] == VCR_INTERP_WRAP_DOWN && self->curF[i] < self->prevF[i] &&
                       (self->lo[i] != 0.0f || self->hi[i] != 0.0f)) {
                range = self->hi[i] - self->lo[i];
                v = self->prevF[i] + f * ((self->curF[i] - self->prevF[i]) - range);
                if (v < self->lo[i])
                    v += range;
                *(float *)self->dst[i] = v;
            } else {
                *(float *)self->dst[i] = self->curF[i];
            }
        } else if (self->mode[i] == VCR_INT) {
            if (self->snap[i] != 0) {
                *(s32 *)self->dst[i] = self->curI[i];
                continue;
            }
            if (self->interp[i] == VCR_INTERP_LINEAR ||
                (self->interp[i] == VCR_INTERP_WRAP_UP && self->curI[i] > self->prevI[i]) ||
                (self->interp[i] == VCR_INTERP_WRAP_DOWN && self->curI[i] < self->prevI[i])) {
                *(s32 *)self->dst[i] = FTOI((float)self->prevI[i] + f * (float)(self->curI[i] - self->prevI[i]));
            } else if (self->interp[i] == VCR_INTERP_WRAP_UP && self->curI[i] < self->prevI[i] &&
                       (self->lo[i] != 0.0f || self->hi[i] != 0.0f)) {
                range = self->hi[i] - self->lo[i];
                v = (float)self->prevI[i] + f * ((range + (float)self->curI[i]) - (float)self->prevI[i]);
                if (!(v <= self->hi[i]))
                    v -= range;
                *(s32 *)self->dst[i] = FTOI(v);
            } else if (self->interp[i] == VCR_INTERP_WRAP_DOWN && self->curI[i] < self->prevI[i] &&
                       (self->lo[i] != 0.0f || self->hi[i] != 0.0f)) {
                range = self->hi[i] - self->lo[i];
                v = (float)self->prevI[i] + f * ((float)(self->curI[i] - self->prevI[i]) - range);
                if (v < self->lo[i])
                    v += range;
                *(s32 *)self->dst[i] = FTOI(v);
            } else {
                *(s32 *)self->dst[i] = self->curI[i];
            }
        } else if (self->mode[i] == VCR_BYTE) {
            *(u8 *)self->dst[i] = self->curB[i];
        }
    }
}

/* 0x001d06d0 (172 B) this recording (the backup when dual) copied over
   other's (its backup when dual); 0 when other's buffer is smaller */
int SimpleVCR_CopyTo(SimpleVCR *self, SimpleVCR *other)
{
    if (other->dataSize < self->dataSize)
        return 0;
    if (self->dual) {
        if (other->dual)
            memcpy(other->backup, self->backup, self->dataSize);
        else
            memcpy(other->data, self->backup, self->dataSize);
    } else if (other->dual) {
        memcpy(other->backup, self->data, self->dataSize);
    } else {
        memcpy(other->data, self->data, self->dataSize);
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425dc8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00425de0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00425df0 */
static const void *SimpleVCR_typeinfo_bases[] = {            /* 0x00425e00 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SimpleVCR_typeinfo[2] = { "SimpleVCR", SimpleVCR_typeinfo_bases };           /* 0x00425e18 */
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
void *SimpleVCR_vtable[] = {                  /* 0x00455280 */
    (void *)SimpleVCR_typeinfo, 0, (void *)SimpleVCR_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SimpleVCR_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

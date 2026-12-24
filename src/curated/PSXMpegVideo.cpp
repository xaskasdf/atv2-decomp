/* PSXMpegVideo.cpp - curated reconstruction of TU "PSXMpegVideo.cpp"
 * (0x18afe0-0x18d64f, asserts at 0x420cf0): the movie classes of
 * curated/mpeg_video.h. PSXMediaControl.cpp ends before it; the
 * WaterDisplacement TU (vtable 0x453720) follows at 0x18d650.
 *
 * Part 1 (0x18afe0-0x18c44f): MpegFile (the CD stream), MpegReader (the
 * demultiplexer: sectors in, video to a ring buffer the IPU reads by DMA,
 * PCM to the audio) and MpegDecoder (the decoded frame, the packets that
 * upload it to the Z buffer's VRAM and draw it as a sprite).
 * Part 2 (0x18c450-0x18d64f): MpegVideo (libmpeg's decoder and its
 * callbacks, a picture decoded a frame) and MpegAudio (the PCM buffered,
 * then sent by SIF DMA into a sound driver stream's IOP buffer behind its
 * play position, as in libmpeg's sample audiodec).
 *
 * The scheme is libmpeg's sample player (a ring buffer fed to the IPU on
 * its no-data callback, sceMpegDemuxPss on the sectors read).
 *
 * Checked against the disassembly.
 */
#include "curated/mpeg_video.h"
#include "curated/psx_file_io.h"       /* fopen, File_ReadRaw, fclose */
#include "curated/rainbow_ps2_snd.h"    /* RainbowPS2Snd_Pcm*: the movies' PCM stream */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004976a0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004976b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004976c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004976d0 (not used) */

/* libcdvd */
typedef struct sceCdRMode { u8 trycount, spindlctrl, datapattern, pad; } sceCdRMode;
extern s32   sceCdStatus(void);                                              /* 0x00376a08: 1
                                                                                   fails */
extern s32   sceCdStInit(u32 bufmax, u32 bankmax, void *buffer);                /* 0x00376d28 */
extern s32   sceCdStStart(u32 lbn, sceCdRMode *mode);                           /* 0x00376d58 */
extern s32   sceCdStSeekF(u32 lbn);                                              /* 0x00376d90 */
extern s32   sceCdStStop(void);                                                 /* 0x00376df0 */
extern s32   sceCdStRead(u32 sectors, void *buf, u32 mode, u32 *err);           /* 0x00376e28 */

/* libkernel, libc */
extern u32   sceSifAllocIopHeap(u32 size);                                      /* 0x00361090 */
extern int   sceSifFreeIopHeap(u32 addr);                                       /* 0x003611f8 */
extern double ldexp(double x, int e);                                           /* 0x003688f0 */
extern s32   sceMpegDemuxPss(sceMpeg *mp, u8 *pss, s32 size);                   /* 0x00357830 */

/* the file layer (DataAccess.cpp) */

/* PSXTextureTransfer.cpp */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* 0x00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* 0x00187330 */
extern void  PacketBuffer_Reset(void *pb);                                      /* 0x001873a0 */
extern void  PacketBuffer_OpenCnt(void *pb);                                    /* 0x001873c0 */
extern void  PacketBuffer_OpenAD(void *pb, s32 eop);                            /* 0x00187430 */
extern u64  *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);                  /* 0x001874c0 */
extern void  PacketBuffer_OpenImage(void *pb, s32 qwc);                         /* 0x00187510 */
extern void  PacketBuffer_Ref(void *pb, const void *data, s32 qwc);             /* 0x00187580 */
extern void  PacketBuffer_Close(void *pb);                                      /* 0x001875e0 */

/* MpegAudio (part 2) */
extern void  MpegAudio_BeginPut(MpegAudio *self, u8 **p0, s32 *n0, u8 **p1, s32 *n1);  /* 0x0018cea0 */
extern void  MpegAudio_EndPut(MpegAudio *self, s32 n);                          /* 0x0018cf60 */

s32 MpegFile_Read(MpegFile *self, void *buf, s32 size);
s32 MpegReader_Feed(MpegReader *self, sceMpeg *mp, s32 block);

static const char kFile[] = "PSXMpegVideo.cpp";

static s32 kMaxFrames = 1;                /* 0x00420cc8 */

#define D4_CHCR                 (*(volatile u32 *)0x1000b400)   /* to IPU */
#define D4_MADR                 (*(volatile u32 *)0x1000b410)
#define D4_QWC                  (*(volatile u32 *)0x1000b420)
#define T1_COUNT                (*(volatile u32 *)0x10000800)   /* the scan lines */
#define UNCACHED(p)             ((void *)(((u32)(p) & 0x0fffffff) | 0x20000000))

/* what fopen gives here: the disc file's record */
typedef struct CdFileRecord {
    u32         lsn;                /* +0x00 */
    u32         size;               /* +0x04 */
    char        name[16];           /* +0x08 */
    u8          date[8];            /* +0x18 */
    s32         flag;               /* +0x20 */
    u8          pad24[0xc];
    s32         length;             /* +0x30 */
} CdFileRecord;

/* --------------------------------------------------------------- MpegFile */

/* 0x0018afe0 (48 B) */
MpegFile *MpegFile_ctor(void *mem)
{
    MpegFile *self = (MpegFile *)mem;

    self->name[0] = '\0';
    self->size = 0;
    self->iopRing = 0;
    self->fp = NULL;
    self->inMemory = 0;
    self->data = NULL;
    self->cur = NULL;
    self->end = NULL;
    return self;
}

/* the disc record kept (inlined twice) */

typedef struct { char b[16]; } MpegName;      /* copied as a whole */
typedef struct { char b[8]; } MpegDate;

static inline void MpegFile_CopyRecord(MpegFile *self, const CdFileRecord *rec)
{
    s32 i;

    self->lsn = rec->lsn;
    self->cdSize = rec->size;
    {
        *(MpegName *)self->cdName = *(const MpegName *)rec->name;
    }
    {
        *(MpegDate *)self->date = *(const MpegDate *)rec->date;
    }
    self->flag = rec->flag;
    self->size = ((const CdFileRecord *)self->fp)->length;
}

/* 0x0018b010 (688 B) path opened: streamed from the disc (the CD stream
   started on its sectors), or read whole into memory; 1, or 0 */
s32 MpegFile_Open(MpegFile *self, const char *path, s32 inMemory)
{
    sceCdRMode mode;
    u8 **pd;

    self->inMemory = inMemory;
    strcpy(self->name, path);
    if (!self->inMemory) {
        self->fp = fopen(self->name, "r");
        if (self->fp == NULL) {
            fclose(self->fp);
            return 0;
        }
        MpegFile_CopyRecord(self, (const CdFileRecord *)self->fp);  /* inlined */
        fclose(self->fp);
        self->fp = NULL;
        if (sceCdStatus() == 1)
            return 0;
        self->iopRing = sceSifAllocIopHeap(0x28010);
        if (!sceCdStInit(0x50, 5, (void *)((self->iopRing + 0xf) & ~0xf))) {
            sceCdStStop();
            sceSifFreeIopHeap(self->iopRing);
            return 0;
        }
        mode.trycount = 0;
        mode.spindlctrl = 0;
        mode.datapattern = 0;
        if (!sceCdStStart(self->lsn, &mode)) {
            sceCdStStop();
            sceSifFreeIopHeap(self->iopRing);
            return 0;
        }
    } else {
        self->fp = fopen(self->name, "r");
        if (self->fp == NULL) {
            fclose(self->fp);
            self->fp = NULL;
            return 0;
        }
        MpegFile_CopyRecord(self, (const CdFileRecord *)self->fp);      /* inlined */
        pd = &self->data;
        *pd = (u8 *)Mem_AllocAligned(0x40, self->size, kFile, 206);
        if (*pd == NULL) {
            fclose(self->fp);
            self->fp = NULL;
            return 0;
        }
        File_ReadRaw(*pd, self->size, self->fp);
        self->cur = self->data;
        self->end = self->cur + self->size;
        fclose(self->fp);
        self->fp = NULL;
    }
    return 1;
}

/* 0x0018b2c0 (108 B) back to the start; 0 when the seek fails (the stream
   stopped) */
s32 MpegFile_Rewind(MpegFile *self)
{
    if (!self->inMemory) {
        if (sceCdStSeekF(self->lsn) < 0) {
            sceCdStStop();
            sceSifFreeIopHeap(self->iopRing);
            return 0;
        }
    } else {
        self->cur = self->data;
        self->end = self->cur + self->size;
    }
    return 1;
}

/* 0x0018b330 (108 B) */
s32 MpegFile_Close(MpegFile *self)
{
    if (!self->inMemory) {
        sceCdStStop();
        sceSifFreeIopHeap(self->iopRing);
    } else {
        if (self->data != NULL) {
            Mem_Free(self->data, kFile, 314);
            self->data = NULL;
        }
        self->cur = NULL;
        self->end = NULL;
        self->inMemory = 0;
    }
    return 1;
}

/* 0x0018b3a0 (172 B) size bytes from the CD stream (not blocking); the
   bytes read, -1 on an error */
s32 MpegFile_Read(MpegFile *self, void *buf, s32 size)
{
    u32 err;
    s32 n;

    (void)self;
    n = sceCdStRead(size >> 11, buf, 0, &err);
    switch (err) {
    case (u32)-1:
        return -1;
    case 0x32:
        return -1;
    case 0x31:
        return -1;
    case 0x30:
        return -1;
    case 0x14:
        return -1;
    case 0x13:
        return -1;
    case 1:
        return -1;
    }
    return n << 11;
}

/* --------------------------------------------------------------- MpegReader */

/* 0x0018b450 (184 B) */
MpegReader *MpegReader_ctor(void *mem, MpegFile *file, MpegVideo *video, MpegAudio *audio)
{
    ((MpegReader *)mem)->sectors = (u8 *)Mem_AllocAligned(0x40, 0x4000, kFile, 413);
    ((MpegReader *)mem)->ring = (u8 *)Mem_AllocAligned(0x40, MPEG_RING_SIZE, kFile, 415);
    ((MpegReader *)mem)->writePos = ((MpegReader *)mem)->ring + 0x10;
    ((MpegReader *)mem)->dmaPos = ((MpegReader *)mem)->ring;
    ((MpegReader *)mem)->readPos = ((MpegReader *)mem)->ring + 0x10;
    ((MpegReader *)mem)->pending = 0;
    ((MpegReader *)mem)->file = file;
    ((MpegReader *)mem)->video = video;
    ((MpegReader *)mem)->audio = audio;
    ((MpegReader *)mem)->video->reader = ((MpegReader *)mem);
    return ((MpegReader *)mem);
}

/* 0x0018b510 (128 B) */
MpegReader *MpegReader_dtor(MpegReader *self, short flag)
{
    if (self != NULL) {
        if (self->sectors != NULL)
            Mem_Free(self->sectors, kFile, 437);
        if (self->ring != NULL)
            Mem_Free(self->ring, kFile, 441);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0018b590 (40 B) the ring buffer emptied */
void MpegReader_Reset(MpegReader *self)
{
    self->writePos = self->ring + 0x10;
    self->dmaPos = self->ring;
    self->readPos = self->ring + 0x10;
    self->pending = 0;
}

/* 0x0018b5c0 (40 B) the same, a second copy */
void MpegReader_Reset2(MpegReader *self)
{
    self->writePos = self->ring + 0x10;
    self->dmaPos = self->ring;
    self->readPos = self->ring + 0x10;
    self->pending = 0;
}

/* 0x0018b5f0 (288 B) the video stream callback: a packet into the ring
   buffer (wrapping); 0 when it does not fit */
s32 MpegReader_PutVideo(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data)
{
    u32 space = self->dmaPos - self->writePos;
    u8 *w = self->writePos;
    s32 over;

    (void)mp;
    (void)data;
    if ((s32)space < 0)
        space += MPEG_RING_SIZE;
    if (space == 0 && self->dmaPos == self->readPos)
        space = MPEG_RING_SIZE;
    if (space < str->len)
        return 0;
    over = str->len + (w - self->ring) - MPEG_RING_SIZE;
    if (over > 0) {
        memcpy(UNCACHED(w), str->data, str->len - over);
        memcpy(UNCACHED(self->ring), str->data + (str->len - over), over);
        self->writePos = self->ring + over;
    } else {
        memcpy(UNCACHED(w), str->data, str->len);
        self->writePos += str->len;
    }
    return 1;
}

/* 0x0018b710 (240 B) the PCM stream callback: a packet (its 4-byte
   header skipped) into the audio buffer; 0 when it does not fit */
s32 MpegReader_PutAudio(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data)
{
    u8 *p0 = NULL, *p1 = NULL;
    s32 n0 = 0, n1 = 0;
    s32 over;

    (void)mp;
    (void)data;
    MpegAudio_BeginPut(self->audio, &p0, &n0, &p1, &n1);
    str->len -= 4;
    str->data += 4;
    if ((u32)(n0 + n1) < str->len)
        return 0;
    over = str->len - n0;
    if (over > 0) {
        memcpy(p0, str->data, str->len - over);
        memcpy(p1, str->data + (str->len - over), over);
    } else {
        memcpy(p0, str->data, str->len);
    }
    MpegAudio_EndPut(self->audio, str->len);
    return 1;
}

/* 0x0018b800 (332 B) the IPU's no-data callback: the ring buffer topped
   up to 4 KB (reading on), and up to 4 KB of it sent to the IPU by DMA
   channel 4 */
s32 MpegReader_SendToIpu(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data)
{
    s32 n;

    self->dmaPos = self->readPos;
    n = self->writePos - self->readPos;
    if (n < 0)
        n += MPEG_RING_SIZE;
    while (n < 0x1000) {
        if (!MpegReader_Feed(self, mp, 1)) {
            n += 0xf;
            break;
        }
        n = self->writePos - self->readPos;
        if (n < 0)
            n += MPEG_RING_SIZE;
    }
    n &= ~0xf;
    n = (n > 0x1000) ? 0x1000 : n;
    n = (self->dmaPos + n > self->ring + MPEG_RING_SIZE) ? self->ring + MPEG_RING_SIZE - self->dmaPos : n;
    D4_QWC = n / 16;
    D4_MADR = (u32)self->dmaPos;
    D4_CHCR = 0x101;                                        /* normal, from memory, STR */
    self->readPos = self->dmaPos + n;
    if (!(self->readPos < self->ring + MPEG_RING_SIZE))
        self->readPos -= MPEG_RING_SIZE;
    return 1;
}

/* 0x0018b950 (168 B) the sectors demultiplexed (callbacks above), more
   read first when they are used up (waiting for them with block); the
   bytes demultiplexed */
s32 MpegReader_Feed(MpegReader *self, sceMpeg *mp, s32 block)
{
    u8 *p;
    s32 n;

    if (self->pending != 0)
        {
        p = self->sectors + 0x4000 - self->pending;
    }
    else
        {
        do {
            self->pending = MpegFile_Read(self->file, self->sectors, 0x4000);
            if (self->pending == 0 && !block)
                return 0;
        } while (self->pending == 0);
        p = self->sectors;
    }
    n = sceMpegDemuxPss(mp, p, self->pending);
    self->pending -= n;
    return n;
}

/* 0x0018ba00 (120 B) fed for the video's share of scan lines */
s32 MpegReader_FeedFor(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data)
{
    u32 now = T1_COUNT;
    u32 end = now + self->video->field_18;

    while (T1_COUNT < end)
        MpegReader_Feed(self, mp, 0);
    return 1;
}

/* 0x0018ba80 (68 B) emptied, then fed till the demultiplexer takes no
   more */
s32 MpegReader_Start(MpegReader *self)
{
    MpegReader_Reset2(self);
    while (MpegReader_Feed(self, self->video->mpeg, 1) != 0)
        ;
    return 1;
}

/* --------------------------------------------------------------- MpegDecoder */

/* 0x0018bad0 (336 B) one frame of width x height (at most 640 x 448): its
   texels and the two packet buffers */
MpegDecoder *MpegDecoder_ctor(MpegDecoder *self, s32 width, s32 height)
{
    void        *pb;
    s32          i;

    self->frames = (MovieFrame *)Mem_Alloc(0x20, kFile, 665);
    width = (!(width < 640)) ? 640 : width;
    self->width = width;
    height = (!(height < 448)) ? 448 : height;
    self->height = height;
    for (i = 0; i < 1; i++) {
        self->frames[i].image = Mem_AllocAligned(0x40, self->width * self->height * 4, kFile, 675);
        pb = Mem_New(0x20, kFile, 679);
        if (pb != NULL)
            pb = (__typeof__(pb))PacketBuffer_ctor(pb, 500, 1);
        self->frames[i].upload = (__typeof__(self->frames[i].upload))pb;
        self->frames[i].bitbltbuf = NULL;
        pb = Mem_New(0x20, kFile, 681);
        if (pb != NULL)
            pb = (__typeof__(pb))PacketBuffer_ctor(pb, 100, 1);
        self->frames[i].draw = (__typeof__(self->frames[i].draw))pb;
    }
    self->showNext = 0;
    self->decodeNext = 0;
    self->count = 0;
    self->shown = 0;
    self->decoding = 0;
    return self;
}

/* 0x0018bc20 (412 B) the upload of a frame's texels into the Z buffer's
   VRAM (640 wide, PSMCT32), 16-texel columns of pitch rows (height when
   0) */
void MpegDecoder_BuildUpload(MovieFrame *frame, s32 width, s32 height, s32 pitch)
{
    s32 zbp;
    s32 qwc;
    s32 cols;
    u8 *image;
    s32 x;
    s32 off;
    s32 step;

    zbp = PSXVideoCard_GetZbp(g_videoCard) << 5;
    image = (u8 *)frame->image;
    cols = width >> 4;
    qwc = (u32)(height * 64) >> 4;
    PacketBuffer_Reset(frame->upload);
    PacketBuffer_OpenCnt(frame->upload);
    PacketBuffer_OpenAD(frame->upload, 0);
    frame->bitbltbuf = PacketBuffer_AddAD(frame->upload, SCE_GS_BITBLTBUF,
                                          (u64)(u32)zbp << 32 | 10ULL << 48);
    PacketBuffer_AddAD(frame->upload, SCE_GS_TRXREG, (u64)(u32)height << 32 | 16);
    if (pitch == 0)
        pitch = height;
    step = (pitch >> 4) << 10;                              /* 16 texels x 4 B x pitch */
    for (x = 0, off = 0; x < cols << 4; x += 16, off += step) {
        PacketBuffer_OpenCnt(frame->upload);
        PacketBuffer_OpenAD(frame->upload, 0);
        PacketBuffer_AddAD(frame->upload, SCE_GS_TRXPOS, (u64)(u32)x << 32);
        PacketBuffer_AddAD(frame->upload, SCE_GS_TRXDIR, 0);
        PacketBuffer_OpenImage(frame->upload, qwc);
        PacketBuffer_Ref(frame->upload, image + off, qwc);
    }
    PacketBuffer_OpenCnt(frame->upload);
    PacketBuffer_OpenAD(frame->upload, 1);
    PacketBuffer_AddAD(frame->upload, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_Close(frame->upload);
}

/* log2 of v, rounded up (inlined twice) */
static inline s32 MpegDecoder_Log2Up(s32 v)
{
    s32 n = 0, t;

    for (t = v >> 1; t != 0; t >>= 1)
        n++;
    if (v % (s32)ldexp(1.0, n) != 0)
        n++;
    return n;
}

/* 0x0018bdc0 (864 B) the sprite drawing the frame from the Z buffer's VRAM
   at x, y (screen offset 2048 - 320, 2048 - 224), width x height */
void MpegDecoder_BuildDraw(MovieFrame *frame, s32 x, s32 y, s32 width, s32 height)
{
    s32 zbp = PSXVideoCard_GetZbp(g_videoCard) << 5;
    s32 tw = MpegDecoder_Log2Up(width);                     /* inlined */
    s32 th = MpegDecoder_Log2Up(height);                    /* inlined */
    s32 w = width, h = height;

    if (width != 640 && height != 448) {
        w = (s32)(float)width;
        h = (s32)(float)height;
    }
    PacketBuffer_Reset(frame->draw);
    PacketBuffer_OpenCnt(frame->draw);
    PacketBuffer_OpenAD(frame->draw, 1);
    PacketBuffer_AddAD(frame->draw, SCE_GS_TEST_1, 0x1001);
    PacketBuffer_AddAD(frame->draw, SCE_GS_PRIM, 0x156);    /* SPRITE, TME, ABE, FST */
    frame->alpha = PacketBuffer_AddAD(frame->draw, SCE_GS_ALPHA_1, 0x8000000044ULL);
    PacketBuffer_AddAD(frame->draw, SCE_GS_TEX0_1,
                       (u64)(s64)th << 30 | ((u64)(s64)tw << 26 | ((u64)(s64)zbp | 0x28000)) |
                       0x2000000400000000ULL);              /* TBW 10, TCC, CLD 1 */
    PacketBuffer_AddAD(frame->draw, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_AddAD(frame->draw, SCE_GS_TEX1_1, 0xffffffb500000160ULL);
    PacketBuffer_AddAD(frame->draw, SCE_GS_UV, 0x100010);
    PacketBuffer_AddAD(frame->draw, SCE_GS_RGBAQ, 0x3f80000040808080ULL);
    frame->xyz0 = PacketBuffer_AddAD(frame->draw, SCE_GS_XYZ2,
                                     (u64)(s64)(x * 16 + 0x6c00) |
                                     (u64)(s64)(y * 16 + 0x7200) << 16);
    PacketBuffer_AddAD(frame->draw, SCE_GS_UV,
                       (u64)(s64)(width << 4) | (u64)(s64)(height << 4) << 16);
    PacketBuffer_AddAD(frame->draw, SCE_GS_RGBAQ, 0x3f80000040808080ULL);
    frame->xyz1 = PacketBuffer_AddAD(frame->draw, SCE_GS_XYZ2,
                                     (u64)(s64)((x + w) * 16 + 0x6c00) |
                                     (u64)(s64)((y + h) * 16 + 0x7200) << 16);
    PacketBuffer_AddAD(frame->draw, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_Close(frame->draw);
}

/* 0x0018c120 (264 B) */
MpegDecoder *MpegDecoder_dtor(MpegDecoder *self, short flag)
{
    s32 i;

    if (self != NULL) {
        if (self->frames != NULL) {
            for (i = 0; i < 1; i++) {
                if (self->frames[i].image != NULL) {
                    Mem_Free(self->frames[i].image, kFile, 862);
                    self->frames[i].image = NULL;
                }
                if (self->frames[i].upload != NULL) {
                    PacketBuffer_dtor(self->frames[i].upload, 1);
                    self->frames[i].upload = NULL;
                }
                if (self->frames[i].draw != NULL) {
                    PacketBuffer_dtor(self->frames[i].draw, 1);
                    self->frames[i].draw = NULL;
                }
            }
            Mem_FreeUntagged(self->frames);
            self->frames = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0018c230 (140 B) emptied, the packets built for the full size at 0, 0 */
void MpegDecoder_Reset(MpegDecoder *self)
{
    s32 i;

    self->showNext = 0;
    self->decodeNext = 0;
    self->count = 0;
    self->shown = 0;
    self->decoding = 0;
    for (i = 0; i < 1; i++) {
        MpegDecoder_BuildUpload(&self->frames[i], self->width, self->height, self->height);
        MpegDecoder_BuildDraw(&self->frames[i], 0, 0, self->width, self->height);
    }
}

/* 0x0018c2c0 (180 B) the packets built for the stream's size, drawn at
   x, y */
void MpegDecoder_Setup(MpegDecoder *self, s32 x, s32 y, s32 width, s32 height, s32 pitch)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        MpegDecoder_BuildUpload(&self->frames[i], width, height, pitch);
        MpegDecoder_BuildDraw(&self->frames[i], x, y, width, height);
    }
}

/* 0x0018c380 (24 B) */
void MpegDecoder_Start(MpegDecoder *self)
{
    self->showNext = 0;
    self->decodeNext = 0;
    self->count = 0;
    self->shown = 0;
    self->decoding = 0;
}

static inline int MpegDecoder_Full(const MpegDecoder *self)
{
    return self->count == kMaxFrames;
}

/* 0x0018c3a0 (84 B) the frame to decode into, NULL when all are waiting */
MovieFrame *MpegDecoder_BeginFrame(MpegDecoder *self)
{
    if (MpegDecoder_Full(self))
        return NULL;
    self->decoding = self->decodeNext;
    self->decodeNext = 0;
    self->count++;
    return &self->frames[self->decoding];
}

/* 0x0018c400 (76 B) the frame to show, NULL when none is decoded */
MovieFrame *MpegDecoder_GetFrame(MpegDecoder *self)
{
    if ((self->count == 0) != 0)
        return NULL;
    self->shown = self->showNext;
    self->showNext = 0;
    self->count--;
    return &self->frames[self->shown];
}

/* --------------------------------------------------------------- part 2 */

/* libmpeg */
extern void  sceMpegInit(void);                                                 /* 0x003580b8 */
extern int   sceMpegCreate(sceMpeg *mp, u8 *work, s32 workSize);                /* 0x00358160 */
extern int   sceMpegDelete(sceMpeg *mp);                                        /* 0x00358368 */
extern int   sceMpegGetPicture(sceMpeg *mp, void *rgb32, s32 mbcount);          /* 0x00358398 */
extern int   sceMpegIsEnd(sceMpeg *mp);                                         /* 0x003584b0 */
extern int   sceMpegReset(sceMpeg *mp);                                         /* 0x003584d0 */
extern void *sceMpegAddCallback(sceMpeg *mp, s32 type, int (*cb)(void *, void *, void *),
                                void *data);                                    /* 0x00358578 */

/* libkernel */
typedef struct sceSifDmaData { u32 data, addr, size, mode; } sceSifDmaData;
extern void  FlushCache(int mode);                                              /* 0x0035a420 */
extern u32   sceSifSetDma(sceSifDmaData *sdd, s32 len);                         /* 0x0035a560 */
extern s32   sceSifDmaStat(u32 id);                                             /* 0x0035a540 */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 */


s32  MpegReader_PutVideo(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data);
s32  MpegReader_PutAudio(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data);
s32  MpegReader_SendToIpu(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data);
s32  MpegReader_FeedFor(MpegReader *self, sceMpeg *mp, MpegStrData *str, void *data);
void MpegReader_Reset(MpegReader *self);
void MpegReader_Reset2(MpegReader *self);
MpegDecoder *MpegDecoder_ctor(MpegDecoder *self, s32 width, s32 height);
MpegDecoder *MpegDecoder_dtor(MpegDecoder *self, short flag);
void MpegDecoder_Reset(MpegDecoder *self);
MovieFrame  *MpegDecoder_BeginFrame(MpegDecoder *self);
void MpegVideo_Reset(MpegVideo *self);
s32  MpegAudio_SendToIop(MpegAudio *self, u32 iop, const void *ee, s32 size);
s32  MpegAudio_End(MpegAudio *self);

#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define T1_MODE                 (*(volatile u32 *)0x10000810)
#define IPU_CTRL                (*(volatile s32 *)0x10002010)   /* bit 31: busy */
#define SND_STREAMS             SND_DRIVER(*(void **)((u8 *)*(void **)g_gameConfig + 0xc0))
#define MPEG_OWNER_READER(d)    (*(MpegReader **)((u8 *)(d) + 0x50))   /* PSXMediaControl.reader */
#define SND_UNIT                0x400

/* the work area libmpeg needs for w x h */
#define MPEG_WORK_SIZE(w, h)    ((w) * (s32)(h) * 9 / 2 + 0x1768)   /* the cast orders the loads */

static s32 s_audioSeconds;                      /* 0x004976e0 */

/* --------------------------------------------------------------- MpegVideo */

/* 0x0018c450 (228 B) a decoder of width x height (at most 640 x 448) for
   owner, with the work area libmpeg needs */
MpegVideo *MpegVideo_ctor(void *mem, s32 width, s32 height, void *owner)
{
    void      *p;

    width = (!(width < 640)) ? 640 : width;
    height = (!(height < 448)) ? 448 : height;
    ((MpegVideo *)mem)->work = (u8 *)Mem_AllocAligned(0x40, MPEG_WORK_SIZE(width, height), kFile, 974);
    p = Mem_New(0x20, kFile, 977);
    if (p != NULL)
        p = (__typeof__(p))MpegDecoder_ctor((MpegDecoder *)p, width, height);
    ((MpegVideo *)mem)->decoder = (__typeof__(((MpegVideo *)mem)->decoder))p;
    ((MpegVideo *)mem)->mpeg = NULL;
    ((MpegVideo *)mem)->owner = owner;
    ((MpegVideo *)mem)->field_18 = 0;
    ((MpegVideo *)mem)->reader = NULL;
    return ((MpegVideo *)mem);
}

/* 0x0018c540 (124 B) */
MpegVideo *MpegVideo_dtor(MpegVideo *self, short flag)
{
    if (self != NULL) {
        MpegDecoder_dtor(self->decoder, 1);
        self->decoder = NULL;
        if (self->work != NULL) {
            Mem_Free(self->work, kFile, 997);
            self->work = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

int MpegVideo_ErrorCallback(void *mp, void *cbdata, void *data);
int MpegVideo_NodataCallback(void *mp, void *cbdata, void *data);
int MpegVideo_BackgroundCallback(void *mp, void *cbdata, void *data);

/* 0x0018c5c0 (212 B) a libmpeg decoder created with its callbacks (error,
   no data, background), everything emptied */
void MpegVideo_Start(MpegVideo *self)
{
    self->mpeg = (sceMpeg *)Mem_New(0x48, kFile, 1007);
    sceMpegCreate(self->mpeg, self->work,
                  MPEG_WORK_SIZE(self->decoder->width, self->decoder->height));
    sceMpegAddCallback(self->mpeg, 0, MpegVideo_ErrorCallback, self->owner);
    sceMpegAddCallback(self->mpeg, 1, MpegVideo_NodataCallback, self->owner);
    sceMpegAddCallback(self->mpeg, 4, MpegVideo_BackgroundCallback, self->owner);
    MpegVideo_Reset(self);
    MpegDecoder_Reset(self->decoder);
    MpegReader_Reset(MPEG_OWNER_READER(self->owner));
    self->field_10 = 0;
}

/* 0x0018c6a0 (56 B) */
void MpegVideo_Reset(MpegVideo *self)
{
    self->state = 0;
    sceMpegReset(self->mpeg);
    MpegReader_Reset2(MPEG_OWNER_READER(self->owner));
}

/* 0x0018c6e0 (80 B) the decoder deleted; libmpeg set up again when the
   IPU is still busy */
void MpegVideo_Stop(MpegVideo *self)
{
    sceMpegDelete(self->mpeg);
    Mem_Delete(self->mpeg);
    self->mpeg = NULL;
    if ((0 > IPU_CTRL) != 0)
        sceMpegInit();
}

/* 0x0018c730 (12 B) sceMpegCbError */
int MpegVideo_ErrorCallback(void *mp, void *cbdata, void *data)
{
    (void)mp;
    (void)data;
    (void)cbdata;
    *(s32 *)((u8 *)data + 0xf4) = 1;                        /* PSXMediaControl.field_f4 */
    return 1;
}

/* 0x0018c740 (24 B) sceMpegCbNodata */
int MpegVideo_NodataCallback(void *mp, void *cbdata, void *data)
{
    return MpegReader_SendToIpu(MPEG_OWNER_READER(data), (sceMpeg *)mp, (MpegStrData *)cbdata, data);  /* unused */
}

/* 0x0018c760 (24 B) sceMpegCbBackground */
int MpegVideo_BackgroundCallback(void *mp, void *cbdata, void *data)
{
    return MpegReader_FeedFor(MPEG_OWNER_READER(data), (sceMpeg *)mp, (MpegStrData *)cbdata, data);  /* unused */
}

/* 0x0018c780 (24 B) the M2V stream's callback (PSXMediaControl_OpenFile) */
int MpegVideo_VideoCallback(void *mp, void *cbdata, void *data)
{
    return MpegReader_PutVideo(MPEG_OWNER_READER(data), (sceMpeg *)mp, (MpegStrData *)cbdata, data);  /* data again: unused */
}

/* 0x0018c7a0 (24 B) the PCM stream's callback */
int MpegVideo_PcmCallback(void *mp, void *cbdata, void *data)
{
    return MpegReader_PutAudio(MPEG_OWNER_READER(data), (sceMpeg *)mp, (MpegStrData *)cbdata, data);  /* data again: unused */
}

/* 0x0018c7c0 (252 B) a picture decoded into the next frame (timer 1
   counting scan lines meanwhile): 1, -1 on an error or when stopped, 3 at
   the end of the stream */
s32 MpegVideo_Decode(MpegVideo *self)
{
    MovieFrame *frame;
    s32         r = 1;
    s32         n;
    void       *img;

    if (sceMpegIsEnd(self->mpeg) == 0) {
        if (self->state == 1) {
            r = -1;
        } else {
            frame = MpegDecoder_BeginFrame(self->decoder);
            img = UNCACHED(frame->image);
            T1_MODE = 0x83;                                 /* H-blank clock, counting */
            T1_COUNT = 0;
            n = sceMpegGetPicture(self->mpeg, img,
                                  self->decoder->width / 16 * self->decoder->height / 16);
            frame->field_1c = self->mpeg->frameCount;
            if (n < 0)
                r = -1;
        }
        return r;
    }
    sceMpegReset(self->mpeg);
    self->state = 3;
    return 3;
}

/* --------------------------------------------------------------- MpegAudio */

/* 0x0018c8c0 (196 B) */
MpegAudio *MpegAudio_ctor(void *mem, void *owner)
{
    ((MpegAudio *)mem)->state = MPEGAUDIO_HEADER;
    ((MpegAudio *)mem)->headerLen = 0;
    ((MpegAudio *)mem)->buf = (u8 *)Mem_AllocAligned(0x40, 0xc000, kFile, 1187);
    ((MpegAudio *)mem)->zeroBuf = (u8 *)Mem_AllocAligned(0x40, 0x800, kFile, 1189);
    ((MpegAudio *)mem)->put = 0;
    ((MpegAudio *)mem)->count = 0;
    ((MpegAudio *)mem)->size = 0xc000;
    ((MpegAudio *)mem)->total = 0;
    ((MpegAudio *)mem)->iopSize = 0x6000;
    ((MpegAudio *)mem)->block = 0x800;
    ((MpegAudio *)mem)->iopPos = 0;
    ((MpegAudio *)mem)->field_5c = 0;
    ((MpegAudio *)mem)->iopSent = 0;
    ((MpegAudio *)mem)->field_64 = 0;
    ((MpegAudio *)mem)->playing = 0;
    ((MpegAudio *)mem)->startMs = 0.0f;
    ((MpegAudio *)mem)->stopMs = 0.0f;
    ((MpegAudio *)mem)->stream = -1;
    ((MpegAudio *)mem)->streamBuf = 0;
    ((MpegAudio *)mem)->owner = owner;
    ((MpegAudio *)mem)->remaining = 0;
    return ((MpegAudio *)mem);
}

/* 0x0018c990 (136 B) */
MpegAudio *MpegAudio_dtor(MpegAudio *self, short flag)
{
    if (self != NULL) {
        if (self->buf != NULL) {
            Mem_Free(self->buf, kFile, 1223);
            self->buf = NULL;
        }
        if (self->zeroBuf != NULL) {
            Mem_Free(self->zeroBuf, kFile, 1228);
            self->zeroBuf = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the clock in milliseconds: timer 0 (576 kHz) and its overflows
   (inlined three times) */
static inline u32 MpegAudio_Clock(void)
{
    u32 overflows, count;

    DIntr();
    overflows = g_timer0Overflows;
    count = T0_COUNT;
    EIntr();
    return (u32)((float)(count + overflows * 0xe100) * 0.0017361111f);
}

/* MpegAudio_Clock stored straight into its destination (MpegAudio_Update: no return local) */
static inline void MpegAudio_ClockTo(u32 *dst)
{
    u32 overflows, count;

    DIntr();
    overflows = g_timer0Overflows;
    count = T0_COUNT;
    EIntr();
    *dst = (u32)((float)(count + overflows * 0xe100) * 0.0017361111f);
}

/* 0x0018ca20 (212 B) emptied, a sound driver stream taken, its IOP buffer
   cleared with a block of zeros */
void MpegAudio_Start(MpegAudio *self)
{
    self->state = MPEGAUDIO_HEADER;
    self->headerLen = 0;
    self->put = 0;
    self->count = 0;
    self->size = 0xc000;
    self->total = 0;
    self->iopSize = 0x6000;
    self->block = 0x800;
    self->iopPos = 0;
    self->field_5c = 0;
    self->iopSent = 0;
    self->stream = RainbowPS2Snd_PcmAlloc(SND_STREAMS);
    self->streamBuf = RainbowPS2Snd_PcmBuffer(SND_STREAMS, self->stream);
    self->iopBuf = self->streamBuf;
    self->iopZero = sceSifAllocIopHeap(self->block);
    MpegAudio_SendToIop(self, self->iopZero, self->zeroBuf, self->block);
    self->field_64 = 0;
    self->playing = 0;
    self->startMs = 0.0f;
    self->stopMs = 0.0f;
    s_audioSeconds = 0;
}

/* 0x0018cb00 (68 B) */
void MpegAudio_Close(MpegAudio *self)
{
    RainbowPS2Snd_PcmStop(SND_STREAMS, self->stream);
    sceSifFreeIopHeap(self->iopZero);
}

/* 0x0018cb50 (356 B) the stream stopped, everything emptied */
s32 MpegAudio_Stop(MpegAudio *self)
{
    RainbowPS2Snd_PcmStop(SND_STREAMS, self->stream);
    self->stopMs = (float)MpegAudio_Clock();                /* inlined */
    self->state = MPEGAUDIO_HEADER;
    self->headerLen = 0;
    self->put = 0;
    self->count = 0;
    self->total = 0;
    self->iopPos = 0;
    self->field_5c = 0;
    self->iopSent = 0;
    self->playing = 0;
    self->field_64 = 0;
    self->startMs = 0.0f;
    self->stopMs = 0.0f;
    return 1;
}

/* 0x0018ccc0 (20 B) the IOP buffer filled once */
s32 MpegAudio_IsReady(MpegAudio *self)
{
    return self->iopSent >= self->iopSize;
}

/* 0x0018cce0 (352 B) playing started once the IOP buffer is full; 1 then */
s32 MpegAudio_Started(MpegAudio *self)
{
    if (self->state == MPEGAUDIO_PRESET && MpegAudio_IsReady(self)) {
        RainbowPS2Snd_PcmPlay(SND_STREAMS, self->stream);
        self->state = MPEGAUDIO_PLAYING;
        self->startMs = (float)MpegAudio_Clock();           /* inlined */
        self->field_64 = 0;
        self->playing = 1;
        return 1;
    }
    return 0;
}

/* 0x0018ce40 (84 B) the stream stopped at the end of the data */
s32 MpegAudio_End(MpegAudio *self)
{
    if (self->state == MPEGAUDIO_PLAYING) {
        RainbowPS2Snd_PcmStop(SND_STREAMS, self->stream);
        self->state = MPEGAUDIO_DONE;
    }
    return 1;
}

/* 0x0018cea0 (188 B) where the next PCM goes: the rest of the header
   while it is read, else the free space of the ring buffer (in two pieces
   when it wraps) */
void MpegAudio_BeginPut(MpegAudio *self, u8 **p0, s32 *n0, u8 **p1, s32 *n1)
{
    s32 space;

    if (self->state == MPEGAUDIO_HEADER) {
        *p0 = (u8 *)&self->header + self->headerLen;
        *n0 = 0x28 - self->headerLen;
        *p1 = self->buf;
        *n1 = self->size;
        return;
    }
    space = self->size - self->count;
    if (!(self->size - self->put < space)) {
        *p0 = self->buf + self->put;
        *n0 = space;
        *p1 = NULL;
        *n1 = 0;
    } else {
        *p0 = self->buf + self->put;
        *n0 = self->size - self->put;
        *p1 = self->buf;
        *n1 = space - (self->size - self->put);
    }
}

/* 0x0018cf60 (144 B) n bytes put: the header first (its data size kept
   once complete), the rest into the ring buffer */
void MpegAudio_EndPut(MpegAudio *self, s32 n)
{
    s32 k;

    if (self->state == MPEGAUDIO_HEADER) {
        k = 0x28 - self->headerLen;
        if (n < k)
            k = n;
        self->headerLen += k;
        if (!(self->headerLen < 0x28)) {
            self->state = MPEGAUDIO_PRESET;
            self->remaining = *(s32 *)(self->header + 0x24);
        }
        n -= k;
    }
    self->put = (self->put + n) % self->size;
    self->count += n;
    self->total += n;
}

/* 0x0018d370 (216 B) the free area of the IOP buffer behind the play
   position pos, whole SND_UNITs (in two pieces when it wraps) */
void MpegAudio_IopArea(MpegAudio *self, u32 *pd0, s32 *d0, u32 *pd1, s32 *d1, s32 pos)
{
    s32 len = (pos + self->iopSize - self->iopPos - SND_UNIT) % self->iopSize;
    s32 ahead = pos - self->iopPos;

    if (!(ahead < 0 || !(ahead < SND_UNIT)))
        {
        *pd0 = self->iopBuf;
        *d0 = 0;
        *pd1 = self->iopBuf;
        *d1 = 0;
    }
    else
        {
        len = len / SND_UNIT * SND_UNIT;
        if (!(self->iopSize - self->iopPos < len))
        {
            *pd0 = self->iopBuf + self->iopPos;
            *d0 = len;
            *pd1 = 0;
            *d1 = 0;
        }
    else
        {
            *pd0 = self->iopBuf + self->iopPos;
            *d0 = self->iopSize - self->iopPos;
            *pd1 = self->iopBuf;
            *d1 = len - (self->iopSize - self->iopPos);
        }
    }
}

/* 0x0018d450 (384 B) PCM (ps0/s0, ps1/s1) sent into the IOP areas
   (pd0/d0, pd1/d1), as much as fits; the bytes sent */
s32 MpegAudio_SendToIop2(MpegAudio *self, u32 pd0, s32 d0, u32 pd1, s32 d1, u8 *ps0, s32 s0,
                         u8 *ps1, s32 s1)
{
    s32 diff;

    if (d0 + d1 < s0 + s1) {
        diff = (s0 + s1) - (d0 + d1);
        if (!(diff < s1)) {
            s0 -= diff - s1;
            s1 = 0;
        } else {
            s1 -= diff;
        }
    }
    diff = d0 - s0;
    if (s0 >= d0) {
        MpegAudio_SendToIop(self, pd0, ps0, d0);
        MpegAudio_SendToIop(self, pd1, ps0 + d0, s0 - d0);
        MpegAudio_SendToIop(self, pd1 + s0 - d0, ps1, s1);
    } else {
        if (!(s1 < diff)) {
            MpegAudio_SendToIop(self, pd0, ps0, s0);
            MpegAudio_SendToIop(self, pd0 + s0, ps1, diff);
            MpegAudio_SendToIop(self, pd1, ps1 + d0 - s0, s1 - diff);
        } else {
            MpegAudio_SendToIop(self, pd0, ps0, s0);
            MpegAudio_SendToIop(self, pd0 + s0, ps1, s1);
        }
    }
    return s0 + s1;
}

/* 0x0018cff0 (892 B) the PCM buffered sent on to the IOP behind the play
   position (whole SND_UNITs); the stream ended when all its data is sent;
   the bytes sent */
s32 MpegAudio_Update(MpegAudio *self)
{
    u32 pd0, pd1;
    s32 d0, d1, s0, s1, count;
    u8 *ps0;
    s32 sent = 0;
    static u32 s_lastMs = 0;                    /* 0x004976e8, guarded */
    static u32 s_nowMs = 0;                     /* 0x004976f0, guarded */
    static s32 s_bytesThisSecond = 0;           /* 0x004976f8, guarded */

    switch (self->state) {
    case MPEGAUDIO_HEADER:
        return 0;
    case MPEGAUDIO_PRESET:
        pd0 = self->iopBuf + self->iopSent % self->iopSize;
        d0 = self->iopSize - self->iopSent;
        pd1 = 0;
        d1 = 0;
        break;
    case MPEGAUDIO_PLAYING:
        {
            u32 pos = RainbowPS2Snd_PcmPosition(SND_STREAMS, self->stream);

            pos -= self->iopBuf;
            MpegAudio_IopArea(self, &pd0, &d0, &pd1, &d1, pos);
        }
        break;
    case MPEGAUDIO_3:
        return 0;
    case MPEGAUDIO_DONE:
        return 0;
    default:
        break;                                              /* the areas left unset */
    }
    ps0 = self->buf + (self->put - self->count + self->size) % self->size;
    count = self->count / SND_UNIT * SND_UNIT;
    s0 = self->buf + self->size - ps0;
    s0 = (!(s0 < count)) ? count : s0;
    s1 = count - s0;
    if (!(d0 + d1 < SND_UNIT) && !(s0 + s1 < SND_UNIT))
        sent = MpegAudio_SendToIop2(self, pd0, d0, pd1, d1, ps0, s0, self->buf, s1);
    self->count -= sent;
    self->iopSent += sent;
    self->iopPos = (self->iopPos + sent) % self->iopSize;
    MpegAudio_ClockTo(&s_nowMs);                            /* inlined */
    s_bytesThisSecond += sent;
    if (!((s32)(s_nowMs - s_lastMs) <= 1000)) {
        s_lastMs = s_nowMs;
        s_bytesThisSecond = 0;
        s_audioSeconds++;
    }
    self->remaining -= sent;
    if (self->remaining <= 0)
        MpegAudio_End(self);
    return sent;
}

/* 0x0018d5d0 (124 B) size bytes from ee to the IOP by SIF DMA, waited for;
   size, 0 when none */
s32 MpegAudio_SendToIop(MpegAudio *self, u32 iop, const void *ee, s32 size)
{
    sceSifDmaData dma;
    u32           id;

    (void)self;
    if (!(size > 0))
        return 0;
    dma.data = (u32)ee;
    dma.addr = iop;
    dma.size = size;
    dma.mode = 0;
    FlushCache(0);
    id = sceSifSetDma(&dma, 1);
    while (sceSifDmaStat(id) >= 0)
        ;
    return size;
}

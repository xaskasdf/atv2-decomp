/* mpeg_video.h - the movie classes of TU PSXMpegVideo.cpp (0x18afe0-
 * 0x18d64f), used by PSXMediaControl: the file streamed from the disc
 * (MpegFile), the reader demultiplexing it into the video ring buffer fed
 * to the IPU and into the audio buffer (MpegReader), the decoded frames
 * with their upload and draw packets (MpegDecoder, MovieFrame), and the
 * libmpeg decoder (MpegVideo) and SPU2 audio (MpegAudio).
 */
#ifndef CURATED_MPEG_VIDEO_H
#define CURATED_MPEG_VIDEO_H

#include "curated/psx_render.h"

typedef struct sceMpeg { s32 width, height, frameCount; } sceMpeg;      /* libmpeg's, head */

/* sceMpegCbDataStr: a demultiplexed packet */
typedef struct MpegStrData {
    s32         type;               /* +0x00 */
    u8         *header;             /* +0x04 */
    u8         *data;               /* +0x08 */
    u32         len;                /* +0x0c */
} MpegStrData;

/* a file opened for streaming (0x140 B): from the disc through the CD
   stream, or read whole into memory */
typedef struct MpegFile {
    char        name[0x100];        /* +0x000 */
    void       *fp;                 /* +0x100 while opening */
    s32         size;               /* +0x104 */
    u32         lsn;                /* +0x108 sceCdlFILE */
    u32         cdSize;             /* +0x10c */
    char        cdName[16];         /* +0x110 */
    u8          date[8];            /* +0x120 */
    s32         flag;               /* +0x128 */
    u32         iopRing;            /* +0x12c the CD stream's buffer (IOP heap) */
    s32         inMemory;           /* +0x130 */
    u8         *data;               /* +0x134 in memory */
    u8         *cur;                /* +0x138 */
    u8         *end;                /* +0x13c */
} MpegFile;

/* a decoded frame and its packets (0x20 B) */
typedef struct MovieFrame {
    void       *image;              /* +0x00 32-bit texels, decoded by the IPU */
    void       *upload;             /* +0x04 a PacketBuffer sending them to the Z buffer's VRAM */
    u64        *bitbltbuf;          /* +0x08 its BITBLTBUF A+D pair */
    void       *draw;               /* +0x0c a PacketBuffer drawing them as a sprite */
    u64        *alpha;              /* +0x10 its ALPHA_1 pair */
    u64        *xyz0;               /* +0x14 its XYZ2 pairs */
    u64        *xyz1;               /* +0x18 */
    s32         field_1c;           /* +0x1c */
} MovieFrame;

/* the frames (one) between decoding and showing (0x20 B) */
typedef struct MpegDecoder {
    MovieFrame *frames;             /* +0x00 */
    s32         showNext;           /* +0x04 */
    s32         decodeNext;         /* +0x08 */
    s32         count;              /* +0x0c decoded, not shown */
    s32         shown;              /* +0x10 */
    s32         decoding;           /* +0x14 */
    s32         width;              /* +0x18 at most 640 */
    s32         height;             /* +0x1c at most 448 */
} MpegDecoder;

/* the PCM audio (0x84 B): the stream's header, a ring buffer of PCM, and
   its transfer to the sound driver's stream buffer on the IOP */
typedef struct MpegAudio {
    s32         state;              /* +0x00 MPEGAUDIO_* */
    u8          header[0x28];       /* +0x04 the stream's; +0x24: its data bytes */
    s32         headerLen;          /* +0x2c */
    u8         *buf;                /* +0x30 0xc000 B */
    s32         put;                /* +0x34 */
    s32         count;              /* +0x38 */
    s32         size;               /* +0x3c */
    s32         total;              /* +0x40 */
    u8         *zeroBuf;            /* +0x44 0x800 B */
    u32         iopBuf;             /* +0x48 the stream's buffer */
    u32         iopZero;            /* +0x4c IOP heap, 0x800 B */
    s32         iopSize;            /* +0x50 0x6000 */
    s32         block;              /* +0x54 0x800 */
    s32         iopPos;             /* +0x58 */
    s32         field_5c;           /* +0x5c */
    s32         iopSent;            /* +0x60 */
    s32         field_64;           /* +0x64 */
    s32         playing;            /* +0x68 */
    float       startMs;            /* +0x6c */
    float       stopMs;             /* +0x70 */
    s32         stream;             /* +0x74 the sound driver's, -1 */
    u32         streamBuf;          /* +0x78 */
    s32         remaining;          /* +0x7c data bytes not sent */
    void       *owner;              /* +0x80 the PSXMediaControl */
} MpegAudio;

#define MPEGAUDIO_HEADER    0       /* the stream's header being read */
#define MPEGAUDIO_PRESET    1       /* filling the IOP buffer */
#define MPEGAUDIO_PLAYING   2
#define MPEGAUDIO_3         3
#define MPEGAUDIO_DONE      4

typedef struct MpegVideo {          /* 0x20 B */
    u8         *work;               /* +0x00 libmpeg's work area */
    sceMpeg    *mpeg;               /* +0x04 */
    MpegDecoder *decoder;           /* +0x08 */
    s32         state;              /* +0x0c 1 stopped, 3 at the end */
    s32         field_10;           /* +0x10 */
    void       *owner;              /* +0x14 the PSXMediaControl, the callbacks' data */
    s32         field_18;           /* +0x18 scan lines the reader is fed a frame */
    struct MpegReader *reader;      /* +0x1c */
} MpegVideo;

/* the demultiplexer (0x24 B) */
typedef struct MpegReader {
    u8         *sectors;            /* +0x00 0x4000 B read at a time */
    u8         *ring;               /* +0x04 0x60000 B of video for the IPU */
    u8         *writePos;           /* +0x08 */
    u8         *dmaPos;             /* +0x0c the IPU's last transfer */
    u8         *readPos;            /* +0x10 */
    s32         pending;            /* +0x14 bytes of sectors not demultiplexed */
    MpegFile   *file;               /* +0x18 */
    MpegVideo  *video;              /* +0x1c */
    MpegAudio  *audio;              /* +0x20 */
} MpegReader;

#define MPEG_RING_SIZE          0x60000

#endif

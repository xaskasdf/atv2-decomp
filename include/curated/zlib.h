/* zlib.h - the zlib the game links (version "1.0", the 1.0.4-era code; our
 * curated copies of its modules adler32.cpp .. zutil.cpp, 0x3458f0-0x34cfbf,
 * linked in alphabetical order; the functions no one calls - deflateInit2_
 * (inlined into deflateInit_), deflateSetDictionary, deflateParams,
 * deflateCopy, inflateSetDictionary, inflateSync, zlibVersion, zError -
 * were dropped by the linker). This compiler's long is 64 bits, so uLong
 * is and the z_stream is 0x48 bytes. Used by ZLibCompression.cpp and
 * DataAccess.cpp (the archives' blocks).
 */
#ifndef CURATED_ZLIB_H
#define CURATED_ZLIB_H

#include "types.h"

#define ZLIB_VERSION            "1.0"

typedef u8      Byte;
typedef u32     uInt;
typedef u64     uLong;
typedef Byte    Bytef;
typedef char    charf;
typedef int     intf;
typedef uInt    uIntf;
typedef uLong   uLongf;
typedef void   *voidpf;

typedef void *(*alloc_func)(void *opaque, u32 items, u32 size);
typedef void  (*free_func)(void *opaque, void *address);

typedef struct z_stream_s {
    const u8   *next_in;            /* +0x00 next input byte */
    u32         avail_in;           /* +0x04 bytes available at next_in */
    u64         total_in;           /* +0x08 bytes read so far */
    u8         *next_out;           /* +0x10 next output byte */
    u32         avail_out;          /* +0x14 room left at next_out */
    u64         total_out;          /* +0x18 bytes written so far */
    char       *msg;                /* +0x20 the last error's message (NULL none) */
    void       *state;              /* +0x24 deflate_state / inflate_state */
    alloc_func  zalloc;             /* +0x28 (NULL: zcalloc) */
    free_func   zfree;              /* +0x2c (NULL: zcfree) */
    void       *opaque;             /* +0x30 passed to them */
    s32         data_type;          /* +0x34 Z_BINARY / Z_ASCII guess (deflate) */
    u64         adler;              /* +0x38 adler32 of the data */
    u64         reserved;           /* +0x40 */
} z_stream;

typedef z_stream *z_streamp;

/* flush values */
#define Z_NO_FLUSH              0
#define Z_PARTIAL_FLUSH         1
#define Z_SYNC_FLUSH            2
#define Z_FULL_FLUSH            3
#define Z_FINISH                4

/* return codes */
#define Z_OK                    0
#define Z_STREAM_END            1
#define Z_NEED_DICT             2
#define Z_ERRNO                 (-1)
#define Z_STREAM_ERROR          (-2)
#define Z_DATA_ERROR            (-3)
#define Z_MEM_ERROR             (-4)
#define Z_BUF_ERROR             (-5)
#define Z_VERSION_ERROR         (-6)

#define Z_NO_COMPRESSION        0
#define Z_BEST_SPEED            1
#define Z_BEST_COMPRESSION      9
#define Z_DEFAULT_COMPRESSION   (-1)

#define Z_FILTERED              1
#define Z_HUFFMAN_ONLY          2
#define Z_DEFAULT_STRATEGY      0

#define Z_BINARY                0
#define Z_ASCII                 1
#define Z_UNKNOWN               2

#define Z_DEFLATED              8
#define Z_NULL                  0

u64   adler32(u64 adler, const u8 *buf, u32 len);                               /* 0x003458f0 */
int   deflateInit_(z_stream *strm, int level, const char *version,
                   int stream_size);                                            /* 0x00345a90 */
int   deflateReset(z_stream *strm);                                             /* 0x00345d90 */
int   deflate(z_stream *strm, int flush);                                       /* 0x00345f50 */
int   deflateEnd(z_stream *strm);                                               /* 0x003462d0 */
int   inflateReset(z_stream *z);                                                /* 0x00349340 */
int   inflateEnd(z_stream *z);                                                  /* 0x003493b0 */
int   inflateInit2_(z_stream *z, int w, const char *version, int stream_size);  /* 0x00349430 */
int   inflateInit_(z_stream *z, const char *version, int stream_size);          /* 0x003495a0 */
int   inflate(z_stream *z, int f);                                              /* 0x003495b0 */

#define deflateInit(strm, level) \
    deflateInit_((strm), (level), ZLIB_VERSION, sizeof(z_stream))
#define inflateInit(strm)       inflateInit_((strm), ZLIB_VERSION, sizeof(z_stream))

#endif /* CURATED_ZLIB_H */

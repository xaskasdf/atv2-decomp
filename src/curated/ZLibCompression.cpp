/* ZLibCompression.cpp - curated reconstruction of TU "ZLibCompression.cpp"
 * (0x187880-0x187a0f, asserts at 0x4209a0): one-shot zlib compression of
 * DataAccess's archive blocks, through the game's allocator. The zlib
 * linked in is 1.0 (curated/zlib.h, src/zlib/adler32.c .. zutil.c at
 * 0x3458f0-0x34cfbf); its uLong is 64 bits with this compiler, so the
 * z_stream is 0x48 bytes.
 * PSXTextureTransfer.cpp ends before it; PSXWater.cpp follows at 0x187a10.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"                /* Mem_*, memset */
#include "curated/zlib.h"

extern void *Mem_Calloc(u32 count, u32 size, const char *file, int line);      /* 0x00103d80 */

static const char kFile[] = "ZLibCompression.cpp";

/* 0x00187880 (24 B) */
static void *ZLib_Alloc(void *opaque, u32 items, u32 size)
{
    (void)opaque;
    return Mem_Calloc(items, size, kFile, 14);
}

/* 0x001878a0 (24 B) */
static void ZLib_Free(void *opaque, void *address)
{
    (void)opaque;
    Mem_Free(address, kFile, 19);
}

/* 0x001878c0 (164 B) n bytes of src deflated into dst (n bytes at most);
   the bytes written */
s32 ZLib_Compress(const void *src, void *dst, s32 n)
{
    z_stream strm;
    s32      packed;

    memset(&strm, 0, sizeof(strm));
    strm.next_in = (const u8 *)src;
    strm.next_out = (u8 *)dst;
    strm.avail_in = n;
    strm.avail_out = n;
    strm.zalloc = ZLib_Alloc;
    strm.zfree = ZLib_Free;
    deflateInit(&strm, Z_DEFAULT_COMPRESSION);
    deflate(&strm, Z_FINISH);
    packed = (s32)strm.total_out;
    deflateEnd(&strm);
    return packed;
}

/* 0x00187970 (152 B) src inflated into dst (dstSize bytes; no more read
   from src) */
void ZLib_Uncompress(void *dst, const void *src, s32 dstSize)
{
    z_stream strm;

    memset(&strm, 0, sizeof(strm));
    strm.next_in = (const u8 *)src;
    strm.next_out = (u8 *)dst;
    strm.avail_in = dstSize;
    strm.avail_out = dstSize;
    strm.zalloc = ZLib_Alloc;
    strm.zfree = ZLib_Free;
    inflateInit(&strm);
    inflate(&strm, Z_FINISH);
    inflateEnd(&strm);
}

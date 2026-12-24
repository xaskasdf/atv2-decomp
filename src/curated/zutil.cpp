/* zutil.cpp - curated reconstruction of zlib's zutil.c (0x34cfa0-
 * 0x34cfbf; the TU name is zlib's): the error messages and the default
 * allocator (the C library's calloc and free). The last of zlib's
 * modules (zlibVersion and zError were not linked); trees.cpp ends before
 * it, and the C++ runtime's array helpers (__destroy_new_array 0x34cfc0
 * on) follow.
 *
 * Checked against the disassembly.
 */
/* Matching note (2026-11-15): this zlib module came prebuilt from another
 * toolchain than the game's MWCC - its register moves are `paddub rd, rs,
 * zero` and it saves ra with `sq`. MWCC 3.0, 3.0.1 and 3.0.3 and ee-gcc
 * 2.9-991111, 2.95.x and 3.2 were tried and none reproduces it. So under
 * MWCC (unless ZLIB_C is defined) each function is its original instructions
 * transcribed as an `asm` function by tools/zasm.py; the reconstructed C is
 * kept under #else, for other compilers and the port, and still compiles.
 * In the asm, calls are symbolic but data addresses are the original's
 * absolute lui/addiu immediates and gp offsets, so these functions are not
 * relocatable as they stand: a relinked build must keep zlib's data where it
 * was, or use the C. Lines MWCC would assemble differently (div/divu are
 * macros, `or rd, rs, zero` becomes daddu, a nop outside a delay slot is
 * dropped) are `.word`s with the instruction in a comment, and each function
 * sits in `#pragma peephole off` / `global_optimizer off` because MWCC also
 * rewrites asm blocks (it folded a load through a register the call had
 * clobbered).
 */
#include "curated/zlib_internal.h"

extern void *calloc(u32 n, u32 size);                                           /* 0x003695b8 */
extern void  free(void *p);                                                     /* 0x0036bdf0 */

const char *z_errmsg[10] = {                    /* 0x00410770 */
    "need dictionary",                          /* Z_NEED_DICT       2  */
    "stream end",                               /* Z_STREAM_END      1  */
    "",                                         /* Z_OK              0  */
    "file error",                               /* Z_ERRNO         (-1) */
    "stream error",                             /* Z_STREAM_ERROR  (-2) */
    "data error",                               /* Z_DATA_ERROR    (-3) */
    "insufficient memory",                      /* Z_MEM_ERROR     (-4) */
    "buffer error",                             /* Z_BUF_ERROR     (-5) */
    "incompatible version",                     /* Z_VERSION_ERROR (-6) */
    ""};

/* 0x0034cfa0 (12 B) the default allocator: items * size zeroed bytes */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void *zcalloc(void *opaque, u32 items, u32 size)
{
    .set noreorder
    paddub a0, a1, zero
    j calloc
    paddub a1, a2, zero
}
#pragma pop
#else
void *zcalloc(void *opaque, u32 items, u32 size)
{
    if (opaque)
        items += size - size;                   /* make compiler happy */
    return calloc(items, size);
}
#endif

/* 0x0034cfb0 (8 B) the default free */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void zcfree(void *opaque, void *ptr)
{
    .set noreorder
    j free
    paddub a0, a1, zero
}
#pragma pop
#else
void zcfree(void *opaque, void *ptr)
{
    free(ptr);
    if (opaque)
        return;                                 /* make compiler happy */
}
#endif

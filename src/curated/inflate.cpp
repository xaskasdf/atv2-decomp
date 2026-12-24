/* inflate.cpp - curated reconstruction of zlib's inflate.c (0x349340-
 * 0x349b3f; the TU name is zlib's): the decompressor's stream - the zlib
 * header (method, window size, preset dictionary flag), the blocks handed
 * to inflate_blocks, the adler32 trailer. inflateSetDictionary and
 * inflateSync were not linked; inflate's flush argument is not used.
 * inffast.cpp ends before it; inftrees.cpp follows.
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

static const char my_version[] = ZLIB_VERSION;         /* 0x00447a60 */

/* 0x00349340 (100 B) the stream back at its start (the header next unless
   nowrap) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflateReset(z_stream *z)
{
    .set noreorder
    addiu sp, sp, -32
    paddub a1, a0, zero
    beq a1, zero, L_34935c
    sq ra, 0(sp)
    lw v0, 36(a1)
    bne v0, zero, L_349364
    nop
L_34935c:
    beq zero, zero, L_349398
    addiu v0, zero, -2
L_349364:
    sd zero, 24(a1)
    sd zero, 8(a1)
    sw zero, 32(a1)
    lw a0, 36(a1)
    addiu v1, zero, 7
    lw v0, 24(a0)
    movz v1, zero, v0
    sb v1, 0(a0)
    lw v0, 36(a1)
    lw a0, 32(v0)
    jal inflate_blocks_reset
    addiu a2, sp, 24
    paddub v0, zero, zero
L_349398:
    lq ra, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
int inflateReset(z_stream *z)
{
    uLong c;

    if (z == Z_NULL || z->state == Z_NULL)
        return Z_STREAM_ERROR;
    z->total_in = z->total_out = 0;
    z->msg = Z_NULL;
    inflate_state *st = (inflate_state *)z->state;
    st->mode = st->nowrap ? INF_BLOCKS : INF_METHOD;
    inflate_blocks_reset(st->blocks, z, &c);
    return Z_OK;
}
#endif

/* 0x003493b0 (120 B) the stream's state freed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflateEnd(z_stream *z)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 16(sp)
    sq s0, 0(sp)
    paddub s0, a0, zero
    beq s0, zero, L_3493e4
    addiu v0, zero, -2
    lw v1, 36(s0)
    beq v1, zero, L_3493e0
    nop
    lw v0, 44(s0)
    bne v0, zero, L_3493ec
    nop
L_3493e0:
    addiu v0, zero, -2
L_3493e4:
    beq zero, zero, L_34941c
    lq ra, 16(sp)
L_3493ec:
    lw a0, 32(v1)
    beq a0, zero, L_349400
    paddub a1, s0, zero
    jal inflate_blocks_free
    addiu a2, sp, 40
L_349400:
    lw a0, 48(s0)
    lw v0, 44(s0)
    jalr ra, v0
    lw a1, 36(s0)
    sw zero, 36(s0)
    paddub v0, zero, zero
    lq ra, 16(sp)
L_34941c:
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int inflateEnd(z_stream *z)
{
    uLong c;

    if (z == Z_NULL || z->state == Z_NULL || z->zfree == Z_NULL)
        return Z_STREAM_ERROR;
    inflate_state *st = (inflate_state *)z->state;
    if (st->blocks != Z_NULL)
        inflate_blocks_free(st->blocks, z, &c);
    ZFREE(z, z->state);
    z->state = Z_NULL;
    return Z_OK;
}
#endif

/* 0x00349430 (360 B) a stream with a 2^w byte window (w < 0: -w and no
   zlib header or check) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflateInit2_(z_stream *z, int w, const char *version, int stream_size)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s1, a0, zero
    beq a2, zero, L_34946c
    paddub s0, a1, zero
    lui at, 0x44
    lb v1, 0(a2)
    lb v0, 31328(at)
    bne v1, v0, L_349470
    addiu v0, zero, -6
    addiu v0, zero, 72
    beq a3, v0, L_349478
    nop
L_34946c:
    addiu v0, zero, -6
L_349470:
    beq zero, zero, L_349588
    lq ra, 32(sp)
L_349478:
    bne s1, zero, L_349488
    addiu v0, zero, -2
    beq zero, zero, L_349584
    nop
L_349488:
    sw zero, 32(s1)
    lw v0, 40(s1)
    bne v0, zero, L_3494a4
    lui v0, 0x35
    addiu v0, v0, -12384
    sw v0, 40(s1)
    sw zero, 48(s1)
L_3494a4:
    lw v0, 44(s1)
    bne v0, zero, L_3494b8
    lui v0, 0x35
    addiu v0, v0, -12368
    sw v0, 44(s1)
L_3494b8:
    lw a0, 48(s1)
    lw v0, 40(s1)
    addiu a1, zero, 1
    jalr ra, v0
    addiu a2, zero, 40
    bne v0, zero, L_3494dc
    sw v0, 36(s1)
    beq zero, zero, L_349584
    addiu v0, zero, -4
L_3494dc:
    lw v0, 36(s1)
    sw zero, 32(v0)
    lw v0, 36(s1)
    bgez s0, L_349500
    sw zero, 24(v0)
    lw v0, 36(s1)
    addiu v1, zero, 1
    subu s0, zero, s0
    sw v1, 24(v0)
L_349500:
    slti v0, s0, 8
    bne v0, zero, L_349518
    paddub a0, s1, zero
    slti at, s0, 16
    bne at, zero, L_349528
    nop
L_349518:
    jal inflateEnd
    nop
    beq zero, zero, L_349584
    addiu v0, zero, -2
L_349528:
    lw v0, 36(s1)
    sw s0, 28(v0)
    lw v0, 36(s1)
    lw v0, 24(v0)
    beq v0, zero, L_349548
    lui v0, 0x34
    beq zero, zero, L_34954c
    paddub a1, zero, zero
L_349548:
    addiu a1, v0, 22768
L_34954c:
    addiu v0, zero, 1
    sllv a2, v0, s0
    jal inflate_blocks_new
    paddub a0, s1, zero
    lw v1, 36(s1)
    bne v0, zero, L_349578
    sw v0, 32(v1)
    jal inflateEnd
    paddub a0, s1, zero
    beq zero, zero, L_349584
    addiu v0, zero, -4
L_349578:
    jal inflateReset
    paddub a0, s1, zero
    paddub v0, zero, zero
L_349584:
    lq ra, 32(sp)
L_349588:
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int inflateInit2_(z_stream *z, int w, const char *version, int stream_size)
{
    if (version == Z_NULL || version[0] != my_version[0] || stream_size != sizeof(z_stream))
        return Z_VERSION_ERROR;

    /* initialize state */
    if (z == Z_NULL)
        return Z_STREAM_ERROR;
    z->msg = Z_NULL;
    if (z->zalloc == Z_NULL) {
        z->zalloc = zcalloc;
        z->opaque = (void *)0;
    }
    if (z->zfree == Z_NULL)
        z->zfree = zcfree;
    if ((z->state = ZALLOC(z, 1, sizeof(inflate_state))) == Z_NULL)
        return Z_MEM_ERROR;
    inflate_state *st = (inflate_state *)z->state;
    st->blocks = Z_NULL;

    /* the undocumented nowrap option (no zlib header or check) */
    st->nowrap = 0;
    if (w < 0) {
        w = -w;
        st->nowrap = 1;
    }

    /* the window size */
    if (w < 8 || w > 15) {
        inflateEnd(z);
        return Z_STREAM_ERROR;
    }
    st->wbits = (uInt)w;

    /* the blocks decoder */
    if ((st->blocks = inflate_blocks_new(z, st->nowrap ? (check_func)Z_NULL : adler32,
                                         (uInt)1 << w)) == Z_NULL) {
        inflateEnd(z);
        return Z_MEM_ERROR;
    }

    /* reset state */
    inflateReset(z);
    return Z_OK;
}
#endif

/* 0x003495a0 (16 B) a stream with the 32K window */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflateInit_(z_stream *z, const char *version, int stream_size)
{
    .set noreorder
    paddub a3, a2, zero
    paddub a2, a1, zero
    j inflateInit2_
    addiu a1, zero, 15
}
#pragma pop
#else
int inflateInit_(z_stream *z, const char *version, int stream_size)
{
    return inflateInit2_(z, DEF_WBITS, version, stream_size);
}
#endif

#undef NEEDBYTE
#undef NEXTBYTE
#define NEEDBYTE                { if (z->avail_in == 0) return r; r = Z_OK; }
#define NEXTBYTE                (z->avail_in--, z->total_in++, *z->next_in++)

/* 0x003495b0 (1412 B) as much input decompressed as possible: Z_OK,
   Z_STREAM_END after the trailer, Z_NEED_DICT, Z_BUF_ERROR, Z_DATA_ERROR,
   Z_STREAM_ERROR */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate(z_stream *z, int f)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    paddub s1, a0, zero
    beq s1, zero, L_3495e0
    sq s0, 0(sp)
    lw v0, 36(s1)
    beq v0, zero, L_3495e4
    addiu v0, zero, -2
    lw v0, 0(s1)
    bne v0, zero, L_3495ec
    addiu s0, zero, -5
L_3495e0:
    addiu v0, zero, -2
L_3495e4:
    beq zero, zero, L_349b24
    lq ra, 32(sp)
L_3495ec:
    lw a0, 36(s1)
    lbu v0, 0(a0)
    sltiu at, v0, 14
    beql at, zero, L_349b20
    addiu v0, zero, -2
    lui v1, 0x44
    sll v0, v0, 0x2
    addiu v1, v1, 31488
    addu v0, v0, v1
    lw v0, 0(v0)
    jr v0
    nop
    .word 0x00000000  /* nop */
    lw v0, 4(s1)
    bnel v0, zero, L_349634
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_349634:
    sw v0, 4(s1)
    ld v1, 8(s1)
    addiu v0, zero, 8
    paddub s0, zero, zero
    daddiu v1, v1, 1
    sd v1, 8(s1)
    lw a0, 0(s1)
    addiu v1, a0, 1
    sw v1, 0(s1)
    lbu a1, 0(a0)
    lw a0, 36(s1)
    andi v1, a1, 0xf
    beq v1, v0, L_349694
    sw a1, 8(a0)
    lw a0, 36(s1)
    addiu a1, zero, 13
    lui v0, 0x44
    addiu v0, v0, 31344
    addiu v1, zero, 5
    sb a1, 0(a0)
    sw v0, 32(s1)
    lw v0, 36(s1)
    beq zero, zero, L_3495ec
    sw v1, 8(v0)
L_349694:
    lw a0, 36(s1)
    lw v1, 8(a0)
    lw v0, 28(a0)
    srl v1, v1, 0x4
    addiu v1, v1, 8
    sltu v0, v0, v1
    beq v0, zero, L_3496d8
    addiu v0, zero, 1
    addiu v0, zero, 13
    sb v0, 0(a0)
    lui v0, 0x44
    addiu v0, v0, 31376
    sw v0, 32(s1)
    lw v0, 36(s1)
    addiu v1, zero, 5
    beq zero, zero, L_3495ec
    sw v1, 8(v0)
L_3496d8:
    sb v0, 0(a0)
    .word 0x00000000  /* nop */
    lw v0, 4(s1)
    bnel v0, zero, L_3496f4
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_3496f4:
    sw v0, 4(s1)
    ld v1, 8(s1)
    addiu v0, zero, 31
    daddiu v1, v1, 1
    sd v1, 8(s1)
    lw a0, 0(s1)
    addiu v1, a0, 1
    sw v1, 0(s1)
    lw a1, 36(s1)
    lbu a0, 0(a0)
    lw v1, 8(a1)
    sll v1, v1, 0x8
    addu v1, v1, a0
    .word 0x0062001b
    mfhi v0
    beq v0, zero, L_34975c
    paddub s0, zero, zero
    addiu v0, zero, 13
    sb v0, 0(a1)
    lui v0, 0x44
    addiu v0, v0, 31408
    sw v0, 32(s1)
    lw v0, 36(s1)
    addiu v1, zero, 5
    beq zero, zero, L_3495ec
    sw v1, 8(v0)
L_34975c:
    andi v0, a0, 0x20
    bne v0, zero, L_349774
    addiu v0, zero, 2
    addiu v0, zero, 7
    beq zero, zero, L_3495ec
    sb v0, 0(a1)
L_349774:
    sb v0, 0(a1)
    lw v0, 4(s1)
    bnel v0, zero, L_34978c
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_34978c:
    sw v0, 4(s1)
    ld v0, 8(s1)
    addiu v1, zero, 3
    paddub s0, zero, zero
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw a0, 0(s1)
    addiu v0, a0, 1
    sw v0, 0(s1)
    lbu a0, 0(a0)
    lw v0, 36(s1)
    dsll a0, a0, 0x18
    sd a0, 16(v0)
    lw v0, 36(s1)
    sb v1, 0(v0)
    lw v0, 4(s1)
    bnel v0, zero, L_3497dc
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_3497dc:
    sw v0, 4(s1)
    ld v0, 8(s1)
    addiu v1, zero, 4
    paddub s0, zero, zero
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw a0, 0(s1)
    addiu v0, a0, 1
    sw v0, 0(s1)
    lbu v0, 0(a0)
    lw a0, 36(s1)
    dsll a1, v0, 0x10
    ld v0, 16(a0)
    daddu v0, v0, a1
    sd v0, 16(a0)
    lw v0, 36(s1)
    sb v1, 0(v0)
    lw v0, 4(s1)
    bnel v0, zero, L_349834
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_349834:
    sw v0, 4(s1)
    ld v0, 8(s1)
    addiu v1, zero, 5
    paddub s0, zero, zero
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw a0, 0(s1)
    addiu v0, a0, 1
    sw v0, 0(s1)
    lbu v0, 0(a0)
    lw a0, 36(s1)
    dsll a1, v0, 0x8
    ld v0, 16(a0)
    daddu v0, v0, a1
    sd v0, 16(a0)
    lw v0, 36(s1)
    sb v1, 0(v0)
    lw v0, 4(s1)
    bnel v0, zero, L_34988c
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_34988c:
    sw v0, 4(s1)
    ld v1, 8(s1)
    addiu a0, zero, 6
    addiu v0, zero, 2
    daddiu v1, v1, 1
    sd v1, 8(s1)
    lw a1, 0(s1)
    addiu v1, a1, 1
    sw v1, 0(s1)
    lw a2, 36(s1)
    lbu a1, 0(a1)
    ld v1, 16(a2)
    daddu v1, v1, a1
    sd v1, 16(a2)
    lw v1, 36(s1)
    ld v1, 16(v1)
    sd v1, 56(s1)
    lw v1, 36(s1)
    beq zero, zero, L_349b20
    sb a0, 0(v1)
    addiu v0, zero, 13
    sb v0, 0(a0)
    lui v0, 0x44
    addiu v0, v0, 31440
    sw v0, 32(s1)
    lw v1, 36(s1)
    addiu v0, zero, -2
    beq zero, zero, L_349b20
    sw zero, 8(v1)
    lw a0, 32(a0)
    paddub a2, s0, zero
    jal inflate_blocks
    paddub a1, s1, zero
    paddub s0, v0, zero
    addiu v1, zero, -3
    bne s0, v1, L_349938
    addiu v1, zero, 1
    lw v0, 36(s1)
    addiu v1, zero, 13
    sb v1, 0(v0)
    lw v0, 36(s1)
    beq zero, zero, L_3495ec
    sw zero, 8(v0)
L_349938:
    beq s0, v1, L_349948
    nop
    beq zero, zero, L_349b20
    nop
L_349948:
    lw v0, 36(s1)
    paddub a1, s1, zero
    paddub s0, zero, zero
    lw a0, 32(v0)
    jal inflate_blocks_reset
    addiu a2, v0, 8
    lw v1, 36(s1)
    lw v0, 24(v1)
    beq v0, zero, L_34997c
    addiu v0, zero, 8
    addiu v0, zero, 12
    beq zero, zero, L_3495ec
    sb v0, 0(v1)
L_34997c:
    sb v0, 0(v1)
    lw v0, 4(s1)
    bnel v0, zero, L_349994
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_349994:
    sw v0, 4(s1)
    ld v0, 8(s1)
    addiu v1, zero, 9
    paddub s0, zero, zero
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw a0, 0(s1)
    addiu v0, a0, 1
    sw v0, 0(s1)
    lbu a0, 0(a0)
    lw v0, 36(s1)
    dsll a0, a0, 0x18
    sd a0, 16(v0)
    lw v0, 36(s1)
    sb v1, 0(v0)
    lw v0, 4(s1)
    bnel v0, zero, L_3499e4
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_3499e4:
    sw v0, 4(s1)
    ld v0, 8(s1)
    addiu v1, zero, 10
    paddub s0, zero, zero
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw a0, 0(s1)
    addiu v0, a0, 1
    sw v0, 0(s1)
    lbu v0, 0(a0)
    lw a0, 36(s1)
    dsll a1, v0, 0x10
    ld v0, 16(a0)
    daddu v0, v0, a1
    sd v0, 16(a0)
    lw v0, 36(s1)
    sb v1, 0(v0)
    lw v0, 4(s1)
    bnel v0, zero, L_349a3c
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_349a3c:
    sw v0, 4(s1)
    ld v0, 8(s1)
    addiu v1, zero, 11
    paddub s0, zero, zero
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw a0, 0(s1)
    addiu v0, a0, 1
    sw v0, 0(s1)
    lbu v0, 0(a0)
    lw a0, 36(s1)
    dsll a1, v0, 0x8
    ld v0, 16(a0)
    daddu v0, v0, a1
    sd v0, 16(a0)
    lw v0, 36(s1)
    sb v1, 0(v0)
    lw v0, 4(s1)
    bnel v0, zero, L_349a94
    addiu v0, v0, -1
    beq zero, zero, L_349b20
    paddub v0, s0, zero
L_349a94:
    sw v0, 4(s1)
    ld v0, 8(s1)
    daddiu v0, v0, 1
    sd v0, 8(s1)
    lw v1, 0(s1)
    addiu v0, v1, 1
    sw v0, 0(s1)
    lw a0, 36(s1)
    lbu v1, 0(v1)
    ld v0, 16(a0)
    daddu v0, v0, v1
    sd v0, 16(a0)
    lw a0, 36(s1)
    ld v1, 8(a0)
    ld v0, 16(a0)
    xor v0, v1, v0
    sltu v0, zero, v0
    beq v0, zero, L_349b04
    paddub s0, zero, zero
    addiu v0, zero, 13
    sb v0, 0(a0)
    lui v0, 0x44
    addiu v0, v0, 31456
    sw v0, 32(s1)
    lw v0, 36(s1)
    addiu v1, zero, 5
    beq zero, zero, L_3495ec
    sw v1, 8(v0)
L_349b04:
    addiu v0, zero, 12
    sb v0, 0(a0)
    beq zero, zero, L_349b20
    addiu v0, zero, 1
    beq zero, zero, L_349b20
    addiu v0, zero, -3
    addiu v0, zero, -2
L_349b20:
    lq ra, 32(sp)
L_349b24:
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int inflate(z_stream *z, int f)
{
    int r;
    uInt b;

    if (z == Z_NULL || z->state == Z_NULL || z->next_in == Z_NULL)
        return Z_STREAM_ERROR;
    inflate_state *st = (inflate_state *)z->state;
    r = Z_BUF_ERROR;
    while (1) switch (st->mode) {
    case INF_METHOD:
        NEEDBYTE
        if (((st->sub.method = NEXTBYTE) & 0xf) != Z_DEFLATED) {
            st->mode = INF_BAD;
            z->msg = (char *)"unknown compression method";
            st->sub.marker = 5;                 /* can't try inflateSync */
            break;
        }
        if ((st->sub.method >> 4) + 8 > st->wbits) {
            st->mode = INF_BAD;
            z->msg = (char *)"invalid window size";
            st->sub.marker = 5;                 /* can't try inflateSync */
            break;
        }
        st->mode = INF_FLAG;
        /* fall through */
    case INF_FLAG:
        NEEDBYTE
        b = NEXTBYTE;
        if (((st->sub.method << 8) + b) % 31) {
            st->mode = INF_BAD;
            z->msg = (char *)"incorrect header check";
            st->sub.marker = 5;                 /* can't try inflateSync */
            break;
        }
        if (!(b & PRESET_DICT)) {
            st->mode = INF_BLOCKS;
            break;
        }
        st->mode = INF_DICT4;
        /* fall through */
    case INF_DICT4:
        NEEDBYTE
        st->sub.check.need = (uLong)NEXTBYTE << 24;
        st->mode = INF_DICT3;
        /* fall through */
    case INF_DICT3:
        NEEDBYTE
        st->sub.check.need += (uLong)NEXTBYTE << 16;
        st->mode = INF_DICT2;
        /* fall through */
    case INF_DICT2:
        NEEDBYTE
        st->sub.check.need += (uLong)NEXTBYTE << 8;
        st->mode = INF_DICT1;
        /* fall through */
    case INF_DICT1:
        NEEDBYTE
        st->sub.check.need += (uLong)NEXTBYTE;
        z->adler = st->sub.check.need;
        st->mode = INF_DICT0;
        return Z_NEED_DICT;
    case INF_DICT0:
        st->mode = INF_BAD;
        z->msg = (char *)"need dictionary";
        st->sub.marker = 0;                     /* can try inflateSync */
        return Z_STREAM_ERROR;
    case INF_BLOCKS:
        r = inflate_blocks(st->blocks, z, r);
        if (r == Z_DATA_ERROR) {
            st->mode = INF_BAD;
            st->sub.marker = 0;                 /* can try inflateSync */
            break;
        }
        if (r != Z_STREAM_END)
            return r;
        r = Z_OK;
        inflate_blocks_reset(st->blocks, z, &st->sub.check.was);
        if (st->nowrap) {
            st->mode = INF_DONE;
            break;
        }
        st->mode = INF_CHECK4;
        /* fall through */
    case INF_CHECK4:
        NEEDBYTE
        st->sub.check.need = (uLong)NEXTBYTE << 24;
        st->mode = INF_CHECK3;
        /* fall through */
    case INF_CHECK3:
        NEEDBYTE
        st->sub.check.need += (uLong)NEXTBYTE << 16;
        st->mode = INF_CHECK2;
        /* fall through */
    case INF_CHECK2:
        NEEDBYTE
        st->sub.check.need += (uLong)NEXTBYTE << 8;
        st->mode = INF_CHECK1;
        /* fall through */
    case INF_CHECK1:
        NEEDBYTE
        st->sub.check.need += (uLong)NEXTBYTE;
        if (st->sub.check.was != st->sub.check.need) {
            st->mode = INF_BAD;
            z->msg = (char *)"incorrect data check";
            st->sub.marker = 5;                 /* can't try inflateSync */
            break;
        }
        st->mode = INF_DONE;
        /* fall through */
    case INF_DONE:
        return Z_STREAM_END;
    case INF_BAD:
        return Z_DATA_ERROR;
    default:
        return Z_STREAM_ERROR;
    }
}
#endif

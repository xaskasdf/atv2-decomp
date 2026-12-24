/* infblock.cpp - curated reconstruction of zlib's infblock.c (0x347310-
 * 0x34843f; the TU name is zlib's): inflate's block decoder - the block
 * headers (stored, fixed, dynamic), the dynamic blocks' code length trees,
 * the stored blocks' copy into the window, and the hand-off to
 * inflate_codes for the coded blocks. deflate.cpp ends before it;
 * infcodes.cpp follows.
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

/* the order of the bit length code lengths */
static const uInt border[] = {                  /* 0x00410300 */
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

/* 0x00347310 (208 B) the decoder back at a block's start: its trees
   freed, the window emptied, the check restarted (the old check to *c) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void inflate_blocks_reset(inflate_blocks_statef *s, z_stream *z, uLongf *c)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw v1, 56(a0)
    paddub s0, a1, zero
    beq v1, zero, L_347338
    paddub s1, a0, zero
    ld v1, 64(s1)
    sd v1, 0(a2)
L_347338:
    lbu a0, 0(s1)
    addiu v1, zero, 4
    beq a0, v1, L_347350
    addiu v1, zero, 5
    bne a0, v1, L_347360
    nop
L_347350:
    lw a0, 48(s0)
    lw v0, 44(s0)
    jalr ra, v0
    lw a1, 12(s1)
L_347360:
    lbu a0, 0(s1)
    addiu v1, zero, 6
    bne a0, v1, L_347394
    nop
    lw a0, 12(s1)
    jal inflate_codes_free
    paddub a1, s0, zero
    lw a0, 8(s1)
    jal inflate_trees_free
    paddub a1, s0, zero
    lw a0, 4(s1)
    jal inflate_trees_free
    paddub a1, s0, zero
L_347394:
    sb zero, 0(s1)
    sw zero, 28(s1)
    sd zero, 32(s1)
    lw v1, 40(s1)
    sw v1, 52(s1)
    sw v1, 48(s1)
    lw v1, 56(s1)
    beq v1, zero, L_3473cc
    paddub a0, zero, zero
    paddub a1, zero, zero
    jalr ra, v1
    paddub a2, zero, zero
    sd v0, 64(s1)
    sd v0, 56(s0)
L_3473cc:
    lq ra, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
void inflate_blocks_reset(inflate_blocks_statef *s, z_stream *z, uLongf *c)
{
    if (s->checkfn != Z_NULL)
        *c = s->check;
    if (s->mode == BLK_BTREE || s->mode == BLK_DTREE)
        ZFREE(z, s->sub.trees.blens);
    if (s->mode == BLK_CODES) {
        inflate_codes_free(s->sub.decode.codes, z);
        inflate_trees_free(s->sub.decode.td, z);
        inflate_trees_free(s->sub.decode.tl, z);
    }
    s->mode = BLK_TYPE;
    s->bitk = 0;
    s->bitb = 0;
    s->read = s->write = s->window;
    if (s->checkfn != Z_NULL)
        z->adler = s->check = (*s->checkfn)(0L, Z_NULL, 0);
}
#endif

/* 0x003473e0 (192 B) a decoder with a w byte window and the check
   function c (NULL: none) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm inflate_blocks_statef *inflate_blocks_new(z_stream *z, check_func c, uInt w)
{
    .set noreorder
    addiu sp, sp, -80
    sq ra, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s3, a0, zero
    lw a0, 48(a0)
    lw v0, 40(s3)
    paddub s2, a1, zero
    paddub s1, a2, zero
    addiu a1, zero, 1
    jalr ra, v0
    addiu a2, zero, 72
    bne v0, zero, L_347428
    paddub s0, v0, zero
    beq zero, zero, L_347488
    lq ra, 64(sp)
L_347428:
    lw a0, 48(s3)
    lw v0, 40(s3)
    addiu a1, zero, 1
    jalr ra, v0
    paddub a2, s1, zero
    bne v0, zero, L_34745c
    sw v0, 40(s0)
    lw a0, 48(s3)
    lw v0, 44(s3)
    jalr ra, v0
    paddub a1, s0, zero
    beq zero, zero, L_347484
    paddub v0, zero, zero
L_34745c:
    lw v0, 40(s0)
    paddub a1, s3, zero
    paddub a0, s0, zero
    addiu a2, s0, 64
    addu v0, v0, s1
    sw v0, 44(s0)
    sw s2, 56(s0)
    jal inflate_blocks_reset
    sb zero, 0(s0)
    paddub v0, s0, zero
L_347484:
    lq ra, 64(sp)
L_347488:
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 80
}
#pragma pop
#else
inflate_blocks_statef *inflate_blocks_new(z_stream *z, check_func c, uInt w)
{
    inflate_blocks_statef *s;

    if ((s = (inflate_blocks_statef *)ZALLOC(z, 1, sizeof(inflate_blocks_statef))) == Z_NULL)
        return s;
    if ((s->window = (Bytef *)ZALLOC(z, 1, w)) == Z_NULL) {
        ZFREE(z, s);
        return Z_NULL;
    }
    s->end = s->window + w;
    s->checkfn = c;
    s->mode = BLK_TYPE;
    inflate_blocks_reset(s, z, &s->check);
    return s;
}
#endif

/* 0x003474a0 (3904 B) as much input decoded as possible: Z_OK, Z_BUF_ERROR,
   Z_STREAM_END after the last block, Z_DATA_ERROR or Z_MEM_ERROR */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_blocks(inflate_blocks_statef *s, z_stream *z, int r)
{
    .set noreorder
    addiu sp, sp, -208
    sq ra, 144(sp)
    sq fp, 128(sp)
    sq s7, 112(sp)
    sq s6, 96(sp)
    sq s5, 80(sp)
    sq s4, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw s7, 52(a0)
    lw v0, 48(a0)
    lw s3, 0(a1)
    lw s2, 4(a1)
    ld s0, 32(a0)
    lw s1, 28(a0)
    paddub s4, a2, zero
    sltu at, s7, v0
    paddub s6, a0, zero
    beq at, zero, L_347504
    paddub s5, a1, zero
    subu v0, v0, s7
    beq zero, zero, L_34750c
    addiu fp, v0, -1
L_347504:
    lw v0, 44(s6)
    subu fp, v0, s7
L_34750c:
    lbu v0, 0(s6)
L_347510:
    sltiu at, v0, 10
    beq at, zero, L_348370
    lui v1, 0x44
    sll v0, v0, 0x2
    addiu v1, v1, 31104
    addu v0, v0, v1
    lw v0, 0(v0)
    jr v0
    nop
    .word 0x00000000  /* nop */
    sltiu at, s1, 3
    beq at, zero, L_3475c4
    andi v1, s0, 0x7
    .word 0x00000000  /* nop */
L_347548:
    beq s2, zero, L_347558
    nop
    beq zero, zero, L_3475a0
    paddub s4, zero, zero
L_347558:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b4
    lq ra, 144(sp)
L_3475a0:
    lbu v0, 0(s3)
    addiu s2, s2, -1
    dsllv v0, v0, s1
    or s0, s0, v0
    addiu s1, s1, 8
    sltiu v0, s1, 3
    bne v0, zero, L_347548
    addiu s3, s3, 1
    andi v1, s0, 0x7
L_3475c4:
    andi v0, v1, 0x1
    srl a0, v1, 0x1
    addiu v1, zero, 3
    beq a0, v1, L_3476c8
    sw v0, 24(s6)
    addiu v0, zero, 2
    beq a0, v0, L_3476b8
    addiu v0, zero, 1
    beql a0, v0, L_347618
    addiu a0, sp, 176
    beq a0, zero, L_3475fc
    nop
    beq zero, zero, L_347510
    lbu v0, 0(s6)
L_3475fc:
    sb v0, 0(s6)
    addiu s1, s1, -3
    andi v0, s1, 0x7
    dsrl s0, s0, 0x3
    dsrlv s0, s0, v0
    beq zero, zero, L_34750c
    subu s1, s1, v0
L_347618:
    addiu a1, sp, 180
    addiu a2, sp, 184
    jal inflate_trees_fixed
    addiu a3, sp, 188
    lw a0, 176(sp)
    lw a1, 180(sp)
    lw a2, 184(sp)
    lw a3, 188(sp)
    jal inflate_codes_new
    paddub t0, s5, zero
    sw v0, 12(s6)
    lw v0, 12(s6)
    bne v0, zero, L_34769c
    nop
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    addiu s4, zero, -4
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_34769c:
    sw zero, 4(s6)
    sw zero, 8(s6)
    addiu v0, zero, 6
    dsrl s0, s0, 0x3
    addiu s1, s1, -3
    beq zero, zero, L_34750c
    sb v0, 0(s6)
L_3476b8:
    sb v1, 0(s6)
    dsrl s0, s0, 0x3
    beq zero, zero, L_34750c
    addiu s1, s1, -3
L_3476c8:
    addiu v1, zero, 9
    sb v1, 0(s6)
    lui v1, 0x44
    addiu v1, v1, 30960
    dsrl s0, s0, 0x3
    sw v1, 32(s5)
    addiu v0, s1, -3
    sd s0, 32(s6)
    sw v0, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -3
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
    sltiu at, s1, 32
    beq at, zero, L_3477b4
    nor v0, s0, zero
L_347738:
    beq s2, zero, L_347748
    nop
    beq zero, zero, L_347790
    paddub s4, zero, zero
L_347748:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347790:
    lbu v0, 0(s3)
    addiu s2, s2, -1
    dsllv v0, v0, s1
    or s0, s0, v0
    addiu s1, s1, 8
    sltiu v0, s1, 32
    bne v0, zero, L_347738
    addiu s3, s3, 1
    nor v0, s0, zero
L_3477b4:
    dsrl v0, v0, 0x10
    andi v1, v0, 0xffff
    andi v0, s0, 0xffff
    beq v1, v0, L_347824
    nop
    addiu v0, zero, 9
    sb v0, 0(s6)
    lui v0, 0x44
    addiu v0, v0, 30992
    sw v0, 32(s5)
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -3
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347824:
    sw v0, 4(s6)
    lw v1, 4(s6)
    addiu v0, zero, 2
    dsll32 s0, zero, 0x0
    paddub s1, zero, zero
    dsrl32 s0, s0, 0x0
    movz v0, zero, v1
    beq zero, zero, L_34750c
    sb v0, 0(s6)
    bne s2, zero, L_347898
    nop
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347898:
    bne fp, zero, L_347998
    nop
    lw a0, 44(s6)
    bne s7, a0, L_3478d8
    nop
    lw v1, 48(s6)
    lw v0, 40(s6)
    beq v1, v0, L_3478d8
    sltu at, v0, v1
    beq at, zero, L_3478d0
    paddub s7, v0, zero
    subu v0, v1, v0
    beq zero, zero, L_3478d4
    addiu fp, v0, -1
L_3478d0:
    subu fp, a0, v0
L_3478d4:
    .word 0x00000000  /* nop */
L_3478d8:
    bne fp, zero, L_347998
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    jal inflate_flush
    sw s7, 52(s6)
    lw s7, 52(s6)
    lw a0, 48(s6)
    sltu at, s7, a0
    beq at, zero, L_34790c
    subu v1, a0, s7
    beq zero, zero, L_347914
    addiu fp, v1, -1
L_34790c:
    lw v1, 44(s6)
    subu fp, v1, s7
L_347914:
    lw a1, 44(s6)
    bne s7, a1, L_347948
    nop
    lw v1, 40(s6)
    beq a0, v1, L_347948
    sltu at, v1, a0
    beq at, zero, L_347940
    paddub s7, v1, zero
    subu v1, a0, v1
    beq zero, zero, L_347944
    addiu fp, v1, -1
L_347940:
    subu fp, a1, v1
L_347944:
    .word 0x00000000  /* nop */
L_347948:
    bne fp, zero, L_347998
    nop
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw a3, 0(s5)
    paddub a2, v0, zero
    ld v1, 8(s5)
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v0, s3, a3
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347998:
    lw v0, 4(s6)
    sw v0, 160(sp)
    lw v0, 160(sp)
    sltu at, s2, v0
    beq at, zero, L_3479b8
    paddub s4, zero, zero
    sw s2, 160(sp)
    .word 0x00000000  /* nop */
L_3479b8:
    lw v0, 160(sp)
    sltu at, fp, v0
    beq at, zero, L_3479d0
    nop
    sw fp, 160(sp)
    .word 0x00000000  /* nop */
L_3479d0:
    lw a2, 160(sp)
    paddub a0, s7, zero
    .word 0x0c0db25a
    paddub a1, s3, zero
    .word 0x8fa200a0  /* lw v0, 160(sp) */
    lw v1, 4(s6)
    addu s3, s3, v0
    subu s2, s2, v0
    addu s7, s7, v0
    subu fp, fp, v0
    subu v0, v1, v0
    bne v0, zero, L_34750c
    sw v0, 4(s6)
    lw v1, 24(s6)
    addiu v0, zero, 7
    movz v0, zero, v1
    beq zero, zero, L_34750c
    sb v0, 0(s6)
    sltiu at, s1, 14
    beq at, zero, L_347aa4
    andi v0, s0, 0x3fff
    .word 0x00000000  /* nop */
L_347a28:
    beq s2, zero, L_347a38
    nop
    beq zero, zero, L_347a80
    paddub s4, zero, zero
L_347a38:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347a80:
    lbu v0, 0(s3)
    addiu s2, s2, -1
    dsllv v0, v0, s1
    or s0, s0, v0
    addiu s1, s1, 8
    sltiu v0, s1, 14
    bne v0, zero, L_347a28
    addiu s3, s3, 1
    andi v0, s0, 0x3fff
L_347aa4:
    andi a0, v0, 0x1f
    sltiu at, a0, 30
    beq at, zero, L_347ac8
    sw v0, 4(s6)
    srl v0, v0, 0x5
    andi v1, v0, 0x1f
    sltiu at, v1, 30
    bne at, zero, L_347b24
    addiu v0, a0, 258
L_347ac8:
    addiu v0, zero, 9
    sb v0, 0(s6)
    lui v0, 0x44
    addiu v0, v0, 31024
    sw v0, 32(s5)
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -3
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347b24:
    addu a1, v0, v1
    sltiu at, a1, 19
    beq at, zero, L_347b38
    nop
    addiu a1, zero, 19
L_347b38:
    lw a0, 48(s5)
    lw v0, 40(s5)
    jalr ra, v0
    addiu a2, zero, 4
    bne v0, zero, L_347b98
    sw v0, 12(s6)
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -4
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347b98:
    sw zero, 8(s6)
    addiu v0, zero, 4
    dsrl s0, s0, 0xe
    addiu s1, s1, -14
    beq zero, zero, L_347c70
    sb v0, 0(s6)
L_347bb0:
    beq at, zero, L_347c30
    nop
L_347bb8:
    beq s2, zero, L_347bc8
    nop
    beq zero, zero, L_347c10
    paddub s4, zero, zero
L_347bc8:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347c10:
    lbu v0, 0(s3)
    addiu s2, s2, -1
    dsllv v0, v0, s1
    or s0, s0, v0
    addiu s1, s1, 8
    sltiu v0, s1, 3
    bne v0, zero, L_347bb8
    addiu s3, s3, 1
L_347c30:
    lw a0, 8(s6)
    lui v0, 0x41
    andi a1, s0, 0x7
    addiu v0, v0, 768
    dsrl s0, s0, 0x3
    addiu s1, s1, -3
    addiu v1, a0, 1
    sw v1, 8(s6)
    sll v1, a0, 0x2
    addu v0, v0, v1
    lw v1, 0(v0)
    lw v0, 12(s6)
    sll v1, v1, 0x2
    addu v0, v0, v1
    sw a1, 0(v0)
    .word 0x00000000  /* nop */
L_347c70:
    lw v0, 4(s6)
    lw v1, 8(s6)
    srl v0, v0, 0xa
    addiu v0, v0, 4
    sltu v0, v1, v0
    bne v0, zero, L_347bb0
    sltiu at, s1, 3
    lui v0, 0x41
    beq zero, zero, L_347cc0
    addiu a0, v0, 768
L_347c98:
    lw v1, 8(s6)
    addiu v0, v1, 1
    sw v0, 8(s6)
    sll v0, v1, 0x2
    addu v0, a0, v0
    lw v1, 0(v0)
    lw v0, 12(s6)
    sll v1, v1, 0x2
    addu v0, v0, v1
    sw zero, 0(v0)
L_347cc0:
    lw v0, 8(s6)
    sltiu v0, v0, 19
    bne v0, zero, L_347c98
    addiu v0, zero, 7
    sw v0, 16(s6)
    lw a0, 12(s6)
    addiu a1, s6, 16
    addiu a2, s6, 20
    jal inflate_trees_bits
    paddub a3, s5, zero
    beq v0, zero, L_347d44
    addiu v1, zero, -3
    bne v0, v1, L_347cfc
    addiu v1, zero, 9
    sb v1, 0(s6)
L_347cfc:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw a3, 0(s5)
    paddub a2, v0, zero
    ld v1, 8(s5)
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v0, s3, a3
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347d44:
    sw zero, 8(s6)
    addiu v0, zero, 5
    beq zero, zero, L_348000
    sb v0, 0(s6)
L_347d54:
    lw v1, 16(s6)
    sltu at, s1, v1
    beq at, zero, L_347de0
    nop
    .word 0x00000000  /* nop */
L_347d68:
    beq s2, zero, L_347d78
    nop
    beq zero, zero, L_347dc0
    paddub s4, zero, zero
L_347d78:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347dc0:
    lbu v0, 0(s3)
    addiu s2, s2, -1
    dsllv v0, v0, s1
    or s0, s0, v0
    addiu s1, s1, 8
    sltu v0, s1, v1
    bne v0, zero, L_347d68
    addiu s3, s3, 1
L_347de0:
    lui v0, 0x41
    sll v1, v1, 0x2
    addiu v0, v0, 1360
    addu v0, v0, v1
    lw v1, 0(v0)
    dsll32 a2, s0, 0x0
    dsra32 a2, a2, 0x0
    lw v0, 20(s6)
    and v1, a2, v1
    sll v1, v1, 0x3
    addu v0, v0, v1
    lw v1, 4(v0)
    sltiu at, v1, 16
    beq at, zero, L_347e4c
    lbu t0, 1(v0)
    lw a0, 8(s6)
    dsll32 v0, t0, 0x0
    dsrl32 v0, v0, 0x0
    dsrlv s0, s0, v0
    subu s1, s1, t0
    addiu v0, a0, 1
    sw v0, 8(s6)
    lw v0, 12(s6)
    sll a0, a0, 0x2
    addu v0, v0, a0
    beq zero, zero, L_348000
    sw v1, 0(v0)
L_347e4c:
    addiu v0, zero, 18
    bne v1, v0, L_347e5c
    addiu t1, v1, -14
    addiu t1, zero, 7
L_347e5c:
    addiu v0, zero, 18
    bne v1, v0, L_347e6c
    addiu v0, zero, 3
    addiu v0, zero, 11
L_347e6c:
    beq zero, zero, L_347ee8
    addu a3, t0, t1
L_347e74:
    beq s2, zero, L_347e84
    nop
    beq zero, zero, L_347ecc
    paddub s4, zero, zero
L_347e84:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347ecc:
    lbu a2, 0(s3)
    addiu s2, s2, -1
    dsllv a2, a2, s1
    addiu s3, s3, 1
    or s0, s0, a2
    addiu s1, s1, 8
    .word 0x00000000  /* nop */
L_347ee8:
    sltu a2, s1, a3
    bne a2, zero, L_347e74
    dsll32 a2, t0, 0x0
    dsrl32 a2, a2, 0x0
    dsrlv s0, s0, a2
    lui a2, 0x41
    sll a3, t1, 0x2
    addiu a2, a2, 1360
    subu s1, s1, t0
    addu a2, a2, a3
    lw t0, 0(a2)
    dsll32 a3, t1, 0x0
    dsrl32 a3, a3, 0x0
    subu s1, s1, t1
    andi a2, a1, 0x1f
    and t0, s0, t0
    srl a1, a1, 0x5
    addiu a2, a2, 258
    andi a1, a1, 0x1f
    addu v0, v0, t0
    addu a1, a2, a1
    addu a2, a0, v0
    sltu at, a1, a2
    bne at, zero, L_347f60
    dsrlv s0, s0, a3
    addiu a1, zero, 16
    bne v1, a1, L_347fbc
    addiu a1, zero, 16
    bne a0, zero, L_347fbc
    nop
L_347f60:
    addiu v0, zero, 9
    sb v0, 0(s6)
    lui v0, 0x44
    addiu v0, v0, 31072
    sw v0, 32(s5)
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -3
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_347fbc:
    bne v1, a1, L_347fd8
    paddub a1, zero, zero
    lw v1, 12(s6)
    sll a1, a0, 0x2
    addu v1, v1, a1
    lw a1, -4(v1)
    .word 0x00000000  /* nop */
L_347fd8:
    sll a2, a0, 0x2
    .word 0x00000000  /* nop */
L_347fe0:
    lw v1, 12(s6)
    addiu v0, v0, -1
    addiu a0, a0, 1
    addu v1, v1, a2
    sw a1, 0(v1)
    bne v0, zero, L_347fe0
    addiu a2, a2, 4
    sw a0, 8(s6)
L_348000:
    lw a1, 4(s6)
    lw a0, 8(s6)
    andi v0, a1, 0x1f
    addiu v1, v0, 258
    srl v0, a1, 0x5
    andi v0, v0, 0x1f
    addu v0, v1, v0
    sltu v0, a0, v0
    bne v0, zero, L_347d54
    nop
    lw a0, 20(s6)
    jal inflate_trees_free
    paddub a1, s5, zero
    sw zero, 20(s6)
    addiu v0, zero, 9
    sw v0, 192(sp)
    addiu v0, zero, 6
    sw v0, 196(sp)
    lw v1, 4(s6)
    lw a2, 12(s6)
    addiu a3, sp, 192
    addiu t0, sp, 196
    addiu t1, sp, 200
    addiu t2, sp, 204
    andi v0, v1, 0x1f
    addiu a0, v0, 257
    srl v0, v1, 0x5
    andi v0, v0, 0x1f
    addiu a1, v0, 1
    jal inflate_trees_dynamic
    paddub t3, s5, zero
    beq v0, zero, L_3480d8
    addiu v1, zero, -3
    bne v0, v1, L_348090
    addiu v1, zero, 9
    sb v1, 0(s6)
L_348090:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw a3, 0(s5)
    paddub a2, v0, zero
    ld v1, 8(s5)
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v0, s3, a3
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_3480d8:
    lw a0, 192(sp)
    lw a1, 196(sp)
    lw a2, 200(sp)
    lw a3, 204(sp)
    jal inflate_codes_new
    paddub t0, s5, zero
    bne v0, zero, L_348158
    paddub fp, v0, zero
    lw a0, 204(sp)
    jal inflate_trees_free
    paddub a1, s5, zero
    lw a0, 200(sp)
    jal inflate_trees_free
    paddub a1, s5, zero
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -4
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_348158:
    lw a0, 48(s5)
    lw v0, 44(s5)
    jalr ra, v0
    lw a1, 12(s6)
    sw fp, 12(s6)
    lw v1, 200(sp)
    addiu v0, zero, 6
    sw v1, 4(s6)
    lw v1, 204(sp)
    sw v1, 8(s6)
    sb v0, 0(s6)
    .word 0x00000000  /* nop */
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_codes
    sw s7, 52(s6)
    addiu v1, zero, 1
    beq v0, v1, L_3481e8
    paddub a0, s6, zero
    paddub a1, s5, zero
    jal inflate_flush
    paddub a2, v0, zero
    beq zero, zero, L_3483b0
    nop
L_3481e8:
    lw a0, 12(s6)
    paddub a1, s5, zero
    jal inflate_codes_free
    paddub s4, zero, zero
    lw a0, 8(s6)
    jal inflate_trees_free
    paddub a1, s5, zero
    lw a0, 4(s6)
    jal inflate_trees_free
    paddub a1, s5, zero
    lw s7, 52(s6)
    lw v0, 48(s6)
    lw s2, 4(s5)
    ld s0, 32(s6)
    lw s1, 28(s6)
    sltu at, s7, v0
    beq at, zero, L_34823c
    lw s3, 0(s5)
    subu v0, v0, s7
    beq zero, zero, L_348244
    addiu fp, v0, -1
L_34823c:
    lw v0, 44(s6)
    subu fp, v0, s7
L_348244:
    lw v0, 24(s6)
    bne v0, zero, L_348258
    sltiu at, s1, 8
    beq zero, zero, L_34750c
    sb zero, 0(s6)
L_348258:
    bne at, zero, L_34826c
    addiu v0, zero, 7
    addiu s1, s1, -8
    addiu s2, s2, 1
    addiu s3, s3, -1
L_34826c:
    sb v0, 0(s6)
    paddub a2, s4, zero
    paddub a0, s6, zero
    paddub a1, s5, zero
    jal inflate_flush
    sw s7, 52(s6)
    lw s7, 52(s6)
    lw v1, 48(s6)
    beql v1, s7, L_3482dc
    addiu v0, zero, 8
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw a3, 0(s5)
    paddub a2, v0, zero
    ld v1, 8(s5)
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v0, s3, a3
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_3482dc:
    sb v0, 0(s6)
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, 1
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -3
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
    beq zero, zero, L_3483b0
    nop
L_348370:
    sd s0, 32(s6)
    sw s1, 28(s6)
    sw s2, 4(s5)
    lw v1, 0(s5)
    ld v0, 8(s5)
    addiu a2, zero, -2
    paddub a0, s6, zero
    paddub a1, s5, zero
    subu v1, s3, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s5)
    sw s3, 0(s5)
    jal inflate_flush
    sw s7, 52(s6)
L_3483b0:
    lq ra, 144(sp)
L_3483b4:
    lq fp, 128(sp)
    lq s7, 112(sp)
    lq s6, 96(sp)
    lq s5, 80(sp)
    lq s4, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 208
}
#pragma pop
#else
int inflate_blocks(inflate_blocks_statef *s, z_stream *z, int r)
{
    uInt t;                                     /* temporary storage */
    uLong b;                                    /* bit buffer */
    uInt k;                                     /* bits in bit buffer */
    Bytef *p;                                   /* input data pointer */
    uInt n;                                     /* bytes available there */
    Bytef *q;                                   /* output window write pointer */
    uInt m;                                     /* bytes to end of window or read pointer */

    /* the input and output to locals (UPDATE restores them) */
    LOAD

    while (1) switch (s->mode) {
    case BLK_TYPE:
        NEEDBITS(3)
        t = (uInt)b & 7;
        s->last = t & 1;
        switch (t >> 1) {
        case 0:                                 /* stored */
            DUMPBITS(3)
            t = k & 7;                          /* go to byte boundary */
            DUMPBITS(t)
            s->mode = BLK_LENS;                 /* get the stored block's length */
            break;
        case 1:                                 /* fixed */
            {
                uInt bl, bd;
                inflate_huft *tl, *td;

                inflate_trees_fixed(&bl, &bd, &tl, &td);
                s->sub.decode.codes = inflate_codes_new(bl, bd, tl, td, z);
                if (s->sub.decode.codes == Z_NULL) {
                    r = Z_MEM_ERROR;
                    LEAVE
                }
                s->sub.decode.tl = Z_NULL;      /* don't try to free these */
                s->sub.decode.td = Z_NULL;
            }
            DUMPBITS(3)
            s->mode = BLK_CODES;
            break;
        case 2:                                 /* dynamic */
            DUMPBITS(3)
            s->mode = BLK_TABLE;
            break;
        case 3:                                 /* illegal */
            DUMPBITS(3)
            s->mode = BLK_BAD;
            z->msg = (char *)"invalid block type";
            r = Z_DATA_ERROR;
            LEAVE
        }
        break;
    case BLK_LENS:
        NEEDBITS(32)
        if ((((~b) >> 16) & 0xffff) != (b & 0xffff)) {
            s->mode = BLK_BAD;
            z->msg = (char *)"invalid stored block lengths";
            r = Z_DATA_ERROR;
            LEAVE
        }
        s->sub.left = (uInt)b & 0xffff;
        b = k = 0;                              /* dump bits */
        s->mode = s->sub.left ? BLK_STORED : (s->last ? BLK_DRY : BLK_TYPE);
        break;
    case BLK_STORED:
        if (n == 0)
            LEAVE
        NEEDOUT
        t = s->sub.left;
        if (t > n)
            t = n;
        if (t > m)
            t = m;
        zmemcpy(q, p, t);
        p += t;
        n -= t;
        q += t;
        m -= t;
        if ((s->sub.left -= t) != 0)
            break;
        s->mode = s->last ? BLK_DRY : BLK_TYPE;
        break;
    case BLK_TABLE:
        NEEDBITS(14)
        s->sub.trees.table = t = (uInt)b & 0x3fff;
        if ((t & 0x1f) > 29 || ((t >> 5) & 0x1f) > 29) {
            s->mode = BLK_BAD;
            z->msg = (char *)"too many length or distance symbols";
            r = Z_DATA_ERROR;
            LEAVE
        }
        t = 258 + (t & 0x1f) + ((t >> 5) & 0x1f);
        if (t < 19)
            t = 19;
        if ((s->sub.trees.blens = (uIntf *)ZALLOC(z, t, sizeof(uInt))) == Z_NULL) {
            r = Z_MEM_ERROR;
            LEAVE
        }
        DUMPBITS(14)
        s->sub.trees.index = 0;
        s->mode = BLK_BTREE;
        /* fall through */
    case BLK_BTREE:
        while (s->sub.trees.index < 4 + (s->sub.trees.table >> 10)) {
            NEEDBITS(3)
            s->sub.trees.blens[border[s->sub.trees.index++]] = (uInt)b & 7;
            DUMPBITS(3)
        }
        while (s->sub.trees.index < 19)
            s->sub.trees.blens[border[s->sub.trees.index++]] = 0;
        s->sub.trees.bb = 7;
        t = inflate_trees_bits(s->sub.trees.blens, &s->sub.trees.bb, &s->sub.trees.tb, z);
        if (t != Z_OK) {
            r = t;
            if (r == Z_DATA_ERROR)
                s->mode = BLK_BAD;
            LEAVE
        }
        s->sub.trees.index = 0;
        s->mode = BLK_DTREE;
        /* fall through */
    case BLK_DTREE:
        while (t = s->sub.trees.table,
               s->sub.trees.index < 258 + (t & 0x1f) + ((t >> 5) & 0x1f)) {
            inflate_huft *h;
            uInt i, j, c;

            t = s->sub.trees.bb;
            NEEDBITS(t)
            h = s->sub.trees.tb + ((uInt)b & inflate_mask[t]);
            t = h->bits;
            c = h->more.base;
            if (c < 16) {
                DUMPBITS(t)
                s->sub.trees.blens[s->sub.trees.index++] = c;
            } else {                            /* c == 16..18 */
                i = c == 18 ? 7 : c - 14;
                j = c == 18 ? 11 : 3;
                NEEDBITS(t + i)
                DUMPBITS(t)
                j += (uInt)b & inflate_mask[i];
                DUMPBITS(i)
                i = s->sub.trees.index;
                t = s->sub.trees.table;
                if (i + j > 258 + (t & 0x1f) + ((t >> 5) & 0x1f) ||
                    (c == 16 && i < 1)) {
                    s->mode = BLK_BAD;
                    z->msg = (char *)"invalid bit length repeat";
                    r = Z_DATA_ERROR;
                    LEAVE
                }
                c = c == 16 ? s->sub.trees.blens[i - 1] : 0;
                do {
                    s->sub.trees.blens[i++] = c;
                } while (--j);
                s->sub.trees.index = i;
            }
        }
        inflate_trees_free(s->sub.trees.tb, z);
        s->sub.trees.tb = Z_NULL;
        {
            uInt bl, bd;
            inflate_huft *tl, *td;
            inflate_codes_statef *c;

            bl = 9;                             /* must be <= 9 for lookahead assumptions */
            bd = 6;                             /* must be <= 9 for lookahead assumptions */
            t = s->sub.trees.table;
            t = inflate_trees_dynamic(257 + (t & 0x1f), 1 + ((t >> 5) & 0x1f),
                                      s->sub.trees.blens, &bl, &bd, &tl, &td, z);
            if (t != Z_OK) {
                if (t == (uInt)Z_DATA_ERROR)
                    s->mode = BLK_BAD;
                r = t;
                LEAVE
            }
            if ((c = inflate_codes_new(bl, bd, tl, td, z)) == Z_NULL) {
                inflate_trees_free(td, z);
                inflate_trees_free(tl, z);
                r = Z_MEM_ERROR;
                LEAVE
            }
            ZFREE(z, s->sub.trees.blens);
            s->sub.decode.codes = c;
            s->sub.decode.tl = tl;
            s->sub.decode.td = td;
        }
        s->mode = BLK_CODES;
        /* fall through */
    case BLK_CODES:
        UPDATE
        if ((r = inflate_codes(s, z, r)) != Z_STREAM_END)
            return inflate_flush(s, z, r);
        r = Z_OK;
        inflate_codes_free(s->sub.decode.codes, z);
        inflate_trees_free(s->sub.decode.td, z);
        inflate_trees_free(s->sub.decode.tl, z);
        LOAD
        if (!s->last) {
            s->mode = BLK_TYPE;
            break;
        }
        if (k > 7) {                            /* return the unused byte, if any */
            k -= 8;
            n++;
            p--;                                /* can always return one */
        }
        s->mode = BLK_DRY;
        /* fall through */
    case BLK_DRY:
        FLUSH
        if (s->read != s->write)
            LEAVE
        s->mode = BLK_DONE;
        /* fall through */
    case BLK_DONE:
        r = Z_STREAM_END;
        LEAVE
    case BLK_BAD:
        r = Z_DATA_ERROR;
        LEAVE
    default:
        r = Z_STREAM_ERROR;
        LEAVE
    }
}
#endif

/* 0x003483e0 (84 B) the decoder reset (its check to *c), its window and
   itself freed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_blocks_free(inflate_blocks_statef *s, z_stream *z, uLongf *c)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s1, a0, zero
    jal inflate_blocks_reset
    paddub s0, a1, zero
    lw a0, 48(s0)
    lw v0, 44(s0)
    jalr ra, v0
    lw a1, 40(s1)
    lw a0, 48(s0)
    lw v0, 44(s0)
    jalr ra, v0
    paddub a1, s1, zero
    lq ra, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    paddub v0, zero, zero
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int inflate_blocks_free(inflate_blocks_statef *s, z_stream *z, uLongf *c)
{
    inflate_blocks_reset(s, z, c);
    ZFREE(z, s->window);
    ZFREE(z, s);
    return Z_OK;
}
#endif

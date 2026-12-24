/* infcodes.cpp - curated reconstruction of zlib's infcodes.c (0x348440-
 * 0x348ebf; the TU name is zlib's): the decoder of a coded block's
 * literals, lengths and distances, one code at a time (inflate_fast takes
 * over while there is room for the longest match). infblock.cpp ends
 * before it; inffast.cpp follows.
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

/* 0x00348440 (116 B) a codes decoder over the literal/length tree tl (bl
   bits per lookup) and the distance tree td (bd bits) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm inflate_codes_statef *inflate_codes_new(uInt bl, uInt bd, inflate_huft *tl,
                                        inflate_huft *td, z_stream *z)
{
    .set noreorder
    addiu sp, sp, -80
    sq ra, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s3, a0, zero
    lw a0, 48(t0)
    lw v0, 40(t0)
    paddub s2, a1, zero
    paddub s1, a2, zero
    paddub s0, a3, zero
    addiu a1, zero, 1
    jalr ra, v0
    addiu a2, zero, 28
    beq v0, zero, L_348498
    nop
    sb zero, 0(v0)
    sb s3, 16(v0)
    sb s2, 17(v0)
    sw s1, 20(v0)
    sw s0, 24(v0)
L_348498:
    lq ra, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 80
}
#pragma pop
#else
inflate_codes_statef *inflate_codes_new(uInt bl, uInt bd, inflate_huft *tl,
                                        inflate_huft *td, z_stream *z)
{
    inflate_codes_statef *c;

    if ((c = (inflate_codes_statef *)ZALLOC(z, 1, sizeof(inflate_codes_statef))) != Z_NULL) {
        c->mode = COD_START;
        c->lbits = (Byte)bl;
        c->dbits = (Byte)bd;
        c->ltree = tl;
        c->dtree = td;
    }
    return c;
}
#endif

/* 0x003484c0 (2524 B) the block's codes decoded into the window:
   Z_STREAM_END at its end-of-block code, else as inflate_flush */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_codes(inflate_blocks_statef *s, z_stream *z, int r)
{
    .set noreorder
    addiu sp, sp, -144
    sq ra, 128(sp)
    sq s7, 112(sp)
    sq s6, 96(sp)
    sq s5, 80(sp)
    sq s4, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw a3, 52(a0)
    lw v0, 48(a0)
    lw s1, 12(a0)
    lw s2, 0(a1)
    lw s7, 4(a1)
    ld s5, 32(a0)
    lw s6, 28(a0)
    sltu at, a3, v0
    paddub s4, a0, zero
    beq at, zero, L_348520
    paddub s3, a1, zero
    subu v0, v0, a3
    beq zero, zero, L_348528
    addiu v1, v0, -1
L_348520:
    lw v0, 44(s4)
    subu v1, v0, a3
L_348528:
    lbu v0, 0(s1)
    sltiu at, v0, 10
    beq at, zero, L_348e30
    lui a0, 0x44
    sll v0, v0, 0x2
    addiu a0, a0, 31216
    addu v0, v0, a0
    lw v0, 0(v0)
    jr v0
    nop
    sltiu v0, v1, 258
    bne v0, zero, L_348604
    sltiu v0, s7, 10
    bne v0, zero, L_348604
    nop
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    paddub t0, s4, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    sw a3, 52(s4)
    lbu a0, 16(s1)
    lbu a1, 17(s1)
    lw a2, 20(s1)
    lw a3, 24(s1)
    jal inflate_fast
    paddub t1, s3, zero
    paddub a2, v0, zero
    lw a3, 52(s4)
    lw v0, 48(s4)
    lw s7, 4(s3)
    ld s5, 32(s4)
    lw s6, 28(s4)
    sltu at, a3, v0
    beq at, zero, L_3485e0
    lw s2, 0(s3)
    subu v0, v0, a3
    beq zero, zero, L_3485e8
    addiu v1, v0, -1
L_3485e0:
    lw v0, 44(s4)
    subu v1, v0, a3
L_3485e8:
    beq a2, zero, L_348604
    addiu v0, zero, 1
    bne a2, v0, L_3485fc
    addiu v0, zero, 9
    addiu v0, zero, 7
L_3485fc:
    beq zero, zero, L_348528
    sb v0, 0(s1)
L_348604:
    lbu a0, 16(s1)
    addiu v0, zero, 1
    sw a0, 12(s1)
    lw a0, 20(s1)
    sw a0, 8(s1)
    sb v0, 0(s1)
    .word 0x00000000  /* nop */
    lw a0, 12(s1)
    sltu at, s6, a0
    beq at, zero, L_3486a8
    nop
L_348630:
    beq s7, zero, L_348640
    nop
    beq zero, zero, L_348684
    paddub a2, zero, zero
L_348640:
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e74
    lq ra, 128(sp)
L_348684:
    lbu v0, 0(s2)
    addiu s7, s7, -1
    dsllv v0, v0, s6
    or s5, s5, v0
    addiu s6, s6, 8
    sltu v0, s6, a0
    bne v0, zero, L_348630
    addiu s2, s2, 1
    .word 0x00000000  /* nop */
L_3486a8:
    lui v0, 0x41
    sll a0, a0, 0x2
    addiu v0, v0, 1360
    addu v0, v0, a0
    lw a0, 0(v0)
    dsll32 a1, s5, 0x0
    dsra32 a1, a1, 0x0
    lw v0, 8(s1)
    and a0, a1, a0
    sll a0, a0, 0x3
    addu a1, v0, a0
    lbu v0, 1(a1)
    lbu a0, 0(a1)
    dsrlv s5, s5, v0
    bne a0, zero, L_3486fc
    subu s6, s6, v0
    lw a0, 4(a1)
    addiu v0, zero, 6
    sw a0, 8(s1)
    beq zero, zero, L_348528
    sb v0, 0(s1)
L_3486fc:
    andi v0, a0, 0x10
    beq v0, zero, L_348724
    andi v0, a0, 0x40
    andi v0, a0, 0xf
    sw v0, 8(s1)
    lw a0, 4(a1)
    addiu v0, zero, 2
    sw a0, 4(s1)
    beq zero, zero, L_348528
    sb v0, 0(s1)
L_348724:
    bne v0, zero, L_34873c
    andi v0, a0, 0x20
    sw a0, 12(s1)
    lw v0, 4(a1)
    beq zero, zero, L_348528
    sw v0, 8(s1)
L_34873c:
    beq v0, zero, L_348750
    addiu v0, zero, 9
    addiu v0, zero, 7
    beq zero, zero, L_348528
    sb v0, 0(s1)
L_348750:
    sb v0, 0(s1)
    lui v0, 0x44
    addiu v0, v0, 31152
    sw v0, 32(s3)
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    addiu a2, zero, -3
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
    lw t1, 8(s1)
    sltu at, s6, t1
    beq at, zero, L_348830
    nop
L_3487b8:
    beq s7, zero, L_3487c8
    nop
    beq zero, zero, L_34880c
    paddub a2, zero, zero
L_3487c8:
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_34880c:
    lbu v0, 0(s2)
    addiu s7, s7, -1
    dsllv v0, v0, s6
    or s5, s5, v0
    addiu s6, s6, 8
    sltu v0, s6, t1
    bne v0, zero, L_3487b8
    addiu s2, s2, 1
    .word 0x00000000  /* nop */
L_348830:
    lui v0, 0x41
    sll a0, t1, 0x2
    addiu v0, v0, 1360
    addu v0, v0, a0
    lw t0, 0(v0)
    lw a1, 4(s1)
    dsll32 a0, t1, 0x0
    dsrl32 a0, a0, 0x0
    subu s6, s6, t1
    and t0, s5, t0
    addu a1, a1, t0
    sw a1, 4(s1)
    dsrlv s5, s5, a0
    lbu a0, 17(s1)
    addiu v0, zero, 3
    sw a0, 12(s1)
    lw a0, 24(s1)
    sw a0, 8(s1)
    sb v0, 0(s1)
    .word 0x00000000  /* nop */
    lw a0, 12(s1)
    sltu at, s6, a0
    beq at, zero, L_348908
    nop
L_348890:
    beq s7, zero, L_3488a0
    nop
    beq zero, zero, L_3488e4
    paddub a2, zero, zero
L_3488a0:
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_3488e4:
    lbu v0, 0(s2)
    addiu s7, s7, -1
    dsllv v0, v0, s6
    or s5, s5, v0
    addiu s6, s6, 8
    sltu v0, s6, a0
    bne v0, zero, L_348890
    addiu s2, s2, 1
    .word 0x00000000  /* nop */
L_348908:
    lui v0, 0x41
    sll a0, a0, 0x2
    addiu v0, v0, 1360
    addu v0, v0, a0
    lw a0, 0(v0)
    dsll32 a1, s5, 0x0
    dsra32 a1, a1, 0x0
    lw v0, 8(s1)
    and a0, a1, a0
    sll a0, a0, 0x3
    addu a1, v0, a0
    lbu v0, 1(a1)
    lbu a0, 0(a1)
    dsrlv s5, s5, v0
    subu s6, s6, v0
    andi v0, a0, 0x10
    beq v0, zero, L_34896c
    andi v0, a0, 0x40
    andi v0, a0, 0xf
    sw v0, 8(s1)
    lw a0, 4(a1)
    addiu v0, zero, 4
    sw a0, 12(s1)
    beq zero, zero, L_348528
    sb v0, 0(s1)
L_34896c:
    bne v0, zero, L_348984
    addiu v0, zero, 9
    sw a0, 12(s1)
    lw v0, 4(a1)
    beq zero, zero, L_348528
    sw v0, 8(s1)
L_348984:
    sb v0, 0(s1)
    lui v0, 0x44
    addiu v0, v0, 31184
    sw v0, 32(s3)
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    addiu a2, zero, -3
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
    lw t1, 8(s1)
    sltu at, s6, t1
    beq at, zero, L_348a68
    nop
    .word 0x00000000  /* nop */
L_3489f0:
    beq s7, zero, L_348a00
    nop
    beq zero, zero, L_348a44
    paddub a2, zero, zero
L_348a00:
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_348a44:
    lbu v0, 0(s2)
    addiu s7, s7, -1
    dsllv v0, v0, s6
    or s5, s5, v0
    addiu s6, s6, 8
    sltu v0, s6, t1
    bne v0, zero, L_3489f0
    addiu s2, s2, 1
    .word 0x00000000  /* nop */
L_348a68:
    lui v0, 0x41
    sll a0, t1, 0x2
    addiu v0, v0, 1360
    addu v0, v0, a0
    lw t0, 0(v0)
    lw a1, 12(s1)
    dsll32 a0, t1, 0x0
    dsrl32 a0, a0, 0x0
    subu s6, s6, t1
    and t0, s5, t0
    addu a1, a1, t0
    addiu v0, zero, 5
    sw a1, 12(s1)
    sb v0, 0(s1)
    dsrlv s5, s5, a0
    .word 0x00000000  /* nop */
    lw v0, 40(s4)
    lw a0, 12(s1)
    subu v0, a3, v0
    sltu at, v0, a0
    beq at, zero, L_348acc
    subu s0, a3, a0
    subu v0, a0, v0
    lw a0, 44(s4)
    subu s0, a0, v0
L_348acc:
    beq zero, zero, L_348c0c
    lw v0, 4(s1)
L_348ad4:
    bne v1, zero, L_348bd0
    nop
    lw a1, 44(s4)
    bne a3, a1, L_348b10
    nop
    lw a0, 48(s4)
    lw v0, 40(s4)
    beq a0, v0, L_348b10
    sltu at, v0, a0
    beq at, zero, L_348b0c
    paddub a3, v0, zero
    subu v0, a0, v0
    beq zero, zero, L_348b10
    addiu v1, v0, -1
L_348b0c:
    subu v1, a1, v0
L_348b10:
    bne v1, zero, L_348bd0
    nop
    sw a3, 52(s4)
    paddub a0, s4, zero
    jal inflate_flush
    paddub a1, s3, zero
    lw a3, 52(s4)
    lw a0, 48(s4)
    sltu at, a3, a0
    beq at, zero, L_348b44
    subu v1, a0, a3
    beq zero, zero, L_348b4c
    addiu v1, v1, -1
L_348b44:
    lw v1, 44(s4)
    subu v1, v1, a3
L_348b4c:
    lw a2, 44(s4)
    bne a3, a2, L_348b80
    nop
    lw a1, 40(s4)
    beq a0, a1, L_348b80
    sltu at, a1, a0
    beq at, zero, L_348b78
    paddub a3, a1, zero
    subu v1, a0, a1
    beq zero, zero, L_348b7c
    addiu v1, v1, -1
L_348b78:
    subu v1, a2, a1
L_348b7c:
    .word 0x00000000  /* nop */
L_348b80:
    bne v1, zero, L_348bd0
    nop
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw t0, 0(s3)
    paddub a2, v0, zero
    ld v1, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v0, s2, t0
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_348bd0:
    lbu v0, 0(s0)
    paddub a2, zero, zero
    addiu v1, v1, -1
    sb v0, 0(a3)
    lw v0, 44(s4)
    addiu s0, s0, 1
    bne s0, v0, L_348bf8
    addiu a3, a3, 1
    lw s0, 40(s4)
    .word 0x00000000  /* nop */
L_348bf8:
    lw v0, 4(s1)
    addiu v0, v0, -1
    sw v0, 4(s1)
    .word 0x00000000  /* nop */
    lw v0, 4(s1)
L_348c0c:
    bne v0, zero, L_348ad4
    nop
    beq zero, zero, L_348528
    sb zero, 0(s1)
    bne v1, zero, L_348d18
    nop
    lw a1, 44(s4)
    bne a3, a1, L_348c58
    nop
    lw a0, 48(s4)
    lw v0, 40(s4)
    beq a0, v0, L_348c58
    sltu at, v0, a0
    beq at, zero, L_348c54
    paddub a3, v0, zero
    subu v0, a0, v0
    beq zero, zero, L_348c58
    addiu v1, v0, -1
L_348c54:
    subu v1, a1, v0
L_348c58:
    bne v1, zero, L_348d18
    nop
    sw a3, 52(s4)
    paddub a0, s4, zero
    jal inflate_flush
    paddub a1, s3, zero
    lw a3, 52(s4)
    lw a0, 48(s4)
    sltu at, a3, a0
    beq at, zero, L_348c8c
    subu v1, a0, a3
    beq zero, zero, L_348c94
    addiu v1, v1, -1
L_348c8c:
    lw v1, 44(s4)
    subu v1, v1, a3
L_348c94:
    lw a2, 44(s4)
    bne a3, a2, L_348cc8
    nop
    lw a1, 40(s4)
    beq a0, a1, L_348cc8
    sltu at, a1, a0
    beq at, zero, L_348cc0
    paddub a3, a1, zero
    subu v1, a0, a1
    beq zero, zero, L_348cc4
    addiu v1, v1, -1
L_348cc0:
    subu v1, a2, a1
L_348cc4:
    .word 0x00000000  /* nop */
L_348cc8:
    bne v1, zero, L_348d18
    nop
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw t0, 0(s3)
    paddub a2, v0, zero
    ld v1, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v0, s2, t0
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_348d18:
    lbu v0, 8(s1)
    paddub a2, zero, zero
    addiu v1, v1, -1
    sb v0, 0(a3)
    sb zero, 0(s1)
    beq zero, zero, L_348528
    addiu a3, a3, 1
    sw a3, 52(s4)
    paddub a0, s4, zero
    jal inflate_flush
    paddub a1, s3, zero
    lw a3, 52(s4)
    lw v1, 48(s4)
    beql v1, a3, L_348d9c
    addiu v0, zero, 8
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw t0, 0(s3)
    paddub a2, v0, zero
    ld v1, 8(s3)
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v0, s2, t0
    dsll32 v0, v0, 0x0
    dsra32 v0, v0, 0x0
    daddu v0, v1, v0
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_348d9c:
    sb v0, 0(s1)
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    addiu a2, zero, 1
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    addiu a2, zero, -3
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
    beq zero, zero, L_348e70
    nop
L_348e30:
    sd s5, 32(s4)
    sw s6, 28(s4)
    sw s7, 4(s3)
    lw v1, 0(s3)
    ld v0, 8(s3)
    addiu a2, zero, -2
    paddub a0, s4, zero
    paddub a1, s3, zero
    subu v1, s2, v1
    dsll32 v1, v1, 0x0
    dsra32 v1, v1, 0x0
    daddu v0, v0, v1
    sd v0, 8(s3)
    sw s2, 0(s3)
    jal inflate_flush
    sw a3, 52(s4)
L_348e70:
    lq ra, 128(sp)
L_348e74:
    lq s7, 112(sp)
    lq s6, 96(sp)
    lq s5, 80(sp)
    lq s4, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 144
}
#pragma pop
#else
int inflate_codes(inflate_blocks_statef *s, z_stream *z, int r)
{
    uInt j;                                     /* temporary storage */
    inflate_huft *t;                            /* temporary pointer */
    uInt e;                                     /* extra bits or operation */
    uLong b;                                    /* bit buffer */
    uInt k;                                     /* bits in bit buffer */
    Bytef *p;                                   /* input data pointer */
    uInt n;                                     /* bytes available there */
    Bytef *q;                                   /* output window write pointer */
    uInt m;                                     /* bytes to end of window or read pointer */
    Bytef *f;                                   /* pointer to copy strings from */
    inflate_codes_statef *c = s->sub.decode.codes; /* codes state */

    /* the input and output to locals (UPDATE restores them) */
    LOAD

    while (1) switch (c->mode) {
    case COD_START:                             /* x: set up for LEN */
        if (m >= 258 && n >= 10) {
            UPDATE
            r = inflate_fast(c->lbits, c->dbits, c->ltree, c->dtree, s, z);
            LOAD
            if (r != Z_OK) {
                c->mode = r == Z_STREAM_END ? COD_WASH : COD_BADCODE;
                break;
            }
        }
        c->sub.code.need = c->lbits;
        c->sub.code.tree = c->ltree;
        c->mode = COD_LEN;
        /* fall through */
    case COD_LEN:                               /* i: get length/literal/eob next */
        j = c->sub.code.need;
        NEEDBITS(j)
        t = c->sub.code.tree + ((uInt)b & inflate_mask[j]);
        DUMPBITS(t->bits)
        e = (uInt)(t->exop);
        if (e == 0) {                           /* literal */
            c->sub.lit = t->more.base;
            c->mode = COD_LIT;
            break;
        }
        if (e & 16) {                           /* length */
            c->sub.copy.get = e & 15;
            c->len = t->more.base;
            c->mode = COD_LENEXT;
            break;
        }
        if ((e & 64) == 0) {                    /* next table */
            c->sub.code.need = e;
            c->sub.code.tree = t->more.next;
            break;
        }
        if (e & 32) {                           /* end of block */
            c->mode = COD_WASH;
            break;
        }
        c->mode = COD_BADCODE;                  /* invalid code */
        z->msg = (char *)"invalid literal/length code";
        r = Z_DATA_ERROR;
        LEAVE
    case COD_LENEXT:                            /* i: getting length extra (have base) */
        j = c->sub.copy.get;
        NEEDBITS(j)
        c->len += (uInt)b & inflate_mask[j];
        DUMPBITS(j)
        c->sub.code.need = c->dbits;
        c->sub.code.tree = c->dtree;
        c->mode = COD_DIST;
        /* fall through */
    case COD_DIST:                              /* i: get distance next */
        j = c->sub.code.need;
        NEEDBITS(j)
        t = c->sub.code.tree + ((uInt)b & inflate_mask[j]);
        DUMPBITS(t->bits)
        e = (uInt)(t->exop);
        if (e & 16) {                           /* distance */
            c->sub.copy.get = e & 15;
            c->sub.copy.dist = t->more.base;
            c->mode = COD_DISTEXT;
            break;
        }
        if ((e & 64) == 0) {                    /* next table */
            c->sub.code.need = e;
            c->sub.code.tree = t->more.next;
            break;
        }
        c->mode = COD_BADCODE;                  /* invalid code */
        z->msg = (char *)"invalid distance code";
        r = Z_DATA_ERROR;
        LEAVE
    case COD_DISTEXT:                           /* i: getting distance extra */
        j = c->sub.copy.get;
        NEEDBITS(j)
        c->sub.copy.dist += (uInt)b & inflate_mask[j];
        DUMPBITS(j)
        c->mode = COD_COPY;
        /* fall through */
    case COD_COPY:                              /* o: copying bytes in window, waiting for space */
        f = (uInt)(q - s->window) < c->sub.copy.dist ?
            s->end - (c->sub.copy.dist - (q - s->window)) :
            q - c->sub.copy.dist;
        while (c->len) {
            NEEDOUT
            OUTBYTE(*f++)
            if (f == s->end)
                f = s->window;
            c->len--;
        }
        c->mode = COD_START;
        break;
    case COD_LIT:                               /* o: got literal, waiting for output space */
        NEEDOUT
        OUTBYTE(c->sub.lit)
        c->mode = COD_START;
        break;
    case COD_WASH:                              /* o: got eob, possibly more output */
        FLUSH
        if (s->read != s->write)
            LEAVE
        c->mode = COD_END;
        /* fall through */
    case COD_END:
        r = Z_STREAM_END;
        LEAVE
    case COD_BADCODE:                           /* x: got error */
        r = Z_DATA_ERROR;
        LEAVE
    default:
        r = Z_STREAM_ERROR;
        LEAVE
    }
}
#endif

/* 0x00348ea0 (24 B) the codes decoder freed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void inflate_codes_free(inflate_codes_statef *c, z_stream *z)
{
    .set noreorder
    paddub v1, a0, zero
    lw v0, 44(a1)
    lw a0, 48(a1)
    paddub a1, v1, zero
    jr v0
    nop
}
#pragma pop
#else
void inflate_codes_free(inflate_codes_statef *c, z_stream *z)
{
    ZFREE(z, c);
}
#endif

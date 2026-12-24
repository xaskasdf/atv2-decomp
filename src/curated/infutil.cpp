/* infutil.cpp - curated reconstruction of zlib's infutil.c (0x34a5f0-
 * 0x34a79f; the TU name is zlib's): the bit masks of the decoders, and the
 * copy of the window's decoded bytes to the output (the check updated on
 * the way). inftrees.cpp ends before it; trees.cpp follows.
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

/* And'ing with mask[n] masks the lower n bits */
uInt inflate_mask[17] = {                       /* 0x00410550 */
    0x0000,
    0x0001, 0x0003, 0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff,
    0x01ff, 0x03ff, 0x07ff, 0x0fff, 0x1fff, 0x3fff, 0x7fff, 0xffff};

/* 0x0034a5f0 (428 B) as much as possible copied from the window to the
   output (to the window's end, then from its start): r, or Z_OK for a
   Z_BUF_ERROR when something was copied */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_flush(inflate_blocks_statef *s, z_stream *z, int r)
{
    .set noreorder
    addiu sp, sp, -112
    sq ra, 96(sp)
    sq s5, 80(sp)
    sq s4, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw s2, 48(a0)
    lw v0, 52(a0)
    lw s0, 16(a1)
    paddub s3, a2, zero
    paddub s5, a0, zero
    sltu at, v0, s2
    bne at, zero, L_34a638
    paddub s4, a1, zero
    beq zero, zero, L_34a644
    subu s1, v0, s2
L_34a638:
    lw v0, 44(s5)
    .word 0x00000000  /* nop */
    subu s1, v0, s2
L_34a644:
    lw v0, 20(s4)
    sltu at, v0, s1
    beq at, zero, L_34a658
    nop
    paddub s1, v0, zero
L_34a658:
    beq s1, zero, L_34a66c
    addiu v0, zero, -5
    bne s3, v0, L_34a66c
    nop
    paddub s3, zero, zero
L_34a66c:
    lw v0, 20(s4)
    dsll32 v1, s1, 0x0
    dsrl32 v1, v1, 0x0
    subu v0, v0, s1
    sw v0, 20(s4)
    ld v0, 24(s4)
    daddu v0, v0, v1
    sd v0, 24(s4)
    lw v0, 56(s5)
    beq v0, zero, L_34a6b4
    paddub a0, s0, zero
    ld a0, 64(s5)
    paddub a1, s2, zero
    jalr ra, v0
    paddub a2, s1, zero
    sd v0, 64(s5)
    sd v0, 56(s4)
    paddub a0, s0, zero
L_34a6b4:
    paddub a1, s2, zero
    .word 0x0c0db25a
    paddub a2, s1, zero
    lw v1, 44(s5)
    addu s2, s2, s1
    bne s2, v1, L_34a76c
    addu s0, s0, s1
    lw v0, 52(s5)
    bne v0, v1, L_34a6e0
    lw s2, 40(s5)
    sw s2, 52(s5)
L_34a6e0:
    lw v0, 52(s5)
    lw v1, 20(s4)
    subu s1, v0, s2
    sltu at, v1, s1
    beq at, zero, L_34a6fc
    nop
    paddub s1, v1, zero
L_34a6fc:
    beq s1, zero, L_34a710
    addiu v0, zero, -5
    bne s3, v0, L_34a710
    nop
    paddub s3, zero, zero
L_34a710:
    lw v0, 20(s4)
    dsll32 v1, s1, 0x0
    dsrl32 v1, v1, 0x0
    subu v0, v0, s1
    sw v0, 20(s4)
    ld v0, 24(s4)
    daddu v0, v0, v1
    sd v0, 24(s4)
    lw v0, 56(s5)
    beq v0, zero, L_34a758
    paddub a0, s0, zero
    ld a0, 64(s5)
    paddub a1, s2, zero
    jalr ra, v0
    paddub a2, s1, zero
    sd v0, 64(s5)
    sd v0, 56(s4)
    paddub a0, s0, zero
L_34a758:
    paddub a1, s2, zero
    .word 0x0c0db25a
    paddub a2, s1, zero
    addu s0, s0, s1
    addu s2, s2, s1
L_34a76c:
    sw s0, 16(s4)
    sw s2, 48(s5)
    paddub v0, s3, zero
    lq ra, 96(sp)
    lq s5, 80(sp)
    lq s4, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 112
}
#pragma pop
#else
int inflate_flush(inflate_blocks_statef *s, z_stream *z, int r)
{
    Bytef *p;
    uInt n;
    Bytef *q;

    /* local copies of source and destination pointers */
    p = z->next_out;
    q = s->read;

    /* the bytes to copy as far as the end of the window */
    n = (uInt)((q <= s->write ? s->write : s->end) - q);
    if (n > z->avail_out)
        n = z->avail_out;
    if (n && r == Z_BUF_ERROR)
        r = Z_OK;

    /* update counters */
    z->avail_out -= n;
    z->total_out += n;

    /* update check information */
    if (s->checkfn != Z_NULL)
        z->adler = s->check = (*s->checkfn)(s->check, q, n);

    /* copy as far as the end of the window */
    zmemcpy(p, q, n);
    p += n;
    q += n;

    /* more to copy at the beginning of the window? */
    if (q == s->end) {
        /* wrap pointers */
        q = s->window;
        if (s->write == s->end)
            s->write = s->window;

        /* the bytes to copy */
        n = (uInt)(s->write - q);
        if (n > z->avail_out)
            n = z->avail_out;
        if (n && r == Z_BUF_ERROR)
            r = Z_OK;

        /* update counters */
        z->avail_out -= n;
        z->total_out += n;

        /* update check information */
        if (s->checkfn != Z_NULL)
            z->adler = s->check = (*s->checkfn)(s->check, q, n);

        /* copy */
        zmemcpy(p, q, n);
        p += n;
        q += n;
    }

    /* update pointers */
    z->next_out = p;
    s->read = q;

    return r;
}
#endif

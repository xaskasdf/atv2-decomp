/* inffast.cpp - curated reconstruction of zlib's inffast.c (0x348ec0-
 * 0x34933f; the TU name is zlib's): the fast path of inflate_codes, taken
 * while there are at least 258 bytes of window and 10 of input - the
 * codes decoded without checks for either. infcodes.cpp ends before it;
 * inflate.cpp follows.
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

/* bit input with no checking, and the unused bytes given back */
#define GRABBITS(j)             { while (k < (j)) { b |= ((uLong)NEXTBYTE) << k; k += 8; } }
#define UNGRAB                  { n += (c = k >> 3); p -= c; k &= 7; }

/* 0x00348ec0 (1140 B) the codes decoded with the trees tl (bl bits per
   lookup) and td (bd bits) until the window or the input runs short:
   Z_OK, Z_STREAM_END at the end-of-block code, Z_DATA_ERROR */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_fast(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td,
                 inflate_blocks_statef *s, z_stream *z)
{
    .set noreorder
    addiu sp, sp, -32
    sq ra, 16(sp)
    sq s0, 0(sp)
    lw t7, 52(t0)
    lw v0, 48(t0)
    lw t3, 4(t1)
    ld v1, 32(t0)
    lw t2, 28(t0)
    sltu at, t7, v0
    beq at, zero, L_348ef8
    lw t6, 0(t1)
    subu v0, v0, t7
    beq zero, zero, L_348f00
    addiu t4, v0, -1
L_348ef8:
    lw v0, 44(t0)
    subu t4, v0, t7
L_348f00:
    lui v0, 0x41
    sll a0, a0, 0x2
    addiu v0, v0, 1360
    addu v0, v0, a0
    lw a0, 0(v0)
    sll a1, a1, 0x2
    lui v0, 0x41
    addiu v0, v0, 1360
    addu v0, v0, a1
    lw a1, 0(v0)
    .word 0x00000000  /* nop */
    sltiu at, t2, 20
L_348f30:
    beq at, zero, L_348f5c
    dsll32 v0, v1, 0x0
L_348f38:
    lbu v0, 0(t6)
    addiu t3, t3, -1
    dsllv v0, v0, t2
    or v1, v1, v0
    addiu t2, t2, 8
    sltiu v0, t2, 20
    bne v0, zero, L_348f38
    addiu t6, t6, 1
    dsll32 v0, v1, 0x0
L_348f5c:
    dsra32 v0, v0, 0x0
    and v0, v0, a0
    sll v0, v0, 0x3
    addu s0, a2, v0
    lbu t8, 0(s0)
    bne t8, zero, L_348f98
    nop
    lbu t5, 1(s0)
    lbu v0, 4(s0)
    addiu t4, t4, -1
    dsrlv v1, v1, t5
    sb v0, 0(t7)
    subu t2, t2, t5
    beq zero, zero, L_3492c8
    addiu t7, t7, 1
L_348f98:
    lbu t5, 1(s0)
    andi v0, t8, 0x10
    dsrlv v1, v1, t5
    beq v0, zero, L_3491c4
    subu t2, t2, t5
    lw v0, 4(s0)
    andi t8, t8, 0xf
    lui t5, 0x41
    subu t2, t2, t8
    addiu t5, t5, 1360
    sltiu at, t2, 15
    sll s0, t8, 0x2
    addu t5, t5, s0
    lw t5, 0(t5)
    and t5, v1, t5
    addu t5, v0, t5
    beq at, zero, L_349000
    dsrlv v1, v1, t8
L_348fe0:
    lbu v0, 0(t6)
    addiu t3, t3, -1
    dsllv v0, v0, t2
    or v1, v1, v0
    addiu t2, t2, 8
    sltiu v0, t2, 15
    bne v0, zero, L_348fe0
    addiu t6, t6, 1
L_349000:
    dsll32 v0, v1, 0x0
    dsra32 v0, v0, 0x0
    and v0, v0, a1
    sll v0, v0, 0x3
    addu v0, a3, v0
    lbu t8, 0(v0)
    .word 0x00000000  /* nop */
    .word 0x00000000  /* nop */
    lui t9, 0x41
    addiu ra, t9, 1360
L_349028:
    lbu t9, 1(v0)
    andi s0, t8, 0x10
    dsrlv v1, v1, t9
    beq s0, zero, L_34913c
    subu t2, t2, t9
    andi t8, t8, 0xf
    sltu at, t2, t8
    beq at, zero, L_349070
    nop
    .word 0x00000000  /* nop */
L_349050:
    lbu s0, 0(t6)
    addiu t3, t3, -1
    dsllv s0, s0, t2
    or v1, v1, s0
    addiu t2, t2, 8
    sltu s0, t2, t8
    bne s0, zero, L_349050
    addiu t6, t6, 1
L_349070:
    lw ra, 4(v0)
    dsll32 t9, t8, 0x0
    sll s0, t8, 0x2
    subu t2, t2, t8
    dsrl32 t9, t9, 0x0
    subu t4, t4, t5
    lui v0, 0x41
    addiu v0, v0, 1360
    addu v0, v0, s0
    lw s0, 0(v0)
    lw v0, 40(t0)
    and t8, v1, s0
    addu s0, ra, t8
    subu t8, t7, v0
    sltu v0, t8, s0
    bne v0, zero, L_3490d8
    dsrlv v1, v1, t9
    subu t8, t7, s0
    lbu v0, 0(t8)
    addiu t5, t5, -2
    sb v0, 0(t7)
    lbu v0, 1(t8)
    sb v0, 1(t7)
    addiu t8, t8, 2
    beq zero, zero, L_349118
    addiu t7, t7, 2
L_3490d8:
    lw v0, 44(t0)
    subu s0, s0, t8
    sltu at, s0, t5
    beq at, zero, L_349118
    subu t8, v0, s0
    subu t5, t5, s0
L_3490f0:
    lbu v0, 0(t8)
    addiu s0, s0, -1
    sb v0, 0(t7)
    addiu t8, t8, 1
    addiu t7, t7, 1
    bne s0, zero, L_3490f0
    nop
    lw t8, 40(t0)
    .word 0x00000000  /* nop */
    .word 0x00000000  /* nop */
L_349118:
    lbu v0, 0(t8)
    addiu t5, t5, -1
    sb v0, 0(t7)
    addiu t8, t8, 1
    addiu t7, t7, 1
    bne t5, zero, L_349118
    nop
    beq zero, zero, L_3492cc
    sltiu v0, t4, 258
L_34913c:
    andi t9, t8, 0x40
    bnel t9, zero, L_349174
    lui v0, 0x44
    sll t8, t8, 0x2
    addu t8, ra, t8
    lw t8, 0(t8)
    dsll32 t9, v1, 0x0
    lw v0, 4(v0)
    dsra32 t9, t9, 0x0
    and t8, t9, t8
    sll t8, t8, 0x3
    addu v0, v0, t8
    beq zero, zero, L_349028
    lbu t8, 0(v0)
L_349174:
    addiu v0, v0, 31264
    sw v0, 32(t1)
    srl v0, t2, 0x3
    sd v1, 32(t0)
    andi t2, t2, 0x7
    addu t3, t3, v0
    sw t2, 28(t0)
    sw t3, 4(t1)
    lw a0, 0(t1)
    ld v1, 8(t1)
    subu t6, t6, v0
    addiu v0, zero, -3
    subu a0, t6, a0
    dsll32 a0, a0, 0x0
    dsra32 a0, a0, 0x0
    daddu v1, v1, a0
    sd v1, 8(t1)
    sw t6, 0(t1)
    beq zero, zero, L_349324
    sw t7, 52(t0)
L_3491c4:
    andi v0, t8, 0x40
    bne v0, zero, L_349228
    andi v0, t8, 0x20
    lui v0, 0x41
    sll t5, t8, 0x2
    addiu v0, v0, 1360
    addu v0, v0, t5
    lw t5, 0(v0)
    dsll32 t8, v1, 0x0
    dsra32 t8, t8, 0x0
    lw v0, 4(s0)
    and t5, t8, t5
    sll t5, t5, 0x3
    addu s0, v0, t5
    lbu t8, 0(s0)
    bne t8, zero, L_348f98
    nop
    lbu t5, 1(s0)
    lbu v0, 4(s0)
    addiu t4, t4, -1
    dsrlv v1, v1, t5
    sb v0, 0(t7)
    subu t2, t2, t5
    beq zero, zero, L_3492c8
    addiu t7, t7, 1
L_349228:
    beq v0, zero, L_349278
    lui v0, 0x44
    srl v0, t2, 0x3
    sd v1, 32(t0)
    andi t2, t2, 0x7
    addu t3, t3, v0
    sw t2, 28(t0)
    sw t3, 4(t1)
    lw a0, 0(t1)
    ld v1, 8(t1)
    subu t6, t6, v0
    addiu v0, zero, 1
    subu a0, t6, a0
    dsll32 a0, a0, 0x0
    dsra32 a0, a0, 0x0
    daddu v1, v1, a0
    sd v1, 8(t1)
    sw t6, 0(t1)
    beq zero, zero, L_349324
    sw t7, 52(t0)
L_349278:
    addiu v0, v0, 31296
    sw v0, 32(t1)
    srl v0, t2, 0x3
    sd v1, 32(t0)
    andi t2, t2, 0x7
    addu t3, t3, v0
    sw t2, 28(t0)
    sw t3, 4(t1)
    lw a0, 0(t1)
    ld v1, 8(t1)
    subu t6, t6, v0
    addiu v0, zero, -3
    subu a0, t6, a0
    dsll32 a0, a0, 0x0
    dsra32 a0, a0, 0x0
    daddu v1, v1, a0
    sd v1, 8(t1)
    sw t6, 0(t1)
    beq zero, zero, L_349324
    sw t7, 52(t0)
L_3492c8:
    sltiu v0, t4, 258
L_3492cc:
    bne v0, zero, L_3492e4
    srl v0, t2, 0x3
    sltiu at, t3, 10
    beq at, zero, L_348f30
    sltiu at, t2, 20
    srl v0, t2, 0x3
L_3492e4:
    sd v1, 32(t0)
    andi t2, t2, 0x7
    addu t3, t3, v0
    sw t2, 28(t0)
    sw t3, 4(t1)
    lw a0, 0(t1)
    ld v1, 8(t1)
    subu t6, t6, v0
    paddub v0, zero, zero
    subu a0, t6, a0
    dsll32 a0, a0, 0x0
    dsra32 a0, a0, 0x0
    daddu v1, v1, a0
    sd v1, 8(t1)
    sw t6, 0(t1)
    sw t7, 52(t0)
L_349324:
    lq ra, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
int inflate_fast(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td,
                 inflate_blocks_statef *s, z_stream *z)
{
    inflate_huft *t;                            /* temporary pointer */
    uInt e;                                     /* extra bits or operation */
    uLong b;                                    /* bit buffer */
    uInt k;                                     /* bits in bit buffer */
    Bytef *p;                                   /* input data pointer */
    uInt n;                                     /* bytes available there */
    Bytef *q;                                   /* output window write pointer */
    uInt m;                                     /* bytes to end of window or read pointer */
    uInt ml;                                    /* mask for literal/length tree */
    uInt md;                                    /* mask for distance tree */
    uInt c;                                     /* bytes to copy */
    uInt d;                                     /* distance back to copy from */
    Bytef *r;                                   /* copy source pointer */

    /* load input, output, bit values */
    LOAD

    /* initialize masks */
    ml = inflate_mask[bl];
    md = inflate_mask[bd];

    /* do until not enough input or output space for fast loop */
    do {                                        /* assume called with m >= 258 && n >= 10 */
        /* get literal/length code */
        GRABBITS(20)                            /* max bits for literal/length code */
        if ((e = (t = tl + ((uInt)b & ml))->exop) == 0) {
            DUMPBITS(t->bits)
            *q++ = (Byte)t->more.base;
            m--;
            continue;
        }
        do {
            DUMPBITS(t->bits)
            if (e & 16) {
                /* get extra bits for length */
                e &= 15;
                c = t->more.base + ((uInt)b & inflate_mask[e]);
                DUMPBITS(e)

                /* decode distance base of block to copy */
                GRABBITS(15)                    /* max bits for distance code */
                e = (t = td + ((uInt)b & md))->exop;
                do {
                    DUMPBITS(t->bits)
                    if (e & 16) {
                        /* get extra bits to add to distance base */
                        e &= 15;
                        GRABBITS(e)             /* get extra bits (up to 13) */
                        d = t->more.base + ((uInt)b & inflate_mask[e]);
                        DUMPBITS(e)

                        /* do the copy */
                        m -= c;
                        if ((uInt)(q - s->window) >= d) {   /* offset before dest */
                            r = q - d;                      /* just copy */
                            *q++ = *r++;  c--;  /* minimum count is three, */
                            *q++ = *r++;  c--;  /* so unroll loop a little */
                        } else {                /* else offset after destination */
                            e = d - (q - s->window);        /* bytes from offset to end */
                            r = s->end - e;                 /* pointer to offset */
                            if (c > e) {                    /* if source crosses, */
                                c -= e;                     /* copy to end of window */
                                do {
                                    *q++ = *r++;
                                } while (--e);
                                r = s->window;              /* copy rest from start of window */
                            }
                        }
                        do {                    /* copy all or what's left */
                            *q++ = *r++;
                        } while (--c);
                        break;
                    } else if ((e & 64) == 0) {
                        e = (t = t->more.next + ((uInt)b & inflate_mask[e]))->exop;
                    } else {
                        z->msg = (char *)"invalid distance code";
                        UNGRAB
                        UPDATE
                        return Z_DATA_ERROR;
                    }
                } while (1);
                break;
            }
            if ((e & 64) == 0) {
                if ((e = (t = t->more.next + ((uInt)b & inflate_mask[e]))->exop) == 0) {
                    DUMPBITS(t->bits)
                    *q++ = (Byte)t->more.base;
                    m--;
                    break;
                }
            } else if (e & 32) {
                UNGRAB
                UPDATE
                return Z_STREAM_END;
            } else {
                z->msg = (char *)"invalid literal/length code";
                UNGRAB
                UPDATE
                return Z_DATA_ERROR;
            }
        } while (1);
    } while (m >= 258 && n >= 10);

    /* not enough input or output--restore pointers and return */
    UNGRAB
    UPDATE
    return Z_OK;
}
#endif

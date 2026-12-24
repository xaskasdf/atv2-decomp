/* inftrees.cpp - curated reconstruction of zlib's inftrees.c (0x349b40-
 * 0x34a5ef; the TU name is zlib's): the Huffman decoding tables - built
 * from code lengths (allocated per table and chained through their first
 * entries, so they can be freed), the dynamic blocks' bit length, literal
 * and distance tables, and the fixed tables built once into a static pool.
 * inflate.cpp ends before it; infutil.cpp follows.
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

#define BMAX                    15      /* maximum bit length of any code */
#define N_MAX                   288     /* maximum number of codes in any set */
#define FIXEDH                  530     /* number of hufts used by the fixed tables */

/* the length and distance codes' bases and extra bits */
static const uInt cplens[31] = {                /* 0x00410350 copy lengths for codes 257..285 */
    3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258, 0, 0};
static const uInt cplext[31] = {                /* 0x004103d0 extra bits (192: invalid) */
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0, 192, 192};
static const uInt cpdist[30] = {                /* 0x00410450 copy offsets for codes 0..29 */
    1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
    8193, 12289, 16385, 24577};
static const uInt cpdext[30] = {                /* 0x004104d0 extra bits */
    0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10, 11, 11,
    12, 12, 13, 13};

/* the fixed tables, built once */
static int fixed_built = 0;                     /* 0x004615dc */
static inflate_huft fixed_mem[FIXEDH];          /* 0x004fbe30 */
static uInt fixed_bl;                           /* 0x004615e0 */
static uInt fixed_bd;                           /* 0x004615e4 */
static inflate_huft *fixed_tl;                  /* 0x004615e8 */
static inflate_huft *fixed_td;                  /* 0x004615ec */

/* 0x00349b40 (1528 B) the decoding tables of the n code lengths b (the s
   first codes simple, the others with the bases d and extra bits e); the
   first table to *t, its lookup bits (at most *m) to *m. Z_OK, Z_BUF_ERROR
   when incomplete (still built), Z_DATA_ERROR, Z_MEM_ERROR */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm int huft_build(uIntf *b, uInt n, uInt s, const uIntf *d, const uIntf *e,
                      inflate_huft **t, uIntf *m, z_stream *zs)
{
    .set noreorder
    addiu sp, sp, -1680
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
    sw t0, 308(sp)
    sw zero, 320(sp)
    addiu t0, sp, 324
    sw zero, 0(t0)
    sw zero, 328(sp)
    sw zero, 332(sp)
    sw zero, 336(sp)
    sw zero, 340(sp)
    sw zero, 344(sp)
    sw zero, 348(sp)
    sw zero, 352(sp)
    sw zero, 356(sp)
    sw zero, 360(sp)
    sw zero, 364(sp)
    sw zero, 368(sp)
    sw t1, 288(sp)
    sw zero, 372(sp)
    sw a2, 316(sp)
    sw a3, 312(sp)
    sw zero, 376(sp)
    addiu t1, sp, 380
    sw t3, 284(sp)
    sw zero, 0(t1)
    paddub a3, a0, zero
    paddub a2, a1, zero
L_349bd0:
    lw v0, 0(a3)
    addiu a2, a2, -1
    sll v0, v0, 0x2
    addu v1, v0, sp
    lw v0, 320(v1)
    addiu a3, a3, 4
    addiu v0, v0, 1
    bne a2, zero, L_349bd0
    sw v0, 320(v1)
    lw v0, 320(sp)
    bne v0, a1, L_349c14
    nop
    lw v0, 288(sp)
    sw zero, 0(v0)
    sw zero, 0(t2)
    beq zero, zero, L_34a108
    paddub v0, zero, zero
L_349c14:
    lw s1, 0(t2)
    addiu a3, zero, 1
L_349c1c:
    lw v0, 0(t0)
    bne v0, zero, L_349c3c
    sltu at, s1, a3
    addiu a3, a3, 1
    sltiu at, a3, 16
    bne at, zero, L_349c1c
    addiu t0, t0, 4
    sltu at, s1, a3
L_349c3c:
    beq at, zero, L_349c48
    paddub fp, a3, zero
    paddub s1, a3, zero
L_349c48:
    addiu v0, zero, 15
L_349c4c:
    lw v1, 0(t1)
    bne v1, zero, L_349c6c
    sltu at, v0, s1
    addiu v0, v0, -1
    bne v0, zero, L_349c4c
    addiu t1, t1, -4
    .word 0x00000000  /* nop */
    sltu at, v0, s1
L_349c6c:
    beq at, zero, L_349c78
    sw v0, 188(sp)
    paddub s1, v0, zero
L_349c78:
    addiu v1, zero, 1
    sllv v1, v1, a3
    sltu at, a3, v0
    sw s1, 0(t2)
    beq at, zero, L_349cd8
    sw v1, 192(sp)
    sll v1, a3, 0x2
    addu v1, v1, sp
    addiu t0, v1, 320
L_349c9c:
    lw a2, 0(t0)
    lw v1, 192(sp)
    subu v1, v1, a2
    sw v1, 192(sp)
    lw v1, 192(sp)
    bgezl v1, L_349cc0
    sll v1, v1, 0x1
    beq zero, zero, L_34a108
    addiu v0, zero, -3
L_349cc0:
    addiu a3, a3, 1
    sw v1, 192(sp)
    sltu v1, a3, v0
    bne v1, zero, L_349c9c
    addiu t0, t0, 4
    .word 0x00000000  /* nop */
L_349cd8:
    sll v1, v0, 0x2
    addu v1, v1, sp
    addiu a3, v1, 320
    lw a2, 0(a3)
    lw v1, 192(sp)
    subu v1, v1, a2
    sw v1, 192(sp)
    lw v1, 192(sp)
    bgezl v1, L_349d08
    addu v1, a2, v1
    beq zero, zero, L_34a108
    addiu v0, zero, -3
L_349d08:
    sw v1, 0(a3)
    addiu v0, v0, -1
    sw zero, 1604(sp)
    paddub t0, zero, zero
    addiu a3, sp, 324
    beq v0, zero, L_349d40
    addiu a2, sp, 1608
L_349d24:
    lw v1, 0(a3)
    addiu v0, v0, -1
    addu t0, t0, v1
    sw t0, 0(a2)
    addiu a3, a3, 4
    bne v0, zero, L_349d24
    addiu a2, a2, 4
L_349d40:
    paddub a3, zero, zero
    paddub v0, a0, zero
L_349d48:
    addiu a0, v0, 4
    lw v0, 0(v0)
    beql v0, zero, L_349d7c
    addiu a3, a3, 1
    sll v0, v0, 0x2
    addu a2, v0, sp
    lw v1, 1600(a2)
    addiu v0, v1, 1
    sw v0, 1600(a2)
    sll v0, v1, 0x2
    addu v0, v0, sp
    sw a3, 448(v0)
    addiu a3, a3, 1
L_349d7c:
    sltu v0, a3, a1
    bne v0, zero, L_349d48
    paddub v0, a0, zero
    lw v1, 188(sp)
    addiu v0, sp, 448
    sw v0, 256(sp)
    sw zero, 1600(sp)
    sw zero, 384(sp)
    paddub s4, zero, zero
    slt at, v1, fp
    addiu s0, zero, -1
    subu s2, zero, s1
    paddub v0, zero, zero
    bne at, zero, L_34a0d8
    paddub s6, zero, zero
    sll v1, a1, 0x2
    addu v1, v1, sp
    addiu v1, v1, 448
    sw v1, 240(sp)
    sll v1, fp, 0x2
    addu v1, v1, sp
    addiu v1, v1, 320
    sw v1, 224(sp)
L_349dd8:
    lw v1, 224(sp)
    lw v1, 0(v1)
    sw v1, 160(sp)
    lw a0, 160(sp)
    paddub v1, a0, zero
    addiu v1, v1, -1
    beq a0, zero, L_34a0b8
    sw v1, 160(sp)
    addiu a0, fp, -1
    addiu v1, zero, 1
    sllv v1, v1, a0
    sw v1, 208(sp)
L_349e08:
    sll v1, s0, 0x2
    addu v1, v1, sp
    addiu s3, v1, 384
    beq zero, zero, L_349f58
    addiu s7, v1, 1600
L_349e1c:
    lw v0, 188(sp)
    addu s2, s2, s1
    addiu s3, s3, 4
    addiu s7, s7, 4
    subu a0, v0, s2
    sltu at, s1, a0
    beq at, zero, L_349e40
    addiu s0, s0, 1
    paddub a0, s1, zero
L_349e40:
    subu s5, fp, s2
    addiu v0, zero, 1
    sllv v1, v0, s5
    lw v0, 160(sp)
    addiu v0, v0, 1
    sltu at, v0, v1
    beql at, zero, L_349eb4
    addiu v0, zero, 1
    lw a1, 224(sp)
    sltu at, s5, a0
    beq at, zero, L_349eb0
    subu v1, v1, v0
    addiu s5, s5, 1
    sltu at, s5, a0
    beq at, zero, L_349eb0
    nop
    addiu a1, a1, 4
L_349e84:
    lw v0, 0(a1)
    sll v1, v1, 0x1
    sltu at, v0, v1
    beq at, zero, L_349eb0
    nop
    subu v1, v1, v0
    addiu s5, s5, 1
    sltu v0, s5, a0
    bnel v0, zero, L_349e84
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
L_349eb0:
    addiu v0, zero, 1
L_349eb4:
    sllv s6, v0, s5
    lw v0, 284(sp)
    addiu a1, s6, 1
    lw a0, 48(v0)
    lw v0, 40(v0)
    jalr ra, v0
    addiu a2, zero, 8
    bne v0, zero, L_349ef8
    nop
    beq s0, zero, L_349ef0
    addiu v0, zero, -4
    lw a0, 384(sp)
    jal inflate_trees_free
    lw a1, 284(sp)
    addiu v0, zero, -4
L_349ef0:
    beq zero, zero, L_34a10c
    lq ra, 144(sp)
L_349ef8:
    lw v1, 288(sp)
    addiu a0, v0, 8
    sw a0, 0(v1)
    addiu v1, v0, 4
    sw zero, 4(v0)
    addiu v0, v0, 8
    sw v1, 288(sp)
    beq s0, zero, L_349f58
    sw v0, 0(s3)
    sw s4, 0(s7)
    subu v1, s2, s1
    sb s1, 1673(sp)
    srlv v1, s4, v1
    sb s5, 1672(sp)
    sll a1, v1, 0x3
    sw v0, 1676(sp)
    addiu v1, sp, 1672
    lw a0, -4(s3)
    lwc1 $f1, 0(v1)
    lwc1 $f0, 4(v1)
    addu v1, a0, a1
    swc1 $f1, 0(v1)
    swc1 $f0, 4(v1)
    .word 0x00000000  /* nop */
L_349f58:
    addu v1, s2, s1
    slt at, v1, fp
    bne at, zero, L_349e1c
    subu v1, fp, s2
    sb v1, 1673(sp)
    lw a0, 256(sp)
    lw v1, 240(sp)
    sltu v1, a0, v1
    bne v1, zero, L_349f8c
    paddub v1, a0, zero
    addiu v1, zero, 192
    beq zero, zero, L_349ff8
    sb v1, 1672(sp)
L_349f8c:
    lw a0, 0(v1)
    lw v1, 316(sp)
    sltu at, a0, v1
    beql at, zero, L_349fc4
    subu v1, a0, v1
    sltiu at, a0, 256
    addiu v1, zero, 96
    movn v1, zero, at
    sb v1, 1672(sp)
    lw v1, 256(sp)
    sw a0, 1676(sp)
    addiu v1, v1, 4
    beq zero, zero, L_349ff8
    sw v1, 256(sp)
L_349fc4:
    sll a0, v1, 0x2
    lw v1, 308(sp)
    addu v1, v1, a0
    lbu a1, 0(v1)
    lw v1, 312(sp)
    addu a0, v1, a0
    lw v1, 256(sp)
    addiu v1, v1, 4
    sw v1, 256(sp)
    addiu v1, a1, 80
    sb v1, 1672(sp)
    lw v1, 0(a0)
    sw v1, 1676(sp)
L_349ff8:
    srlv a3, s4, s2
    subu a0, fp, s2
    addiu v1, zero, 1
    sltu at, a3, s6
    beq at, zero, L_34a048
    sllv t0, v1, a0
    sll v1, a3, 0x3
    addu a1, v0, v1
    sll a2, t0, 0x3
    .word 0x00000000  /* nop */
    addiu a0, sp, 1672
L_34a024:
    lwc1 $f1, 0(a0)
    lwc1 $f0, 4(a0)
    addu a3, a3, t0
    sltu v1, a3, s6
    swc1 $f1, 0(a1)
    swc1 $f0, 4(a1)
    bne v1, zero, L_34a024
    addu a1, a1, a2
    .word 0x00000000  /* nop */
L_34a048:
    beq zero, zero, L_34a058
    lw a0, 208(sp)
L_34a050:
    srl a0, a0, 0x1
    .word 0x00000000  /* nop */
L_34a058:
    and v1, s4, a0
    bnel v1, zero, L_34a050
    xor s4, s4, a0
    sll v1, s0, 0x2
    addu v1, v1, sp
    xor s4, s4, a0
    addiu a2, v1, 1600
    beq zero, zero, L_34a088
    addiu a1, zero, 1
L_34a07c:
    addiu s0, s0, -1
    subu s2, s2, s1
    .word 0x00000000  /* nop */
L_34a088:
    sllv v1, a1, s2
    addiu v1, v1, -1
    and a0, s4, v1
    lw v1, 0(a2)
    bnel a0, v1, L_34a07c
    addiu a2, a2, -4
    lw a0, 160(sp)
    paddub v1, a0, zero
    addiu v1, v1, -1
    bne a0, zero, L_349e08
    sw v1, 160(sp)
    .word 0x00000000  /* nop */
L_34a0b8:
    lw v1, 224(sp)
    addiu fp, fp, 1
    addiu v1, v1, 4
    sw v1, 224(sp)
    lw v1, 188(sp)
    slt at, v1, fp
    beq at, zero, L_349dd8
    nop
L_34a0d8:
    lw v0, 192(sp)
    beq v0, zero, L_34a108
    paddub v0, zero, zero
    lw v0, 188(sp)
    addiu v1, zero, 1
    bne v0, v1, L_34a0fc
    addiu v0, zero, -5
    beq zero, zero, L_34a104
    nop
L_34a0fc:
    beq zero, zero, L_34a108
    nop
L_34a104:
    paddub v0, zero, zero
L_34a108:
    lq ra, 144(sp)
L_34a10c:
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
    addiu sp, sp, 1680
}
#pragma pop
#else
static int huft_build(uIntf *b, uInt n, uInt s, const uIntf *d, const uIntf *e,
                      inflate_huft **t, uIntf *m, z_stream *zs)
{
    uInt a;                                     /* counter for codes of length k */
    uInt c[BMAX + 1];                           /* bit length count table */
    uInt f;                                     /* i repeats in table every f entries */
    int g;                                      /* maximum code length */
    int h;                                      /* table level */
    uInt i;                                     /* counter, current code */
    uInt j;                                     /* counter */
    int k;                                      /* number of bits in current code */
    int l;                                      /* bits per table (returned in m) */
    uIntf *p;                                   /* pointer into c[], b[], or v[] */
    inflate_huft *q;                            /* points to current table */
    inflate_huft r;                             /* table entry for structure assignment */
    inflate_huft *u[BMAX];                      /* table stack */
    uInt v[N_MAX];                              /* values in order of bit length */
    int w;                                      /* bits before this table == (l * h) */
    uInt x[BMAX + 1];                           /* bit offsets, then code stack */
    uIntf *xp;                                  /* pointer into x */
    int y;                                      /* number of dummy codes added */
    uInt z;                                     /* number of entries in current table */

    /* the counts for each bit length */
    p = c;
#define C0 *p++ = 0;
#define C2 C0 C0 C0 C0
#define C4 C2 C2 C2 C2
    C4                                          /* clear c[] (BMAX + 1 is 16) */
    p = b;
    i = n;
    do {
        c[*p++]++;                              /* assume all entries <= BMAX */
    } while (--i);
    if (c[0] == n) {                            /* null input: all zero length codes */
        *t = (inflate_huft *)Z_NULL;
        *m = 0;
        return Z_OK;
    }

    /* the minimum and maximum length, *m bound by those */
    l = *m;
    for (j = 1; j <= BMAX; j++)
        if (c[j])
            break;
    k = j;                                      /* minimum code length */
    if ((uInt)l < j)
        l = j;
    for (i = BMAX; i; i--)
        if (c[i])
            break;
    g = i;                                      /* maximum code length */
    if ((uInt)l > i)
        l = i;
    *m = l;

    /* the last length count adjusted to fill out the codes */
    for (y = 1 << j; j < i; j++, y <<= 1)
        if ((y -= c[j]) < 0)
            return Z_DATA_ERROR;
    if ((y -= c[i]) < 0)
        return Z_DATA_ERROR;
    c[i] += y;

    /* the starting offsets into the value table for each length */
    x[1] = j = 0;
    p = c + 1;
    xp = x + 2;
    while (--i) {                               /* note that i == g from above */
        *xp++ = (j += *p++);
    }

    /* the values in order of bit length */
    p = b;
    i = 0;
    do {
        if ((j = *p++) != 0)
            v[x[j]++] = i;
    } while (++i < n);

    /* the Huffman codes, and for each the table entries */
    x[0] = i = 0;                               /* first Huffman code is zero */
    p = v;                                      /* grab values in bit order */
    h = -1;                                     /* no tables yet--level -1 */
    w = -l;                                     /* bits decoded == (l * h) */
    u[0] = (inflate_huft *)Z_NULL;              /* just to keep compilers happy */
    q = (inflate_huft *)Z_NULL;                 /* ditto */
    z = 0;                                      /* ditto */

    /* go through the bit lengths (k already is bits in shortest code) */
    for (; k <= g; k++) {
        a = c[k];
        while (a--) {
            /* here i is the Huffman code of length k bits for value *p;
               make tables up to the required level */
            while (k > w + l) {
                h++;
                w += l;                         /* previous table always l bits */

                /* the minimum size table less than or equal to l bits */
                z = (z = g - w) > (uInt)l ? l : z; /* table size upper limit */
                if ((f = 1 << (j = k - w)) > a + 1) { /* try a k-w bit table */
                    /* too few codes for k-w bit table */
                    f -= a + 1;                 /* deduct codes from patterns left */
                    xp = c + k;
                    if (j < z)
                        while (++j < z) {       /* try smaller tables up to z bits */
                            if ((f <<= 1) <= *++xp)
                                break;          /* enough codes to use up j bits */
                            f -= *xp;           /* else deduct codes from patterns */
                        }
                }
                z = 1 << j;                     /* table entries for j-bit table */

                /* allocate and link in new table */
                if ((q = (inflate_huft *)ZALLOC(zs, z + 1, sizeof(inflate_huft))) == Z_NULL) {
                    if (h)
                        inflate_trees_free(u[0], zs);
                    return Z_MEM_ERROR;         /* not enough memory */
                }
                *t = q + 1;                     /* link to list for inflate_trees_free */
                *(t = &(q->more.next)) = Z_NULL;
                u[h] = ++q;                     /* table starts after link */

                /* connect to last table, if there is one */
                if (h) {
                    x[h] = i;                   /* save pattern for backing up */
                    r.bits = (Byte)l;           /* bits to dump before this table */
                    r.exop = (Byte)j;           /* bits in this table */
                    r.more.next = q;            /* pointer to this table */
                    j = i >> (w - l);
                    u[h - 1][j] = r;            /* connect to last table */
                }
            }

            /* the table entry in r */
            r.bits = (Byte)(k - w);
            if (p >= v + n) {
                r.exop = 128 + 64;              /* out of values--invalid code */
            } else if (*p < s) {
                r.exop = (Byte)(*p < 256 ? 0 : 32 + 64); /* 256 is end-of-block */
                r.more.base = *p++;             /* simple code is just the value */
            } else {
                r.exop = (Byte)(e[*p - s] + 16 + 64); /* non-simple--look up in lists */
                r.more.base = d[*p++ - s];
            }

            /* fill code-like entries with r */
            f = 1 << (k - w);
            for (j = i >> w; j < z; j += f)
                q[j] = r;

            /* backwards increment the k-bit code i */
            for (j = 1 << (k - 1); i & j; j >>= 1)
                i ^= j;
            i ^= j;

            /* backup over finished tables */
            while ((i & ((1 << w) - 1)) != x[h]) {
                h--;                            /* don't need to update q */
                w -= l;
            }
        }
    }

    /* Z_BUF_ERROR if given an incomplete table */
    return y != 0 && g != 1 ? Z_BUF_ERROR : Z_OK;
}
#endif

/* 0x0034a140 (140 B) the dynamic block's bit length table (*bb lookup
   bits) from the 19 code lengths c */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_trees_bits(uIntf *c, uIntf *bb, inflate_huft **tb, z_stream *z)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s0, a3, zero
    paddub t2, a1, zero
    paddub s1, a2, zero
    addiu a1, zero, 19
    paddub a2, a1, zero
    paddub a3, zero, zero
    paddub t0, zero, zero
    paddub t1, s1, zero
    jal huft_build
    paddub t3, s0, zero
    addiu v1, zero, -3
    bne v0, v1, L_34a194
    addiu v1, zero, -5
    lui v1, 0x44
    addiu v1, v1, 31552
    beq zero, zero, L_34a1b8
    sw v1, 32(s0)
L_34a194:
    bne v0, v1, L_34a1b8
    nop
    lw a0, 0(s1)
    jal inflate_trees_free
    paddub a1, s0, zero
    lui v0, 0x44
    addiu v0, v0, 31600
    sw v0, 32(s0)
    addiu v0, zero, -3
L_34a1b8:
    lq ra, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int inflate_trees_bits(uIntf *c, uIntf *bb, inflate_huft **tb, z_stream *z)
{
    int r;

    r = huft_build(c, 19, 19, (uIntf *)Z_NULL, (uIntf *)Z_NULL, tb, bb, z);
    if (r == Z_DATA_ERROR) {
        z->msg = (char *)"oversubscribed dynamic bit lengths tree";
    } else if (r == Z_BUF_ERROR) {
        inflate_trees_free(*tb, z);
        z->msg = (char *)"incomplete dynamic bit lengths tree";
        r = Z_DATA_ERROR;
    }
    return r;
}
#endif

/* 0x0034a1d0 (360 B) the dynamic block's literal/length (nl codes) and
   distance (nd codes) tables from the code lengths c. The distance
   table's messages are the literal one's */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_trees_dynamic(uInt nl, uInt nd, uIntf *c, uIntf *bl, uIntf *bd,
                          inflate_huft **tl, inflate_huft **td, z_stream *z)
{
    .set noreorder
    addiu sp, sp, -128
    sq ra, 112(sp)
    sq s6, 96(sp)
    sq s5, 80(sp)
    sq s4, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    paddub s1, t2, zero
    paddub t2, a3, zero
    lui v0, 0x41
    addiu a3, v0, 848
    sq s0, 0(sp)
    paddub s4, a2, zero
    paddub s6, a0, zero
    paddub s5, a1, zero
    paddub s3, t0, zero
    lui v0, 0x41
    paddub s2, t1, zero
    paddub s0, t3, zero
    paddub a0, s4, zero
    paddub a1, s6, zero
    addiu a2, zero, 257
    jal huft_build
    addiu t0, v0, 976
    beql v0, zero, L_34a284
    sll v0, s6, 0x2
    addiu v1, zero, -3
    bne v0, v1, L_34a258
    addiu v1, zero, -5
    lui v1, 0x44
    addiu v1, v1, 31648
    beq zero, zero, L_34a27c
    sw v1, 32(s0)
L_34a258:
    bne v0, v1, L_34a310
    nop
    lw a0, 0(s2)
    jal inflate_trees_free
    paddub a1, s0, zero
    lui v0, 0x44
    addiu v0, v0, 31696
    sw v0, 32(s0)
    addiu v0, zero, -3
L_34a27c:
    beq zero, zero, L_34a314
    lq ra, 112(sp)
L_34a284:
    addu a0, s4, v0
    lui v0, 0x41
    addiu a3, v0, 1104
    lui v0, 0x41
    paddub a1, s5, zero
    paddub t2, s3, zero
    paddub a2, zero, zero
    addiu t0, v0, 1232
    paddub t1, s1, zero
    jal huft_build
    paddub t3, s0, zero
    beq v0, zero, L_34a30c
    paddub s3, v0, zero
    addiu v0, zero, -3
    bne s3, v0, L_34a2d4
    addiu v0, zero, -5
    lui v0, 0x44
    addiu v0, v0, 31648
    beq zero, zero, L_34a2f8
    sw v0, 32(s0)
L_34a2d4:
    bne s3, v0, L_34a2f8
    nop
    lw a0, 0(s1)
    jal inflate_trees_free
    paddub a1, s0, zero
    lui v0, 0x44
    addiu v0, v0, 31696
    sw v0, 32(s0)
    addiu s3, zero, -3
L_34a2f8:
    lw a0, 0(s2)
    jal inflate_trees_free
    paddub a1, s0, zero
    beq zero, zero, L_34a310
    paddub v0, s3, zero
L_34a30c:
    paddub v0, zero, zero
L_34a310:
    lq ra, 112(sp)
L_34a314:
    lq s6, 96(sp)
    lq s5, 80(sp)
    lq s4, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 128
}
#pragma pop
#else
int inflate_trees_dynamic(uInt nl, uInt nd, uIntf *c, uIntf *bl, uIntf *bd,
                          inflate_huft **tl, inflate_huft **td, z_stream *z)
{
    int r;

    /* build literal/length tree */
    if ((r = huft_build(c, nl, 257, cplens, cplext, tl, bl, z)) != Z_OK) {
        if (r == Z_DATA_ERROR) {
            z->msg = (char *)"oversubscribed literal/length tree";
        } else if (r == Z_BUF_ERROR) {
            inflate_trees_free(*tl, z);
            z->msg = (char *)"incomplete literal/length tree";
            r = Z_DATA_ERROR;
        }
        return r;
    }

    /* build distance tree */
    if ((r = huft_build(c + nl, nd, 0, cpdist, cpdext, td, bd, z)) != Z_OK) {
        if (r == Z_DATA_ERROR) {
            z->msg = (char *)"oversubscribed literal/length tree";
        } else if (r == Z_BUF_ERROR) {
            inflate_trees_free(*td, z);
            z->msg = (char *)"incomplete literal/length tree";
            r = Z_DATA_ERROR;
        }
        inflate_trees_free(*tl, z);
        return r;
    }

    return Z_OK;
}
#endif

/* 0x0034a340 (36 B) the fixed tables' allocator: n hufts off the end of
   fixed_mem (q counts the ones left) */
static void *falloc(void *q, u32 n, u32 s)
{
    *(intf *)q -= n + s - s;                    /* s - s to avoid warning */
    return (void *)(fixed_mem + *(intf *)q);
}

/* 0x0034a370 (508 B) the fixed block's tables (built at the first call) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_trees_fixed(uIntf *bl, uIntf *bd, inflate_huft **tl, inflate_huft **td)
{
    .set noreorder
    addiu sp, sp, -1328
    sq ra, 80(sp)
    sq s4, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw v0, -31000(gp)
    paddub s4, a0, zero
    paddub s3, a1, zero
    paddub s2, a2, zero
    bne v0, zero, L_34a528
    paddub s1, a3, zero
    addiu v0, zero, 530
    sw v0, 1324(sp)
    lui v0, 0x35
    addiu v0, v0, -23744
    sw v0, 1288(sp)
    addiu s0, sp, 96
    sw zero, 1292(sp)
    addiu v0, sp, 1324
    sw v0, 1296(sp)
    paddub a0, zero, zero
    paddub a1, s0, zero
    addiu v1, zero, 8
L_34a3d4:
    addiu a0, a0, 1
    sw v1, 0(a1)
    slti v0, a0, 144
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
    bne v0, zero, L_34a3d4
    nop
    slti at, a0, 256
    beq at, zero, L_34a42c
    slti at, a0, 280
    sll v0, a0, 0x2
    addu v0, v0, sp
    addiu a1, v0, 96
    addiu v1, zero, 9
L_34a40c:
    addiu a0, a0, 1
    sw v1, 0(a1)
    slti v0, a0, 256
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
    bne v0, zero, L_34a40c
    nop
    slti at, a0, 280
L_34a42c:
    beq at, zero, L_34a464
    slti at, a0, 288
    sll v0, a0, 0x2
    addu v0, v0, sp
    addiu a1, v0, 96
    addiu v1, zero, 7
L_34a444:
    addiu a0, a0, 1
    sw v1, 0(a1)
    slti v0, a0, 280
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
    bne v0, zero, L_34a444
    nop
    slti at, a0, 288
L_34a464:
    beq at, zero, L_34a49c
    addiu v0, zero, 7
    sll v0, a0, 0x2
    addu v0, v0, sp
    addiu a1, v0, 96
    addiu v1, zero, 8
L_34a47c:
    addiu a0, a0, 1
    sw v1, 0(a1)
    slti v0, a0, 288
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
    bne v0, zero, L_34a47c
    nop
    addiu v0, zero, 7
L_34a49c:
    sw v0, -30996(gp)
    lui v0, 0x41
    addiu a3, v0, 848
    lui v0, 0x41
    addiu a0, sp, 96
    addiu a1, zero, 288
    addiu a2, zero, 257
    addiu t0, v0, 976
    addiu t1, gp, -30988
    addiu t2, gp, -30996
    jal huft_build
    addiu t3, sp, 1248
    paddub a0, zero, zero
    addiu v1, zero, 5
L_34a4d4:
    addiu a0, a0, 1
    sw v1, 0(s0)
    slti v0, a0, 30
    addiu s0, s0, 4
    .word 0x00000000  /* nop */
    bne v0, zero, L_34a4d4
    nop
    lui v0, 0x41
    addiu a3, v0, 1104
    lui v0, 0x41
    sw v1, -30992(gp)
    addiu a0, sp, 96
    addiu a1, zero, 30
    paddub a2, zero, zero
    addiu t0, v0, 1232
    addiu t1, gp, -30984
    addiu t2, gp, -30992
    jal huft_build
    addiu t3, sp, 1248
    addiu v0, zero, 1
    sw v0, -31000(gp)
L_34a528:
    lw v1, -30996(gp)
    paddub v0, zero, zero
    sw v1, 0(s4)
    lw v1, -30992(gp)
    sw v1, 0(s3)
    lw v1, -30988(gp)
    sw v1, 0(s2)
    lw v1, -30984(gp)
    sw v1, 0(s1)
    lq ra, 80(sp)
    lq s4, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 1328
}
#pragma pop
#else
int inflate_trees_fixed(uIntf *bl, uIntf *bd, inflate_huft **tl, inflate_huft **td)
{
    /* build fixed tables if not already (multiple overlapped executions ok) */
    if (!fixed_built) {
        int k;                                  /* temporary variable */
        unsigned c[288];                        /* length list for huft_build */
        z_stream z;                             /* for the falloc function */
        int f = FIXEDH;                         /* number of hufts left in fixed_mem */

        /* a fake z_stream for the memory routines */
        z.zalloc = falloc;
        z.zfree = Z_NULL;
        z.opaque = (void *)&f;

        /* literal table */
        for (k = 0; k < 144; k++)
            c[k] = 8;
        for (; k < 256; k++)
            c[k] = 9;
        for (; k < 280; k++)
            c[k] = 7;
        for (; k < 288; k++)
            c[k] = 8;
        fixed_bl = 7;
        huft_build(c, 288, 257, cplens, cplext, &fixed_tl, &fixed_bl, &z);

        /* distance table */
        for (k = 0; k < 30; k++)
            c[k] = 5;
        fixed_bd = 5;
        huft_build(c, 30, 0, cpdist, cpdext, &fixed_td, &fixed_bd, &z);

        fixed_built = 1;
    }
    *bl = fixed_bl;
    *bd = fixed_bd;
    *tl = fixed_tl;
    *td = fixed_td;
    return Z_OK;
}
#endif

/* 0x0034a570 (120 B) the tables built by huft_build freed (the chain
   through each table's link entry reversed, then walked) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int inflate_trees_free(inflate_huft *t, z_stream *z)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    paddub s1, a1, zero
    sq s0, 0(sp)
    beq a0, zero, L_34a5a8
    paddub a1, zero, zero
L_34a58c:
    lw v0, -4(a0)
    sw a1, -4(a0)
    paddub a1, a0, zero
    paddub a0, v0, zero
    .word 0x00000000  /* nop */
    bne v0, zero, L_34a58c
    nop
L_34a5a8:
    beq a1, zero, L_34a5d0
    nop
L_34a5b0:
    addiu a1, a1, -8
    lw a0, 48(s1)
    lw v0, 44(s1)
    jalr ra, v0
    lw s0, 4(a1)
    bne s0, zero, L_34a5b0
    paddub a1, s0, zero
    .word 0x00000000  /* nop */
L_34a5d0:
    lq ra, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    paddub v0, zero, zero
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int inflate_trees_free(inflate_huft *t, z_stream *z)
{
    inflate_huft *p, *q, *r;

    /* reverse the linked list */
    p = Z_NULL;
    q = t;
    while (q != Z_NULL) {
        r = (q - 1)->more.next;
        (q - 1)->more.next = p;
        p = q;
        q = r;
    }
    /* go through it, freeing from the malloced (t[-1]) address */
    while (p != Z_NULL) {
        q = (--p)->more.next;
        ZFREE(z, p);
        p = q;
    }
    return Z_OK;
}
#endif

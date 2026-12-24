/* trees.cpp - curated reconstruction of zlib's trees.c (0x34a7a0-
 * 0x34cf9f; the TU name is zlib's): the Huffman coding of deflate's
 * blocks - the static trees built at the first use, the dynamic trees
 * from the block's frequencies, the bit lengths' own tree, the choice of
 * a stored, static or dynamic block, and the bit output. infutil.cpp ends
 * before it; zutil.cpp follows.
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

#define MAX_BL_BITS             7       /* bit length codes must not exceed this */
#define END_BLOCK               256     /* end of block literal code */
#define REP_3_6                 16      /* repeat previous bit length 3-6 times */
#define REPZ_3_10               17      /* repeat a zero length 3-10 times */
#define REPZ_11_138             18      /* repeat a zero length 11-138 times */
#define Buf_size                16      /* bits in bi_buf */
#define SMALLEST                1       /* index within the heap of the least frequent node */

static const int extra_lbits[LENGTH_CODES]      /* 0x004105a0 extra bits per length code */
    = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const int extra_dbits[D_CODES]           /* 0x00410620 extra bits per distance code */
    = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static const int extra_blbits[BL_CODES]         /* 0x004106a0 extra bits per bit length code */
    = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,3,7};
static const uch bl_order[BL_CODES]             /* 0x004106f0 the bit length codes' order */
    = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};

static ct_data static_ltree[L_CODES + 2];       /* 0x004fcec0 the static literal tree */
static ct_data static_dtree[D_CODES];           /* 0x004fd340 the static distance codes */
static uch _dist_code[512];                     /* 0x004fd3c0 distance codes: the first 256
                                                   for distances 3 .. 258, the last 256 for
                                                   the top 8 bits of the 15 bit ones */
static uch _length_code[MAX_MATCH - MIN_MATCH + 1]; /* 0x004fd5c0 the length code of each
                                                   length 3 .. 258 */
static int base_length[LENGTH_CODES];           /* 0x004fd6c0 first normalized length per code */
static int base_dist[D_CODES];                  /* 0x004fd740 first normalized distance per code */

/* a static tree's description (0x14 B) */
struct static_tree_desc_s {
    ct_data    *static_tree;        /* +0x00 static tree or NULL */
    const intf *extra_bits;         /* +0x04 extra bits for each code or NULL */
    int         extra_base;         /* +0x08 base index for extra_bits */
    int         elems;              /* +0x0c max number of elements in the tree */
    int         max_length;         /* +0x10 max bit length for the codes */
};

static static_tree_desc static_l_desc =         /* 0x00410710 */
    {static_ltree, extra_lbits, LITERALS + 1, L_CODES, MAX_BITS};
static static_tree_desc static_d_desc =         /* 0x00410730 */
    {static_dtree, extra_dbits, 0, D_CODES, MAX_BITS};
static static_tree_desc static_bl_desc =        /* 0x00410750 */
    {(ct_data *)0, extra_blbits, 0, BL_CODES, MAX_BL_BITS};

static void tr_static_init(void);
static void init_block(deflate_state *s);
static void pqdownheap(deflate_state *s, ct_data *tree, int k);
static void gen_bitlen(deflate_state *s, tree_desc *desc);
static void gen_codes(ct_data *tree, int max_code, ushf *bl_count);
static void build_tree(deflate_state *s, tree_desc *desc);
static void scan_tree(deflate_state *s, ct_data *tree, int max_code);
static void send_tree(deflate_state *s, ct_data *tree, int max_code);
static int  build_bl_tree(deflate_state *s);
static void send_all_trees(deflate_state *s, int lcodes, int dcodes, int blcodes);
static void compress_block(deflate_state *s, ct_data *ltree, ct_data *dtree);
static void set_data_type(deflate_state *s);
static unsigned bi_reverse(unsigned code, int len);
static void bi_windup(deflate_state *s);
static void bi_flush(deflate_state *s);
static void copy_block(deflate_state *s, charf *buf, unsigned len, int header);

#define send_code(s, c, tree)   send_bits(s, tree[c].Code, tree[c].Len)
#define d_code(dist)            ((dist) < 256 ? _dist_code[dist] : _dist_code[256 + ((dist) >> 7)])
#define put_short(s, w) { \
    put_byte(s, (uch)((w) & 0xff)); \
    put_byte(s, (uch)((ush)(w) >> 8)); \
}
#define send_bits(s, value, length) { \
    int len = length; \
    if (s->bi_valid > (int)Buf_size - len) { \
        int val = value; \
        s->bi_buf |= (val << s->bi_valid); \
        put_short(s, s->bi_buf); \
        s->bi_buf = (ush)val >> (Buf_size - s->bi_valid); \
        s->bi_valid += len - Buf_size; \
    } else { \
        s->bi_buf |= (value) << s->bi_valid; \
        s->bi_valid += len; \
    } \
}

/* 0x0034a7a0 (792 B) the static trees and the length and distance code
   tables, once */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void tr_static_init(void)
{
    .set noreorder
    addiu sp, sp, -80
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw v1, -30980(gp)
    bne v1, zero, L_34aaa4
    nop
    lui v0, 0x50
    addiu t1, v0, -10560
    lui v0, 0x50
    addiu t2, v0, -10816
    lui v0, 0x41
    paddub a1, zero, zero
    paddub a2, zero, zero
    addiu t3, v0, 1440
    addiu v1, zero, 1
L_34a7e0:
    sw a1, 0(t1)
    lw v0, 0(t3)
    paddub a0, zero, zero
    paddub a3, t2, zero
    beq zero, zero, L_34a810
    sllv t0, v1, v0
L_34a7f8:
    sb a2, 0(a3)
    addiu a3, a3, 1
    addiu t2, t2, 1
    addiu a1, a1, 1
    addiu a0, a0, 1
    .word 0x00000000  /* nop */
L_34a810:
    slt v0, a0, t0
    bne v0, zero, L_34a7f8
    nop
    addiu a2, a2, 1
    slti v0, a2, 28
    addiu t1, t1, 4
    bne v0, zero, L_34a7e0
    addiu t3, t3, 4
    lui v1, 0x50
    lui v0, 0x50
    addiu t0, v1, -10432
    addiu v0, v0, -10817
    addu v0, v0, a1
    lui v1, 0x50
    addiu t1, v1, -11328
    sb a2, 0(v0)
    lui v1, 0x41
    paddub a1, zero, zero
    paddub v0, zero, zero
    addiu t2, v1, 1568
    addiu a0, zero, 1
L_34a864:
    sw a1, 0(t0)
    lw v1, 0(t2)
    paddub t3, zero, zero
    paddub a2, t1, zero
    beq zero, zero, L_34a890
    sllv a3, a0, v1
L_34a87c:
    sb v0, 0(a2)
    addiu a2, a2, 1
    addiu t1, t1, 1
    addiu a1, a1, 1
    addiu t3, t3, 1
L_34a890:
    slt v1, t3, a3
    bne v1, zero, L_34a87c
    nop
    addiu v0, v0, 1
    slti v1, v0, 16
    addiu t0, t0, 4
    bne v1, zero, L_34a864
    addiu t2, t2, 4
    slti at, v0, 30
    beq at, zero, L_34a940
    sra a1, a1, 0x7
    lui v1, 0x50
    sll a0, v0, 0x2
    addiu v1, v1, -10432
    addu t1, v1, a0
    lui v1, 0x50
    addiu v1, v1, -11328
    addu t2, v1, a1
    lui v1, 0x41
    addiu v1, v1, 1568
    sll t0, a1, 0x7
    addu t3, v1, a0
    addiu a0, zero, 1
L_34a8ec:
    sw t0, 0(t1)
    lw v1, 0(t3)
    paddub t4, zero, zero
    paddub a2, t2, zero
    addiu v1, v1, -7
    beq zero, zero, L_34a920
    sllv a3, a0, v1
L_34a908:
    sb v0, 256(a2)
    addiu a2, a2, 1
    addiu t0, t0, 128
    addiu t2, t2, 1
    addiu a1, a1, 1
    addiu t4, t4, 1
L_34a920:
    slt v1, t4, a3
    bne v1, zero, L_34a908
    nop
    addiu v0, v0, 1
    slti v1, v0, 30
    addiu t1, t1, 4
    bne v1, zero, L_34a8ec
    addiu t3, t3, 4
L_34a940:
    paddub v0, zero, zero
    addiu v1, sp, 48
L_34a948:
    addiu v0, v0, 1
    sh zero, 0(v1)
    slti at, v0, 16
    addiu v1, v1, 2
    .word 0x00000000  /* nop */
    bne at, zero, L_34a948
    nop
    lui v0, 0x50
    paddub v1, zero, zero
    addiu a2, v0, -12608
    addiu a1, zero, 8
    addiu v0, sp, 64
L_34a978:
    sh a1, 2(a2)
    lhu a0, 0(v0)
    addiu v1, v1, 1
    slti at, v1, 144
    addiu a2, a2, 4
    addiu a0, a0, 1
    bne at, zero, L_34a978
    sh a0, 0(v0)
    slti at, v1, 256
    beq at, zero, L_34a9dc
    slti at, v1, 280
    lui a0, 0x50
    sll a1, v1, 0x2
    addiu a0, a0, -12608
    addu a2, a0, a1
    addiu a1, zero, 9
L_34a9b8:
    sh a1, 2(a2)
    lhu a0, 66(sp)
    addiu v1, v1, 1
    slti at, v1, 256
    addiu a2, a2, 4
    addiu a0, a0, 1
    bne at, zero, L_34a9b8
    sh a0, 66(sp)
    slti at, v1, 280
L_34a9dc:
    beq at, zero, L_34aa1c
    slti at, v1, 288
    lui a0, 0x50
    sll a1, v1, 0x2
    addiu a0, a0, -12608
    addu a2, a0, a1
    addiu a1, zero, 7
L_34a9f8:
    sh a1, 2(a2)
    lhu a0, 62(sp)
    addiu v1, v1, 1
    slti at, v1, 280
    addiu a2, a2, 4
    addiu a0, a0, 1
    bne at, zero, L_34a9f8
    sh a0, 62(sp)
    slti at, v1, 288
L_34aa1c:
    beq at, zero, L_34aa58
    nop
    lui a0, 0x50
    sll a1, v1, 0x2
    addiu a0, a0, -12608
    addu a2, a0, a1
    addiu a1, zero, 8
L_34aa38:
    sh a1, 2(a2)
    lhu a0, 0(v0)
    addiu v1, v1, 1
    slti at, v1, 288
    addiu a2, a2, 4
    addiu a0, a0, 1
    bne at, zero, L_34aa38
    sh a0, 0(v0)
L_34aa58:
    lui v0, 0x50
    addiu a0, v0, -12608
    addiu a1, zero, 287
    jal gen_codes
    addiu a2, sp, 48
    lui v0, 0x50
    paddub s1, zero, zero
    addiu s0, v0, -11456
L_34aa78:
    addiu a1, zero, 5
    sh a1, 2(s0)
    jal bi_reverse
    paddub a0, s1, zero
    addiu s1, s1, 1
    sh v0, 0(s0)
    slti v1, s1, 30
    bne v1, zero, L_34aa78
    addiu s0, s0, 4
    addiu v1, zero, 1
    sw v1, -30980(gp)
L_34aaa4:
    lq ra, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 80
}
#pragma pop
#else
static void tr_static_init(void)
{
    static int static_init_done = 0;            /* 0x004615f0 */
    int n;                                      /* iterates over tree elements */
    int bits;                                   /* bit counter */
    int length;                                 /* length value */
    int code;                                   /* code value */
    int dist;                                   /* distance index */
    ush bl_count[MAX_BITS + 1];                 /* codes at each bit length */

    if (static_init_done)
        return;

    /* the mapping length (0 .. 255) -> length code (0 .. 28) */
    length = 0;
    for (code = 0; code < LENGTH_CODES - 1; code++) {
        base_length[code] = length;
        for (n = 0; n < (1 << extra_lbits[code]); n++)
            _length_code[length++] = (uch)code;
    }
    /* length 255 (match length 258) has two codes: 284 + 5 bits or 285;
       use the best */
    _length_code[length - 1] = (uch)code;

    /* the mapping dist (0 .. 32K) -> dist code (0 .. 29) */
    dist = 0;
    for (code = 0; code < 16; code++) {
        base_dist[code] = dist;
        for (n = 0; n < (1 << extra_dbits[code]); n++)
            _dist_code[dist++] = (uch)code;
    }
    dist >>= 7;                                 /* from now on, distances / 128 */
    for (; code < D_CODES; code++) {
        base_dist[code] = dist << 7;
        for (n = 0; n < (1 << (extra_dbits[code] - 7)); n++)
            _dist_code[256 + dist++] = (uch)code;
    }

    /* the static literal tree's codes */
    for (bits = 0; bits <= MAX_BITS; bits++)
        bl_count[bits] = 0;
    n = 0;
    while (n <= 143) static_ltree[n++].Len = 8, bl_count[8]++;
    while (n <= 255) static_ltree[n++].Len = 9, bl_count[9]++;
    while (n <= 279) static_ltree[n++].Len = 7, bl_count[7]++;
    while (n <= 287) static_ltree[n++].Len = 8, bl_count[8]++;
    /* codes 286 and 287 do not exist but complete a canonical tree */
    gen_codes((ct_data *)static_ltree, L_CODES + 1, bl_count);

    /* the static distance tree is trivial */
    for (n = 0; n < D_CODES; n++) {
        static_dtree[n].Len = 5;
        static_dtree[n].Code = bi_reverse((unsigned)n, 5);
    }
    static_init_done = 1;
}
#endif

/* 0x0034aac0 (124 B) a new stream's trees */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void _tr_init(deflate_state *s)
{
    .set noreorder
    addiu sp, sp, -32
    sq ra, 16(sp)
    sq s0, 0(sp)
    jal tr_static_init
    paddub s0, a0, zero
    sd zero, 5816(s0)
    addiu v0, s0, 148
    sw v0, 2840(s0)
    lui v0, 0x41
    addiu v0, v0, 1808
    sw v0, 2848(s0)
    addiu v0, s0, 2440
    sw v0, 2852(s0)
    lui v0, 0x41
    addiu v0, v0, 1840
    sw v0, 2860(s0)
    addiu v0, s0, 2684
    sw v0, 2864(s0)
    lui v0, 0x41
    addiu v0, v0, 1872
    sw v0, 2872(s0)
    sh zero, 5832(s0)
    sw zero, 5836(s0)
    addiu v0, zero, 8
    sw v0, 5828(s0)
    jal init_block
    paddub a0, s0, zero
    lq ra, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
void _tr_init(deflate_state *s)
{
    tr_static_init();

    s->compressed_len = 0L;

    s->l_desc.dyn_tree = s->dyn_ltree;
    s->l_desc.stat_desc = &static_l_desc;

    s->d_desc.dyn_tree = s->dyn_dtree;
    s->d_desc.stat_desc = &static_d_desc;

    s->bl_desc.dyn_tree = s->bl_tree;
    s->bl_desc.stat_desc = &static_bl_desc;

    s->bi_buf = 0;
    s->bi_valid = 0;
    s->last_eob_len = 8;                        /* enough lookahead for inflate */

    init_block(s);
}
#endif

/* 0x0034ab40 (136 B) a new block's frequencies */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void init_block(deflate_state *s)
{
    .set noreorder
    paddub a1, zero, zero
    paddub a2, a0, zero
L_34ab48:
    addiu a1, a1, 1
    sh zero, 148(a2)
    slti v1, a1, 286
    addiu a2, a2, 4
    .word 0x00000000  /* nop */
    bne v1, zero, L_34ab48
    nop
    paddub a2, zero, zero
    paddub a1, a0, zero
L_34ab6c:
    addiu a2, a2, 1
    sh zero, 2440(a1)
    slti v1, a2, 30
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
    bne v1, zero, L_34ab6c
    nop
    paddub a2, zero, zero
    paddub a1, a0, zero
L_34ab90:
    addiu a2, a2, 1
    sh zero, 2684(a1)
    slti v1, a2, 19
    addiu a1, a1, 4
    .word 0x00000000  /* nop */
    bne v1, zero, L_34ab90
    nop
    addiu v1, zero, 1
    sh v1, 1172(a0)
    sd zero, 5808(a0)
    sd zero, 5800(a0)
    sw zero, 5824(a0)
    jr ra
    sw zero, 5792(a0)
}
#pragma pop
#else
static void init_block(deflate_state *s)
{
    int n;

    for (n = 0; n < L_CODES; n++)
        s->dyn_ltree[n].Freq = 0;
    for (n = 0; n < D_CODES; n++)
        s->dyn_dtree[n].Freq = 0;
    for (n = 0; n < BL_CODES; n++)
        s->bl_tree[n].Freq = 0;

    s->dyn_ltree[END_BLOCK].Freq = 1;
    s->opt_len = s->static_len = 0L;
    s->last_lit = s->matches = 0;
}
#endif

/* the smallest item from the heap, and the heap rebuilt */
#define pqremove(s, tree, top) { \
    top = s->heap[SMALLEST]; \
    s->heap[SMALLEST] = s->heap[s->heap_len--]; \
    pqdownheap(s, tree, SMALLEST); \
}

/* the subtrees compared, the depth as a tie breaker */
#define smaller(tree, n, m, depth) \
    (tree[n].Freq < tree[m].Freq || \
     (tree[n].Freq == tree[m].Freq && depth[n] <= depth[m]))

/* 0x0034abd0 (264 B) the heap restored from node k down: a node moved
   down until smaller than its sons */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void pqdownheap(deflate_state *s, ct_data *tree, int k)
{
    .set noreorder
    sll v1, a2, 0x2
    addu v1, v1, a0
    lw v1, 2908(v1)
    sll a3, a2, 0x1
    sll t0, v1, 0x2
    addu t0, a1, t0
    beq zero, zero, L_34acb8
    addu t1, a0, v1
L_34abf0:
    beq at, zero, L_34ac5c
    sll t2, a3, 0x2
    sll t2, a3, 0x2
    addu t2, a0, t2
    lw t6, 2912(t2)
    lw t5, 2908(t2)
    sll t2, t6, 0x2
    addu t2, a1, t2
    lhu t4, 0(t2)
    sll t2, t5, 0x2
    addu t2, a1, t2
    lhu t3, 0(t2)
    sltu t2, t4, t3
    bnel t2, zero, L_34ac54
    addiu a3, a3, 1
    bne t4, t3, L_34ac58
    addu t2, a0, t6
    lbu t3, 5208(t2)
    addu t2, a0, t5
    lbu t2, 5208(t2)
    sltu at, t2, t3
    bne at, zero, L_34ac58
    nop
    .word 0x00000000  /* nop */
    addiu a3, a3, 1
L_34ac54:
    .word 0x00000000  /* nop */
L_34ac58:
    sll t2, a3, 0x2
L_34ac5c:
    addu t2, a0, t2
    lw t5, 2908(t2)
    lhu t4, 0(t0)
    sll t2, t5, 0x2
    addu t2, a1, t2
    lhu t3, 0(t2)
    sltu t2, t4, t3
    bnel t2, zero, L_34accc
    sll a1, a2, 0x2
    bnel t4, t3, L_34aca4
    sll a2, a2, 0x2
    addu t2, a0, t5
    lbu t3, 5208(t1)
    lbu t2, 5208(t2)
    sltu at, t2, t3
    beq at, zero, L_34acc8
    nop
    sll a2, a2, 0x2
L_34aca4:
    addu a2, a0, a2
    sw t5, 2908(a2)
    paddub a2, a3, zero
    sll a3, a3, 0x1
    .word 0x00000000  /* nop */
L_34acb8:
    lw t2, 5200(a0)
    slt at, t2, a3
    beq at, zero, L_34abf0
    slt at, a3, t2
L_34acc8:
    sll a1, a2, 0x2
L_34accc:
    addu a0, a1, a0
    jr ra
    sw v1, 2908(a0)
}
#pragma pop
#else
static void pqdownheap(deflate_state *s, ct_data *tree, int k)
{
    int v = s->heap[k];
    int j = k << 1;                             /* left son of k */

    while (j <= s->heap_len) {
        /* the smallest of the two sons */
        if (j < s->heap_len && smaller(tree, s->heap[j + 1], s->heap[j], s->depth))
            j++;
        /* exit if v is smaller than both sons */
        if (smaller(tree, v, s->heap[j], s->depth))
            break;
        /* exchange v with the smallest son */
        s->heap[k] = s->heap[j];
        k = j;
        /* and continue down the tree */
        j <<= 1;
    }
    s->heap[k] = v;
}
#endif

/* 0x0034ace0 (720 B) the tree's optimal bit lengths (none over
   max_length: the overflowing ones adjusted), opt_len and static_len
   updated */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void gen_bitlen(deflate_state *s, tree_desc *desc)
{
    .set noreorder
    addiu sp, sp, -224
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
    lw a2, 8(a1)
    paddub s0, a0, zero
    lw s1, 0(a1)
    lw s2, 4(a1)
    paddub s3, zero, zero
    paddub a0, zero, zero
    lw v1, 0(a2)
    lw s6, 16(a2)
    paddub a1, s0, zero
    sw v1, 160(sp)
    lw v1, 4(a2)
    sw v1, 176(sp)
    lw v1, 8(a2)
    sw v1, 192(sp)
L_34ad44:
    addiu a0, a0, 1
    sh zero, 2876(a1)
    slti at, a0, 16
    addiu a1, a1, 2
    .word 0x00000000  /* nop */
    bne at, zero, L_34ad44
    nop
    lw v1, 5204(s0)
    sll v1, v1, 0x2
    addu v1, v1, s0
    lw v1, 2908(v1)
    sll v1, v1, 0x2
    addu v1, v1, s1
    sh zero, 2(v1)
    lw v1, 5204(s0)
    addiu s5, v1, 1
    slti at, s5, 573
    beq at, zero, L_34ae90
    sll v1, s5, 0x2
    addu s7, s0, v1
L_34ad94:
    lw v1, 2908(s7)
    sll a0, v1, 0x2
    addu a0, s1, a0
    lhu a0, 2(a0)
    sll a0, a0, 0x2
    addu a0, s1, a0
    lhu a0, 2(a0)
    addiu a0, a0, 1
    slt at, s6, a0
    beq at, zero, L_34adc8
    sll fp, v1, 0x2
    paddub a0, s6, zero
    addiu s3, s3, 1
L_34adc8:
    addu a3, s1, fp
    slt at, s2, v1
    bne at, zero, L_34ae80
    sh a0, 2(a3)
    sll v0, a0, 0x1
    addu a2, s0, v0
    lhu a1, 2876(a2)
    lw v0, 192(sp)
    paddub s4, zero, zero
    addiu a1, a1, 1
    slt v0, v1, v0
    bne v0, zero, L_34ae18
    sh a1, 2876(a2)
    lw v0, 192(sp)
    subu v0, v1, v0
    sll v1, v0, 0x2
    lw v0, 176(sp)
    addu v0, v0, v1
    lw s4, 0(v0)
    .word 0x00000000  /* nop */
L_34ae18:
    lhu v0, 0(a3)
    sh v0, 208(sp)
    addu v0, a0, s4
    lhu a0, 208(sp)
    dsll32 a1, v0, 0x0
    .word 0x0c0ecaca
    dsra32 a1, a1, 0x0
    ld v1, 5800(s0)
    daddu v1, v1, v0
    sd v1, 5800(s0)
    lw v1, 160(sp)
    beql v1, zero, L_34ae84
    addiu s5, s5, 1
    paddub v0, v1, zero
    addu v0, v0, fp
    lhu v1, 2(v0)
    lhu v0, 208(sp)
    paddub a0, v0, zero
    addu v0, s4, v1
    dsll32 a1, v0, 0x0
    .word 0x0c0ecaca
    dsra32 a1, a1, 0x0
    ld v1, 5808(s0)
    daddu v1, v1, v0
    sd v1, 5808(s0)
    .word 0x00000000  /* nop */
L_34ae80:
    addiu s5, s5, 1
L_34ae84:
    slti v1, s5, 573
    bne v1, zero, L_34ad94
    addiu s7, s7, 4
L_34ae90:
    beq s3, zero, L_34af80
    sll v1, s6, 0x1
    addu fp, s0, v1
L_34ae9c:
    addiu a1, s6, -1
    sll v1, a1, 0x1
    beq zero, zero, L_34aeb0
    addu a0, s0, v1
L_34aeac:
    addiu a1, a1, -1
L_34aeb0:
    lhu v1, 2876(a0)
    beql v1, zero, L_34aeac
    addiu a0, a0, -2
    sll v1, a1, 0x1
    addu a0, s0, v1
    lhu v1, 2876(a0)
    addiu s3, s3, -2
    addiu v1, v1, -1
    sh v1, 2876(a0)
    lhu v1, 2878(a0)
    addiu v1, v1, 2
    sh v1, 2878(a0)
    lhu v1, 2876(fp)
    addiu v1, v1, -1
    bgtz s3, L_34ae9c
    sh v1, 2876(fp)
    beq s6, zero, L_34af80
    nop
L_34aef8:
    lhu s7, 2876(fp)
    beql s7, zero, L_34af74
    addiu s6, s6, -1
    dsll32 s3, s6, 0x0
    dsra32 s3, s3, 0x0
    .word 0x00000000  /* nop */
    addiu s5, s5, -1
L_34af14:
    sll v1, s5, 0x2
    addu v1, s0, v1
    lw v1, 2908(v1)
    slt at, s2, v1
    bne at, zero, L_34af68
    nop
    sll v1, v1, 0x2
    addu a1, s1, v1
    lhu v1, 2(a1)
    beq s6, v1, L_34af60
    addiu s4, a1, 2
    lhu a1, 0(a1)
    andi v0, v1, 0xffff
    .word 0x0c0ecaca
    dsubu a0, s3, v0
    ld v1, 5800(s0)
    daddu v1, v1, v0
    sd v1, 5800(s0)
    sh s6, 0(s4)
L_34af60:
    addiu s7, s7, -1
    .word 0x00000000  /* nop */
L_34af68:
    bnel s7, zero, L_34af14
    addiu s5, s5, -1
    addiu s6, s6, -1
L_34af74:
    bne s6, zero, L_34aef8
    addiu fp, fp, -2
    .word 0x00000000  /* nop */
L_34af80:
    lq ra, 144(sp)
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
    addiu sp, sp, 224
}
#pragma pop
#else
static void gen_bitlen(deflate_state *s, tree_desc *desc)
{
    ct_data *tree = desc->dyn_tree;
    int max_code = desc->max_code;
    ct_data *stree = desc->stat_desc->static_tree;
    const intf *extra = desc->stat_desc->extra_bits;
    int base = desc->stat_desc->extra_base;
    int max_length = desc->stat_desc->max_length;
    int h;                                      /* heap index */
    int n, m;                                   /* iterate over the tree elements */
    int bits;                                   /* bit length */
    int j;
    int xbits;                                  /* extra bits */
    ush f;                                      /* frequency */
    int overflow = 0;                           /* elements with a bit length too large */

    for (bits = 0; bits <= MAX_BITS; bits++)
        s->bl_count[bits] = 0;

    /* the optimal bit lengths (they may exceed max_length) */
    tree[s->heap[s->heap_max]].Len = 0;         /* root of the heap */

    for (h = s->heap_max + 1; h < HEAP_SIZE; h++) {
        n = s->heap[h];
        bits = tree[tree[n].Dad].Len + 1;
        if (bits > max_length)
            bits = max_length, overflow++;
        tree[n].Len = (ush)bits;
        /* the length overwrites the no longer needed dad */

        if (n > max_code)
            continue;                           /* not a leaf node */

        s->bl_count[bits]++;
        xbits = 0;
        if (n >= base)
            xbits = extra[n - base];
        f = tree[n].Freq;
        s->opt_len += (ulg)f * (bits + xbits);
        if (stree)
            s->static_len += (ulg)f * (stree[n].Len + xbits);
    }
    if (overflow == 0)
        return;

    /* find the first bit length which could increase */
    do {
        bits = max_length - 1;
        while (s->bl_count[bits] == 0)
            bits--;
        s->bl_count[bits]--;                    /* move one leaf down the tree */
        s->bl_count[bits + 1] += 2;             /* move one overflow item as its brother */
        s->bl_count[max_length]--;
        /* the brother of the overflow item also moves one step up, but this
           does not affect bl_count[max_length] */
        overflow -= 2;
    } while (overflow > 0);

    /* recompute the bit lengths in increasing frequency order */
    for (j = max_length; j != 0; j--) {
        n = s->bl_count[j];
        while (n != 0) {
            m = s->heap[--h];
            if (m > max_code)
                continue;
            if (tree[m].Len != (unsigned)j) {
                s->opt_len += ((s64)j - (s64)tree[m].Len) * (s64)tree[m].Freq;
                tree[m].Len = (ush)j;
            }
            n--;
        }
    }
}
#endif

/* 0x0034afb0 (176 B) the codes of a tree from its bit lengths */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void gen_codes(ct_data *tree, int max_code, ushf *bl_count)
{
    .set noreorder
    addiu sp, sp, -96
    sq ra, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s0, a1, zero
    addiu a3, a2, 2
    paddub a1, zero, zero
    addiu a2, zero, 1
    addiu t0, sp, 66
L_34afd8:
    lhu v1, -2(a3)
    addiu a2, a2, 1
    slti at, a2, 16
    addu v1, a1, v1
    sll v1, v1, 0x1
    sh v1, 0(t0)
    andi a1, v1, 0xffff
    addiu a3, a3, 2
    bne at, zero, L_34afd8
    addiu t0, t0, 2
    slt at, s0, zero
    bne at, zero, L_34b048
    paddub s1, zero, zero
    paddub s2, a0, zero
L_34b010:
    lhu a1, 2(s2)
    beql a1, zero, L_34b03c
    addiu s1, s1, 1
    sll v0, a1, 0x1
    addu v1, v0, sp
    lhu a0, 64(v1)
    addiu v0, a0, 1
    jal bi_reverse
    sh v0, 64(v1)
    sh v0, 0(s2)
    addiu s1, s1, 1
L_34b03c:
    slt at, s0, s1
    beq at, zero, L_34b010
    addiu s2, s2, 4
L_34b048:
    lq ra, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 96
}
#pragma pop
#else
static void gen_codes(ct_data *tree, int max_code, ushf *bl_count)
{
    ush next_code[MAX_BITS + 1];                /* next code value for each bit length */
    ush code = 0;                               /* running code value */
    int bits;                                   /* bit index */
    int n;                                      /* code index */

    /* the starting code at each bit length */
    for (bits = 1; bits <= MAX_BITS; bits++)
        next_code[bits] = code = (code + bl_count[bits - 1]) << 1;

    for (n = 0; n <= max_code; n++) {
        int len = tree[n].Len;

        if (len == 0)
            continue;
        /* the bits reversed */
        tree[n].Code = bi_reverse(next_code[len]++, len);
    }
}
#endif

/* 0x0034b060 (652 B) a Huffman tree from its frequencies; its bit lengths
   and codes set, max_code too */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void build_tree(deflate_state *s, tree_desc *desc)
{
    .set noreorder
    addiu sp, sp, -64
    sq ra, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw a2, 8(a1)
    lw s1, 0(a1)
    paddub t9, a1, zero
    addiu v1, zero, 573
    paddub s0, a0, zero
    addiu s2, zero, -1
    lw t8, 12(a2)
    lw v0, 0(a2)
    paddub a1, zero, zero
    slt at, zero, t8
    sw zero, 5200(a0)
    beq at, zero, L_34b168
    sw v1, 5204(a0)
    paddub a2, s1, zero
L_34b0ac:
    lhu v1, 0(a2)
    beq v1, zero, L_34b0e0
    nop
    lw a0, 5200(s0)
    addu v1, s0, a1
    paddub s2, a1, zero
    addiu a0, a0, 1
    sw a0, 5200(s0)
    sll a0, a0, 0x2
    addu a0, s0, a0
    sw a1, 2908(a0)
    beq zero, zero, L_34b0e8
    sb zero, 5208(v1)
L_34b0e0:
    sh zero, 2(a2)
    .word 0x00000000  /* nop */
L_34b0e8:
    addiu a1, a1, 1
    slt v1, a1, t8
    bne v1, zero, L_34b0ac
    addiu a2, a2, 4
    beq zero, zero, L_34b16c
    lw v1, 5200(s0)
L_34b100:
    beq at, zero, L_34b110
    paddub a3, zero, zero
    addiu s2, s2, 1
    paddub a3, s2, zero
L_34b110:
    lw a2, 5200(s0)
    sll t0, a3, 0x2
    addiu a1, zero, 1
    addu a0, s1, t0
    addu v1, s0, a3
    addiu a2, a2, 1
    sw a2, 5200(s0)
    sll a2, a2, 0x2
    addu a2, s0, a2
    sw a3, 2908(a2)
    sh a1, 0(a0)
    sb zero, 5208(v1)
    ld v1, 5800(s0)
    daddiu v1, v1, -1
    beq v0, zero, L_34b168
    sd v1, 5800(s0)
    addu v1, v0, t0
    lhu a0, 2(v1)
    ld v1, 5808(s0)
    dsubu v1, v1, a0
    sd v1, 5808(s0)
    .word 0x00000000  /* nop */
L_34b168:
    lw v1, 5200(s0)
L_34b16c:
    slti v1, v1, 2
    bne v1, zero, L_34b100
    slti at, s2, 2
    sw s2, 4(t9)
    lw v0, 5200(s0)
    bgez v0, L_34b190
    sra t7, v0, 0x1
    addiu v0, v0, 1
    sra t7, v0, 0x1
L_34b190:
    blez t7, L_34b1bc
    sll v0, t8, 0x2
    paddub a0, s0, zero
L_34b19c:
    paddub a1, s1, zero
    jal pqdownheap
    paddub a2, t7, zero
    addiu t7, t7, -1
    bgtz t7, L_34b19c
    paddub a0, s0, zero
    .word 0x00000000  /* nop */
    sll v0, t8, 0x2
L_34b1bc:
    addu v0, s1, v0
L_34b1c0:
    lw a3, 5200(s0)
    lw t7, 2912(s0)
    paddub a0, s0, zero
    paddub a1, s1, zero
    addiu a2, zero, 1
    addiu v1, a3, -1
    sw v1, 5200(s0)
    sll v1, a3, 0x2
    addu v1, s0, v1
    lw v1, 2908(v1)
    jal pqdownheap
    sw v1, 2912(s0)
    lw a2, 5204(s0)
    lw a3, 2912(s0)
    sll v1, t7, 0x2
    addu v1, s1, v1
    addu a1, s0, t7
    addiu a2, a2, -1
    sw a2, 5204(s0)
    sll a2, a2, 0x2
    addu a2, s0, a2
    sw t7, 2908(a2)
    lw a2, 5204(s0)
    sll a0, a3, 0x2
    addu t0, s1, a0
    addu a0, s0, a3
    addiu a2, a2, -1
    sw a2, 5204(s0)
    sll a2, a2, 0x2
    addu a2, s0, a2
    sw a3, 2908(a2)
    lhu a3, 0(v1)
    lhu a2, 0(t0)
    addu a2, a3, a2
    sh a2, 0(v0)
    lbu a2, 5208(a1)
    lbu a1, 5208(a0)
    sltu a0, a2, a1
    movn a2, a1, a0
    addiu a1, a2, 1
    addu a0, s0, t8
    sb a1, 5208(a0)
    sh t8, 2(t0)
    sh t8, 2(v1)
    sw t8, 2912(s0)
    paddub a0, s0, zero
    paddub a1, s1, zero
    addiu a2, zero, 1
    addiu v0, v0, 4
    jal pqdownheap
    addiu t8, t8, 1
    lw v1, 5200(s0)
    slti at, v1, 2
    beq at, zero, L_34b1c0
    nop
    lw v0, 5204(s0)
    lw v1, 2912(s0)
    paddub a1, t9, zero
    paddub a0, s0, zero
    addiu v0, v0, -1
    sw v0, 5204(s0)
    sll v0, v0, 0x2
    addu v0, v0, s0
    jal gen_bitlen
    sw v1, 2908(v0)
    paddub a0, s1, zero
    paddub a1, s2, zero
    jal gen_codes
    addiu a2, s0, 2876
    lq ra, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 64
}
#pragma pop
#else
static void build_tree(deflate_state *s, tree_desc *desc)
{
    ct_data *tree = desc->dyn_tree;
    ct_data *stree = desc->stat_desc->static_tree;
    int elems = desc->stat_desc->elems;
    int n, m;                                   /* iterate over heap elements */
    int max_code = -1;                          /* largest code with non zero frequency */
    int node;                                   /* new node being created */

    /* the initial heap, least frequent element in heap[SMALLEST] */
    s->heap_len = 0, s->heap_max = HEAP_SIZE;

    for (n = 0; n < elems; n++) {
        if (tree[n].Freq != 0) {
            s->heap[++(s->heap_len)] = max_code = n;
            s->depth[n] = 0;
        } else {
            tree[n].Len = 0;
        }
    }

    /* force at least two codes of non zero frequency */
    while (s->heap_len < 2) {
        node = s->heap[++(s->heap_len)] = (max_code < 2 ? ++max_code : 0);
        tree[node].Freq = 1;
        s->depth[node] = 0;
        s->opt_len--;
        if (stree)
            s->static_len -= stree[node].Len;
        /* node is 0 or 1 so it does not have extra bits */
    }
    desc->max_code = max_code;

    /* the elements heap[heap_len/2+1 .. heap_len] are leaves; the others
       form a heap of increasing frequency */
    for (n = s->heap_len / 2; n >= 1; n--)
        pqdownheap(s, tree, n);

    /* the tree, combining the two least frequent nodes each time */
    node = elems;                               /* next internal node of the tree */
    do {
        pqremove(s, tree, n);                   /* n = node of least frequency */
        m = s->heap[SMALLEST];                  /* m = node of next least frequency */

        s->heap[--(s->heap_max)] = n;           /* keep the nodes sorted by frequency */
        s->heap[--(s->heap_max)] = m;

        /* a new node, father of n and m */
        tree[node].Freq = tree[n].Freq + tree[m].Freq;
        s->depth[node] = (uch)((s->depth[n] >= s->depth[m] ? s->depth[n] : s->depth[m]) + 1);
        tree[n].Dad = tree[m].Dad = (ush)node;
        /* and insert it into the heap */
        s->heap[SMALLEST] = node++;
        pqdownheap(s, tree, SMALLEST);
    } while (s->heap_len >= 2);

    s->heap[--(s->heap_max)] = s->heap[SMALLEST];

    /* the bit lengths and the codes */
    gen_bitlen(s, (tree_desc *)desc);
    gen_codes((ct_data *)tree, max_code, s->bl_count);
}
#endif

/* 0x0034b2f0 (280 B) the tree's bit lengths counted for the bit length
   tree (runs of repeats as such) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void scan_tree(deflate_state *s, ct_data *tree, int max_code)
{
    .set noreorder
    lhu v1, 2(a1)
    addiu t2, zero, -1
    paddub t4, zero, zero
    addiu t5, zero, 7
    bne v1, zero, L_34b310
    addiu t6, zero, 4
    addiu t5, zero, 138
    addiu t6, zero, 3
L_34b310:
    sll a3, a2, 0x2
    ori t0, zero, 0xffff
    addu a3, a3, a1
    slt at, a2, zero
    sh t0, 6(a3)
    bne at, zero, L_34b400
    paddub t1, zero, zero
L_34b32c:
    paddub t3, v1, zero
    addiu t4, t4, 1
    slt at, t4, t5
    beq at, zero, L_34b348
    lhu v1, 6(a1)
    beql t3, v1, L_34b3f4
    addiu t1, t1, 1
L_34b348:
    slt at, t4, t6
    beq at, zero, L_34b368
    sll a3, t3, 0x2
    addu t0, a0, a3
    lhu a3, 2684(t0)
    addu a3, a3, t4
    beq zero, zero, L_34b3c0
    sh a3, 2684(t0)
L_34b368:
    beq t3, zero, L_34b398
    slti at, t4, 11
    beq t3, t2, L_34b388
    sll a3, t3, 0x2
    addu t0, a0, a3
    lhu a3, 2684(t0)
    addiu a3, a3, 1
    sh a3, 2684(t0)
L_34b388:
    lhu a3, 2748(a0)
    addiu a3, a3, 1
    beq zero, zero, L_34b3c0
    sh a3, 2748(a0)
L_34b398:
    beq at, zero, L_34b3b0
    nop
    lhu a3, 2752(a0)
    addiu a3, a3, 1
    beq zero, zero, L_34b3c0
    sh a3, 2752(a0)
L_34b3b0:
    lhu a3, 2756(a0)
    addiu a3, a3, 1
    sh a3, 2756(a0)
    .word 0x00000000  /* nop */
L_34b3c0:
    paddub t4, zero, zero
    bne v1, zero, L_34b3d8
    paddub t2, t3, zero
    addiu t5, zero, 138
    beq zero, zero, L_34b3f0
    addiu t6, zero, 3
L_34b3d8:
    bne t3, v1, L_34b3ec
    addiu t5, zero, 7
    addiu t5, zero, 6
    beq zero, zero, L_34b3f0
    addiu t6, zero, 3
L_34b3ec:
    addiu t6, zero, 4
L_34b3f0:
    addiu t1, t1, 1
L_34b3f4:
    slt at, a2, t1
    beq at, zero, L_34b32c
    addiu a1, a1, 4
L_34b400:
    jr ra
    nop
}
#pragma pop
#else
static void scan_tree(deflate_state *s, ct_data *tree, int max_code)
{
    int n;                                      /* iterates over all tree elements */
    int prevlen = -1;                           /* last emitted length */
    int curlen;                                 /* length of current code */
    int nextlen = tree[0].Len;                  /* length of next code */
    int count = 0;                              /* repeat count of the current code */
    int max_count = 7;                          /* max repeat count */
    int min_count = 4;                          /* min repeat count */

    if (nextlen == 0)
        max_count = 138, min_count = 3;
    tree[max_code + 1].Len = (ush)0xffff;       /* guard */

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = tree[n + 1].Len;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            s->bl_tree[curlen].Freq += count;
        } else if (curlen != 0) {
            if (curlen != prevlen)
                s->bl_tree[curlen].Freq++;
            s->bl_tree[REP_3_6].Freq++;
        } else if (count <= 10) {
            s->bl_tree[REPZ_3_10].Freq++;
        } else {
            s->bl_tree[REPZ_11_138].Freq++;
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138, min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6, min_count = 3;
        } else {
            max_count = 7, min_count = 4;
        }
    }
}
#endif

/* 0x0034b410 (1672 B) the tree's bit lengths sent with the bit length
   tree's codes */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void send_tree(deflate_state *s, ct_data *tree, int max_code)
{
    .set noreorder
    lhu t4, 2(a1)
    addiu v1, zero, -1
    paddub t2, zero, zero
    addiu a3, zero, 7
    bne t4, zero, L_34b430
    addiu t3, zero, 4
    addiu a3, zero, 138
    addiu t3, zero, 3
L_34b430:
    slt at, a2, zero
    bne at, zero, L_34ba90
    paddub t0, zero, zero
L_34b43c:
    paddub t1, t4, zero
    addiu t2, t2, 1
    slt at, t2, a3
    beq at, zero, L_34b458
    lhu t4, 6(a1)
    beql t1, t4, L_34ba84
    addiu t0, t0, 1
L_34b458:
    slt at, t2, t3
    beq at, zero, L_34b53c
    nop
    sll v1, t1, 0x2
    addu t3, a0, v1
    .word 0x00000000  /* nop */
    addiu a3, zero, 16
L_34b474:
    lhu t7, 2686(t3)
    lw t5, 5836(a0)
    subu v1, a3, t7
    slt at, v1, t5
    beq at, zero, L_34b500
    addiu t5, t7, -16
    lhu v1, 2684(t3)
    lhu t7, 5836(a0)
    lhu t6, 5832(a0)
    sllv t7, v1, t7
    or t6, t6, t7
    sh t6, 5832(a0)
    lw t7, 16(a0)
    lbu t8, 5832(a0)
    addiu t6, t7, 1
    sw t6, 16(a0)
    lw t6, 8(a0)
    addu t6, t6, t7
    sb t8, 0(t6)
    lhu t6, 5832(a0)
    lw t7, 16(a0)
    sra t8, t6, 0x8
    addiu t6, t7, 1
    sw t6, 16(a0)
    lw t6, 8(a0)
    addu t6, t6, t7
    sb t8, 0(t6)
    lw t6, 5836(a0)
    subu t6, a3, t6
    srav v1, v1, t6
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    beq zero, zero, L_34b528
    sw v1, 5836(a0)
L_34b500:
    lhu t6, 2684(t3)
    lhu t5, 5836(a0)
    lhu v1, 5832(a0)
    sllv t5, t6, t5
    or v1, v1, t5
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t7
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34b528:
    addiu t2, t2, -1
    bne t2, zero, L_34b474
    nop
    beq zero, zero, L_34ba54
    paddub t2, zero, zero
L_34b53c:
    beq t1, zero, L_34b778
    slti at, t2, 11
    beq t1, v1, L_34b610
    sll v1, t1, 0x2
    addu t6, a0, v1
    lhu t5, 2686(t6)
    lw t3, 5836(a0)
    addiu a3, zero, 16
    subu v1, a3, t5
    slt at, v1, t3
    beq at, zero, L_34b5e4
    nop
    lhu v1, 2684(t6)
    addiu t3, t5, -16
    lhu t5, 5832(a0)
    lhu t6, 5836(a0)
    sllv t6, v1, t6
    or t5, t5, t6
    sh t5, 5832(a0)
    lw t6, 16(a0)
    lbu t7, 5832(a0)
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lhu t5, 5832(a0)
    lw t6, 16(a0)
    sra t7, t5, 0x8
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lw t5, 5836(a0)
    subu a3, a3, t5
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t3
    beq zero, zero, L_34b608
    sw v1, 5836(a0)
L_34b5e4:
    lhu t3, 2684(t6)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t3, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    sw v1, 5836(a0)
L_34b608:
    addiu t2, t2, -1
    .word 0x00000000  /* nop */
L_34b610:
    lhu t5, 2750(a0)
    lw t3, 5836(a0)
    addiu a3, zero, 16
    subu v1, a3, t5
    slt at, v1, t3
    beq at, zero, L_34b6a0
    addiu t3, t5, -16
    lhu v1, 2748(a0)
    lhu t6, 5836(a0)
    lhu t5, 5832(a0)
    sllv t6, v1, t6
    or t5, t5, t6
    sh t5, 5832(a0)
    lw t6, 16(a0)
    lbu t7, 5832(a0)
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lhu t5, 5832(a0)
    lw t6, 16(a0)
    sra t7, t5, 0x8
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lw t5, 5836(a0)
    subu a3, a3, t5
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t3
    beq zero, zero, L_34b6c8
    sw v1, 5836(a0)
L_34b6a0:
    lhu t3, 2748(a0)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t3, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34b6c8:
    lw v1, 5836(a0)
    slti at, v1, 15
    bne at, zero, L_34b750
    addiu t5, t2, -3
    lhu t3, 5836(a0)
    lhu t2, 5832(a0)
    andi v1, t5, 0xffff
    addiu a3, zero, 16
    sllv t3, t5, t3
    or t2, t2, t3
    sh t2, 5832(a0)
    lw t3, 16(a0)
    lbu t5, 5832(a0)
    addiu t2, t3, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t3
    sb t5, 0(t2)
    lhu t2, 5832(a0)
    lw t3, 16(a0)
    sra t5, t2, 0x8
    addiu t2, t3, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t3
    sb t5, 0(t2)
    lw t2, 5836(a0)
    subu a3, a3, t2
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, -14
    beq zero, zero, L_34ba50
    sw v1, 5836(a0)
L_34b750:
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    addiu t2, t2, -3
    sllv a3, t2, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, 2
    beq zero, zero, L_34ba50
    sw v1, 5836(a0)
L_34b778:
    beq at, zero, L_34b8e8
    nop
    lhu t5, 2754(a0)
    lw t3, 5836(a0)
    addiu a3, zero, 16
    subu v1, a3, t5
    slt at, v1, t3
    beq at, zero, L_34b810
    addiu t3, t5, -16
    lhu v1, 2752(a0)
    lhu t6, 5836(a0)
    lhu t5, 5832(a0)
    sllv t6, v1, t6
    or t5, t5, t6
    sh t5, 5832(a0)
    lw t6, 16(a0)
    lbu t7, 5832(a0)
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lhu t5, 5832(a0)
    lw t6, 16(a0)
    sra t7, t5, 0x8
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lw t5, 5836(a0)
    subu a3, a3, t5
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t3
    beq zero, zero, L_34b838
    sw v1, 5836(a0)
L_34b810:
    lhu t3, 2752(a0)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t3, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34b838:
    lw v1, 5836(a0)
    slti at, v1, 14
    bne at, zero, L_34b8c0
    addiu t5, t2, -3
    lhu t3, 5836(a0)
    lhu t2, 5832(a0)
    andi v1, t5, 0xffff
    addiu a3, zero, 16
    sllv t3, t5, t3
    or t2, t2, t3
    sh t2, 5832(a0)
    lw t3, 16(a0)
    lbu t5, 5832(a0)
    addiu t2, t3, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t3
    sb t5, 0(t2)
    lhu t2, 5832(a0)
    lw t3, 16(a0)
    sra t5, t2, 0x8
    addiu t2, t3, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t3
    sb t5, 0(t2)
    lw t2, 5836(a0)
    subu a3, a3, t2
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, -13
    beq zero, zero, L_34ba50
    sw v1, 5836(a0)
L_34b8c0:
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    addiu t2, t2, -3
    sllv a3, t2, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, 3
    beq zero, zero, L_34ba50
    sw v1, 5836(a0)
L_34b8e8:
    lhu t5, 2758(a0)
    lw t3, 5836(a0)
    addiu a3, zero, 16
    subu v1, a3, t5
    slt at, v1, t3
    beq at, zero, L_34b978
    addiu t3, t5, -16
    lhu v1, 2756(a0)
    lhu t6, 5836(a0)
    lhu t5, 5832(a0)
    sllv t6, v1, t6
    or t5, t5, t6
    sh t5, 5832(a0)
    lw t6, 16(a0)
    lbu t7, 5832(a0)
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lhu t5, 5832(a0)
    lw t6, 16(a0)
    sra t7, t5, 0x8
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lw t5, 5836(a0)
    subu a3, a3, t5
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t3
    beq zero, zero, L_34b9a0
    sw v1, 5836(a0)
L_34b978:
    lhu t3, 2756(a0)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t3, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34b9a0:
    lw v1, 5836(a0)
    slti at, v1, 10
    bne at, zero, L_34ba28
    addiu t5, t2, -11
    lhu t3, 5836(a0)
    lhu t2, 5832(a0)
    andi v1, t5, 0xffff
    addiu a3, zero, 16
    sllv t3, t5, t3
    or t2, t2, t3
    sh t2, 5832(a0)
    lw t3, 16(a0)
    lbu t5, 5832(a0)
    addiu t2, t3, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t3
    sb t5, 0(t2)
    lhu t2, 5832(a0)
    lw t3, 16(a0)
    sra t5, t2, 0x8
    addiu t2, t3, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t3
    sb t5, 0(t2)
    lw t2, 5836(a0)
    subu a3, a3, t2
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, -9
    beq zero, zero, L_34ba50
    sw v1, 5836(a0)
L_34ba28:
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    addiu t2, t2, -11
    sllv a3, t2, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, 7
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34ba50:
    paddub t2, zero, zero
L_34ba54:
    bne t4, zero, L_34ba68
    paddub v1, t1, zero
    addiu a3, zero, 138
    beq zero, zero, L_34ba80
    addiu t3, zero, 3
L_34ba68:
    bne t1, t4, L_34ba7c
    addiu a3, zero, 7
    addiu a3, zero, 6
    beq zero, zero, L_34ba80
    addiu t3, zero, 3
L_34ba7c:
    addiu t3, zero, 4
L_34ba80:
    addiu t0, t0, 1
L_34ba84:
    slt at, a2, t0
    beq at, zero, L_34b43c
    addiu a1, a1, 4
L_34ba90:
    jr ra
    nop
}
#pragma pop
#else
static void send_tree(deflate_state *s, ct_data *tree, int max_code)
{
    int n;                                      /* iterates over all tree elements */
    int prevlen = -1;                           /* last emitted length */
    int curlen;                                 /* length of current code */
    int nextlen = tree[0].Len;                  /* length of next code */
    int count = 0;                              /* repeat count of the current code */
    int max_count = 7;                          /* max repeat count */
    int min_count = 4;                          /* min repeat count */

    /* tree[max_code+1].Len = -1;  guard already set */
    if (nextlen == 0)
        max_count = 138, min_count = 3;

    for (n = 0; n <= max_code; n++) {
        curlen = nextlen;
        nextlen = tree[n + 1].Len;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            do {
                send_code(s, curlen, s->bl_tree);
            } while (--count != 0);
        } else if (curlen != 0) {
            if (curlen != prevlen) {
                send_code(s, curlen, s->bl_tree);
                count--;
            }
            send_code(s, REP_3_6, s->bl_tree);
            send_bits(s, count - 3, 2);
        } else if (count <= 10) {
            send_code(s, REPZ_3_10, s->bl_tree);
            send_bits(s, count - 3, 3);
        } else {
            send_code(s, REPZ_11_138, s->bl_tree);
            send_bits(s, count - 11, 7);
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138, min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6, min_count = 3;
        } else {
            max_count = 7, min_count = 4;
        }
    }
}
#endif

/* 0x0034baa0 (156 B) the bit length tree for the literal and distance
   trees. The index in bl_order of the last code to send */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm int build_bl_tree(deflate_state *s)
{
    .set noreorder
    addiu sp, sp, -32
    sq ra, 16(sp)
    sq s0, 0(sp)
    paddub s0, a0, zero
    lw a2, 2844(s0)
    jal scan_tree
    addiu a1, s0, 148
    lw a2, 2856(s0)
    jal scan_tree
    addiu a1, s0, 2440
    jal build_tree
    addiu a1, s0, 2864
    lui v1, 0x41
    addiu v0, zero, 18
    addiu a0, v1, 1794
L_34badc:
    lbu v1, 0(a0)
    sll v1, v1, 0x2
    addu v1, s0, v1
    lhu v1, 2686(v1)
    bnel v1, zero, L_34bb0c
    addiu a0, v0, 1
    addiu v0, v0, -1
    slti at, v0, 3
    beq at, zero, L_34badc
    addiu a0, a0, -1
    .word 0x00000000  /* nop */
    addiu a0, v0, 1
L_34bb0c:
    sll v1, a0, 0x1
    addu v1, v1, a0
    addiu v1, v1, 14
    dsll32 a0, v1, 0x0
    ld v1, 5800(s0)
    dsra32 a0, a0, 0x0
    daddu v1, v1, a0
    sd v1, 5800(s0)
    lq ra, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
static int build_bl_tree(deflate_state *s)
{
    int max_blindex;                            /* the last bit length code of non zero freq */

    /* the frequencies of the bit lengths */
    scan_tree(s, (ct_data *)s->dyn_ltree, s->l_desc.max_code);
    scan_tree(s, (ct_data *)s->dyn_dtree, s->d_desc.max_code);

    /* the bit length tree */
    build_tree(s, (tree_desc *)&s->bl_desc);
    /* opt_len now includes the length of the tree representations, except
       the lengths of the bit lengths codes and the 5+5+4 bits for the
       counts */

    /* the number of bit length codes to send: at least 4 */
    for (max_blindex = BL_CODES - 1; max_blindex >= 3; max_blindex--) {
        if (s->bl_tree[bl_order[max_blindex]].Len != 0)
            break;
    }
    /* opt_len updated with the bit length tree */
    s->opt_len += 3 * (max_blindex + 1) + 5 + 5 + 4;
    return max_blindex;
}
#endif

/* 0x0034bb40 (808 B) the header of a dynamic block: the counts, the bit
   length tree, then the literal and distance trees' lengths */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void send_all_trees(deflate_state *s, int lcodes, int dcodes, int blcodes)
{
    .set noreorder
    addiu sp, sp, -16
    sq ra, 0(sp)
    lw v1, 5836(a0)
    slti at, v1, 12
    bne at, zero, L_34bbd4
    paddub t9, a2, zero
    lhu t1, 5836(a0)
    lhu t0, 5832(a0)
    addiu t2, a1, -257
    andi v1, t2, 0xffff
    addiu a2, zero, 16
    sllv t1, t2, t1
    or t0, t0, t1
    sh t0, 5832(a0)
    lw t1, 16(a0)
    lbu t2, 5832(a0)
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lhu t0, 5832(a0)
    lw t1, 16(a0)
    sra t2, t0, 0x8
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lw t0, 5836(a0)
    subu a2, a2, t0
    srav v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, -11
    beq zero, zero, L_34bbf8
    sw v1, 5836(a0)
L_34bbd4:
    lhu a2, 5836(a0)
    lhu v1, 5832(a0)
    addiu t0, a1, -257
    sllv a2, t0, a2
    or v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, 5
    sw v1, 5836(a0)
L_34bbf8:
    lw v1, 5836(a0)
    slti at, v1, 12
    bne at, zero, L_34bc84
    nop
    lhu t1, 5836(a0)
    lhu t0, 5832(a0)
    addiu t2, t9, -1
    andi v1, t2, 0xffff
    addiu a2, zero, 16
    sllv t1, t2, t1
    or t0, t0, t1
    sh t0, 5832(a0)
    lw t1, 16(a0)
    lbu t2, 5832(a0)
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lhu t0, 5832(a0)
    lw t1, 16(a0)
    sra t2, t0, 0x8
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lw t0, 5836(a0)
    subu a2, a2, t0
    srav v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, -11
    beq zero, zero, L_34bca8
    sw v1, 5836(a0)
L_34bc84:
    lhu a2, 5836(a0)
    lhu v1, 5832(a0)
    addiu t0, t9, -1
    sllv a2, t0, a2
    or v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, 5
    sw v1, 5836(a0)
L_34bca8:
    lw v1, 5836(a0)
    slti at, v1, 13
    bne at, zero, L_34bd34
    nop
    lhu t1, 5836(a0)
    lhu t0, 5832(a0)
    addiu t2, a3, -4
    andi v1, t2, 0xffff
    addiu a2, zero, 16
    sllv t1, t2, t1
    or t0, t0, t1
    sh t0, 5832(a0)
    lw t1, 16(a0)
    lbu t2, 5832(a0)
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lhu t0, 5832(a0)
    lw t1, 16(a0)
    sra t2, t0, 0x8
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lw t0, 5836(a0)
    subu a2, a2, t0
    srav v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, -12
    beq zero, zero, L_34bd58
    sw v1, 5836(a0)
L_34bd34:
    lhu a2, 5836(a0)
    lhu v1, 5832(a0)
    addiu t0, a3, -4
    sllv a2, t0, a2
    or v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addiu v1, v1, 4
    sw v1, 5836(a0)
L_34bd58:
    slt at, zero, a3
    beq at, zero, L_34be40
    paddub v1, zero, zero
    lui a2, 0x41
    addiu a2, a2, 1776
    addiu t3, zero, 16
L_34bd70:
    lw t0, 5836(a0)
    slti at, t0, 14
    bne at, zero, L_34be00
    nop
    lbu t2, 0(a2)
    lhu t1, 5836(a0)
    lhu t0, 5832(a0)
    sll t2, t2, 0x2
    addu t2, a0, t2
    lhu t4, 2686(t2)
    sllv t1, t4, t1
    or t0, t0, t1
    sh t0, 5832(a0)
    lw t1, 16(a0)
    lbu t2, 5832(a0)
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lhu t0, 5832(a0)
    lw t1, 16(a0)
    sra t2, t0, 0x8
    addiu t0, t1, 1
    sw t0, 16(a0)
    lw t0, 8(a0)
    addu t0, t0, t1
    sb t2, 0(t0)
    lw t0, 5836(a0)
    subu t0, t3, t0
    srav t0, t4, t0
    sh t0, 5832(a0)
    lw t0, 5836(a0)
    addiu t0, t0, -13
    beq zero, zero, L_34be30
    sw t0, 5836(a0)
L_34be00:
    lbu t2, 0(a2)
    lhu t1, 5836(a0)
    lhu t0, 5832(a0)
    sll t2, t2, 0x2
    addu t2, a0, t2
    lhu t2, 2686(t2)
    sllv t1, t2, t1
    or t0, t0, t1
    sh t0, 5832(a0)
    lw t0, 5836(a0)
    addiu t0, t0, 3
    sw t0, 5836(a0)
L_34be30:
    addiu v1, v1, 1
    slt t0, v1, a3
    bne t0, zero, L_34bd70
    addiu a2, a2, 1
L_34be40:
    addiu v1, a0, 148
    addiu a2, a1, -1
    jal send_tree
    paddub a1, v1, zero
    addiu a2, t9, -1
    jal send_tree
    addiu a1, a0, 2440
    lq ra, 0(sp)
    jr ra
    addiu sp, sp, 16
}
#pragma pop
#else
static void send_all_trees(deflate_state *s, int lcodes, int dcodes, int blcodes)
{
    int rank;                                   /* index in bl_order */

    send_bits(s, lcodes - 257, 5);              /* not +255 as stated in appnote.txt */
    send_bits(s, dcodes - 1, 5);
    send_bits(s, blcodes - 4, 4);               /* not -3 as stated in appnote.txt */
    for (rank = 0; rank < blcodes; rank++)
        send_bits(s, s->bl_tree[bl_order[rank]].Len, 3);

    send_tree(s, (ct_data *)s->dyn_ltree, lcodes - 1); /* literal tree */
    send_tree(s, (ct_data *)s->dyn_dtree, dcodes - 1); /* distance tree */
}
#endif

/* 0x0034be70 (224 B) a stored block (with its length header) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void _tr_stored_block(deflate_state *s, charf *buf, ulg stored_len, int eof)
{
    .set noreorder
    lw v0, 5836(a0)
    slti at, v0, 14
    bne at, zero, L_34bef8
    nop
    lhu t1, 5836(a0)
    lhu t0, 5832(a0)
    andi v0, a3, 0xffff
    addiu v1, zero, 16
    sllv a3, a3, t1
    or a3, t0, a3
    sh a3, 5832(a0)
    lw t0, 16(a0)
    lbu t1, 5832(a0)
    addiu a3, t0, 1
    sw a3, 16(a0)
    lw a3, 8(a0)
    addu a3, a3, t0
    sb t1, 0(a3)
    lhu a3, 5832(a0)
    lw t0, 16(a0)
    sra t1, a3, 0x8
    addiu a3, t0, 1
    sw a3, 16(a0)
    lw a3, 8(a0)
    addu a3, a3, t0
    sb t1, 0(a3)
    lw a3, 5836(a0)
    subu v1, v1, a3
    srav v0, v0, v1
    sh v0, 5832(a0)
    lw v0, 5836(a0)
    addiu v0, v0, -13
    beq zero, zero, L_34bf18
    sw v0, 5836(a0)
L_34bef8:
    lhu v1, 5836(a0)
    lhu v0, 5832(a0)
    sllv v1, a3, v1
    or v0, v0, v1
    sh v0, 5832(a0)
    lw v0, 5836(a0)
    addiu v0, v0, 3
    sw v0, 5836(a0)
L_34bf18:
    ld t1, 5816(a0)
    daddiu v0, a2, 4
    dsll v1, v0, 0x3
    dsll32 a2, a2, 0x0
    addiu t0, zero, -8
    dsra32 a2, a2, 0x0
    daddiu v0, t1, 10
    and v0, v0, t0
    sd v0, 5816(a0)
    ld v0, 5816(a0)
    addiu a3, zero, 1
    daddu v0, v0, v1
    j copy_block
    sd v0, 5816(a0)
}
#pragma pop
#else
void _tr_stored_block(deflate_state *s, charf *buf, ulg stored_len, int eof)
{
    send_bits(s, (STORED_BLOCK << 1) + eof, 3); /* send block type */
    s->compressed_len = (s->compressed_len + 3 + 7) & (ulg)~7L;
    s->compressed_len += (stored_len + 4) << 3;

    copy_block(s, buf, (unsigned)stored_len, 1); /* with header */
}
#endif

/* 0x0034bf50 (828 B) an empty static block, so inflate has enough
   lookahead after a partial flush (two when the last EOB code was too
   short) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm void _tr_align(deflate_state *s)
{
    .set noreorder
    addiu sp, sp, -32
    sq ra, 16(sp)
    sq s0, 0(sp)
    lw v0, 5836(a0)
    slti at, v0, 14
    bne at, zero, L_34bfe4
    paddub s0, a0, zero
    lhu a0, 5836(s0)
    lhu v1, 5832(s0)
    addiu a2, zero, 2
    addiu v0, zero, 16
    sllv a0, a2, a0
    or v1, v1, a0
    sh v1, 5832(s0)
    lw a0, 16(s0)
    lbu a1, 5832(s0)
    addiu v1, a0, 1
    sw v1, 16(s0)
    lw v1, 8(s0)
    addu v1, v1, a0
    sb a1, 0(v1)
    lhu v1, 5832(s0)
    lw a0, 16(s0)
    sra a1, v1, 0x8
    addiu v1, a0, 1
    sw v1, 16(s0)
    lw v1, 8(s0)
    addu v1, v1, a0
    sb a1, 0(v1)
    lw v1, 5836(s0)
    subu v0, v0, v1
    srav v0, a2, v0
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addiu v0, v0, -13
    beq zero, zero, L_34c008
    sw v0, 5836(s0)
L_34bfe4:
    lhu v1, 5836(s0)
    lhu v0, 5832(s0)
    addiu a0, zero, 2
    sllv v1, a0, v1
    or v0, v0, v1
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addiu v0, v0, 3
    sw v0, 5836(s0)
L_34c008:
    lui at, 0x50
    lhu a1, -11582(at)
    lw v1, 5836(s0)
    addiu a3, zero, 16
    subu v0, a3, a1
    slt at, v0, v1
    beq at, zero, L_34c0a4
    lui at, 0x50
    lui at, 0x50
    lhu a2, -11584(at)
    lhu a0, 5836(s0)
    lhu v0, 5832(s0)
    addiu v1, a1, -16
    sllv a0, a2, a0
    or v0, v0, a0
    sh v0, 5832(s0)
    lw a0, 16(s0)
    lbu a1, 5832(s0)
    addiu v0, a0, 1
    sw v0, 16(s0)
    lw v0, 8(s0)
    addu v0, v0, a0
    sb a1, 0(v0)
    lhu v0, 5832(s0)
    lw a0, 16(s0)
    sra a1, v0, 0x8
    addiu v0, a0, 1
    sw v0, 16(s0)
    lw v0, 8(s0)
    addu v0, v0, a0
    sb a1, 0(v0)
    lw v0, 5836(s0)
    subu v0, a3, v0
    srav v0, a2, v0
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addu v0, v0, v1
    beq zero, zero, L_34c0c8
    sw v0, 5836(s0)
L_34c0a4:
    lhu a0, -11584(at)
    lhu v1, 5836(s0)
    lhu v0, 5832(s0)
    sllv v1, a0, v1
    or v0, v0, v1
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addu v0, v0, a1
    sw v0, 5836(s0)
L_34c0c8:
    ld v0, 5816(s0)
    paddub a0, s0, zero
    daddiu v0, v0, 10
    jal bi_flush
    sd v0, 5816(s0)
    lw v1, 5828(s0)
    lw a0, 5836(s0)
    addiu v1, v1, 11
    subu v1, v1, a0
    slti at, v1, 9
    beq at, zero, L_34c278
    addiu v1, zero, 7
    slti at, a0, 14
    bne at, zero, L_34c17c
    nop
    lhu a0, 5836(s0)
    lhu v1, 5832(s0)
    addiu a2, zero, 2
    addiu v0, zero, 16
    sllv a0, a2, a0
    or v1, v1, a0
    sh v1, 5832(s0)
    lw a0, 16(s0)
    lbu a1, 5832(s0)
    addiu v1, a0, 1
    sw v1, 16(s0)
    lw v1, 8(s0)
    addu v1, v1, a0
    sb a1, 0(v1)
    lhu v1, 5832(s0)
    lw a0, 16(s0)
    sra a1, v1, 0x8
    addiu v1, a0, 1
    sw v1, 16(s0)
    lw v1, 8(s0)
    addu v1, v1, a0
    sb a1, 0(v1)
    lw v1, 5836(s0)
    subu v0, v0, v1
    srav v0, a2, v0
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addiu v0, v0, -13
    beq zero, zero, L_34c1a0
    sw v0, 5836(s0)
L_34c17c:
    lhu v1, 5836(s0)
    lhu v0, 5832(s0)
    addiu a0, zero, 2
    sllv v1, a0, v1
    or v0, v0, v1
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addiu v0, v0, 3
    sw v0, 5836(s0)
L_34c1a0:
    lui at, 0x50
    lhu a1, -11582(at)
    lw v1, 5836(s0)
    addiu a3, zero, 16
    subu v0, a3, a1
    slt at, v0, v1
    beq at, zero, L_34c23c
    lui at, 0x50
    lui at, 0x50
    lhu a2, -11584(at)
    lhu a0, 5836(s0)
    lhu v0, 5832(s0)
    addiu v1, a1, -16
    sllv a0, a2, a0
    or v0, v0, a0
    sh v0, 5832(s0)
    lw a0, 16(s0)
    lbu a1, 5832(s0)
    addiu v0, a0, 1
    sw v0, 16(s0)
    lw v0, 8(s0)
    addu v0, v0, a0
    sb a1, 0(v0)
    lhu v0, 5832(s0)
    lw a0, 16(s0)
    sra a1, v0, 0x8
    addiu v0, a0, 1
    sw v0, 16(s0)
    lw v0, 8(s0)
    addu v0, v0, a0
    sb a1, 0(v0)
    lw v0, 5836(s0)
    subu v0, a3, v0
    srav v0, a2, v0
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addu v0, v0, v1
    beq zero, zero, L_34c260
    sw v0, 5836(s0)
L_34c23c:
    lhu a0, -11584(at)
    lhu v1, 5836(s0)
    lhu v0, 5832(s0)
    sllv v1, a0, v1
    or v0, v0, v1
    sh v0, 5832(s0)
    lw v0, 5836(s0)
    addu v0, v0, a1
    sw v0, 5836(s0)
L_34c260:
    ld v0, 5816(s0)
    paddub a0, s0, zero
    daddiu v0, v0, 10
    jal bi_flush
    sd v0, 5816(s0)
    addiu v1, zero, 7
L_34c278:
    sw v1, 5828(s0)
    lq ra, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
void _tr_align(deflate_state *s)
{
    send_bits(s, STATIC_TREES << 1, 3);
    send_code(s, END_BLOCK, static_ltree);
    s->compressed_len += 10L;                   /* 3 for block type, 7 for EOB */
    bi_flush(s);
    /* of the 10 bits for the empty block, 10 - bi_valid are sent; the
       lookahead for the last real code was thus at least one plus the
       length of the EOB plus what we have just sent */
    if (1 + s->last_eob_len + 10 - s->bi_valid < 9) {
        send_bits(s, STATIC_TREES << 1, 3);
        send_code(s, END_BLOCK, static_ltree);
        s->compressed_len += 10L;
        bi_flush(s);
    }
    s->last_eob_len = 7;
}
#endif

/* 0x0034c290 (756 B) the block ended: stored, static or dynamic, the
   smallest (stored needs buf). The compressed length so far in bytes */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm ulg _tr_flush_block(deflate_state *s, charf *buf, ulg stored_len, int eof)
{
    .set noreorder
    addiu sp, sp, -80
    sq ra, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw v1, 132(a0)
    paddub s2, a1, zero
    paddub s1, a2, zero
    paddub s0, a3, zero
    paddub s3, a0, zero
    blez v1, L_34c328
    paddub v0, zero, zero
    lbu v1, 24(s3)
    addiu v0, zero, 2
    bne v1, v0, L_34c2e0
    addiu a1, s3, 2840
    jal set_data_type
    nop
    addiu a1, s3, 2840
L_34c2e0:
    jal build_tree
    paddub a0, s3, zero
    addiu a1, s3, 2852
    jal build_tree
    paddub a0, s3, zero
    jal build_bl_tree
    paddub a0, s3, zero
    ld a0, 5800(s3)
    ld v1, 5808(s3)
    daddiu a0, a0, 10
    daddiu v1, v1, 10
    dsrl a0, a0, 0x3
    dsrl a1, v1, 0x3
    sltu at, a0, a1
    bne at, zero, L_34c334
    daddiu v1, s1, 4
    beq zero, zero, L_34c330
    paddub a0, a1, zero
L_34c328:
    daddiu a1, s1, 5
    paddub a0, a1, zero
L_34c330:
    daddiu v1, s1, 4
L_34c334:
    sltu at, a0, v1
    bne at, zero, L_34c364
    nop
    beq s2, zero, L_34c364
    nop
    paddub a1, s2, zero
    paddub a2, s1, zero
    paddub a0, s3, zero
    jal _tr_stored_block
    paddub a3, s0, zero
    beq zero, zero, L_34c53c
    paddub a0, s3, zero
L_34c364:
    bne a1, a0, L_34c44c
    nop
    lw v0, 5836(s3)
    slti at, v0, 14
    bne at, zero, L_34c3f8
    nop
    lhu a1, 5836(s3)
    lhu a0, 5832(s3)
    addiu a2, s0, 2
    andi v0, a2, 0xffff
    addiu v1, zero, 16
    sllv a1, a2, a1
    or a0, a0, a1
    sh a0, 5832(s3)
    lw a1, 16(s3)
    lbu a2, 5832(s3)
    addiu a0, a1, 1
    sw a0, 16(s3)
    lw a0, 8(s3)
    addu a0, a0, a1
    sb a2, 0(a0)
    lhu a0, 5832(s3)
    lw a1, 16(s3)
    sra a2, a0, 0x8
    addiu a0, a1, 1
    sw a0, 16(s3)
    lw a0, 8(s3)
    addu a0, a0, a1
    sb a2, 0(a0)
    lw a0, 5836(s3)
    subu v1, v1, a0
    srav v0, v0, v1
    sh v0, 5832(s3)
    lw v0, 5836(s3)
    addiu v0, v0, -13
    beq zero, zero, L_34c41c
    sw v0, 5836(s3)
L_34c3f8:
    lhu v1, 5836(s3)
    lhu v0, 5832(s3)
    addiu a0, s0, 2
    sllv v1, a0, v1
    or v0, v0, v1
    sh v0, 5832(s3)
    lw v0, 5836(s3)
    addiu v0, v0, 3
    sw v0, 5836(s3)
L_34c41c:
    lui v0, 0x50
    addiu a1, v0, -12608
    lui v0, 0x50
    addiu a2, v0, -11456
    jal compress_block
    paddub a0, s3, zero
    ld v1, 5808(s3)
    ld v0, 5816(s3)
    daddiu v1, v1, 3
    daddu v0, v0, v1
    beq zero, zero, L_34c538
    sd v0, 5816(s3)
L_34c44c:
    lw v1, 5836(s3)
    slti at, v1, 14
    bne at, zero, L_34c4d8
    nop
    lhu a2, 5836(s3)
    lhu a1, 5832(s3)
    addiu a3, s0, 4
    andi v1, a3, 0xffff
    addiu a0, zero, 16
    sllv a2, a3, a2
    or a1, a1, a2
    sh a1, 5832(s3)
    lw a2, 16(s3)
    lbu a3, 5832(s3)
    addiu a1, a2, 1
    sw a1, 16(s3)
    lw a1, 8(s3)
    addu a1, a1, a2
    sb a3, 0(a1)
    lhu a1, 5832(s3)
    lw a2, 16(s3)
    sra a3, a1, 0x8
    addiu a1, a2, 1
    sw a1, 16(s3)
    lw a1, 8(s3)
    addu a1, a1, a2
    sb a3, 0(a1)
    lw a1, 5836(s3)
    subu a0, a0, a1
    srav v1, v1, a0
    sh v1, 5832(s3)
    lw v1, 5836(s3)
    addiu v1, v1, -13
    beq zero, zero, L_34c4fc
    sw v1, 5836(s3)
L_34c4d8:
    lhu a0, 5836(s3)
    lhu v1, 5832(s3)
    addiu a1, s0, 4
    sllv a0, a1, a0
    or v1, v1, a0
    sh v1, 5832(s3)
    lw v1, 5836(s3)
    addiu v1, v1, 3
    sw v1, 5836(s3)
L_34c4fc:
    addiu a3, v0, 1
    lw v1, 2844(s3)
    lw v0, 2856(s3)
    paddub a0, s3, zero
    addiu a1, v1, 1
    jal send_all_trees
    addiu a2, v0, 1
    addiu a1, s3, 148
    jal compress_block
    addiu a2, s3, 2440
    ld v1, 5800(s3)
    ld v0, 5816(s3)
    daddiu v1, v1, 3
    daddu v0, v0, v1
    sd v0, 5816(s3)
L_34c538:
    paddub a0, s3, zero
L_34c53c:
    jal init_block
    nop
    beq s0, zero, L_34c560
    nop
    jal bi_windup
    nop
    ld v0, 5816(s3)
    daddiu v0, v0, 7
    sd v0, 5816(s3)
L_34c560:
    ld v0, 5816(s3)
    lq ra, 64(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    lq s3, 48(sp)
    dsrl v0, v0, 0x3
    jr ra
    addiu sp, sp, 80
}
#pragma pop
#else
ulg _tr_flush_block(deflate_state *s, charf *buf, ulg stored_len, int eof)
{
    ulg opt_lenb, static_lenb;                  /* opt_len and static_len in bytes */
    int max_blindex = 0;                        /* the last bit length code of non zero freq */

    /* the Huffman trees unless a stored block is forced */
    if (s->level > 0) {
        /* ascii or binary */
        if (s->data_type == Z_UNKNOWN)
            set_data_type(s);

        /* the literal and distance trees */
        build_tree(s, (tree_desc *)&s->l_desc);
        build_tree(s, (tree_desc *)&s->d_desc);
        /* the bit length tree, and the index of the last code to send */
        max_blindex = build_bl_tree(s);

        /* the best lengths in bytes */
        opt_lenb = (s->opt_len + 3 + 7) >> 3;
        static_lenb = (s->static_len + 3 + 7) >> 3;
        if (static_lenb <= opt_lenb)
            opt_lenb = static_lenb;
    } else {
        opt_lenb = static_lenb = stored_len + 5; /* force a stored block */
    }

    if (stored_len + 4 <= opt_lenb && buf != (char *)0) {
        /* 4: two words for the lengths */
        _tr_stored_block(s, buf, stored_len, eof);
    } else if (static_lenb == opt_lenb) {
        send_bits(s, (STATIC_TREES << 1) + eof, 3);
        compress_block(s, (ct_data *)static_ltree, (ct_data *)static_dtree);
        s->compressed_len += 3 + s->static_len;
    } else {
        send_bits(s, (DYN_TREES << 1) + eof, 3);
        send_all_trees(s, s->l_desc.max_code + 1, s->d_desc.max_code + 1, max_blindex + 1);
        compress_block(s, (ct_data *)s->dyn_ltree, (ct_data *)s->dyn_dtree);
        s->compressed_len += 3 + s->opt_len;
    }
    init_block(s);

    if (eof) {
        bi_windup(s);
        s->compressed_len += 7;                 /* align on byte boundary */
    }
    return s->compressed_len >> 3;
}
#endif

/* 0x0034c590 (464 B) a match (dist, length - MIN_MATCH) or a literal
   (dist 0) counted; 1 when the block should end (the buffer full, or from
   level 3 on, every 4K literals, when it compresses poorly) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int _tr_tally(deflate_state *s, unsigned dist, unsigned lc)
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
    sq s0, 0(sp)
    lw v1, 5792(a0)
    lw v0, 5796(a0)
    paddub s6, a0, zero
    sll v1, v1, 0x1
    addu v0, v0, v1
    sh a1, 0(v0)
    lw v1, 5792(a0)
    addiu v0, v1, 1
    sw v0, 5792(a0)
    lw v0, 5784(a0)
    addu v0, v0, v1
    bne a1, zero, L_34c600
    sb a2, 0(v0)
    sll v0, a2, 0x2
    addu v1, v0, s6
    lhu v0, 148(v1)
    addiu v0, v0, 1
    beq zero, zero, L_34c680
    sh v0, 148(v1)
L_34c600:
    lw a0, 5824(s6)
    lui v0, 0x50
    addiu v0, v0, -10816
    addiu v1, a1, -1
    addu v0, v0, a2
    sltiu at, v1, 256
    addiu a0, a0, 1
    sw a0, 5824(s6)
    lbu v0, 0(v0)
    sll v0, v0, 0x2
    addu a0, v0, s6
    lhu v0, 1176(a0)
    addiu v0, v0, 1
    beq at, zero, L_34c650
    sh v0, 1176(a0)
    lui v0, 0x50
    addiu v0, v0, -11328
    addu v0, v0, v1
    beq zero, zero, L_34c668
    lbu v0, 0(v0)
L_34c650:
    lui v0, 0x50
    srl v1, v1, 0x7
    addiu v0, v0, -11072
    addu v0, v0, v1
    lbu v0, 0(v0)
    .word 0x00000000  /* nop */
L_34c668:
    andi v0, v0, 0xff
    sll v0, v0, 0x2
    addu v1, v0, s6
    lhu v0, 2440(v1)
    addiu v0, v0, 1
    sh v0, 2440(v1)
L_34c680:
    lw v0, 132(s6)
    slti at, v0, 3
    bne at, zero, L_34c724
    nop
    lw s5, 5792(s6)
    andi v0, s5, 0xfff
    bne v0, zero, L_34c724
    nop
    lwu a0, 108(s6)
    ld v1, 88(s6)
    dsll32 v0, s5, 0x0
    dsrl32 v0, v0, 0x0
    dsll s0, v0, 0x3
    lui v0, 0x41
    paddub s2, zero, zero
    addiu s3, v0, 1568
    paddub s4, s6, zero
    dsubu s1, a0, v1
L_34c6c8:
    lw v0, 0(s3)
    lhu a0, 2440(s4)
    .word 0x0c0ecaca
    daddiu a1, v0, 5
    daddu s0, s0, v0
    addiu s2, s2, 1
    slti v0, s2, 30
    addiu s3, s3, 4
    bne v0, zero, L_34c6c8
    addiu s4, s4, 4
    lw v1, 5824(s6)
    srl v0, s5, 0x1
    sltu at, v1, v0
    beq at, zero, L_34c724
    dsrl s0, s0, 0x3
    paddub a0, s1, zero
    .word 0x0c0ece32
    addiu a1, zero, 2
    sltu at, s0, v0
    beq at, zero, L_34c724
    addiu v0, zero, 1
    beq zero, zero, L_34c73c
    lq ra, 112(sp)
L_34c724:
    lw v1, 5788(s6)
    lw v0, 5792(s6)
    addiu v1, v1, -1
    xor v0, v0, v1
    sltiu v0, v0, 1
    lq ra, 112(sp)
L_34c73c:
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
int _tr_tally(deflate_state *s, unsigned dist, unsigned lc)
{
    s->d_buf[s->last_lit] = (ush)dist;
    s->l_buf[s->last_lit++] = (uch)lc;
    if (dist == 0) {
        /* lc is the unmatched char */
        s->dyn_ltree[lc].Freq++;
    } else {
        s->matches++;
        /* lc is the match length - MIN_MATCH */
        dist--;                                 /* the match distance - 1 */
        s->dyn_ltree[_length_code[lc] + LITERALS + 1].Freq++;
        s->dyn_dtree[d_code(dist)].Freq++;
    }

    /* is it profitable to stop the block here? */
    if (s->level > 2 && (s->last_lit & 0xfff) == 0) {
        /* an upper bound for the compressed length */
        ulg out_length = (ulg)s->last_lit * 8L;
        ulg in_length = (ulg)((s64)s->strstart - s->block_start);
        int dcode;

        for (dcode = 0; dcode < D_CODES; dcode++)
            out_length += (ulg)s->dyn_dtree[dcode].Freq * (5L + extra_dbits[dcode]);
        out_length >>= 3;
        if (s->matches < s->last_lit / 2 && out_length < in_length / 2)
            return 1;
    }
    return (s->last_lit == s->lit_bufsize - 1);
    /* not lit_bufsize: the wraparound at 64K on 16 bit machines, and stored
       blocks are limited to 64K-1 bytes */
}
#endif

/* 0x0034c760 (1364 B) the block's literals and matches sent with the
   given trees, and the EOB code */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void compress_block(deflate_state *s, ct_data *ltree, ct_data *dtree)
{
    .set noreorder
    lw v1, 5792(a0)
    beq v1, zero, L_34cbf0
    paddub t0, zero, zero
    paddub t3, zero, zero
L_34c770:
    lw a3, 5796(a0)
    lw v1, 5784(a0)
    addu a3, a3, t3
    addu v1, v1, t0
    lhu t2, 0(a3)
    lbu t1, 0(v1)
    addiu t3, t3, 2
    bne t2, zero, L_34c858
    addiu t0, t0, 1
    sll v1, t1, 0x2
    addu t4, a1, v1
    lhu t2, 2(t4)
    lw t1, 5836(a0)
    addiu a3, zero, 16
    subu v1, a3, t2
    slt at, v1, t1
    beq at, zero, L_34c830
    nop
    lhu v1, 0(t4)
    addiu t1, t2, -16
    lhu t2, 5832(a0)
    lhu t4, 5836(a0)
    sllv t4, v1, t4
    or t2, t2, t4
    sh t2, 5832(a0)
    lw t4, 16(a0)
    lbu t5, 5832(a0)
    addiu t2, t4, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t4
    sb t5, 0(t2)
    lhu t2, 5832(a0)
    lw t4, 16(a0)
    sra t5, t2, 0x8
    addiu t2, t4, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t4
    sb t5, 0(t2)
    lw t2, 5836(a0)
    subu a3, a3, t2
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t1
    beq zero, zero, L_34cbe0
    sw v1, 5836(a0)
L_34c830:
    lhu t1, 0(t4)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t1, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t2
    beq zero, zero, L_34cbe0
    sw v1, 5836(a0)
L_34c858:
    lui v1, 0x50
    addiu v1, v1, -10816
    addu v1, v1, t1
    lbu t4, 0(v1)
    lw t5, 5836(a0)
    addiu a3, zero, 16
    sll v1, t4, 0x2
    addu t7, a1, v1
    lhu t6, 1030(t7)
    subu v1, a3, t6
    slt at, v1, t5
    beq at, zero, L_34c904
    nop
    lhu v1, 1028(t7)
    addiu t5, t6, -16
    lhu t6, 5832(a0)
    lhu t7, 5836(a0)
    sllv t7, v1, t7
    or t6, t6, t7
    sh t6, 5832(a0)
    lw t7, 16(a0)
    lbu t8, 5832(a0)
    addiu t6, t7, 1
    sw t6, 16(a0)
    lw t6, 8(a0)
    addu t6, t6, t7
    sb t8, 0(t6)
    lhu t6, 5832(a0)
    lw t7, 16(a0)
    sra t8, t6, 0x8
    addiu t6, t7, 1
    sw t6, 16(a0)
    lw t6, 8(a0)
    addu t6, t6, t7
    sb t8, 0(t6)
    lw t6, 5836(a0)
    subu a3, a3, t6
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    beq zero, zero, L_34c928
    sw v1, 5836(a0)
L_34c904:
    lhu t5, 1028(t7)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t5, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t6
    sw v1, 5836(a0)
L_34c928:
    lui v1, 0x41
    sll a3, t4, 0x2
    addiu v1, v1, 1440
    addu v1, v1, a3
    lw t6, 0(v1)
    beql t6, zero, L_34ca0c
    addiu t2, t2, -1
    lui v1, 0x50
    addiu v1, v1, -10560
    addu v1, v1, a3
    lw t5, 0(v1)
    lw t4, 5836(a0)
    addiu v1, zero, 16
    subu a3, v1, t6
    slt at, a3, t4
    beq at, zero, L_34c9e4
    subu t1, t1, t5
    addiu a3, t6, -16
    lhu t6, 5836(a0)
    lhu t5, 5832(a0)
    andi t4, t1, 0xffff
    sllv t1, t1, t6
    or t1, t5, t1
    sh t1, 5832(a0)
    lw t5, 16(a0)
    lbu t6, 5832(a0)
    addiu t1, t5, 1
    sw t1, 16(a0)
    lw t1, 8(a0)
    addu t1, t1, t5
    sb t6, 0(t1)
    lhu t1, 5832(a0)
    lw t5, 16(a0)
    sra t6, t1, 0x8
    addiu t1, t5, 1
    sw t1, 16(a0)
    lw t1, 8(a0)
    addu t1, t1, t5
    sb t6, 0(t1)
    lw t1, 5836(a0)
    subu v1, v1, t1
    srav v1, t4, v1
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, a3
    beq zero, zero, L_34ca08
    sw v1, 5836(a0)
L_34c9e4:
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t1, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t6
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34ca08:
    addiu t2, t2, -1
L_34ca0c:
    sltiu at, t2, 256
    beq at, zero, L_34ca2c
    lui v1, 0x50
    lui v1, 0x50
    addiu v1, v1, -11328
    addu v1, v1, t2
    beq zero, zero, L_34ca40
    lbu v1, 0(v1)
L_34ca2c:
    srl a3, t2, 0x7
    addiu v1, v1, -11328
    addu v1, v1, a3
    lbu v1, 256(v1)
    .word 0x00000000  /* nop */
L_34ca40:
    andi t1, v1, 0xff
    sll v1, t1, 0x2
    addu t6, a2, v1
    lhu t5, 2(t6)
    lw t4, 5836(a0)
    addiu a3, zero, 16
    subu v1, a3, t5
    slt at, v1, t4
    beq at, zero, L_34cae0
    nop
    lhu v1, 0(t6)
    addiu t4, t5, -16
    lhu t5, 5832(a0)
    lhu t6, 5836(a0)
    sllv t6, v1, t6
    or t5, t5, t6
    sh t5, 5832(a0)
    lw t6, 16(a0)
    lbu t7, 5832(a0)
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lhu t5, 5832(a0)
    lw t6, 16(a0)
    sra t7, t5, 0x8
    addiu t5, t6, 1
    sw t5, 16(a0)
    lw t5, 8(a0)
    addu t5, t5, t6
    sb t7, 0(t5)
    lw t5, 5836(a0)
    subu a3, a3, t5
    srav v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t4
    beq zero, zero, L_34cb08
    sw v1, 5836(a0)
L_34cae0:
    lhu t4, 0(t6)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t4, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    sw v1, 5836(a0)
    .word 0x00000000  /* nop */
L_34cb08:
    lui v1, 0x41
    sll a3, t1, 0x2
    addiu v1, v1, 1568
    addu v1, v1, a3
    lw t5, 0(v1)
    beq t5, zero, L_34cbe0
    lui v1, 0x50
    addiu v1, v1, -10432
    addu v1, v1, a3
    lw t4, 0(v1)
    lw t1, 5836(a0)
    addiu v1, zero, 16
    subu a3, v1, t5
    slt at, a3, t1
    beq at, zero, L_34cbc0
    subu t2, t2, t4
    addiu a3, t5, -16
    lhu t5, 5836(a0)
    lhu t4, 5832(a0)
    andi t1, t2, 0xffff
    sllv t2, t2, t5
    or t2, t4, t2
    sh t2, 5832(a0)
    lw t4, 16(a0)
    lbu t5, 5832(a0)
    addiu t2, t4, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t4
    sb t5, 0(t2)
    lhu t2, 5832(a0)
    lw t4, 16(a0)
    sra t5, t2, 0x8
    addiu t2, t4, 1
    sw t2, 16(a0)
    lw t2, 8(a0)
    addu t2, t2, t4
    sb t5, 0(t2)
    lw t2, 5836(a0)
    subu v1, v1, t2
    srav v1, t1, v1
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, a3
    beq zero, zero, L_34cbe0
    sw v1, 5836(a0)
L_34cbc0:
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    sllv a3, t2, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t5
    sw v1, 5836(a0)
L_34cbe0:
    lw v1, 5792(a0)
    sltu v1, t0, v1
    bne v1, zero, L_34c770
    nop
L_34cbf0:
    lhu t0, 1026(a1)
    lw a2, 5836(a0)
    addiu t2, zero, 16
    subu v1, t2, t0
    slt at, v1, a2
    beq at, zero, L_34cc84
    nop
    lhu t1, 1024(a1)
    lhu a3, 5836(a0)
    lhu v1, 5832(a0)
    addiu a2, t0, -16
    sllv a3, t1, a3
    or v1, v1, a3
    sh v1, 5832(a0)
    lw a3, 16(a0)
    lbu t0, 5832(a0)
    addiu v1, a3, 1
    sw v1, 16(a0)
    lw v1, 8(a0)
    addu v1, v1, a3
    sb t0, 0(v1)
    lhu v1, 5832(a0)
    lw a3, 16(a0)
    sra t0, v1, 0x8
    addiu v1, a3, 1
    sw v1, 16(a0)
    lw v1, 8(a0)
    addu v1, v1, a3
    sb t0, 0(v1)
    lw v1, 5836(a0)
    subu v1, t2, v1
    srav v1, t1, v1
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, a2
    beq zero, zero, L_34cca8
    sw v1, 5836(a0)
L_34cc84:
    lhu a3, 1024(a1)
    lhu a2, 5836(a0)
    lhu v1, 5832(a0)
    sllv a2, a3, a2
    or v1, v1, a2
    sh v1, 5832(a0)
    lw v1, 5836(a0)
    addu v1, v1, t0
    sw v1, 5836(a0)
L_34cca8:
    lhu v1, 1026(a1)
    jr ra
    sw v1, 5828(a0)
}
#pragma pop
#else
static void compress_block(deflate_state *s, ct_data *ltree, ct_data *dtree)
{
    unsigned dist;                              /* distance of matched string */
    int lc;                                     /* match length or unmatched char (dist 0) */
    unsigned lx = 0;                            /* running index in l_buf */
    unsigned code;                              /* the code to send */
    int extra;                                  /* number of extra bits to send */

    if (s->last_lit != 0) {
        do {
            dist = s->d_buf[lx];
            lc = s->l_buf[lx++];
            if (dist == 0) {
                send_code(s, lc, ltree);        /* send a literal byte */
            } else {
                /* lc is the match length - MIN_MATCH */
                code = _length_code[lc];
                send_code(s, code + LITERALS + 1, ltree); /* send the length code */
                extra = extra_lbits[code];
                if (extra != 0) {
                    lc -= base_length[code];
                    send_bits(s, lc, extra);    /* send the extra length bits */
                }
                dist--;                         /* the match distance - 1 */
                code = d_code(dist);

                send_code(s, code, dtree);      /* send the distance code */
                extra = extra_dbits[code];
                if (extra != 0) {
                    dist -= base_dist[code];
                    send_bits(s, dist, extra);  /* send the extra distance bits */
                }
            }
        } while (lx < s->last_lit);
    }

    send_code(s, END_BLOCK, ltree);
    s->last_eob_len = ltree[END_BLOCK].Len;
}
#endif

/* 0x0034ccc0 (168 B) Z_ASCII when the literals are mostly printable (a
   crude guess), else Z_BINARY */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void set_data_type(deflate_state *s)
{
    .set noreorder
    paddub a2, zero, zero
    paddub a3, zero, zero
    paddub t0, zero, zero
    paddub t1, a0, zero
L_34ccd0:
    lhu a1, 148(t1)
    addiu a2, a2, 1
    slti v1, a2, 7
    addu t0, t0, a1
    addiu t1, t1, 4
    bne v1, zero, L_34ccd0
    nop
    slti at, a2, 128
    beq at, zero, L_34cd24
    slti at, a2, 256
    sll v1, a2, 0x2
    addu t1, a0, v1
L_34cd00:
    lhu a1, 148(t1)
    addiu a2, a2, 1
    slti v1, a2, 128
    addu a3, a3, a1
    addiu t1, t1, 4
    bne v1, zero, L_34cd00
    nop
    .word 0x00000000  /* nop */
    slti at, a2, 256
L_34cd24:
    beq at, zero, L_34cd54
    srl v1, a3, 0x2
    sll v1, a2, 0x2
    addu t1, a0, v1
L_34cd34:
    lhu a1, 148(t1)
    addiu a2, a2, 1
    slti v1, a2, 256
    addu t0, t0, a1
    addiu t1, t1, 4
    bne v1, zero, L_34cd34
    nop
    srl v1, a3, 0x2
L_34cd54:
    sltu at, v1, t0
    addiu v1, zero, 1
    movn v1, zero, at
    jr ra
    sb v1, 24(a0)
}
#pragma pop
#else
static void set_data_type(deflate_state *s)
{
    int n = 0;
    unsigned ascii_freq = 0;
    unsigned bin_freq = 0;

    while (n < 7)
        bin_freq += s->dyn_ltree[n++].Freq;
    while (n < 128)
        ascii_freq += s->dyn_ltree[n++].Freq;
    while (n < LITERALS)
        bin_freq += s->dyn_ltree[n++].Freq;
    s->data_type = (Byte)(bin_freq > (ascii_freq >> 2) ? Z_BINARY : Z_ASCII);
}
#endif

/* 0x0034cd70 (40 B) the first len bits of code reversed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm unsigned bi_reverse(unsigned code, int len)
{
    .set noreorder
    paddub v1, zero, zero
L_34cd74:
    andi v0, a0, 0x1
    or v1, v1, v0
    addiu a1, a1, -1
    srl a0, a0, 0x1
    sll v1, v1, 0x1
    bgtz a1, L_34cd74
    nop
    jr ra
    srl v0, v1, 0x1
}
#pragma pop
#else
static unsigned bi_reverse(unsigned code, int len)
{
    unsigned res = 0;

    do {
        res |= code & 1;
        code >>= 1, res <<= 1;
    } while (--len > 0);
    return res >> 1;
}
#endif

/* 0x0034cda0 (156 B) the bit buffer flushed, at most 7 bits kept */
static void bi_flush(deflate_state *s)
{
    if (s->bi_valid == 16) {
        put_short(s, s->bi_buf);
        s->bi_buf = 0;
        s->bi_valid = 0;
    } else if (s->bi_valid >= 8) {
        put_byte(s, (Byte)s->bi_buf);
        s->bi_buf >>= 8;
        s->bi_valid -= 8;
    }
}

/* 0x0034ce40 (128 B) the bit buffer flushed on a byte boundary */
static void bi_windup(deflate_state *s)
{
    if (s->bi_valid > 8) {
        put_short(s, s->bi_buf);
    } else if (s->bi_valid > 0) {
        put_byte(s, (Byte)s->bi_buf);
    }
    s->bi_buf = 0;
    s->bi_valid = 0;
}

/* 0x0034cec0 (220 B) a stored block's bytes, byte aligned, after its
   length and complement (header) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void copy_block(deflate_state *s, charf *buf, unsigned len, int header)
{
    .set noreorder
    addiu sp, sp, -16
    sq ra, 0(sp)
    paddub t1, a1, zero
    jal bi_windup
    paddub t0, a2, zero
    addiu v1, zero, 8
    beq a3, zero, L_34cf54
    sw v1, 5828(a0)
    lw a1, 16(a0)
    andi v1, t0, 0xffff
    sra t2, v1, 0x8
    nor a3, t0, zero
    andi v1, a3, 0xffff
    sra a2, v1, 0x8
    addiu v1, a1, 1
    sw v1, 16(a0)
    lw v1, 8(a0)
    addu v1, v1, a1
    sb t0, 0(v1)
    lw a1, 16(a0)
    addiu v1, a1, 1
    sw v1, 16(a0)
    lw v1, 8(a0)
    addu v1, v1, a1
    sb t2, 0(v1)
    lw a1, 16(a0)
    addiu v1, a1, 1
    sw v1, 16(a0)
    lw v1, 8(a0)
    addu v1, v1, a1
    sb a3, 0(v1)
    lw a1, 16(a0)
    addiu v1, a1, 1
    sw v1, 16(a0)
    lw v1, 8(a0)
    addu v1, v1, a1
    sb a2, 0(v1)
L_34cf54:
    paddub v1, t0, zero
    beq v1, zero, L_34cf90
    addiu t0, t0, -1
L_34cf60:
    lw a2, 16(a0)
    lbu a3, 0(t1)
    paddub v1, t0, zero
    addiu t0, t0, -1
    addiu a1, a2, 1
    sw a1, 16(a0)
    lw a1, 8(a0)
    addiu t1, t1, 1
    addu a1, a1, a2
    bne v1, zero, L_34cf60
    sb a3, 0(a1)
    .word 0x00000000  /* nop */
L_34cf90:
    lq ra, 0(sp)
    jr ra
    addiu sp, sp, 16
}
#pragma pop
#else
static void copy_block(deflate_state *s, charf *buf, unsigned len, int header)
{
    bi_windup(s);                               /* align on byte boundary */
    s->last_eob_len = 8;                        /* enough lookahead for inflate */

    if (header) {
        put_short(s, (ush)len);
        put_short(s, (ush)~len);
    }
    while (len--)
        put_byte(s, *buf++);
}
#endif

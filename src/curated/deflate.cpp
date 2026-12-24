/* deflate.cpp - curated reconstruction of zlib's deflate.c (0x345a90-
 * 0x34730f; the TU name is zlib's): the LZ77 compressor - the stream
 * set-up (deflateInit2_ with the defaults inlined into deflateInit_), the
 * zlib header and trailer, the hash chains, the longest match, and the
 * three block strategies (stored, fast, lazy) picked by the level's
 * configuration. deflateInit2_, deflateSetDictionary, deflateParams and
 * deflateCopy were not linked. adler32.cpp ends before it; infblock.cpp
 * follows.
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

typedef int (*compress_func)(deflate_state *s, int flush);

/* a level's parameters (0xc B) */
typedef struct config_s {
    ush         good_length;        /* +0x0 reduce lazy search above this match length */
    ush         max_lazy;           /* +0x2 do not perform lazy search above this */
    ush         nice_length;        /* +0x4 quit search above this match length */
    ush         max_chain;          /* +0x6 */
    compress_func func;             /* +0x8 */
} config;

static int  deflate_stored(deflate_state *s, int flush);
static int  deflate_fast(deflate_state *s, int flush);
static int  deflate_slow(deflate_state *s, int flush);
static void putShortMSB(deflate_state *s, uInt b);
static void flush_pending(z_stream *strm);
static int  read_buf(z_stream *strm, charf *buf, unsigned size);
static void lm_init(deflate_state *s);
static uInt longest_match(deflate_state *s, IPos cur_match);
static void fill_window(deflate_state *s);

#define NIL                     0
#define TOO_FAR                 4096
#define EQUAL                   0

static const config configuration_table[10] = {         /* 0x00410280 */
/*      good lazy nice chain */
/* 0 */ {0,    0,   0,    0, deflate_stored},          /* store only */
/* 1 */ {4,    4,   8,    4, deflate_fast},            /* maximum speed, no lazy matches */
/* 2 */ {4,    5,  16,    8, deflate_fast},
/* 3 */ {4,    6,  32,   32, deflate_fast},
/* 4 */ {4,    4,  16,   16, deflate_slow},            /* lazy matches */
/* 5 */ {8,   16,  32,   32, deflate_slow},
/* 6 */ {8,   16, 128,  128, deflate_slow},
/* 7 */ {8,   32, 128,  256, deflate_slow},
/* 8 */ {32, 128, 258, 1024, deflate_slow},
/* 9 */ {32, 258, 258, 4096, deflate_slow}};           /* maximum compression */

static const char my_version[] = ZLIB_VERSION;         /* 0x004478e8 */

#define UPDATE_HASH(s, h, c)    (h = (((h) << s->hash_shift) ^ (c)) & s->hash_mask)
#define INSERT_STRING(s, str, match_head) \
    (UPDATE_HASH(s, s->ins_h, s->window[(str) + (MIN_MATCH - 1)]), \
     s->prev[(str) & s->w_mask] = match_head = s->head[s->ins_h], \
     s->head[s->ins_h] = (Pos)(str))
#define CLEAR_HASH(s) \
    s->head[s->hash_size - 1] = NIL; \
    zmemzero((charf *)s->head, (unsigned)(s->hash_size - 1) * sizeof(*s->head));

/* 0x00345a90 (768 B) a stream at level (-1: 6), deflateInit2_'s defaults
   (8, 15-bit window, memLevel 8, the default strategy): the window, the
   hash chains, the pending buffer (shared with the literal and distance
   buffers) allocated, then reset */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int deflateInit_(z_stream *strm, int level, const char *version, int stream_size)
{
    .set noreorder
    paddub t2, a2, zero
    paddub t3, a3, zero
    addiu a2, zero, 8
    addiu a3, zero, 15
    paddub t0, a2, zero
    j L_345ab0
    paddub t1, zero, zero
    .word 0x00000000  /* nop */
L_345ab0:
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
    paddub s7, a0, zero
    paddub s6, a1, zero
    paddub s5, a2, zero
    paddub s4, a3, zero
    paddub s3, t0, zero
    paddub s2, t1, zero
    beq t2, zero, L_345b18
    paddub s1, zero, zero
    lui at, 0x44
    lb v1, 0(t2)
    lb v0, 30952(at)
    bne v1, v0, L_345b1c
    addiu v0, zero, -6
    addiu v0, zero, 72
    beq t3, v0, L_345b24
    nop
L_345b18:
    addiu v0, zero, -6
L_345b1c:
    beq zero, zero, L_345d68
    lq ra, 128(sp)
L_345b24:
    bne s7, zero, L_345b34
    addiu v0, zero, -2
    beq zero, zero, L_345d64
    nop
L_345b34:
    sw zero, 32(s7)
    lw v0, 40(s7)
    bne v0, zero, L_345b50
    lui v0, 0x35
    addiu v0, v0, -12384
    sw v0, 40(s7)
    sw zero, 48(s7)
L_345b50:
    lw v0, 44(s7)
    bne v0, zero, L_345b6c
    addiu v0, zero, -1
    lui v0, 0x35
    addiu v0, v0, -12368
    sw v0, 44(s7)
    addiu v0, zero, -1
L_345b6c:
    bne s6, v0, L_345b78
    nop
    addiu s6, zero, 6
L_345b78:
    bgez s4, L_345b88
    nop
    addiu s1, zero, 1
    subu s4, zero, s4
L_345b88:
    blez s3, L_345bd8
    addiu v0, zero, -2
    slti at, s3, 10
    beq at, zero, L_345bd4
    addiu v0, zero, 8
    bne s5, v0, L_345bd4
    slti v0, s4, 8
    bne v0, zero, L_345bd4
    slti at, s4, 16
    beq at, zero, L_345bd4
    nop
    bltz s6, L_345bd4
    slti at, s6, 10
    beq at, zero, L_345bd4
    nop
    bltz s2, L_345bd4
    slti at, s2, 3
    bne at, zero, L_345be0
    nop
L_345bd4:
    addiu v0, zero, -2
L_345bd8:
    beq zero, zero, L_345d64
    nop
L_345be0:
    lw a0, 48(s7)
    lw v0, 40(s7)
    addiu a1, zero, 1
    jalr ra, v0
    addiu a2, zero, 5840
    paddub s0, v0, zero
    bne s0, zero, L_345c08
    addiu v0, zero, -4
    beq zero, zero, L_345d64
    nop
L_345c08:
    sw s0, 36(s7)
    sw s7, 0(s0)
    sw s1, 20(s0)
    sw s4, 36(s0)
    lw a0, 36(s0)
    addiu a1, zero, 1
    lui v0, 0xaaaa
    addiu v1, s3, 7
    ori v0, v0, 0xaaab
    sllv a0, a1, a0
    sw a0, 32(s0)
    lw a0, 32(s0)
    addiu a0, a0, -1
    sw a0, 40(s0)
    sw v1, 72(s0)
    lw v1, 72(s0)
    sllv v1, a1, v1
    sw v1, 68(s0)
    lw v1, 68(s0)
    addiu v1, v1, -1
    sw v1, 76(s0)
    lw v1, 72(s0)
    addiu v1, v1, 2
    multu v0, v1
    mfhi v0
    srl v0, v0, 0x1
    sw v0, 80(s0)
    lw a0, 48(s7)
    lw a1, 32(s0)
    lw v0, 40(s7)
    jalr ra, v0
    addiu a2, zero, 2
    sw v0, 44(s0)
    lw a0, 48(s7)
    lw a1, 32(s0)
    lw v0, 40(s7)
    jalr ra, v0
    addiu a2, zero, 2
    sw v0, 56(s0)
    lw a0, 48(s7)
    lw a1, 68(s0)
    lw v0, 40(s7)
    jalr ra, v0
    addiu a2, zero, 2
    sw v0, 60(s0)
    addiu v1, s3, 6
    addiu v0, zero, 1
    sllv v0, v0, v1
    sw v0, 5788(s0)
    lw a0, 48(s7)
    lw a1, 5788(s0)
    lw v0, 40(s7)
    jalr ra, v0
    addiu a2, zero, 4
    sw v0, 8(s0)
    lw v0, 44(s0)
    beq v0, zero, L_345d14
    nop
    lw v0, 56(s0)
    beq v0, zero, L_345d14
    nop
    lw v0, 60(s0)
    beq v0, zero, L_345d14
    nop
    lw v1, 8(s0)
    bne v1, zero, L_345d30
    nop
L_345d14:
    lui at, 0x41
    lw v0, 1928(at)
    paddub a0, s7, zero
    jal deflateEnd
    sw v0, 32(s7)
    beq zero, zero, L_345d64
    addiu v0, zero, -4
L_345d30:
    lw v0, 5788(s0)
    paddub a0, s7, zero
    addu v0, v1, v0
    sw v0, 5784(s0)
    lw v1, 5788(s0)
    lw v0, 8(s0)
    sll v1, v1, 0x1
    addu v0, v0, v1
    sw v0, 5796(s0)
    sw s6, 132(s0)
    sw s2, 136(s0)
    jal deflateReset
    sb s5, 25(s0)
L_345d64:
    lq ra, 128(sp)
L_345d68:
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
int deflateInit_(z_stream *strm, int level, const char *version, int stream_size)
{
    deflate_state *s;
    int noheader = 0;
    int windowBits = DEF_WBITS;
    int memLevel = DEF_MEM_LEVEL;

    if (version == Z_NULL || version[0] != my_version[0] || stream_size != sizeof(z_stream))
        return Z_VERSION_ERROR;
    if (strm == Z_NULL)
        return Z_STREAM_ERROR;
    strm->msg = Z_NULL;
    if (strm->zalloc == Z_NULL) {
        strm->zalloc = zcalloc;
        strm->opaque = (voidpf)0;
    }
    if (strm->zfree == Z_NULL)
        strm->zfree = zcfree;
    if (level == Z_DEFAULT_COMPRESSION)
        level = 6;
    if (level < 0 || level > 9)
        return Z_STREAM_ERROR;
    s = (deflate_state *)ZALLOC(strm, 1, sizeof(deflate_state));
    if (s == Z_NULL)
        return Z_MEM_ERROR;
    strm->state = s;
    s->strm = strm;

    s->noheader = noheader;
    s->w_bits = windowBits;
    s->w_size = 1 << s->w_bits;
    s->w_mask = s->w_size - 1;

    s->hash_bits = memLevel + 7;
    s->hash_size = 1 << s->hash_bits;
    s->hash_mask = s->hash_size - 1;
    s->hash_shift = (s->hash_bits + MIN_MATCH - 1) / MIN_MATCH;

    s->window = (Bytef *)ZALLOC(strm, s->w_size, 2 * sizeof(Byte));
    s->prev = (Posf *)ZALLOC(strm, s->w_size, sizeof(Pos));
    s->head = (Posf *)ZALLOC(strm, s->hash_size, sizeof(Pos));

    s->lit_bufsize = 1 << (memLevel + 6);       /* 16K elements by default */
    s->pending_buf = (uchf *)ZALLOC(strm, s->lit_bufsize, 2 * sizeof(ush));

    if (s->window == Z_NULL || s->prev == Z_NULL || s->head == Z_NULL ||
        s->pending_buf == Z_NULL) {
        strm->msg = (char *)ERR_MSG(Z_MEM_ERROR);
        deflateEnd(strm);
        return Z_MEM_ERROR;
    }
    s->l_buf = (uchf *)&s->pending_buf[s->lit_bufsize];
    s->d_buf = (ushf *)&s->pending_buf[2 * s->lit_bufsize];

    s->level = level;
    s->strategy = Z_DEFAULT_STRATEGY;
    s->method = (Byte)Z_DEFLATED;
    return deflateReset(strm);
}
#endif

/* 0x00345d90 (184 B) the stream started again (the header pending unless
   noheader) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int deflateReset(z_stream *strm)
{
    .set noreorder
    addiu sp, sp, -32
    sq ra, 16(sp)
    beq a0, zero, L_345dc4
    sq s0, 0(sp)
    lw v0, 36(a0)
    beq v0, zero, L_345dc8
    addiu v0, zero, -2
    lw v0, 40(a0)
    beq v0, zero, L_345dc4
    nop
    lw v0, 44(a0)
    bne v0, zero, L_345dd0
    nop
L_345dc4:
    addiu v0, zero, -2
L_345dc8:
    beq zero, zero, L_345e3c
    lq ra, 16(sp)
L_345dd0:
    sd zero, 24(a0)
    sd zero, 8(a0)
    sw zero, 32(a0)
    addiu v0, zero, 2
    sw v0, 52(a0)
    lw s0, 36(a0)
    sw zero, 16(s0)
    lw v0, 8(s0)
    sw v0, 12(s0)
    lw v0, 20(s0)
    bgez v0, L_345e04
    nop
    sw zero, 20(s0)
L_345e04:
    lw a2, 20(s0)
    addiu a1, zero, 113
    addiu v1, zero, 42
    addiu v0, zero, 1
    movz a1, v1, a2
    sw a1, 4(s0)
    sd v0, 56(a0)
    paddub a0, s0, zero
    jal _tr_init
    sw zero, 28(s0)
    jal lm_init
    paddub a0, s0, zero
    paddub v0, zero, zero
    lq ra, 16(sp)
L_345e3c:
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
int deflateReset(z_stream *strm)
{
    deflate_state *s;

    if (strm == Z_NULL || strm->state == Z_NULL || strm->zalloc == Z_NULL ||
        strm->zfree == Z_NULL)
        return Z_STREAM_ERROR;
    strm->total_in = strm->total_out = 0;
    strm->msg = Z_NULL;
    strm->data_type = Z_UNKNOWN;
    s = (deflate_state *)strm->state;
    s->pending = 0;
    s->pending_out = s->pending_buf;
    if (s->noheader < 0)
        s->noheader = 0;                        /* was set to -1 by deflate(..., Z_FINISH) */
    s->status = s->noheader ? BUSY_STATE : INIT_STATE;
    strm->adler = 1;
    s->last_flush = Z_NO_FLUSH;
    _tr_init(s);
    lm_init(s);
    return Z_OK;
}
#endif

/* 0x00345e50 (56 B) b MSB first into the pending buffer */
static void putShortMSB(deflate_state *s, uInt b)
{
    put_byte(s, (Byte)(b >> 8));
    put_byte(s, (Byte)(b & 0xff));
}

/* 0x00345e90 (188 B) as much pending output as fits to next_out */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void flush_pending(z_stream *strm)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw a1, 36(a0)
    lw v1, 20(a0)
    lw s0, 16(a1)
    sltu at, v1, s0
    beq at, zero, L_345ebc
    paddub s1, a0, zero
    paddub s0, v1, zero
L_345ebc:
    beq s0, zero, L_345f38
    nop
    lw a1, 12(a1)
    lw a0, 16(s1)
    .word 0x0c0db25a
    paddub a2, s0, zero
    .word 0x8e230010  /* lw v1, 16(s1) */
    dsll32 a0, s0, 0x0
    dsrl32 a0, a0, 0x0
    addu v1, v1, s0
    sw v1, 16(s1)
    lw a1, 36(s1)
    lw v1, 12(a1)
    addu v1, v1, s0
    sw v1, 12(a1)
    ld v1, 24(s1)
    daddu v1, v1, a0
    sd v1, 24(s1)
    lw v1, 20(s1)
    subu v1, v1, s0
    sw v1, 20(s1)
    lw a0, 36(s1)
    lw v1, 16(a0)
    subu v1, v1, s0
    sw v1, 16(a0)
    lw a0, 36(s1)
    lw v1, 16(a0)
    bne v1, zero, L_345f38
    nop
    lw v1, 8(a0)
    sw v1, 12(a0)
L_345f38:
    lq ra, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
static void flush_pending(z_stream *strm)
{
    deflate_state *s = (deflate_state *)strm->state;
    unsigned len = s->pending;

    if (len > strm->avail_out)
        len = strm->avail_out;
    if (len == 0)
        return;
    zmemcpy(strm->next_out, s->pending_out, len);
    strm->next_out += len;
    s->pending_out += len;
    strm->total_out += len;
    strm->avail_out -= len;
    s->pending -= len;
    if (s->pending == 0)
        s->pending_out = s->pending_buf;
}
#endif

/* 0x00345f50 (888 B) compress as much as possible: the zlib header first,
   the pending output flushed, the level's block function run; a partial
   flush aligns, a sync or full flush emits an empty stored block (full:
   the history forgotten); Z_FINISH adds the adler32 trailer once */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int deflate(z_stream *strm, int flush)
{
    .set noreorder
    addiu sp, sp, -64
    sq ra, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    paddub s2, a0, zero
    sq s0, 0(sp)
    beq s2, zero, L_345f7c
    paddub s1, a1, zero
    lw s0, 36(s2)
    bne s0, zero, L_345f84
    nop
L_345f7c:
    beq zero, zero, L_3462b0
    addiu v0, zero, -2
L_345f84:
    lw v0, 16(s2)
    beq v0, zero, L_345fc0
    nop
    lw v0, 0(s2)
    bne v0, zero, L_345fa8
    nop
    lw v0, 4(s2)
    bne v0, zero, L_345fc0
    nop
L_345fa8:
    lw v1, 4(s0)
    addiu v0, zero, 666
    bne v1, v0, L_345fd4
    addiu v0, zero, 4
    beq s1, v0, L_345fd4
    nop
L_345fc0:
    lui at, 0x41
    lw v1, 1920(at)
    addiu v0, zero, -2
    beq zero, zero, L_3462b0
    sw v1, 32(s2)
L_345fd4:
    lw v0, 20(s2)
    bne v0, zero, L_345ff0
    lui at, 0x41
    lw v1, 1932(at)
    addiu v0, zero, -5
    beq zero, zero, L_3462b0
    sw v1, 32(s2)
L_345ff0:
    sw s2, 0(s0)
    lw v0, 28(s0)
    addiu v1, zero, 42
    sw s1, 28(s0)
    lw a0, 4(s0)
    bne a0, v1, L_3460a8
    nop
    lw a0, 36(s0)
    lw v1, 132(s0)
    addiu a0, a0, -8
    addiu v1, v1, -1
    sll a0, a0, 0x4
    sra v1, v1, 0x1
    addiu a0, a0, 8
    sltiu at, v1, 4
    bne at, zero, L_346038
    sll a1, a0, 0x8
    addiu v1, zero, 3
L_346038:
    sll v1, v1, 0x6
    or a1, a1, v1
    lw v1, 108(s0)
    beq v1, zero, L_346050
    addiu a2, zero, 31
    ori a1, a1, 0x20
L_346050:
    .word 0x00a6001b
    addiu v1, zero, 113
    sw v1, 4(s0)
    paddub a0, s0, zero
    mfhi v1
    subu v1, a2, v1
    jal putShortMSB
    addu a1, a1, v1
    lw v1, 108(s0)
    beq v1, zero, L_3460a8
    nop
    ld v1, 56(s2)
    dsrl v1, v1, 0x10
    dsll32 a1, v1, 0x0
    jal putShortMSB
    dsra32 a1, a1, 0x0
    lhu v1, 56(s2)
    dsll32 a1, v1, 0x0
    jal putShortMSB
    dsra32 a1, a1, 0x0
    addiu v1, zero, 1
    sd v1, 56(s2)
L_3460a8:
    lw v1, 16(s0)
    beq v1, zero, L_3460d0
    paddub a0, s2, zero
    jal flush_pending
    nop
    lw v0, 20(s2)
    bne v0, zero, L_3460fc
    paddub v0, zero, zero
    beq zero, zero, L_3462b4
    lq ra, 48(sp)
L_3460d0:
    lw v1, 4(s2)
    bne v1, zero, L_3460fc
    slt at, v0, s1
    bne at, zero, L_3460fc
    addiu v0, zero, 4
    beq s1, v0, L_3460fc
    lui at, 0x41
    lw v1, 1932(at)
    addiu v0, zero, -5
    beq zero, zero, L_3462b0
    sw v1, 32(s2)
L_3460fc:
    lw v1, 4(s0)
    addiu v0, zero, 666
    bne v1, v0, L_346128
    nop
    lw v0, 4(s2)
    beq v0, zero, L_346128
    lui at, 0x41
    lw v1, 1932(at)
    addiu v0, zero, -5
    beq zero, zero, L_3462b0
    sw v1, 32(s2)
L_346128:
    lw v0, 4(s2)
    bne v0, zero, L_346158
    addiu v0, zero, 4
    lw v0, 116(s0)
    bne v0, zero, L_346154
    nop
    beq s1, zero, L_346244
    addiu v0, zero, 4
    addiu v0, zero, 666
    beq v1, v0, L_346240
    nop
L_346154:
    addiu v0, zero, 4
L_346158:
    bne s1, v0, L_346164
    addiu v0, zero, 666
    sw v0, 4(s0)
L_346164:
    lw a2, 132(s0)
    lui v0, 0x41
    addiu v0, v0, 648
    paddub a0, s0, zero
    sll v1, a2, 0x1
    addu v1, v1, a2
    sll v1, v1, 0x2
    addu v0, v0, v1
    lw v0, 0(v0)
    jalr ra, v0
    paddub a1, s1, zero
    bne v0, zero, L_3461a8
    paddub v0, zero, zero
    lw v0, 20(s2)
    bne v0, zero, L_3461b0
    nop
    paddub v0, zero, zero
L_3461a8:
    beq zero, zero, L_3462b0
    nop
L_3461b0:
    beq s1, zero, L_346240
    addiu v0, zero, 4
    beq s1, v0, L_346240
    addiu v0, zero, 1
    bne s1, v0, L_3461d8
    paddub a0, s0, zero
    jal _tr_align
    paddub a0, s0, zero
    beq zero, zero, L_346224
    paddub a0, s2, zero
L_3461d8:
    paddub a1, zero, zero
    paddub a2, zero, zero
    jal _tr_stored_block
    paddub a3, zero, zero
    addiu v0, zero, 3
    bne s1, v0, L_346220
    nop
    lw v0, 68(s0)
    lw v1, 60(s0)
    paddub a1, zero, zero
    sll v0, v0, 0x1
    addu v0, v0, v1
    sh zero, -2(v0)
    lw v0, 68(s0)
    lw a0, 60(s0)
    addiu v0, v0, -1
    .word 0x0c0db2c8
    sll a2, v0, 0x1
L_346220:
    paddub a0, s2, zero
L_346224:
    jal flush_pending
    nop
    lw v0, 20(s2)
    bne v0, zero, L_346240
    paddub v0, zero, zero
    beq zero, zero, L_3462b0
    nop
L_346240:
    addiu v0, zero, 4
L_346244:
    beq s1, v0, L_346254
    paddub v0, zero, zero
    beq zero, zero, L_3462b0
    nop
L_346254:
    lw v0, 20(s0)
    beq v0, zero, L_346268
    addiu v0, zero, 1
    beq zero, zero, L_3462b0
    nop
L_346268:
    ld v0, 56(s2)
    paddub a0, s0, zero
    dsrl v0, v0, 0x10
    dsll32 a1, v0, 0x0
    jal putShortMSB
    dsra32 a1, a1, 0x0
    lhu v0, 56(s2)
    dsll32 a1, v0, 0x0
    jal putShortMSB
    dsra32 a1, a1, 0x0
    jal flush_pending
    paddub a0, s2, zero
    addiu v0, zero, -1
    sw v0, 20(s0)
    lw a0, 16(s0)
    paddub v0, zero, zero
    addiu v1, zero, 1
    movz v0, v1, a0
L_3462b0:
    lq ra, 48(sp)
L_3462b4:
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 64
}
#pragma pop
#else
int deflate(z_stream *strm, int flush)
{
    int old_flush;
    deflate_state *s;

    if (strm == Z_NULL || strm->state == Z_NULL)
        return Z_STREAM_ERROR;
    s = (deflate_state *)strm->state;
    if (strm->next_out == Z_NULL || (strm->next_in == Z_NULL && strm->avail_in != 0) ||
        (s->status == FINISH_STATE && flush != Z_FINISH)) {
        ERR_RETURN(strm, Z_STREAM_ERROR);
    }
    if (strm->avail_out == 0)
        ERR_RETURN(strm, Z_BUF_ERROR);

    s->strm = strm;                             /* just in case */
    old_flush = s->last_flush;
    s->last_flush = flush;

    /* write the zlib header */
    if (s->status == INIT_STATE) {
        uInt header = (Z_DEFLATED + ((s->w_bits - 8) << 4)) << 8;
        uInt level_flags = (s->level - 1) >> 1;

        if (level_flags > 3)
            level_flags = 3;
        header |= (level_flags << 6);
        if (s->strstart != 0)
            header |= PRESET_DICT;
        header += 31 - (header % 31);
        s->status = BUSY_STATE;
        putShortMSB(s, header);
        /* the adler32 of the preset dictionary */
        if (s->strstart != 0) {
            putShortMSB(s, (uInt)(strm->adler >> 16));
            putShortMSB(s, (uInt)(strm->adler & 0xffff));
            strm->adler = 1L;
        }
    }

    /* flush as much pending output as possible */
    if (s->pending != 0) {
        flush_pending(strm);
        if (strm->avail_out == 0)
            return Z_OK;
    } else if (strm->avail_in == 0 && flush <= old_flush && flush != Z_FINISH) {
        /* nothing to do and a repeated flush */
        ERR_RETURN(strm, Z_BUF_ERROR);
    }

    /* no more input after the first FINISH */
    if (s->status == FINISH_STATE && strm->avail_in != 0)
        ERR_RETURN(strm, Z_BUF_ERROR);

    /* start a new block or continue the current one */
    if (strm->avail_in != 0 || s->lookahead != 0 ||
        (flush != Z_NO_FLUSH && s->status != FINISH_STATE)) {
        int quit;

        if (flush == Z_FINISH)
            s->status = FINISH_STATE;
        quit = (*(configuration_table[s->level].func))(s, flush);
        if (quit || strm->avail_out == 0)
            return Z_OK;
        if (flush != Z_NO_FLUSH && flush != Z_FINISH) {
            if (flush == Z_PARTIAL_FLUSH) {
                _tr_align(s);
            } else {                            /* FULL_FLUSH or SYNC_FLUSH */
                _tr_stored_block(s, (char *)0, 0L, 0);
                if (flush == Z_FULL_FLUSH) {
                    CLEAR_HASH(s);              /* forget history */
                }
            }
            flush_pending(strm);
            if (strm->avail_out == 0)
                return Z_OK;
        }
    }

    if (flush != Z_FINISH)
        return Z_OK;
    if (s->noheader)
        return Z_STREAM_END;

    /* the zlib trailer (adler32) */
    putShortMSB(s, (uInt)(strm->adler >> 16));
    putShortMSB(s, (uInt)(strm->adler & 0xffff));
    flush_pending(strm);
    s->noheader = -1;                           /* write the trailer only once */
    return s->pending != 0 ? Z_OK : Z_STREAM_END;
}
#endif

/* 0x003462d0 (224 B) everything freed; Z_DATA_ERROR when it was busy */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
asm int deflateEnd(z_stream *strm)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s0, a0, zero
    beq s0, zero, L_3462fc
    addiu v0, zero, -2
    lw v0, 36(s0)
    bne v0, zero, L_346304
    nop
    addiu v0, zero, -2
L_3462fc:
    beq zero, zero, L_3463a0
    lq ra, 32(sp)
L_346304:
    lw a1, 8(v0)
    beq a1, zero, L_34631c
    nop
    lw v0, 44(s0)
    jalr ra, v0
    lw a0, 48(s0)
L_34631c:
    lw v0, 36(s0)
    lw a1, 60(v0)
    beq a1, zero, L_346338
    nop
    lw v0, 44(s0)
    jalr ra, v0
    lw a0, 48(s0)
L_346338:
    lw v0, 36(s0)
    lw a1, 56(v0)
    beq a1, zero, L_346354
    nop
    lw v0, 44(s0)
    jalr ra, v0
    lw a0, 48(s0)
L_346354:
    lw v0, 36(s0)
    lw a1, 44(v0)
    beq a1, zero, L_346370
    nop
    lw v0, 44(s0)
    jalr ra, v0
    lw a0, 48(s0)
L_346370:
    lw a1, 36(s0)
    lw v0, 44(s0)
    lw s1, 4(a1)
    jalr ra, v0
    lw a0, 48(s0)
    addiu v0, zero, 113
    bne s1, v0, L_346398
    sw zero, 36(s0)
    beq zero, zero, L_34639c
    addiu v0, zero, -3
L_346398:
    paddub v0, zero, zero
L_34639c:
    lq ra, 32(sp)
L_3463a0:
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
int deflateEnd(z_stream *strm)
{
    deflate_state *s;
    int status;

    if (strm == Z_NULL || strm->state == Z_NULL)
        return Z_STREAM_ERROR;
    s = (deflate_state *)strm->state;
    /* in reverse order of the allocations */
    TRY_FREE(strm, s->pending_buf);
    TRY_FREE(strm, ((deflate_state *)strm->state)->head);
    TRY_FREE(strm, ((deflate_state *)strm->state)->prev);
    TRY_FREE(strm, ((deflate_state *)strm->state)->window);
    status = ((deflate_state *)strm->state)->status;
    ZFREE(strm, strm->state);
    strm->state = Z_NULL;
    return status == BUSY_STATE ? Z_DATA_ERROR : Z_OK;
}
#endif

/* 0x003463b0 (184 B) up to size input bytes into buf (the adler32 carried
   on unless noheader). How many */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm int read_buf(z_stream *strm, charf *buf, unsigned size)
{
    .set noreorder
    addiu sp, sp, -64
    sq ra, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw s1, 4(a0)
    paddub s2, a1, zero
    sltu at, a2, s1
    beq at, zero, L_3463dc
    paddub s0, a0, zero
    paddub s1, a2, zero
L_3463dc:
    bne s1, zero, L_3463ec
    paddub v0, zero, zero
    beq zero, zero, L_346454
    lq ra, 48(sp)
L_3463ec:
    lw v0, 4(s0)
    subu v0, v0, s1
    sw v0, 4(s0)
    lw v0, 36(s0)
    lw v0, 20(v0)
    bne v0, zero, L_34641c
    nop
    ld a0, 56(s0)
    lw a1, 0(s0)
    jal adler32
    paddub a2, s1, zero
    sd v0, 56(s0)
L_34641c:
    lw a1, 0(s0)
    paddub a0, s2, zero
    .word 0x0c0db25a
    paddub a2, s1, zero
    .word 0x8e030000  /* lw v1, 0(s0) */
    dsll32 a0, s1, 0x0
    dsrl32 a0, a0, 0x0
    paddub v0, s1, zero
    addu v1, v1, s1
    sw v1, 0(s0)
    ld v1, 8(s0)
    daddu v1, v1, a0
    sd v1, 8(s0)
    lq ra, 48(sp)
L_346454:
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 64
}
#pragma pop
#else
static int read_buf(z_stream *strm, charf *buf, unsigned size)
{
    unsigned len = strm->avail_in;

    if (len > size)
        len = size;
    if (len == 0)
        return 0;
    strm->avail_in -= len;
    if (!((deflate_state *)strm->state)->noheader)
        strm->adler = adler32(strm->adler, strm->next_in, len);
    zmemcpy(buf, strm->next_in, len);
    strm->next_in += len;
    strm->total_in += len;
    return (int)len;
}
#endif

/* 0x00346470 (264 B) the "longest match" routines for a new stream: the
   hash cleared, the level's parameters */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void lm_init(deflate_state *s)
{
    .set noreorder
    addiu sp, sp, -32
    sq ra, 16(sp)
    sq s0, 0(sp)
    lwu v0, 32(a0)
    paddub s0, a0, zero
    paddub a1, zero, zero
    dsll v0, v0, 0x1
    sd v0, 48(a0)
    lw v0, 68(a0)
    lw v1, 60(a0)
    sll v0, v0, 0x1
    addu v0, v0, v1
    sh zero, -2(v0)
    lw v0, 68(s0)
    lw a0, 60(a0)
    addiu v0, v0, -1
    .word 0x0c0db2c8
    sll a2, v0, 0x1
    lui v1, 0x41
    addiu a0, v1, 642
    lui v1, 0x41
    addiu a2, v1, 640
    lui v1, 0x41
    lw a3, 132(s0)
    addiu a1, v1, 644
    sll v1, a3, 0x1
    addu v1, v1, a3
    sll v1, v1, 0x2
    addu v1, a0, v1
    lhu a3, 0(v1)
    sw a3, 128(s0)
    lw t0, 132(s0)
    lui v1, 0x41
    addiu a0, v1, 646
    addiu v1, zero, 2
    sll a3, t0, 0x1
    addu a3, a3, t0
    sll a3, a3, 0x2
    addu a2, a2, a3
    lhu a2, 0(a2)
    sw a2, 140(s0)
    lw a3, 132(s0)
    sll a2, a3, 0x1
    addu a2, a2, a3
    sll a2, a2, 0x2
    addu a1, a1, a2
    lhu a1, 0(a1)
    sw a1, 144(s0)
    lw a2, 132(s0)
    sll a1, a2, 0x1
    addu a1, a1, a2
    sll a1, a1, 0x2
    addu a0, a0, a1
    lhu a0, 0(a0)
    sw a0, 124(s0)
    sw zero, 108(s0)
    sd zero, 88(s0)
    sw zero, 116(s0)
    sw v1, 120(s0)
    sw v1, 96(s0)
    sw zero, 104(s0)
    sw zero, 64(s0)
    lq ra, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 32
}
#pragma pop
#else
static void lm_init(deflate_state *s)
{
    s->window_size = (ulg)2L * s->w_size;
    CLEAR_HASH(s);
    s->max_lazy_match = configuration_table[s->level].max_lazy;
    s->good_match = configuration_table[s->level].good_length;
    s->nice_match = configuration_table[s->level].nice_length;
    s->max_chain_length = configuration_table[s->level].max_chain;
    s->strstart = 0;
    s->block_start = 0L;
    s->lookahead = 0;
    s->match_length = s->prev_length = MIN_MATCH - 1;
    s->match_available = 0;
    s->ins_h = 0;
}
#endif

/* 0x00346580 (504 B) the longest match in the chain from cur_match (at
   least prev_length long), its start in match_start. Its length (at most
   lookahead) */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm uInt longest_match(deflate_state *s, IPos cur_match)
{
    .set noreorder
    lw a3, 32(a0)
    lw t1, 108(a0)
    lw t0, 44(a0)
    lw v1, 124(a0)
    lw v0, 120(a0)
    lw a2, 144(a0)
    addiu a3, a3, -262
    sltu at, a3, t1
    subu t4, t1, a3
    addu t5, t0, t1
    movz t4, zero, at
    addu t3, v0, t5
    lbu t2, -1(t3)
    .word 0x8c8f0078  /* lw t7, 120(a0) */
    lw t6, 140(a0)
    lw a3, 56(a0)
    lw t0, 40(a0)
    lbu t3, 0(t3)
    sltu t6, t7, t6
    bne t6, zero, L_3465d8
    addiu t1, t5, 258
    srl v1, v1, 0x2
L_3465d8:
    lw t6, 116(a0)
    sltu at, t6, a2
    beq at, zero, L_3465ec
    nop
    paddub a2, t6, zero
L_3465ec:
    lw t6, 44(a0)
    addu t6, t6, a1
    addu t8, t6, v0
    lbu t7, 0(t8)
    bnel t3, t7, L_346744
    and a1, a1, t0
    lbu t7, -1(t8)
    bne t2, t7, L_346740
    nop
    lbu t8, 0(t6)
    lbu t7, 0(t5)
    bne t8, t7, L_346740
    nop
    addiu t6, t6, 1
    lbu t8, 0(t6)
    lbu t7, 1(t5)
    bne t8, t7, L_346740
    nop
    addiu t5, t5, 2
    addiu t6, t6, 1
    .word 0x00000000  /* nop */
    addiu t5, t5, 1
L_346644:
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bnel t8, t7, L_34670c
    subu t6, t1, t5
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    nop
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    nop
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    nop
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    nop
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    nop
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    nop
    addiu t5, t5, 1
    addiu t6, t6, 1
    lbu t8, 0(t5)
    lbu t7, 0(t6)
    bne t8, t7, L_346708
    sltu t7, t5, t1
    bnel t7, zero, L_346644
    addiu t5, t5, 1
L_346708:
    subu t6, t1, t5
L_34670c:
    addiu t5, zero, 258
    subu t6, t5, t6
    slt at, v0, t6
    beq at, zero, L_346740
    addiu t5, t1, -258
    slt at, t6, a2
    sw a1, 112(a0)
    beq at, zero, L_346768
    paddub v0, t6, zero
    addu t3, t5, t6
    lbu t2, -1(t3)
    lbu t3, 0(t3)
    .word 0x00000000  /* nop */
L_346740:
    and a1, a1, t0
L_346744:
    sll a1, a1, 0x1
    addu a1, a3, a1
    lhu a1, 0(a1)
    sltu at, t4, a1
    beq at, zero, L_346768
    nop
    addiu v1, v1, -1
    bne v1, zero, L_3465ec
    nop
L_346768:
    lw v1, 116(a0)
    sltu at, v1, v0
    jr ra
    movn v0, v1, at
}
#pragma pop
#else
static uInt longest_match(deflate_state *s, IPos cur_match)
{
    unsigned chain_length = s->max_chain_length; /* max hash chain length */
    Bytef *scan = s->window + s->strstart;      /* current string */
    Bytef *match;                               /* matched string */
    int len;                                    /* length of current match */
    int best_len = s->prev_length;              /* best match length so far */
    int nice_match = s->nice_match;             /* stop if match long enough */
    IPos limit = s->strstart > (IPos)MAX_DIST(s) ? s->strstart - (IPos)MAX_DIST(s) : NIL;
    Posf *prev = s->prev;
    uInt wmask = s->w_mask;
    Bytef *strend = s->window + s->strstart + MAX_MATCH;
    Byte scan_end1 = scan[best_len - 1];
    Byte scan_end = scan[best_len];

    /* do not waste too much time if we already have a good match */
    if (s->prev_length >= s->good_match)
        chain_length >>= 2;
    /* do not look for matches beyond the end of the input */
    if ((uInt)nice_match > s->lookahead)
        nice_match = s->lookahead;

    do {
        match = s->window + cur_match;

        /* skip to the next match unless the match length can grow */
        if (match[best_len] != scan_end || match[best_len - 1] != scan_end1 ||
            *match != *scan || *++match != scan[1])
            continue;

        /* the check at best_len - 1 can be removed: it is redundant with
           the hash table */
        scan += 2, match++;
        do {
        } while (*++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match &&
                 *++scan == *++match && *++scan == *++match &&
                 scan < strend);

        len = MAX_MATCH - (int)(strend - scan);
        scan = strend - MAX_MATCH;

        if (len > best_len) {
            s->match_start = cur_match;
            best_len = len;
            if (len >= nice_match)
                break;
            scan_end1 = scan[best_len - 1];
            scan_end = scan[best_len];
        }
    } while ((cur_match = prev[cur_match & wmask]) > limit && --chain_length != 0);

    if (!((uInt)best_len <= s->lookahead))
        return s->lookahead;
    return best_len;
}
#endif

/* 0x00346780 (504 B) the window refilled from the input (when the upper
   half is reached it slides down, the chains with it), the hash set up
   for the next string */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm void fill_window(deflate_state *s)
{
    .set noreorder
    addiu sp, sp, -96
    sq ra, 80(sp)
    sq s4, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    lw s0, 32(a0)
    paddub s4, a0, zero
    dsll32 s1, s0, 0x0
    dsrl32 s1, s1, 0x0
    sll s2, s0, 0x1
L_3467b0:
    lw v1, 48(s4)
    lw a1, 116(s4)
    lw a0, 108(s4)
    subu v1, v1, a1
    subu s3, v1, a0
    bne s3, zero, L_3467e8
    addiu v1, zero, -1
    bne a0, zero, L_3467e4
    nop
    bne a1, zero, L_3467e4
    nop
    beq zero, zero, L_3468b0
    paddub s3, s0, zero
L_3467e4:
    addiu v1, zero, -1
L_3467e8:
    bne s3, v1, L_3467f8
    nop
    beq zero, zero, L_3468b0
    addiu s3, s3, -1
L_3467f8:
    lw v1, 32(s4)
    addiu v1, v1, -262
    addu v1, s0, v1
    sltu v1, a0, v1
    bne v1, zero, L_3468b0
    nop
    lw a0, 44(s4)
    paddub a2, s0, zero
    .word 0x0c0db25a
    addu a1, a0, s0
    lw v1, 112(s4)
    subu v1, v1, s0
    sw v1, 112(s4)
    lw v1, 108(s4)
    subu v1, v1, s0
    sw v1, 108(s4)
    ld v1, 88(s4)
    dsubu v1, v1, s1
    sd v1, 88(s4)
    lw a2, 68(s4)
    lw v1, 60(s4)
    sll a0, a2, 0x1
    addu a1, v1, a0
    .word 0x00000000  /* nop */
L_346858:
    addiu a1, a1, -2
    lhu a0, 0(a1)
    sltu v1, a0, s0
    bne v1, zero, L_346870
    paddub v1, zero, zero
    subu v1, a0, s0
L_346870:
    addiu a2, a2, -1
    bne a2, zero, L_346858
    sh v1, 0(a1)
    lw v1, 56(s4)
    paddub a1, s0, zero
    addu a2, v1, s2
L_346888:
    addiu a2, a2, -2
    lhu a0, 0(a2)
    sltu v1, a0, s0
    bne v1, zero, L_3468a0
    paddub v1, zero, zero
    subu v1, a0, s0
L_3468a0:
    addiu a1, a1, -1
    bne a1, zero, L_346888
    sh v1, 0(a2)
    addu s3, s3, s0
L_3468b0:
    lw a0, 0(s4)
    lw v1, 4(a0)
    beq v1, zero, L_346958
    nop
    lw a1, 44(s4)
    lw v1, 108(s4)
    lw v0, 116(s4)
    paddub a2, s3, zero
    addu v1, a1, v1
    jal read_buf
    addu a1, v1, v0
    lw v1, 116(s4)
    addu v1, v1, v0
    sw v1, 116(s4)
    lw v1, 116(s4)
    sltiu v1, v1, 3
    bne v1, zero, L_346938
    nop
    lw a0, 44(s4)
    lw v1, 108(s4)
    addu v1, a0, v1
    lbu v1, 0(v1)
    sw v1, 64(s4)
    lw a3, 44(s4)
    lw a2, 108(s4)
    lw a1, 64(s4)
    lw a0, 80(s4)
    lw v1, 76(s4)
    addu a2, a3, a2
    lbu a2, 1(a2)
    sllv a0, a1, a0
    xor a0, a0, a2
    and v1, v1, a0
    sw v1, 64(s4)
L_346938:
    lw v1, 116(s4)
    sltiu at, v1, 262
    beq at, zero, L_346958
    nop
    lw v1, 0(s4)
    lw v1, 4(v1)
    bne v1, zero, L_3467b0
    nop
L_346958:
    lq ra, 80(sp)
    lq s4, 64(sp)
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 96
}
#pragma pop
#else
static void fill_window(deflate_state *s)
{
    Posf *p;
    unsigned n, m;
    unsigned more;                              /* free space at the window's end */
    uInt wsize = s->w_size;

    do {
        more = (unsigned)(s->window_size - (ulg)s->lookahead - (ulg)s->strstart);

        /* deal with the 64K limit */
        if (more == 0 && s->strstart == 0 && s->lookahead == 0) {
            more = wsize;
        } else if (more == (unsigned)(-1)) {
            more--;
        } else if (s->strstart >= wsize + MAX_DIST(s)) {
            /* the upper half to the lower one */
            zmemcpy((charf *)s->window, (charf *)s->window + wsize, (unsigned)wsize);
            s->match_start -= wsize;
            s->strstart -= wsize;               /* we now have strstart >= MAX_DIST */
            s->block_start -= (s64)wsize;

            n = s->hash_size;
            p = &s->head[n];
            do {
                m = *--p;
                *p = (Pos)(m >= wsize ? m - wsize : NIL);
            } while (--n);

            n = wsize;
            p = &s->prev[n];
            do {
                m = *--p;
                *p = (Pos)(m >= wsize ? m - wsize : NIL);
            } while (--n);
            more += wsize;
        }
        if (s->strm->avail_in == 0)
            return;

        n = read_buf(s->strm, (charf *)s->window + s->strstart + s->lookahead, more);
        s->lookahead += n;

        /* initialize the hash value now that we have some input */
        if (s->lookahead >= MIN_MATCH) {
            s->ins_h = s->window[s->strstart];
            UPDATE_HASH(s, s->ins_h, s->window[s->strstart + 1]);
        }
    } while (s->lookahead < MIN_LOOKAHEAD && s->strm->avail_in != 0);
}
#endif

/* the current block flushed (eof: the last) and the output with it; from
   a block function: quit (1) when the output is full */
#define FLUSH_BLOCK_ONLY(s, eof) { \
    _tr_flush_block(s, (s->block_start >= 0L ? \
                        (charf *)&s->window[(unsigned)s->block_start] : (charf *)Z_NULL), \
                    (ulg)((s64)s->strstart - s->block_start), (eof)); \
    s->block_start = s->strstart; \
    flush_pending(s->strm); \
}
#define FLUSH_BLOCK(s, eof) { \
    FLUSH_BLOCK_ONLY(s, eof); \
    if (s->strm->avail_out == 0) \
        return 1; \
}

/* 0x00346980 (388 B) level 0: the input copied in stored blocks (at most
   0xffff bytes). 1: more input or output needed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm int deflate_stored(deflate_state *s, int flush)
{
    .set noreorder
    addiu sp, sp, -48
    sq ra, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s1, a0, zero
    paddub s0, a1, zero
L_346998:
    lw v0, 116(s1)
    sltiu at, v0, 2
    beq at, zero, L_3469d8
    paddub a0, s1, zero
    jal fill_window
    nop
    lw v0, 116(s1)
    bne v0, zero, L_3469cc
    nop
    bne s0, zero, L_3469cc
    nop
    beq zero, zero, L_346af0
    addiu v0, zero, 1
L_3469cc:
    beq v0, zero, L_346a98
    nop
    .word 0x00000000  /* nop */
L_3469d8:
    lw v1, 108(s1)
    lw v0, 116(s1)
    addu v0, v1, v0
    sw v0, 108(s1)
    sw zero, 116(s1)
    lw v0, 108(s1)
    beql v0, zero, L_346a0c
    addiu v0, v0, -32768
    lui at, 0x1
    sltu at, v0, at
    bne at, zero, L_346a20
    nop
    addiu v0, v0, -32768
L_346a0c:
    addiu v0, v0, -32767
    sw v0, 116(s1)
    ori v0, zero, 0xffff
    sw v0, 108(s1)
    .word 0x00000000  /* nop */
L_346a20:
    ld a2, 88(s1)
    lw v0, 32(s1)
    lw a3, 108(s1)
    dsll32 a0, a2, 0x0
    dsra32 a0, a0, 0x0
    addiu v0, v0, -262
    subu v1, a3, a0
    sltu v0, v1, v0
    bne v0, zero, L_346998
    nop
    bltz a2, L_346a58
    paddub a1, zero, zero
    lw v0, 44(s1)
    addu a1, v0, a0
L_346a58:
    dsll32 v0, a3, 0x0
    dsrl32 v0, v0, 0x0
    dsubu a2, v0, a2
    paddub a0, s1, zero
    jal _tr_flush_block
    paddub a3, zero, zero
    lwu v0, 108(s1)
    sd v0, 88(s1)
    jal flush_pending
    lw a0, 0(s1)
    .word 0x8e220000  /* lw v0, 0(s1) */
    lw v0, 20(v0)
    bne v0, zero, L_346998
    addiu v0, zero, 1
    beq zero, zero, L_346af4
    lq ra, 32(sp)
L_346a98:
    ld a2, 88(s1)
    bltz a2, L_346ab4
    paddub a1, zero, zero
    lw v0, 44(s1)
    dsll32 v1, a2, 0x0
    dsra32 v1, v1, 0x0
    addu a1, v0, v1
L_346ab4:
    xori v0, s0, 0x4
    sltiu a3, v0, 1
    lwu v0, 108(s1)
    paddub a0, s1, zero
    jal _tr_flush_block
    dsubu a2, v0, a2
    lwu v0, 108(s1)
    sd v0, 88(s1)
    jal flush_pending
    lw a0, 0(s1)
    .word 0x8e220000  /* lw v0, 0(s1) */
    lw v0, 20(v0)
    bne v0, zero, L_346af0
    paddub v0, zero, zero
    addiu v0, zero, 1
L_346af0:
    lq ra, 32(sp)
L_346af4:
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 48
}
#pragma pop
#else
static int deflate_stored(deflate_state *s, int flush)
{
    for (;;) {
        /* fill the window as much as possible */
        if (s->lookahead <= 1) {
            fill_window(s);
            if (s->lookahead == 0 && flush == Z_NO_FLUSH)
                return 1;
            if (s->lookahead == 0)
                break;                          /* flush the current block */
        }
        s->strstart += s->lookahead;
        s->lookahead = 0;

        /* stored blocks are limited to 0xffff bytes */
        if (s->strstart == 0 || s->strstart > 0xffff) {
            s->lookahead = s->strstart - 0xffff;
            s->strstart = 0xffff;
        }

        /* emit a stored block if it is large enough */
        if (s->strstart - (uInt)s->block_start >= MAX_DIST(s)) {
            FLUSH_BLOCK(s, 0);
        }
    }
    FLUSH_BLOCK(s, flush == Z_FINISH);
    return 0;
}
#endif

/* 0x00346b10 (896 B) levels 1-3: no lazy evaluation - a match is taken at
   once, short ones inserted into the hash. 1: more input or output needed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm int deflate_fast(deflate_state *s, int flush)
{
    .set noreorder
    addiu sp, sp, -64
    sq ra, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s2, a0, zero
    paddub s1, a1, zero
    paddub s0, zero, zero
L_346b30:
    lw v0, 116(s2)
    sltiu at, v0, 262
    beq at, zero, L_346b70
    paddub a0, s2, zero
    jal fill_window
    nop
    lw v0, 116(s2)
    sltiu at, v0, 262
    beq at, zero, L_346b68
    nop
    bne s1, zero, L_346b68
    nop
    beq zero, zero, L_346e78
    addiu v0, zero, 1
L_346b68:
    beq v0, zero, L_346e20
    nop
L_346b70:
    lw v0, 116(s2)
    sltiu v0, v0, 3
    bne v0, zero, L_346bf8
    nop
    lw a2, 44(s2)
    lw a1, 108(s2)
    lw a0, 64(s2)
    lw v1, 80(s2)
    lw v0, 76(s2)
    addu a1, a2, a1
    lbu a1, 2(a1)
    sllv v1, a0, v1
    xor v1, v1, a1
    and v0, v0, v1
    sw v0, 64(s2)
    lw a2, 64(s2)
    lw a1, 60(s2)
    lw a0, 108(s2)
    lw v1, 40(s2)
    lw v0, 56(s2)
    sll a2, a2, 0x1
    addu a1, a1, a2
    lhu s0, 0(a1)
    and v1, a0, v1
    sll v1, v1, 0x1
    addu v0, v0, v1
    sh s0, 0(v0)
    lw v1, 64(s2)
    lw v0, 60(s2)
    lhu a0, 108(s2)
    sll v1, v1, 0x1
    addu v0, v0, v1
    sh a0, 0(v0)
    .word 0x00000000  /* nop */
L_346bf8:
    beq s0, zero, L_346c38
    nop
    lw v1, 108(s2)
    lw v0, 32(s2)
    subu v1, v1, s0
    addiu v0, v0, -262
    sltu at, v0, v1
    bne at, zero, L_346c38
    nop
    lw v1, 136(s2)
    addiu v0, zero, 2
    beq v1, v0, L_346c38
    paddub a0, s2, zero
    jal longest_match
    paddub a1, s0, zero
    sw v0, 96(s2)
L_346c38:
    lw v1, 96(s2)
    sltiu v0, v1, 3
    bne v0, zero, L_346d8c
    addiu a2, v1, -3
    lw v1, 108(s2)
    lw v0, 112(s2)
    paddub a0, s2, zero
    jal _tr_tally
    subu a1, v1, v0
    lw a0, 96(s2)
    lw v1, 116(s2)
    subu v1, v1, a0
    sw v1, 116(s2)
    lw a0, 96(s2)
    lw v1, 128(s2)
    sltu at, v1, a0
    bne at, zero, L_346d38
    nop
    lw v1, 116(s2)
    sltiu v1, v1, 3
    bne v1, zero, L_346d38
    addiu v1, a0, -1
    sw v1, 96(s2)
    .word 0x00000000  /* nop */
L_346c98:
    lw v1, 108(s2)
    addiu v1, v1, 1
    sw v1, 108(s2)
    lw a3, 44(s2)
    lw a2, 108(s2)
    lw a1, 64(s2)
    lw a0, 80(s2)
    lw v1, 76(s2)
    addu a2, a3, a2
    lbu a2, 2(a2)
    sllv a0, a1, a0
    xor a0, a0, a2
    and v1, v1, a0
    sw v1, 64(s2)
    lw a3, 64(s2)
    lw a2, 60(s2)
    lw a1, 108(s2)
    lw a0, 40(s2)
    lw v1, 56(s2)
    sll a3, a3, 0x1
    addu a2, a2, a3
    lhu s0, 0(a2)
    and a0, a1, a0
    sll a0, a0, 0x1
    addu v1, v1, a0
    sh s0, 0(v1)
    lw a0, 64(s2)
    lw v1, 60(s2)
    lhu a1, 108(s2)
    sll a0, a0, 0x1
    addu v1, v1, a0
    sh a1, 0(v1)
    lw v1, 96(s2)
    addiu v1, v1, -1
    bne v1, zero, L_346c98
    sw v1, 96(s2)
    lw v1, 108(s2)
    addiu v1, v1, 1
    beq zero, zero, L_346dc0
    sw v1, 108(s2)
L_346d38:
    lw v1, 108(s2)
    addu v1, v1, a0
    sw v1, 108(s2)
    sw zero, 96(s2)
    lw a0, 44(s2)
    lw v1, 108(s2)
    addu v1, a0, v1
    lbu v1, 0(v1)
    sw v1, 64(s2)
    lw a3, 44(s2)
    lw a2, 108(s2)
    lw a1, 64(s2)
    lw a0, 80(s2)
    lw v1, 76(s2)
    addu a2, a3, a2
    lbu a2, 1(a2)
    sllv a0, a1, a0
    xor a0, a0, a2
    and v1, v1, a0
    beq zero, zero, L_346dc0
    sw v1, 64(s2)
L_346d8c:
    lw v1, 44(s2)
    lw v0, 108(s2)
    paddub a0, s2, zero
    addu v0, v1, v0
    lbu a2, 0(v0)
    jal _tr_tally
    paddub a1, zero, zero
    lw v1, 116(s2)
    addiu v1, v1, -1
    sw v1, 116(s2)
    lw v1, 108(s2)
    addiu v1, v1, 1
    sw v1, 108(s2)
L_346dc0:
    beq v0, zero, L_346b30
    nop
    ld a2, 88(s2)
    bltz a2, L_346de4
    paddub a1, zero, zero
    lw v0, 44(s2)
    dsll32 v1, a2, 0x0
    dsra32 v1, v1, 0x0
    addu a1, v0, v1
L_346de4:
    lwu v0, 108(s2)
    paddub a0, s2, zero
    paddub a3, zero, zero
    jal _tr_flush_block
    dsubu a2, v0, a2
    lwu v0, 108(s2)
    sd v0, 88(s2)
    jal flush_pending
    lw a0, 0(s2)
    .word 0x8e420000  /* lw v0, 0(s2) */
    lw v0, 20(v0)
    bne v0, zero, L_346b30
    addiu v0, zero, 1
    beq zero, zero, L_346e7c
    lq ra, 48(sp)
L_346e20:
    ld a2, 88(s2)
    bltz a2, L_346e3c
    paddub a1, zero, zero
    lw v0, 44(s2)
    dsll32 v1, a2, 0x0
    dsra32 v1, v1, 0x0
    addu a1, v0, v1
L_346e3c:
    xori v0, s1, 0x4
    sltiu a3, v0, 1
    lwu v0, 108(s2)
    paddub a0, s2, zero
    jal _tr_flush_block
    dsubu a2, v0, a2
    lwu v0, 108(s2)
    sd v0, 88(s2)
    jal flush_pending
    lw a0, 0(s2)
    .word 0x8e420000  /* lw v0, 0(s2) */
    lw v0, 20(v0)
    bne v0, zero, L_346e78
    paddub v0, zero, zero
    addiu v0, zero, 1
L_346e78:
    lq ra, 48(sp)
L_346e7c:
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 64
}
#pragma pop
#else
static int deflate_fast(deflate_state *s, int flush)
{
    IPos hash_head = NIL;                       /* head of the hash chain */
    int bflush;                                 /* the current block must be flushed */

    for (;;) {
        /* keep MIN_LOOKAHEAD bytes ahead (MAX_MATCH for the next match,
           MIN_MATCH for the string after it) */
        if (s->lookahead < MIN_LOOKAHEAD) {
            fill_window(s);
            if (s->lookahead < MIN_LOOKAHEAD && flush == Z_NO_FLUSH)
                return 1;
            if (s->lookahead == 0)
                break;                          /* flush the current block */
        }

        /* insert the string window[strstart .. strstart+2] in the
           dictionary, the head of its chain in hash_head */
        if (s->lookahead >= MIN_MATCH) {
            INSERT_STRING(s, s->strstart, hash_head);
        }

        /* find the longest match, discarding those <= prev_length */
        if (hash_head != NIL && s->strstart - hash_head <= MAX_DIST(s)) {
            if (s->strategy != Z_HUFFMAN_ONLY)
                s->match_length = longest_match(s, hash_head);
        }
        if (s->match_length >= MIN_MATCH) {
            bflush = _tr_tally(s, s->strstart - s->match_start, s->match_length - MIN_MATCH);
            s->lookahead -= s->match_length;

            /* insert the new strings only if the match is short */
            if (s->match_length <= s->max_lazy_match && s->lookahead >= MIN_MATCH) {
                s->match_length--;              /* the string at strstart is in already */
                do {
                    s->strstart++;
                    INSERT_STRING(s, s->strstart, hash_head);
                } while (--s->match_length != 0);
                s->strstart++;
            } else {
                s->strstart += s->match_length;
                s->match_length = 0;
                s->ins_h = s->window[s->strstart];
                UPDATE_HASH(s, s->ins_h, s->window[s->strstart + 1]);
            }
        } else {
            /* no match: a literal */
            bflush = _tr_tally(s, 0, s->window[s->strstart]);
            s->lookahead--;
            s->strstart++;
        }
        if (bflush)
            FLUSH_BLOCK(s, 0);
    }
    FLUSH_BLOCK(s, flush == Z_FINISH);
    return 0;
}
#endif

/* 0x00346e90 (1152 B) levels 4-9: lazy evaluation - a match is taken only
   if the next position has no better one. 1: more input or output
   needed */
#if defined(__MWERKS__) && !defined(ZLIB_C)
/* (the other toolchain's instructions, transcribed: see the note at the top of
   the file; the reconstructed C is under #else) */
#pragma push
#pragma peephole off
#pragma global_optimizer off
static asm int deflate_slow(deflate_state *s, int flush)
{
    .set noreorder
    addiu sp, sp, -80
    sq ra, 64(sp)
    sq s3, 48(sp)
    sq s2, 32(sp)
    sq s1, 16(sp)
    sq s0, 0(sp)
    paddub s3, a0, zero
    paddub s2, a1, zero
    paddub s0, zero, zero
L_346eb4:
    lw v0, 116(s3)
    sltiu at, v0, 262
    beq at, zero, L_346ef8
    paddub a0, s3, zero
    jal fill_window
    nop
    lw v0, 116(s3)
    sltiu at, v0, 262
    beq at, zero, L_346eec
    nop
    bne s2, zero, L_346eec
    nop
    beq zero, zero, L_3472f4
    addiu v0, zero, 1
L_346eec:
    beq v0, zero, L_347270
    nop
    .word 0x00000000  /* nop */
L_346ef8:
    lw v0, 116(s3)
    sltiu v0, v0, 3
    bne v0, zero, L_346f80
    nop
    lw a2, 44(s3)
    lw a1, 108(s3)
    lw a0, 64(s3)
    lw v1, 80(s3)
    lw v0, 76(s3)
    addu a1, a2, a1
    lbu a1, 2(a1)
    sllv v1, a0, v1
    xor v1, v1, a1
    and v0, v0, v1
    sw v0, 64(s3)
    lw a2, 64(s3)
    lw a1, 60(s3)
    lw a0, 108(s3)
    lw v1, 40(s3)
    lw v0, 56(s3)
    sll a2, a2, 0x1
    addu a1, a1, a2
    lhu s0, 0(a1)
    and v1, a0, v1
    sll v1, v1, 0x1
    addu v0, v0, v1
    sh s0, 0(v0)
    lw v1, 64(s3)
    lw v0, 60(s3)
    lhu a0, 108(s3)
    sll v1, v1, 0x1
    addu v0, v0, v1
    sh a0, 0(v0)
    .word 0x00000000  /* nop */
L_346f80:
    lw v0, 96(s3)
    addiu a0, zero, 2
    sw v0, 120(s3)
    lw v0, 112(s3)
    sw v0, 100(s3)
    beq s0, zero, L_347038
    sw a0, 96(s3)
    lw v1, 120(s3)
    lw v0, 128(s3)
    sltu at, v1, v0
    beq at, zero, L_347038
    nop
    lw v1, 108(s3)
    lw v0, 32(s3)
    subu v1, v1, s0
    addiu v0, v0, -262
    sltu at, v0, v1
    bne at, zero, L_347038
    nop
    lw v0, 136(s3)
    beq v0, a0, L_346fe8
    paddub a0, s3, zero
    jal longest_match
    paddub a1, s0, zero
    sw v0, 96(s3)
    .word 0x00000000  /* nop */
L_346fe8:
    lw a0, 96(s3)
    sltiu at, a0, 6
    beq at, zero, L_347038
    nop
    lw v1, 136(s3)
    addiu v0, zero, 1
    beq v1, v0, L_347034
    addiu v0, zero, 2
    addiu v0, zero, 3
    bne a0, v0, L_347038
    nop
    lw v1, 108(s3)
    lw v0, 112(s3)
    subu v0, v1, v0
    sltiu at, v0, 4097
    bne at, zero, L_347038
    nop
    .word 0x00000000  /* nop */
    addiu v0, zero, 2
L_347034:
    sw v0, 96(s3)
L_347038:
    lw v1, 120(s3)
    sltiu v0, v1, 3
    bne v0, zero, L_3471ac
    nop
    lw v0, 96(s3)
    sltu at, v1, v0
    bne at, zero, L_3471ac
    nop
    lw a3, 108(s3)
    lw a1, 116(s3)
    lw v0, 100(s3)
    addiu a2, v1, -3
    paddub a0, s3, zero
    addiu v1, a3, -1
    addu a3, a3, a1
    subu a1, v1, v0
    jal _tr_tally
    addiu s1, a3, -3
    lw a0, 120(s3)
    lw v1, 116(s3)
    addiu a0, a0, -1
    subu v1, v1, a0
    sw v1, 116(s3)
    lw v1, 120(s3)
    addiu v1, v1, -2
    sw v1, 120(s3)
L_3470a0:
    lw v1, 108(s3)
    addiu v1, v1, 1
    sltu at, s1, v1
    bne at, zero, L_347128
    sw v1, 108(s3)
    lw a3, 44(s3)
    lw a2, 108(s3)
    lw a1, 64(s3)
    lw a0, 80(s3)
    lw v1, 76(s3)
    addu a2, a3, a2
    lbu a2, 2(a2)
    sllv a0, a1, a0
    xor a0, a0, a2
    and v1, v1, a0
    sw v1, 64(s3)
    lw a3, 64(s3)
    lw a2, 60(s3)
    lw a1, 108(s3)
    lw a0, 40(s3)
    lw v1, 56(s3)
    sll a3, a3, 0x1
    addu a2, a2, a3
    lhu s0, 0(a2)
    and a0, a1, a0
    sll a0, a0, 0x1
    addu v1, v1, a0
    sh s0, 0(v1)
    lw a0, 64(s3)
    lw v1, 60(s3)
    lhu a1, 108(s3)
    sll a0, a0, 0x1
    addu v1, v1, a0
    sh a1, 0(v1)
L_347128:
    lw v1, 120(s3)
    addiu v1, v1, -1
    bne v1, zero, L_3470a0
    sw v1, 120(s3)
    sw zero, 104(s3)
    addiu v1, zero, 2
    sw v1, 96(s3)
    lw v1, 108(s3)
    addiu v1, v1, 1
    beq v0, zero, L_346eb4
    sw v1, 108(s3)
    ld a2, 88(s3)
    bltz a2, L_347170
    paddub a1, zero, zero
    lw v0, 44(s3)
    dsll32 v1, a2, 0x0
    dsra32 v1, v1, 0x0
    addu a1, v0, v1
L_347170:
    lwu v0, 108(s3)
    paddub a0, s3, zero
    paddub a3, zero, zero
    jal _tr_flush_block
    dsubu a2, v0, a2
    lwu v0, 108(s3)
    sd v0, 88(s3)
    jal flush_pending
    lw a0, 0(s3)
    .word 0x8e620000  /* lw v0, 0(s3) */
    lw v0, 20(v0)
    bne v0, zero, L_346eb4
    addiu v0, zero, 1
    beq zero, zero, L_3472f8
    lq ra, 64(sp)
L_3471ac:
    lw v0, 104(s3)
    beq v0, zero, L_347250
    addiu v0, zero, 1
    lw v1, 44(s3)
    lw v0, 108(s3)
    paddub a0, s3, zero
    addu v0, v1, v0
    lbu a2, -1(v0)
    jal _tr_tally
    paddub a1, zero, zero
    beq v0, zero, L_347220
    nop
    ld a2, 88(s3)
    bltz a2, L_3471f8
    paddub a1, zero, zero
    lw v0, 44(s3)
    dsll32 v1, a2, 0x0
    dsra32 v1, v1, 0x0
    addu a1, v0, v1
L_3471f8:
    lwu v0, 108(s3)
    paddub a0, s3, zero
    paddub a3, zero, zero
    jal _tr_flush_block
    dsubu a2, v0, a2
    lwu v0, 108(s3)
    sd v0, 88(s3)
    jal flush_pending
    lw a0, 0(s3)
    .word 0x00000000  /* nop */
L_347220:
    lw v0, 108(s3)
    addiu v0, v0, 1
    sw v0, 108(s3)
    lw v0, 116(s3)
    addiu v0, v0, -1
    sw v0, 116(s3)
    lw v0, 0(s3)
    lw v0, 20(v0)
    bne v0, zero, L_346eb4
    addiu v0, zero, 1
    beq zero, zero, L_3472f4
    nop
L_347250:
    sw v0, 104(s3)
    lw v0, 108(s3)
    addiu v0, v0, 1
    sw v0, 108(s3)
    lw v0, 116(s3)
    addiu v0, v0, -1
    beq zero, zero, L_346eb4
    sw v0, 116(s3)
L_347270:
    lw v0, 104(s3)
    beq v0, zero, L_34729c
    nop
    lw v1, 44(s3)
    lw v0, 108(s3)
    paddub a0, s3, zero
    addu v0, v0, v1
    lbu a2, -1(v0)
    jal _tr_tally
    paddub a1, zero, zero
    sw zero, 104(s3)
L_34729c:
    ld a2, 88(s3)
    bltz a2, L_3472b8
    paddub a1, zero, zero
    lw v0, 44(s3)
    dsll32 v1, a2, 0x0
    dsra32 v1, v1, 0x0
    addu a1, v0, v1
L_3472b8:
    xori v0, s2, 0x4
    sltiu a3, v0, 1
    lwu v0, 108(s3)
    paddub a0, s3, zero
    jal _tr_flush_block
    dsubu a2, v0, a2
    lwu v0, 108(s3)
    sd v0, 88(s3)
    jal flush_pending
    lw a0, 0(s3)
    .word 0x8e620000  /* lw v0, 0(s3) */
    lw v0, 20(v0)
    bne v0, zero, L_3472f4
    paddub v0, zero, zero
    addiu v0, zero, 1
L_3472f4:
    lq ra, 64(sp)
L_3472f8:
    lq s3, 48(sp)
    lq s2, 32(sp)
    lq s1, 16(sp)
    lq s0, 0(sp)
    jr ra
    addiu sp, sp, 80
}
#pragma pop
#else
static int deflate_slow(deflate_state *s, int flush)
{
    IPos hash_head = NIL;                       /* head of hash chain */
    int bflush;                                 /* the current block must be flushed */

    for (;;) {
        if (s->lookahead < MIN_LOOKAHEAD) {
            fill_window(s);
            if (s->lookahead < MIN_LOOKAHEAD && flush == Z_NO_FLUSH)
                return 1;
            if (s->lookahead == 0)
                break;                          /* flush the current block */
        }

        if (s->lookahead >= MIN_MATCH) {
            INSERT_STRING(s, s->strstart, hash_head);
        }

        /* find the longest match, discarding those <= prev_length */
        s->prev_length = s->match_length, s->prev_match = s->match_start;
        s->match_length = MIN_MATCH - 1;

        if (hash_head != NIL && s->prev_length < s->max_lazy_match &&
            s->strstart - hash_head <= MAX_DIST(s)) {
            if (s->strategy != Z_HUFFMAN_ONLY)
                s->match_length = longest_match(s, hash_head);
            if (s->match_length <= 5 &&
                (s->strategy == Z_FILTERED ||
                 (s->match_length == MIN_MATCH && s->strstart - s->match_start > TOO_FAR))) {
                /* a short match too far back: not worth it */
                s->match_length = MIN_MATCH - 1;
            }
        }

        /* the previous match was better: output it */
        if (s->prev_length >= MIN_MATCH && s->match_length <= s->prev_length) {
            uInt max_insert = s->strstart + s->lookahead - MIN_MATCH;

            bflush = _tr_tally(s, s->strstart - 1 - s->prev_match, s->prev_length - MIN_MATCH);

            /* insert the strings of the match (not beyond max_insert) */
            s->lookahead -= s->prev_length - 1;
            s->prev_length -= 2;
            do {
                if (++s->strstart <= max_insert) {
                    INSERT_STRING(s, s->strstart, hash_head);
                }
            } while (--s->prev_length != 0);
            s->match_available = 0;
            s->match_length = MIN_MATCH - 1;
            s->strstart++;

            if (bflush)
                FLUSH_BLOCK(s, 0);
        } else if (s->match_available) {
            /* no better match: the previous character as a literal */
            if (_tr_tally(s, 0, s->window[s->strstart - 1])) {
                FLUSH_BLOCK_ONLY(s, 0);
            }
            s->strstart++;
            s->lookahead--;
            if (s->strm->avail_out == 0)
                return 1;
        } else {
            /* nothing yet: wait for the next step */
            s->match_available = 1;
            s->strstart++;
            s->lookahead--;
        }
    }
    if (s->match_available) {
        _tr_tally(s, 0, s->window[s->strstart - 1]);
        s->match_available = 0;
    }
    FLUSH_BLOCK(s, flush == Z_FINISH);
    return 0;
}
#endif

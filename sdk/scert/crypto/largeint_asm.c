// cc: 2.96 -O1 -G0 -fno-delayed-branch -fcall-used-16 -fcall-used-17 -fcall-used-18 -fcall-used-20 -fcall-used-21 -fcall-used-22 -fcall-used-23
/* The inner loops of LargeInt: 64-bit sums and products. The original has them in assembly, as the code shows: the leaf functions
   save a0-a2, v1, t0 and t1 with sq, which a C function may change freely, one of them in the other order; nearly every delay slot
   is a nop although the loops keep their values in registers; there are branches to the next instruction, two with the first
   instruction of a loop in their slot, `bnel` with an empty slot, and `or x,y,zero` for a move, where the compiler writes daddu; lintMul keeps t9 over
   calls. Of the functions here the four comparisons (lintGreater to lintGreaterEqual) are C with some operations of eeasm.h. The others are still
   assembly in the form of C, nearly instruction by instruction, with loops where the compiler makes the same code of them. REG(n) binds a
   variable to the original's register, and the operations are instructions which no compiler writes; only those are left without
   which the code changes. What they do is easier to read in the plain C versions.
   The flags -fno-delayed-branch (empty delay slots), -fcall-used-16 to -18 and -fcall-used-20 to -23 (the function saves those registers
   itself, or not at all) are chosen by us to keep the order of the instructions. They are not known to be flags of the original.
   With -DSDK_PORTABLE the plain C versions are used. */
#include "lint.h"

#ifdef SDK_PORTABLE

typedef unsigned long long u64;

/* the words of the lowest `bits` bits */
#define WORDS_OF(bits) (((bits) + 31) >> 5)

/* 0x00381b20: position of the highest bit set + 1, 0 for 0 */
u32 lintGetBits(const LargeInt *n)
{
    u32 bits = 1024;
    u32 mask;
    int i;

    for (i = 31; i >= 0; i--) {
        if (n->d[i] != 0) {
            for (mask = 0x80000000; n->d[i] < mask; mask >>= 1) bits--;
            break;
        }
        bits -= 32;
    }
    return bits;
}

/* < 0, 0 or > 0 as a < b, a == b or a > b, looking at the lowest `words` words */
static int compareWords(const u32 *a, const u32 *b, u32 words)
{
    while (words > 0) {
        words--;
        if (a[words] != b[words]) return a[words] > b[words] ? 1 : -1;
    }
    return 0;
}

/* 0x00381bb0 */
int lintGreater(const LargeInt *a, const LargeInt *b) { return compareWords(a->d, b->d, 32) > 0; }

/* 0x00381c24 */
int lintLess(const LargeInt *a, const LargeInt *b) { return compareWords(a->d, b->d, 32) < 0; }

/* 0x00381c98 */
int lintLessEqual(const LargeInt *a, const LargeInt *b) { return compareWords(a->d, b->d, 32) <= 0; }

/* 0x00381d18 */
int lintGreaterEqual(const LargeInt *a, const LargeInt *b) { return compareWords(a->d, b->d, 32) >= 0; }

/* d >>= bits, where d has `count` words; bits / 32 < count */
static void shiftRightWords(u32 *d, u32 count, u32 bits)
{
    u32 skip = bits >> 5;
    u32 i;

    bits &= 31;
    for (i = 0; i + skip + 1 < count; i++) d[i] = (u32)((((u64)d[i + skip + 1] << 32) | d[i + skip]) >> bits);
    d[i] = d[i + skip] >> bits;
    for (i++; i < count; i++) d[i] = 0;
}

/* 0x00381d98: n >>= bits, bits < 1024 (the assembly leaves the number for more) */
void lintShiftRight(LargeInt *n, u32 bits)
{
    shiftRightWords(n->d, 32, bits);
}

/* 0x00381ed0: n <<= bits, bits < 1024 (the assembly leaves the number for more). The words above the highest one which gets
   something are not written: they are 0 already, unless the shift pushes set bits out of the number; then they stay. */
void lintShiftLeft(LargeInt *n, u32 bits)
{
    u32 skip = bits >> 5;
    u32 i = 31;

    bits &= 31;
    while (i > skip && n->d[i - skip] == 0) i--;
    if (n->d[i - skip] == 0) i = 31;            /* nothing stays: all words become 0 */
    else if (i < 31) i++;                       /* bits of the highest word go into the next one */
    for (; i > skip; i--) n->d[i] = (u32)(((((u64)n->d[i - skip] << 32) | n->d[i - skip - 1]) << bits) >> 32);
    n->d[i] = n->d[i - skip] << bits;
    while (i > 0) n->d[--i] = 0;
}

static void addWords(u32 *a, const u32 *b, u32 words)
{
    u64 sum = 0;
    u32 i;

    for (i = 0; i < words; i++) {
        sum += (u64)a[i] + b[i];
        a[i] = (u32)sum;
        sum >>= 32;
    }
}

static void subWords(u32 *a, const u32 *b, u32 words)
{
    u32 borrow = 0;
    u64 difference;
    u32 i;

    for (i = 0; i < words; i++) {
        difference = (u64)a[i] - b[i] - borrow;
        a[i] = (u32)difference;
        borrow = (u32)(difference >> 32) & 1;
    }
}

/* 0x0038201c: a += b */
void lintAddTo(LargeInt *a, const LargeInt *b) { addWords(a->d, b->d, 32); }

/* 0x003820a0: a += b, only the words 0 .. bits / 32 (bits < 0xffffffe0: from there on the assembly does nothing) */
void lintAddToBits(LargeInt *a, const LargeInt *b, u32 bits) { addWords(a->d, b->d, bits < 1024 ? (bits >> 5) + 1 : 32); }

/* 0x0038213c: a -= b */
void lintSubFrom(LargeInt *a, const LargeInt *b) { subWords(a->d, b->d, 32); }

/* 0x003821c0: a -= b, only the words 0 .. bits / 32 (the same limit) */
void lintSubFromBits(LargeInt *a, const LargeInt *b, u32 bits) { subWords(a->d, b->d, bits < 1024 ? (bits >> 5) + 1 : 32); }

/* t >>= bits for lintModBy, which gives a number of new_bits bits. As the assembly it looks only at the words of the new
   length and one more: after a subtraction which clears more than 32 bits at once the top of t is lost. Then the remainder can
   be wrong, or t is 0 in the words which are compared and lintModBy never returns; both only with made-up numbers, as
   (2^1024 - 1) % (2^32 + 1). For a shift by even more words, where the assembly runs over the end of t, all are shifted. */
static void modShift(LargeInt *t, u32 new_bits, u32 bits)
{
    u32 count = WORDS_OF(new_bits);

    if (count < 32) count++;
    if ((bits >> 5) >= count) count = 32;
    shiftRightWords(t->d, count, bits);
}

/* 0x0038225c: a %= m, m != 0 */
void lintModBy(LargeInt *a, const LargeInt *m)
{
    LargeInt t = *m;                    /* m << (t_bits - m_bits) */
    u32 a_bits = lintGetBits(a);
    u32 m_bits = lintGetBits(m);
    u32 t_bits = m_bits;

    if (a_bits > m_bits) {
        lintShiftLeft(&t, a_bits - m_bits);
        t_bits = a_bits;
    }
    while (a_bits >= m_bits) {
        if (a_bits < t_bits) {
            modShift(&t, a_bits, t_bits - a_bits);
            t_bits = a_bits;
        }
        if (compareWords(a->d, t.d, WORDS_OF(a_bits)) >= 0) {
            subWords(a->d, t.d, WORDS_OF(a_bits));
            a_bits = lintGetBits(a);
        } else {
            if (t_bits <= m_bits) return;
            t_bits--;
            modShift(&t, t_bits, 1);
        }
    }
}

/* The work space of the multiplication: the low and the high words of a row of products, and the sum of the rows. One array,
   because the assembly lets a product of more than 1024 bits run from one part into the next: the result is then not
   a * b modulo 2^1024 but what this gives. Also if a has 32 words the last row clears sum[0]. */
typedef struct { u32 w[96]; } Products;
#define LOW 0
#define HIGH 32
#define SUM 64

static void multiply(Products *p, const LargeInt *a, const LargeInt *b)
{
    u32 a_bits = lintGetBits(a);
    u32 b_bits = lintGetBits(b);
    u32 count = ((a_bits + b_bits) >> 5) + 1;
    u32 i, j;
    u64 x;

    if (count >= 32) count = 32;
    for (i = 0; i < 96; i++) p->w[i] = 0;
    for (i = 0; i < WORDS_OF(a_bits); i++) {
        for (j = 0; j < WORDS_OF(b_bits); j++) {
            x = (u64)a->d[i] * b->d[j];
            p->w[LOW + i + j] = (u32)x;
            p->w[HIGH + i + j + 1] = (u32)(x >> 32);
        }
        x = 0;
        for (j = 0; j < count; j++) {
            x += (u64)p->w[SUM + j] + p->w[LOW + j] + p->w[HIGH + j];
            p->w[SUM + j] = (u32)x;
            x >>= 32;
        }
        p->w[LOW + i] = 0;
        p->w[HIGH + i + 1] = 0;
    }
}

/* 0x00382688: out = a * b, for a product of less than 1024 bits */
void lintMul(LargeInt *out, const LargeInt *a, const LargeInt *b)
{
    Products p;

    multiply(&p, a, b);
    *out = *(LargeInt *)&p.w[SUM];
}

/* 0x00382850: out = a * b % m, for a product of less than 1024 bits */
void lintMulMod(LargeInt *out, const LargeInt *a, const LargeInt *b, const LargeInt *m)
{
    Products p;

    multiply(&p, a, b);
    lintModBy((LargeInt *)&p.w[SUM], m);
    *out = *(LargeInt *)&p.w[SUM];
}

#else

#include "../../include/eeasm.h"

typedef unsigned long u64;

#define QUAD_AT(a) (*(Quad *)(a))

extern void lintSet(LargeInt *n, u32 value); /* 0x0037faa0 */

/* 0x00381b20 (144 B) instruction by instruction: position of the highest bit set + 1, 0 for 0 */
u32 lintGetBits(const LargeInt *n)
{
    int bits;
    register int below REG(3), left REG(9), mask REG(8);
    u32 word;
    register u32 *from REG(10);
    volatile Quad saved[4];

    word = (u32)n;
    /* every register is kept, also those which a C function may use freely */
    save(10, saved[3]);
    save(9, saved[2]);
    save(8, saved[1]);
    save(3, saved[0]);
    /* 32 words, from the highest one down */
    bits = 1024;
    left = 32;
    from = (u32 *)(word + 124);
    goto bits_check;
    do {
        lwu(word, *from);
        from--;
        if (word == 0) {
            /* a word of zeros counts 32 bits less */
            bits -= 32;
        } else {
            /* mask = 0x80000000 */
            mask = 1;
            dsll(mask, mask, 31);
            /* and a zero bit above the first one counts 1 less */
            do {
                below = word < mask;
                if (below == 0) goto bits_done;
                mask = (u32)mask >> 1;
                bits--;
            } while (mask != 0);
        }
        left--;
bits_check:
    } while (left != 0);
bits_done:
    restore(3, saved[0]);
    restore(8, saved[1]);
    restore(9, saved[2]);
    restore(10, saved[3]);
    return bits;
}

/* 0x00381bb0 (116 B) a > b */
int lintGreater(const LargeInt *a, const LargeInt *b)
{
    int result, left;
    register u32 wa REG(8), wb REG(9);
    u32 *pb, *pa;
    volatile Quad saved[3];

    /* every register is kept */
    save(3, saved[0]);
    save(8, saved[1]);
    save(9, saved[2]);
    /* 32 words, from the highest one down */
    left = 32;
    pa = (u32 *)&a->d[31];
    pb = (u32 *)&b->d[31];
    jump_to_next();
    /* result = this word of a > that of b: 1 ends it */
    do {
        lwu(wa, *pa);
        lwu(wb, *pb);
        left--;
        result = wb < wa;
        pa--;
        if (result > 0) goto gt_done;
        /* a smaller word: 0; equal words: go on */
        result = wa < wb;
        pb--;
        if (result > 0) break;
    } while (left > 0);
    /* smaller, or all words are equal */
    copy(result, 0);
gt_done:
    restore(9, saved[2]);
    restore(8, saved[1]);
    restore(3, saved[0]);
    return result;
}

/* 0x00381c24 (116 B) a < b */
int lintLess(const LargeInt *a, const LargeInt *b)
{
    int result, left;
    register u32 wa REG(8), wb REG(9);
    u32 *pb, *pa;
    volatile Quad saved[3];

    /* every register is kept */
    save(3, saved[0]);
    save(8, saved[1]);
    save(9, saved[2]);
    /* 32 words, from the highest one down */
    left = 32;
    pa = (u32 *)&a->d[31];
    pb = (u32 *)&b->d[31];
    goto lt_check;
    /* result = this word of a < that of b: 1 ends it */
    do {
        lwu(wa, *pa);
        lwu(wb, *pb);
        left--;
        result = wa < wb;
        pa--;
        if (result > 0) goto lt_done;
        /* a larger word: 0; equal words: go on */
        result = wb < wa;
        pb--;
        if (result > 0) break;
lt_check:
    } while (left > 0);
    /* larger, or all words are equal */
    copy(result, 0);
lt_done:
    restore(9, saved[2]);
    restore(8, saved[1]);
    restore(3, saved[0]);
    return result;
}

/* 0x00381c98 (128 B) a <= b */
int lintLessEqual(const LargeInt *a, const LargeInt *b)
{
    int result, left;
    register u32 wa REG(8), wb REG(9);
    u32 *pb, *pa;
    volatile Quad saved[3];

    /* every register is kept */
    save(3, saved[0]);
    save(8, saved[1]);
    save(9, saved[2]);
    /* 32 words, from the highest one down */
    left = 32;
    pa = (u32 *)&a->d[31];
    pb = (u32 *)&b->d[31];
    jump_to_next();
    /* result = this word of a < that of b: 1 ends it */
    do {
        lwu(wa, *pa);
        lwu(wb, *pb);
        left--;
        result = wa < wb;
        pa--;
        if (result > 0) goto le_done;
        /* a larger word: 0; equal words: go on */
        result = wb < wa;
        pb--;
        if (result > 0) goto le_no;
    } while (left > 0);
    /* all words are equal */
    set1(result);
    goto le_done;
le_no:
    copy(result, 0);
le_done:
    restore(9, saved[2]);
    restore(8, saved[1]);
    restore(3, saved[0]);
    return result;
}

/* 0x00381d18 (128 B) a >= b */
int lintGreaterEqual(const LargeInt *a, const LargeInt *b)
{
    int result, left;
    register u32 wa REG(8), wb REG(9);
    u32 *pb, *pa;
    volatile Quad saved[3];

    /* every register is kept */
    save(3, saved[0]);
    save(8, saved[1]);
    save(9, saved[2]);
    /* 32 words, from the highest one down */
    left = 32;
    pa = (u32 *)&a->d[31];
    pb = (u32 *)&b->d[31];
    jump_to_next();
    /* result = this word of a > that of b: 1 ends it */
    do {
        lwu(wa, *pa);
        lwu(wb, *pb);
        left--;
        result = wb < wa;
        pa--;
        if (result > 0) goto ge_done;
        /* a smaller word: 0; equal words: go on */
        result = wa < wb;
        pb--;
        if (result > 0) goto ge_no;
    } while (left > 0);
    /* all words are equal */
    set1(result);
    goto ge_done;
ge_no:
    copy(result, 0);
ge_done:
    restore(9, saved[2]);
    restore(8, saved[1]);
    restore(3, saved[0]);
    return result;
}

/* 0x00381d98 (312 B) instruction by instruction: n >>= bits, bits < 1024 */
void lintShiftRight(LargeInt *n, u32 bits)
{
    u64 skip, tmp;
    register u64 word REG(6), part REG(7);
    register int shift REG(8), back REG(9), left REG(16);
    register u32 *to REG(17), *from REG(18);
    volatile Quad saved[9];

    tmp = (long)n;
    skip = (int)bits;
    save(4, saved[0]);
    save(5, saved[1]);
    save(6, saved[2]);
    save(7, saved[3]);
    save(8, saved[4]);
    save(9, saved[5]);
    save(16, saved[6]);
    save(17, saved[7]);
    save(18, saved[8]);
    /* to = n; skip = 4 * (bits / 32); shift = bits % 32 */
    copy(to, tmp);
    copy(tmp, skip);
    copy(skip, tmp);
    tmp <<= (32 + 27);
    skip >>= 5;
    dsrl32(tmp, tmp, 27);
    skip <<= 2;
    copy(shift, tmp);
    /* back = 32 - shift; from = n + skip; the lowest word which stays */
    back = 32;
    dsubu(back, back, shift);
    daddu(from, to, skip);
    skip >>= 2;
    word = *from;
    /* search the highest word which is not 0, down to skip */
    li(left, 32);
    nop();
    dsll(tmp, left, 2);
    nop();
    addu(to, to, tmp);
shr_top:
    to--;
    tmp = *to;
    if (tmp == 0) {
        left--;
        likely_ne(left, skip, shr_top);
        to++;
        left++;
    }
    /* to = n again: left = the words from skip up to that one, without the first */
    restore(17, saved[0]);
    from++;
    left--;
    goto shr_check;
    /* word >> shift | next word << back */
    do {
        tmp = *from;
        copy(part, word);
        copy(word, tmp);
        part >>= shift;
        tmp <<= back;
        left--;
        tmp |= part;
        from++;
        sw(tmp, *to);
        to++;
shr_check:
    } while (left != skip);
    /* the last one: nothing comes in */
    word >>= shift;
    sw(word, *to);
    copy(tmp, 0);
    /* and zeros above it, left (= skip) words */
    goto shr_cleared;
    do {
        to++;
        left--;
        sw(tmp, *to);
        nop();
shr_cleared:
    } while (left != 0);
    restore(18, saved[8]);
    restore(17, saved[7]);
    restore(16, saved[6]);
    restore(9, saved[5]);
    restore(8, saved[4]);
    restore(7, saved[3]);
    restore(6, saved[2]);
    restore(5, saved[1]);
    restore(4, saved[0]);
}

/* 0x00381ed0 (332 B) instruction by instruction: n <<= bits, bits < 1024 */
void lintShiftLeft(LargeInt *n, u32 bits)
{
    register int last REG(1), shift REG(8), back REG(9), left REG(16);
    u64 skip, tmp;
    register u64 word REG(6), part REG(7);
    register u32 *to REG(17), *from REG(18);
    volatile Quad saved[9];

    tmp = (u64)n;
    skip = (int)bits;
    save(4, saved[0]);
    save(5, saved[1]);
    save(6, saved[2]);
    save(7, saved[3]);
    save(8, saved[4]);
    save(9, saved[5]);
    save(16, saved[6]);
    save(17, saved[7]);
    save(18, saved[8]);
    /* to = n; skip = 4 * (bits / 32); shift = bits % 32 */
    copy(to, tmp);
    copy(tmp, skip);
    copy(skip, tmp);
    tmp <<= (32 + 27);
    skip >>= 5;
    dsrl32(tmp, tmp, 27);
    skip <<= 2;
    copy(shift, tmp);
    /* back = 32 - shift; to = the end of n; from = to - skip */
    left = 32;
    back = 32;
    dsll(left, left, 2);
    dsubu(back, back, shift);
    daddu(to, to, left);
    dsrl(left, left, 2);
    dsubu(from, to, skip);
    skip >>= 2;
    /* search the highest word which is not 0, among those which stay */
shl_top:
    from--;
    left--;
    word = *from;
    if (word == 0) {
        likely_ne(left, skip, shl_top);
        goto shl_last;
    }
    /* unless it goes to the top word, start one higher: bits of it go there */
    last = 31;
    if (left != last) {
        from++;
        left++;
        word = *from;
    }
    /* to = from + skip + 1 */
    dsll(to, skip, 2);
    to = (u32 *)((int)to + (int)from);
    to++;
    goto shl_check;
    /* word << shift | next word >> back, downwards */
    do {
        from--;
        to--;
        tmp = *from;
        copy(part, word);
        copy(word, tmp);
        part <<= shift;
        tmp >>= back;
        left--;
        tmp |= part;
        sw(tmp, *to);
shl_check:
    } while (left != skip);
    /* the lowest one: nothing comes in */
shl_last:
    to--;
    word <<= shift;
    sw(word, *to);
    /* and zeros below it, left (= skip) words */
    copy(tmp, 0);
    goto shl_cleared;
    do {
        to--;
        left--;
        sw(tmp, *to);
        nop();
shl_cleared:
    } while (left != 0);
    restore(18, saved[8]);
    restore(17, saved[7]);
    restore(16, saved[6]);
    restore(9, saved[5]);
    restore(8, saved[4]);
    restore(7, saved[3]);
    restore(6, saved[2]);
    restore(5, saved[1]);
    restore(4, saved[0]);
}

/* 0x0038201c (132 B) instruction by instruction: a += b */
void lintAddTo(LargeInt *a, const LargeInt *b)
{
    register int left REG(20);
    u64 sum, wa;
    register u64 wb REG(6);
    register u32 *pa REG(21), *pb REG(22);
    volatile Quad saved[6];

    sum = (u64)a;
    wa = (u64)b;
    /* every register is kept */
    save(4, saved[0]);
    save(5, saved[1]);
    save(6, saved[2]);
    save(20, saved[3]);
    save(21, saved[4]);
    save(22, saved[5]);
    /* 32 words, from the lowest one up */
    left = 32;
    copy(pa, sum);
    copy(pb, wa);
    copy(sum, 0);
    goto add_check;
    /* the sum in 64 bits; what is above bit 31 (dsrl) is the carry */
    do {
        wa = *pa;
        wb = *pb;
        left--;
        sum += wa;
        pa++;
        sum += wb;
        pb++;
        sw(sum, pa[-1]);
        sum >>= 32;
add_check:
    } while (left != 0);
    restore(22, saved[5]);
    restore(21, saved[4]);
    restore(20, saved[3]);
    restore(6, saved[2]);
    restore(5, saved[1]);
    restore(4, saved[0]);
}

/* 0x003820a0 (156 B) instruction by instruction: a += b, only the words 0 .. bits / 32 */
void lintAddToBits(LargeInt *a, const LargeInt *b, u32 bits)
{
    int result;
    register int left REG(20);
    u64 sum, wa;
    register u64 wb REG(6);
    register u32 *pa REG(21), *pb REG(22);
    volatile Quad saved[6];

    sum = (u64)a;
    wa = (u64)b;
    /* every register is kept */
    save(4, saved[0]);
    save(5, saved[1]);
    save(6, saved[2]);
    save(20, saved[3]);
    save(21, saved[4]);
    save(22, saved[5]);
    /* left = bits / 32 + 1, 32 at most */
    copy(left, bits);
    copy(pa, sum);
    dsrl(left, left, 5);
    copy(pb, wa);
    left++;
    copy(sum, 0);
    result = (u32)left < 32;
    if (result == 0) left = 32;
    goto addbits_check;
    /* the sum in 64 bits; what is above bit 31 (dsrl) is the carry */
    do {
        wa = *pa;
        wb = *pb;
        left--;
        sum += wa;
        pa++;
        sum += wb;
        pb++;
        sw(sum, pa[-1]);
        sum >>= 32;
addbits_check:
    } while (left != 0);
    restore(22, saved[5]);
    restore(21, saved[4]);
    restore(20, saved[3]);
    restore(6, saved[2]);
    restore(5, saved[1]);
    restore(4, saved[0]);
}

/* 0x0038213c (132 B) instruction by instruction: a -= b */
void lintSubFrom(LargeInt *a, const LargeInt *b)
{
    register int left REG(20);
    long diff, wa;
    register u64 wb REG(6);
    register u32 *pa REG(21), *pb REG(22);
    volatile Quad saved[6];

    diff = (u64)a;
    wa = (u64)b;
    /* every register is kept */
    save(4, saved[0]);
    save(5, saved[1]);
    save(6, saved[2]);
    save(20, saved[3]);
    save(21, saved[4]);
    save(22, saved[5]);
    /* 32 words, from the lowest one up */
    left = 32;
    copy(pa, diff);
    copy(pb, wa);
    copy(diff, 0);
    goto subtract_check;
    /* the difference in 64 bits; what is above bit 31 (0 or -1, dsra) is the borrow */
    do {
        wa = *pa;
        wb = *pb;
        left--;
        diff += wa;
        pa++;
        diff -= wb;
        pb++;
        sw(diff, pa[-1]);
        diff = (long)diff >> 32;
subtract_check:
    } while (left != 0);
    restore(22, saved[5]);
    restore(21, saved[4]);
    restore(20, saved[3]);
    restore(6, saved[2]);
    restore(5, saved[1]);
    restore(4, saved[0]);
}

/* 0x003821c0 (156 B) instruction by instruction: a -= b, only the words 0 .. bits / 32 */
void lintSubFromBits(LargeInt *a, const LargeInt *b, u32 bits)
{
    int result;
    register int left REG(20);
    long diff;
    u64 wa;
    register u64 wb REG(6);
    register u32 *pa REG(21), *pb REG(22);
    volatile Quad saved[6];

    diff = (u64)a;
    wa = (u64)b;
    /* every register is kept */
    save(4, saved[0]);
    save(5, saved[1]);
    save(6, saved[2]);
    save(20, saved[3]);
    save(21, saved[4]);
    save(22, saved[5]);
    /* left = bits / 32 + 1, 32 at most */
    copy(left, bits);
    copy(pa, diff);
    dsrl(left, left, 5);
    copy(pb, wa);
    left++;
    copy(diff, 0);
    result = (u32)left < 32;
    if (result == 0) left = 32;
    goto subbits_check;
    /* the difference in 64 bits; what is above bit 31 (0 or -1, dsra) is the borrow */
    do {
        wa = *pa;
        wb = *pb;
        left--;
        diff += wa;
        pa++;
        diff -= wb;
        pb++;
        sw(diff, pa[-1]);
        diff = (long)diff >> 32;
subbits_check:
    } while (left != 0);
    restore(22, saved[5]);
    restore(21, saved[4]);
    restore(20, saved[3]);
    restore(6, saved[2]);
    restore(5, saved[1]);
    restore(4, saved[0]);
}

/* 0x0038225c (1068 B) instruction by instruction: a %= m, by shifts and subtractions, m != 0 */
void lintModBy(LargeInt *a, const LargeInt *m)
{
    int result, words;
    register int other REG(3), a_bits REG(4), arg0 REG(4), t_bits REG(5), m_bits REG(6), new_bits REG(6);
    register int shift REG(8), back REG(9), left REG(16), count REG(20);
    register u64 skip REG(5), diff REG(4), tmp REG(4), wa REG(5), wb REG(6), word REG(6), part REG(7);
    register u32 num_word REG(8), t_word REG(9), *pa REG(4), *to REG(17), *from REG(18), *num REG(21);
    register u32 *mod REG(22), *sub REG(22), *copied REG(23);
    u32 *pt;
    register Quad q0 REG(4), q1 REG(5);
    volatile struct { u32 a_bits, t_bits, m_bits, num; Quad saved[11]; u32 t[32]; } frame;

    save(23, frame.saved[10]);
    save(22, frame.saved[9]);
    save(21, frame.saved[8]);
    save(20, frame.saved[7]);
    save(19, frame.saved[6]);
    save(18, frame.saved[5]);
    save(17, frame.saved[4]);
    save(16, frame.saved[3]);
    save(31, frame.saved[2]);
    /* frame: 0 A_BITS, 4 T_BITS, 8 M_BITS, 12 NUM (a), 192 t (= m << (T_BITS - M_BITS)) */
    copy(num, a);
    copy(mod, m);
    copied = (u32 *)frame.t;
    frame.num = (u32)num;
    /* t = m */
    words = 32;
    goto mod_copy_check;
    do {
        q0 = QUAD_AT(mod);
        q1 = QUAD_AT(mod + 4);
        words -= 8;
        mod += 8;
        QUAD_AT(copied) = q0;
        QUAD_AT(copied + 4) = q1;
        copied += 8;
mod_copy_check:
    } while (words != 0);
    /* s6 and s7 back to the start; A_BITS = lintGetBits(a) */
    mod -= 32;
    copied -= 32;
    copy(arg0, num);
    call_for(result, lintGetBits, arg0);
    frame.a_bits = result;
    /* T_BITS = M_BITS = lintGetBits(m) */
    copy(arg0, mod);
    call_for(result, lintGetBits, arg0);
    frame.t_bits = result;
    lwu(other, frame.a_bits);
    frame.m_bits = result;
    other = (u32)result < (u32)other;
    /* a not longer than m: t stays */
    if (other == 0) goto mod_again;
    lwu(other, frame.a_bits);
    copy(to, copied);
    /* t <<= A_BITS - M_BITS, of its lowest (A_BITS + 31) / 32 words, as in lintShiftLeft */
    result = other - result;
    copy(left, other);
    copy(tmp, result);
    left += 31;
    copy(skip, tmp);
    tmp <<= (32 + 27);
    dsrl(skip, skip, 5);
    tmp >>= (32 + 27);
    skip <<= 2;
    copy(shift, tmp);
    dsrl(left, left, 5);
    back = 32;
    dsll(left, left, 2);
    dsubu(back, back, shift);
    daddu(to, to, left);
    dsrl(left, left, 2);
    dsubu(from, to, skip);
    skip >>= 2;
    from--;
    left--;
    word = *from;
    goto mod_up_check;
    do {
        from--;
        to--;
        tmp = *from;
        copy(part, word);
        copy(word, tmp);
        part <<= shift;
        tmp >>= back;
        left--;
        tmp |= part;
        sw(tmp, *to);
mod_up_check:
    } while (left != skip);
    to--;
    word <<= shift;
    sw(word, *to);
    copy(tmp, 0);
    goto mod_up_cleared;
    do {
        to--;
        left--;
        sw(tmp, *to);
        nop();
mod_up_cleared:
    } while (left != 0);
    /* T_BITS = A_BITS */
    lwu(a_bits, frame.a_bits);
    frame.t_bits = a_bits;
    /* a shorter than m: ready */
mod_again:
    lwu(a_bits, frame.a_bits);
    lwu(t_bits, frame.t_bits);
    lwu(m_bits, frame.m_bits);
    other = (u32)a_bits < (u32)m_bits;
    if (other != 0) goto mod_done;
    /* a not shorter than t: compare */
    other = (u32)a_bits < (u32)t_bits;
    if (other == 0) goto mod_compare;
    /* t >>= T_BITS - A_BITS, T_BITS = A_BITS, as in lintShiftRight */
    lwu(a_bits, frame.a_bits);
    lwu(t_bits, frame.t_bits);
    frame.t_bits = a_bits;
    /* skip = T_BITS - A_BITS */
    skip = t_bits - a_bits;
    lwu(left, frame.t_bits);
    to = (u32 *)frame.t;
    /* only the words of the new length and one more (32 at most): this loses the top of t if the shift is longer than that */
    left += 31;
    copy(tmp, skip);
    dsrl(left, left, 5);
    tmp <<= (32 + 27);
    result = (u32)left < 32;
    dsrl(skip, skip, 5);
    left += result;
    tmp >>= (32 + 27);
    skip <<= 2;
    copy(shift, tmp);
    back = 32;
    dsubu(back, back, shift);
    daddu(from, to, skip);
    skip >>= 2;
    word = *from;
    from++;
    left--;
    goto mod_down_check;
    do {
        tmp = *from;
        copy(part, word);
        copy(word, tmp);
        part >>= shift;
        tmp <<= back;
        left--;
        tmp |= part;
        from++;
        sw(tmp, *to);
        to++;
mod_down_check:
    } while (left != skip);
    word >>= shift;
    sw(word, *to);
    copy(tmp, 0);
    goto mod_down_cleared;
    do {
        to++;
        left--;
        sw(tmp, *to);
        nop();
mod_down_cleared:
    } while (left != 0);
    /* compare a with t, from the highest word of a down */
mod_compare:
    lwu(words, frame.a_bits);
    lwu(pa, frame.num);
    words--;
    pt = (u32 *)frame.t;
    dsrl(words, words, 5);
    dsll(result, words, 2);
    words++;
    pa = (u32 *)((int)pa + (int)result);
    pt = (u32 *)((int)pt + (int)result);
    goto mod_cmp_check;
    /* a larger: subtract */
    do {
        lwu(num_word, *pa);
        lwu(t_word, *pt);
        words--;
        result = t_word < num_word;
        pa--;
        if (result > 0) goto mod_subtract;
        result = num_word < t_word;
        pt--;
        if (result > 0) goto mod_smaller;
mod_cmp_check:
    } while (words > 0);
    /* equal or larger: a -= t, the words of a */
mod_subtract:
    lwu(count, frame.a_bits);
    lwu(num, frame.num);
    count += 31;
    sub = (u32 *)frame.t;
    dsrl(count, count, 5);
    copy(diff, 0);
    goto mod_sub_check;
    do {
        wa = *num;
        wb = *sub;
        count--;
        diff += wa;
        num++;
        diff -= wb;
        sub++;
        sw(diff, num[-1]);
        diff = (long)diff >> 32;
mod_sub_check:
    } while (count != 0);
    /* A_BITS = lintGetBits(a) */
    lwu(arg0, frame.num);
    call_for(result, lintGetBits, arg0);
    frame.a_bits = result;
    goto mod_again;
    /* t is m itself: ready */
mod_smaller:
    lwu(t_bits, frame.t_bits);
    lwu(m_bits, frame.m_bits);
    other = (u32)m_bits < (u32)t_bits;
    if (other == 0) goto mod_done;
    /* t >>= 1, T_BITS -= 1, the same loop again */
    new_bits = t_bits - 1; computed(new_bits);
    skip = 1;
    frame.t_bits = new_bits;
    lwu(left, frame.t_bits);
    to = (u32 *)frame.t;
    left += 31;
    copy(tmp, skip);
    dsrl(left, left, 5);
    tmp <<= (32 + 27);
    result = (u32)left < 32;
    dsrl(skip, skip, 5);
    left += result;
    tmp >>= (32 + 27);
    skip <<= 2;
    copy(shift, tmp);
    back = 32;
    dsubu(back, back, shift);
    daddu(from, to, skip);
    skip >>= 2;
    word = *from;
    from++;
    left--;
    goto mod_half_check;
    do {
        tmp = *from;
        copy(part, word);
        copy(word, tmp);
        part >>= shift;
        tmp <<= back;
        left--;
        tmp |= part;
        from++;
        sw(tmp, *to);
        to++;
mod_half_check:
    } while (left != skip);
    word >>= shift;
    sw(word, *to);
    copy(tmp, 0);
    jump(mod_half_cleared);
mod_half_clear:
    to++;
    left--;
    sw(tmp, *to);
    nop();
mod_half_cleared:
    likely_ne(left, 0, mod_half_clear);
    goto mod_again;
mod_done:
    restore(31, frame.saved[2]);
    restore(16, frame.saved[3]);
    restore(17, frame.saved[4]);
    restore(18, frame.saved[5]);
    restore(19, frame.saved[6]);
    restore(20, frame.saved[7]);
    restore(21, frame.saved[8]);
    restore(22, frame.saved[9]);
    restore(23, frame.saved[10]);
}

/* 0x00382688 (456 B) instruction by instruction: out = a * b, for a product of less than 1024 bits */
void lintMul(LargeInt *out, const LargeInt *a, const LargeInt *b)
{
    int result, rows;
    u32 other;
    register u32 *row REG(8), *from REG(9), *pb REG(9), *low REG(10), *to REG(10), *high REG(11), *sum REG(11);
    register u32 *from_low REG(12), *from_high REG(13);
    register int arg0 REG(4), words REG(8), sum_left REG(9), left REG(15), count REG(25);
    register long arg1 REG(5);
    register u64 carry REG(4), wb REG(5), word3 REG(7);
    u64 word2, wa;
    register Quad q0 REG(4), q1 REG(5);
    volatile struct { u32 a, b, a_words, b_words, row_low, row_high, out; Quad saved[10]; u32 low[32], high[32], sum[32]; } frame;

    word2 = (u64)b;
    /* only ra is kept. frame: 0 A, 4 B, 8 A_WORDS, 12 B_WORDS, 16 LOW_PTR, 20 HIGH_PTR, 24 OUT, */
    /* 192 low[32], 320 high[32], 448 sum[32] of the products */
    save(31, frame.saved[9]);
    frame.out = out;
    frame.a = a;
    sw(word2, frame.b);
    copy(arg0, a);
    /* A_WORDS = (lintGetBits(a) + 31) / 32; count (t9) stays over the calls: no C compiler may do that */
    call_for(result, lintGetBits, arg0);
    copy(count, result);
    other = result + 31;
    result = (u32)other >> 5;
    frame.a_words = result;
    lwu(arg0, frame.b);
    /* B_WORDS likewise */
    call_for(result, lintGetBits, arg0);
    count += result;
    other = result + 31;
    result = (u32)other >> 5;
    frame.b_words = result;
    /* count = the words of the product, 32 at most */
    dsrl(count, count, 5);
    count++;
    result = (u32)count < 32;
    if (result == 0) {
        li(count, 32);
    }
    /* sum = low = high = 0 */
    arg0 = (int)&frame.sum[0];
    copy(arg1, 0);
    call_with(lintSet, arg0, arg1);
    arg0 = (u32)&frame.low[0];
    copy(arg1, 0);
    call_with(lintSet, arg0, arg1);
    arg0 = (int)&frame.high[0];
    /* the products of a row: the high words go one place higher */
    copy(arg1, 0);
    call_with(lintSet, arg0, arg1);
    address_of(other, frame.low[0]);
    frame.row_low = other;
    other = (u32)&frame.high[1];
    frame.row_high = other;
    lwu(row, frame.a);
    lwu(rows, frame.a_words);
    lwu(low, frame.row_low);
    lwu(high, frame.row_high);
    jump_into(mul_row_check);
    /* one row for each word of a */
    do {
        lwu(pb, frame.b);
        wa = *row;
        lwu(left, frame.b_words);
        goto mul_product_check;
        /* word of a * word of b */
        do {
            wb = *pb;
            multu(wa, wb);
            pb++;
            left--;
            mflo(result);
            mfhi(other);
            *low = result;
            *high = other;
            low++;
            high++;
mul_product_check:
        } while (left != 0);
        /* sum += low + high */
        copy(sum_left, count);
        sum = (u32 *)&frame.sum[0];
        from_low = (u32 *)&frame.low[0];
        from_high = (u32 *)&frame.high[0];
        copy(carry, 0);
        goto mul_sum_check;
        /* in 64 bits; what is above bit 31 is the carry */
        do {
            arg1 = *sum;
            word2 = *from_low;
            word3 = *from_high;
            sum_left--;
            carry = (u64)(carry + arg1);
            sum++;
            carry += word2;
            from_low++;
            carry += word3;
            from_high++;
            sw(carry, sum[-1]);
            carry >>= 32;
mul_sum_check:
        } while (sum_left != 0);
        /* the next row starts one word higher; the lowest words of this one are not used again */
        lwu(low, frame.row_low);
        lwu(high, frame.row_high);
        *low = 0;
        *high = 0;
        low += 1; computed(low);
        high += 1; computed(high);
        rows--;
        frame.row_low = (u32)low;
        frame.row_high = (u32)high;
        row++;
mul_row_check:
    } while (rows != 0);
    /* out = sum, 32 bytes at a time */
    words = 32;
    from = (u32 *)&frame.sum[0];
    lwu(to, frame.out);
    goto mul_copy_check;
    do {
        q0 = QUAD_AT(from);
        q1 = QUAD_AT(from + 4);
        words -= 8;
        from += 8;
        QUAD_AT(to) = q0;
        QUAD_AT(to + 4) = q1;
        to += 8;
mul_copy_check:
    } while (words != 0);
    restore(31, frame.saved[9]);
}

/* 0x00382850 (480 B) instruction by instruction: out = a * b % m, for a product of less than 1024 bits */
void lintMulMod(LargeInt *out, const LargeInt *a, const LargeInt *b, const LargeInt *m)
{
    int result;
    u32 other, *row;
    register u64 arg1 REG(5), carry REG(4), wb REG(5);
    register int words REG(8), sum_left REG(9), rows REG(14), left REG(15), arg0 REG(4);
    register u32 count REG(25), *from REG(9), *pb REG(9), *low REG(10), *to REG(10), *high REG(11), *sum REG(11);
    register u32 *from_low REG(12), *from_high REG(13);
    u64 wa, word2;
    long word3;
    register Quad q0 REG(4), q1 REG(5);
    volatile struct { u32 a, b, a_words, b_words, row_low, row_high, out, m; Quad saved[10]; u32 low[32], high[32], sum[32]; } frame;

    word2 = (u64)b;
    word3 = (u64)m;
    /* only ra is kept. frame: 0 A, 4 B, 8 A_WORDS, 12 B_WORDS, 16 LOW_PTR, 20 HIGH_PTR, 24 OUT, 28 M, */
    /* 192 low[32], 320 high[32], 448 sum[32] of the products */
    save(31, frame.saved[9]);
    frame.out = out;
    frame.a = a;
    sw(word2, frame.b);
    sw(word3, frame.m);
    copy(arg0, a);
    /* A_WORDS = (lintGetBits(a) + 31) / 32; count (t9) stays over the calls: no C compiler may do that */
    call_for(result, lintGetBits, arg0);
    copy(count, result);
    other = result + 31;
    result = (u32)other >> 5;
    frame.a_words = result;
    lwu(arg0, frame.b);
    /* B_WORDS likewise */
    call_for(result, lintGetBits, arg0);
    count += result;
    other = result + 31;
    result = (u32)other >> 5;
    frame.b_words = result;
    /* count = the words of the product, 32 at most */
    dsrl(count, count, 5);
    count++;
    result = (u32)count < 32;
    if (result == 0) {
        li(count, 32);
    }
    /* sum = low = high = 0 */
    arg0 = (u32)&frame.sum[0];
    copy(arg1, 0);
    call_with(lintSet, arg0, arg1);
    arg0 = (int)&frame.low[0];
    copy(arg1, 0);
    call_with(lintSet, arg0, arg1);
    arg0 = (int)&frame.high[0];
    /* the products of a row: the high words go one place higher */
    copy(arg1, 0);
    call_with(lintSet, arg0, arg1);
    address_of(other, frame.low[0]);
    frame.row_low = other;
    other = (int)&frame.high[1];
    frame.row_high = other;
    lwu(row, frame.a);
    lwu(rows, frame.a_words);
    lwu(low, frame.row_low);
    lwu(high, frame.row_high);
    jump_into(mulmod_row_check);
    /* one row for each word of a */
    do {
        lwu(pb, frame.b);
        wa = *row;
        lwu(left, frame.b_words);
        goto mulmod_product_check;
        /* word of a * word of b */
        do {
            wb = *pb;
            multu(wa, wb);
            pb++;
            left--;
            mflo(result);
            mfhi(other);
            *low = result;
            *high = other;
            low++;
            high++;
mulmod_product_check:
        } while (left != 0);
        /* sum += low + high */
        copy(sum_left, count);
        sum = (u32 *)&frame.sum[0];
        from_low = (u32 *)&frame.low[0];
        from_high = (u32 *)&frame.high[0];
        copy(carry, 0);
        goto mulmod_sum_check;
        /* in 64 bits; what is above bit 31 is the carry */
mulmod_sum:
        arg1 = (u64)*sum;
        word2 = *from_low;
        word3 = *from_high;
        sum_left--;
        carry = (u64)(carry + arg1);
        sum++;
        carry += word2;
        from_low++;
        carry += word3;
        from_high++;
        sw(carry, sum[-1]);
        carry >>= 32;
mulmod_sum_check:
        if (sum_left != 0) goto mulmod_sum;
        /* the next row starts one word higher; the lowest words of this one are not used again */
        lwu(low, frame.row_low);
        lwu(high, frame.row_high);
        *low = 0;
        *high = 0;
        low += 1; computed(low);
        high += 1; computed(high);
        rows--;
        frame.row_low = (u32)low;
        frame.row_high = (u32)high;
        row++;
mulmod_row_check:
    } while (rows != 0);
    /* sum %= m */
    address_of(arg0, frame.sum[0]);
    lwu(arg1, frame.m);
    call_with(lintModBy, arg0, arg1);
    /* out = sum, 32 bytes at a time */
    words = 32;
    from = (u32 *)&frame.sum[0];
    lwu(to, frame.out);
    goto mulmod_copy_check;
    do {
        q0 = QUAD_AT(from);
        q1 = QUAD_AT(from + 4);
        words -= 8;
        from += 8;
        QUAD_AT(to) = q0;
        QUAD_AT(to + 4) = q1;
        to += 8;
mulmod_copy_check:
    } while (words != 0);
    restore(31, frame.saved[9]);
}

#endif

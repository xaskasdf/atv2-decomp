// cc: 2.96 -O1 -G0
/* Integers of 1024 bits for RSA: arithmetic modulo n, primes ("../../../src/LargeInt.c"). The inner loops are in largeint_asm.c */
#include "lint.h"

#define SOURCE_FILE "../../../src/LargeInt.c"

extern u32 lintGetBits(const LargeInt *n); /* 0x00381b20 */
extern int lintGreater(const LargeInt *a, const LargeInt *b); /* 0x00381bb0 */
extern int lintLess(const LargeInt *a, const LargeInt *b); /* 0x00381c24 */
extern int lintGreaterEqual(const LargeInt *a, const LargeInt *b); /* 0x00381d18 */
extern void lintShiftRight(LargeInt *n, u32 bits); /* 0x00381d98 */
extern void lintShiftLeft(LargeInt *n, u32 bits); /* 0x00381ed0 */
extern void lintAddTo(LargeInt *a, const LargeInt *b); /* 0x0038201c */
extern void lintAddToBits(LargeInt *a, const LargeInt *b, u32 bits); /* 0x003820a0 */
extern void lintSubFrom(LargeInt *a, const LargeInt *b); /* 0x0038213c */
extern void lintSubFromBits(LargeInt *a, const LargeInt *b, u32 bits); /* 0x003821c0 */
extern void lintModBy(LargeInt *a, const LargeInt *m); /* 0x0038225c */
extern void lintMul(LargeInt *out, const LargeInt *a, const LargeInt *b); /* 0x00382688 */
extern void lintMulMod(LargeInt *out, const LargeInt *a, const LargeInt *b, const LargeInt *m); /* 0x00382850 */
extern void RandomStart(u32 seed); /* 0x0038d318 */
extern u32 RandomNext(void); /* 0x0038d1f8 */
extern const LargeInt g_lint_small_primes_a; /* 0x00414500 */
extern const LargeInt g_lint_small_primes_b; /* 0x00414580 */
extern const u32 g_lint_wheel[]; /* 0x00414600 */
extern const LargeInt g_lint_zero; /* 0x004146c8 */
extern char g_lint_seeded; /* 0x00414748 */

LargeInt lintMod(const LargeInt *a, const LargeInt *m);
LargeInt lintPowMod(const LargeInt *a, const LargeInt *e, const LargeInt *m);

/* 0x0037faa0 (188 B) n = value */
void lintSet(LargeInt *n, u32 value)
{
    *n = g_lint_zero;
    n->d[0] = value;
}

/* 0x0037fb5c (16 B) */
int lintIsEven(const LargeInt *n)
{
    return !(n->d[0] & 1);
}

/* 0x0037fb6c (56 B) */
int lintIsZero(const LargeInt *n)
{
    int i;

    for (i = 0; i < LINT_WORDS; i++)
        if (n->d[i] != 0) return 0;
    return 1;
}

/* 0x0037fba4 (72 B) */
int lintIsOne(const LargeInt *n)
{
    int i;

    if (n->d[0] != 1) return 0;
    for (i = 1; i < LINT_WORDS; i++)
        if (n->d[i] != 0) return 0;
    return 1;
}

/* 0x0037fbec (64 B) */
int lintIsEqual(const LargeInt *a, const LargeInt *b)
{
    const u32 *x = a->d;
    const u32 *y = b->d;
    int i;

    for (i = 0; i < LINT_WORDS; i++)
        if (x[i] != y[i]) return 0;
    return 1;
}

/* 0x0037fc2c (36 B) */
int lintGetBit(const LargeInt *n, u32 bit)
{
    u32 mask = 1;
    u32 word = bit >> 5;

    mask <<= bit;
    return (n->d[word] & mask) != 0;
}

/* 0x0037fc50 (36 B) */
void lintSetBit(LargeInt *n, u32 bit)
{
    u32 mask = 1;
    u32 word = bit >> 5;

    mask <<= bit;
    n->d[word] |= mask;
}

/* 0x0037fc74 (40 B) */
void lintClearBit(LargeInt *n, u32 bit)
{
    u32 mask = 1;
    u32 word = bit >> 5;

    mask <<= bit;
    n->d[word] &= ~mask;
}

/* 0x0037fc9c (88 B) n += value */
void lintAddWord(LargeInt *n, u32 value)
{
    u32 *d = n->d;
    u32 i;

    for (i = 0; i < LINT_WORDS; i++) {
        if (i != 0) {
            d[i]++;
            if (d[i] != 0) break;
        } else {
            d[i] += value;
            if (d[i] >= value) break;
        }
    }
}

/* 0x0037fcf4 (140 B) n -= value */
void lintSubWord(LargeInt *n, u32 value)
{
    u32 *d = n->d;
    u32 i;

    for (i = 0; i < LINT_WORDS; i++) {
        if (i != 0) {
            if (d[i] != 0) {
                d[i]--;
                break;
            }
            d[i]--;
        } else {
            if (d[i] < value) {
                d[i] -= value;
            } else {
                d[i] -= value;
                break;
            }
        }
    }
}

/* 0x0037fd80 (380 B) a + b */
LargeInt lintAdd(const LargeInt *a, const LargeInt *b)
{
    LargeInt r = *a;

    lintAddTo(&r, b);
    return r;
}

/* 0x0037fefc (380 B) a - b */
LargeInt lintSub(const LargeInt *a, const LargeInt *b)
{
    LargeInt r = *a;

    lintSubFrom(&r, b);
    return r;
}

/* 0x00380078 (380 B) a % m */
LargeInt lintMod(const LargeInt *a, const LargeInt *m)
{
    LargeInt r = *a;

    lintModBy(&r, m);
    return r;
}

/* 0x003801f4 (764 B) a / b */
LargeInt lintDiv(const LargeInt *pa, const LargeInt *pb)
{
    LargeInt a = *pa;
    LargeInt b = *pb;
    LargeInt q;
    u32 a_bits, b_bits, bits;

    a_bits = lintGetBits(&a);
    b_bits = lintGetBits(&b);
    bits = b_bits;
    lintSet(&q, 0);
    if (a_bits > b_bits) {
        lintShiftLeft(&b, a_bits - b_bits);
        bits = a_bits;
    }
    while (a_bits >= b_bits) {
        if (bits > a_bits) {
            lintShiftRight(&b, bits - a_bits);
            bits = a_bits;
        }
        if (lintGreaterEqual(&a, &b)) {
            lintSubFrom(&a, &b);
            a_bits = lintGetBits(&a);
            lintSetBit(&q, bits - b_bits);
        } else if (bits > b_bits) {
            lintShiftRight(&b, 1);
            bits--;
        } else {
            break;
        }
    }
    return q;
}

/* 0x003804f0 (592 B) *quotient = a / d, *rest = a % d */
void lintDivMod(const LargeInt *a, const LargeInt *d, LargeInt *quotient, LargeInt *rest)
{
    LargeInt b = *d;
    u32 a_bits, b_bits, bits;

    *rest = *a;
    a_bits = lintGetBits(rest);
    bits = lintGetBits(&b);
    b_bits = bits;
    lintSet(quotient, 0);
    if (a_bits > bits) {
        lintShiftLeft(&b, a_bits - bits);
        bits = a_bits;
    }
    while (a_bits >= b_bits) {
        if (bits > a_bits) {
            lintShiftRight(&b, bits - a_bits);
            bits = a_bits;
        }
        if (lintGreaterEqual(rest, &b)) {
            lintSubFrom(rest, &b);
            a_bits = lintGetBits(rest);
            lintSetBit(quotient, bits - b_bits);
        } else if (bits > b_bits) {
            lintShiftRight(&b, 1);
            bits--;
        } else {
            break;
        }
    }
}

/* 0x00380740 (788 B) greatest common divisor */
LargeInt lintGcd(const LargeInt *pa, const LargeInt *pb)
{
    LargeInt a = *pa;
    LargeInt b = *pb;

    for (;;) {
        lintModBy(&a, &b);
        if (lintIsZero(&a)) return b;
        lintModBy(&b, &a);
        if (lintIsZero(&b)) return a;
    }
}

/* 0x00380a54 (648 B) a ^ e % m, square and multiply */
LargeInt lintPowModSlow(const LargeInt *a, const LargeInt *e, const LargeInt *m)
{
    LargeInt r;
    LargeInt b;
    u32 bits, i, word, mask;

    bits = lintGetBits(e);
    b = lintMod(a, m);
    if (lintIsZero(m)) {
        ASSERT_AT(640, 0);
        return *m;
    }
    lintSet(&r, 1);
    word = 0;
    mask = 1;
    for (i = 0; i < bits; i++) {
        if (i != 0) {
            lintMulMod(&b, &b, &b, m);
            mask <<= 1;
            if (mask == 0) {
                mask = 1;
                word++;
            }
        }
        if (e->d[word] & mask) lintMulMod(&r, &r, &b, m);
    }
    return r;
}

/* 0x00380cdc (504 B) Miller-Rabin: 1 when n may be prime */
int lintTestMillerRabin(const LargeInt *n, const LargeInt *a)
{
    LargeInt minus_one;
    LargeInt d;
    LargeInt x;
    u32 i, zeros;

    minus_one = *n;
    lintSubWord(&minus_one, 1);
    d = minus_one;
    zeros = 0;
    while (!lintGetBit(&d, zeros)) zeros++;
    if (zeros != 0) lintShiftRight(&d, zeros);
    x = lintPowMod(a, &d, n);
    if (lintIsOne(&x) || lintIsEqual(&x, &minus_one)) return 1;
    for (i = 1; i < zeros; i++) {
        lintMulMod(&x, &x, &x, n);
        if (lintIsEqual(&x, &minus_one)) return 1;
        if (lintIsOne(&x)) return 0;
    }
    return 0;
}

/* 0x00380ed4 (336 B) a^((n-1)/2) is not 1, but its square is */
int lintTestNonResidue(const LargeInt *n, const LargeInt *a)
{
    LargeInt x;
    LargeInt e;

    e = *n;
    lintSubWord(&e, 1);
    if (lintIsEven(&e)) {
        lintShiftRight(&e, 1);
        x = lintPowMod(a, &e, n);
        if (lintIsOne(&x)) return 0;
        lintMulMod(&x, &x, &x, n);
        if (lintIsOne(&x)) return 1;
    }
    return 0;
}

/* 0x00381024 (224 B) a random number of exactly so many bits */
void lintRandom(LargeInt *n, u32 bits)
{
    u32 i = 0;

    if (bits > LINT_BITS) bits = LINT_BITS;
    if (!g_lint_seeded) {
        g_lint_seeded = 1;
        RandomStart(0x2eb3ae77);
    }
    while (bits > 32) {
        n->d[i] ^= RandomNext();
        i++;
        bits -= 32;
    }
    n->d[i] = (RandomNext() | 0x80000000) >> (32 - bits);
    for (i++; i < LINT_WORDS; i++) n->d[i] = 0;
}

/* 0x00381104 (660 B) a random prime of nBits bits; the two highest bits are set */
LargeInt lintRandomPrime(u32 nBits)
{
    LargeInt primeCandidate;
    LargeInt x;
    u32 count = 0;
    u32 wheel;
    int prime = 1;

    do {
        lintRandom(&primeCandidate, nBits);
        primeCandidate.d[0] |= 1;
        ASSERT_AT(839, nBits == lintGetBits(&primeCandidate));
        lintSetBit(&primeCandidate, nBits - 2);
        /* on to the next number which is 0 modulo 2 * 3 * 5 * 7, then only those prime to 210 */
        lintSet(&x, 210);
        x = lintMod(&primeCandidate, &x);
        lintAddWord(&primeCandidate, 210 - x.d[0]);
        count++;
        wheel = 0;
        while (count & 127) {
            lintAddWord(&primeCandidate, g_lint_wheel[wheel++]);
            prime = 0;
            x = lintGcd(&primeCandidate, &g_lint_small_primes_a);
            if (lintIsOne(&x)) {
                x = lintGcd(&primeCandidate, &g_lint_small_primes_b);
                prime = lintIsOne(&x) != 0;
            }
            if (prime) {
                lintSet(&x, 2);
                prime = lintTestMillerRabin(&primeCandidate, &x);
                if (prime) {
                    lintSet(&x, 3);
                    prime = lintTestNonResidue(&primeCandidate, &x);
                    if (prime) break;
                }
            }
            if (g_lint_wheel[wheel] & 1) {
                lintAddWord(&primeCandidate, g_lint_wheel[wheel]);
                wheel = 0;
            }
            count++;
        }
    } while (!prime);
    return primeCandidate;
}

/* 0x00381398 (80 B) keeps the lowest bits */
void lintTruncate(LargeInt *n, u32 bits)
{
    u32 i = bits >> 5;

    n->d[i] &= (1 << bits) - 1;
    for (i++; i < LINT_WORDS; i++) n->d[i] = 0;
}

/* x = x * y / 2^bits % m (Montgomery) */
#define MONTGOMERY(x, y)                                                                   \
    lintMul(&t, &x, &y);                                                                   \
    x = t;                                                                                 \
    lintTruncate(&x, bits);                                                                \
    lintMul(&x, &x, &inverse);                                                             \
    lintTruncate(&x, bits);                                                                \
    lintMul(&x, &x, m);                                                                    \
    if (lintGetBit(&x, bits - 1) || lintGetBit(&t, bits - 1)) {                            \
        lintShiftRight(&x, bits);                                                          \
        lintShiftRight(&t, bits);                                                          \
        lintAddToBits(&x, &t, bits);                                                       \
        lintAddWord(&x, 1);                                                                \
    } else {                                                                               \
        lintShiftRight(&x, bits);                                                          \
        lintShiftRight(&t, bits);                                                          \
        lintAddToBits(&x, &t, bits);                                                       \
    }                                                                                      \
    if (lintGreaterEqual(&x, m)) lintSubFromBits(&x, m, bits)

/* 0x003813e8 (1848 B) a ^ e % m; m odd */
LargeInt lintPowMod(const LargeInt *a, const LargeInt *e, const LargeInt *m)
{
    LargeInt t;
    LargeInt b;
    LargeInt inverse;
    LargeInt r;
    u32 bits, e_bits, i, n, mask;

    bits = lintGetBits(m);
    e_bits = lintGetBits(e);
    if (lintIsZero(m)) {
        ASSERT_AT(952, 0);
        return *m;
    }
    if (lintIsEven(m)) {
        ASSERT_AT(961, 0);
        return lintPowModSlow(a, e, m);
    }
    /* inverse * m = -1 modulo 2^bits */
    n = 0;
    lintSet(&inverse, 0);
    lintSet(&r, 1);
    i = 0;
    while (i + n < bits) {
        if (lintGetBit(&r, n)) {
            if (n != 0) {
                lintShiftRight(&r, n);
                i += n;
                n = 0;
            }
            lintSetBit(&inverse, i);
            lintAddToBits(&r, m, bits - i);
        } else {
            n++;
        }
    }
    b = *a;
    lintShiftLeft(&b, bits);
    lintModBy(&b, m);
    lintSet(&r, 1);
    lintShiftLeft(&r, bits);
    lintModBy(&r, m);
    n = 0;
    mask = 1;
    for (i = 0; i < e_bits; i++) {
        if (i != 0) {
            MONTGOMERY(b, b);
            mask <<= 1;
            if (mask == 0) {
                mask = 1;
                n++;
            }
        }
        if (e->d[n] & mask) {
            MONTGOMERY(r, b);
        }
    }
    t = r;
    lintTruncate(&r, bits);
    lintMul(&r, &r, &inverse);
    lintTruncate(&r, bits);
    lintMul(&r, &r, m);
    lintAddTo(&r, &t);
    lintShiftRight(&r, bits);
    if (lintGreaterEqual(&r, m)) lintSubFrom(&r, m);
    return r;
}

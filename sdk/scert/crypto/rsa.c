// cc: 2.96 -O1 -G0
/* RSA keys of 512 bits ("../../../src/RSA.c") */
#include "lint.h"
#include "../inc/libc.h"

#define SOURCE_FILE "../../../src/RSA.c"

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
extern void lintSet(LargeInt *n, u32 value); /* 0x0037faa0 */
extern int lintIsZero(const LargeInt *n); /* 0x0037fb6c */
extern int lintIsOne(const LargeInt *n); /* 0x0037fba4 */
extern LargeInt lintSub(const LargeInt *a, const LargeInt *b); /* 0x0037fefc */
extern void lintDivMod(const LargeInt *a, const LargeInt *d, LargeInt *quotient, LargeInt *rest); /* 0x003804f0 */
extern LargeInt lintRandomPrime(u32 bits); /* 0x00381104 */
extern LargeInt lintPowMod(const LargeInt *a, const LargeInt *e, const LargeInt *m); /* 0x003813e8 */
extern LargeInt primeFromTable(void); /* 0x00382a30 */
extern const u8 g_rsa_public_exponent[64]; /* 0x0041c7d8 */
extern const u8 g_rsa_public_exponent_blocks[64]; /* 0x0041c818 */

/* 0x00382eb8 (1100 B) n = p * q; d = the inverse of 17 modulo (p - 1) * (q - 1), by Euclid with subtractions */
void rsaMakeKeys(u8 *modulus, u8 *privateExponent)
{
    LargeInt p, q, u, v, b, r, phi, x, e, d, n;
    u32 bits = 512;

    lintSet(&d, 0);
    q = lintRandomPrime(bits / 2);
    do {
        p = q;
        q = lintRandomPrime(bits / 2);
        lintMul(&n, &p, &q);
        lintSet(&phi, 1);
        lintAddTo(&phi, &n);
        lintSubFrom(&phi, &p);
        lintSubFrom(&phi, &q);
        lintSet(&e, 17);
        lintSet(&u, 1);
        b = e;
        lintDivMod(&phi, &e, &v, &r);
        lintAddTo(&v, &u);
        r = lintSub(&e, &r);
        for (;;) {
            if (lintGreater(&b, &r)) {
                if (lintLess(&u, &v)) lintAddTo(&u, &phi);
                lintSubFrom(&u, &v);
                lintSubFrom(&b, &r);
                if (lintIsOne(&b)) {
                    d = u;
                    break;
                }
            } else if (lintLess(&b, &r)) {
                if (lintLess(&v, &u)) lintAddTo(&v, &phi);
                lintSubFrom(&v, &u);
                lintSubFrom(&r, &b);
                if (lintIsOne(&r)) {
                    d = v;
                    break;
                }
            } else {
                break;
            }
        }
    } while (lintIsZero(&d));
    lintMulMod(&x, &d, &e, &phi);
    if (!lintIsOne(&x)) ASSERT_AT(158, 0);
    memcpy(modulus, &n, 64);
    memcpy(privateExponent, &d, 64);
}

/* 0x00383304 (1088 B) the same with primes from a table: n = p * q; d = the inverse of 17 modulo (p - 1) * (q - 1), by Euclid with subtractions */
void rsaMakeKeysFromTable(u8 *modulus, u8 *privateExponent)
{
    LargeInt p, q, u, v, b, r, phi, x, e, d, n;

    lintSet(&d, 0);
    q = primeFromTable();
    do {
        p = q;
        q = primeFromTable();
        lintMul(&n, &p, &q);
        lintSet(&phi, 1);
        lintAddTo(&phi, &n);
        lintSubFrom(&phi, &p);
        lintSubFrom(&phi, &q);
        lintSet(&e, 17);
        lintSet(&u, 1);
        b = e;
        lintDivMod(&phi, &e, &v, &r);
        lintAddTo(&v, &u);
        r = lintSub(&e, &r);
        for (;;) {
            if (lintGreater(&b, &r)) {
                if (lintLess(&u, &v)) lintAddTo(&u, &phi);
                lintSubFrom(&u, &v);
                lintSubFrom(&b, &r);
                if (lintIsOne(&b)) {
                    d = u;
                    break;
                }
            } else if (lintLess(&b, &r)) {
                if (lintLess(&v, &u)) lintAddTo(&v, &phi);
                lintSubFrom(&v, &u);
                lintSubFrom(&r, &b);
                if (lintIsOne(&r)) {
                    d = v;
                    break;
                }
            } else {
                break;
            }
        }
    } while (lintIsZero(&d));
    lintMulMod(&x, &d, &e, &phi);
    if (!lintIsOne(&x)) ASSERT_AT(282, 0);
    memcpy(modulus, &n, 64);
    memcpy(privateExponent, &d, 64);
}

void rsaApply(const u8 *modulus, const u8 *exponent, const u8 *in, u8 *out);
int rsaApplyBlocks(const u8 *modulus, const u8 *exponent, const u8 *in, u8 *out, u32 size);

/* 0x00383744 (44 B) encrypts 64 bytes with a public key */
void rsaEncrypt(const u8 *modulus, const u8 *in, u8 *out)
{
    rsaApply(modulus, g_rsa_public_exponent, in, out);
}

/* 0x00383770 (664 B) out = in ^ exponent % modulus, numbers of 512 bits */
void rsaApply(const u8 *modulus, const u8 *exponent, const u8 *in, u8 *out)
{
    LargeInt e, m, x, r;

    memcpy(&e, exponent, 64);
    memset(&e.d[16], 0, 64);
    memcpy(&m, modulus, 64);
    memset(&m.d[16], 0, 64);
    memcpy(&x, in, 64);
    memset(&x.d[16], 0, 64);
    r = lintPowMod(&x, &e, &m);
    memcpy(out, &r, 64);
}

/* 0x00383a08 (52 B) encrypts size bytes with a public key, in blocks of 64 */
int rsaEncryptBlocks(const u8 *modulus, const u8 *in, u8 *out, u32 size)
{
    return rsaApplyBlocks(modulus, g_rsa_public_exponent_blocks, in, out, size);
}

/* 0x00383a3c (148 B) the bytes done; a rest of less than 64 is left as it is */
int rsaApplyBlocks(const u8 *modulus, const u8 *exponent, const u8 *in, u8 *out, u32 size)
{
    int done = 0;

    while (size >= 64) {
        rsaApply(modulus, exponent, in, out);
        done += 64;
        size -= 64;
        in += 64;
        out += 64;
    }
    return done;
}

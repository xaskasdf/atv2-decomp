// cc: 2.96 -O0 -G0
/* SHA (the Secure Hash Algorithm, FIPS 180-1), as the RT library has it: built without optimization.
   Written from the executable with knowledge of sha.c of the Python Cryptography Toolkit, whose structure and test of the
   byte order it has. The notice of that file:

   Copyright (C) 1995, A.M. Kuchling

   Distribute and use freely; there are no restrictions on further
   dissemination and usage except those imposed by the laws of your
   country of residence.

   and: "Based on SHA code originally posted to sci.crypt by Peter Gutmann".
   */
typedef unsigned char u8;
typedef unsigned int u32;

typedef struct {
    u32 digest[5];
    u32 countLo, countHi;                                   /* 0x14: length in bits */
    u32 data[16];                                           /* 0x1c */
    u8 bigEndian;                                           /* 0x5c */
} ShaContext;                                               /* 96 B */

extern ShaContext g_shaInitial; /* 0x0041d280 */
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, int, u32);
void ShaTestEndian(u8 *bigEndian);
void ShaTransform(u32 *digest, u32 *data);
void ShaSwapWords(u32 *buffer, int byteCount, int bigEndian);
void ShaToBytes(u8 *output, u32 *input, u32 length);

/* 0x00392110 (84 B) */
void ShaInit(ShaContext *ctx)
{
    *ctx = g_shaInitial;
    ShaTestEndian(&ctx->bigEndian);
}

/* 0x00392164 (516 B) */
void ShaUpdate(ShaContext *ctx, u8 *buffer, u32 count)
{
    u32 tmp;
    u32 dataCount;

    tmp = ctx->countLo;
    if ((ctx->countLo = tmp + (count << 3)) < tmp) ctx->countHi++;
    ctx->countHi += count >> 29;
    dataCount = (tmp >> 3) & 0x3f;
    if (dataCount) {
        u8 *p = (u8 *)ctx->data + dataCount;

        dataCount = 64 - dataCount;
        if (count < dataCount) {
            memcpy(p, buffer, count);
            return;
        }
        memcpy(p, buffer, dataCount);
        ShaSwapWords(ctx->data, 64, ctx->bigEndian);
        ShaTransform(ctx->digest, ctx->data);
        buffer += dataCount;
        count -= dataCount;
    }
    while (count >= 64) {
        memcpy(ctx->data, buffer, 64);
        ShaSwapWords(ctx->data, 64, ctx->bigEndian);
        ShaTransform(ctx->digest, ctx->data);
        buffer += 64;
        count -= 64;
    }
    memcpy(ctx->data, buffer, count);
}

/* 0x00392368 (448 B) the first `length` bytes of the digest, 0 after the 20th */
void ShaFinal(ShaContext *ctx, u8 *output, u32 length)
{
    int count;
    u8 *p;

    count = ctx->countLo;
    count = (count >> 3) & 0x3f;
    p = (u8 *)ctx->data + count;
    *p++ = 0x80;
    count = 64 - 1 - count;
    if (count < 8) {
        memset(p, 0, count);
        ShaSwapWords(ctx->data, 64, ctx->bigEndian);
        ShaTransform(ctx->digest, ctx->data);
        memset(ctx->data, 0, 56);
    } else memset(p, 0, count - 8);
    ctx->data[14] = ctx->countHi;
    ctx->data[15] = ctx->countLo;
    ShaSwapWords(ctx->data, 56, ctx->bigEndian);
    ShaTransform(ctx->digest, ctx->data);
    if (length > 20) {
        memset(output + 20, 0, length - 20);
        length = 20;
    }
    ShaToBytes(output, ctx->digest, length);
    memset(ctx, 0, sizeof(ctx));                            /* only 4 bytes: an error of the library */
}

/* 0x00392528 (88 B) */
void ShaTestEndian(u8 *bigEndian)
{
    if ((*(unsigned short *)"#S" >> 8) == '#') *bigEndian = 1;
    else *bigEndian = 0;
}

#define f1(x, y, z) (((y ^ z) & x) ^ z)
#define f2(x, y, z) (x ^ y ^ z)
#define f3(x, y, z) ((x & y) | (z & (x | y)))
#define f4(x, y, z) (x ^ y ^ z)
#define K1 0x5a827999L
#define K2 0x6ed9eba1L
#define K3 0x8f1bbcdcL
#define K4 0xca62c1d6L
#define ROTL(n, x) (((x) << n) | ((x) >> (32 - n)))
#define expand(W, i) (W[i & 15] = ROTL(1, (W[i & 15] ^ W[(i - 14) & 15] ^ W[(i - 8) & 15] ^ W[(i - 3) & 15])))
#define subRound(a, b, c, d, e, f, k, data) (e += ROTL(5, a) + f(b, c, d) + k + data, b = ROTL(30, b))

/* 0x00392580 (10428 B) one block of 64 bytes */
void ShaTransform(u32 *digest, u32 *data)
{
    u32 i;
    u32 A, B, C, D, E;
    u32 W[16];

    A = digest[0];
    B = digest[1];
    C = digest[2];
    D = digest[3];
    E = digest[4];
    for (i = 0; i < 16; i++) W[i] = data[i];

    subRound(A, B, C, D, E, f1, K1, W[0]);
    subRound(E, A, B, C, D, f1, K1, W[1]);
    subRound(D, E, A, B, C, f1, K1, W[2]);
    subRound(C, D, E, A, B, f1, K1, W[3]);
    subRound(B, C, D, E, A, f1, K1, W[4]);
    subRound(A, B, C, D, E, f1, K1, W[5]);
    subRound(E, A, B, C, D, f1, K1, W[6]);
    subRound(D, E, A, B, C, f1, K1, W[7]);
    subRound(C, D, E, A, B, f1, K1, W[8]);
    subRound(B, C, D, E, A, f1, K1, W[9]);
    subRound(A, B, C, D, E, f1, K1, W[10]);
    subRound(E, A, B, C, D, f1, K1, W[11]);
    subRound(D, E, A, B, C, f1, K1, W[12]);
    subRound(C, D, E, A, B, f1, K1, W[13]);
    subRound(B, C, D, E, A, f1, K1, W[14]);
    subRound(A, B, C, D, E, f1, K1, W[15]);
    for (i = 0; i < 16; i++) expand(W, i);
    subRound(E, A, B, C, D, f1, K1, W[0]);
    subRound(D, E, A, B, C, f1, K1, W[1]);
    subRound(C, D, E, A, B, f1, K1, W[2]);
    subRound(B, C, D, E, A, f1, K1, W[3]);

    subRound(A, B, C, D, E, f2, K2, W[4]);
    subRound(E, A, B, C, D, f2, K2, W[5]);
    subRound(D, E, A, B, C, f2, K2, W[6]);
    subRound(C, D, E, A, B, f2, K2, W[7]);
    subRound(B, C, D, E, A, f2, K2, W[8]);
    subRound(A, B, C, D, E, f2, K2, W[9]);
    subRound(E, A, B, C, D, f2, K2, W[10]);
    subRound(D, E, A, B, C, f2, K2, W[11]);
    subRound(C, D, E, A, B, f2, K2, W[12]);
    subRound(B, C, D, E, A, f2, K2, W[13]);
    subRound(A, B, C, D, E, f2, K2, W[14]);
    subRound(E, A, B, C, D, f2, K2, W[15]);
    for (i = 0; i < 16; i++) expand(W, i);
    subRound(D, E, A, B, C, f2, K2, W[0]);
    subRound(C, D, E, A, B, f2, K2, W[1]);
    subRound(B, C, D, E, A, f2, K2, W[2]);
    subRound(A, B, C, D, E, f2, K2, W[3]);
    subRound(E, A, B, C, D, f2, K2, W[4]);
    subRound(D, E, A, B, C, f2, K2, W[5]);
    subRound(C, D, E, A, B, f2, K2, W[6]);
    subRound(B, C, D, E, A, f2, K2, W[7]);

    subRound(A, B, C, D, E, f3, K3, W[8]);
    subRound(E, A, B, C, D, f3, K3, W[9]);
    subRound(D, E, A, B, C, f3, K3, W[10]);
    subRound(C, D, E, A, B, f3, K3, W[11]);
    subRound(B, C, D, E, A, f3, K3, W[12]);
    subRound(A, B, C, D, E, f3, K3, W[13]);
    subRound(E, A, B, C, D, f3, K3, W[14]);
    subRound(D, E, A, B, C, f3, K3, W[15]);
    for (i = 0; i < 16; i++) expand(W, i);
    subRound(C, D, E, A, B, f3, K3, W[0]);
    subRound(B, C, D, E, A, f3, K3, W[1]);
    subRound(A, B, C, D, E, f3, K3, W[2]);
    subRound(E, A, B, C, D, f3, K3, W[3]);
    subRound(D, E, A, B, C, f3, K3, W[4]);
    subRound(C, D, E, A, B, f3, K3, W[5]);
    subRound(B, C, D, E, A, f3, K3, W[6]);
    subRound(A, B, C, D, E, f3, K3, W[7]);
    subRound(E, A, B, C, D, f3, K3, W[8]);
    subRound(D, E, A, B, C, f3, K3, W[9]);
    subRound(C, D, E, A, B, f3, K3, W[10]);
    subRound(B, C, D, E, A, f3, K3, W[11]);

    subRound(A, B, C, D, E, f4, K4, W[12]);
    subRound(E, A, B, C, D, f4, K4, W[13]);
    subRound(D, E, A, B, C, f4, K4, W[14]);
    subRound(C, D, E, A, B, f4, K4, W[15]);
    for (i = 0; i < 16; i++) expand(W, i);
    subRound(B, C, D, E, A, f4, K4, W[0]);
    subRound(A, B, C, D, E, f4, K4, W[1]);
    subRound(E, A, B, C, D, f4, K4, W[2]);
    subRound(D, E, A, B, C, f4, K4, W[3]);
    subRound(C, D, E, A, B, f4, K4, W[4]);
    subRound(B, C, D, E, A, f4, K4, W[5]);
    subRound(A, B, C, D, E, f4, K4, W[6]);
    subRound(E, A, B, C, D, f4, K4, W[7]);
    subRound(D, E, A, B, C, f4, K4, W[8]);
    subRound(C, D, E, A, B, f4, K4, W[9]);
    subRound(B, C, D, E, A, f4, K4, W[10]);
    subRound(A, B, C, D, E, f4, K4, W[11]);
    subRound(E, A, B, C, D, f4, K4, W[12]);
    subRound(D, E, A, B, C, f4, K4, W[13]);
    subRound(C, D, E, A, B, f4, K4, W[14]);
    subRound(B, C, D, E, A, f4, K4, W[15]);

    digest[0] += A;
    digest[1] += B;
    digest[2] += C;
    digest[3] += D;
    digest[4] += E;
}

/* 0x00394e3c (204 B) */
void ShaSwapWords(u32 *buffer, int byteCount, int bigEndian)
{
    u32 value;

    if (bigEndian) return;
    byteCount = (u32)byteCount / 4;
    while (byteCount--) {
        value = *buffer;
        value = ((value & 0xff00ff00) >> 8) | ((value & 0x00ff00ff) << 8);
        *buffer++ = (value << 16) | (value >> 16);
    }
}

/* 0x00394f08 (272 B) */
void ShaToBytes(u8 *output, u32 *input, u32 length)
{
    u32 i, j;

    for (i = 0, j = 0; j < length; i++, j += 4) {
        output[j + 3] = input[i] & 0xff;
        output[j + 2] = (input[i] >> 8) & 0xff;
        output[j + 1] = (input[i] >> 16) & 0xff;
        output[j] = (input[i] >> 24) & 0xff;
    }
}

// cc: 2.96 -O1 -G0
/* A prime from a table of 8192 */
#include "lint.h"

extern void lintAddWord(LargeInt *n, u32 value); /* 0x0037fc9c */
extern void RandomStart(u32 seed); /* 0x0038d318 */
extern u32 RandomNext(void); /* 0x0038d1f8 */
extern const LargeInt g_prime_base; /* 0x00414750 */
extern const u32 g_prime_offsets[8192]; /* 0x004147d0 */
extern int g_prime_seeded; /* 0x0041c7d0 */

/* 0x00382a30 (448 B) a random one of 8192 primes: a number of 1024 bits plus an offset */
LargeInt primeFromTable(void)
{
    LargeInt p = g_prime_base;
    u32 r;

    if (!g_prime_seeded) {
        g_prime_seeded = 1;
        RandomStart(0x5bef6df9);
    }
    r = RandomNext();
    lintAddWord(&p, g_prime_offsets[(r >> 5) & 8191]);
    return p;
}

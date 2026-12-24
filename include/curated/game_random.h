/* game_random.h - the game's inline random integer: a header's inline
 * function, one seed for all the TUs that use it (Cubedraw.cpp,
 * wrecker2.cpp); and Perlin's 1-D noise (PerlinNoise.cpp).
 */
#ifndef CURATED_GAME_RANDOM_H
#define CURATED_GAME_RANDOM_H

#include "types.h"

extern int   sceCdReadClock(void *clock);                                       /* 0x00376c30 */
extern void  srand(u32 seed);                                                   /* 0x0036e788 */
extern int   rand(void);                                                        /* 0x0036e7a0 */

/* lo to hi; the first call seeds the generator from the clock (the BCD
   fields used as they are, the hours by 360) */
inline s32 Random_Range(s32 lo, s32 hi)
{
    static s32 s_seed = 0;                      /* 0x00461748, guarded */

    if (s_seed == 0) {
        u8 tm[8];
        s32 t;

        sceCdReadClock(tm);
        t = tm[1];                              /* summed as SeedRandomOnce's */
        t += tm[2] * 60;
        t += tm[3] * 360;
        t += tm[5] * 86400;
        s_seed = t;
        srand(s_seed);                      /* (the seed read back) */
    }
    {
        float n = (float)(hi - lo + 1);     /* (made before the roll) */
        float v = n * (4.656613e-10f * (float)rand());  /* (before lo is read) */

        return lo + (s32)v;
    }
}

float Noise1(float arg);                                                        /* 0x003454c0 */

#endif

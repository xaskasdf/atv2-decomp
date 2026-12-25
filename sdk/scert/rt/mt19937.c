// cc: 2.96 -O1 -G0
/* RT library: random numbers, the Mersenne Twister MT19937, seeded with the multiplier 69069.
   Written from the executable with knowledge of the version of March 8, 1998 by Shawn Cokus of the code of Takuji Nishimura:
   the same algorithm, macros and variables. It is to be taken as derived from that file, whose notice is:

   This library is free software; you can redistribute it and/or modify it
   under the terms of the GNU Library General Public License as published by
   the Free Software Foundation (either version 2 of the License or, at your
   option, any later version).  This library is distributed in the hope that
   it will be useful, but WITHOUT ANY WARRANTY, without even the implied
   warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
   the GNU Library General Public License for more details.  You should have
   received a copy of the GNU Library General Public License along with this
   library; if not, write to the Free Software Foundation, Inc., 59 Temple
   Place, Suite 330, Boston, MA 02111-1307, USA.

   The code as Shawn received it included the following notice:

     Copyright (C) 1997 Makoto Matsumoto and Takuji Nishimura.  When
     you use this, send an e-mail to <matumoto@math.keio.ac.jp> with
     an appropriate reference to your work.
   */
#include "../inc/dme_types.h"
#include "../../include/hw.h"


#define N 624
#define M 397
#define K 0x9908b0dfu
#define MIX(u, v) (((u) & 0x80000000u) | ((v) & 0x7fffffffu))

typedef struct { u32 state[N + 1]; int index; } Random;

typedef struct {
    u8 valid;
    int count;                                              /* 0x04: how often the owner has taken it */
    int owner;                                              /* 0x08: thread */
    int sema;                                               /* 0x0c */
    int waiting;                                            /* 0x10 */
} Lock;

typedef struct { int count, maxCount, initCount, numWaitThreads, attr; u32 option; } SemaParam;

extern Random g_random; /* 0x0041c888 */
extern int CreateSema(SemaParam *p);
extern int DeleteSema(int sema);
extern int WaitSema(int sema);
extern int PollSema(int sema);
extern int SignalSema(int sema);
extern int GetThreadId(void);
extern int EnableIntc(int cause);
extern int DisableIntc(int cause);
extern void timeRead(void *clock); /* 0x0037f520 */
extern void timeFormat(void *date); /* 0x0037f688 */
void RandomSeedLong(long seed);
int LockSemaCreate(Lock *l);
int LockSemaDelete(Lock *l);
int LockSemaWait(Lock *l);
int LockSemaPoll(Lock *l, u8 *taken);
int LockSemaSignal(Lock *l);
int ThreadSelf(int *id);
int IntrDisable(void);

/* 0x0038cfd0 (72 B) */
void RandomSeed(u32 seed)
{
    u32 x = seed | 1;
    u32 *p = g_random.state;
    int j;

    g_random.index = N - 1;
    *p++ = x;
    for (j = N - 1; j != 0; j--) *p++ = x *= 69069;
}

/* 0x0038d018 (100 B) seed from n words */
void RandomSeedWords(u32 *words, u32 n)
{
    u32 *p = g_random.state;
    u32 x;
    int j;

    if (n >= N) n = N - 1;
    g_random.index = N - 1;
    x = 0xffffffff;
    *p++ = x;
    for (j = N; j != 0; j--) {
        if (n != 0) {
            n--;
            x ^= *words++;
        }
        x *= 69069;
        *p++ = x;
    }
}

/* 0x0038d07c (380 B) the next 624 numbers */
void RandomReload(void)
{
    u32 *p0 = g_random.state;
    u32 *p2 = g_random.state + 2;
    u32 *pM = g_random.state + M;
    u32 s0, s1;
    int j;

    if (g_random.index > N) RandomSeed(4357);
    g_random.index = 0;
    s0 = g_random.state[0];
    s1 = g_random.state[1];
    for (j = N - M; j != 0; j--) {
        *p0++ = *pM++ ^ (MIX(s0, s1) >> 1) ^ ((s1 & 1) ? K : 0);
        s0 = s1;
        s1 = *p2++;
    }
    pM = g_random.state;
    for (j = M - 1; j != 0; j--) {
        *p0++ = *pM++ ^ (MIX(s0, s1) >> 1) ^ ((s1 & 1) ? K : 0);
        s0 = s1;
        s1 = *p2++;
    }
    s1 = g_random.state[0];
    *p0 = *pM ^ (MIX(s0, s1) >> 1) ^ ((s1 & 1) ? K : 0);
}

/* 0x0038d1f8 (136 B) */
u32 RandomNext(void)
{
    u32 y;

    if (++g_random.index >= N) RandomReload();
    y = g_random.state[g_random.index];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9d2c5680u;
    y ^= (y << 15) & 0xefc60000u;
    return y ^ (y >> 18);
}

void RandomText(char *text, u32 size); /* 0x0038d280 */

void RandomStart(u32 seed); /* 0x0038d318 */

/* the hardware register of a timer (0x10000000 + 0x800 * n) */
static __inline__ unsigned long TimerCount(u32 address)
{
    return HW_READ32(address);
}

void RandomSeedLong(long seed); /* 0x0038d338 */

int LockCreate(Lock *l); /* 0x0038d3d0 */

int LockDestroy(Lock *l); /* 0x0038d41c */

int LockEnter(Lock *l, int *count); /* 0x0038d46c */

int LockTryEnter(Lock *l, int *count); /* 0x0038d514 */

int LockLeave(Lock *l, int *count); /* 0x0038d5e0 */

int CriticalEnter(void); /* 0x0038d688 */

int CriticalLeave(void); /* 0x0038d6a4 */

int LockSemaCreate(Lock *l); /* 0x0038d6c0 */

int LockSemaDelete(Lock *l); /* 0x0038d718 */

int LockSemaWait(Lock *l); /* 0x0038d744 */

int LockSemaPoll(Lock *l, u8 *taken); /* 0x0038d770 */

int LockSemaSignal(Lock *l); /* 0x0038d7d4 */

int ThreadSelf(int *id); /* 0x0038d800 */

int IntrDisable(void); /* 0x0038d838 */

int IntrEnable(void); /* 0x0038d860 */

// cc: 2.96 -O1 -G0
/* RT library: the uses of the random numbers (text, seed from the clocks), and a lock which one thread may take several times. */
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

void RandomSeed(u32 seed); /* 0x0038cfd0 */

void RandomSeedWords(u32 *words, u32 n); /* 0x0038d018 */

void RandomReload(void); /* 0x0038d07c */

u32 RandomNext(void); /* 0x0038d1f8 */

/* 0x0038d280 (152 B) */
void RandomText(char *text, u32 size)
{
    u32 i = 0;

    if (size != 0) {
        for (; i < size - 1; i++) text[i] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"[RandomNext() & 0x3f];
        text[size - 1] = 0;
    }
}

/* 0x0038d318 (32 B) */
void RandomStart(u32 seed)
{
    RandomSeedLong(seed);
}

/* the hardware register of a timer (0x10000000 + 0x800 * n) */
static __inline__ unsigned long TimerCount(u32 address)
{
    return HW_READ32(address);
}

/* 0x0038d338 (152 B) seed from the clocks and the four timers */
void RandomSeedLong(long seed)
{
    u32 words[64];

    words[0] = seed;
    timeRead(&words[1]);
    timeFormat(&words[3]);
    words[6] = TimerCount(0x10000000);
    words[7] = TimerCount(0x10000800);
    words[8] = TimerCount(0x10001000);
    words[9] = TimerCount(0x10001800);
    RandomSeedWords(words, 64);
}

/* 0x0038d3d0 (76 B) */
int LockCreate(Lock *l)
{
    int rc;

    if (l == 0) return 2;
    l->valid = 0;
    l->count = 0;
    l->owner = 0;
    rc = LockSemaCreate(l);
    if (rc != 0) return rc;
    l->valid = 1;
    return 0;
}

/* 0x0038d41c (80 B) */
int LockDestroy(Lock *l)
{
    int rc;

    if (l == 0) return 2;
    if (l->valid != 1) return 2;
    rc = LockSemaDelete(l);
    if (rc != 0) return rc;
    l->valid = 0;
    return 0;
}

/* 0x0038d46c (168 B) */
int LockEnter(Lock *l, int *count)
{
    int self;
    int rc;

    if (l == 0) return 2;
    if (l->valid != 1) return 2;
    rc = ThreadSelf(&self);
    if (rc != 0) return rc;
    if (l->count != 0 && self == l->owner) l->count++;
    else {
        rc = LockSemaWait(l);
        if (rc != 0) return rc;
        rc = ThreadSelf(&l->owner);
        if (rc != 0) return rc;
        l->count++;
    }
    if (count != 0) *count = l->count;
    return 0;
}

/* 0x0038d514 (204 B) *count stays 0 when another thread has it */
int LockTryEnter(Lock *l, int *count)
{
    u8 taken = 0;
    int self;
    int rc;

    if (l == 0) return 2;
    if (l->valid != 1) return 2;
    if (count == 0) return 2;
    *count = 0;
    rc = ThreadSelf(&self);
    if (rc != 0) return rc;
    if (l->count != 0 && self == l->owner) *count = ++l->count;
    else {
        rc = LockSemaPoll(l, &taken);
        if (rc != 0) return rc;
        if (taken == 1) {
            rc = ThreadSelf(&l->owner);
            if (rc != 0) return rc;
            *count = ++l->count;
        }
    }
    return 0;
}

/* 0x0038d5e0 (168 B) */
int LockLeave(Lock *l, int *count)
{
    int self;
    int rc;

    if (l == 0) return 2;
    if (l->valid != 1) return 2;
    rc = ThreadSelf(&self);
    if (rc != 0) return rc;
    if (self != l->owner) return 4;
    if (l->count == 0) return 5;
    l->count--;
    if (count != 0) *count = l->count;
    if (l->count == 0) {
        l->owner = 0;
        rc = LockSemaSignal(l);
        if (rc != 0) return rc;
    }
    return 0;
}

/* 0x0038d688 (28 B) */
int CriticalEnter(void)
{
    return IntrDisable();
}

/* 0x0038d6a4 (28 B) also disables: an error of the library */
int CriticalLeave(void)
{
    return IntrDisable();
}

/* 0x0038d6c0 (88 B) */
int LockSemaCreate(Lock *l)
{
    SemaParam p;
    int sema;

    if (l == 0) return 2;
    l->waiting = 0;
    p.maxCount = 1;
    p.initCount = 1;
    sema = CreateSema(&p);
    if (sema == -1) return 1;
    l->sema = sema;
    return 0;
}

/* 0x0038d718 (44 B) */
int LockSemaDelete(Lock *l)
{
    if (l == 0) return 2;
    if (DeleteSema(l->sema) == -1) return 1;
    return 0;
}

/* 0x0038d744 (44 B) */
int LockSemaWait(Lock *l)
{
    if (l == 0) return 2;
    if (WaitSema(l->sema) == -1) return 1;
    return 0;
}

/* 0x0038d770 (100 B) */
int LockSemaPoll(Lock *l, u8 *taken)
{
    if (l == 0) return 2;
    if (l->valid != 1) return 2;
    if (taken == 0) return 2;
    *taken = 0;
    if (PollSema(l->sema) != -1) *taken = 1;
    return 0;
}

/* 0x0038d7d4 (44 B) */
int LockSemaSignal(Lock *l)
{
    if (l == 0) return 2;
    if (SignalSema(l->sema) == -1) return 1;
    return 0;
}

/* 0x0038d800 (56 B) */
int ThreadSelf(int *id)
{
    if (id == 0) return 2;
    *id = GetThreadId();
    return 0;
}

/* 0x0038d838 (40 B) no vertical blank interrupts */
int IntrDisable(void)
{
    DisableIntc(2);
    DisableIntc(3);
    return 0;
}

/* 0x0038d860 (40 B) */
int IntrEnable(void)
{
    EnableIntc(2);
    EnableIntc(3);
    return 0;
}

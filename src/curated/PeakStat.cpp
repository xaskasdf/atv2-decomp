/* PeakStat.cpp - curated reconstruction of the code at 0x1458e0-0x145bff
 * (no asserts; our name): PeakStat, the highest value seen within a hold
 * time, timed in ms by the EE timer 0 (576 ticks a millisecond; its
 * overflows counted by PSXMain.cpp's interrupt handler). PSXRenderTarget.cpp
 * and the start-up code keep their statistics' peaks with it. Particles.cpp
 * ends before it; PhysicsBody.cpp follows at 0x145c00.
 *
 * Checked against the disassembly.
 */
#include "types.h"

extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 */
#define T0_COUNT                (*(volatile u32 *)0x10000000)

/* the highest value seen within holdMs (ms timestamps; PSXRenderTarget.cpp
   has the same view) */
typedef struct PeakStat {
    u32         time;               /* +0x0 when peak was set */
    s32         peak;               /* +0x4 */
    u32         holdMs;             /* +0x8 */
    u32         pad;
} PeakStat;

/* the time in ms: timer 0's count and its overflows (0xe100 counts each),
   read with the interrupts off (inlined) */
static inline u32 PeakStat_Now(void)
{
    u32 overflows, count;

    DIntr();
    overflows = g_timer0Overflows;
    count = T0_COUNT;
    EIntr();
    return (u32)((float)(count + overflows * 0xe100) * (1.0f / 576.0f));
}

/* 0x001458e0 (252 B) */
PeakStat *PeakStat_ctor(PeakStat *self, u32 holdMs)
{
    self->peak = 0;
    self->time = PeakStat_Now();
    self->holdMs = holdMs;
    return self;
}

/* 0x001459e0 (284 B) value becomes the peak when above it or once the
   peak is older than holdMs */
void PeakStat_Update(PeakStat *self, s32 value)
{
    u32 now = PeakStat_Now();

    if (value > self->peak || now - self->time > self->holdMs) {
        self->peak = value;
        self->time = now;
    }
}

/* 0x00145b00 (252 B) the same as the ctor (not called) */
PeakStat *PeakStat_Reset(PeakStat *self, u32 holdMs)
{
    self->peak = 0;
    self->time = PeakStat_Now();
    self->holdMs = holdMs;
    return self;
}

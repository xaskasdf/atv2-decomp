/* hires_meter.h - curated: HiResMeter (TU HiResMeter.cpp,
 * 0x136330-0x13675f), the profiler g_profiler: up to 150 named timers
 * shown on a page of the debug console after the last viewport of each
 * tick. Code registers a section by name once (a guarded static) through
 * the inline Profiler_Section; the timing itself is compiled out of this
 * build.
 */
#ifndef CURATED_HIRES_METER_H
#define CURATED_HIRES_METER_H

#include "curated/game_object.h"        /* GameObject */

#define HIRES_TIMERS            150

/* a named timer (0x50 B) */
typedef struct HiResTimer {
    u64         start;              /* +0x00 */
    float       calls;              /* +0x08 since it was last shown */
    float       ms;                 /* +0x0c */
    float       callsThisTick;      /* +0x10 */
    float       msThisTick;         /* +0x14 */
    float       msTotal;            /* +0x18 the ticks' msThisTick summed */
    float       ticks;              /* +0x1c shown */
    u8          pad20[4];
    float       peak;               /* +0x24 the longest call, ms */
    char        name[0x20];         /* +0x28 */
    s32         page;               /* +0x48 its console page (-1: the meter's) */
    u8          pad4c[4];
} HiResTimer;

/* HiResMeter (vtable 0x4522d0 : GameObject, 0x2f28 B; typeinfo 0x41e898) */
typedef struct HiResMeter {
    GameObject  base;               /* +0x000 */
    u8          enabled;            /* +0x030 */
    u8          pad31[3];
    float       msPerCount;         /* +0x034 1/576: timer 0's counts (slot 10) */
    s32         count;              /* +0x038 timers named */
    s32         current;            /* +0x03c the timer named last */
    s32         page;               /* +0x040 its console page (-1 until it is shown) */
    u8          pad44[4];
    HiResTimer  timers[HIRES_TIMERS]; /* +0x048 */
#ifdef __cplusplus
    /* the original's constructor (0x00136330, built with 0) and destructor (0x001363c0), compiled from
       HiResMeter_ctor / _dtor (config/symbol_aliases.csv): the static initializer 0x0044ca60 builds the
       profiler and registers the destructor */
    HiResMeter(s32 mode);
    ~HiResMeter();
#endif
} HiResMeter;

extern HiResMeter *g_profiler;                  /* 0x00404810 */

HiResMeter *HiResMeter_ctor(HiResMeter *self, int active);                      /* 0x00136330 */
HiResMeter *HiResMeter_dtor(HiResMeter *self, short flag);                      /* 0x001363c0 */
HiResMeter *HiResMeter_Self(HiResMeter *self);                                  /* 0x00136420 */
void  HiResMeter_ClearTick(HiResMeter *self);                                   /* 0x00136460 */
void  HiResMeter_Reset(HiResMeter *self, s32 i);                                /* 0x001364a0 */
void  HiResMeter_ResetAll(HiResMeter *self);                                    /* 0x001364e0 */
int   HiResMeter_Render3D(HiResMeter *self);                                    /* 0x00136530 */

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncat(char *dst, const char *src, u32 n);                       /* FUN_0036fdf8 */

/* name's timer, added when new (past 150, the last); it becomes the
   current one (inlined into each section's guarded static) */
static inline s32 Profiler_Section(const char *name)
{
    HiResMeter *p = g_profiler;
    s32 i;

    for (i = 0; i < p->count; i++) {
        if (strcmp(p->timers[i].name, name) == 0) {
            p->current = i;
            return i;
        }
    }
    if (!(p->count < HIRES_TIMERS))
        return HIRES_TIMERS - 1;
    p->timers[i].page = -1;
    strncat(p->timers[p->count].name, name, 0x1f);
    p->current = p->count;
    p->count++;
    return p->count - 1;
}

#endif

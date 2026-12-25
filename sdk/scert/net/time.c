// cc: 2.96 -O2 -G0
/* Clock of the network library: the EE's cycle counter and the real time clock */
#include "../../include/kernel.h"
#include "../../include/hw.h"
#include "net.h"

typedef struct TickClock { u32 sec, ticks, usec, last; } TickClock;
typedef struct WallClock { int sec, min, hour, day, month, year; u32 start; } WallClock;

#define TICKS_PER_SECOND 294912000

extern int iWakeupThread(int id); /* 0x0035b050 */
extern int sceCdReadClock(struct Clock *c);
extern u8 g_time_base_set; /* 0x004144f0 */
extern u8 g_tick_ready; /* 0x004144f8 */
extern u8 g_wall_ready; /* 0x004144f9 */

NetTime g_time_base; /* 0x00509650 */
TickClock g_tick; /* 0x00509658 */
WallClock g_wall; /* 0x00509668 */

int timeNow(NetTime *t);
int timeNowMs(u32 *ms);
int timeElapsedMs(NetTime *start, u32 *ms);
int timeToSec(NetTime *t, u32 *sec);
int timeToMs(NetTime *t, u32 *ms);
int timeToUs(NetTime *t, u32 *us);
int timeSinceBase(NetTime *out);
int timeSince(NetTime *start, NetTime *out);
int timeRead(NetTime *t);
int timeSleepTicks(u32 ms);
int timeFormat(char *text);
int timeElapsedSec(NetTime *start, u32 *sec);
int tickInit(void);
int tickUpdate(void);

/* 0x0037ef78 (24 B) the same as timeNowMs */
int timeGetMs(u32 *ms)
{
    return timeNowMs(ms);
}

/* 0x0037ef90 (72 B) milliseconds since the first use of the clock */
int timeNowMs(u32 *ms)
{
    NetTime t;
    int r;

    if (ms == 0) return TIME_ERR_ARG;
    r = timeSinceBase(&t);
    if (r == 0) r = timeToMs(&t, ms);
    return r;
}

/* 0x0037efd8 (72 B) seconds since the first use of the clock */
int timeNowSec(u32 *sec)
{
    NetTime t;
    int r;

    if (sec == 0) return TIME_ERR_ARG;
    r = timeSinceBase(&t);
    if (r == 0) r = timeToSec(&t, sec);
    return r;
}

/* 0x0037f020 (24 B) the same as timeNow */
int timeStart(NetTime *t)
{
    return timeNow(t);
}

/* 0x0037f038 (24 B) the time now, only good for differences */
int timeNow(NetTime *t)
{
    return timeRead(t);
}

/* 0x0037f050 (24 B) the same as timeElapsedMs */
int timeElapsed(NetTime *start, u32 *ms)
{
    return timeElapsedMs(start, ms);
}

/* 0x0037f068 (80 B) seconds since start */
int timeElapsedSec(NetTime *start, u32 *sec)
{
    NetTime t;
    int r;

    if (start == 0) return TIME_ERR_ARG;
    if (sec == 0) return TIME_ERR_ARG;
    r = timeSince(start, &t);
    if (r == 0) r = timeToSec(&t, sec);
    return r;
}

/* 0x0037f0b8 (80 B) milliseconds since start */
int timeElapsedMs(NetTime *start, u32 *ms)
{
    NetTime t;
    int r;

    if (start == 0) return TIME_ERR_ARG;
    if (ms == 0) return TIME_ERR_ARG;
    r = timeSince(start, &t);
    if (r == 0) r = timeToMs(&t, ms);
    return r;
}

/* 0x0037f108 (80 B) microseconds since start */
int timeElapsedUs(NetTime *start, u32 *us)
{
    NetTime t;
    int r;

    if (start == 0) return TIME_ERR_ARG;
    if (us == 0) return TIME_ERR_ARG;
    r = timeSince(start, &t);
    if (r == 0) r = timeToUs(&t, us);
    return r;
}

/* 0x0037f158 (96 B) waits without giving up the processor */
int timeDelay(u32 ms)
{
    NetTime start;
    u32 passed = 0;
    int r;

    r = timeStart(&start);
    if (r != 0) return r;
    while (passed < ms) {
        r = timeElapsed(&start, &passed);
        if (r != 0) return r;
    }
    return TIME_OK;
}

/* 0x0037f1b8 (80 B) now is the base; only once */
int timeSetBase(void)
{
    int r;

    if (g_time_base_set == 1) return TIME_ERR_FAILED;
    r = timeNow(&g_time_base);
    if (r == 0) g_time_base_set = 1;
    return r;
}

/* 0x0037f208 (216 B) out = b - a, or 0 when b is before a */
int timeDiff(NetTime *a, NetTime *b, NetTime *out)
{
    if (a == 0) return TIME_ERR_ARG;
    if (b == 0) return TIME_ERR_ARG;
    if (out == 0) return TIME_ERR_ARG;
    if (a->sec == b->sec) {
        if (a->usec > b->usec) {
            out->sec = 0;
            out->usec = 0;
            return TIME_OK;
        } else {
            out->sec = 0;
            out->usec = b->usec - a->usec;
        }
    } else if (a->sec < b->sec) {
        if (b->usec < a->usec) {
            out->sec = b->sec - a->sec - 1;
            out->usec = 1000000 - (a->usec - b->usec);
        } else {
            out->sec = b->sec - a->sec;
            out->usec = b->usec - a->usec;
        }
    } else {
        out->sec = 0;
        out->usec = 0;
        return TIME_OK;
    }
    return TIME_OK;
}

/* 0x0037f2e0 (80 B) to seconds */
int timeToSec(NetTime *t, u32 *sec)
{
    if (t == 0) return TIME_ERR_ARG;
    if (sec == 0) return TIME_ERR_ARG;
    *sec = t->sec;
    *sec += t->usec / 1000000;
    return TIME_OK;
}

/* 0x0037f330 (112 B) to milliseconds, up to 49 days */
int timeToMs(NetTime *t, u32 *ms)
{
    if (t == 0) return TIME_ERR_ARG;
    if (ms == 0) return TIME_ERR_ARG;
    if (t->sec > 0xffffffff / 1000 - 2) return TIME_ERR_TOO_LONG;
    *ms = t->sec * 1000 + t->usec / 1000;
    return TIME_OK;
}

/* 0x0037f3a0 (72 B) to microseconds, up to 71 minutes */
int timeToUs(NetTime *t, u32 *us)
{
    if (t == 0) return TIME_ERR_ARG;
    if (us == 0) return TIME_ERR_ARG;
    if (t->sec >= 4293) return TIME_ERR_TOO_LONG;
    *us = t->sec * 1000000 + t->usec;
    return TIME_OK;
}

/* 0x0037f3e8 (88 B) the time since the base, which the first call sets */
int timeSinceBase(NetTime *out)
{
    int r;

    if (out == 0) return TIME_ERR_ARG;
    if (g_time_base_set == 0) {
        r = timeSetBase();
        if (r != 0) return r;
    }
    r = timeSince(&g_time_base, out);
    if (r != 0) return r;
    return r;
}

/* 0x0037f440 (96 B) the time since start */
int timeSince(NetTime *start, NetTime *out)
{
    NetTime now;
    int r;

    if (start == 0) return TIME_ERR_ARG;
    if (out == 0) return TIME_ERR_ARG;
    r = timeNow(&now);
    if (r == 0) r = timeDiff(start, &now, out);
    return r;
}

/* 0x0037f4a0 (24 B) lets other threads run for ms */
int timeSleep(u32 ms)
{
    return timeSleepTicks(ms);
}

/* 0x0037f4b8 (24 B) the same as timeFormat */
int timeGetText(char *text)
{
    return timeFormat(text);
}

/* 0x0037f4d0 (80 B) the wall clock as text, in a buffer of its own */
char *timeText(void)
{
    static char text[9];         /* 0x00509640 */

    if (timeGetText(text) != 0) strcpy(text, "00:00:00");
    return text;
}

/* 0x0037f520 (88 B) reads the tick clock */
int timeRead(NetTime *t)
{
    if (t == 0) return TIME_ERR_ARG;
    if (tickUpdate() != 0) return TIME_ERR_FAILED;
    t->sec = g_tick.sec;
    t->usec = g_tick.usec;
    return TIME_OK;
}

void timeWakeup(int id, u16 time, void *thread);

/* 0x0037f578 (272 B) sleeps with alarms, which count horizontal lines */
int timeSleepTicks(u32 ms)
{
    float lines;
    u16 n;

    lines = (float)ms * 0.015734f;
    while (lines > 0.0) {
        if (lines > 65535.0f) {
            n = 65535;
            lines -= 65535.0f;
        } else {
            n = (u32)lines;
            lines = 0;
        }
        SetAlarm(n, timeWakeup, (void *)GetThreadId());
        SleepThread();
    }
    return TIME_OK;
}

#define BCD(x) (((x) >> 4) * 10 + ((x) & 15))

/* 0x0037f688 (592 B) "hh:mm:ss" of the wall clock */
int timeFormat(char *text)
{
    WallClock w;
    struct Clock c;
    u32 now;

    if (text == 0) return TIME_ERR_ARG;
    if (g_wall_ready == 0) {
        sceCdReadClock(&c);
        sceScfGetLocalTimefromRTC(&c);
        g_wall.sec = BCD(c.second);
        g_wall.min = BCD(c.minute);
        g_wall.hour = BCD(c.hour);
        g_wall.day = BCD(c.day);
        g_wall.month = BCD(c.month);
        g_wall.year = BCD(c.year);
        if (timeNowSec(&g_wall.start) != 0) return TIME_ERR_FAILED;
        g_wall_ready = 1;
    }
    w = g_wall;
    if (timeNowSec(&now) != 0) return TIME_ERR_FAILED;
    w.sec += now - g_wall.start;
    w.min += (u32)w.sec / 60;
    w.sec = (u32)w.sec % 60;
    w.hour += (u32)w.min / 60;
    w.min = (u32)w.min % 60;
    w.hour = (u32)w.hour % 24;
    sprintf(text, "%02d:%02d:%02d", w.hour, w.min, w.sec);
    return TIME_OK;
}

/* 0x0037f8d8 (24 B) the same as timeElapsedSec */
int timeSecondsSince(NetTime *start, u32 *sec)
{
    return timeElapsedSec(start, sec);
}

/* 0x0037f8f0 (24 B) the same as timeElapsedMs */
int timeMillisecondsSince(NetTime *start, u32 *ms)
{
    return timeElapsedMs(start, ms);
}

/* 0x0037f908 (16 B) the cycle counter */
u32 tickCount(void)
{
#ifdef SDK_PORTABLE
    extern long clock(void);        /* a million per second on other systems */

    return (u32)((unsigned long long)clock() * TICKS_PER_SECOND / 1000000);
#else
    u32 v;

    v = cop0_count();
    sync_pipeline();
    return v;
#endif
}

/* 0x0037f918 (96 B) the tick clock starts at 0 */
int tickInit(void)
{
    if (g_tick_ready == 0) {
        g_tick.sec = 0;
        g_tick.ticks = 0;
        g_tick.usec = 0;
        g_tick.last = tickCount();
        g_tick_ready = 1;
    }
    return TIME_OK;
}

/* 0x0037f978 (272 B) adds the cycles since the last call; must be called before the counter goes round */
int tickUpdate(void)
{
    u32 now, passed;

    if (g_tick_ready == 0) {
        if (tickInit() != 0) return TIME_ERR_FAILED;
    }
    now = tickCount();
    passed = now - g_tick.last;
    g_tick.last = now;
    if (passed != 0) {
        g_tick.ticks += passed;
        while (g_tick.ticks > TICKS_PER_SECOND) {
            g_tick.sec++;
            g_tick.ticks -= TICKS_PER_SECOND;
        }
        g_tick.usec = (u32)((float)g_tick.ticks * 0.0033908419f);
    }
    return TIME_OK;
}

/* 0x0037fa88 (24 B) the alarm of timeSleepTicks */
void timeWakeup(int id, u16 time, void *thread)
{
    iWakeupThread((int)thread);
}

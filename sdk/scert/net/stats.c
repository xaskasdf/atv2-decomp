// cc: 2.96 -O2 -G0
/* Traffic per second of the network library */
#include "net.h"

extern NetStats g_net_stats; /* 0x00505540 */
NetTime g_stats_print_time; /* 0x00505578 */
extern int timeStart(NetTime *t); /* 0x0037f020 */
extern int timeElapsedMs(NetTime *t, u32 *ms); /* 0x0037f0b8 */
int statsUpdate(void);
int rateUpdate(NetRate *r, u32 ms);

/* 0x0037dc08 (136 B) sets all counters to 0 */
int statsStart(void)
{
    g_net_stats.sends.count = 0;
    g_net_stats.sends.rate = 0;
    g_net_stats.sends.peak = 0;
    g_net_stats.sentBytes.count = 0;
    g_net_stats.sentBytes.rate = 0;
    g_net_stats.sentBytes.peak = 0;
    g_net_stats.receives.count = 0;
    g_net_stats.receives.rate = 0;
    g_net_stats.receives.peak = 0;
    g_net_stats.receivedBytes.count = 0;
    g_net_stats.receivedBytes.rate = 0;
    g_net_stats.receivedBytes.peak = 0;
    if (timeStart(&g_net_stats.start) != 0) return SOCK_ERR_FAILED;
    g_stats_print_time = g_net_stats.start;
    return SOCK_OK;
}

/* 0x0037dc90 (120 B) one more send or receive; overhead: bytes of headers */
int statsAdd(u32 sent, u32 received, u32 overhead)
{
    int r;
    if (sent != 0) {
        g_net_stats.sends.count++;
        g_net_stats.sentBytes.count += sent + overhead;
    }
    if (received != 0) {
        g_net_stats.receives.count++;
        g_net_stats.receivedBytes.count += received + overhead;
    }
    r = statsUpdate();
    if (r != 0) return r;
    return r;
}

/* 0x0037dd08 (168 B) new rates, once a second */
int statsUpdate(void)
{
    u32 ms;
    int r;

    if (timeElapsedMs(&g_net_stats.start, &ms) != 0) return SOCK_ERR_FAILED;
    if (ms > 1000) {
        r = rateUpdate(&g_net_stats.sends, ms);
        if (r != 0) return r;
        r = rateUpdate(&g_net_stats.sentBytes, ms);
        if (r != 0) return r;
        r = rateUpdate(&g_net_stats.receives, ms);
        if (r != 0) return r;
        r = rateUpdate(&g_net_stats.receivedBytes, ms);
        if (r != 0) return r;
        if (timeStart(&g_net_stats.start) != 0) return SOCK_ERR_FAILED;
    }
    return SOCK_OK;
}

/* 0x0037ddb0 (176 B) what was counted in ms, as a number per second */
int rateUpdate(NetRate *r, u32 ms)
{
    if (r == 0) return SOCK_ERR_ARG;
    if (ms != 0) r->rate = (float)r->count / ((float)ms / 1000.0f);
    else r->rate = 0;
    if (r->rate > r->peak) r->peak = r->rate;
    r->count = 0;
    return SOCK_OK;
}

/* 0x0037de60 (312 B) prints the rates, once a second */
int statsPrint(void)
{
    u32 ms;

    if (timeElapsedMs(&g_stats_print_time, &ms) != 0) return SOCK_ERR_FAILED;
    if (ms > 1000) {
        printf("     sends/sec: %9.2f, %9.2f max\n", g_net_stats.sends.rate, g_net_stats.sends.peak);
        printf("bytes sent/sec: %9.2f, %9.2f max\n", g_net_stats.sentBytes.rate, g_net_stats.sentBytes.peak);
        printf("     recvs/sec: %9.2f, %9.2f max\n", g_net_stats.receives.rate, g_net_stats.receives.peak);
        printf("bytes recv/sec: %9.2f, %9.2f max\n", g_net_stats.receivedBytes.rate, g_net_stats.receivedBytes.peak);
        printf("\n");
        if (timeStart(&g_stats_print_time) != 0) return SOCK_ERR_FAILED;
    }
    return SOCK_OK;
}

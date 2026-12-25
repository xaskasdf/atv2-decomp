// cc: 2.9+2.96 -O2 -G0
/* libkernl: memory of the I/O processor, through its heap server (0x80000003). */
#include "../include/kernel.h"

struct LoadArg {
    void *addr;
    char path[252];
};

enum {
    HEAP_ALLOC = 1, HEAP_FREE, HEAP_LOAD, HEAP_ALLOC_SYS, HEAP_MEM_SIZE, HEAP_MAX_FREE, HEAP_TOTAL_FREE,
    HEAP_BLOCK_TOP, HEAP_BLOCK_SIZE
};

extern int s_heapReady; /* 0x00410b98 */
struct ClientData s_heapClient; /* 0x00501940 */
int s_heapRes; /* 0x00501980 */
int s_heapArg[3]; /* 0x005019c0 */
struct LoadArg s_loadArg; /* 0x00501a00 */

#define HEAP_CALL(fn, arg, size) sceSifCallRpc(&s_heapClient, fn, 0, arg, size, &s_heapRes, 4, 0, 0)

/* 0x00361008 (136 B) */
int sceSifInitIopHeap(void)
{
    int i;

    while (1) {
        if (sceSifBindRpc(&s_heapClient, 0x80000003, 0) < 0)
            return -1;
        if (s_heapClient.serve) {
            s_heapReady = 0;
            break;
        }
        i = 0x100000;
        while (--i != -1)
            ;
    }
    return 0;
}

/* 0x00361090 (112 B) */
void *sceSifAllocIopHeap(int size)
{
    if (s_heapReady < 0)
        return 0;
    s_heapArg[0] = size;
    if (HEAP_CALL(HEAP_ALLOC, s_heapArg, 4) < 0)
        return 0;
    return (void *)s_heapRes;
}

/* 0x00361100 (128 B) */
void *sceSifAllocSysMemory(int type, int size, void *addr)
{
    if (s_heapReady < 0)
        return 0;
    s_heapArg[0] = size;
    s_heapArg[1] = type;
    s_heapArg[2] = (int)addr;
    if (HEAP_CALL(HEAP_ALLOC_SYS, s_heapArg, 12) < 0)
        return 0;
    return (void *)s_heapRes;
}

/* 0x00361180 (120 B) */
int sceSifFreeSysMemory(void *p)
{
    if (s_heapReady < 0)
        return 0;
    s_heapArg[0] = (int)p;
    if (HEAP_CALL(HEAP_FREE, s_heapArg, 4) < 0)
        return -1;
    return s_heapRes;
}

/* 0x003611f8 (32 B) */
int sceSifFreeIopHeap(void *p)
{
    return sceSifFreeSysMemory(p);
}

/* 0x00361218 (240 B) load a file into the I/O processor's memory */
int sceSifLoadIopHeap(const char *path, void *addr)
{
    int i;

    if (s_heapReady < 0)
        return 0;
    for (i = 0; i < 252; i++)
        if ((s_loadArg.path[i] = path[i]) == 0)
            break;
    if (i == 252) {
        i = 251;
        s_loadArg.path[251] = 0;
    }
    s_loadArg.addr = addr;
    s_loadArg.path[251] = 0;
    if (HEAP_CALL(HEAP_LOAD, &s_loadArg, i + 5) < 0)
        return -1;
    return s_heapRes;
}

/* 0x00361308 (112 B) */
u_int sceSifQueryMemSize(void)
{
    if (s_heapReady < 0)
        return 0;
    if (HEAP_CALL(HEAP_MEM_SIZE, 0, 0) < 0)
        return 0xffffffff;
    return s_heapRes;
}

/* 0x00361378 (112 B) */
u_int sceSifQueryMaxFreeMemSize(void)
{
    if (s_heapReady < 0)
        return 0;
    if (HEAP_CALL(HEAP_MAX_FREE, 0, 0) < 0)
        return 0xffffffff;
    return s_heapRes;
}

/* 0x003613e8 (112 B) */
u_int sceSifQueryTotalFreeMemSize(void)
{
    if (s_heapReady < 0)
        return 0;
    if (HEAP_CALL(HEAP_TOTAL_FREE, 0, 0) < 0)
        return 0xffffffff;
    return s_heapRes;
}

/* 0x00361458 (128 B) */
u_int sceSifQueryBlockTopAddress(void *p)
{
    if (s_heapReady < 0)
        return 0;
    s_heapArg[0] = (int)p;
    if (HEAP_CALL(HEAP_BLOCK_TOP, s_heapArg, 4) < 0)
        return 0xffffffff;
    return s_heapRes;
}

/* 0x003614d8 (128 B) */
u_int sceSifQueryBlockSize(void *p)
{
    if (s_heapReady < 0)
        return 0;
    s_heapArg[0] = (int)p;
    if (HEAP_CALL(HEAP_BLOCK_SIZE, s_heapArg, 4) < 0)
        return 0xffffffff;
    return s_heapRes;
}

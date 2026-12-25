/* The lowest layer of the RT library: memory, clock, sockets, rings, locks. Names are ours, from what the code does. */
#ifndef NET_H
#define NET_H
#include "types.h"

typedef struct NetTime { u32 sec, usec; } NetTime;
typedef struct NetType { int kind, size; } NetType;         /* kind: 0 stream, 1 datagrams, 2 stream server?, 3 short messages; size: of the largest datagram */

typedef struct NetSocket {
    u8 valid;                                               /* 0x00 */
    u8 open;                                                /* 0x01 */
    int device;                                             /* 0x04: handle of the device layer */
    NetType type;                                           /* 0x08 */
    u16 port;                                               /* 0x10 */
} NetSocket;

typedef struct NetRate { u32 count; float rate, peak; } NetRate;       /* in this second; per second; the highest so far */
typedef struct NetStats { NetTime start; NetRate sends, sentBytes, receives, receivedBytes; } NetStats;

typedef struct Ring {                                       /* 24 B */
    u32 read, write;
    u32 size;
    u32 used;                                               /* 0x0c */
    u8 *data;                                               /* 0x10 */
    void *scratch;
} Ring;

typedef struct AlignedMem { void *base, *ptr; } AlignedMem;

typedef struct Lock { u8 b[32]; } Lock;

/* functions */
extern int memAlloc(void **out, unsigned long size); /* 0x0037ccb0 */
extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */
extern int memFree(void *p); /* 0x0037cd98 */
extern int memAllocAlignedRaw(AlignedMem *m, u32 size, u16 align); /* 0x0037cdf0 */
extern int memAllocAligned(AlignedMem *m, u32 size, u16 align); /* 0x0037ce80 */
extern int memFreeAligned(AlignedMem *m); /* 0x0037cef0 */
extern int memAlignAddress(u32 *out, u32 address, u16 align); /* 0x0037cf58 */
extern const char *netGetVersionText(void); /* 0x0037d0c8 */
extern int netGetVersion(char *out, short size); /* 0x0037d0d8 */
extern int netInit(void); /* 0x0037d230 */
extern int netShutdown(void); /* 0x0037d290 */
extern int netOpen(NetSocket **out, char *address, u16 port, NetType *type); /* 0x0037d2d8 */
extern int netClose(NetSocket *handle); /* 0x0037d3c8 */
extern int netSend(NetSocket *handle, void *buf, u16 size, u16 *sent); /* 0x0037d430 */
extern int netSendTo(NetSocket *handle, char *address, u16 port, void *buf, u16 size, u16 *sent); /* 0x0037d4d8 */
extern int netSendShort(NetSocket *handle, u8 *done, char *address, u16 value); /* 0x0037d5a0 */
extern int netRecv(NetSocket *handle, void *buf, u16 size, u16 *received); /* 0x0037d648 */
extern int netRecvFrom(NetSocket *handle, char *address, u16 *port, void *buf, u16 size, u16 *received); /* 0x0037d6f0 */
extern int netRecvShort(NetSocket *handle, u8 *done, char *address, u16 *value); /* 0x0037d7b8 */
extern int netPending(NetSocket *handle, u16 *size); /* 0x0037d880 */
extern int netGetLocalAddress(char *out); /* 0x0037d8d8 */
extern int netGetGateway(char *out); /* 0x0037d8f0 */
extern int netResolve(char *name, char *address); /* 0x0037d908 */
extern int netGetPeer(NetSocket *handle, char *address); /* 0x0037d920 */
extern int netGetStats(NetStats *out); /* 0x0037d990 */
extern int netReset(void); /* 0x0037da40 */
extern int netGetDevice(NetSocket *handle, int **device); /* 0x0037da58 */
extern int netAllocSocket(NetSocket **out); /* 0x0037dab8 */
extern int netFreeSocket(NetSocket *s); /* 0x0037db28 */
extern int netFromHandle(NetSocket *handle, NetSocket **out); /* 0x0037db58 */
extern int netGetSocket(NetSocket *handle, NetSocket **out); /* 0x0037db70 */
extern int netIsOpen(NetSocket *s); /* 0x0037dbc0 */
extern int netDefaultType(NetType *t); /* 0x0037dbf0 */
extern int statsStart(void); /* 0x0037dc08 */
extern int statsAdd(u32 sent, u32 received, u32 overhead); /* 0x0037dc90 */
extern int statsUpdate(void); /* 0x0037dd08 */
extern int rateUpdate(NetRate *r, u32 ms); /* 0x0037ddb0 */
extern int statsPrint(void); /* 0x0037de60 */
extern int timeGetMs(u32 *ms); /* 0x0037ef78 */
extern int timeNowMs(u32 *ms); /* 0x0037ef90 */
extern int timeNowSec(u32 *sec); /* 0x0037efd8 */
extern int timeStart(NetTime *t); /* 0x0037f020 */
extern int timeNow(NetTime *t); /* 0x0037f038 */
extern int timeElapsed(NetTime *start, u32 *ms); /* 0x0037f050 */
extern int timeElapsedSec(NetTime *start, u32 *sec); /* 0x0037f068 */
extern int timeElapsedMs(NetTime *start, u32 *ms); /* 0x0037f0b8 */
extern int timeElapsedUs(NetTime *start, u32 *us); /* 0x0037f108 */
extern int timeDelay(u32 ms); /* 0x0037f158 */
extern int timeSetBase(void); /* 0x0037f1b8 */
extern int timeDiff(NetTime *a, NetTime *b, NetTime *out); /* 0x0037f208 */
extern int timeToSec(NetTime *t, u32 *sec); /* 0x0037f2e0 */
extern int timeToMs(NetTime *t, u32 *ms); /* 0x0037f330 */
extern int timeToUs(NetTime *t, u32 *us); /* 0x0037f3a0 */
extern int timeSinceBase(NetTime *out); /* 0x0037f3e8 */
extern int timeSince(NetTime *start, NetTime *out); /* 0x0037f440 */
extern int timeSleep(u32 ms); /* 0x0037f4a0 */
extern int timeGetText(char *text); /* 0x0037f4b8 */
extern char *timeText(void); /* 0x0037f4d0 */
extern int timeRead(NetTime *t); /* 0x0037f520 */
extern int timeSleepTicks(u32 ms); /* 0x0037f578 */
extern int timeFormat(char *text); /* 0x0037f688 */
extern int timeSecondsSince(NetTime *start, u32 *sec); /* 0x0037f8d8 */
extern int timeMillisecondsSince(NetTime *start, u32 *ms); /* 0x0037f8f0 */
extern u32 tickCount(void); /* 0x0037f908 */
extern int tickInit(void); /* 0x0037f918 */
extern int tickUpdate(void); /* 0x0037f978 */
extern void timeWakeup(int id, u16 time, void *thread); /* 0x0037fa88 */
extern int ringInit(Ring *r, u32 size, void *scratch); /* 0x00383ad0 */
extern int ringFree(Ring *r); /* 0x00383b70 */
extern int ringReset(Ring *r); /* 0x00383bc0 */
extern int ringSkip(Ring *r, u32 n); /* 0x00383be0 */
extern int ringAdvance(Ring *r, u32 n); /* 0x00383c88 */
extern int ringPut(Ring *r, const u8 *src, u32 n); /* 0x00383d30 */
extern int ringPeek(u8 *dst, Ring *r, u32 n); /* 0x00383e40 */
extern int ringAlign(Ring *r, u8 move); /* 0x00383f20 */
extern int ringAlignWith(Ring *r, u8 move, void *scratch); /* 0x00383f70 */
extern int ringGetUsed(Ring *r, u32 *n); /* 0x00384040 */
extern int ringGetUsedRun(Ring *r, u32 *n); /* 0x00384068 */
extern int ringGetFree(Ring *r, u32 *n); /* 0x003840c0 */
extern int ringGetFreeRun(Ring *r, u32 *n); /* 0x003840f0 */
extern int ringGetReadPointer(Ring *r, u8 **p); /* 0x00384140 */
extern int ringGetWritePointer(Ring *r, u8 **p); /* 0x003841b0 */
extern int ringIsWrapped(Ring *r, u8 *wrapped); /* 0x00384220 */
extern int LockCreate(Lock *lock); /* 0x0038d3d0 */
extern int LockDestroy(Lock *lock); /* 0x0038d41c */
extern int LockEnter(Lock *lock, int timeout); /* 0x0038d46c */
extern int LockLeave(Lock *lock, int count); /* 0x0038d5e0 */
#endif

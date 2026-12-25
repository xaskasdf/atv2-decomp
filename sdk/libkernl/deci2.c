// cc: 2.9+2.96 -O2 -G0
/* libkernl: the calls of the debugger's protocol (DECI2). Each packs its arguments and makes one system call. */
#include "../include/kernel.h"

char s_handlerBuf[48]; /* 0x004fe210 */

/* 0x0035b200 (72 B) open a protocol: its events go to the handler */
int sceDeci2Open(u_short protocol, void *opt, void (*handler)(int event, int param, void *opt))
{
    struct { int protocol; void *opt; void *handler; void *buf; } a;

    a.protocol = protocol;
    a.opt = opt;
    a.handler = handler;
    a.buf = UNCACHED(s_handlerBuf);
    return Deci2Call(1, &a);
}

/* 0x0035b248 (40 B) */
int sceDeci2Close(int s)
{
    struct { int s; } a;

    a.s = s;
    return Deci2Call(2, &a);
}

/* 0x0035b270 (48 B) ask for a send: the handler gets the event when the line is free */
int sceDeci2ReqSend(int s, char dest)
{
    struct { int s; int dest; } a;

    a.s = s;
    a.dest = dest;
    return Deci2Call(3, &a);
}

/* 0x0035b2a0 (40 B) */
void sceDeci2Poll(int s)
{
    struct { int s; } a;

    a.s = s;
    Deci2Call(4, &a);
}

/* 0x0035b2c8 (56 B) read, from the handler */
int sceDeci2ExRecv(int s, void *buf, u_short len)
{
    struct { int s; void *buf; int len; } a;

    a.s = s;
    a.buf = buf;
    a.len = len;
    return Deci2Call(-5, &a);
}

/* 0x0035b300 (56 B) write, from the handler */
int sceDeci2ExSend(int s, void *buf, u_short len)
{
    struct { int s; void *buf; int len; } a;

    a.s = s;
    a.buf = buf;
    a.len = len;
    return Deci2Call(-6, &a);
}

/* 0x0035b338 (48 B) */
int sceDeci2ExReqSend(int s, char dest)
{
    struct { int s; int dest; } a;

    a.s = s;
    a.dest = dest;
    return Deci2Call(-7, &a);
}

/* 0x0035b368 (40 B) */
int sceDeci2ExLock(int s)
{
    struct { int s; } a;

    a.s = s;
    return Deci2Call(-8, &a);
}

/* 0x0035b390 (40 B) */
int sceDeci2ExUnLock(int s)
{
    struct { int s; } a;

    a.s = s;
    return Deci2Call(-9, &a);
}

/* 0x0035b3b8 (40 B) a line for the kernel's console */
int kputs(const char *s)
{
    struct { const char *s; } a;

    a.s = s;
    return Deci2Call(16, &a);
}

/* libkernl: what sifmrpc.c and sifminit.c share: the packets of the remote calls for several threads. */
#ifndef SDK_LIBMRPC_SIFMRPC_H
#define SDK_LIBMRPC_SIFMRPC_H

#include "../include/kernel.h"

struct MPacket {
    int hdr[4];
    int rec;                    /* 1: in use, 4: it always is; the index is in the high half */
    struct MPacket *addr;
    int pid;
    struct MClient *client;
    u_int cid;                  /* of a request: the server's number, or the function's */
    int arg[3];                 /* bind: the server thread's buffer, stack and priority; call: sizes and the answer's place */
    int wait;
    int serve;
    int pad[2];
};

struct MData {
    int pid;
    struct MPacket *table;
    int nTable;
    int tableNext;              /* these two are only set to 0 */
    int serial;
};

void _sceSifMEndHandler(struct MPacket *p, void *arg);

#endif

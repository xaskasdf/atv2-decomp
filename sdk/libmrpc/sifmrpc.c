// cc: 2.9+2.96 -O2 -G0 -fno-strict-aliasing
/* libkernl: remote procedure calls for several threads: each bound client has its own server thread on the other
   processor, and a semaphore which lets one call at a time in. */
#include "sifmrpc.h"

#define CMD_M_BIND 0x80000019
#define CMD_M_CALL 0x8000001a
#define CMD_M_OTHER 0x8000001c
#define CMD_M_UNBIND 0x8000001d

#define MPACKET_SIZE 64
#define RPCM_NOWAIT 1

#define ERR_PACKET -1
#define ERR_SEND -2
#define ERR_SEMA -3

extern struct MData s_mrpc; /* 0x00503800 */

/* 0x00363e00 (168 B) take a free packet */
struct MPacket *_sceSifMGetPacket(struct MData *d)
{
    struct MPacket *p;
    int i, pid;

    DIntr();
    p = d->table;
    for (i = 0; i < d->nTable; i++, p++) {
        if ((p->rec & 1) == 0) {
            p->rec = (i << 16) | 5;
            if (++d->pid == 1)
                pid = d->pid++;
            else
                pid = d->pid;
            p->addr = p;
            p->pid = pid;
            EIntr();
            return p;
        }
    }
    EIntr();
    return 0;
}

/* 0x00363ea8 (32 B) */
void _sceSifMFreePacket(struct MPacket *p)
{
    p->pid = 0;
    p->rec &= 0xfffffffe;
}

/* 0x00363ec8 (264 B) a request has been answered */
void _sceSifMEndHandler(struct MPacket *p, void *arg)
{
    struct MClient *c;

    switch (p->cid) {
    case CMD_M_CALL:
        c = p->client;
        if (c->endFn)
            c->endFn(c->endArg);
        iSignalSema(c->lock);
        break;
    case CMD_M_BIND:
        c = p->client;
        c->serve = p->arg[0];
        c->buf = p->arg[1];
        c->cbuf = p->arg[2];
        iSignalSema(c->lock);
        break;
    case CMD_M_UNBIND:
        c = p->client;
        c->result = p->arg[0];
        iSignalSema(c->lock);
        break;
    case CMD_M_OTHER:
        break;
    }
    c = p->client;
    if (c->sema >= 0)
        iSignalSema(c->sema);
    _sceSifMFreePacket(c->pkt);
    c->pkt = 0;
}

/* 0x00363fd0 (40 B) */
int sceSifMBindRpc(struct MClient *c, int sid, int mode)
{
    return sceSifMBindRpcParam(c, sid, mode, 2048, 8192, 32);
}

/* 0x00363ff8 (432 B) */
int sceSifMBindRpcParam(struct MClient *c, int sid, int mode, int buffer, int stack, int priority)
{
    struct SemaParam sp;
    struct MPacket *p;
    int sema;

    if (mode) {
        scePrintf("mode must be 0 in this version.\n");
        return -1;
    }
    sp.initCount = 1;
    sp.maxCount = 1;
    sp.option = 0;
    c->lock = CreateSema(&sp);
    if (c->lock < 0)
        return ERR_SEMA;
    WaitSema(c->lock);
    c->command = sid;
    c->serve = 0;
    c->bufferSize = buffer;
    c->stackSize = stack;
    c->priority = priority;
    p = _sceSifMGetPacket(&s_mrpc);
    if (p == 0) {
        DeleteSema(c->lock);
        return ERR_PACKET;
    }
    c->pid = p->pid;
    c->pkt = p;
    p->cid = sid;
    p->arg[0] = buffer;
    p->arg[1] = stack;
    p->arg[2] = priority;
    p->addr = p;
    p->client = c;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    sema = CreateSema(&sp);
    c->sema = sema;
    if (sema < 0) {
        _sceSifMFreePacket(p);
        DeleteSema(c->lock);
        return ERR_SEMA;
    }
    if (sceSifSendCmd(CMD_M_BIND, p, MPACKET_SIZE, 0, 0, 0) == 0) {
        _sceSifMFreePacket(p);
        DeleteSema(sema);
        DeleteSema(c->lock);
        return ERR_SEND;
    }
    WaitSema(sema);
    DeleteSema(sema);
    if (c->serve == 0)
        DeleteSema(c->lock);
    return 0;
}

/* 0x003641a8 (288 B) */
int sceSifMUnBindRpc(struct MClient *c, int mode)
{
    struct SemaParam sp;
    struct MPacket *p;
    int sema;

    if (mode) {
        scePrintf("mode must be 0 in this version.\n");
        return -1;
    }
    WaitSema(c->lock);
    p = _sceSifMGetPacket(&s_mrpc);
    if (p == 0)
        return ERR_PACKET;
    c->pid = p->pid;
    c->pkt = p;
    p->cid = c->command;
    p->addr = p;
    p->client = c;
    p->arg[0] = c->serve;
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    sema = CreateSema(&sp);
    c->sema = sema;
    if (sema < 0) {
        _sceSifMFreePacket(p);
        return ERR_SEMA;
    }
    if (sceSifSendCmd(CMD_M_UNBIND, p, MPACKET_SIZE, 0, 0, 0) == 0) {
        _sceSifMFreePacket(p);
        DeleteSema(sema);
        return ERR_SEND;
    }
    WaitSema(sema);
    DeleteSema(sema);
    DeleteSema(c->lock);
    return c->result;
}

/* 0x003642c8 (616 B) */
int sceSifMCallRpc(struct MClient *c, int fno, int mode, void *send, int ssize, void *recv, int rsize,
                   void (*endFn)(void *), void *endArg)
{
    struct SemaParam sp;
    struct MPacket *p;
    int sema;

    if (mode) {
        scePrintf("mode must be 0 in this version.\n");
        return -1;
    }
    WaitSema(c->lock);
    if ((int)send & 63) {
        scePrintf("%s: send buffer addr is not 64 byte align. %08x=n", "sceSifMCallRpc", send);
        return -1;
    }
    if ((int)recv & 63) {
        scePrintf("%s: receive buffer addr is not 64 byte align. %08x=n", "sceSifMCallRpc", recv);
        return -1;
    }
    p = _sceSifMGetPacket(&s_mrpc);
    if (p == 0)
        return ERR_PACKET;
    c->pid = p->pid;
    c->endArg = endArg;
    c->pkt = p;
    c->endFn = endFn;
    p->cid = fno;
    p->addr = p;
    p->arg[0] = ssize;
    p->arg[1] = (int)recv;
    p->arg[2] = rsize;
    p->client = c;
    p->serve = c->serve;
    if (send == recv)
        sceSifWriteBackDCache(send, ssize < rsize ? rsize : ssize);
    else {
        if (ssize > 0)
            sceSifWriteBackDCache(send, ssize);
        if (rsize > 0)
            sceSifWriteBackDCache(recv, rsize);
    }
    if (mode & RPCM_NOWAIT) {
        if (endFn == 0)
            p->wait = 0;
        else
            p->wait = 1;
        c->sema = -1;
        if (sceSifSendCmd(CMD_M_CALL, p, MPACKET_SIZE, send, (void *)c->buf, ssize) == 0) {
            _sceSifMFreePacket(p);
            return ERR_SEND;
        }
        return 0;
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = 0;
    sema = CreateSema(&sp);
    c->sema = sema;
    if (sema < 0) {
        _sceSifMFreePacket(p);
        return ERR_SEMA;
    }
    p->wait = 1;
    if (sceSifSendCmd(CMD_M_CALL, p, MPACKET_SIZE, send, (void *)c->buf, ssize) == 0) {
        _sceSifMFreePacket(p);
        DeleteSema(sema);
        return ERR_SEND;
    }
    WaitSema(sema);
    DeleteSema(sema);
    return 0;
}

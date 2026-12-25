// cc: 2.9+2.96 -O2 -G0
/* libkernl: remote procedure calls between the two processors, on top of the commands. A client binds itself to a server's
   number, then calls it: each request is a 64-byte packet from a table, answered by command 0x80000008. */
#include "../include/kernel.h"

#define RPC_PACKET_SIZE 64

#define CMD_SET_SREG_INIT 0x80000002
#define CMD_RPC_END   0x80000008
#define CMD_RPC_BIND  0x80000009
#define CMD_RPC_CALL  0x8000000a
#define CMD_RPC_RDATA 0x8000000c

#define RPCM_NOWAIT 1
#define RPCM_NOWBDC 2

struct RpcPacket {
    struct CmdHdr hdr;
    int rec;                            /* 1: in use, 4: from the end table; the index is in the high half */
    void *addr;
    int pid;
    struct ClientData *client;
    union {
        struct { int sid; } bind;
        struct { int fno, ssize; void *recv; int rsize, rmode; struct ServeData *serve; } call;
        struct { void *src, *dst; int size; } rdata;
        struct { u_int cid; struct ServeData *serve; void *buf, *cbuf; } end;
    } u;
    int pad[2];
};

struct RpcData {
    int pid;
    struct RpcPacket *pkt;
    int npkt;
    int pktNext;
    int pktBase;
    struct RpcPacket *end;
    int nend;
    struct RpcPacket *end2;
    int nend2;
    int endNext;
    struct QueueData *queue;
};

extern int sceSifGetSreg(int i); /* 0x0035c2d0 */

extern int s_rpcInit; /* 0x00410af0 */
struct RpcPacket s_pkts[32]; /* 0x004fe900 */
struct RpcPacket s_ends[32]; /* 0x004ff100 */
struct RpcPacket s_ends2[32]; /* 0x004ff900 */
struct RpcData s_rpc; /* 0x00500100 */

void _request_end(struct RpcPacket *p, struct RpcData *d);
void _request_bind(struct RpcPacket *p, struct RpcData *d);
void _request_call(struct RpcPacket *p, struct RpcData *d);
void _request_rdata(struct RpcPacket *p, struct RpcData *d);

/* 0x0035c9e8 (416 B) set the packet tables and the four commands, then wait for the other side */
void sceSifInitRpc(int mode)
{
    struct RpcPacket *p;

    DIntr();
    if (s_rpcInit) {
        EIntr();
        return;
    }
    s_rpcInit = 1;
    EIntr();
    sceSifInitCmd();
    DIntr();
    s_rpc.pkt = (struct RpcPacket *)UNCACHED(s_pkts);
    s_rpc.npkt = 32;
    s_rpc.pktNext = 0;
    s_rpc.pktBase = 0;
    s_rpc.end = (struct RpcPacket *)UNCACHED(s_ends);
    s_rpc.nend = 32;
    s_rpc.endNext = 0;
    s_rpc.end2 = (struct RpcPacket *)UNCACHED(s_ends2);
    s_rpc.nend2 = 32;
    s_rpc.pid = 1;
    sceSifAddCmdHandler(CMD_RPC_END, (CmdFn)_request_end, &s_rpc);
    sceSifAddCmdHandler(CMD_RPC_BIND, (CmdFn)_request_bind, &s_rpc);
    sceSifAddCmdHandler(CMD_RPC_CALL, (CmdFn)_request_call, &s_rpc);
    sceSifAddCmdHandler(CMD_RPC_RDATA, (CmdFn)_request_rdata, &s_rpc);
    EIntr();
    if (sceSifGetReg(0x80000002))
        return;
    p = &s_pkts[1];
    p->hdr.opt = 1;
    sceSifSendCmd(CMD_SET_SREG_INIT, p, 16, 0, 0, 0);
    while (sceSifGetSreg(0) == 0)
        ;
    sceSifSetReg(0x80000002, 1);
}

/* 0x0035cb88 (40 B) */
void sceSifExitRpc(void)
{
    sceSifExitCmd();
    s_rpcInit = 0;
}

/* 0x0035cbb0 (168 B) a free packet of the table, with a new number */
struct RpcPacket *_sceRpcGetPacket(struct RpcData *d)
{
    struct RpcPacket *p;
    int i, pid;

    DIntr();
    p = d->pkt;
    for (i = 0; i < d->npkt; i++, p++) {
        if (!(p->rec & 1)) {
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

/* 0x0035cc58 (32 B) */
void _sceRpcFreePacket(struct RpcPacket *p)
{
    p->pid = 0;
    p->rec &= 0xfffffffe;
}

/* 0x0035cc78 (48 B) the next packet of the ring for answers */
struct RpcPacket *_sceRpcGetFPacket(struct RpcData *d)
{
    int i = d->endNext % d->nend;
    struct RpcPacket *p = &d->end[i];

    d->endNext = i + 1;
    return p;
}

/* 0x0035cca8 (64 B) a caller's own answer packet */
struct RpcPacket *_sceRpcGetFPacket2(struct RpcData *d, int i)
{
    if (i < 0 || i >= d->nend2)
        return _sceRpcGetFPacket(d);
    return d->end2 + i;
}

/* 0x0035cce8 (184 B) command 0x80000008: a request is done */
void _request_end(struct RpcPacket *p, struct RpcData *d)
{
    struct ClientData *c;

    switch (p->u.end.cid) {
    case CMD_RPC_CALL:
        c = p->client;
        if (c->endFn)
            c->endFn(c->endArg);
        break;
    case CMD_RPC_BIND:
        c = p->client;
        c->serve = p->u.end.serve;
        c->buf = p->u.end.buf;
        c->cbuf = p->u.end.cbuf;
        break;
    case CMD_RPC_RDATA:
        break;
    }
    c = p->client;
    if (c->h.sema >= 0)
        iSignalSema(c->h.sema);
    _sceRpcFreePacket(c->h.pkt);
    c->h.pkt = 0;
}

/* 0x0035cda0 (96 B) command 0x8000000c: the other side wants data */
void _request_rdata(struct RpcPacket *p, struct RpcData *d)
{
    struct RpcPacket *e = _sceRpcGetFPacket(d);

    e->addr = p->addr;
    e->client = p->client;
    e->u.end.cid = CMD_RPC_RDATA;
    isceSifSendCmd(CMD_RPC_END, e, RPC_PACKET_SIZE, p->u.rdata.src, p->u.rdata.dst, p->u.rdata.size);
}

/* 0x0035ce00 (344 B) read the other side's memory */
int sceSifGetOtherData(struct RpcHdr *h, void *src, void *dst, int size, int mode)
{
    struct SemaParam s;
    struct RpcPacket *p;

    p = _sceRpcGetPacket(&s_rpc);
    if (p == 0)
        return -1;
    h->pkt = p;
    h->pid = p->pid;
    p->u.rdata.src = src;
    p->u.rdata.dst = dst;
    p->u.rdata.size = size;
    p->addr = p;
    p->client = (struct ClientData *)h;
    if (!(mode & RPCM_NOWAIT)) {
        s.maxCount = 1;
        s.initCount = 0;
        h->sema = CreateSema(&s);
        if (h->sema < 0) {
            _sceRpcFreePacket(p);
            return -3;
        }
        if (sceSifSendCmd(CMD_RPC_RDATA, p, RPC_PACKET_SIZE, 0, 0, 0) == 0) {
            _sceRpcFreePacket(p);
            DeleteSema(h->sema);
            return -2;
        }
        WaitSema(h->sema);
        DeleteSema(h->sema);
        return 0;
    }
    h->sema = -1;
    if (sceSifSendCmd(CMD_RPC_RDATA, p, RPC_PACKET_SIZE, 0, 0, 0) == 0) {
        _sceRpcFreePacket(p);
        return -2;
    }
    return 0;
}

/* 0x0035cf58 (80 B) the server of that number, in any queue */
struct ServeData *_search_svdata(int sid, struct RpcData *d)
{
    struct QueueData *q;
    struct ServeData *s;

    for (q = d->queue; q; q = (struct QueueData *)q->next)
        for (s = q->link; s; s = s->link)
            if (s->sid == sid)
                return s;
    return 0;
}

/* 0x0035cfa8 (176 B) command 0x80000009: a client binds itself */
void _request_bind(struct RpcPacket *p, struct RpcData *d)
{
    struct RpcPacket *e = _sceRpcGetFPacket(d);
    struct ServeData *s;

    e->addr = p->addr;
    e->client = p->client;
    e->u.end.cid = CMD_RPC_BIND;
    s = _search_svdata(p->u.bind.sid, d);
    if (s == 0) {
        e->u.end.serve = 0;
        e->u.end.buf = 0;
        e->u.end.cbuf = 0;
    } else {
        e->u.end.serve = s;
        e->u.end.buf = s->buf;
        e->u.end.cbuf = s->cbuf;
    }
    isceSifSendCmd(CMD_RPC_END, e, RPC_PACKET_SIZE, 0, 0, 0);
}

/* 0x0035d058 (320 B) look for a server; c->serve stays 0 when there is none yet */
int sceSifBindRpc(struct ClientData *c, int sid, int mode)
{
    struct SemaParam s;
    struct RpcPacket *p;

    c->command = 0;
    c->serve = 0;
    p = _sceRpcGetPacket(&s_rpc);
    if (p == 0)
        return -1;
    c->h.pkt = p;
    c->h.pid = p->pid;
    p->u.bind.sid = sid;
    p->addr = p;
    p->client = c;
    if (!(mode & RPCM_NOWAIT)) {
        s.maxCount = 1;
        s.initCount = 0;
        c->h.sema = CreateSema(&s);
        if (c->h.sema < 0) {
            _sceRpcFreePacket(p);
            return -3;
        }
        if (sceSifSendCmd(CMD_RPC_BIND, p, RPC_PACKET_SIZE, 0, 0, 0) == 0) {
            _sceRpcFreePacket(p);
            DeleteSema(c->h.sema);
            return -2;
        }
        WaitSema(c->h.sema);
        DeleteSema(c->h.sema);
        return 0;
    }
    c->h.sema = -1;
    if (sceSifSendCmd(CMD_RPC_BIND, p, RPC_PACKET_SIZE, 0, 0, 0) == 0) {
        _sceRpcFreePacket(p);
        return -2;
    }
    return 0;
}

/* 0x0035d198 (144 B) command 0x8000000a: put the call in the server's queue and wake its thread */
void _request_call(struct RpcPacket *p, struct RpcData *d)
{
    struct ServeData *s = p->u.call.serve;
    struct QueueData *q = s->base;

    if (q->start == 0) {
        q->start = s;
        q->end = s;
    } else {
        q->end->next = s;
        q->end = s;
    }
    s->client = p->client;
    s->addr = p->addr;
    s->fno = p->u.call.fno;
    s->size = p->u.call.ssize;
    s->recv = p->u.call.recv;
    s->rsize = p->u.call.rsize;
    s->rmode = p->u.call.rmode;
    s->rid = p->rec;
    if (q->thread >= 0 && q->active == 0)
        iWakeupThread(q->thread);
}

/* 0x0035d228 (496 B) call function fno of the server */
int sceSifCallRpc(struct ClientData *c, int fno, int mode, void *send, int ssize, void *recv, int rsize,
                  void (*endFn)(void *), void *endArg)
{
    struct SemaParam s;
    struct RpcPacket *p;

    p = _sceRpcGetPacket(&s_rpc);
    if (p == 0)
        return -1;
    c->endFn = endFn;
    c->endArg = endArg;
    c->h.pkt = p;
    c->h.pid = p->pid;
    p->u.call.fno = fno;
    p->u.call.ssize = ssize;
    p->u.call.recv = recv;
    p->u.call.rsize = rsize;
    p->addr = p;
    p->client = c;
    p->u.call.serve = c->serve;
    if (!(mode & RPCM_NOWBDC)) {
        if (send == recv)
            sceSifWriteBackDCache(send, ssize < rsize ? rsize : ssize);
        else {
            if (ssize > 0)
                sceSifWriteBackDCache(send, ssize);
            if (rsize > 0)
                sceSifWriteBackDCache(recv, rsize);
        }
    }
    if (mode & RPCM_NOWAIT) {
        if (endFn == 0)
            p->u.call.rmode = 0;
        else
            p->u.call.rmode = 1;
        c->h.sema = -1;
        if (sceSifSendCmd(CMD_RPC_CALL, p, RPC_PACKET_SIZE, send, c->buf, ssize))
            return 0;
        _sceRpcFreePacket(p);
        return -2;
    }
    s.maxCount = 1;
    s.initCount = 0;
    c->h.sema = CreateSema(&s);
    if (c->h.sema < 0) {
        _sceRpcFreePacket(p);
        return -3;
    }
    p->u.call.rmode = 1;
    if (sceSifSendCmd(CMD_RPC_CALL, p, RPC_PACKET_SIZE, send, c->buf, ssize) == 0) {
        DeleteSema(c->h.sema);
        _sceRpcFreePacket(p);
        return -2;
    }
    WaitSema(c->h.sema);
    DeleteSema(c->h.sema);
    return 0;
}

/* 0x0035d418 (64 B) is the request still running? */
int sceSifCheckStatRpc(struct RpcHdr *h)
{
    struct RpcPacket *p = h->pkt;

    if (p == 0 || h->pid != p->pid || !(p->rec & 1))
        return 0;
    return 1;
}

/* 0x0035d458 (152 B) a queue of calls, served by one thread */
void sceSifSetRpcQueue(struct QueueData *q, int thread)
{
    struct QueueData *l;

    DIntr();
    q->thread = thread;
    q->active = 0;
    q->link = 0;
    q->start = 0;
    q->end = 0;
    q->next = 0;
    if (s_rpc.queue == 0)
        s_rpc.queue = q;
    else {
        for (l = s_rpc.queue; l->next; l = (struct QueueData *)l->next)
            ;
        l->next = q;
    }
    EIntr();
}

/* 0x0035d4f0 (208 B) a server in a queue */
void sceSifRegisterRpc(struct ServeData *s, int sid, void *(*fn)(int, void *, int), void *buf,
                       void *(*cfn)(int, void *, int), void *cbuf, struct QueueData *q)
{
    struct ServeData *l;

    DIntr();
    s->next = 0;
    s->link = 0;
    s->sid = sid;
    s->fn = fn;
    s->buf = buf;
    s->cfn = cfn;
    s->cbuf = cbuf;
    s->base = q;
    if (q->link == 0)
        q->link = s;
    else {
        for (l = q->link; l->link; l = l->link)
            ;
        l->link = s;
    }
    EIntr();
}

/* 0x0035d5c0 (152 B) */
struct ServeData *sceSifRemoveRpc(struct ServeData *s, struct QueueData *q)
{
    struct ServeData *l;

    DIntr();
    l = q->link;
    if (l == s)
        q->link = l->link;
    else {
        for (; l; l = l->link) {
            if (l->link == s) {
                l->link = s->link;
                break;
            }
        }
    }
    EIntr();
    return l;
}

/* 0x0035d658 (144 B) */
struct QueueData *sceSifRemoveRpcQueue(struct QueueData *q)
{
    struct QueueData *l;

    DIntr();
    l = s_rpc.queue;
    if (l == q)
        s_rpc.queue = (struct QueueData *)l->next;
    else {
        for (; l; l = (struct QueueData *)l->next) {
            if (l->next == q) {
                l->next = q->next;
                break;
            }
        }
    }
    EIntr();
    return l;
}

/* 0x0035d6e8 (88 B) the first call of the queue, or 0 */
struct ServeData *sceSifGetNextRequest(struct QueueData *q)
{
    struct ServeData *s;

    DIntr();
    s = q->start;
    if (s == 0)
        q->active = 0;
    else {
        q->active = 1;
        q->start = s->next;
    }
    EIntr();
    return s;
}

/* 0x0035d740 (456 B) call the server's function, then send its result and the answer packet */
void sceSifExecRequest(struct ServeData *s)
{
    struct SifDma dma[2];
    struct RpcPacket *e;
    void *r;
    int size, n, i, id;

    size = 0;
    r = s->fn(s->fno, s->buf, s->size);
    if (r)
        size = s->rsize;
    if (s->size > 0)
        sceSifWriteBackDCache(s->buf, s->size);
    if (size > 0)
        sceSifWriteBackDCache(r, size);
    DIntr();
    if (s->rid & 4)
        e = _sceRpcGetFPacket2(&s_rpc, (u_int)s->rid >> 16);
    else
        e = _sceRpcGetFPacket(&s_rpc);
    EIntr();
    e->client = s->client;
    e->u.end.cid = CMD_RPC_CALL;
    if (s->rmode) {
        while (sceSifSendCmd(CMD_RPC_END, e, RPC_PACKET_SIZE, r, s->recv, size) == 0)
            ;
        return;
    }
    e->pid = 0;
    e->rec = 0;
    n = 0;
    if (size > 0) {
        dma[n].data = (u_int)r;
        dma[n].addr = (u_int)s->recv;
        dma[n].size = size;
        dma[n].mode = 0;
        n++;
    }
    dma[n].data = (u_int)e;
    dma[n].addr = (u_int)s->addr;
    dma[n].size = RPC_PACKET_SIZE;
    dma[n].mode = 0;
    n++;
    do {
        id = sceSifSetDma(dma, n);
        if (id == 0) {
            i = 0x100000;
            while (--i != -1)
                ;
        }
    } while (id == 0);
}

/* 0x0035d908 (64 B) a server thread's life */
void sceSifRpcLoop(struct QueueData *q)
{
    struct ServeData *s;

    for (;;) {
        while ((s = sceSifGetNextRequest(q)) != 0)
            sceSifExecRequest(s);
        SleepThread();
    }
}

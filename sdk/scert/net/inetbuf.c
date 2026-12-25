// cc: 2.96 -O2 -G0
/* The buffers which the EE shares with the IOP: streams and rings of packets */
#include "../../include/kernel.h"
#include "net.h"

extern int memAllocAligned(AlignedMem *m, u32 size, u16 align); /* 0x0037ce80 */
extern int memFreeAligned(AlignedMem *m); /* 0x0037cef0 */

int bufInitRing(void *mem, u32 size);
int bufHasData(InetBuffer *b, u8 packets, u8 first, u8 *found);
int bufReserve(InetBuffer *b, int size, u32 *total, u8 *ok);
int bufFindPacket(InetBuffer *b, InetPacket **out, u8 *found);

/* 0x0037c038 (152 B) copies to the IOP and waits */
int bufDma(void *src, void *dst, int size)
{
    struct SifDma d;
    int id;

    if (src == 0) return BUF_ERR_ARG;
    if (dst == 0) return BUF_ERR_ARG;
    if (size == 0) return BUF_ERR_ARG;
    FlushCache(0);
    d.data = (u32)src;
    d.addr = (u32)dst;
    d.size = size;
    d.mode = 0;
    id = sceSifSetDma(&d, 1);
    if (id == 0) return BUF_ERR_DMA;
    while (sceSifDmaStat(id) >= 0) ;
    return BUF_OK;
}

/* 0x0037c0d0 (552 B) receives a datagram; *n is 0 when there is none, *err the packet's error */
int bufRecvPacket(InetSocket *s, void *buf, int size, int *flags, InetAddress *from, int *port, int *n, int *err)
{
    u8 found = 0;
    int skip;
    int r, len;
    InetBuffer *b;
    InetPacket *p;

    if (n == 0) return BUF_ERR_ARG;
    *n = 0;
    if (buf == 0) return BUF_ERR_ARG;
    if (size <= 0) return BUF_ERR_ARG;
    if (flags == 0) return BUF_ERR_ARG;
    *flags = 0;
    if (from == 0) return BUF_ERR_ARG;
    if (port == 0) return BUF_ERR_ARG;
    if (err == 0) return BUF_ERR_ARG;
    *err = 0;
    if (s == 0) return BUF_ERR_ARG;
    b = s->receive;
    if (b == 0) return BUF_ERR_ARG;
    FlushCache(0);
    r = bufHasData(b, 1, 0, &found);
    if (r != 0) return r;
    if (found == 0) {
        *n = 0;
        *flags = 0;
        *err = 0;
        return BUF_OK;
    }
    p = (InetPacket *)(b->data + b->offset);
    skip = p->skip != 0;
    if (!skip) {
        len = (u32)p->size < (u32)size ? p->size : size;
        if (len != 0) memcpy(buf, p + 1, len);
        *from = p->address;
        *flags = p->flags;
        *port = p->port;
        *n = len;
        *err = p->error;
    }
    p->full = 0;
    p->size = p->room;
    p->valid = 0;
    p->skip = 0;
    r = bufDma(p, p->remote, HEADER_SIZE);
    if (r != 0) return r;
    b->offset = b->offset + p->room + HEADER_SIZE;
    if (b->offset >= b->size) b->offset = 0;
    if (skip == 1) {
        r = bufRecvPacket(s, buf, size, flags, from, port, n, err);
        if (r != 0) return r;
    }
    return BUF_OK;
}

/* 0x0037c2f8 (144 B) receives a packet of two bytes */
int bufRecvShort(InetSocket *s, u16 *value, InetAddress *from, int *done, int *err)
{
    int flags;
    int port;
    int n;
    int r;

    n = 0;
    flags = 0;
    if (done == 0) return BUF_ERR_ARG;
    *done = 0;
    if (value == 0) return BUF_ERR_ARG;
    if (from == 0) return BUF_ERR_ARG;
    if (err == 0) return BUF_ERR_ARG;
    *err = 0;
    if (s == 0) return BUF_ERR_ARG;
    r = bufRecvPacket(s, value, 2, &flags, from, &port, &n, err);
    if (n == 2) *done = 1;
    return r;
}

/* 0x0037c388 (528 B) sends a datagram; *n is 0 when there is no room */
int bufSendPacket(InetSocket *s, void *buf, int size, int flags, InetAddress *to, int port, int *n, int *err)
{
    u8 ok = 0;
    u32 total;
    int r;
    u32 offset, data_offset, len;
    u8 *data;
    InetBuffer *b;
    InetPacket *p;

    if (n == 0) return BUF_ERR_ARG;
    *n = 0;
    if (buf == 0) return BUF_ERR_ARG;
    if (size <= 0) return BUF_ERR_ARG;
    if (to == 0) return BUF_ERR_ARG;
    if (err == 0) return BUF_ERR_ARG;
    if (s == 0) return BUF_ERR_ARG;
    b = s->send;
    if (b == 0) return BUF_ERR_ARG;
    if (b->max < size) return BUF_ERR_ARG;
    if (size >= b->size - HEADER_SIZE) return BUF_ERR_ARG;
    FlushCache(0);
    if (b->count < 0) {
        *err = b->count;
        return BUF_ERR_FAILED;
    }
    r = bufReserve(b, size, &total, &ok);
    if (r != 0) return r;
    if (ok == 1) {
        offset = b->offset;
        p = (InetPacket *)(b->data + offset);
        data = (u8 *)(p + 1);
        data_offset = offset + HEADER_SIZE;
        len = total - HEADER_SIZE;
        p->full = 1;
        p->skip = 0;
        p->room = total - HEADER_SIZE;
        p->size = size;
        p->address = *to;
        p->port = port;
        p->flags = flags;
        *(u32 *)&p->remote = (u32)p;    /* as a number here: keeps the order of the stores */
        p->valid = 1;
        memcpy(data, buf, size);
        r = bufDma(data, b->remoteData + data_offset, len);
        if (r != 0) return r;
        r = bufDma(p, b->remoteData + offset, HEADER_SIZE);
        if (r != 0) return r;
        b->offset += total;
        if (b->offset >= b->size) b->offset = 0;
        *n = size;
    } else {
        *n = 0;
    }
    *err = *n;
    return BUF_OK;
}

/* 0x0037c598 (128 B) sends a packet of two bytes */
int bufSendShort(InetSocket *s, u16 value, InetAddress *to, int *done, int *err)
{
    int n = 0;
    int r;

    if (done == 0) return BUF_ERR_ARG;
    *done = 0;
    if (to == 0) return BUF_ERR_ARG;
    if (err == 0) return BUF_ERR_ARG;
    if (s == 0) return BUF_ERR_ARG;
    r = bufSendPacket(s, &value, 2, 0, to, 0, &n, err);
    if (n == 2) *done = 1;
    return r;
}

/* 0x0037c618 (112 B) the two shared buffers of a socket */
int sockAllocBuffers(InetSocket *s)
{
    if (s == 0) return BUF_ERR_ARG;
    if (memAllocAligned(&s->receiveMemory, HEADER_SIZE + DATA_SIZE, 64) != 0) return BUF_ERR_MEMORY;
    s->receive = s->receiveMemory.ptr;
    if (memAllocAligned(&s->sendMemory, HEADER_SIZE + DATA_SIZE, 64) != 0) return BUF_ERR_MEMORY;
    s->send = s->sendMemory.ptr;
    return BUF_OK;
}

/* 0x0037c688 (88 B) frees the two shared buffers */
int sockFreeBuffers(InetSocket *s)
{
    if (s == 0) return BUF_ERR_ARG;
    if (memFreeAligned(&s->receiveMemory) != 0) return BUF_ERR_FAILED;
    return memFreeAligned(&s->sendMemory) != MEM_OK;
}

/* 0x0037c6e0 (168 B) gives the buffer to the IOP to receive into (call 100) */
int bufRegisterRecv(void *cd, InetBuffer *b)
{
    int r;

    b->count = 0;
    b->remote = b;
    b->pos = 0;
    b->flags = 0;
    if (sceSifMCallRpc(cd, 100, 0, b, sizeof(InetBuffer), b, sizeof(InetBuffer), 0, 0) < 0) return BUF_ERR_FAILED;
    if (b->type == 0 || b->type == 3) {
        if (b->size < b->max + HEADER_SIZE) return BUF_ERR_FAILED;
        r = bufInitRing((InetPacket *)b->data, b->size);
        if (r != 0) return r;
    }
    return BUF_OK;
}

/* 0x0037c788 (168 B) gives the buffer to the IOP to send from (call 101) */
int bufRegisterSend(void *cd, InetBuffer *b)
{
    int r;

    b->count = 0;
    b->remote = b;
    b->pos = 0;
    b->flags = 0;
    if (sceSifMCallRpc(cd, 101, 0, b, sizeof(InetBuffer), b, sizeof(InetBuffer), 0, 0) < 0) return BUF_ERR_FAILED;
    if (b->type == 0 || b->type == 3) {
        if (b->size < b->max + HEADER_SIZE) return BUF_ERR_FAILED;
        r = bufInitRing((InetPacket *)b->data, b->size);
        if (r != 0) return r;
    }
    return BUF_OK;
}

/* 0x0037c830 (184 B) packets: a ring of packets, not a stream; first: look only at the next packet */
int bufHasData(InetBuffer *b, u8 packets, u8 first, u8 *found)
{
    u8 f;
    InetPacket *p;
    int r;

    if (found == 0) return BUF_ERR_ARG;
    *found = 0;
    if (b == 0) return BUF_ERR_ARG;
    if (packets == 1) {
        p = 0;
        if (first == 0) {
            f = 0;
            r = bufFindPacket(b, &p, &f);
            if (r != 0) return r;
            *found = f;
            return BUF_OK;
        }
        p = (InetPacket *)(b->data + b->offset);
        if (p->full == 1 && p->valid == 1) *found = 1;
        else *found = 0;
    } else {
        if (b->count > 0) *found = 1;
        else *found = 0;
    }
    return BUF_OK;
}

/* 0x0037c8e8 (64 B) one free packet of the whole size */
int bufInitRing(void *mem, u32 size)
{
    InetPacket *p = 0;
    u32 room;

    if (mem == 0) return BUF_ERR_ARG;
    if (size < 128) return BUF_ERR_ARG;
    if (size < HEADER_SIZE) return BUF_ERR_ARG;
    p = mem;
    room = size - HEADER_SIZE;
    p->valid = 0;
    p->room = room;
    p->skip = 0;
    p->full = 0;
    p->size = room;
    return BUF_OK;
}

/* 0x0037c928 (160 B) free bytes from p on */
int bufCountFree(InetPacket *p, u32 size, u32 *out)
{
    u32 rest, len;
    int r;

    if (out == 0) return BUF_ERR_ARG;
    *out = 0;
    if (p == 0) return BUF_ERR_ARG;
    if (size >= HEADER_SIZE && p->full == 0 && p->valid == 0) {
        rest = 0;
        len = p->room + HEADER_SIZE;
        if (len < size) {
            r = bufCountFree((InetPacket *)((u8 *)p + len), size - len, &rest);
            if (r != 0) return r;
        }
        *out = len + rest;
    }
    return BUF_OK;
}

/* 0x0037c9c8 (552 B) makes a free packet for size bytes at the ring's offset */
int bufReserve(InetBuffer *b, int size, u32 *total, u8 *ok)
{
    u32 avail = 0;
    u32 need, left;
    InetPacket *p, *q;
    int r;

    if (b == 0) return BUF_ERR_ARG;
    if (total == 0) return BUF_ERR_ARG;
    if (ok == 0) return BUF_ERR_ARG;
    need = size + HEADER_SIZE;
    if (need & 63) need = need - (need & 63) + 64;
    *total = need;
    if (b->offset >= b->size) return BUF_ERR_FAILED;
    p = (InetPacket *)(b->data + b->offset);
    if (p->full == 0 && p->valid == 0) {
        left = b->size - b->offset;
        r = bufCountFree(p, left, &avail);
        if (r != 0) return r;
        if (avail < need && left - avail < HEADER_SIZE && (u8 *)p != b->data) {
            p->full = 1;
            p->skip = 1;
            p->size = p->room = left - HEADER_SIZE;
            p->valid = 1;
            p->remote = (u8 *)p;
            r = bufDma(p, b->offset + b->remoteData, HEADER_SIZE);
            if (r != 0) return r;
            b->offset = 0;
            return bufReserve(b, size, total, ok);
        }
        if (avail >= need) {
            if (avail > need) {
                q = (InetPacket *)(b->data + b->offset + need);
                q->full = 0;
                q->skip = 0;
                q->size = q->room = avail - need - HEADER_SIZE;
                q->valid = 0;
                r = bufDma(b->data + b->offset + need, b->remoteData + b->offset + need, HEADER_SIZE);
                if (r != 0) return r;
            }
            p = (InetPacket *)(b->data + b->offset);
            p->full = 0;
            p->skip = 0;
            p->size = p->room = need - HEADER_SIZE;
            p->valid = 0;
            r = bufDma(b->data + b->offset, b->remoteData + b->offset, HEADER_SIZE);
            if (r != 0) return r;
            *ok = 1;
        } else {
            *ok = 0;
        }
    } else {
        *ok = 0;
    }
    return BUF_OK;
}

/* 0x0037cbf0 (192 B) the next full packet of the ring */
int bufFindPacket(InetBuffer *b, InetPacket **out, u8 *found)
{
    u32 offset;
    InetPacket *p;

    if (b == 0) return BUF_ERR_ARG;
    if (out == 0) return BUF_ERR_ARG;
    *out = 0;
    if (found == 0) return BUF_ERR_ARG;
    *found = 0;
    offset = b->offset;
    p = (InetPacket *)(b->data + offset);
    while (p->skip == 1) {
        offset = offset + p->room + HEADER_SIZE;
        if (offset >= b->size) offset = 0;
        if (offset == b->offset) {
            *out = 0;
            *found = 0;
            return BUF_OK;
        }
        p = (InetPacket *)(b->data + offset);
    }
    if (p->full == 1 && p->valid == 1) {
        *out = p;
        *found = 1;
    } else {
        *out = 0;
        *found = 0;
    }
    return BUF_OK;
}

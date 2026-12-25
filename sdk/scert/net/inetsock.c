// cc: 2.96 -O2 -G0
/* Socket calls over the IOP module "inet" with shared buffers (build of Jul 26 2002 11:02:20) */
#include "../../include/kernel.h"
#include "net.h"

#define BUILD_DATE "Jul 26 2002"
#define BUILD_TIME "11:02:20"
#define E_FAILED (-501)
#define E_PARAM (-512)

extern const char *g_inetsock_version; /* 0x00414418 */
extern int sceInetCreate(void *cd, void *buf, InetParam *p); /* 0x0037a660 */
extern int sceInetOpen(void *cd, void *buf, int cid, int timeout); /* 0x0037a6d8 */
extern int sceInetControl(void *cd, void *buf, int cid, int code, void *ptr, int len); /* 0x0037ab18 */
extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */
extern int memFree(void *p); /* 0x0037cd98 */
extern int sockAllocBuffers(InetSocket *s); /* 0x0037c618 */
extern int sockFreeBuffers(InetSocket *s); /* 0x0037c688 */
extern int bufRegisterRecv(void *cd, InetBuffer *b); /* 0x0037c6e0 */
extern int bufRegisterSend(void *cd, InetBuffer *b); /* 0x0037c788 */
extern int bufRecvPacket(InetSocket *s, void *buf, int size, int *flags, InetAddress *from, int *port, int *n, int *err); /* 0x0037c0d0 */
extern int bufSendPacket(InetSocket *s, void *buf, int size, int flags, InetAddress *to, int port, int *n, int *err); /* 0x0037c388 */
extern int bufRecvShort(InetSocket *s, u16 *value, InetAddress *from, int *done, int *err); /* 0x0037c2f8 */
extern int bufSendShort(InetSocket *s, u16 value, InetAddress *to, int *done, int *err); /* 0x0037c598 */
extern int bufFindPacket(InetBuffer *b, InetPacket **out, u8 *found); /* 0x0037cbf0 */

/* 0x0037b5a8 (16 B) the text itself */
const char *inetsockGetVersionText(void)
{
    return g_inetsock_version;
}

/* 0x0037b5b8 (344 B) "MM.DD.YYYY.hh.mm.ss" of the library's build */
int inetsockGetVersion(char *out, int size)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char month[16];
    char text[32];
    const char *date, *time;

    if (out == 0) return E_PARAM;
    date = BUILD_DATE;
    time = BUILD_TIME;
    sprintf(month, "%.3s", date);
    sprintf(text, "%.2d.%.2d.%.4s.%.2s.%.2s.%.2s", (strstr(months, month) - months) / 3 + 1, atoi(date + 4), date + 7, time,
             time + 3, time + 6);
    strncpy(out, text, size);
    return 0;
}

/* 0x0037b710 (288 B) a socket with its buffers; not open yet */
int inetsockCreate(void *cd, void *netbuf, InetSocket **out, OpenParam *p)
{
    InetSocket *s;
    int r;

    if (out == 0 || p == 0) return E_PARAM;
    *out = 0;
    s = 0;
    if (memAllocClear(&s, sizeof(InetSocket)) != 0 || s == 0) return E_FAILED;
    s->type = p->param.type;
    s->port = p->param.remotePort;
    if (s->type == 0) s->max = p->mode;
    else if (s->type == 3) s->max = 4;
    else s->max = 0;
    if (sockAllocBuffers(s) != 0) return E_FAILED;
    r = sceInetCreate(cd, netbuf, &p->param);
    if (r < 0) {
        sockFreeBuffers(s);
        memFree(&s);
        return r;
    }
    s->cid = r;
    *out = s;
    return 0;
}

/* 0x0037b830 (280 B) gives both buffers to the IOP and opens the socket */
int inetsockOpen(void *cd, void *netbuf, InetSocket *s, int timeout)
{
    InetBuffer *b, *w;

    if (s == 0) return E_PARAM;
    b = s->receive;
    b->type = s->type;
    b->data = (u8 *)b + HEADER_SIZE;
    b->port = s->port;
    b->cid = s->cid;
    b->max = s->max;
    b->pad14 = 0;
    b->size = DATA_SIZE;
    if (bufRegisterRecv(cd, b) != 0) return E_FAILED;
    w = s->send;
    w->type = s->type;
    w->data = (u8 *)w + HEADER_SIZE;
    w->port = s->port;
    w->cid = s->cid;
    w->max = s->max;
    w->size = DATA_SIZE;
    w->pad14 = 0;
    if (bufRegisterSend(cd, w) != 0) return E_FAILED;
    return sceInetOpen(cd, netbuf, s->cid, timeout);
}

/* 0x0037b948 (152 B) closes the socket (call 102) and frees it */
int inetsockClose(void *cd, void *netbuf, InetSocket *s, int timeout)
{
    int *request = netbuf;
    InetSocket *p;
    int r;

    if (s == 0) return E_PARAM;
    request[0] = s->cid;
    request[1] = timeout;
    p = s;
    r = sceSifMCallRpc(cd, 102, 0, request, 16, request, 16, 0, 0);
    if (sockFreeBuffers(p) != 0 || memFree(&p) != 0) return E_FAILED;
    return r < 0 ? E_FAILED : 0;
}

/* 0x0037b9e0 (280 B) reads from a stream */
int inetsockRecv(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, int timeout)
{
    InetBuffer *b;
    struct SifDma d;
    int n, id;

    if (s == 0) return E_PARAM;
    b = s->receive;
    FlushCache(0);
    if (b->count == 0) {
        *flags = b->flags;
        return 0;
    }
    if (b->count < 0) return b->count;
    n = size;
    if (b->count < n) n = b->count;
    memcpy(buf, b->data + b->pos, n);
    b->count -= n;
    if (b->count != 0) {
        b->pos += n;
    } else {
        b->pos = 0;
        FlushCache(0);
        d.addr = (u32)b->remote;
        d.data = (u32)b;
        d.size = 4;
        d.mode = 0;
        id = sceSifSetDma(&d, 1);
        if (id == 0) printf("Error DMAing data to IOP memory!!!\n");
        while (sceSifDmaStat(id) >= 0) ;
    }
    return n;
}

/* 0x0037baf8 (144 B) receives a datagram; its size, 0: there is none, < 0: an error */
int inetsockRecvFrom(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, InetAddress *from, int *port, int timeout)
{
    int n;
    int err = E_FAILED;

    if (cd == 0 || timeout < -1 || netbuf == 0) return E_FAILED;
    if (size == 0) return 0;
    if (bufRecvPacket(s, buf, size, flags, from, port, &n, &err) == 0) return n;
    return err ? err : E_FAILED;
}

/* 0x0037bb88 (104 B) receives a message of two bytes; 1: there was one */
int inetsockRecvShort(void *cd, void *netbuf, InetSocket *s, u16 *value, InetAddress *from)
{
    int n = 0;
    int err = E_FAILED;

    if (cd == 0) return E_FAILED;
    if (bufRecvShort(s, value, from, &n, &err) == 0) return n;
    return err ? err : E_FAILED;
}

/* 0x0037bbf0 (312 B) writes to a stream */
int inetsockSend(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, int timeout)
{
    InetBuffer *b;
    struct SifDma d;
    int id;
    u32 n;

    if (s == 0) return E_PARAM;
    b = s->send;
    FlushCache(0);
    if (b->count > 0) return 0;
    if (b->count < 0) return b->count;
    n = size;
    if (b->size < n) n = b->size;
    memcpy(b->data, buf, n);
    FlushCache(0);
    d.data = (u32)b->data;
    d.addr = (u32)b->remoteData;
    d.size = n;
    d.mode = 0;
    id = sceSifSetDma(&d, 1);
    if (id == 0) printf("Error DMAing data to IOP memory!!!\n");
    while (sceSifDmaStat(id) >= 0) ;
    b->count = n;
    FlushCache(0);
    d.addr = (u32)b->remote;
    d.size = 4;
    d.data = (u32)b;
    d.mode = 0;
    id = sceSifSetDma(&d, 1);
    if (id == 0) printf("Error DMAing data to IOP memory!!!\n");
    while (sceSifDmaStat(id) >= 0) ;
    return n;
}

/* 0x0037bd28 (152 B) sends a datagram; its size, 0: no room, < 0: an error */
int inetsockSendTo(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, InetAddress *to, int port, int timeout)
{
    int n = 0;
    int err = E_FAILED;

    if (cd == 0 || timeout < -1 || netbuf == 0) return E_FAILED;
    if (size == 0) return 0;
    if (bufSendPacket(s, buf, size, *flags, to, port, &n, &err) == 0) return n;
    return err ? err : E_FAILED;
}

/* 0x0037bdc0 (104 B) sends a message of two bytes; 1: sent */
int inetsockSendShort(void *cd, void *netbuf, InetSocket *s, u16 value, InetAddress *to)
{
    int n = 0;
    int err = E_FAILED;

    if (cd == 0) return E_FAILED;
    if (bufSendShort(s, value, to, &n, &err) == 0) return n;
    return err ? err : E_FAILED;
}

/* 0x0037be28 (48 B) a control code for the connection of the inet module */
int inetsockControl(void *cd, void *netbuf, InetSocket *s, int code, void *ptr, int len)
{
    if (s == 0) return E_PARAM;
    return sceInetControl(cd, netbuf, s->cid, code, ptr, len);
}

/* 0x0037be58 (168 B) bytes which can be read now, or an error */
int inetsockPoll(InetSocket *s, int *flags)
{
    InetBuffer *b;
    InetPacket *p;
    u8 found;
    int r, n;

    if (s == 0 || flags == 0) return E_PARAM;
    b = s->receive;
    FlushCache(0);
    if (b->type == 0) {
        found = 0;
        p = 0;
        r = bufFindPacket(b, &p, &found);
        if (r != 0) return r;
        if (found == 1) {
            *flags = p->flags;
            return p->size;
        }
        *flags = 0;
        return r;
    }
    n = b->count;
    if (n == 0) {
        n = b->flags;       /* through n: the original keeps the count and the flags in one register */
        *flags = n;
        return 0;
    }
    return n;
}

/* 0x0037bf00 (152 B) "a.b.c.d" to an address */
int inetsockTextToAddress(InetAddress *a, const char *text)
{
    u32 v[4];

    if (a == 0 || text == 0) return E_PARAM;
    memset(a, 0, sizeof(InetAddress));
    if (sscanf(text, "%u.%u.%u.%u", &v[0], &v[1], &v[2], &v[3]) != 4) return E_PARAM;
    a->reserved = 0;
    a->data[0] = v[3];
    a->data[1] = v[2];
    a->data[2] = v[1];
    a->data[3] = v[0];
    return 0;
}

/* 0x0037bf98 (80 B) an address to "a.b.c.d" */
int inetsockAddressToText(char *text, InetAddress *a)
{
    if (a == 0 || text == 0) return E_PARAM;
    sprintf(text, "%u.%u.%u.%u", a->data[3], a->data[2], a->data[1], a->data[0]);
    return 0;
}

/* 0x0037bfe8 (80 B) call 103 of the IOP's side */
int inetsockReset(void *cd)
{
    FlushCache(0);
    return sceSifMCallRpc(cd, 103, 0, 0, 0, 0, 0, 0, 0);
}

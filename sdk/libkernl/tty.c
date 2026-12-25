// cc: 2.9+2.96 -O2 -G0
/* libkernl: the console over DECI2. Output is one packet at a time; input goes to a ring of 256 characters. */
#include "../include/kernel.h"

#define TTYP_PROTO 0x210

struct Queue {
    int size;
    volatile int n;
    u_char *r;
    u_char *w;
    u_char buf[256];
};

/* a packet: the header, then the characters */
struct TtyPacket {
    u_short len;
    u_short reserved;
    u_short protocol;
    char src;
    char dst;
    int zero;
    char data[308];
};

struct TtyInfo {
    volatile int s;
    volatile int wlen;
    volatile int rlen;
    volatile int wbusy;
    char *wbuf;
    struct TtyPacket *rbuf;
    struct Queue *q;
};

struct Queue s_rq; /* 0x004fe240 */
struct TtyInfo s_tty; /* 0x004fe350 */
struct TtyPacket s_wbuf; /* 0x004fe380 */
struct TtyPacket s_rbuf; /* 0x004fe4c0 */

/* 0x0035b3e0 (40 B) an empty ring */
struct Queue *QueueInit(int size)
{
    s_rq.size = size;
    s_rq.n = 0;
    s_rq.r = s_rq.w = s_rq.buf;
    return &s_rq;
}

/* 0x0035b408 (64 B) the character at w is written */
void QueuePeekWriteDone(struct Queue *q)
{
    q->n++;
    q->w++;
    if (q->w == q->buf + q->size)
        q->w = q->buf;
}

/* 0x0035b448 (64 B) the character at r is read */
void QueuePeekReadDone(struct Queue *q)
{
    q->n--;
    q->r++;
    if (q->r == q->buf + q->size)
        q->r = q->buf;
}

/* 0x0035b488 (408 B) the protocol's events: 1, 2 = data (param bytes, 0 at the end); 3 = send; 4 = sent */
void sceTtyHandler(int event, int param, void *opt)
{
    struct TtyInfo *ti = (struct TtyInfo *)opt;
    struct TtyPacket *p;
    int n, r;

    switch (event) {
    case 1:
    case 2:
        if (param) {
            if (ti->rlen + param > sizeof(struct TtyPacket))
                kprintf("TTY: packet size larger than expect\n");
            n = sceDeci2ExRecv(ti->s, (char *)ti->rbuf + ti->rlen, param);
            if (n < 0)
                kprintf("TTY: receive error");
            ti->rlen += n;
        } else {
            p = ti->rbuf;
            for (n = 12; n < p->len; n++) {
                *ti->q->w = ((u_char *)ti->rbuf)[n];
                QueuePeekWriteDone(ti->q);
            }
            ti->rlen = 0;
        }
        break;
    case 3:
        r = sceDeci2ExSend(ti->s, ti->wbuf, ti->wlen);
        if (r < 0) {
            kprintf("TTY: send err %d\n", r);
            ti->wbusy = 0;
        } else {
            ti->wbuf += r;
            ti->wlen -= r;
        }
        break;
    case 4:
        if (ti->wlen)
            kprintf("TTY: err ti->wlen=%08x\n", ti->wlen);
        ti->wbusy = 0;
        break;
    }
}

/* 0x0035b620 (336 B) send up to 256 characters, with a CR before each LF, and wait until they are gone */
int sceTtyWrite(const char *s, int n)
{
    struct TtyPacket *p;
    char *d;
    int i, len;

    i = 0;
    len = 0;
    if (s_tty.wbusy)
        return -1;
    DIntr();
    s_tty.wbusy = 1;
    p = (struct TtyPacket *)UNCACHED(&s_wbuf);
    s_tty.wbuf = (char *)p;
    d = p->data;
    do {
        if (--n == -1)
            break;
        if (*s == '\n') {
            *d = '\r';
            len++;
            d++;
            if (len >= 256)
                break;
        }
        *d = *s;
        len++;
        s++;
        d++;
        i++;
    } while (len < 256);
    s_tty.wlen = len + 12;
    p->len = s_tty.wlen;
    if (sceDeci2ReqSend(s_tty.s, p->dst) < 0) {
        s_tty.wbusy = 0;
        EIntr();
        return -1;
    }
    while (s_tty.wbusy)
        sceDeci2Poll(s_tty.s);
    EIntr();
    return i;
}

/* 0x0035b770 (208 B) read n characters or up to the end of the line */
int sceTtyRead(char *s, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        while (s_tty.q->n == 0)
            ;
        s[i] = *s_tty.q->r;
        QueuePeekReadDone(s_tty.q);
        if (s[i] == '\n' || s[i] == '\r')
            return i + 1;
    }
    return i;
}

/* 0x0035b840 (192 B) open the protocol */
int sceTtyInit(void)
{
    struct TtyPacket *p;

    FlushCache(0);
    s_tty.s = sceDeci2Open(TTYP_PROTO, &s_tty, sceTtyHandler);
    if (s_tty.s < 0)
        return 0;
    s_tty.wbusy = 0;
    s_tty.wlen = 0;
    s_tty.rlen = 0;
    s_tty.rbuf = (struct TtyPacket *)UNCACHED(&s_rbuf);
    p = (struct TtyPacket *)UNCACHED(&s_wbuf);
    s_tty.wbuf = (char *)p;
    p->protocol = TTYP_PROTO;
    p->src = 'E';
    p->dst = 'H';
    p->reserved = 0;
    p->zero = 0;
    s_tty.q = QueueInit(256);
    return 1;
}

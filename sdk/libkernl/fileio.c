// cc: 2.9+2.96 -O2 -G0
/* libkernl: files of the I/O processor. Every call fills the one argument buffer under a semaphore, calls the file server,
   and then waits on its own semaphore, which the answer (command 0x80000011) signals. */
#include "../include/kernel.h"
#include <stdarg.h>
#include "../include/hw.h"

#define NIOB 32
#define NPATH 1024
#define O_ASYNC 0x8000          /* do not wait for the answer */
#define O_NOWBDC 0x20000000     /* the caller writes the data cache back */
#define IOB_USED 0x10000000

#define ERR_BADF (-9)
#define ERR_AGAIN (-11)
#define ERR_NFILE (-19)
#define ERR_INVAL (-22)
#define ERR_BIND 0xfffeffff
#define ERR_VERSION 0xfffefffc

enum {
    FS_OPEN, FS_CLOSE, FS_READ, FS_WRITE, FS_LSEEK, FS_IOCTL, FS_REMOVE, FS_MKDIR, FS_RMDIR, FS_DOPEN, FS_DCLOSE,
    FS_DREAD, FS_GETSTAT, FS_CHSTAT, FS_FORMAT, FS_ADDDRV, FS_DELDRV, FS_RENAME, FS_CHDIR, FS_SYNC, FS_MOUNT,
    FS_UMOUNT, FS_LSEEK64, FS_DEVCTL, FS_SYMLINK, FS_READLINK, FS_IOCTL2, FS_POWEROFF, FS_INIT = 255
};

/* an open file */
struct Iob {
    int fd;
    int flags;
    int pad[2];
};

/* the arguments of a request; each begins with where its answer goes */
struct FsHdr {
    int sema;                   /* negative: nobody waits */
    void *res;
    int size;
};

struct FsOpen { struct FsHdr h; int flags, mode; char name[NPATH]; int iob; };
struct FsClose { struct FsHdr h; int fd, iob; };
struct FsLseek { struct FsHdr h; int fd, offset, whence, iob; };
struct FsLseek64 { struct FsHdr h; int fd; long offset; int whence, iob; };
struct FsRead { struct FsHdr h; int fd; void *buf; int size, pad, iob; };
struct FsWrite { struct FsHdr h; int fd; void *buf; int size, nalign; u_char align[16]; int iob; };
struct FsIoctl { struct FsHdr h; int fd, req; char data[NPATH]; void *out; int outLen, inLen; };
struct FsPath { struct FsHdr h; char name[NPATH]; };
struct FsMkdir { struct FsHdr h; int mode; char name[NPATH]; };
struct FsGetstat { struct FsHdr h; void *buf; u_char name[NPATH]; };
struct FsChstat { struct FsHdr h; int mask; char stat[64]; u_char name[NPATH]; };
struct FsFormat { struct FsHdr h; char dev[NPATH], blk[NPATH], arg[NPATH]; int argLen; };
struct FsAdddrv { struct FsHdr h; void *drv; };
struct FsDread { struct FsHdr h; int fd; void *buf; };
struct FsRename { struct FsHdr h; char from[NPATH], to[NPATH]; };
struct FsSync { struct FsHdr h; int pad, flags; char name[NPATH]; };
struct FsMount { struct FsHdr h; char name[NPATH], dev[NPATH], arg[NPATH]; int flags, argLen; };
struct FsDevctl { struct FsHdr h; char name[NPATH], arg[NPATH]; int cmd; u_int argLen; void *buf; u_int bufLen; };
struct FsReadlink { struct FsHdr h; u_int size; void *buf; char name[NPATH]; };

union FsArg {
    struct FsHdr h;
    struct FsOpen open;
    struct FsClose close;
    struct FsLseek lseek;
    struct FsLseek64 lseek64;
    struct FsRead read;
    struct FsWrite write;
    struct FsIoctl ioctl;
    struct FsPath path;
    struct FsMkdir mkdir;
    struct FsGetstat getstat;
    struct FsChstat chstat;
    struct FsFormat format;
    struct FsAdddrv adddrv;
    struct FsDread dread;
    struct FsRename rename;
    struct FsSync sync;
    struct FsMount mount;
    struct FsDevctl devctl;
    struct FsReadlink readlink;
};

/* the ends of a read which do not fill a cache line */
struct FsReadEnds {
    int nHead, nTail;
    u_char *head, *tail;
    u_char headData[64];
    u_char tailData[64];
};

struct PowerOff {
    void (*fn)(void *);
    void *arg;
};

extern int memcmp(const void *a, const void *b, u_int n); /* 0x0036c8d0 */
extern void *memcpy(void *d, const void *s, u_int n); /* 0x0036c968 */
extern void *memset(void *d, int c, u_int n); /* 0x0036cb20 */

extern char s_libName[]; /* 0x00410ac0 */
extern volatile int s_async[32]; /* 0x00410af8 */
extern int s_answer; /* 0x00410b78 */
extern int s_fsInit; /* 0x00410b7c */
extern int s_twoAnswers; /* 0x00410b80 */
extern int s_fsSema; /* 0x00410b84 */
extern int s_iobSema; /* 0x00410b88 */
extern int s_asyncSema; /* 0x00410b8c */
extern char *s_anyRev; /* 0x00410b90 */
void *s_initArg[2]; /* 0x00500140 */
int *s_ioctlArg; /* 0x00500148 */
union FsArg s_arg; /* 0x00500180 */
int s_res[2]; /* 0x00500dc0 */
char s_answers[2][1088]; /* 0x00500e00 */
struct Iob s_iob[NIOB]; /* 0x00501680 */
struct ClientData s_client; /* 0x00501880 */
char s_iopRev[4]; /* 0x005018a8 */
int s_rcvData; /* 0x005018c0 */
struct PowerOff s_powerOff; /* 0x00501900 */

int sceFsInit(void);
void _sceFsSigSema(void);

/* a semaphore for this call, and where its result goes */
#define NEW_SEMA() \
    sp.maxCount = 1; \
    sp.initCount = 0; \
    sp.option = 0; \
    sema = CreateSema(&sp); \
    a->h.sema = sema; \
    a->h.res = &res; \
    a->h.size = sizeof(res)

#define CALL_FAILS(fn, size) (sceSifCallRpc(&s_client, fn, 0, &s_arg, size, s_res, 4, 0, 0) < 0)

/* send the request */
#define SEND(fn, size, err) \
    if (CALL_FAILS(fn, size)) { \
        DeleteSema(sema); \
        _sceFsSigSema(); \
        return err; \
    }

/* did the server take it? */
#define CHECK(err) \
    ok = *(int *)UNCACHED(s_res); \
    _sceFsSigSema(); \
    if (ok == 0) { \
        DeleteSema(sema); \
        return err; \
    }

#define WAIT_ANSWER() \
    WaitSema(sema); \
    DeleteSema(sema)

/* an answer nobody will wait for: remember its semaphore, for the interrupt */
#define ADD_ASYNC() \
    WaitSema(s_asyncSema); \
    for (i = 0; i < 32; i++) { \
        if (s_async[i] == -1) { \
            s_async[i] = a->h.sema; \
            a->h.sema = -a->h.sema; \
            break; \
        } \
    } \
    SignalSema(s_asyncSema)

#define COPY_PATH(dst, src) \
    for (i = 0; i < NPATH; i++) \
        if (((dst)[i] = (src)[i]) == 0) \
            break; \
    if (i == NPATH) \
        (dst)[NPATH - 1] = 0

/* also keeps the length in i */
#define COPY_PATH_LEN(dst, src) \
    for (i = 0; i < NPATH; i++) \
        if (((dst)[i] = (src)[i]) == 0) \
            break; \
    if (i == NPATH) { \
        (dst)[NPATH - 1] = 0; \
        i = NPATH - 1; \
    }

/* 0x0035d948 (96 B) */
void _sceFsIobSemaMK(void)
{
    struct SemaParam sp;

    if (s_iobSema == -1) {
        sp.initCount = 1;
        sp.maxCount = 1;
        sp.option = 0;
        s_iobSema = CreateSema(&sp);
        s_asyncSema = CreateSema(&sp);
    }
}

/* 0x0035d9a8 (136 B) take a free file */
struct Iob *new_iob(void)
{
    struct Iob *p;

    _sceFsIobSemaMK();
    WaitSema(s_iobSema);
    for (p = s_iob; p < s_iob + NIOB; p++) {
        if (p->flags == 0) {
            p->flags = IOB_USED;
            SignalSema(s_iobSema);
            return p;
        }
    }
    SignalSema(s_iobSema);
    return 0;
}

/* 0x0035da30 (112 B) */
struct Iob *get_iob(int fd)
{
    struct Iob *p;

    _sceFsIobSemaMK();
    WaitSema(s_iobSema);
    if ((u_int)fd >= NIOB) {
        SignalSema(s_iobSema);
        return 0;
    }
    p = &s_iob[fd];
    SignalSema(s_iobSema);
    return p;
}

/* 0x0035daa0 (904 B) command 0x80000011: the answer to a request: semaphore, request, where the data goes, its size, data */
void _sceFs_Rcv_Intr(struct CmdHdr *p, void *arg)
{
    int sema, fn;
    void *to;
    int len;
    struct FsReadEnds *e;
    void *dst;
    u_int size;
    u_char *d;
    char *r;
    int i;

    s_answer = s_twoAnswers ? p->opt : 0;
    r = (char *)UNCACHED(s_answers[s_answer]);
    memcpy(&sema, r, 4);
    memcpy(&fn, r + 4, 4);
    memcpy(&to, r + 8, 4);
    memcpy(&len, r + 12, 4);
    if (sema >= 0)
        memcpy(to, r + 16, len);
    switch (fn) {
    case FS_READ:
        e = (struct FsReadEnds *)(r + 20);
        if (e->nHead > 0) {
            d = e->head;
            for (i = 0; i < e->nHead; i++)
                d[i] = e->headData[i];
        }
        if (e->nTail > 0) {
            d = e->tail;
            for (i = 0; i < e->nTail; i++)
                d[i] = e->tailData[i];
        }
        break;
    case FS_DREAD:
        memcpy(&dst, r + 20, 4);
        memcpy(dst, r + 24, 324);
        break;
    case FS_GETSTAT:
        memcpy(&dst, r + 20, 4);
        memcpy(dst, r + 24, 64);
        break;
    case FS_DEVCTL:
    case FS_READLINK:
    case FS_IOCTL2:
        memcpy(&dst, r + 20, 4);
        memcpy(&size, r + 24, 4);
        if (size > 1024)
            size = 1024;
        memcpy(dst, r + 28, size);
        break;
    }
    if (sema < 0) {
        sema = -sema;
        for (i = 0; i < 32; i++) {
            if (s_async[i] == sema) {
                s_async[i] = -1;
                break;
            }
        }
    } else
        iSignalSema(sema);
}

/* 0x0035de28 (80 B) */
void _sceFsSemInit(void)
{
    struct SemaParam sp;

    if (s_fsSema == -1) {
        sp.initCount = 1;
        sp.maxCount = 1;
        sp.option = 0;
        s_fsSema = CreateSema(&sp);
    }
}

/* 0x0035de78 (48 B) wait for the argument buffer */
int _sceFsWaitS(int fn)
{
    _sceFsSemInit();
    WaitSema(s_fsSema);
    return 0;
}

/* 0x0035dea8 (16 B) */
void _sceFsSigSema(void)
{
    SignalSema(s_fsSema);
}

/* 0x0035deb8 (152 B) what to call when the power button is pressed; returns the one before */
void *scePowerOffHandler(void (*fn)(void *), void *arg)
{
    struct PowerOff *h = &s_powerOff;
    void *old;
    int on;

    _sceFsWaitS(FS_POWEROFF);
    if (s_fsInit == 0)
        sceFsInit();
    on = DIntr();
    old = h->fn;
    h->arg = arg;
    h->fn = fn;
    if (on)
        EIntr();
    _sceFsSigSema();
    return old;
}

/* 0x0035df50 (48 B) command 0x80000013 */
void _sceFs_Poff_Intr(struct CmdHdr *p, struct PowerOff *h)
{
    if (h->fn)
        h->fn(h->arg);
    sync_memory();
    interrupts_on();
}

/* 0x0035df80 (520 B) bind the file server and tell it where the answers go */
int sceFsInit(void)
{
    struct PowerOff *h = &s_powerOff;
    struct Iob *p;
    int on, v, i;

    sceSifInitRpc(0);
    h->fn = 0;
    h->arg = 0;
    on = DIntr();
    sceSifAddCmdHandler(0x80000011, (CmdFn)_sceFs_Rcv_Intr, &s_rcvData);
    sceSifAddCmdHandler(0x80000013, (CmdFn)_sceFs_Poff_Intr, &s_powerOff);
    if (on)
        EIntr();
    for (;;) {
        if (sceSifBindRpc(&s_client, 0x80000001, 0) < 0)
            return -1;
        if (s_client.serve)
            break;
        i = 0x100000;
        while (--i != -1)
            ;
    }
    _sceFsIobSemaMK();
    WaitSema(s_iobSema);
    for (p = s_iob; p < s_iob + NIOB; p++)
        p->flags = 0;
    SignalSema(s_iobSema);
    s_initArg[0] = s_answers[0];
    s_initArg[1] = s_answers[1];
    if (sceSifCallRpc(&s_client, FS_INIT, 0, s_initArg, 8, s_res, 8, 0, 0) < 0)
        return ERR_BIND;
    memcpy(s_iopRev, UNCACHED(&s_res[0]), 4);
    memcpy(&v, UNCACHED(&s_res[1]), 4);
    s_twoAnswers = v == 2;
    s_fsInit = 1;
    return 0;
}

/* 0x0035e188 (144 B) is the I/O processor's server of another version? */
int _sceFsBadRev(void)
{
    char *rev = &s_libName[12];
    int r = 0;

    if (memcmp(s_iopRev, rev, 4) != 0 && memcmp(s_iopRev, s_anyRev, 4) != 0)
        r = memcmp(rev, s_anyRev, 4) != 0;
    return r;
}

/* 0x0035e218 (56 B) */
int sceFsReset(void)
{
    s_fsInit = 0;
    memset(s_iopRev, 0, 4);
    return 0;
}

/* 0x0035e250 (648 B) */
int sceOpen(const char *name, int flags, ...)
{
    struct FsOpen *a = &s_arg.open;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok, i, mode, n;
    va_list ap;

    _sceFsWaitS(FS_OPEN);
    if (s_fsInit == 0)
        sceFsInit();
    if (_sceFsBadRev()) {
        _sceFsSigSema();
        return ERR_VERSION;
    }
    iob = new_iob();
    if (iob == 0) {
        _sceFsSigSema();
        return ERR_NFILE;
    }
    va_start(ap, flags);
    mode = va_arg(ap, int);
    va_end(ap);
    COPY_PATH(a->name, name);
    a->flags = flags & 0x6fffffff;
    a->mode = mode;
    n = iob - s_iob;
    a->iob = n;
    NEW_SEMA();
    SEND(FS_OPEN, 1048, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    if (res < 0) {
        WaitSema(s_iobSema);
        iob->flags = 0;
        SignalSema(s_iobSema);
        return res;
    }
    ok = n;
    WaitSema(s_iobSema);
    iob->fd = res;
    iob->flags |= flags;
    SignalSema(s_iobSema);
    return ok;
}

/* 0x0035e4d8 (384 B) */
int sceClose(int fd)
{
    struct FsClose *a = &s_arg.close;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_CLOSE);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    a->fd = iob->fd;
    a->iob = iob - s_iob;
    NEW_SEMA();
    SEND(FS_CLOSE, 20, ERR_AGAIN);
    iob->flags = 0;
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    if (res >= 0)
        ok = 0;
    else
        ok = res;
    return ok;
}

/* 0x0035e658 (568 B) */
int sceLseek(int fd, int offset, int whence)
{
    struct FsLseek *a = &s_arg.lseek;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok, i, flags;

    iob = get_iob(fd);
    _sceFsWaitS(FS_LSEEK);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    flags = iob->flags;
    a->fd = iob->fd;
    a->offset = offset;
    a->whence = whence;
    a->iob = iob - s_iob;
    NEW_SEMA();
    if (flags & O_ASYNC) {
        ADD_ASYNC();
    }
    SEND(FS_LSEEK, 28, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    if (flags & O_ASYNC) {
        DeleteSema(sema);
        return 0;
    }
    WAIT_ANSWER();
    return res;
}

/* 0x0035e890 (608 B) */
int sceRead(int fd, void *buf, int size)
{
    struct FsRead *a = &s_arg.read;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok, i, flags;

    iob = get_iob(fd);
    _sceFsWaitS(FS_READ);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    flags = iob->flags;
    a->fd = iob->fd;
    a->buf = buf;
    a->size = size;
    a->iob = iob - s_iob;
    NEW_SEMA();
    if (flags & O_ASYNC) {
        ADD_ASYNC();
    }
    if (!(flags & O_NOWBDC))
        sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(a, 32);
    SEND(FS_READ, 32, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    if (flags & O_ASYNC) {
        DeleteSema(sema);
        return 0;
    }
    WAIT_ANSWER();
    return res;
}

/* 0x0035eaf0 (704 B) the bytes before a 16-byte border go inside the request */
int sceWrite(int fd, void *buf, int size)
{
    struct FsWrite *a = &s_arg.write;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok, i, j, flags, n;

    iob = get_iob(fd);
    _sceFsWaitS(FS_WRITE);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    flags = iob->flags;
    a->fd = iob->fd;
    a->size = size;
    a->buf = buf;
    a->iob = iob - s_iob;
    NEW_SEMA();
    if (flags & O_ASYNC) {
        ADD_ASYNC();
    }
    if (((u_int)buf & 15) == 0)
        n = 0;
    else {
        u_int before = (u_int)buf - 16;

        n = (((u_int)buf >> 4) << 4) - before;
    }
    if (size < n)
        n = size;
    if (!(flags & O_NOWBDC))
        sceSifWriteBackDCache(buf, size);
    buf = UNCACHED(buf);
    a->nalign = n;
    for (j = 0; j < n; j++)
        a->align[j] = ((u_char *)buf)[j];
    SEND(FS_WRITE, 48, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    if (flags & O_ASYNC) {
        DeleteSema(sema);
        return 0;
    }
    WAIT_ANSWER();
    return res;
}

/* 0x0035edb0 (888 B) requests 1 to 3 are about asynchronous calls: is one running, its result (32 or 64 bits) */
int sceIoctl(int fd, int req, void *arg)
{
    struct FsIoctl *a = &s_arg.ioctl;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok, i;
    int valid = 1;              /* never changes: the compiler folds the test below but keeps the 1 in a register */

    iob = get_iob(fd);
    _sceFsWaitS(FS_IOCTL);
    s_ioctlArg = (int *)arg;
    if (s_fsInit == 0)
        sceFsInit();
    if (!valid || iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    a->out = 0;
    a->outLen = 0;
    switch (req) {
    case 1:
        WaitSema(s_asyncSema);
        for (i = 0; i < 32; i++)
            if (s_async[i] != -1)
                break;
        if (i == 32)
            *s_ioctlArg = 0;
        else
            *s_ioctlArg = 1;
        SignalSema(s_asyncSema);
        _sceFsSigSema();
        return 0;
    case 2:
        *(int *)arg = *(int *)UNCACHED(&s_answers[s_answer][16]);
        _sceFsSigSema();
        return 0;
    case 3:
        *(long *)arg = *(long *)UNCACHED(&s_answers[s_answer][16]);
        _sceFsSigSema();
        return 0;
    }
    a->fd = iob->fd;
    a->req = req;
    if (arg == 0)
        a->inLen = 0;
    else {
        a->inLen = NPATH;
        memcpy(a->data, arg, NPATH);
    }
    NEW_SEMA();
    sceSifWriteBackDCache(&s_arg, 1056);
    SEND(FS_IOCTL, 1056, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035f128 (480 B) */
int sceIoctl2(int fd, int req, void *in, u_int inLen, void *out, u_int outLen)
{
    struct FsIoctl *a = &s_arg.ioctl;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_IOCTL2);
    if (s_fsInit == 0)
        sceFsInit();
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    if (inLen > NPATH || outLen > NPATH) {
        _sceFsSigSema();
        return ERR_INVAL;
    }
    if (in == 0)
        a->inLen = 0;
    else
        memcpy(a->data, in, inLen);
    a->fd = iob->fd;
    a->req = req;
    a->inLen = inLen;
    NEW_SEMA();
    a->out = out;
    a->outLen = outLen;
    sceSifWriteBackDCache(&s_arg, 1056);
    SEND(FS_IOCTL2, 1056, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035f308 (424 B) any request whose only argument is a path */
int _sceCallCode(const char *name, int fn)
{
    struct FsPath *a = &s_arg.path;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(fn);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH_LEN(a->name, name);
    NEW_SEMA();
    SEND(fn, i + 13, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035f4b0 (32 B) */
int sceRemove(const char *name)
{
    return _sceCallCode(name, FS_REMOVE);
}

/* 0x0035f4d0 (432 B) */
int sceMkdir(const char *name, int mode)
{
    struct FsMkdir *a = &s_arg.mkdir;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_MKDIR);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH_LEN(a->name, name);
    a->mode = mode;
    NEW_SEMA();
    SEND(FS_MKDIR, i + 17, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035f680 (32 B) */
int sceRmdir(const char *name)
{
    return _sceCallCode(name, FS_RMDIR);
}

/* 0x0035f6a0 (624 B) */
int sceFormat(const char *dev, const char *blk, void *arg, int argLen)
{
    struct FsFormat *a = &s_arg.format;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_FORMAT);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->dev, dev);
    if (blk == 0)
        a->blk[0] = 0;
    else {
        COPY_PATH(a->blk, blk);
    }
    if (argLen > NPATH) {
        _sceFsSigSema();
        return -7;
    }
    for (i = 0; i < argLen; i++)
        a->arg[i] = ((char *)arg)[i];
    a->argLen = argLen;
    NEW_SEMA();
    sceSifWriteBackDCache(&s_arg, 3088);
    SEND(FS_FORMAT, 3088, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035f910 (288 B) */
int sceAddDrv(void *drv)
{
    struct FsAdddrv *a = &s_arg.adddrv;
    struct SemaParam sp;
    int res;
    int sema, ok;

    _sceFsWaitS(FS_ADDDRV);
    if (s_fsInit == 0)
        sceFsInit();
    a->drv = drv;
    NEW_SEMA();
    SEND(FS_ADDDRV, 16, -1);
    CHECK(-1);
    WAIT_ANSWER();
    return res;
}

/* 0x0035fa30 (32 B) */
int sceDelDrv(const char *name)
{
    return _sceCallCode(name, FS_DELDRV);
}

/* 0x0035fa50 (200 B) */
int sceDopen(const char *name)
{
    struct Iob *iob;
    int r;

    _sceFsWaitS(FS_DOPEN);
    if (s_fsInit == 0)
        sceFsInit();
    _sceFsSigSema();
    iob = new_iob();
    if (iob == 0)
        return ERR_NFILE;
    r = _sceCallCode(name, FS_DOPEN);
    if (r < 0) {
        WaitSema(s_iobSema);
        iob->flags = 0;
        SignalSema(s_iobSema);
        return r;
    }
    WaitSema(s_iobSema);
    iob->fd = r;
    r = iob - s_iob;
    SignalSema(s_iobSema);
    return r;
}

/* 0x0035fb18 (360 B) */
int sceDclose(int fd)
{
    struct FsClose *a = &s_arg.close;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_DCLOSE);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    a->fd = iob->fd;
    NEW_SEMA();
    SEND(FS_DCLOSE, 20, ERR_AGAIN);
    iob->flags = 0;
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    if (res >= 0)
        ok = 0;
    else
        ok = res;
    return ok;
}

/* 0x0035fc80 (344 B) (the original waits for the semaphore where the others delete it, when the call fails) */
int sceDread(int fd, void *buf)
{
    struct FsDread *a = &s_arg.dread;
    struct SemaParam sp;
    int res;
    struct Iob *iob;
    int sema, ok;

    iob = get_iob(fd);
    _sceFsWaitS(FS_DREAD);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    a->fd = iob->fd;
    a->buf = buf;
    NEW_SEMA();
    if (CALL_FAILS(FS_DREAD, 32)) {
        WaitSema(sema);
        _sceFsSigSema();
        return ERR_AGAIN;
    }
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035fdd8 (416 B) */
int sceGetstat(const u_char *name, void *buf)
{
    struct FsGetstat *a = &s_arg.getstat;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_GETSTAT);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH_LEN(a->name, name);
    a->buf = buf;
    NEW_SEMA();
    SEND(FS_GETSTAT, i + 17, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x0035ff78 (576 B) */
int sceChstat(const u_char *name, void *stat, int mask)
{
    struct FsChstat *a = &s_arg.chstat;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_CHSTAT);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH_LEN(a->name, name);
    memcpy(a->stat, stat, 64);
    a->mask = mask;
    NEW_SEMA();
    sceSifWriteBackDCache(&s_arg, 1104);
    SEND(FS_CHSTAT, i + 81, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x003601b8 (496 B) */
int sceRename(const char *from, const char *to)
{
    struct FsRename *a = &s_arg.rename;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_RENAME);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->from, from);
    COPY_PATH(a->to, to);
    NEW_SEMA();
    sceSifWriteBackDCache(&s_arg, 2060);
    SEND(FS_RENAME, 2060, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x003603a8 (32 B) */
int sceChdir(const char *name)
{
    return _sceCallCode(name, FS_CHDIR);
}

/* 0x003603c8 (408 B) */
int sceSync(const char *name, int flags)
{
    struct FsSync *a = &s_arg.sync;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_SYNC);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->name, name);
    a->flags = flags;
    NEW_SEMA();
    SEND(FS_SYNC, 1044, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x00360560 (624 B) */
int sceMount(const char *name, const char *dev, int flags, void *arg, int argLen)
{
    struct FsMount *a = &s_arg.mount;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_MOUNT);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->name, name);
    COPY_PATH(a->dev, dev);
    if (argLen > NPATH) {
        _sceFsSigSema();
        return -7;
    }
    for (i = 0; i < argLen; i++)
        a->arg[i] = ((char *)arg)[i];
    a->argLen = argLen;
    a->flags = flags;
    NEW_SEMA();
    sceSifWriteBackDCache(&s_arg, 3092);
    SEND(FS_MOUNT, 3092, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x003607d0 (32 B) */
int sceUmount(const char *name)
{
    return _sceCallCode(name, FS_UMOUNT);
}

/* 0x003607f0 (568 B) */
long sceLseek64(int fd, long offset, int whence)
{
    struct FsLseek64 *a = &s_arg.lseek64;
    struct SemaParam sp;
    long res;
    struct Iob *iob;
    int sema, ok, i, flags;

    iob = get_iob(fd);
    _sceFsWaitS(FS_LSEEK64);
    if (s_fsInit == 0) {
        _sceFsSigSema();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        _sceFsSigSema();
        return ERR_BADF;
    }
    flags = iob->flags;
    a->fd = iob->fd;
    a->offset = offset;
    a->whence = whence;
    a->iob = iob - s_iob;
    NEW_SEMA();
    if (flags & O_ASYNC) {
        ADD_ASYNC();
    }
    SEND(FS_LSEEK64, 32, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    if (flags & O_ASYNC) {
        DeleteSema(sema);
        return 0;
    }
    WAIT_ANSWER();
    return res;
}

/* 0x00360a28 (568 B) */
int sceDevctl(const char *name, int cmd, void *arg, u_int argLen, void *buf, u_int bufLen)
{
    struct FsDevctl *a = &s_arg.devctl;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_DEVCTL);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->name, name);
    if (argLen > NPATH || bufLen > NPATH) {
        _sceFsSigSema();
        return ERR_INVAL;
    }
    for (i = 0; i < argLen; i++)
        a->arg[i] = ((char *)arg)[i];
    a->argLen = argLen;
    a->cmd = cmd;
    NEW_SEMA();
    a->buf = buf;
    a->bufLen = bufLen;
    sceSifWriteBackDCache(&s_arg, 2076);
    SEND(FS_DEVCTL, 2076, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x00360c60 (480 B) */
int sceSymlink(const char *from, const char *to)
{
    struct FsRename *a = &s_arg.rename;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_RENAME);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->from, from);
    COPY_PATH(a->to, to);
    NEW_SEMA();
    SEND(FS_SYMLINK, 2060, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

/* 0x00360e40 (456 B) */
int sceReadlink(const char *name, void *buf, u_int size)
{
    struct FsReadlink *a = &s_arg.readlink;
    struct SemaParam sp;
    int res;
    int sema, ok, i;

    _sceFsWaitS(FS_RENAME);
    if (s_fsInit == 0)
        sceFsInit();
    COPY_PATH(a->name, name);
    if (size >= NPATH)
        size = NPATH - 1;
    a->buf = buf;
    a->size = size;
    sceSifWriteBackDCache(buf, size);
    NEW_SEMA();
    SEND(FS_READLINK, 2060, ERR_AGAIN);
    CHECK(ERR_AGAIN);
    WAIT_ANSWER();
    return res;
}

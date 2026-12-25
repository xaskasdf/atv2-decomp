// cc: 2.9+2.96 -O2 -G0
/* libcdvd: the EE side of the CD/DVD library. "N" commands (read, stream) and "S" commands (status, clock, ...) each have one
   RPC client and one semaphore; the end of a read is told to a callback thread. */
#include "../include/cdvd.h"

#include "../include/hw.h"

typedef struct { CdFile file; char name[256]; void *dest; int layer; } SearchArg;

extern int g_debug;                /* 0x00412950 */
extern int g_cbThread;             /* 0x00412954 */
extern int g_scmdCur;              /* 0x00412958 */
extern int g_ncmdCur;              /* 0x0041295c */
extern volatile int g_cbSema;               /* 0x00412960 */
extern volatile int g_poffBusy;    /* 0x00412964 */
extern volatile int g_ncmdSema;             /* 0x00412968 */
extern volatile int g_scmdSema;             /* 0x0041296c */
extern volatile int g_cbBusy;      /* 0x00412970 */
extern volatile int g_noFlush;              /* 0x00412974 */
extern int g_ncmdBind;             /* 0x00412978 */
extern int g_poffInit;             /* 0x0041297c */
extern int g_searchBind;           /* 0x00412980 */
extern int g_readyBind;            /* 0x00412984 */
extern int g_scmdBind;             /* 0x00412988 */
extern int g_initBind;             /* 0x0041298c */
extern int g_initCount;            /* 0x00412990 */
extern volatile int g_cbFunc;      /* 0x00412994 */
extern volatile int g_cbFuncNum;   /* 0x00412998 */
extern int g_ncmdRecv[];           /* 0x004129c0 */
extern NcmdArg g_ncmdArg; /* 0x00412a40 */
extern ReadEnds g_readEnds;        /* 0x00413a40 */
extern int g_readPos;              /* 0x00413b00 */
extern struct ClientData g_ncmdClient;     /* 0x00413b10 */
extern int g_scmdRecv[];           /* 0x00413b40 */
extern int g_scmdArg;              /* 0x00413f80 */
extern struct ClientData g_scmdClient;     /* 0x00414388 */
typedef void (*CdCallback)(int);
typedef void (*PoffCallback)(void *);
CdCallback g_cdCallback;     /* 0x00503840 */
PoffCallback g_poffCallback; /* 0x00503844 */
void *g_poffArg;            /* 0x00503848 */
volatile int g_cbUnused;             /* 0x0050384c only set to 0 */
int g_thread;               /* 0x00503850 */
struct ThreadParam g_threadStatus; /* 0x00503858 */
struct ThreadParam g_threadParam;  /* 0x00503888 */
SearchArg g_searchArg;      /* 0x005038c0 */
int g_searchRecv[16];         /* 0x00503a00 */
struct ClientData g_searchClient;   /* 0x00503a40 */
struct ClientData g_initClient;     /* 0x00503a68 */
struct ClientData g_readyClient;    /* 0x00503a90 */
int g_initMode;             /* 0x00503ac0 */
int g_readyMode;            /* 0x00503ad0 */
extern char _gp[];                 /* 0x00468ef0 */

int PowerOffCB(void);

#define DELAY() { int i = 0x100000; while (i--) ; }

/* 0x00375340 (40 B) the alarm of sceCdDelayThread */
static void CdDelayAlarm(int id, u_short time, void *sema)
{
    iSignalSema((int)sema);
    sync_memory();
    interrupts_on();
}

/* 0x00375368 (104 B) */
void sceCdDelayThread(unsigned short ticks)
{
    struct SemaParam p; int sema;
    p.maxCount = 1;
    p.initCount = 0;
    p.option = 0;
    sema = CreateSema(&p);
    SetAlarm(ticks, CdDelayAlarm, (void *)sema);
    WaitSema(sema);
    DeleteSema(sema);
}

/* 0x003753d0 (96 B) */
void *sceCdCallback(void (*func)(int))
{
    void *old; int on;
    if (sceCdSync(1)) return 0;
    on = DIntr();
    old = g_cdCallback;
    g_cdCallback = func;
    if (on) EIntr();
    return old;
}

/* 0x00375430 (160 B) a command has ended */
void _sceCd_ncmd_end(volatile int *func)
{
    g_cbFunc = *func;
    g_cbFuncNum = g_cbFunc;
    if (g_cbFunc == 11) { g_cbFunc = 0; g_cbBusy = 0; return; }
    iSignalSema(g_ncmdSema);
    if (g_cbThread && g_cdCallback) iSignalSema(g_cbSema);
    else g_cbBusy = 0;
    g_cbFunc = 0;
}

/* 0x003754d0 (192 B) the callback thread */
void _Cdvd_cbLoop(void *arg)
{
    for (;;) {
        WaitSema(g_cbSema);
        if (g_cbFunc == -1) {
            g_cbBusy = 0;
            g_cbFunc = 0;
            g_cbThread = 0;
            g_cbUnused = 0;
            ExitDeleteThread();
        }
        if (g_debug > 0) scePrintf("sceCdCbfunc= %d sceCdCbfunc_num= %d\n", g_cdCallback, g_cbFuncNum);
        if (g_cdCallback && g_cbFuncNum) g_cdCallback(g_cbFuncNum);
        g_cbBusy = 0;
    }
}

/* 0x00375590 (216 B) */
int sceCdInitEeCB(int priority, void *stack, int stackSize)
{
    int ret = 1;
    if (!g_cbThread) {
        g_thread = GetThreadId();
        ReferThreadStatus(g_thread, &g_threadStatus);
        g_threadParam.stackSize = stackSize;
        g_threadParam.gpReg = _gp;
        g_threadParam.entry = _Cdvd_cbLoop;
        g_threadParam.stack = stack;
        g_threadParam.initPriority = priority;
        g_cbThread = CreateThread(&g_threadParam);
        _StartThread(g_cbThread, 0);
    } else {
        ChangeThreadPriority(g_cbThread, priority);
        ret = 0;
    }
    return ret;
}

/* 0x00375668 (160 B) the end of a read: copy the ends of the buffer which are not whole cache lines */
void _sceCd_cd_read_intr(void *arg)
{
    ReadEnds *e = UNCACHED(arg); int i; u8 *d;
    if (e->size1 > 0) { d = e->dest1; for (i = 0; i < e->size1; i++) d[i] = e->data1[i]; }
    if (e->size2 > 0) { d = e->dest2; for (i = 0; i < e->size2; i++) d[i] = e->data2[i]; }
    _sceCd_ncmd_end(&g_cbFunc);
}

/* 0x00375708 (152 B) */
void cmd_sem_init(void)
{
    struct SemaParam p;
    if (g_ncmdSema != -1 && g_scmdSema != -1) return;
    p.initCount = 1;
    p.maxCount = 1;
    p.option = 0;
    g_ncmdSema = CreateSema(&p);
    g_scmdSema = CreateSema(&p);
    p.initCount = 0;
    g_cbSema = CreateSema(&p);
    g_cbBusy = 0;
}

/* 0x003757a0 (152 B) */
void cdvd_exit(void)
{
    int on;
    if (g_cbThread) { g_cbFunc = -1; SignalSema(g_cbSema); }
    DeleteSema(g_ncmdSema);
    DeleteSema(g_scmdSema);
    DeleteSema(g_cbSema);
    on = DIntr();
    sceSifRemoveCmdHandler(0x80000012);
    if (on) EIntr();
}

/* 0x00375838 (120 B) */
void *sceCdPOffCallback(void (*func)(void *), void *arg)
{
    void *old; int on;
    if (g_poffInit < 0) PowerOffCB();
    on = DIntr();
    old = g_poffCallback;
    g_poffArg = arg;
    g_poffCallback = func;
    if (on) EIntr();
    return old;
}

/* 0x003758b0 (64 B) */
void _sceCd_Poff_Intr(void *packet, void *data)
{
    if (g_poffCallback && !g_poffBusy) g_poffCallback(g_poffArg);
}

/* 0x003758f0 (120 B) */
int PowerOffCB(void)
{
    int on;
    g_poffBusy = 1;
    on = DIntr();
    sceSifAddCmdHandler(0x80000012, _sceCd_Poff_Intr, 0);
    if (on) EIntr();
    g_poffBusy = 0;
    g_poffInit = 1;
    return 1;
}

/* 0x00375968 (792 B) */
int sceCdLayerSearchFile(CdFile *file, const char *name, int layer)
{
    int i, ret;
    cmd_sem_init();
    if (g_ncmdSema != PollSema(g_ncmdSema)) return 0;
    g_ncmdCur = 1;
    ReferThreadStatus(g_thread, &g_threadStatus);
    if (sceCdSync(1)) { SignalSema(g_ncmdSema); return 0; }
    sceSifInitRpc(0);
    if (g_searchBind < 0) {
        for (;;) {
            if (sceSifBindRpc(&g_searchClient, 0x80000597, 0) < 0) {
                if (g_debug > 0) scePrintf("Libcdvd bind err CdSearchFile\n");
                DELAY();
                continue;
            }
            if (g_searchClient.serve) { g_searchBind = 0; break; }
            DELAY();
        }
    }
    for (i = 0; i < 256; i++) {
        if (!(g_searchArg.name[i] = name[i])) break;
    }
    if (i == 256) g_searchArg.name[255] = 0;
    if (g_debug > 0) scePrintf("ee call cmd search %s\n", g_searchArg.name);
    g_searchArg.dest = &g_searchArg;
    g_searchArg.layer = layer;
    sceSifWriteBackDCache(&g_searchArg, sizeof g_searchArg);
    if (sceSifCallRpc(&g_searchClient, 0, 0, &g_searchArg, sizeof g_searchArg, g_searchRecv, 4, 0, 0) < 0) { SignalSema(g_ncmdSema); return 0; }
    __builtin_memcpy(file, (char *)UNCACHED(&g_searchArg), sizeof *file);
    if (g_debug > 0) {
        scePrintf("search name %s\n", file->name);
        if (g_debug > 0) {
            scePrintf("search size %d\n", file->size);
            if (g_debug > 0) scePrintf("search loc lbn %d\n", file->lsn);
        }
    }
    ret = *(int *)UNCACHED(g_searchRecv);
    SignalSema(g_ncmdSema);
    return ret;
}

/* 0x00375c80 (32 B) */
int sceCdSearchFile(CdFile *file, const char *name) { return sceCdLayerSearchFile(file, name, 0); }

/* 0x00375ca0 (368 B) take the semaphore of the N commands and bind their server: 0 = busy */
int _sceCd_ncmd_prechk(int cmd)
{
    cmd_sem_init();
    if (g_ncmdSema != PollSema(g_ncmdSema)) {
        if (g_debug > 0) scePrintf("Ncmd fail sema cur_cmd:%d keep_cmd:%d\n", cmd, g_ncmdCur);
        return 0;
    }
    g_ncmdCur = cmd;
    ReferThreadStatus(g_thread, &g_threadStatus);
    if (sceCdSync(1)) { SignalSema(g_ncmdSema); return 0; }
    sceSifInitRpc(0);
    if (g_ncmdBind >= 0) return 1;
    for (;;) {
        if (sceSifBindRpc(&g_ncmdClient, 0x80000595, 0) < 0) {
            if (g_debug > 0) scePrintf("Libcdvd bind err N CMD\n");
            DELAY();
            continue;
        }
        if (g_ncmdClient.serve) break;
        DELAY();
    }
    g_ncmdBind = 0;
    return 1;
}

/* 0x00375e10 (152 B) */
int sceCdNcmdDiskReady(void)
{
    int ret;
    if (!_sceCd_ncmd_prechk(2)) return 0;
    if (sceSifCallRpc(&g_ncmdClient, 14, 0, 0, 0, g_ncmdRecv, 4, 0, 0) < 0) { SignalSema(g_ncmdSema); return 0; }
    ret = *(int *)UNCACHED(g_ncmdRecv);
    SignalSema(g_ncmdSema);
    return ret;
}

/* 0x00375ea8 (160 B) */
int sceCdSync(int mode)
{
    if (mode == 0) {
        if (g_debug > 0) scePrintf("N cmd wait\n");
        while (g_cbBusy || sceSifCheckStatRpc(&g_ncmdClient.h)) sceCdDelayThread(60);
        return 0;
    }
    if (g_cbBusy || sceSifCheckStatRpc(&g_ncmdClient.h)) return 1;
    return 0;
}

/* 0x00375f48 (112 B) */
int sceCdSyncS(int mode)
{
    if (mode == 0) {
        if (g_debug > 0) scePrintf("S cmd wait\n");
        while (sceSifCheckStatRpc(&g_scmdClient.h)) sceCdDelayThread(60);
        return 0;
    }
    return sceSifCheckStatRpc(&g_scmdClient.h);
}

/* 0x00375fb8 (368 B) the same for the S commands */
int _sceCd_scmd_prechk(int cmd)
{
    cmd_sem_init();
    if (g_scmdSema != PollSema(g_scmdSema)) {
        if (g_debug > 0) scePrintf("Scmd fail sema cur_cmd:%d keep_cmd:%d\n", cmd, g_scmdCur);
        return 0;
    }
    g_scmdCur = cmd;
    ReferThreadStatus(g_thread, &g_threadStatus);
    if (sceCdSyncS(1)) { SignalSema(g_scmdSema); return 0; }
    sceSifInitRpc(0);
    if (g_scmdBind >= 0) return 1;
    for (;;) {
        if (sceSifBindRpc(&g_scmdClient, 0x80000593, 0) < 0) {
            if (g_debug > 0) scePrintf("Libcdvd bind err S cmd\n");
            DELAY();
            continue;
        }
        if (g_scmdClient.serve) break;
        DELAY();
    }
    g_scmdBind = 0;
    return 1;
}

/* 0x00376128 (736 B) */
int sceCdInit(int mode)
{
    int *recv, err, ret, rpc, cdvdman, model;
    if (sceCdSyncS(1)) return 0;
    sceSifInitRpc(0);
    g_thread = GetThreadId();
    g_poffBusy = 1;
    g_searchBind = -1;
    g_ncmdBind = -1;
    g_scmdBind = -1;
    g_readyBind = -1;
    g_initBind = -1;
    g_poffInit = -1;
    g_noFlush = 0;
    g_initCount++;
    for (;;) {
        err = sceSifBindRpc(&g_initClient, 0x80000592, 0);
        if (err < 0) {
            if (g_debug > 0) scePrintf("Libcdvd bind err %d CD_Init %d\n", err, g_initCount);
            DELAY();
        } else {
            if (g_initClient.serve) {
                g_initMode = mode;
                g_initBind = 0;
                sceSifWriteBackDCache(&g_initMode, 4);
                recv = g_scmdRecv;
                if (sceSifCallRpc(&g_initClient, 0, 0, &g_initMode, 4, recv, 16, 0, 0) < 0) { g_poffBusy = 0; return 0; }
                goto ready;             /* out of the loop */
            }
            DELAY();
        }
    }
ready:
    rpc = *(int *)UNCACHED(&recv[1]);
    cdvdman = *(int *)UNCACHED(&recv[2]);
    model = *(int *)UNCACHED(&recv[3]);
    ret = 1;
    if (model == 255) ;
    else if (model == 254) g_debug = 1;
    else if (rpc / 256 < 2 || cdvdman / 256 < 2) ret = 2;
    g_poffBusy = 0;
    switch (mode) {
    case 5:
        if (g_debug > 0) scePrintf("Libcdvd Exit\n");
        cdvd_exit();
        g_ncmdSema = -1;
        g_scmdSema = -1;
        g_cbSema = -1;
        break;
    case 0:
    case 1:
    default:
        cmd_sem_init();
        PowerOffCB();
        break;
    }
    return ret;
}

/* 0x00376408 (504 B) */
int sceCdDiskReady(int mode)
{
    int ret;
    if (g_debug > 0) scePrintf("DiskReady 0\n");
    cmd_sem_init();
    if (g_scmdSema != PollSema(g_scmdSema)) return 6;
    if (sceCdSyncS(1)) {
        SignalSema(g_scmdSema);
        if (mode == 8) return -1;
        return 6;
    }
    sceSifInitRpc(0);
    if (g_readyBind < 0) {
        for (;;) {
            if (sceSifBindRpc(&g_readyClient, 0x8000059a, 0) < 0) {
                if (g_debug > 0) scePrintf("Libcdvd bind err CdDiskReady\n");
                DELAY();
                continue;
            }
            if (g_readyClient.serve) { g_readyBind = 0; break; }
            DELAY();
        }
    }
    g_readyMode = mode;
    sceSifWriteBackDCache(&g_readyMode, 4);
    if (sceSifCallRpc(&g_readyClient, 0, 0, &g_readyMode, 4, g_scmdRecv, 4, 0, 0) < 0) {
        SignalSema(g_scmdSema);
        if (mode == 8) return -1;
        return 6;
    }
    if (g_debug > 0) scePrintf("DiskReady ended\n");
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

/* 0x00376600 (200 B) */
int sceCdMmode(int media)
{
    int *arg = &g_scmdArg, ret;
    if (!_sceCd_scmd_prechk(34)) return 0;
    *arg = media;
    sceSifWriteBackDCache(arg, 4);
    if (sceSifCallRpc(&g_scmdClient, 34, 0, arg, 4, g_scmdRecv, 4, 0, 0) < 0) { SignalSema(g_scmdSema); return 0; }
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

/* 0x003766c8 (48 B) */
int sceCdGetReadPos(void)
{
    if (g_cbFunc == 1) return *(int *)UNCACHED(&g_readPos);
    return 0;
}

/* 0x003766f8 (480 B) */
int sceCdRead(int lbn, int sectors, void *buf, CdRMode *mode)
{
    ReadArg *arg = &g_ncmdArg.read; int size;
    if (!(g_noFlush & 1) && sceCdNcmdDiskReady() == 6) return 0;
    if (!_sceCd_ncmd_prechk(4)) return 0;
    arg->lbn = lbn;
    arg->sectors = sectors;
    arg->buf = buf;
    arg->mode.tryCount = mode->tryCount;
    arg->mode.spindle = mode->spindle;
    arg->mode.dataPattern = mode->dataPattern;
    arg->ends = &g_readEnds;
    arg->pos = &g_readPos;
    switch (mode->dataPattern) {
    case 1: size = sectors * 2328; break;
    case 2: size = sectors * 2340; break;
    case 0:
    default: size = sectors * 2048; break;
    }
    g_readPos = 0;
    if (!(g_noFlush & 2)) sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(&g_readEnds, sizeof g_readEnds);
    sceSifWriteBackDCache(arg, sizeof(ReadArg));
    sceSifWriteBackDCache(&g_readPos, 4);
    if (g_debug > 0) scePrintf("call cdread cmd\n");
    g_cbFunc = 1;
    g_cbBusy = 1;
    if (sceSifCallRpc(&g_ncmdClient, 1, 1, arg, sizeof(ReadArg), 0, 0, _sceCd_cd_read_intr, &g_readEnds) < 0) {
        g_cbFunc = 0;
        g_cbBusy = 0;
        SignalSema(g_ncmdSema);
        return 0;
    }
    if (g_debug > 0) scePrintf("cdread end\n");
    return 1;
}

/* 0x003768d8 (152 B) */
int sceCdGetDiskType(void)
{
    int ret;
    if (!_sceCd_scmd_prechk(1)) return 0;
    if (sceSifCallRpc(&g_scmdClient, 3, 0, 0, 0, g_scmdRecv, 4, 0, 0) < 0) { SignalSema(g_scmdSema); return 0; }
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

/* 0x00376970 (152 B) */
int sceCdGetError(void)
{
    int ret;
    if (!_sceCd_scmd_prechk(3)) return -1;
    if (sceSifCallRpc(&g_scmdClient, 4, 0, 0, 0, g_scmdRecv, 4, 0, 0) < 0) { SignalSema(g_scmdSema); return -1; }
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

/* 0x00376a08 (184 B) */
int sceCdStatus(void)
{
    int ret;
    if (!_sceCd_scmd_prechk(2)) return -1;
    if (sceSifCallRpc(&g_scmdClient, 12, 0, 0, 0, g_scmdRecv, 4, 0, 0) < 0) { SignalSema(g_scmdSema); return -1; }
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    if (g_debug >= 2) scePrintf("status called\n");
    return ret;
}

/* 0x00376ac0 (184 B) */
int sceCdBreak(void)
{
    int ret;
    if (!_sceCd_scmd_prechk(30)) return 0;
    g_cbFunc = 8;
    if (sceSifCallRpc(&g_scmdClient, 22, 0, 0, 0, g_scmdRecv, 4, 0, 0) < 0) { SignalSema(g_scmdSema); g_cbFunc = 0; return 0; }
    g_cbFunc = 0;
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

/* 0x00376b78 (184 B) */
int sceCdPowerOff(int *stat)
{
    int ret;
    if (!_sceCd_scmd_prechk(33)) return 0;
    if (sceSifCallRpc(&g_scmdClient, 33, 0, 0, 0, g_scmdRecv, 8, 0, 0) < 0) { SignalSema(g_scmdSema); return 0; }
    *stat = *(int *)UNCACHED(&g_scmdRecv[1]);
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

/* 0x00376c30 (248 B) */
int sceCdReadClock(struct Clock *clock)
{
    int ret;
    if (!_sceCd_scmd_prechk(15)) return 0;
    if (g_debug > 0) scePrintf("Libcdvd call Clock read 1\n");
    if (sceSifCallRpc(&g_scmdClient, 1, 0, 0, 0, g_scmdRecv, 16, 0, 0) < 0) { SignalSema(g_scmdSema); return 0; }
    *clock = *(struct Clock *)UNCACHED(&g_scmdRecv[1]);
    if (g_debug > 0) scePrintf("Libcdvd call Clock read 2\n");
    ret = *(int *)UNCACHED(g_scmdRecv);
    SignalSema(g_scmdSema);
    return ret;
}

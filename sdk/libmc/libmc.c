// cc: 2.9+2.96 -O2 -G0
/* libmc: the memory card, by RPC to mcserv.irx. A call starts one command; sceMcSync gives its result. */
#include "../include/kernel.h"

#include "../include/hw.h"

typedef unsigned int u32;
typedef unsigned char u8;

typedef struct { int fd, port, slot, size, offset; u32 origin; u8 *buf; void *param; u8 data[16]; } McArg;
typedef struct { int port, slot, mode, maxEntries; void *table; char name[1024]; } McNameArg;
typedef struct { int size1, size2; u8 *dest1, *dest2; u8 data1[64], data2[64], pad[48]; } McReadEnds;
typedef struct { char data[32], name[32]; } McEntry;

extern int g_command;              /* 0x00414410 */
extern int g_sema;                 /* 0x00414414 */
struct ClientData g_mcClient;         /* 0x00503f40 */
int *g_infoType;            /* 0x00503f68 */
int *g_infoFree;            /* 0x00503f6c */
int *g_infoFormat;          /* 0x00503f70 */
McEntry g_entry;            /* 0x00503f80 */
McArg g_arg;                /* 0x00503fc0 */
McNameArg g_nameArg;        /* 0x00503ff0 */
McReadEnds g_ends;          /* 0x00504440 */
char g_pwd[1024];           /* 0x00504500 */
/* Unused: no code of the executable makes an address in here. sceMcChdir gives g_pwd to the IOP, which writes the folder's name;
   it is read back as at most 1023 characters. Only its place in the original's memory shows it. */
char g_pwdUnused[3072];        /* 0x00504900 */
int g_recv[16];             /* 0x00505500 */

extern unsigned strlen(const char *);
extern char *strncpy(char *, const char *, unsigned);
extern void *memcpy(void *, const void *, unsigned);

int sceMcSync(int mode, int *command, int *result);

/* 0x00378a70 (440 B) */
int sceMcInit(void)
{
    int ret; struct SemaParam sema;
    if (g_sema < 0) {
        sema.option = 0;
        sema.initCount = 1;
        sema.maxCount = 1;
        g_sema = CreateSema(&sema);
    }
    sceMcSync(0, 0, 0);
    WaitSema(g_sema);
    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&g_mcClient, 0x80000400, 0) < 0) {
            scePrintf("bind error libmc \n");
            for (;;) ;
        }
        if (g_mcClient.serve) break;
        { int i; for (i = 0x100000; i; i--) ; }
    }
    ret = sceSifCallRpc(&g_mcClient, 254, 0, &g_arg, sizeof g_arg, g_recv, 12, 0, 0);
    SignalSema(g_sema);
    if (ret < 0) { g_mcClient.serve = 0; return ret - 100; }
    if (g_recv[1] < 0x20a) {
        scePrintf("libmc: too old release of mcserv.irx\n");
        g_mcClient.serve = 0;
        return -120;
    }
    if (g_recv[2] < 0x20e) {
        scePrintf("libmc: too old release of mcman.irx\n");
        g_mcClient.serve = 0;
        return -121;
    }
    return g_recv[0];
}

/* 0x00378c28 (64 B) */
int sceMcEnd(void)
{
    if (g_sema >= 0) { DeleteSema(g_sema); g_sema = -1; }
    return 1;
}

/* 0x00378c68 (48 B) for libmc2 and the like */
struct ClientData *_lmcGetClientPtr(int **recv, int **command)
{
    *recv = g_recv;
    *command = &g_command;
    g_recv[15] = g_sema;
    return &g_mcClient;
}

/* 0x00378c98 (184 B) */
int sceMcChangeThreadPriority(int priority)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.origin = priority;
    ret = sceSifCallRpc(&g_mcClient, 20, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 20;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00378d50 (200 B) */
int sceMcGetSlotMax(int port)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.port = port;
    ret = sceSifCallRpc(&g_mcClient, 21, 0, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret != 0) { SignalSema(g_sema); return ret; }
    SignalSema(g_sema);
    return g_recv[0];
}

/* 0x00378e18 (296 B) */
int sceMcOpen(int port, int slot, const char *name, int mode)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name) { SignalSema(g_sema); return -210; }
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.port = port;
    g_nameArg.mode = mode;
    g_nameArg.slot = slot;
    g_nameArg.name[1023] = 0;
    ret = sceSifCallRpc(&g_mcClient, 2, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 2;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00378f40 (56 B) */
int sceMcMkdir(int port, int slot, const char *name)
{
    int ret = sceMcOpen(port, slot, name, 64);
    if (ret == 0) g_command = 11;
    return ret;
}

/* 0x00378f78 (184 B) */
int sceMcClose(int fd)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.fd = fd;
    ret = sceSifCallRpc(&g_mcClient, 3, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 3;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379030 (216 B) */
int sceMcSeek(int fd, int offset, int origin)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.fd = fd;
    g_arg.offset = offset;
    g_arg.origin = origin;
    ret = sceSifCallRpc(&g_mcClient, 4, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 4;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379108 (144 B) the end of a read: copy the ends of the buffer which are not whole cache lines */
void mceIntrReadFixAlign(void *arg)
{
    McReadEnds *e = UNCACHED(arg); int i; u8 *d;
    if (e->size1) { d = e->dest1; for (i = 0; i < e->size1; i++) *d++ = e->data1[i]; }
    if (e->size2) { d = e->dest2; for (i = 0; i < e->size2; i++) *d++ = e->data2[i]; }
}

/* 0x00379198 (280 B) */
int sceMcRead(int fd, void *buf, int size)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.fd = fd;
    g_arg.buf = buf;
    g_arg.size = size;
    g_arg.param = &g_ends;
    sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(&g_ends, sizeof g_ends);
    ret = sceSifCallRpc(&g_mcClient, 5, 1, &g_arg, sizeof g_arg, g_recv, 4, mceIntrReadFixAlign, &g_ends);
    if (ret == 0) g_command = 5;
    else SignalSema(g_sema);
    return ret;
}

/* 0x003792b0 (376 B) */
int sceMcWrite(int fd, const void *buf, int size)
{
    int ret, i;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.fd = fd;
    if (size < 17) {
        g_arg.origin = size;
        g_arg.size = 0;
        g_arg.buf = 0;
    } else {                      /* the bytes before the first whole quadword go in the packet */
        const u8 *bytes = buf, *before = bytes - 16;
        int n = (const u8 *)(((u32)buf - 1) & 0xfffffff0) - before;
        g_arg.origin = n;
        g_arg.size = size - n;
        g_arg.buf = (u8 *)buf + n;
    }
    for (i = 0; i < g_arg.origin; i++) g_arg.data[i] = ((const u8 *)buf)[i];
    FlushCache(0);
    ret = sceSifCallRpc(&g_mcClient, 6, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 6;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379428 (40 B) */
static void McDelayAlarm(int id, u_short time, void *thread)
{
    iWakeupThread((int)thread);
    sync_memory();
    interrupts_on();
}

/* 0x00379450 (72 B) */
void mcDelayThread(unsigned short ticks)
{
    SetAlarm(ticks, McDelayAlarm, (void *)GetThreadId());
    SleepThread();
}

/* 0x00379498 (224 B) 1 = finished, 0 = running, -1 = nothing was started */
int sceMcSync(int mode, int *command, int *result)
{
    int busy;
    if (!g_command) return -1;
    busy = sceSifCheckStatRpc(&g_mcClient.h);
    if (mode == 0 && busy) {
        while (sceSifCheckStatRpc(&g_mcClient.h)) mcDelayThread(60);
        busy = 0;
    }
    busy = !busy;
    if (command) *command = g_command;
    if (busy) {
        g_command = 0;
        if (result) *result = g_recv[0];
        SignalSema(g_sema);
    }
    return busy;
}

/* 0x00379578 (88 B) */
void mceGetInfoApdx(void *arg)
{
    int *info = UNCACHED(arg);
    if (g_infoType) *g_infoType = info[0];
    if (g_infoFree) *g_infoFree = info[1];
    if (g_infoFormat) *g_infoFormat = info[36];
}

/* 0x003795d0 (384 B) */
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.port = port;
    g_arg.slot = slot;
    g_arg.param = &g_ends;
    if (type) g_arg.origin = 1; else g_arg.origin = 0;
    if (free) g_arg.offset = 1; else g_arg.offset = 0;
    if (format) g_arg.size = 1; else g_arg.size = 0;
    g_infoType = type;
    g_infoFree = free;
    g_infoFormat = format;
    sceSifWriteBackDCache(&g_ends, sizeof g_ends);
    ret = sceSifCallRpc(&g_mcClient, 1, 1, &g_arg, sizeof g_arg, g_recv, 4, mceGetInfoApdx, &g_ends);
    if (ret == 0) g_command = 1;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379750 (112 B) */
int sceMcUdCheckNewCard(void)
{
    if (sceSifCallRpc(&g_mcClient, 53, 0, &g_arg, sizeof g_arg, g_recv, 4, 0, 0) != 0) {
        scePrintf("sceMcUdCheckNewCard RPC faild\n");
        return -1;
    }
    return g_recv[0];
}

/* 0x003797c0 (328 B) */
int sceMcGetDir(int port, int slot, const char *name, int mode, int maxEntries, McEntry *table)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name) { SignalSema(g_sema); return -210; }
    g_nameArg.port = port;
    g_nameArg.slot = slot;
    g_nameArg.mode = mode;
    g_nameArg.maxEntries = maxEntries;
    g_nameArg.table = table;
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.name[1023] = 0;
    if (maxEntries >= 0) sceSifWriteBackDCache(table, maxEntries * 64);
    ret = sceSifCallRpc(&g_mcClient, 13, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 13;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379908 (136 B) */
void mceStorePwd(void *arg)
{
    char *pwd = arg; int n;
    if (!pwd) return;
    n = strlen(UNCACHED(g_pwd)) < 1024 ? strlen(UNCACHED(g_pwd)) : 1023;
    memcpy(pwd, UNCACHED(g_pwd), n);
    pwd[n] = 0;
}

/* 0x00379990 (320 B) */
int sceMcChdir(int port, int slot, const char *name, char *pwd)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name) { SignalSema(g_sema); return -210; }
    g_nameArg.port = port;
    g_nameArg.slot = slot;
    g_nameArg.table = g_pwd;
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.name[1023] = 0;
    sceSifWriteBackDCache(g_pwd, sizeof g_pwd);
    ret = sceSifCallRpc(&g_mcClient, 12, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, mceStorePwd, pwd);
    if (ret == 0) g_command = 12;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379ad0 (208 B) */
int sceMcFormat(int port, int slot)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.port = port;
    g_arg.slot = slot;
    ret = sceSifCallRpc(&g_mcClient, 16, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 16;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379ba0 (280 B) */
int sceMcDelete(int port, int slot, const char *name)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name) { SignalSema(g_sema); return -210; }
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.port = port;
    g_nameArg.slot = slot;
    g_nameArg.name[1023] = 0;
    g_nameArg.mode = 0;
    ret = sceSifCallRpc(&g_mcClient, 15, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 15;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379cb8 (184 B) */
int sceMcFlush(int fd)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.fd = fd;
    ret = sceSifCallRpc(&g_mcClient, 10, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 10;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379d70 (456 B) */
int sceMcSetFileInfo(int port, int slot, const char *name, const McEntry *info, u32 valid)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name) { SignalSema(g_sema); return -210; }
    g_nameArg.port = port;
    g_nameArg.slot = slot;
    valid &= 7;
    g_nameArg.mode = valid;
    g_entry = *info;
    g_nameArg.table = &g_entry;
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.name[1023] = 0;
    FlushCache(0);
    ret = sceSifCallRpc(&g_mcClient, 14, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 14;
    else SignalSema(g_sema);
    return ret;
}

/* 0x00379f38 (344 B) */
int sceMcRename(int port, int slot, const char *name, const char *newName)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name || !newName) { SignalSema(g_sema); return -210; }
    g_nameArg.port = port;
    g_nameArg.slot = slot;
    g_nameArg.mode = 16;
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.name[1023] = 0;
    strncpy(g_entry.name, newName, 32);
    g_entry.name[31] = 0;
    g_nameArg.table = &g_entry;
    FlushCache(0);
    ret = sceSifCallRpc(&g_mcClient, 14, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 19;
    else SignalSema(g_sema);
    return ret;
}

/* 0x0037a090 (208 B) */
int sceMcUnformat(int port, int slot)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    g_arg.port = port;
    g_arg.slot = slot;
    ret = sceSifCallRpc(&g_mcClient, 17, 1, &g_arg, sizeof g_arg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 17;
    else SignalSema(g_sema);
    return ret;
}

/* 0x0037a160 (264 B) */
int sceMcGetEntSpace(int port, int slot, const char *name)
{
    int ret;
    if (!g_mcClient.serve) return -100;
    if (PollSema(g_sema) < 0) return -200;
    if (!name || !*name) { SignalSema(g_sema); return -210; }
    g_nameArg.port = port;
    g_nameArg.slot = slot;
    strncpy(g_nameArg.name, name, 1023);
    g_nameArg.name[1023] = 0;
    ret = sceSifCallRpc(&g_mcClient, 18, 1, &g_nameArg, sizeof g_nameArg, g_recv, 4, 0, 0);
    if (ret == 0) g_command = 18;
    else SignalSema(g_sema);
    return ret;
}

/* libkernl: the types and the functions which its files share and which the other libraries call. The system calls themselves
   are in syscalls.h. The names of the types and of their fields are ours. */
#ifndef SDK_INCLUDE_KERNEL_H
#define SDK_INCLUDE_KERNEL_H

#include "syscalls.h"

/* the same memory, past the data cache */
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))

/* CreateThread takes one, ReferThreadStatus fills one */
struct ThreadParam {
    int status;
    void *entry;
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr;
    u_int option;
    int waitType;               /* these three only from ReferThreadStatus */
    int waitId;
    int wakeupCount;
};

struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    u_int attr;
    u_int option;
};

/* the word of the console's settings */
struct OsdConfig {
    u_int spdif : 1;
    u_int aspect : 2;
    u_int video : 1;
    u_int japanese : 1;
    u_int ps1drv : 8;
    u_int version : 3;
    u_int language : 5;
    int timeZone : 11;
};

/* the clock's time, in BCD */
struct Clock {
    u_char stat;
    u_char second;
    u_char minute;
    u_char hour;
    u_char pad;
    u_char day;
    u_char month;
    u_char year;
};

/* a kernel routine, and the system call which will run it */
struct SyscallEntry {
    int number;
    void *fn;
};

/* an entry of the TLB: four registers of coprocessor 0; and the three tables of tlb.c */
struct TlbEntry {
    int pageMask;
    int entryHi;
    int entryLo0;
    int entryLo1;
};

struct TlbInfo {
    int nKernel;
    int nDefault;
    int nExtended;
    int wired;
    struct TlbEntry *kernel;
    struct TlbEntry *defaults;
    struct TlbEntry *extended;
};

/* the settings of a development machine, which the program gives (scf.c) */
struct ScfT10K {
    short timeZone;
    u_char aspect;
    u_char dateNotation;
    u_char language;
    u_char spdif;
    u_char summerTime;
    u_char timeNotation;
};

/* a transfer to the I/O processor's memory */
struct SifDma {
    u_int data;
    u_int addr;
    int size;
    int mode;
};

/* a command to the other processor begins with this */
struct CmdHdr {
    u_int psize : 8;            /* of the packet */
    u_int dsize : 24;           /* of the data which goes with it */
    u_int daddr;
    int cid;
    int opt;
};

typedef void (*CmdFn)(void *pkt, void *arg);

struct CmdHandler {
    CmdFn fn;
    void *arg;
};

struct ServeData;

/* Remote calls: what a client and a data request have in common */
struct RpcHdr {
    void *pkt;
    int pid;
    int sema;
    int mode;
};

/* a client: sceSifBindRpc leaves the server's address on the other side in `serve`, 0 when there is none yet */
struct ClientData {
    struct RpcHdr h;
    int command;
    void *buf;
    void *cbuf;
    void (*endFn)(void *);
    void *endArg;
    struct ServeData *serve;
};

/* the calls which wait for one thread */
struct QueueData {
    int thread;
    int active;
    struct ServeData *link;
    struct ServeData *start;
    struct ServeData *end;
    void *next;
};

struct ServeData {
    int sid;
    void *(*fn)(int fno, void *data, int size);
    void *buf;
    int size;
    void *(*cfn)(int fno, void *data, int size);
    void *cbuf;
    int size2;
    struct ClientData *client;
    void *addr;
    int fno;
    void *recv;
    int rsize;
    int rmode;
    int rid;
    struct ServeData *link;
    struct ServeData *next;
    struct QueueData *base;
};

struct MPacket;

/* a client of the remote calls for several threads (sifmrpc.c) */
struct MClient {
    struct MPacket *pkt;
    int pid;
    int sema;                   /* the end of the request */
    int mode;
    int command;
    int buf;
    int cbuf;
    void (*endFn)(void *);
    void *endArg;
    int serve;
    int lock;                   /* one call at a time */
    int result;
    int bufferSize;             /* what the server's thread was made with */
    int stackSize;
    int priority;
};

/* what loading a program gives */
struct ExecData {
    u_int entry;
    u_int gp;
};

/* tlb.c: interrupts off and on; were they on? */
int DIntr(void);
int EIntr(void);
void InitTLBFunctions(void);
int InitTLB(void);
int SetTLBEntry(int i, int mask, int hi, int lo0, int lo1);

/* intr.c: one cause on or off */
int EnableIntc(int cause);
int DisableIntc(int cause);
int EnableDmac(int cause);
int DisableDmac(int cause);
int iEnableIntc(int cause);
int iDisableIntc(int cause);
int iEnableDmac(int cause);
int iDisableDmac(int cause);

/* thread.c */
int InitThread(void);
int iWakeupThread(int id);
int iRotateThreadReadyQueue(int prio);
int iSuspendThread(int id);

/* exec.c: start of the libraries, another program, the end */
void _InitSys(void);
void ResetTLB(void);
int ExecPS2(void *entry, void *gp, int argc, char **argv);
void LoadExecPS2(const char *path, int argc, char **argv);
void Exit(int code);
void ExecOSD(int argc, char **argv);

/* cache.c, sifdc.c: write the data cache back or drop it, from address to address, or an object */
void SyncDCache(u_int lo, u_int hi);
void iSyncDCache(u_int lo, u_int hi);
void InvalidDCache(u_int lo, u_int hi);
void iInvalidDCache(u_int lo, u_int hi);
void sceSifWriteBackDCache(void *p, int size);

/* vsync.c: wait for the next vertical blank; the second also gives the GS's CSR */
void VSync(void);
long VSync2(void);

/* deci2.c, tty.c, kprintf.c: the debugger and the console */
int sceDeci2Open(u_short protocol, void *opt, void (*handler)(int event, int param, void *opt));
int sceDeci2Close(int s);
int sceDeci2ReqSend(int s, char dest);
void sceDeci2Poll(int s);
int sceDeci2ExRecv(int s, void *buf, u_short len);
int sceDeci2ExSend(int s, void *buf, u_short len);
int sceDeci2ExReqSend(int s, char dest);
int sceDeci2ExLock(int s);
int sceDeci2ExUnLock(int s);
int kputs(const char *s);
int sceTtyInit(void);
int sceTtyWrite(const char *s, int n);
int sceTtyRead(char *s, int n);
void serialPutchar(int c);
void kprintf(const char *fmt, ...);
void scePrintf(const char *fmt, ...);

/* glue.c */
void _resetTty(void);

/* sifcmd.c: commands between the two processors */
int sceSifGetSreg(int i);
int sceSifSetSreg(int i, int v);
void sceSifInitCmd(void);
void sceSifExitCmd(void);
struct CmdHandler *sceSifSetCmdBuffer(struct CmdHandler *h, int n);
struct CmdHandler *sceSifSetSysCmdBuffer(struct CmdHandler *h, int n);
void sceSifAddCmdHandler(int cid, CmdFn fn, void *arg);
void sceSifRemoveCmdHandler(int cid);
int sceSifSendCmd(int cid, void *pkt, int size, void *src, void *dst, int dsize);
int isceSifSendCmd(int cid, void *pkt, int size, void *src, void *dst, int dsize);

/* sifrpc.c: remote calls */
void sceSifInitRpc(int mode);
void sceSifExitRpc(void);
int sceSifGetOtherData(struct RpcHdr *h, void *src, void *dst, int size, int mode);
int sceSifBindRpc(struct ClientData *c, int sid, int mode);
int sceSifCallRpc(struct ClientData *c, int fno, int mode, void *send, int ssize, void *recv, int rsize,
                  void (*endFn)(void *), void *endArg);
int sceSifCheckStatRpc(struct RpcHdr *h);
void sceSifSetRpcQueue(struct QueueData *q, int thread);
void sceSifRegisterRpc(struct ServeData *s, int sid, void *(*fn)(int, void *, int), void *buf,
                       void *(*cfn)(int, void *, int), void *cbuf, struct QueueData *q);
struct ServeData *sceSifRemoveRpc(struct ServeData *s, struct QueueData *q);
struct QueueData *sceSifRemoveRpcQueue(struct QueueData *q);
struct ServeData *sceSifGetNextRequest(struct QueueData *q);
void sceSifExecRequest(struct ServeData *s);
void sceSifRpcLoop(struct QueueData *q);

/* sifminit.c, sifmrpc.c: remote calls for several threads */
void sceSifMInitRpc(int mode);
void sceSifMExitRpc(void);
int sceSifMBindRpc(struct MClient *c, int sid, int mode);
int sceSifMBindRpcParam(struct MClient *c, int sid, int mode, int buffer, int stack, int priority);
int sceSifMUnBindRpc(struct MClient *c, int mode);
int sceSifMCallRpc(struct MClient *c, int fno, int mode, void *send, int ssize, void *recv, int rsize,
                   void (*endFn)(void *), void *endArg);

/* fileio.c: files of the I/O processor */
void *scePowerOffHandler(void (*fn)(void *), void *arg);
int sceFsInit(void);
int sceFsReset(void);
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceLseek(int fd, int offset, int whence);
long sceLseek64(int fd, long offset, int whence);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, void *buf, int size);
int sceIoctl(int fd, int req, void *arg);
int sceIoctl2(int fd, int req, void *in, u_int inLen, void *out, u_int outLen);
int sceRemove(const char *name);
int sceMkdir(const char *name, int mode);
int sceRmdir(const char *name);
int sceFormat(const char *dev, const char *blk, void *arg, int argLen);
int sceAddDrv(void *drv);
int sceDelDrv(const char *name);
int sceDopen(const char *name);
int sceDclose(int fd);
int sceDread(int fd, void *buf);
int sceGetstat(const u_char *name, void *buf);
int sceChstat(const u_char *name, void *stat, int mask);
int sceRename(const char *from, const char *to);
int sceChdir(const char *name);
int sceSync(const char *name, int flags);
int sceMount(const char *name, const char *dev, int flags, void *arg, int argLen);
int sceUmount(const char *name);
int sceDevctl(const char *name, int cmd, void *arg, u_int argLen, void *buf, u_int bufLen);
int sceSymlink(const char *from, const char *to);
int sceReadlink(const char *name, void *buf, u_int size);

/* iopheap.c: memory of the I/O processor */
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(int size);
void *sceSifAllocSysMemory(int type, int size, void *addr);
int sceSifFreeSysMemory(void *p);
int sceSifFreeIopHeap(void *p);
int sceSifLoadIopHeap(const char *path, void *addr);
u_int sceSifQueryMemSize(void);
u_int sceSifQueryMaxFreeMemSize(void);
u_int sceSifQueryTotalFreeMemSize(void);
u_int sceSifQueryBlockTopAddress(void *p);
u_int sceSifQueryBlockSize(void *p);

/* loadfile.c: programs and modules */
int sceSifLoadFileReset(void);
int sceSifStopModule(int id, int argLen, const char *args, int *result);
int sceSifUnloadModule(int id);
int sceSifSearchModuleByName(const char *name);
int sceSifSearchModuleByAddress(void *addr);
int sceSifLoadModuleBuffer(void *addr, int argLen, const char *args);
int sceSifLoadStartModuleBuffer(void *addr, int argLen, const char *args, int *result);
int sceSifLoadModule(const char *path, int argLen, const char *args);
int sceSifLoadStartModule(const char *path, int argLen, const char *args, int *result);
int sceSifLoadElfPart(const char *path, const char *section, struct ExecData *data);
int sceSifLoadElf(const char *path, struct ExecData *data);
int sceSifGetIopAddr(void *addr, void *dst, u_int type);
int sceSifSetIopAddr(void *addr, void *src, int type);

/* iopreset.c: restart the I/O processor */
int sceSifResetIop(const char *arg, int mode);
int sceSifIsAliveIop(void);
int sceSifSyncIop(void);
int sceSifRebootIop(const char *path);

/* scf.c: the console's settings */
int IsT10K(void);
int sceScfGetLanguage(void);
void sceScfSetT10kConfig(void *c);
int sceScfGetAspect(void);
int sceScfGetSpdif(void);
int sceScfGetTimeZone(void);
int sceScfGetDateNotation(void);
int sceScfGetSummerTime(void);
int sceScfGetTimeNotation(void);
void AdjustTime(struct Clock *t, int minutes);
void sceScfGetGMTfromRTC(struct Clock *t);
void sceScfGetLocalTimefromRTC(struct Clock *t);

/* ipu.c, ipuinit.c: the image unit; what a stopped transfer needs to go on */
typedef struct {
    u_int d4madr, d4tadr, d4qwc, d4chcr;
    u_int d3madr, d3qwc, d3chcr;
    u_int ipubp, ipuctrl;
} sceIpuDmaEnv;

void sceIpuInit(void);
int sceIpuSync(int mode, int timeout);
void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);

#endif

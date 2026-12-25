// cc: 2.9+2.96 -O2 -G0
/* libkernl: start of the libraries, and the change to another program. The kernel of some consoles lacks or breaks a few
   calls: their code is in tables here, copied to the kernel's memory with system calls 90, 91 and 116. */
#include "../include/kernel.h"

extern int _ExecPS2(void *entry, void *gp, int argc, char *args[]); /* 0x00359df0 */
extern u_int strlen(const char *s); /* 0x0036fb98 */

extern char *s_kernelArg; /* 0x00410f20 */
extern u_int s_syscallTable; /* 0x004111f8 */
extern struct SyscallEntry s_tableCalls[]; /* 0x00411200 */
extern int __malloc_sema; /* 0x00411210 */
extern int s_threadSema; /* 0x00411214 */
extern int s_execCode[]; /* 0x00411218 */
extern struct SyscallEntry s_execCalls[]; /* 0x004119c0 */
extern struct SyscallEntry s_argCall; /* 0x004119d8 */
extern int s_alarmCode[]; /* 0x004119e0 */
extern int s_alarmCode2[]; /* 0x00412120 */
extern struct SyscallEntry s_alarmCalls[]; /* 0x00412148 */

/* timer 3 */
#define T3_MODE    (*(volatile int *)0x10001810)
#define TIMER_CMPE 0x100        /* interrupt when the count meets the compare register */

/* the kernel's word copy; each part of the library has its own */
#define KCOPY(name) \
    int name(int *dst, int *src, u_int size) \
    { \
        u_int i; \
        for (i = 0; i < size >> 2; i++) \
            *dst++ = *src++; \
        return 0; \
    }

void InitSystemCallTableAddress(void);
void InitExecPS2(void);
void InitAlarm(void);

/* 0x00362e40 (72 B) */
void supplement_crt0(void)
{
    struct SemaParam a, b;

    a.maxCount = 1;
    a.initCount = 1;
    b.maxCount = 1;
    b.initCount = 1;
    __malloc_sema = CreateSema(&a);
    s_threadSema = CreateSema(&b);
}

/* 0x00362e88 (16 B) system call 90 */
int CopyFromKernel(void *dst, void *src, u_int size) SYSCALL(int, 90);

/* 0x00362e98 (56 B) */
int kCopyTable(int *dst, int *src, u_int size);
KCOPY(kCopyTable)

/* 0x00362ed0 (64 B) look for a word in memory */
u_int *kFindAddress(u_int *p, u_int *end, u_int value)
{
    for (; *p != value && p < end; p++)
        ;
    return p < end ? p : 0;
}

/* 0x00362f10 (16 B) system call 131 */
u_int FindAddress(u_int from, u_int to, void *value) SYSCALL(u_int, 131);

/* 0x00362f20 (56 B) the kernel's routine for a system call */
u_int GetSystemCallEntry(int number)
{
    u_int fn;

    CopyFromKernel(&fn, (void *)(s_syscallTable + number * 4), 4);
    return fn;
}

/* 0x00362f58 (256 B) find the kernel's table: where the entries of two routines just installed agree */
void InitSystemCallTableAddress(void)
{
    u_int p, q, t1, t2;

    SetTableSyscall(s_tableCalls[0].number, s_tableCalls[0].fn);
    SetTableSyscall(s_tableCalls[1].number, s_tableCalls[1].fn);
    p = FindAddress(0x80000000, 0x80080000, kFindAddress);
    q = FindAddress(0x80000000, 0x80080000, kCopyTable);
    t1 = p - 131 * 4;
    t2 = q - 90 * 4;
    while (t1 != t2) {
        if (t1 < t2) {
            p = FindAddress(p + 4, 0x80080000, kFindAddress);
            t1 = p - 131 * 4;
        } else {
            q = FindAddress(q + 4, 0x80080000, kCopyTable);
            t2 = q - 90 * 4;
        }
    }
    s_syscallTable = t1;
}

/* 0x00363058 (16 B) system call 116 */
int SetTableSyscall(int number, void *handler) SYSCALL(int, 116);

/* 0x00363068 (64 B) */
void _InitSys(void)
{
    supplement_crt0();
    InitSystemCallTableAddress();
    InitAlarm();
    InitThread();
    InitExecPS2();
    InitTLBFunctions();
}

/* 0x003630a8 (16 B) system call 116 */
void SetExecSyscall(int number, void *handler) SYSCALL_VOID(116);
/* 0x003630b8 (16 B) system call 90 */
int CopyExecToKernel(void *dst, void *src, u_int size) SYSCALL(int, 90);

/* 0x003630c8 (56 B) */
int kCopyExec(int *dst, int *src, u_int size);
KCOPY(kCopyExec)

/* 0x00363100 (16 B) system call 91 */
void *GetExecEntry(int number) SYSCALL(void *, 91);

/* 0x00363110 (104 B) an old kernel does not keep the version field of the configuration */
int PatchIsNeeded(void)
{
    u_int c[2];                 /* whole words of struct OsdConfig, whose version field is bits 13 to 15 */

    GetOsdConfigParam((struct OsdConfig *)&c[0]);
    c[1] = (c[0] & 0xffff1fff) | 0x2000;
    SetOsdConfigParam((struct OsdConfig *)&c[1]);
    GetOsdConfigParam((struct OsdConfig *)&c[1]);
    SetOsdConfigParam((struct OsdConfig *)&c[0]);
    return ((c[1] >> 13) & 7) == 0;
}

/* 0x00363178 (176 B) */
void InitExecPS2(void)
{
    u_int i;

    if (PatchIsNeeded()) {
        SetExecSyscall(s_execCalls[0].number, s_execCalls[0].fn);
        CopyExecToKernel((void *)0x80074000, s_execCode, 1960);
        FlushCache(0);
        FlushCache(2);
        SetExecSyscall(s_execCalls[1].number, s_execCalls[1].fn);
        for (i = 2; i < 3; i++)
            SetExecSyscall(s_execCalls[i].number, GetExecEntry(s_execCalls[i].number));
    }
}

/* 0x00363228 (16 B) system call 90 */
int CopyArgToKernel(void *dst, const void *src, u_int size) SYSCALL(int, 90);

/* 0x00363238 (48 B) by bytes: it takes the place of system call 90 while the arguments are copied */
int kCopyBytes(u_char *dst, u_char *src, u_int size)
{
    u_int i;

    for (i = 0; i < size; i++)
        *dst++ = *src++;
    return 0;
}

/* 0x00363268 (16 B) system call 116 */
void SetArgSyscall(int number, void *handler) SYSCALL_VOID(116);

/* 0x00363278 (280 B) the program's path and arguments, in the kernel's memory: pointers first, then the strings */
char *SetArg(const char *path, int argc, char **argv)
{
    char *p, *table, *first;
    int i, n;

    table = s_kernelArg;
    first = p = table + 64;
    SetArgSyscall(s_argCall.number, s_argCall.fn);
    if (argc > 15)
        argc = 15;
    CopyArgToKernel(table, &p, 4);
    table += 4;
    n = strlen(path) + 1;
    CopyArgToKernel(p, path, n);
    p += n;
    for (i = 0; i < argc; i++) {
        CopyArgToKernel(table, &p, 4);
        table += 4;
        n = strlen(argv[i]) + 1;
        CopyArgToKernel(p, argv[i], n);
        p += n;
    }
    return first;
}

/* 0x00363390 (8 B) */
void ResetTLB(void)
{
    InitTLB();
}

/* 0x00363398 (112 B) */
int ExecPS2(void *entry, void *gp, int argc, char **argv)
{
    SetArg("", argc, argv);
    ResetTLB();
    return _ExecPS2(entry, gp, argc, (char **)(s_kernelArg + 4));
}

/* 0x00363408 (72 B) */
void LoadExecPS2(const char *path, int argc, char **argv)
{
    char *p = SetArg(path, argc, argv);

    ResetTLB();
    _LoadExecPS2(p, argc, (char **)(s_kernelArg + 4));
}

/* 0x00363450 (40 B) */
void Exit(int code)
{
    ResetTLB();
    _Exit(code);
}

/* 0x00363478 (80 B) back to the console's own menu */
void ExecOSD(int argc, char **argv)
{
    SetArg("", argc, argv);
    ResetTLB();
    _ExecOSD(argc, (char **)(s_kernelArg + 4));
}

/* 0x003634c8 (16 B) system call 116 */
void SetAlarmSyscall(int number, void *handler) SYSCALL_VOID(116);
/* 0x003634d8 (16 B) system call 90 */
int CopyAlarmToKernel(void *dst, void *src, u_int size) SYSCALL(int, 90);

/* 0x003634e8 (56 B) */
int kCopyAlarm(int *dst, int *src, u_int size);
KCOPY(kCopyAlarm)

/* 0x00363520 (16 B) system call 91 */
void *GetAlarmEntry(int number) SYSCALL(void *, 91);

/* 0x00363530 (216 B) alarms by timer 3, unless somebody else already uses its compare interrupt */
void InitAlarm(void)
{
    u_int i;

    if (T3_MODE & TIMER_CMPE)
        return;
    SetAlarmSyscall(s_alarmCalls[0].number, s_alarmCalls[0].fn);
    CopyAlarmToKernel((void *)0x80076000, s_alarmCode, 1856);
    CopyAlarmToKernel((void *)0x82000, s_alarmCode2, 40);
    FlushCache(0);
    FlushCache(2);
    SetAlarmSyscall(s_alarmCalls[1].number, s_alarmCalls[1].fn);
    for (i = 2; i < 8; i++)
        SetAlarmSyscall(s_alarmCalls[i].number, GetAlarmEntry(s_alarmCalls[i].number));
}

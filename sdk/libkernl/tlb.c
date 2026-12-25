// cc: 2.9+2.96 -O2 -G0
/* libkernl: the TLB and the handlers of its exceptions; interrupts on and off. */
#include "../include/kernel.h"
#include "../include/hw.h"

#define NTLB 48

extern void SetVCommonHandler(int cause, void *handler); /* 0x00359e60 */
extern void Exit(int code); /* 0x00363450 */

extern int s_tlbCode[]; /* 0x00410ba8 */
extern void *s_tlbHandler; /* 0x00410ed8 */
extern void *s_debugHandlers[]; /* 0x00410ee0 */
extern char *s_kernelArg; /* 0x00410f20 */
extern struct SyscallEntry s_tlbCalls[]; /* 0x00410f28 */
extern struct TlbInfo s_tlb; /* 0x004111d8 */
/* the handlers' own stack, which grows down from `kept`, and what is kept there: 16 bytes for the callee and the program's registers */
struct ExceptionStack {
    char stack[4096];
    char kept[512];
} __attribute__((aligned(16)));
struct ExceptionStack s_excStack; /* 0x00501dc0 */
long s_excHi; /* 0x00502fc0 */
long s_excHi1; /* 0x00502fc8 */
long s_excLo; /* 0x00502fd0 */
long s_excLo1; /* 0x00502fd8 */
long s_excSa; /* 0x00502fe0 */
int s_excEpc; /* 0x00502fe8 */

/* tlb_handlers.c */
extern void _kTLBException(void); /* 0x00362a80 */
extern void _kExitTLBHandler(void); /* 0x00362bc0 */
extern void _kDebugException(void); /* 0x00362cc0 */
int InitTLB32MB(void);

/* 0x00362568 (96 B) */
void *SetTLBHandler(void *fn)
{
    s_tlbHandler = fn;
    SetVTLBRefillHandler(1, _kTLBException);
    SetVTLBRefillHandler(2, _kTLBException);
    SetVTLBRefillHandler(3, _kTLBException);
    return fn;
}

/* 0x003625c8 (136 B) causes 1 to 13 */
void *SetDebugHandler(int cause, void *fn)
{
    void *old;

    if ((u_int)(cause - 1) >= 13)
        return (void *)0xffffffff;
    old = s_debugHandlers[cause];
    s_debugHandlers[cause] = fn;
    if ((u_int)(cause - 1) < 3)
        SetVTLBRefillHandler(cause, _kDebugException);
    else
        SetVCommonHandler(cause, _kDebugException);
    return old;
}

/* 0x00362650 (16 B) system call 90 */
int CopyToKernel(void *dst, void *src, u_int size) SYSCALL(int, 90);

/* 0x00362660 (56 B) what system call 90 runs */
int kCopy(int *dst, int *src, u_int size)
{
    u_int i;

    for (i = 0; i < size >> 2; i++)
        *dst++ = *src++;
    return 0;
}

/* 0x00362698 (16 B) system call 91 */
void *GetEntryAddress(int number) SYSCALL(void *, 91);
/* 0x003626a8 (16 B) system call 116 */
void SetSyscall(int number, void *handler) SYSCALL_VOID(116);

/* 0x003626b8 (200 B) put the TLB routines in the kernel and give them their system calls */
void InitTLBFunctions(void)
{
    u_int i;

    SetSyscall(s_tlbCalls[0].number, s_tlbCalls[0].fn);
    CopyToKernel((void *)0x80075000, s_tlbCode, 816);
    FlushCache(0);
    FlushCache(2);
    SetSyscall(s_tlbCalls[1].number, s_tlbCalls[1].fn);
    SetSyscall(s_tlbCalls[2].number, s_tlbCalls[2].fn);
    for (i = 3; i < 8; i++)
        SetSyscall(s_tlbCalls[i].number, GetEntryAddress(s_tlbCalls[i].number));
    s_kernelArg = GetEntryAddress(3);
}

/* 0x00362780 (16 B) system call 85 */
int PutTLBEntry(u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1) SYSCALL(int, 85);
/* 0x00362790 (16 B) system call -85 */
int iPutTLBEntry(u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1) SYSCALL(int, -85);
/* 0x003627a0 (16 B) system call 86 */
int _SetTLBEntry(u_int index, u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1) SYSCALL(int, 86);

/* 0x003627b0 (48 B) entries 13 to 47 are the program's */
int SetTLBEntry(int i, int mask, int hi, int lo0, int lo1)
{
    if ((u_int)(i - 13) >= 35)
        return -1;
    return _SetTLBEntry(i, mask, hi, lo0, lo1);
}

/* 0x003627e0 (16 B) system call -86 */
int iSetTLBEntry(u_int index, u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1) SYSCALL(int, -86);
/* 0x003627f0 (16 B) system call 87 */
int GetTLBEntry(u_int index, u_int *pageMask, u_int *entryHi, u_int *entryLo0, u_int *entryLo1) SYSCALL(int, 87);
/* 0x00362800 (16 B) system call -87 */
int iGetTLBEntry(u_int index, u_int *pageMask, u_int *entryHi, u_int *entryLo0, u_int *entryLo1) SYSCALL(int, -87);
/* 0x00362810 (16 B) system call 88 */
int ProbeTLBEntry(u_int entryHi, u_int *pageMask, u_int *entryLo0, u_int *entryLo1) SYSCALL(int, 88);
/* 0x00362820 (16 B) system call -88 */
int iProbeTLBEntry(u_int entryHi, u_int *pageMask, u_int *entryLo0, u_int *entryLo1) SYSCALL(int, -88);
/* 0x00362830 (16 B) system call 89 */
int ExpandScratchPad(u_int page) SYSCALL(int, 89);

/* 0x00362840 (64 B) */
int InitTLB(void)
{
    int n;

    if (GetMemorySize() == 0x2000000)
        n = InitTLB32MB();
    else
        n = _InitTLB();
    return n;
}

/* 0x00362880 (512 B) fill the TLB from the three tables, and clear the rest. (The kernel call leaves $25 alone, so the
   index lives there.) */
int InitTLB32MB(void)
{
    register int i IN_T9;
    struct TlbEntry *e;
    int n, k;

    kprintf("# TLB spad=0 kernel=1:%d default=%d:%d extended=%d:%d\n", s_tlb.nKernel - 1, s_tlb.nKernel,
            s_tlb.nKernel + s_tlb.nDefault - 1, s_tlb.nKernel + s_tlb.nDefault,
            s_tlb.nKernel + s_tlb.nDefault + s_tlb.nExtended - 1);
    clear_cop0_wired();
    sync_pipeline();
    i = 0;
    n = s_tlb.nKernel;
    if (n > NTLB) {
        kprintf("# TLB over flow (1)");
        Exit(1);
    }
    for (e = s_tlb.kernel; i < n; i++, e++)
        _SetTLBEntry(i, e->pageMask, e->entryHi, e->entryLo0, e->entryLo1);
    n = i + s_tlb.nDefault;
    if (n > NTLB) {
        kprintf("# TLB over flow (2)");
        Exit(1);
    }
    for (e = s_tlb.defaults; i < n; i++, e++)
        _SetTLBEntry(i, e->pageMask, e->entryHi, e->entryLo0, e->entryLo1);
    s_tlb.wired = i;
    set_cop0_wired(i);
    sync_pipeline();
    if (s_tlb.nExtended > 0) {
        n = i + s_tlb.nExtended;
        if (n > NTLB) {
            kprintf("# TLB over flow (3)");
            Exit(1);
        }
        for (e = s_tlb.extended; i < n; i++, e++)
            _SetTLBEntry(i, e->pageMask, e->entryHi, e->entryLo0, e->entryLo1);
    }
    for (k = i; k < NTLB; k++)
        _SetTLBEntry(k, 0, 0xe0000000 + (k << 13), 0, 0);
    return i;
}

/* 0x00362de0 (72 B) interrupts off; were they on? */
int DIntr(void)
{
    int s, t;

    s = cop0_status();
    s &= SR_EIE;
    if (s) {
        do {
            interrupts_off();
            sync_pipeline();
            t = cop0_status();
        } while (t & SR_EIE);
    }
    return s != 0;
}

/* 0x00362e28 (24 B) interrupts on; were they on? */
int EIntr(void)
{
    int s;

    s = cop0_status();
    s &= SR_EIE;
    interrupts_on();
    return s != 0;
}

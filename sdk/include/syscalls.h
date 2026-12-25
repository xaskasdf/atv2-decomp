/* libkernl: the kernel's system calls (syscalls.c), and those which tlb.c and exec.c have for themselves.
   The names, the parameters and their types were compared with ps2sdk (https://github.com/ps2dev/ps2sdk,
   ee/kernel/include/kernel.h and syscallnr.h): "Copyright 2001-2004, ps2dev - http://www.ps2dev.org. Licenced under
   Academic Free License version 2.0". No code comes from there. An empty parameter list means: not known. */
#ifndef SDK_INCLUDE_SYSCALLS_H
#define SDK_INCLUDE_SYSCALLS_H

#include "syscall.h"
#include "ee_types.h"

struct ThreadParam;             /* these four: kernel.h */
struct OsdConfig;
struct SemaParam;
struct SifDma;

/* Start and end of a program: the console's reset, the change to another program, the way back. */
void RFU000_FullReset(void);
void ResetEE(u_int init);

/* The video mode: interlace on or off, NTSC or PAL (2, 3), field or frame. */
void SetGsCrt(short interlace, short mode, short field);

/* The end of the program (_Exit: the public Exit first resets the TLB, exec.c) between two reserved numbers. 3: unknown.
   5: ps2sdk calls it ResumeIntrDispatch, a name of its own; the return from an interrupt, not for programs. */
void RFU003();
void _Exit(int code);
void RFU005();

/* Load a program from a file, or start one which is in memory; exec.c has the public functions. */
void _LoadExecPS2(const char *path, int argc, char *args[]);
int _ExecPS2(void *entry, void *gp, int argc, char *args[]);

/* Reserved. 8: ps2sdk calls it ResumeT3IntrDispatch, a name of its own; the return from an alarm.
   9: two arguments, unknown. */
void RFU008();
void RFU009(u_int arg0, u_int arg1);

/* Interrupts between the two processors over the SBUS. */
int AddSbusIntcHandler(int cause, void (*handler)(int cause));
int RemoveSbusIntcHandler(int cause);
int Interrupt2Iop(int cause);

/* The kernel's handlers of exceptions: TLB refill (causes 1 to 3), the other causes (4 to 13), interrupts. */
void SetVTLBRefillHandler(int cause, void *handler);
void SetVCommonHandler(int cause, void *handler);
void SetVInterruptHandler(int cause, void *handler);

/* The handlers of the interrupt controller (INTC) and of the DMA controller: a list for each cause; `next` is the handler
   before which the new one goes (0: first, -1: last). The second form also gives the handler an argument. */
int AddIntcHandler(int cause, int (*handler)(int cause), int next);
int AddIntcHandler2(int cause, int (*handler)(int cause, void *arg, void *addr), int next, void *arg);
int RemoveIntcHandler(int cause, int id);
int AddDmacHandler(int cause, int (*handler)(int channel), int next);
int AddDmacHandler2(int cause, int (*handler)(int channel, void *arg, void *addr), int next, void *arg);
int RemoveDmacHandler(int cause, int id);

/* One cause on or off; intr.c has the public functions, with interrupts off around the call. */
int _EnableIntc(int cause);
int _DisableIntc(int cause);
int _EnableDmac(int cause);
int _DisableDmac(int cause);

/* Alarms, in lines of the display. exec.c installs their code in the kernel, and that code settles which number is which:
   252 and 254 are one routine (it takes three arguments and adds an alarm), 253 and 255 the other (it takes an alarm's
   id and removes it). ps2sdk has its own code there, with 253 and 254 the other way round. */
int SetAlarm(u_short time, void (*handler)(int id, u_short time, void *arg), void *arg);
int ReleaseAlarm(int id);

/* The same for interrupt handlers. */
int _iEnableIntc(int cause);
int _iDisableIntc(int cause);
int _iEnableDmac(int cause);
int _iDisableDmac(int cause);
int iSetAlarm(u_short time, void (*handler)(int id, u_short time, void *arg), void *arg);
int iReleaseAlarm(int id);

/* Threads: life, priority, state. */
int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int _StartThread(int id, void *arg);
void ExitThread(void);
void ExitDeleteThread(void);
int TerminateThread(int id);
int iTerminateThread(int id);
int DisableDispatchThread(void);
int EnableDispatchThread(void);
int ChangeThreadPriority(int id, int priority);
int iChangeThreadPriority(int id, int priority);
int RotateThreadReadyQueue(int priority);
int _iRotateThreadReadyQueue(int priority);
int ReleaseWaitThread(int id);
int iReleaseWaitThread(int id);
int GetThreadId(void);
int ReferThreadStatus(int id, struct ThreadParam *status);
int iReferThreadStatus(int id, struct ThreadParam *status);

/* Threads: sleep and wake up, suspend and resume. thread.c has the public iWakeupThread, iRotateThreadReadyQueue and
   iSuspendThread. */
int SleepThread(void);
int WakeupThread(int id);
int _iWakeupThread(int id);
int CancelWakeupThread(int id);
int iCancelWakeupThread(int id);
int SuspendThread(int id);
int _iSuspendThread(int id);
int ResumeThread(int id);
int iResumeThread(int id);

/* Unknown; ps2sdk gives it no name either, and says that the result is a byte. */
int RFU059(void);

/* The first thread's stack and the heap: the start code (crt0) calls 60 and 61; ps2sdk's names are SetupThread, SetupHeap.
   63: unknown. */
void *RFU060(void *gp, void *stack, int stackSize, void *args, void *exitFn);
void RFU061(void *start, int size);
void *EndOfHeap(void);
void RFU063();

/* Semaphores. (The kernel's iDeleteSema is called with -73 in ps2sdk; this library has 73.) */
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int iSignalSema(int id);
int WaitSema(int id);
int PollSema(int id);
int iPollSema(int id);
int ReferSemaStatus(int id, struct SemaParam *status);
int iReferSemaStatus(int id, struct SemaParam *status);
int iDeleteSema(int id);

/* The console's settings (scf.c reads them), and the GS's display position. */
void SetOsdConfigParam(struct OsdConfig *config);
void GetOsdConfigParam(struct OsdConfig *config);
void GetGsHParam(void *p0, void *p1, void *p2);
int GetGsVParam(void);
void SetGsHParam(void *p0, void *p1, void *p2, void *p3);
void SetGsVParam(int p0);

/* Event flags: the names of 80 to 83 are public, their parameters are not. 84 to 90 were most likely the rest of them, but
   nothing public says so and nothing calls them: only their numbers are known. In this library 85 to 90 are something else
   once tlb.c has changed the kernel's table (85 PutTLBEntry, 86 _SetTLBEntry, 87 GetTLBEntry, 88 ProbeTLBEntry,
   89 ExpandScratchPad, 90 Copy). 91 is GetEntryAddress, which tlb.c and exec.c have for themselves. */
int CreateEventFlag();
int DeleteEventFlag();
int SetEventFlag();
int iSetEventFlag();
int RFU084();
int iRFU085();
int RFU086();
int RFU087();
int iRFU088();
int RFU089();
int iRFU090();
void *RFU091(int number);

/* One handler of a cause on or off (Intc: a cause of the interrupt controller, Dmac: a channel). */
void EnableIntcHandler(u_int cause);
void iEnableIntcHandler(u_int cause);
void DisableIntcHandler(u_int cause);
void iDisableIntcHandler(u_int cause);
void EnableDmacHandler(u_int channel);
void iEnableDmacHandler(u_int channel);
void DisableDmacHandler(u_int channel);
void iDisableDmacHandler(u_int channel);

/* The processor: the caching of the kernel's segment, the caches (op 0: write the data cache back, 2: invalidate the
   instruction cache), the registers of coprocessor 0 and the timer. */
void KSeg0(int mode);
int EnableCache(int caches);
int DisableCache(int caches);
u_int GetCop0(int reg);
void FlushCache(int op);
u_int CpuConfig(u_int config);
u_int iGetCop0(int reg);
void iFlushCache(int op);
u_int iCpuConfig(u_int config);
void sceSifStopDma(void);
void SetCPUTimerHandler(void (*handler)(void));
void SetCPUTimer(int compare);

/* The second word of the console's settings. */
void SetOsdConfigParam2(void *config, int size, int offset);
int GetOsdConfigParam2(void *config, int size, int offset);

/* The GS: the mask of its interrupts, the handler of an illegal access, the flag set at the next vertical blank. */
u_long GsGetIMR(void);
u_long iGsGetIMR(void);
u_long GsPutIMR(u_long mask);
u_long iGsPutIMR(u_long mask);
void SetPgifHandler(void *handler);
void SetVSyncFlag(volatile int *flag, volatile long *csr);

/* The kernel's table of system calls (116 is SetSyscall, which tlb.c and exec.c have for themselves), and its console, which
   is off by default (_print also takes a variable list, as printf does). */
void RFU116(int number, void *handler);
void _print(const char *format);

/* DMA between the two processors: state, transfers, the receiving channel, the shared registers. */
int sceSifDmaStat(int id);
int isceSifDmaStat(int id);
int sceSifSetDma(struct SifDma *dma, int n);
int isceSifSetDma(struct SifDma *dma, int n);
int sceSifSetDChain(void);
int isceSifSetDChain(void);
int sceSifSetReg(u_int reg, int value);
int sceSifGetReg(u_int reg);

/* The rest: the console's menu, the debugger, the machine's kind and memory, the TLB as the kernel sets it. */
void _ExecOSD(int argc, char *args[]);
int Deci2Call(int code, void *args);
void PSMode(void);
int MachineType(void);
int GetMemorySize(void);
int _InitTLB(void);

/* tlb.c: the TLB (numbers 85 to 89 only after InitTLBFunctions has put them in the kernel). Entries are the four words
   of coprocessor 0: PageMask, EntryHi, EntryLo0, EntryLo1. */
int CopyToKernel(void *dst, void *src, u_int size);
void *GetEntryAddress(int number);
void SetSyscall(int number, void *handler);
int PutTLBEntry(u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1);
int iPutTLBEntry(u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1);
int _SetTLBEntry(u_int index, u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1);
int iSetTLBEntry(u_int index, u_int pageMask, u_int entryHi, u_int entryLo0, u_int entryLo1);
int GetTLBEntry(u_int index, u_int *pageMask, u_int *entryHi, u_int *entryLo0, u_int *entryLo1);
int iGetTLBEntry(u_int index, u_int *pageMask, u_int *entryHi, u_int *entryLo0, u_int *entryLo1);
int ProbeTLBEntry(u_int entryHi, u_int *pageMask, u_int *entryLo0, u_int *entryLo1);
int iProbeTLBEntry(u_int entryHi, u_int *pageMask, u_int *entryLo0, u_int *entryLo1);
int ExpandScratchPad(u_int page);

/* exec.c: each part of the library has its own copies of three calls: 90 copy, 91 a routine's address, 116 change one */
int CopyFromKernel(void *dst, void *src, u_int size);
u_int FindAddress(u_int from, u_int to, void *value);
int SetTableSyscall(int number, void *handler);
void SetExecSyscall(int number, void *handler);
int CopyExecToKernel(void *dst, void *src, u_int size);
void *GetExecEntry(int number);
int CopyArgToKernel(void *dst, const void *src, u_int size);
void SetArgSyscall(int number, void *handler);
void SetAlarmSyscall(int number, void *handler);
int CopyAlarmToKernel(void *dst, void *src, u_int size);
void *GetAlarmEntry(int number);

#endif

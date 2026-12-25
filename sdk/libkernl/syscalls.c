// cc: 2.9+2.96 -O2 -G0
/* libkernl: the system calls, one 16-byte routine each, in the order of their addresses. The numbers are the original's
   code; an RFU name is a number which is reserved, or whose use is not known. See syscalls.h for where the names and the
   parameters come from. */
#include "../include/syscalls.h"

/* Start and end of a program: the console's reset, the change to another program, the way back. */
/* 0x00359d80 (16 B) system call 0 */
void RFU000_FullReset(void) SYSCALL_0;
/* 0x00359d90 (16 B) system call 1 */
void ResetEE(u_int init) SYSCALL_VOID(1);

/* The video mode: interlace on or off, NTSC or PAL (2, 3), field or frame. */
/* 0x00359da0 (16 B) system call 2 */
void SetGsCrt(short interlace, short mode, short field) SYSCALL_VOID(2);

/* The end of the program (_Exit: the public Exit first resets the TLB, exec.c) between two reserved numbers. 3: unknown.
   5: ps2sdk calls it ResumeIntrDispatch, a name of its own; the return from an interrupt, not for programs. */
/* 0x00359db0 (16 B) system call 3 */
void RFU003() SYSCALL_VOID(3);
/* 0x00359dc0 (16 B) system call 4 */
void _Exit(int code) SYSCALL_VOID(4);
/* 0x00359dd0 (16 B) system call 5 */
void RFU005() SYSCALL_VOID(5);

/* Load a program from a file, or start one which is in memory; exec.c has the public functions. */
/* 0x00359de0 (16 B) system call 6 */
void _LoadExecPS2(const char *path, int argc, char *args[]) SYSCALL_VOID(6);
/* 0x00359df0 (16 B) system call 7 */
int _ExecPS2(void *entry, void *gp, int argc, char *args[]) SYSCALL(int, 7);

/* Reserved. 8: ps2sdk calls it ResumeT3IntrDispatch, a name of its own; the return from an alarm.
   9: two arguments, unknown. */
/* 0x00359e00 (16 B) system call 8 */
void RFU008() SYSCALL_VOID(8);
/* 0x00359e10 (16 B) system call 9 */
void RFU009(u_int arg0, u_int arg1) SYSCALL_VOID(9);

/* Interrupts between the two processors over the SBUS. */
/* 0x00359e20 (16 B) system call 10 */
int AddSbusIntcHandler(int cause, void (*handler)(int cause)) SYSCALL(int, 10);
/* 0x00359e30 (16 B) system call 11 */
int RemoveSbusIntcHandler(int cause) SYSCALL(int, 11);
/* 0x00359e40 (16 B) system call 12 */
int Interrupt2Iop(int cause) SYSCALL(int, 12);

/* The kernel's handlers of exceptions: TLB refill (causes 1 to 3), the other causes (4 to 13), interrupts. */
/* 0x00359e50 (16 B) system call 13 */
void SetVTLBRefillHandler(int cause, void *handler) SYSCALL_VOID(13);
/* 0x00359e60 (16 B) system call 14 */
void SetVCommonHandler(int cause, void *handler) SYSCALL_VOID(14);
/* 0x00359e70 (16 B) system call 15 */
void SetVInterruptHandler(int cause, void *handler) SYSCALL_VOID(15);

/* The handlers of the interrupt controller (INTC) and of the DMA controller: a list for each cause; `next` is the handler
   before which the new one goes (0: first, -1: last). The second form also gives the handler an argument. */
/* 0x00359e80 (16 B) system call 16 */
int AddIntcHandler(int cause, int (*handler)(int cause), int next) SYSCALL(int, 16);
/* 0x00359e90 (16 B) system call 16 */
int AddIntcHandler2(int cause, int (*handler)(int cause, void *arg, void *addr), int next, void *arg) SYSCALL(int, 16);
/* 0x00359ea0 (16 B) system call 17 */
int RemoveIntcHandler(int cause, int id) SYSCALL(int, 17);
/* 0x00359eb0 (16 B) system call 18 */
int AddDmacHandler(int cause, int (*handler)(int channel), int next) SYSCALL(int, 18);
/* 0x00359ec0 (16 B) system call 18 */
int AddDmacHandler2(int cause, int (*handler)(int channel, void *arg, void *addr), int next, void *arg) SYSCALL(int, 18);
/* 0x00359ed0 (16 B) system call 19 */
int RemoveDmacHandler(int cause, int id) SYSCALL(int, 19);

/* One cause on or off; intr.c has the public functions, with interrupts off around the call. */
/* 0x00359ee0 (16 B) system call 20 */
int _EnableIntc(int cause) SYSCALL(int, 20);
/* 0x00359ef0 (16 B) system call 21 */
int _DisableIntc(int cause) SYSCALL(int, 21);
/* 0x00359f00 (16 B) system call 22 */
int _EnableDmac(int cause) SYSCALL(int, 22);
/* 0x00359f10 (16 B) system call 23 */
int _DisableDmac(int cause) SYSCALL(int, 23);

/* Alarms, in lines of the display. exec.c installs their code in the kernel, and that code settles which number is which:
   252 and 254 are one routine (it takes three arguments and adds an alarm), 253 and 255 the other (it takes an alarm's
   id and removes it). ps2sdk has its own code there, with 253 and 254 the other way round. */
/* 0x00359f20 (16 B) system call 252 */
int SetAlarm(u_short time, void (*handler)(int id, u_short time, void *arg), void *arg) SYSCALL(int, 252);
/* 0x00359f30 (16 B) system call 253 */
int ReleaseAlarm(int id) SYSCALL(int, 253);

/* The same for interrupt handlers. */
/* 0x00359f40 (16 B) system call -26 */
int _iEnableIntc(int cause) SYSCALL(int, -26);
/* 0x00359f50 (16 B) system call -27 */
int _iDisableIntc(int cause) SYSCALL(int, -27);
/* 0x00359f60 (16 B) system call -28 */
int _iEnableDmac(int cause) SYSCALL(int, -28);
/* 0x00359f70 (16 B) system call -29 */
int _iDisableDmac(int cause) SYSCALL(int, -29);
/* 0x00359f80 (16 B) system call -254 */
int iSetAlarm(u_short time, void (*handler)(int id, u_short time, void *arg), void *arg) SYSCALL(int, -254);
/* 0x00359f90 (16 B) system call -255 */
int iReleaseAlarm(int id) SYSCALL(int, -255);

/* Threads: life, priority, state. */
/* 0x00359fa0 (16 B) system call 32 */
int CreateThread(struct ThreadParam *param) SYSCALL(int, 32);
/* 0x00359fb0 (16 B) system call 33 */
int DeleteThread(int id) SYSCALL(int, 33);
/* 0x00359fc0 (16 B) system call 34 */
int _StartThread(int id, void *arg) SYSCALL(int, 34);
/* 0x00359fd0 (16 B) system call 35 */
void ExitThread(void) SYSCALL_VOID(35);
/* 0x00359fe0 (16 B) system call 36 */
void ExitDeleteThread(void) SYSCALL_VOID(36);
/* 0x00359ff0 (16 B) system call 37 */
int TerminateThread(int id) SYSCALL(int, 37);
/* 0x0035a000 (16 B) system call -38 */
int iTerminateThread(int id) SYSCALL(int, -38);
/* 0x0035a010 (16 B) system call 39 */
int DisableDispatchThread(void) SYSCALL(int, 39);
/* 0x0035a020 (16 B) system call 40 */
int EnableDispatchThread(void) SYSCALL(int, 40);
/* 0x0035a030 (16 B) system call 41 */
int ChangeThreadPriority(int id, int priority) SYSCALL(int, 41);
/* 0x0035a040 (16 B) system call -42 */
int iChangeThreadPriority(int id, int priority) SYSCALL(int, -42);
/* 0x0035a050 (16 B) system call 43 */
int RotateThreadReadyQueue(int priority) SYSCALL(int, 43);
/* 0x0035a060 (16 B) system call -44 */
int _iRotateThreadReadyQueue(int priority) SYSCALL(int, -44);
/* 0x0035a070 (16 B) system call 45 */
int ReleaseWaitThread(int id) SYSCALL(int, 45);
/* 0x0035a080 (16 B) system call -46 */
int iReleaseWaitThread(int id) SYSCALL(int, -46);
/* 0x0035a090 (16 B) system call 47 */
int GetThreadId(void) SYSCALL(int, 47);
/* 0x0035a0a0 (16 B) system call 48 */
int ReferThreadStatus(int id, struct ThreadParam *status) SYSCALL(int, 48);
/* 0x0035a0b0 (16 B) system call -49 */
int iReferThreadStatus(int id, struct ThreadParam *status) SYSCALL(int, -49);

/* Threads: sleep and wake up, suspend and resume. thread.c has the public iWakeupThread, iRotateThreadReadyQueue and
   iSuspendThread. */
/* 0x0035a0c0 (16 B) system call 50 */
int SleepThread(void) SYSCALL(int, 50);
/* 0x0035a0d0 (16 B) system call 51 */
int WakeupThread(int id) SYSCALL(int, 51);
/* 0x0035a0e0 (16 B) system call -52 */
int _iWakeupThread(int id) SYSCALL(int, -52);
/* 0x0035a0f0 (16 B) system call 53 */
int CancelWakeupThread(int id) SYSCALL(int, 53);
/* 0x0035a100 (16 B) system call -54 */
int iCancelWakeupThread(int id) SYSCALL(int, -54);
/* 0x0035a110 (16 B) system call 55 */
int SuspendThread(int id) SYSCALL(int, 55);
/* 0x0035a120 (16 B) system call -56 */
int _iSuspendThread(int id) SYSCALL(int, -56);
/* 0x0035a130 (16 B) system call 57 */
int ResumeThread(int id) SYSCALL(int, 57);
/* 0x0035a140 (16 B) system call -58 */
int iResumeThread(int id) SYSCALL(int, -58);

/* Unknown; ps2sdk gives it no name either, and says that the result is a byte. */
/* 0x0035a150 (16 B) system call 59 */
int RFU059(void) SYSCALL(int, 59);

/* The first thread's stack and the heap: the start code (crt0) calls 60 and 61; ps2sdk's names are SetupThread, SetupHeap.
   63: unknown. */
/* 0x0035a160 (16 B) system call 60 */
void *RFU060(void *gp, void *stack, int stackSize, void *args, void *exitFn) SYSCALL(void *, 60);
/* 0x0035a170 (16 B) system call 61 */
void RFU061(void *start, int size) SYSCALL_VOID(61);
/* 0x0035a180 (16 B) system call 62 */
void *EndOfHeap(void) SYSCALL(void *, 62);
/* 0x0035a190 (16 B) system call 63 */
void RFU063() SYSCALL_VOID(63);

/* Semaphores. (The kernel's iDeleteSema is called with -73 in ps2sdk; this library has 73.) */
/* 0x0035a1a0 (16 B) system call 64 */
int CreateSema(struct SemaParam *param) SYSCALL(int, 64);
/* 0x0035a1b0 (16 B) system call 65 */
int DeleteSema(int id) SYSCALL(int, 65);
/* 0x0035a1c0 (16 B) system call 66 */
int SignalSema(int id) SYSCALL(int, 66);
/* 0x0035a1d0 (16 B) system call -67 */
int iSignalSema(int id) SYSCALL(int, -67);
/* 0x0035a1e0 (16 B) system call 68 */
int WaitSema(int id) SYSCALL(int, 68);
/* 0x0035a1f0 (16 B) system call 69 */
int PollSema(int id) SYSCALL(int, 69);
/* 0x0035a200 (16 B) system call -70 */
int iPollSema(int id) SYSCALL(int, -70);
/* 0x0035a210 (16 B) system call 71 */
int ReferSemaStatus(int id, struct SemaParam *status) SYSCALL(int, 71);
/* 0x0035a220 (16 B) system call -72 */
int iReferSemaStatus(int id, struct SemaParam *status) SYSCALL(int, -72);
/* 0x0035a230 (16 B) system call 73 */
int iDeleteSema(int id) SYSCALL(int, 73);

/* The console's settings (scf.c reads them), and the GS's display position. */
/* 0x0035a240 (16 B) system call 74 */
void SetOsdConfigParam(struct OsdConfig *config) SYSCALL_VOID(74);
/* 0x0035a250 (16 B) system call 75 */
void GetOsdConfigParam(struct OsdConfig *config) SYSCALL_VOID(75);
/* 0x0035a260 (16 B) system call 76 */
void GetGsHParam(void *p0, void *p1, void *p2) SYSCALL_VOID(76);
/* 0x0035a270 (16 B) system call 77 */
int GetGsVParam(void) SYSCALL(int, 77);
/* 0x0035a280 (16 B) system call 78 */
void SetGsHParam(void *p0, void *p1, void *p2, void *p3) SYSCALL_VOID(78);
/* 0x0035a290 (16 B) system call 79 */
void SetGsVParam(int p0) SYSCALL_VOID(79);

/* Event flags: the names of 80 to 83 are public, their parameters are not. 84 to 90 were most likely the rest of them, but
   nothing public says so and nothing calls them: only their numbers are known. In this library 85 to 90 are something else
   once tlb.c has changed the kernel's table (85 PutTLBEntry, 86 _SetTLBEntry, 87 GetTLBEntry, 88 ProbeTLBEntry,
   89 ExpandScratchPad, 90 Copy). 91 is GetEntryAddress, which tlb.c and exec.c have for themselves. */
/* 0x0035a2a0 (16 B) system call 80 */
int CreateEventFlag() SYSCALL(int, 80);
/* 0x0035a2b0 (16 B) system call 81 */
int DeleteEventFlag() SYSCALL(int, 81);
/* 0x0035a2c0 (16 B) system call 82 */
int SetEventFlag() SYSCALL(int, 82);
/* 0x0035a2d0 (16 B) system call -83 */
int iSetEventFlag() SYSCALL(int, -83);
/* 0x0035a2e0 (16 B) system call 84 */
int RFU084() SYSCALL(int, 84);
/* 0x0035a2f0 (16 B) system call -85 */
int iRFU085() SYSCALL(int, -85);
/* 0x0035a300 (16 B) system call 86 */
int RFU086() SYSCALL(int, 86);
/* 0x0035a310 (16 B) system call 87 */
int RFU087() SYSCALL(int, 87);
/* 0x0035a320 (16 B) system call -88 */
int iRFU088() SYSCALL(int, -88);
/* 0x0035a330 (16 B) system call 89 */
int RFU089() SYSCALL(int, 89);
/* 0x0035a340 (16 B) system call -90 */
int iRFU090() SYSCALL(int, -90);
/* 0x0035a350 (16 B) system call 91 */
void *RFU091(int number) SYSCALL(void *, 91);

/* One handler of a cause on or off (Intc: a cause of the interrupt controller, Dmac: a channel). */
/* 0x0035a360 (16 B) system call 92 */
void EnableIntcHandler(u_int cause) SYSCALL_VOID(92);
/* 0x0035a370 (16 B) system call -92 */
void iEnableIntcHandler(u_int cause) SYSCALL_VOID(-92);
/* 0x0035a380 (16 B) system call 93 */
void DisableIntcHandler(u_int cause) SYSCALL_VOID(93);
/* 0x0035a390 (16 B) system call -93 */
void iDisableIntcHandler(u_int cause) SYSCALL_VOID(-93);
/* 0x0035a3a0 (16 B) system call 94 */
void EnableDmacHandler(u_int channel) SYSCALL_VOID(94);
/* 0x0035a3b0 (16 B) system call -94 */
void iEnableDmacHandler(u_int channel) SYSCALL_VOID(-94);
/* 0x0035a3c0 (16 B) system call 95 */
void DisableDmacHandler(u_int channel) SYSCALL_VOID(95);
/* 0x0035a3d0 (16 B) system call -95 */
void iDisableDmacHandler(u_int channel) SYSCALL_VOID(-95);

/* The processor: the caching of the kernel's segment, the caches (op 0: write the data cache back, 2: invalidate the
   instruction cache), the registers of coprocessor 0 and the timer. */
/* 0x0035a3e0 (16 B) system call 96 */
void KSeg0(int mode) SYSCALL_VOID(96);
/* 0x0035a3f0 (16 B) system call 97 */
int EnableCache(int caches) SYSCALL(int, 97);
/* 0x0035a400 (16 B) system call 98 */
int DisableCache(int caches) SYSCALL(int, 98);
/* 0x0035a410 (16 B) system call 99 */
u_int GetCop0(int reg) SYSCALL(u_int, 99);
/* 0x0035a420 (16 B) system call 100 */
void FlushCache(int op) SYSCALL_VOID(100);
/* 0x0035a430 (16 B) system call 102 */
u_int CpuConfig(u_int config) SYSCALL(u_int, 102);
/* 0x0035a440 (16 B) system call -103 */
u_int iGetCop0(int reg) SYSCALL(u_int, -103);
/* 0x0035a450 (16 B) system call -104 */
void iFlushCache(int op) SYSCALL_VOID(-104);
/* 0x0035a460 (16 B) system call -106 */
u_int iCpuConfig(u_int config) SYSCALL(u_int, -106);
/* 0x0035a470 (16 B) system call 107 */
void sceSifStopDma(void) SYSCALL_VOID(107);
/* 0x0035a480 (16 B) system call 108 */
void SetCPUTimerHandler(void (*handler)(void)) SYSCALL_VOID(108);
/* 0x0035a490 (16 B) system call 109 */
void SetCPUTimer(int compare) SYSCALL_VOID(109);

/* The second word of the console's settings. */
/* 0x0035a4a0 (16 B) system call 110 */
void SetOsdConfigParam2(void *config, int size, int offset) SYSCALL_VOID(110);
/* 0x0035a4b0 (16 B) system call 111 */
int GetOsdConfigParam2(void *config, int size, int offset) SYSCALL(int, 111);

/* The GS: the mask of its interrupts, the handler of an illegal access, the flag set at the next vertical blank. */
/* 0x0035a4c0 (16 B) system call 112 */
u_long GsGetIMR(void) SYSCALL(u_long, 112);
/* 0x0035a4d0 (16 B) system call -112 */
u_long iGsGetIMR(void) SYSCALL(u_long, -112);
/* 0x0035a4e0 (16 B) system call 113 */
u_long GsPutIMR(u_long mask) SYSCALL(u_long, 113);
/* 0x0035a4f0 (16 B) system call -113 */
u_long iGsPutIMR(u_long mask) SYSCALL(u_long, -113);
/* 0x0035a500 (16 B) system call 114 */
void SetPgifHandler(void *handler) SYSCALL_VOID(114);
/* 0x0035a510 (16 B) system call 115 */
void SetVSyncFlag(volatile int *flag, volatile long *csr) SYSCALL_VOID(115);

/* The kernel's table of system calls (116 is SetSyscall, which tlb.c and exec.c have for themselves), and its console, which
   is off by default (_print also takes a variable list, as printf does). */
/* 0x0035a520 (16 B) system call 116 */
void RFU116(int number, void *handler) SYSCALL_VOID(116);
/* 0x0035a530 (16 B) system call 117 */
void _print(const char *format) SYSCALL_VOID(117);

/* DMA between the two processors: state, transfers, the receiving channel, the shared registers. */
/* 0x0035a540 (16 B) system call 118 */
int sceSifDmaStat(int id) SYSCALL(int, 118);
/* 0x0035a550 (16 B) system call -118 */
int isceSifDmaStat(int id) SYSCALL(int, -118);
/* 0x0035a560 (16 B) system call 119 */
int sceSifSetDma(struct SifDma *dma, int n) SYSCALL(int, 119);
/* 0x0035a570 (16 B) system call -119 */
int isceSifSetDma(struct SifDma *dma, int n) SYSCALL(int, -119);
/* 0x0035a580 (16 B) system call 120 */
int sceSifSetDChain(void) SYSCALL(int, 120);
/* 0x0035a590 (16 B) system call -120 */
int isceSifSetDChain(void) SYSCALL(int, -120);
/* 0x0035a5a0 (16 B) system call 121 */
int sceSifSetReg(u_int reg, int value) SYSCALL(int, 121);
/* 0x0035a5b0 (16 B) system call 122 */
int sceSifGetReg(u_int reg) SYSCALL(int, 122);

/* The rest: the console's menu, the debugger, the machine's kind and memory, the TLB as the kernel sets it. */
/* 0x0035a5c0 (16 B) system call 123 */
void _ExecOSD(int argc, char *args[]) SYSCALL_VOID(123);
/* 0x0035a5d0 (16 B) system call 124 */
int Deci2Call(int code, void *args) SYSCALL(int, 124);
/* 0x0035a5e0 (16 B) system call 125 */
void PSMode(void) SYSCALL_VOID(125);
/* 0x0035a5f0 (16 B) system call 126 */
int MachineType(void) SYSCALL(int, 126);
/* 0x0035a600 (16 B) system call 127 */
int GetMemorySize(void) SYSCALL(int, 127);
/* 0x0035a610 (16 B) system call 130 */
int _InitTLB(void) SYSCALL(int, 130);

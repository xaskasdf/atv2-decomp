/* crt0.cpp - the SDK's start-up (crt0.s, 0x100000-0x1001df) written out
 * as C for reference: _start clears every register (GPRs with PADDUW,
 * HI/LO and their upper halves, the FPU and its accumulator and control
 * register - not expressible here), zeroes the bss, sets up the main
 * thread (gp, a 512 KB stack at the top of memory, the arguments block,
 * _root as its exit) and the heap (from _end, all of it), initializes the
 * libraries, flushes the caches, enables the interrupts and runs main;
 * its result goes to exit. _root (0x1001d0) ends the thread. Vu0Clip.cpp
 * follows at 0x1001e0.
 */
#include "types.h"

extern int   main(int argc, char **argv);                                       /* 0x00156210 */
extern void  _InitSys(void);                                                    /* 0x00363068 */
extern void  FlushCache(int mode);                                              /* 0x0035a420 */
extern void  Exit(int code);                                                    /* 0x00363450 */
extern void *SetupThread(void *gp, void *stack, s32 stackSize, void *args,
                         void (*root)(void));                                   /* syscall 0x3c */
extern void *SetupHeap(void *heap, s32 size);                                   /* syscall 0x3d */
extern void  ExitThread(void);                                                  /* syscall 0x23 */
extern void  EI(void);                                                          /* ei */

#define BSS_START               ((u8 *)0x00460f80)      /* _fbss */
#define BSS_END                 ((u8 *)0x00525900)      /* _end */
#define GP_VALUE                ((void *)0x00468ef0)    /* _gp */
#define STACK_SIZE              0x80000

/* the arguments the loader leaves (argc, then argv[]) */
typedef struct CrtArgs {
    s32         argc;               /* +0x0 */
    char       *argv[16];           /* +0x4 */
} CrtArgs;

CrtArgs g_crtArgs;                              /* 0x00461600 */

void  _root(void);

/* (the peephole pass off: it would turn `or rd, rs, zero` into a daddu, and the
   original, assembled by another tool, keeps the or) */
#pragma peephole off
/* 0x00100008 (448 B) the entry point */
#ifdef __MWERKS__
/* (crt0.s: every register cleared - the GPRs whole with PADDUW, HI/LO and
   their upper halves, SA, the FPU, its accumulator and control register -
   the bss zeroed, the main thread (gp _gp, the stack at the top, the
   arguments, _root its end) and the heap (from _end) set up, the libraries
   started, the caches flushed, the interrupts on, main run and its result
   to exit) */
asm void _start(void)
{
    .set noreorder
    padduw at, zero, zero       /* the 31 general registers = 0, all 128 bits of each */
    padduw v0, zero, zero
    padduw v1, zero, zero
    padduw a0, zero, zero
    padduw a1, zero, zero
    padduw a2, zero, zero
    padduw a3, zero, zero
    padduw t0, zero, zero
    padduw t1, zero, zero
    padduw t2, zero, zero
    padduw t3, zero, zero
    padduw t4, zero, zero
    padduw t5, zero, zero
    padduw t6, zero, zero
    padduw t7, zero, zero
    padduw s0, zero, zero
    padduw s1, zero, zero
    padduw s2, zero, zero
    padduw s3, zero, zero
    padduw s4, zero, zero
    padduw s5, zero, zero
    padduw s6, zero, zero
    padduw s7, zero, zero
    padduw t8, zero, zero
    padduw t9, zero, zero
    padduw gp, zero, zero
    padduw sp, zero, zero
    padduw fp, zero, zero
    padduw ra, zero, zero
    mthi zero                   /* the multiplier's results, high and low */
    mthi1 zero                  /* (and of the second pipeline) */
    mtlo zero
    mtlo1 zero
    mtsah zero, 0               /* the shift amount of qfsrv */
    mtc1 zero, $f0              /* the 32 float registers = 0.0 */
    mtc1 zero, $f1
    mtc1 zero, $f2
    mtc1 zero, $f3
    mtc1 zero, $f4
    mtc1 zero, $f5
    mtc1 zero, $f6
    mtc1 zero, $f7
    mtc1 zero, $f8
    mtc1 zero, $f9
    mtc1 zero, $f10
    mtc1 zero, $f11
    mtc1 zero, $f12
    mtc1 zero, $f13
    mtc1 zero, $f14
    mtc1 zero, $f15
    mtc1 zero, $f16
    mtc1 zero, $f17
    mtc1 zero, $f18
    mtc1 zero, $f19
    mtc1 zero, $f20
    mtc1 zero, $f21
    mtc1 zero, $f22
    mtc1 zero, $f23
    mtc1 zero, $f24
    mtc1 zero, $f25
    mtc1 zero, $f26
    mtc1 zero, $f27
    mtc1 zero, $f28
    mtc1 zero, $f29
    mtc1 zero, $f30
    mtc1 zero, $f31
    adda.s $f0, $f1             /* the accumulator = 0.0 + 0.0 */
    sync.p                      /* the pipeline empty before the control register changes */
    ctc1 zero, $31              /* the float control and condition bits = 0 */
    lui v0, 0x46                /* v0 = 0x00460f80, the start of the bss */
    lui v1, 0x52                /* v1 = 0x00525900, its end */
    addiu v0, v0, 3968
    addiu v1, v1, 22784
clear:
    sq zero, 0(v0)              /* 16 bytes at a time */
    nop
    sltu at, v0, v1             /* until the end; the nops keep the loop from the short-loop fault */
    nop
    nop
    bne at, zero, clear
    addiu v0, v0, 16            /* (in the branch's delay slot) */
    lui a0, 0x47                /* SetupThread(gp = 0x00468ef0, */
    lui a1, 0x0                 /*   stack = -1: at the top of memory, */
    lui a2, 0x8                 /*   its size 0x80000, */
    lui a3, 0x46                /*   the arguments' block 0x00461600, */
    lui t0, 0x10                /*   0x001001d0, _root: where main's thread returns to) */
    addiu a0, a0, -28944
    addiu a1, a1, -1
    addiu a2, a2, 0
    addiu a3, a3, 5632
    addiu t0, t0, 464
    or gp, a0, zero             /* the small data's base */
    addiu v1, zero, 60          /* system call 0x3c: SetupThread */
    syscall 0
    or sp, v0, zero             /* it returns the stack's top */
    lui a0, 0x52                /* SetupHeap(0x00525900, the end of the bss, */
    lui a1, 0x0                 /*   -1: all that is left) */
    addiu a0, a0, 22784
    addiu a1, a1, -1
    addiu v1, zero, 61          /* system call 0x3d: SetupHeap */
    syscall 0
    jal _InitSys                /* the kernel's library started */
    nop
    jal FlushCache              /* FlushCache(0): the data cache written back */
    or a0, zero, zero
    ei                          /* interrupts on */
    lui v0, 0x46                /* v0 = 0x00461600, g_crtArgs, which the loader filled */
    addiu v0, v0, 5632
    lw a0, 0(v0)                /* main(argc, */
    jal main
    addiu a1, v0, 4             /*   argv)  (in the delay slot) */
    j Exit                      /* Exit(what main returned) */
    or a0, v0, zero
}
#else
void _start(void)
{
    u64 *p;

    for (p = (u64 *)BSS_START; p < (u64 *)BSS_END; p += 2) {     /* sq $zero */
        p[0] = 0;
        p[1] = 0;
    }
    SetupThread(GP_VALUE, (void *)-1, STACK_SIZE, &g_crtArgs, _root);
    SetupHeap(BSS_END, -1);
    _InitSys();
    FlushCache(0);
    EI();
    Exit(main(g_crtArgs.argc, g_crtArgs.argv));
}
#endif

/* 0x001001c8 (8 B) Exit(0) (the libraries' abort path) */
#ifdef __MWERKS__
asm void _exit0(void)
{
    .set noreorder
    j Exit                      /* Exit( */
    or a0, zero, zero           /*   0)  (in the delay slot) */
}
#pragma peephole reset
#else
void _exit0(void)
{
    Exit(0);
}
#endif

/* 0x001001d0 (12 B) the main thread's end */
#ifdef __MWERKS__
/* (crt0.s: ExitThread's syscall, 0x23, inline) */
asm void _root(void)
{
    .set noreorder
    addiu v1, zero, 35          /* system call 0x23: ExitThread */
    syscall 0
    nop                         /* (it does not return) */
}
#else
void _root(void)
{
    ExitThread();
}
#endif

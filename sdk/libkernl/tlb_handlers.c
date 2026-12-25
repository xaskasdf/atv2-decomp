// cc: 2.9+2.96 -O2 -G0
/* libkernl: the entries of the exceptions (tlb.c installs them). Three functions in assembly, because C cannot say any part of
   them: they start without a stack and with every register still the program's (only $26 and $27 are free), and they end with
   `eret` or a system call which does not come back. A compiled function would change registers before the first of them is saved.
   On another machine there is nothing for them to do: with SDK_PORTABLE this file is empty, and an emulated exception should
   call *s_tlbHandler, or s_debugHandlers[cause], with these arguments:

       _kTLBException:    handler(status, cause, epc, badVAddr, registers)              and then go on with the program
       _kDebugException:  handler(status, cause, epc, badVAddr, badPAddr, registers)    and stop

   `registers` is s_excStack.kept: 16 bytes for the callee, then the program's registers, 16 bytes each, in the order of
   ALL_REGS. The handler's stack starts at the same address and grows down. */
#include "asm_function.h"

#ifndef SDK_PORTABLE

/* tlb.c has the variables */
extern void *s_tlbHandler; /* 0x00410ed8 */
extern void *s_debugHandlers[]; /* 0x00410ee0 */
extern char s_excStack[]; /* 0x00501dc0 */
extern long s_excHi; /* 0x00502fc0 */
extern long s_excHi1; /* 0x00502fc8 */
extern long s_excLo; /* 0x00502fd0 */
extern long s_excLo1; /* 0x00502fd8 */
extern long s_excSa; /* 0x00502fe0 */
extern int s_excEpc; /* 0x00502fe8 */

/* every register but $0, k0 and k1, each with its place */
#define ALL_REGS(M) \
    M(1, 0) M(2, 1) M(3, 2) M(4, 3) M(5, 4) M(6, 5) M(7, 6) M(8, 7) M(9, 8) M(10, 9) M(11, 10) M(12, 11) M(13, 12) \
    M(14, 13) M(15, 14) M(16, 15) M(17, 16) M(18, 17) M(19, 18) M(20, 19) M(21, 20) M(22, 21) M(23, 22) M(24, 23) \
    M(25, 24) M(28, 27) M(29, 28) M(30, 29) M(31, 30)
#define SAVE_REG(r, n)    "sq $" #r "," #n "*16+16(" K0 ")\n"
#define RESTORE_REG(r, n) "lq $" #r "," #n "*16+16(" K0 ")\n"

/* the results of the multiplications and the shift amount, which only move through a register */
#define SAVE_SPECIAL(from, var)  #from " " V0 "\nlui " AT ",%hi(" #var ")\nsd " V0 ",%lo(" #var ")(" AT ")\n"
#define RESTORE_SPECIAL(to, var) "lui " V0 ",%hi(" #var ")\nld " V0 ",%lo(" #var ")(" V0 ")\n" #to " " V0 "\n"

/* the program's registers to s_excStack.kept: 4096 is its offset, which the assembler cannot take from the struct */
#define SAVE_PROGRAM                                                                                        \
    ADDRESS(K0, s_excStack+4096)            /* k0 = s_excStack.kept */                                      \
    ALL_REGS(SAVE_REG)                      /* the 29 registers, 128 bits each */                           \
    SAVE_SPECIAL(mfhi, s_excHi)             /* now at and v0 are free: the high half of a product */        \
    SAVE_SPECIAL(mfhi1, s_excHi1)           /* the second multiplier's */                                   \
    SAVE_SPECIAL(mflo, s_excLo)             /* the low half */                                              \
    SAVE_SPECIAL(mflo1, s_excLo1)           /* the second multiplier's */                                   \
    SAVE_SPECIAL(mfsa, s_excSa)             /* the shift amount of qfsrv */

/* the handler's first four arguments */
#define EXCEPTION_ARGS                                                                                      \
    "mfc0 " A0 "," STATUS "\n"              /* 1: the status */                                             \
    "mfc0 " A1 "," CAUSE "\n"               /* 2: the cause */                                              \
    "mfc0 " A2 "," EPC "\n"                 /* 3: where the program was */                                  \
    "mfc0 " A3 "," BADVADDR "\n"            /* 4: the address it wanted */

/* leave the exception level but not the kernel */
#define ERET_TO(label)                                                                                      \
    ADDRESS(AT, label)                      /* the return address is the label below */                     \
    "mtc0 " AT "," EPC "\n"                                                                                 \
    "sync.p\n"                              /* EPC counts from here on */                                   \
    "mfc0 " AT "," STATUS "\n"              /* status &= ~1: */                                             \
    "addiu " V0 "," ZERO ",-2\n"                                                                            \
    "and " AT "," AT "," V0 "\n"                                                                            \
    "mtc0 " AT "," STATUS "\n"              /*   no interrupts while the handler runs */                    \
    "sync.p\n"                                                                                              \
    "eret\n"                                /* ends the exception level */                                  \
    #label ":\n"

/* call the routine whose address is in at, on the handlers' own stack */
#define CALL_HANDLER                                                                                        \
    "lui " SP ",%hi(s_excStack+4096)\n"                                                                     \
    "jalr " AT "\n"                                                                                         \
    "addiu " SP "," SP ",%lo(s_excStack+4096)\n"    /* in the delay slot: sp = s_excStack.kept */

/* 0x00362a80 (320 B) asm: an exception of the TLB (causes 1 to 3: modified, load, store): call the program's handler, and return.
   Tried as C: only what follows `eret` (load the handler, set sp, call, system call 84) can be C, and is equal at -O1 with the registers as variables of the file; then the compiler adds `jr ra`, the original has none */
void _kTLBException(void);
ASM_FUNCTION(_kTLBException, 3,
    SAVE_PROGRAM
    EXCEPTION_ARGS
    ADDRESS(T0, s_excStack+4096)            /* 5: the registers */
    STORE_WORD(A2, s_excEpc, AT)            /* EPC also to memory, for _kExitTLBHandler */
    ERET_TO($LtlbHandler)
    LOAD_WORD(AT, s_tlbHandler)             /* s_tlbHandler(status, cause, epc, badVAddr, registers) */
    CALL_HANDLER
    "li " V1 ",-84\n"                       /* system call 84 from an interrupt handler: _kExitTLBHandler, */
    "syscall\n"                             /*   which does not come back here */
    NOP NOP NOP NOP NOP NOP NOP NOP NOP);   /* never reached */

/* 0x00362bc0 (256 B) asm: the kernel's side of system call 84: back to the program, as it was.
   Tried as C: with the registers as variables of the file and one operation for each `lq`, the first 60 instructions are equal at -O1; behind `eret` the compiler adds `jr ra`, the original has none */
void _kExitTLBHandler(void);
ASM_FUNCTION(_kExitTLBHandler, 3,
    "mfc0 " AT "," STATUS "\n"              /* status &= ~0x1b: */
    "addiu " K0 "," ZERO ",-28\n"           /*   (-28 = ~0x1b) */
    "and " AT "," AT "," K0 "\n"            /*   interrupts off, no exception or error level, kernel mode */
    "mtc0 " AT "," STATUS "\n"
    "sync.p\n"
    LOAD_WORD(V0, s_excEpc)                 /* where the program stopped */
    "mtc0 " V0 "," EPC "\n"
    "sync.p\n"
    RESTORE_SPECIAL(mthi, s_excHi)          /* the multipliers' results and the shift amount, while v0 is still free */
    RESTORE_SPECIAL(mthi1, s_excHi1)
    RESTORE_SPECIAL(mtlo, s_excLo)
    RESTORE_SPECIAL(mtlo1, s_excLo1)
    RESTORE_SPECIAL(mtsa, s_excSa)
    "sync.p\n"
    ADDRESS(K0, s_excStack+4096)            /* k0 = s_excStack.kept */
    ALL_REGS(RESTORE_REG)                   /* the 29 registers: from here on only k0 may change */
    "mfc0 " K0 "," STATUS "\n"              /* status |= 0x13: */
    "ori " K0 "," K0 ",0x13\n"              /*   user mode, interrupts on, exception level */
    "mtc0 " K0 "," STATUS "\n"
    "sync.p\n"
    "eret\n"                                /* ends the exception level: the program goes on */
    NOP NOP NOP);                           /* never reached */

/* 0x00362cc0 (288 B) asm: any other exception: call the handler of its cause, and stop.
   Tried as C: only what follows `eret` (find the handler, set sp, call, `break`) can be C, and is equal at -O1 with the registers as variables of the file; then the compiler adds `jr ra`, for which the original has no room */
void _kDebugException(void);
ASM_FUNCTION(_kDebugException, 3,
    SAVE_PROGRAM
    EXCEPTION_ARGS
    "mfc0 " T0 "," BADPADDR "\n"            /* 5: the address of a bus error */
    ADDRESS(T1, s_excStack+4096)            /* 6: the registers */
    ERET_TO($LdebugHandler)
    "andi " V0 "," A1 ",0x7c\n"             /* the cause's bits 2 to 6 are already the offset of a word */
    "lui " AT ",%hi(s_debugHandlers)\n"
    "addu " AT "," AT "," V0 "\n"
    "lw " AT ",%lo(s_debugHandlers)(" AT ")\n"      /* s_debugHandlers[cause](status, cause, epc, badVAddr, badPAddr, registers) */
    CALL_HANDLER
    "break 0x3ff,0x3ff\n"                   /* a handler which returns has nothing to return to */
    NOP);

#endif

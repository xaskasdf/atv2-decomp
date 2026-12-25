/* kernel_alarm.c includes this at its place in the program: the way to the user's mode, in assembly from the first instruction to
   the last. C cannot say it: `eret` leaves the kernel, and the saved ra and sp are the only way back (ReturnFromUser, which is C). */
#include "asm_function.h"

#ifndef SDK_PORTABLE

/* CallUser(program, fn, id, time, arg) */
ASM_FUNCTION(CallUser, 6,
    STORE_WORD(RA, k_savedRa, K0)           /* where ReturnFromUser goes back to */
    STORE_WORD(SP, k_savedSp, K0)           /* the kernel's stack */
    "mtc0 " A0 "," EPC "\n"                 /* `eret` goes to `program` */
    "sync.p\n"
    "daddu " V1 "," A1 "," ZERO "\n"        /* for RunAlarm: the function in v1, */
    "daddu " A0 "," A2 "," ZERO "\n"        /*   and its arguments id, */
    "daddu " A1 "," A3 "," ZERO "\n"        /*   time */
    "daddu " A2 "," T0 "," ZERO "\n"        /*   and arg */
    "mfc0 " K0 "," STATUS "\n"              /* status |= 0x12: */
    "ori " K0 "," K0 ",0x12\n"              /*   user mode, exception level */
    "mtc0 " K0 "," STATUS "\n"
    "sync.p\n"
    "eret\n"                                /* ends the exception level: the user's mode, at `program` */
    NOP);

#endif

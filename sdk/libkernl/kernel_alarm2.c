// cc: 2.9+2.96 -O2 -G0
/* image: 0x00082000 at 0x00412120, s_alarmCode2, 40 bytes */
/* A program for the user's mode: InitAlarm copies it to 0x82000; the kernel runs the function of an alarm with it.
   In assembly from the first instruction to the last, because C cannot say it: it starts without a stack, finds the function to
   call in v1 where CallUser (kernel_alarm_asm.h) left it, must not touch a0 to a2, and ends with a system call which does not
   return. For the same reasons there is no portable version. */
#include "asm_function.h"

/* 0x00082000 (40 B) asm: a stack below 0x81fc0, the function (in v1), system call 8 back to the kernel.
   Tried as C: with sp, v1 and ra as variables of the file the first 5 instructions are equal (-O1); then the compiler adds `jr ra`, or a loop when told that there is no return, the original has neither */
void RunAlarm(void);
ASM_FUNCTION(RunAlarm, 3,
    "lui " SP ",0x8\n"
    "jalr " V1 "\n"                         /* fn(id, time, arg) */
    "addiu " SP "," SP ",0x1fc0\n"          /* in the delay slot: sp = 0x81fc0 */
    "addiu " V1 "," ZERO ",-8\n"            /* system call 8, from an interrupt: */
    "syscall\n"                             /*   ReturnFromUser */
    NOP NOP NOP NOP NOP);                   /* never reached */

// cc: mwcc-3.0.3-loop8 -Cpp_exceptions on -RTTI on
/* The Metrowerks C++ runtime: the two ends of a throw, in assembly from the first instruction to the last. C cannot say them:
   __throw must keep s0 to s8 and f20 to f31 as its caller has them, before a compiled function's own prologue moves them;
   __TransferControl gives all of them and the stack pointer back and jumps into the middle of another function.
   On another machine they are that machine's own: this file has to be written again there. */
#include "exception.h"

struct ThrowContext;                          /* throw.cpp has the fields */
struct ExceptionInfo;
void __ThrowHandler(ThrowContext *c);         /* 0x0034dbd0 */

/* where the fields of ThrowContext (throw.cpp) are */
#define C_TYPE      0
#define C_LOCATION  4
#define C_DTOR      8
#define C_RETURN    16
#define C_SP        20
#define C_THROW_SP  28
#define C_GPR       32
#define C_SAVED     548            /* saved.frame.saved */
#define C_FPR       568
#define C_SIZE      704
/* the parameters */
#define rContext  a0
#define rAddress  a2
#define rType     a0
#define rLocation a1
#define rDtor     a2

/* 0x0034f1a0 (112 B) asm: loads the registers of the function which catches and jumps into it. Its frame stays
   where it is; the stack pointer goes below what the throw had in use, less the frame's area of saved registers.
   Tried as C: with asm statements for the registers and C for the stack pointer and the jump, 276 bytes for 112: the compiler saves the registers first and puts the old ones back at the end */
asm void __TransferControl(ThrowContext *c, ExceptionInfo *info, char *address)
{
    .set noreorder
    lq s0, C_GPR+256(rContext)                /* c->saved.gpr[16] to [23] and [30], 128 bits each: s0 to s8 */
    lq s1, C_GPR+272(rContext)
    lq s2, C_GPR+288(rContext)
    lq s3, C_GPR+304(rContext)
    lq s4, C_GPR+320(rContext)
    lq s5, C_GPR+336(rContext)
    lq s6, C_GPR+352(rContext)
    lq s7, C_GPR+368(rContext)
    lq s8, C_GPR+480(rContext)
    lwc1 $f20, C_FPR+80(rContext)             /* c->saved.fpr[20] to [31] */
    lwc1 $f21, C_FPR+84(rContext)
    lwc1 $f22, C_FPR+88(rContext)
    lwc1 $f23, C_FPR+92(rContext)
    lwc1 $f24, C_FPR+96(rContext)
    lwc1 $f25, C_FPR+100(rContext)
    lwc1 $f26, C_FPR+104(rContext)
    lwc1 $f27, C_FPR+108(rContext)
    lwc1 $f28, C_FPR+112(rContext)
    lwc1 $f29, C_FPR+116(rContext)
    lwc1 $f30, C_FPR+120(rContext)
    lwc1 $f31, C_FPR+124(rContext)
    lw sp, C_THROW_SP(rContext)               /* the stack pointer of the throw, */
    lw v0, C_SAVED(rContext)                  /* the size of the area of saved registers */
    jr rAddress                               /* into the catching function */
    sub sp, sp, v0                            /* in the delay slot: sp -= saved */
}

/* 0x0034f210 (128 B) instruction by instruction: makes a ThrowContext on the stack with the registers as the thrower has them.
   Tried as C: with asm statements for the registers and C for the other fields and the call, 144 bytes for 128: a frame of 720 for 704 with ra in it, `daddu` where the assembler of Metrowerks writes `paddub` for a copy, and a return */
extern "C" asm void __throw(const char *type, void *location, Dtor dtor)
{
    .set noreorder
    paddub v0, sp, zero                       /* the stack pointer of the caller */
    addiu sp, sp, -C_SIZE                     /* room for c, a ThrowContext */
    sq s0, C_GPR+256(sp)                      /* c.saved.gpr[16] to [23] and [30], 128 bits each: s0 to s8 */
    sq s1, C_GPR+272(sp)
    sq s2, C_GPR+288(sp)
    sq s3, C_GPR+304(sp)
    sq s4, C_GPR+320(sp)
    sq s5, C_GPR+336(sp)
    sq s6, C_GPR+352(sp)
    sq s7, C_GPR+368(sp)
    sq s8, C_GPR+480(sp)
    swc1 $f20, C_FPR+80(sp)                   /* c.saved.fpr[20] to [31] */
    swc1 $f21, C_FPR+84(sp)
    swc1 $f22, C_FPR+88(sp)
    swc1 $f23, C_FPR+92(sp)
    swc1 $f24, C_FPR+96(sp)
    swc1 $f25, C_FPR+100(sp)
    swc1 $f26, C_FPR+104(sp)
    swc1 $f27, C_FPR+108(sp)
    swc1 $f28, C_FPR+112(sp)
    swc1 $f29, C_FPR+116(sp)
    swc1 $f30, C_FPR+120(sp)
    swc1 $f31, C_FPR+124(sp)
    sw v0, C_SP(sp)                           /* c.sp = c.throwSp = the stack pointer of the caller */
    sw v0, C_THROW_SP(sp)
    sw ra, C_RETURN(sp)                       /* c.returnAddress: the place of the throw */
    sw rType, C_TYPE(sp)                      /* c.type, c.location, c.dtor: the arguments */
    sw rLocation, C_LOCATION(sp)
    sw rDtor, C_DTOR(sp)
    jal __ThrowHandler                        /* __ThrowHandler(&c): does not return */
    paddub a0, sp, zero                       /* in the delay slot: &c */
    nop
}

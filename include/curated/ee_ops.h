/* ee_ops.h - the EE core's operations which C has no words for: the bus
 * barriers, the interrupt flag, the wait for a DMA channel and the FPU's
 * state kept across an interrupt handler.
 *
 * On another machine there is no such hardware: the barriers and the state
 * are empty statements there, and the wait polls the condition it is given.
 */
#ifndef CURATED_EE_OPS_H
#define CURATED_EE_OPS_H

/* a control register kept as a quadword */
typedef unsigned int FpuControl __attribute__((mode(TI)));

#ifdef __MWERKS__
/* every load and store before it finished (sync.l), and the pipeline too (sync.p) */
#define EE_SYNC_L()     __asm__ __volatile__("sync.l")
#define EE_SYNC_PL()    __asm__ __volatile__("sync.p\n\tsync.l")
/* the same and the interrupts on again: the end of an interrupt handler */
#define EE_SYNC_ENABLE_INTERRUPTS()     __asm__ __volatile__("sync.l\n\tei")
/* waits until the DMA channels in D_PCR are done (bc0f: the condition is COP0's,
   not a value C can read) or 300000000 turns have passed; *left (a quadword) =
   the turns left, 0 when they ran out. done: the same condition in C */
#define EE_WAIT_DMA_DONE(left, done) \
    __asm__ __volatile__( \
    "sync.p\n\t" \
    "sync.l\n\t" \
    "lui $8, 0x11e1\n\t" \
    "ori $8, $8, 0xa300\n" \
    "1:\n\t" \
    "addi $8, $8, -1\n\t" \
    "blez $8, 2f\n\t" \
    "nop\n\t" \
    "bc0f 1b\n" \
    "2:\n\t" \
    "nop\n\t" \
    "sq $8, 0(%0)" \
    : : "r"(left) : "$8", "memory")
/* the interrupted code's FPU registers (all 32) and control registers ($0,
   $31: a quadword each, by $t0 and $t1) kept round a handler's float work */
#define FPU_SAVE(regs, ctl) \
    __asm__ __volatile__( \
    "swc1 $f0, 0(%0)\n" \
    "swc1 $f1, 4(%0)\n" \
    "swc1 $f2, 8(%0)\n" \
    "swc1 $f3, 12(%0)\n" \
    "swc1 $f4, 16(%0)\n" \
    "swc1 $f5, 20(%0)\n" \
    "swc1 $f6, 24(%0)\n" \
    "swc1 $f7, 28(%0)\n" \
    "swc1 $f8, 32(%0)\n" \
    "swc1 $f9, 36(%0)\n" \
    "swc1 $f10, 40(%0)\n" \
    "swc1 $f11, 44(%0)\n" \
    "swc1 $f12, 48(%0)\n" \
    "swc1 $f13, 52(%0)\n" \
    "swc1 $f14, 56(%0)\n" \
    "swc1 $f15, 60(%0)\n" \
    "swc1 $f16, 64(%0)\n" \
    "swc1 $f17, 68(%0)\n" \
    "swc1 $f18, 72(%0)\n" \
    "swc1 $f19, 76(%0)\n" \
    "swc1 $f20, 80(%0)\n" \
    "swc1 $f21, 84(%0)\n" \
    "swc1 $f22, 88(%0)\n" \
    "swc1 $f23, 92(%0)\n" \
    "swc1 $f24, 96(%0)\n" \
    "swc1 $f25, 100(%0)\n" \
    "swc1 $f26, 104(%0)\n" \
    "swc1 $f27, 108(%0)\n" \
    "swc1 $f28, 112(%0)\n" \
    "swc1 $f29, 116(%0)\n" \
    "swc1 $f30, 120(%0)\n" \
    "swc1 $f31, 124(%0)\n" \
    "cfc1 $8, $0\n" \
    "cfc1 $9, $31\n" \
    "sq $8, 0(%1)\n" \
    "sq $9, 16(%1)\n" \
    : : "r"(regs), "r"(ctl) : "memory")
#define FPU_RESTORE(regs, ctl) \
    __asm__ __volatile__( \
    "lwc1 $f0, 0(%0)\n" \
    "lwc1 $f1, 4(%0)\n" \
    "lwc1 $f2, 8(%0)\n" \
    "lwc1 $f3, 12(%0)\n" \
    "lwc1 $f4, 16(%0)\n" \
    "lwc1 $f5, 20(%0)\n" \
    "lwc1 $f6, 24(%0)\n" \
    "lwc1 $f7, 28(%0)\n" \
    "lwc1 $f8, 32(%0)\n" \
    "lwc1 $f9, 36(%0)\n" \
    "lwc1 $f10, 40(%0)\n" \
    "lwc1 $f11, 44(%0)\n" \
    "lwc1 $f12, 48(%0)\n" \
    "lwc1 $f13, 52(%0)\n" \
    "lwc1 $f14, 56(%0)\n" \
    "lwc1 $f15, 60(%0)\n" \
    "lwc1 $f16, 64(%0)\n" \
    "lwc1 $f17, 68(%0)\n" \
    "lwc1 $f18, 72(%0)\n" \
    "lwc1 $f19, 76(%0)\n" \
    "lwc1 $f20, 80(%0)\n" \
    "lwc1 $f21, 84(%0)\n" \
    "lwc1 $f22, 88(%0)\n" \
    "lwc1 $f23, 92(%0)\n" \
    "lwc1 $f24, 96(%0)\n" \
    "lwc1 $f25, 100(%0)\n" \
    "lwc1 $f26, 104(%0)\n" \
    "lwc1 $f27, 108(%0)\n" \
    "lwc1 $f28, 112(%0)\n" \
    "lwc1 $f29, 116(%0)\n" \
    "lwc1 $f30, 120(%0)\n" \
    "lwc1 $f31, 124(%0)\n" \
    "lq $8, 0(%1)\n" \
    "lq $9, 16(%1)\n" \
    "ctc1 $8, $0\n" \
    "ctc1 $9, $31\n" \
    : : "r"(regs), "r"(ctl) : "memory")
#else
#define EE_SYNC_L()                     ((void)0)
#define EE_SYNC_PL()                    ((void)0)
#define EE_SYNC_ENABLE_INTERRUPTS()     ((void)0)
#define EE_WAIT_DMA_DONE(left, done) \
    do { \
        s32 n_ = 300000000; \
        do \
            n_--; \
        while (n_ > 0 && !(done)); \
        *(s32 *)(left) = n_; \
    } while (0)
#define EE_STORE_WORD(v, p)             (*(p) = (v))
#define FPU_SAVE(regs, ctl)             ((void)(regs), (void)(ctl))
#define FPU_RESTORE(regs, ctl)          ((void)(regs), (void)(ctl))
#endif

#endif /* CURATED_EE_OPS_H */

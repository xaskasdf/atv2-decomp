/* float_ops.h - the float operations which the original has as inline asm:
 * the conversion to an integer (cvt.w.s through $f8: the EE's cuts off, as C does),
 * the minimum and maximum (min.s, max.s), 1 / sqrt (rsqrt.s) and the
 * rounding to a multiple. Any other compiler gets the same in C.
 *
 * A plain C cast computes the same: MWCC compiles (s32)f to cvt.w.s too, but
 * into a register of its choice ($f0). The original has $f8 and $t1 there,
 * fixed in the text of its asm, which no C statement asks for.
 *
 * One operation has several forms where the original's inlines differed:
 *  - a GNU style statement (__asm__ __volatile__) turns the global optimizer
 *    off for its function; MWCC's own style (asm { }) leaves it on and is
 *    scheduled with the code around it;
 *  - the nops are the original's, between an operation and the move or store
 *    of its result;
 *  - the registers of a statement's inputs are taken in the order they are
 *    listed in: the forms named _VF list the value first, the address after.
 */
#ifndef CURATED_FLOAT_OPS_H
#define CURATED_FLOAT_OPS_H

#ifdef __MWERKS__
/* float to int stored through a pointer: the original's inline asm (fixed
   $f8 and $t1; the variable lives on the stack, re-read at each use) */
#define FTOI_STORE(dst, f) \
    __asm__ __volatile__("cvt.w.s $f8, %1\n" "mfc1 $9, $f8\n" "nop\n" "sw $9, 0(%0)\n" \
                         : : "r"(&(dst)), "f"(f) : "memory")
#else
#define FTOI_STORE(dst, f) ((dst) = (s32)(f))
#endif

#ifdef __MWERKS__
/* FTOI_STORE as MWCC native asm: scheduled with the code around it, the
   destination's constant offset folded into the store */
static inline void FtoiStoreS_(s32 *p, float f)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; sw $t1, 0(p) }
}
#define FTOI_STORE_S(dst, f)  FtoiStoreS_((s32 *)&(dst), (f))
#else
#define FTOI_STORE_S(dst, f)  ((dst) = (s32)(f))
#endif

#ifdef __MWERKS__
/* FTOI_STORE_S with the value first: the float is evaluated before the
   destination's address (PSXWater_Init, Sound3D_Compute) */
static inline void FtoiStoreF_(float f, s32 *p)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; sw $t1, 0(p) }
}
#define FTOI_STORE_F(dst, f)  FtoiStoreF_((f), (s32 *)&(dst))
#else
#define FTOI_STORE_F(dst, f)  ((dst) = (s32)(f))
#endif

#ifdef __MWERKS__
/* float to int left in a register as MWCC native asm: cvt.w.s through $f8,
   scheduled with the code around it (the original's cvt.w.s $f8 + mfc1
   without a store: QuadzillaLapTimeHistoryOverlay_Load) */
static inline s32 FtoiN_(float f)
{
    s32 r;

    asm { cvt.w.s $f8, f; mfc1 r, $f8 }
    return r;
}
#define FTOI_N(f) FtoiN_(f)
#else
#define FTOI_N(f) ((s32)(f))
#endif

#ifdef __MWERKS__
/* float to int left in a register: the original's inline asm (cvt.w.s $f8) */
static inline s32 FTOI(float f)
{
    s32 r;

    __asm__ __volatile__("cvt.w.s $f8, %1\n" "mfc1 %0, $f8\n" : "=r"(r) : "f"(f));
    return r;
}
#else
#define FTOI(f) ((s32)(f))
#endif

#ifdef __MWERKS__
/* float min/max: the original's inline asm (min.s/max.s into $f8, stored
   through a local and read back) */
static inline float FMIN(float a, float b)
{
    float r;

    __asm__ __volatile__("min.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
static inline float FMAX(float a, float b)
{
    float r;

    __asm__ __volatile__("max.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
#else
#define FMIN(a, b) ((a) < (b) ? (a) : (b))
#define FMAX(a, b) ((a) > (b) ? (a) : (b))
#endif


#ifdef __MWERKS__
/* FTOI_STORE with the value listed (and evaluated) before the address */
#define FTOI_STORE_VF(dst, f) \
    __asm__ __volatile__("cvt.w.s $f8, %0\n" "mfc1 $9, $f8\n" "nop\n" "sw $9, 0(%1)\n" \
                         : : "f"(f), "r"(&(dst)) : "memory")
/* r = the integer of f, both plain variables: FTOI_N written in place, where
   the inline's own objects would change the order of the function's */
#define FTOI_VAR(r, f)          asm { cvt.w.s $f8, f; mfc1 r, $f8 }
/* min(a, b) stored straight into dst, the values listed first */
#define FMIN_TO(dst, a, b) \
    __asm__ __volatile__("min.s $f8, %0, %1\n" "nop\n" "swc1 $f8, 0(%2)\n" : : "f"(a), "f"(b), "r"(&(dst)) : "memory")
/* *p = max(a, b), without the nop of FMAX */
#define FMAX_STORE(p, a, b) \
    __asm__ __volatile__("max.s $f8, %1, %2\n" "swc1 $f8, 0(%0)\n" : : "r"(p), "f"(a), "f"(b) : "memory")
/* *p = a / sqrt(b); _VF with the values listed first */
#define RSQRTF_STORE(p, a, b) \
    __asm__ __volatile__("rsqrt.s $f8, %1, %2\n" "swc1 $f8, 0(%0)\n" : : "r"(p), "f"(a), "f"(b) : "memory")
#define RSQRTF_STORE_VF(p, a, b) \
    __asm__ __volatile__("rsqrt.s $f8, %0, %1\n" "swc1 $f8, 0(%2)\n" : : "f"(a), "f"(b), "r"(p) : "memory")
/* r = value brought down to a multiple of step, and to the nearest one (the
   quotient kept in $f5) */
#define FLOOR_TO_VAR(r, value, step) \
    asm { div.s $f5, value, step; cvt.w.s $f5, $f5; cvt.s.w $f5, $f5; mul.s r, $f5, step }
#define ROUND_TO_VAR(r, value, step) \
    asm { div.s $f5, value, step; lui $v0, 0x3f00; mtc1 $v0, $f0; add.s $f5, $f0, $f5; cvt.w.s $f5, $f5; cvt.s.w $f5, $f5; mul.s r, $f5, step }
#else
#define FTOI_STORE_VF(dst, f)           ((dst) = (s32)(f))
#define FTOI_VAR(r, f)                  ((r) = (s32)(f))
#define FMIN_TO(dst, a, b)              ((dst) = FMIN(a, b))
#define FMAX_STORE(p, a, b)             (*(p) = FMAX(a, b))
#define RSQRTF_STORE(p, a, b)           (*(p) = (a) / __builtin_sqrtf(b))
#define RSQRTF_STORE_VF(p, a, b)        RSQRTF_STORE(p, a, b)
#define FLOOR_TO_VAR(r, value, step)    ((r) = (float)(s32)((value) / (step)) * (step))
#define ROUND_TO_VAR(r, value, step)    ((r) = (float)(s32)((value) / (step) + 0.5f) * (step))
#endif

#endif /* CURATED_FLOAT_OPS_H */

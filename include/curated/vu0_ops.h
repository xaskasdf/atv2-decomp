/* vu0_ops.h - further VU0 operations, each of which one or two of the
 * game's units use (vu0.h has the common ones). Under MWCC they are the
 * original's inline asm; any other compiler gets the same in C. Macros, not
 * inline functions: under MWCC an inline function that is only declared can
 * already change the code of its unit.
 *
 * Where the asm keeps a value in a VU0 register for a later operation, the
 * later one names it as an argument for the C branch (`a` of VU0_DOT3_NEXT,
 * `m` of VU0_LOADED_DEPTH): the asm does not evaluate it.
 */
#ifndef CURATED_VU0_OPS_H
#define CURATED_VU0_OPS_H

#include "curated/vu0.h"

#ifdef __MWERKS__
/* |in| per component (x, y, z; out's w the vf6 of before); _SELF in place */
#define VU0_ABS3(out, in) \
    __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "vabs.xyz $vf6, $vf4\n" "sqc2 $vf6, 0(%0)\n" \
                         : : "r"(out), "r"(in) : "memory")
#define VU0_ABS3_SELF(v) \
    __asm__ __volatile__("lqc2 $vf4, 0(%0)\n" "vabs.xyz $vf6, $vf4\n" "sqc2 $vf6, 0(%0)\n" \
                         : : "r"(v) : "memory")
/* the smaller, the larger of a and b per component (all four) */
#define VU0_MIN4(out, a, b) \
    __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "lqc2 $vf5, 0(%2)\n" "vmini.xyzw $vf6, $vf4, $vf5\n" \
                         "sqc2 $vf6, 0(%0)\n" \
                         : : "r"(out), "r"(a), "r"(b) : "memory")
#define VU0_MAX4(out, a, b) \
    __asm__ __volatile__("lqc2 $vf4, 0(%1)\n" "lqc2 $vf5, 0(%2)\n" "vmax.xyzw $vf6, $vf4, $vf5\n" \
                         "sqc2 $vf6, 0(%0)\n" \
                         : : "r"(out), "r"(a), "r"(b) : "memory")
/* three points into the space of m and a direction (its w 2, as the original) */
#define VU0_APPLY_TRI(t0, t1, t2, tn, v0, v1, v2, n, m) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%8)\n" \
    "lqc2 $vf5, 16(%8)\n" \
    "lqc2 $vf6, 32(%8)\n" \
    "lqc2 $vf7, 48(%8)\n" \
    "lqc2 $vf8, 0(%3)\n" \
    "lqc2 $vf9, 0(%4)\n" \
    "lqc2 $vf10, 0(%5)\n" \
    "lqc2 $vf11, 0(%7)\n" \
    "vmulw.w $vf12, $vf0, $vf0w\n" \
    "vmulax.xyz $ACC, $vf4, $vf8x\n" \
    "vmadday.xyz $ACC, $vf5, $vf8y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf8z\n" \
    "vadd.xyz $vf12, $vf12, $vf7\n" \
    "sqc2 $vf12, 0(%0)\n" \
    "vmulax.xyz $ACC, $vf4, $vf9x\n" \
    "vmadday.xyz $ACC, $vf5, $vf9y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf9z\n" \
    "vadd.xyz $vf12, $vf12, $vf7\n" \
    "sqc2 $vf12, 0(%1)\n" \
    "vmulax.xyz $ACC, $vf4, $vf10x\n" \
    "vmadday.xyz $ACC, $vf5, $vf10y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf10z\n" \
    "vadd.xyz $vf12, $vf12, $vf7\n" \
    "sqc2 $vf12, 0(%2)\n" \
    "vmulax.xyz $ACC, $vf4, $vf11x\n" \
    "vmadday.xyz $ACC, $vf5, $vf11y\n" \
    "vmaddz.xyz $vf12, $vf6, $vf11z\n" \
    "vadd.wxyz $vf12, $vf12, $vf0\n" \
    "sqc2 $vf12, 0(%6)\n" \
        : : "r"(t0), "r"(t1), "r"(t2), "r"(v0), "r"(v1), "r"(v2), "r"(tn), "r"(n), "r"(m) \
        : "memory")
/* r = v . v (xyz), v already in vf4 */
#define VU0_LENSQ_NEXT(r, v) \
    __asm__ __volatile__( \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(r) : : "$2")
/* r = a . b (xyz), a already in vf4 (the VU0_DOT3_TO before loaded it) */
#define VU0_DOT3_NEXT(r, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf5, 0(%1)\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(r) : "r"(b) : "$2")
/* a . b and a . a with one load of a. (The length's output is declared
   first: an asm's operands are numbered last highest, and the dot takes the
   lower register) */
#define VU0_DOT_LENSQ(dab, daa, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 0(%3)\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %1\n" \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(daa), "=f"(dab) : "r"(a), "r"(b) : "$2", "memory")
/* d = |v.xyz|^2 and v made unit, one load */
#define VU0_LENSQ_NORMALIZE(d, v) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
    "vmul.xyz $vf5, $vf4, $vf4\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vaddx.w $vf6, $vf4, $vf0x\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf6, $vf4, $Q\n" \
    "sqc2 $vf6, 0(%1)\n" \
        : "=f"(d) : "r"(v) : "$2", "memory")
/* VU0_BASIS_C (vu0.h) with its operands listed out first: MWCC takes their registers in that
   order */
#define VU0_BASIS_O(out, x, y, z, pos, mode, keep) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%3)\n" \
    "lqc2 $vf2, 0(%4)\n" \
    "lqc2 $vf3, 0(%5)\n" \
    "lqc2 $vf4, 0(%6)\n" \
    "addi $9, $0, 1\n" \
    "addi $8, $0, 2\n" \
    "bne %1, $9, vu0_basis_o_norm\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf2, $vf3\n" \
    "vopmsub.xyz $vf5, $vf3, $vf2\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "bne %2, $9, vu0_basis_o_keep\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf3, $vf5\n" \
    "vopmsub.xyz $vf2, $vf5, $vf3\n" \
    "vsub.w $vf2, $vf2, $vf2\n" \
    "b vu0_basis_o_norm\n" \
    "nop\n" \
    "vu0_basis_o_keep:\n" \
    "vopmula.xyz $ACC, $vf5, $vf2\n" \
    "vopmsub.xyz $vf3, $vf2, $vf5\n" \
    "vsub.w $vf3, $vf3, $vf3\n" \
    "b vu0_basis_o_norm\n" \
    "nop\n" \
    "vu0_basis_o_norm:\n" \
    "vmul.xyz $vf5, $vf2, $vf2\n" \
    "vaddy.x $vf5, $vf5, $vf5y\n" \
    "vaddz.x $vf5, $vf5, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vsub.wxyz $vf6, $vf0, $vf0\n" \
    "vaddw.wxyz $vf6, $vf6, $vf2w\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf6, $vf2, $Q\n" \
    "vmul.xyz $vf5, $vf3, $vf3\n" \
    "vaddy.x $vf5, $vf5, $vf5y\n" \
    "vaddz.x $vf5, $vf5, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vsub.wxyz $vf7, $vf0, $vf0\n" \
    "vaddw.wxyz $vf7, $vf7, $vf3w\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf7, $vf3, $Q\n" \
    "vopmula.xyz $ACC, $vf6, $vf7\n" \
    "vopmsub.xyz $vf5, $vf7, $vf6\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "vsub.w $vf6, $vf6, $vf6\n" \
    "vsub.w $vf7, $vf7, $vf7\n" \
    "vsub.w $vf4, $vf4, $vf4\n" \
    "vadd.w $vf4, $vf4, $vf0\n" \
    "sqc2 $vf5, 0(%0)\n" \
    "sqc2 $vf6, 16(%0)\n" \
    "sqc2 $vf7, 32(%0)\n" \
    "sqc2 $vf4, 48(%0)\n" \
    : : "r"(out), "r"(mode), "r"(keep), "r"(x), "r"(y), "r"(z), "r"(pos) : "$8", "$9", "memory")
/* p->xyz += v->xyz * *k, the factor read through its address */
#define VU0_ADD_SCALED(k, v, p) \
    __asm__ __volatile__( \
    "lw $8, 0(%0)\n" \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf2, 0(%1)\n" \
    "qmtc2 $8, $vf4\n" \
    "vmulx.xyz $vf5, $vf2, $vf4x\n" \
    "vadd.xyz $vf1, $vf1, $vf5\n" \
    "sqc2 $vf1, 0(%2)\n" \
    : : "r"(k), "r"(v), "r"(p) : "$8", "memory")
/* *out = the depth (z) of the point v through the matrix which VU0_LOADMAT
   left in vf1-vf4 (m, the same matrix) */
#define VU0_LOADED_DEPTH(out, m, v) \
    __asm__ __volatile__( \
    "lqc2 $vf5, 0(%1)\n" \
    "vmulax.wxyz $ACC, $vf1, $vf5x\n" \
    "vmadday.wxyz $ACC, $vf2, $vf5y\n" \
    "vmaddaz.wxyz $ACC, $vf3, $vf5z\n" \
    "vmaddw.wxyz $vf6, $vf4, $vf0w\n" \
    "vaddz.x $vf6, $vf0, $vf6z\n" \
    "qmfc2 $8, $vf6\n" \
    "sw $8, 0(%0)\n" \
    : : "r"(out), "r"(v) : "$8", "memory")
/* *out = the particle's age (part of its life) x *base x (height / width)^3 */
#define VU0_FADE_BY_SHAPE(out, part, base) \
    asm { \
        lw $t0, 60(part); \
        lw $t1, 56(part); \
        lwc1 $f1, 44(part); \
        lwc1 $f2, 52(part); \
        lwc1 $f3, 0(base); \
        qmtc2 $t0, $vf1; \
        qmtc2 $t1, $vf2; \
        vmul.x $vf3, $vf1, $vf1; \
        vmul.x $vf4, $vf2, $vf2; \
        vmul.x $vf3, $vf3, $vf1; \
        vmul.x $vf4, $vf4, $vf2; \
        vdiv $Q, $vf3x, $vf4x; \
        vwaitq; \
        vaddq.x $vf5, $vf0, $Q; \
        qmfc2 $t0, $vf5; \
        mtc1 $t0, $f5; \
        mul.s $f4, $f1, $f2; \
        mul.s $f4, $f4, $f3; \
        mul.s $f4, $f4, $f5; \
        swc1 $f4, 0(out) \
    }
/* out = q / |q| over all four components */
#define VU0_QUAT_NORMALIZE(out, q) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "vmul.wxyz $vf2, $vf1, $vf1\n" \
    "vaddax.w $ACC, $vf2, $vf2x\n" \
    "vmadday.w $ACC, $vf0, $vf2y\n" \
    "vmaddz.w $vf3, $vf0, $vf2z\n" \
    "vrsqrt $Q, $vf0w, $vf3w\n" \
    "vwaitq\n" \
    "vmulq.wxyz $vf4, $vf1, $Q\n" \
    "sqc2 $vf4, 0(%0)\n" \
    : : "r"(out), "r"(q) : "memory")
/* *flags = the sides of the view volume p is out of (vclipw's bits 0 .. 5) */
#define VU0_CLIP_FLAGS_TO(flags, p) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "vclipw.xyz $vf1, $vf1w\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "cfc2.ni $8, $vi18\n" \
    "andi $8, $8, 0x3f\n" \
    "sw $8, 0(%0)\n" \
    : : "r"(flags), "r"(p) : "$8", "memory")
/* *place = origin + *vel x radius; the ring's velocity shaped into a fan: with f = (half - |half - min(i
   + quarter, half)|) / half, x and z by spread x f and y = rise x f, plus
   *dir. (The Vec4 variables are named, not pointed to; i goes through cI) */
#define VU0_RING_FAN(place, vel, dir, origin, i, cI, cQuarter, cRise, cSpread, cHalf, cRadius) \
    asm volatile { \
        swc1 i, cI.x; \
        lqc2 $vf1, 0(vel); \
        lqc2 $vf2, 0(dir); \
        lqc2 $vf3, 0(origin); \
        lqc2 $vf4, cQuarter; \
        lqc2 $vf5, cRise; \
        lqc2 $vf6, cSpread; \
        lqc2 $vf7, cHalf; \
        lqc2 $vf8, cRadius; \
        lqc2 $vf9, cI; \
        vmul.xyz $vf16, $vf1, $vf8; \
        vadd.xyz $vf17, $vf3, $vf16; \
        sqc2 $vf17, 0(place); \
        vadd.x $vf18, $vf9, $vf4; \
        vmini.x $vf19, $vf18, $vf7; \
        vsub.x $vf20, $vf7, $vf19; \
        vabs.x $vf21, $vf20; \
        vsub.x $vf22, $vf7, $vf21; \
        vdiv $Q, $vf22x, $vf7x; \
        vwaitq; \
        vmulq.xz $vf23, $vf6, $Q; \
        vmul.xz $vf1, $vf1, $vf23; \
        vmulq.y $vf1, $vf5, $Q; \
        vadd.xyz $vf1, $vf1, $vf2; \
        sqc2 $vf1, 0(vel) \
    }
/* a particle's velocity (minR + (maxR - minR) r + vel0), its start (epos +
   vel r.w in x and z, epos.y) and lv.w = 1 / (lv.x *= r.y) */
#define VU0_EMIT_IN_RANGE(pos, minR, maxR, vel0, epos, r, vel, lv) \
    __asm__ __volatile__( \
    "lqc2 $vf6, 0(%7)\n" \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 0(%2)\n" \
    "lqc2 $vf3, 0(%5)\n" \
    "vmuly.x $vf6, $vf6, $vf3y\n" \
    "lqc2 $vf4, 0(%3)\n" \
    "lqc2 $vf5, 0(%4)\n" \
    "vadda.xyz $ACC, $vf1, $vf0\n" \
    "vdiv $Q, $vf0w, $vf6x\n" \
    "vsub.xyz $vf10, $vf2, $vf1\n" \
    "vadd.y $vf15, $vf5, $vf0\n" \
    "nop\n" \
    "nop\n" \
    "vmadda.xyz $ACC, $vf10, $vf3\n" \
    "vmaddw.xyz $vf13, $vf4, $vf0w\n" \
    "vadda.xyz $ACC, $vf5, $vf0\n" \
    "vmulq.w $vf6, $vf0, $Q\n" \
    "nop\n" \
    "vmaddw.xz $vf15, $vf13, $vf3w\n" \
    "sqc2 $vf15, 0(%0)\n" \
    "sqc2 $vf13, 0(%6)\n" \
    "sqc2 $vf6, 0(%7)\n" \
    : : "r"(pos), "r"(minR), "r"(maxR), "r"(vel0), "r"(epos), "r"(r), "r"(vel), "r"(lv) : "memory")
/* f = the float m read back from memory, by a load nothing after it moves above */
#define FLOAT_READ_BACK(f, m)   asm volatile { lwc1 f, m }
/* m (its rotation rows) turned about the unit of axis.xyz by cs = (cos, sin, 1 - cos):
   the rotation built in r, then each row of m through it; m[3] kept */
#define VU0_ROTATE_LOCAL(m, axis, cs, r) \
    __asm__ __volatile__( \
    "lqc2 $vf20, 48(%1)\n" \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf30, 0(%3)\n" \
    "vmul.xyz $vf2, $vf1, $vf1\n" \
    "vaddy.x $vf2, $vf2, $vf2y\n" \
    "vaddz.x $vf2, $vf2, $vf2z\n" \
    "vrsqrt $Q, $vf0w, $vf2x\n" \
    "vsub.wxyz $vf3, $vf0, $vf0\n" \
    "vaddw.wxyz $vf3, $vf3, $vf1w\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf3, $vf1, $Q\n" \
    "vmuly.xyz $vf4, $vf3, $vf30y\n" \
    "vmulx.xyz $vf11, $vf3, $vf3x\n" \
    "vmulz.xyz $vf11, $vf11, $vf30z\n" \
    "vaddx.x $vf11, $vf11, $vf30x\n" \
    "vaddz.y $vf11, $vf11, $vf4z\n" \
    "vsuby.z $vf11, $vf11, $vf4y\n" \
    "vsub.w $vf11, $vf11, $vf11\n" \
    "vmuly.xyz $vf12, $vf3, $vf3y\n" \
    "vmulz.xyz $vf12, $vf12, $vf30z\n" \
    "vsubz.x $vf12, $vf12, $vf4z\n" \
    "vaddx.y $vf12, $vf12, $vf30x\n" \
    "vaddx.z $vf12, $vf12, $vf4x\n" \
    "vsub.w $vf12, $vf12, $vf12\n" \
    "vmulz.xyz $vf13, $vf3, $vf3z\n" \
    "vmulz.xyz $vf13, $vf13, $vf30z\n" \
    "vaddy.x $vf13, $vf13, $vf4y\n" \
    "vsubx.y $vf13, $vf13, $vf4x\n" \
    "vaddx.z $vf13, $vf13, $vf30x\n" \
    "vsub.w $vf13, $vf13, $vf13\n" \
    "sqc2 $vf11, 0(%0)\n" \
    "sqc2 $vf12, 16(%0)\n" \
    "sqc2 $vf13, 32(%0)\n" \
    "sqc2 $vf0, 48(%0)\n" \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 16(%1)\n" \
    "lqc2 $vf6, 32(%1)\n" \
    "lqc2 $vf7, 48(%1)\n" \
    "addi $8, %1, 0\n" \
    "addi $9, %0, 0\n" \
    "addi $10, $0, 4\n" \
    "brotl_loop:\n" \
    "lqc2 $vf8, 0($9)\n" \
    "vmulax.wxyz $ACC, $vf4, $vf8x\n" \
    "vmadday.wxyz $ACC, $vf5, $vf8y\n" \
    "vmaddaz.wxyz $ACC, $vf6, $vf8z\n" \
    "vmaddw.wxyz $vf9, $vf7, $vf8w\n" \
    "sqc2 $vf9, 0($8)\n" \
    "addi $10, $10, -1\n" \
    "addi $9, $9, 16\n" \
    "addi $8, $8, 16\n" \
    "bne $0, $10, brotl_loop\n" \
    "sqc2 $vf20, 48(%1)\n" \
        : : "r"(r), "r"(m), "r"(axis), "r"(cs) : "$8", "$9", "$10", "memory")
/* the box *lo .. *hi grown (or, when *any is 0, set) to hold the box about
   c whose three half axes are ex, ey and ez; *any = 1 */
#define VU0_GROW_BOX(any, lo, hi, c, ex, ey, ez) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%0)\n" "lqc2 $vf2, 0(%1)\n" "lqc2 $vf3, 0(%2)\n" \
    "vabs.xyz $vf4, $vf1\n" "vabs.xyz $vf5, $vf2\n" "vabs.xyz $vf6, $vf3\n" \
    "lqc2 $vf8, 0(%3)\n" "lw $8, 0(%4)\n" \
    "vadda.xyz $ACC, $vf4, $vf5\n" "vmaddw.xyz $vf7, $vf6, $vf0w\n" \
    "lqc2 $vf11, 0(%5)\n" "lqc2 $vf12, 0(%6)\n" \
    "vsub.xyz $vf9, $vf8, $vf7\n" "vadd.xyz $vf10, $vf8, $vf7\n" "beqz $8, vu0_grow_box_set\n" "nop\n" \
    "vmini.wxyz $vf9, $vf9, $vf11\n" "vmax.wxyz $vf10, $vf10, $vf12\n" \
    "vu0_grow_box_set:\n" "addi $9, $0, 1\n" "sqc2 $vf9, 0(%5)\n" "sqc2 $vf10, 0(%6)\n" "sw $9, 0(%4)\n" \
    : : "r"(ex), "r"(ey), "r"(ez), "r"(c), "r"(any), "r"(lo), "r"(hi) : "memory", "$8", "$9")
/* *out = a turned toward b by *t along the shorter arc (a when a . b is
   +-1): the angle by FastAcos, the three sines at once by Horner over
   *coefs, out = (a sin((1 - t) th) + b' sin(t th)) / sin th. One statement,
   since it calls FastAcos with half of its values kept in VU0. */
#define VU0_QUAT_SLERP(out, a, b, t, one, coefs) \
    asm { \
        .set noreorder; \
        lqc2 $vf7, 0(a); \
        lqc2 $vf8, 0(b); \
        vmaxw.wxyz $vf10, $vf0, $vf0w; \
        vmul.wxyz $vf9, $vf7, $vf8; \
        lw $t1, 0(t); \
        lwc1 $f1, 0(one); \
        vadday.x $ACC, $vf9, $vf9y; \
        vmaddaz.x $ACC, $vf10, $vf9z; \
        vmaddw.x $vf1, $vf10, $vf9w; \
        qmtc2 $t1, $vf2; \
        lui $t1, 0x8000; \
        lui $t2, 0x3f80; \
        qmfc2 $t0, $vf1; \
        vaddx.xyz $vf2, $vf0, $vf2x; \
        mtc1 $t0, $f0; \
        nop; \
        abs.s $f12, $f0; \
        vabs.x $vf1, $vf1; \
        c.lt.s $f12, $f1; \
        nop; \
        bc1f vu0_slerp_done; \
        and $t1, $t1, $t0; \
        or $t1, $t1, $t2; \
        jal FastAcos; \
        qmtc2 $t1, $vf3; \
        nop; \
        mfc1 $t0, $f0; \
        nop; \
        qmtc2 $t0, $vf21; \
        lqc2 $vf4, 0(coefs); \
        vmulx.y $vf21, $vf2, $vf21x; \
        vaddax.z $ACC, $vf0, $vf21x; \
        vmsubx.z $vf21, $vf2, $vf21x; \
        vmul.xyz $vf22, $vf21, $vf21; \
        vadday.xyz $ACC, $vf0, $vf4y; \
        vmsubx.xyz $vf23, $vf22, $vf4x; \
        vmulx.y $vf21, $vf21, $vf3x; \
        vsubaz.xyz $ACC, $vf0, $vf4z; \
        vmadd.xyz $vf23, $vf22, $vf23; \
        vaddaw.xyz $ACC, $vf0, $vf4w; \
        vmadd.xyz $vf23, $vf22, $vf23; \
        vmul.xyz $vf23, $vf21, $vf23; \
        vdiv $Q, $vf0w, $vf23x; \
        vmulaz.wxyz $ACC, $vf7, $vf23z; \
        vmaddy.wxyz $vf7, $vf8, $vf23y; \
        vwaitq; \
        vmulq.wxyz $vf7, $vf7, $Q; \
        vu0_slerp_done: \
        sqc2 $vf7, 0(out) \
    }
#else
static inline void VU0_Abs3(void *out, const void *in)
{
    VU0V(out)->x = __builtin_fabsf(VU0CV(in)->x);
    VU0V(out)->y = __builtin_fabsf(VU0CV(in)->y);
    VU0V(out)->z = __builtin_fabsf(VU0CV(in)->z);
}
#define VU0_ABS3(out, in)       VU0_Abs3((out), (in))
#define VU0_ABS3_SELF(v)        VU0_Abs3((v), (v))
static inline void VU0_MinMax4(void *out, const void *a, const void *b, int max)
{
    const float *p = (const float *)a, *q = (const float *)b;
    float o[4];
    int i;

    for (i = 0; i < 4; i++)
        o[i] = (p[i] < q[i]) != max ? p[i] : q[i];
    __builtin_memcpy(out, o, 16);
}
#define VU0_MIN4(out, a, b)     VU0_MinMax4((out), (a), (b), 0)
#define VU0_MAX4(out, a, b)     VU0_MinMax4((out), (a), (b), 1)
#define VU0_APPLY_TRI(t0, t1, t2, tn, v0, v1, v2, n, m) \
    do { \
        VU0_Transform((t0), (v0), (m)); \
        VU0_Transform((t1), (v1), (m)); \
        VU0_Transform((t2), (v2), (m)); \
        VU0_Rotate((tn), (n), (m)); \
        VU0V(tn)->w = 2.0f; \
    } while (0)
#define VU0_LENSQ_NEXT(r, v)            ((r) = VU0_DOT3((v), (v)))
#define VU0_DOT3_NEXT(r, a, b)          ((r) = VU0_DOT3((a), (b)))
#define VU0_DOT_LENSQ(dab, daa, a, b)   do { (dab) = VU0_DOT3((a), (b)); (daa) = VU0_DOT3((a), (a)); } while (0)
#define VU0_LENSQ_NORMALIZE(d, v)       do { (d) = VU0_DOT3((v), (v)); VU0_Normalize((v), (v)); } while (0)
#define VU0_BASIS_O(out, x, y, z, pos, mode, keep) VU0_BASIS(out, x, y, z, pos, mode, keep)
#define VU0_ADD_SCALED(k, v, p) \
    do { \
        (p)->x += (v)->x * *(k); \
        (p)->y += (v)->y * *(k); \
        (p)->z += (v)->z * *(k); \
    } while (0)
#define VU0_LOADED_DEPTH(out, m, v) \
    (*(out) = VU0CV(m)[0].z * (v)->x + VU0CV(m)[1].z * (v)->y + VU0CV(m)[2].z * (v)->z + VU0CV(m)[3].z)
#define VU0_FADE_BY_SHAPE(out, part, base) \
    (*(out) = (part)->age * (part)->invLife * *(base) * \
              (((part)->height * (part)->height * (part)->height) / ((part)->width * (part)->width * (part)->width)))
static inline void VU0_QuatNormalize(void *out, const void *q)
{
    const float *p = (const float *)q;
    float k = 1.0f / __builtin_sqrtf(p[0] * p[0] + p[1] * p[1] + p[2] * p[2] + p[3] * p[3]);
    int i;

    for (i = 0; i < 4; i++)
        ((float *)out)[i] = p[i] * k;
}
#define VU0_QUAT_NORMALIZE(out, q)      VU0_QuatNormalize((out), (q))
#define VU0_CLIP_FLAGS_TO(flags, p)     (*(flags) = VU0_ClipFlags(p))
#define VU0_RING_FAN(place, vel, dir, origin, i, cI, cQuarter, cRise, cSpread, cHalf, cRadius) \
    do { \
        float h_ = (cHalf).x, n_ = (i) + (cQuarter).x, f_; \
        n_ = n_ < h_ ? n_ : h_; \
        f_ = (h_ - __builtin_fabsf(h_ - n_)) / h_; \
        (cI).x = (i); \
        VU0V(place)->x = (origin)->x + (vel)->x * (cRadius).x; \
        VU0V(place)->y = (origin)->y + (vel)->y * (cRadius).y; \
        VU0V(place)->z = (origin)->z + (vel)->z * (cRadius).z; \
        (vel)->x = (vel)->x * ((cSpread).x * f_) + (dir)->x; \
        (vel)->y = (cRise).y * f_ + (dir)->y; \
        (vel)->z = (vel)->z * ((cSpread).z * f_) + (dir)->z; \
    } while (0)
#define VU0_EMIT_IN_RANGE(pos, minR, maxR, vel0, epos, r, vel, lv) \
    do { \
        (vel)->x = (minR)->x + ((maxR)->x - (minR)->x) * (r)->x + (vel0)->x; \
        (vel)->y = (minR)->y + ((maxR)->y - (minR)->y) * (r)->y + (vel0)->y; \
        (vel)->z = (minR)->z + ((maxR)->z - (minR)->z) * (r)->z + (vel0)->z; \
        (pos)->x = (epos)->x + (vel)->x * (r)->w; \
        (pos)->y = (epos)->y; \
        (pos)->z = (epos)->z + (vel)->z * (r)->w; \
        (lv)->x *= (r)->y; \
        (lv)->w = ((lv)->x != 0.0f) ? 1.0f / (lv)->x : 3.4028235e38f; \
    } while (0)
#define FLOAT_READ_BACK(f, m)           ((f) = (m))
static inline void VU0_RotateLocal(void *m, const void *axis, const void *cs, void *r)
{
    VU0V_ *o = VU0V(r), *rows = VU0V(m), pos = rows[3], a;
    float c = VU0CV(cs)->x, s = VU0CV(cs)->y, t = VU0CV(cs)->z;
    int i;

    VU0_Normalize(&a, axis);
    o[0].x = a.x * a.x * t + c; o[0].y = a.y * a.x * t + a.z * s; o[0].z = a.z * a.x * t - a.y * s; o[0].w = 0.0f;
    o[1].x = a.x * a.y * t - a.z * s; o[1].y = a.y * a.y * t + c; o[1].z = a.z * a.y * t + a.x * s; o[1].w = 0.0f;
    o[2].x = a.x * a.z * t + a.y * s; o[2].y = a.y * a.z * t - a.x * s; o[2].z = a.z * a.z * t + c; o[2].w = 0.0f;
    o[3].x = o[3].y = o[3].z = 0.0f; o[3].w = 1.0f;
    VU0V_ n[3];
    for (i = 0; i < 3; i++)
        VU0_Transform4(&n[i], &o[i], rows);
    for (i = 0; i < 3; i++)
        rows[i] = n[i];
    rows[3] = pos;
}
#define VU0_ROTATE_LOCAL(m, axis, cs, r) VU0_RotateLocal((m), (axis), (cs), (r))
static inline void VU0_GrowBox(s32 *any, void *lo, void *hi, const void *c, const void *ex, const void *ey,
                               const void *ez)
{
    const float *p = (const float *)c, *x = (const float *)ex, *y = (const float *)ey, *z = (const float *)ez;
    float *l = (float *)lo, *h = (float *)hi, r;
    int i;

    for (i = 0; i < 3; i++) {
        r = __builtin_fabsf(x[i]) + __builtin_fabsf(y[i]) + __builtin_fabsf(z[i]);
        if (*any == 0 || p[i] - r < l[i])
            l[i] = p[i] - r;
        if (*any == 0 || p[i] + r > h[i])
            h[i] = p[i] + r;
    }
    *any = 1;                                   /* (w: whatever VU0's vf9 and vf10 held; left as it is here) */
}
#define VU0_GROW_BOX(any, lo, hi, c, ex, ey, ez) VU0_GrowBox((any), (lo), (hi), (c), (ex), (ey), (ez))
extern "C++" float FastAcos(float x);
/* sin x ~ x (1 - x^2 / 6 + x^4 / 120 - x^6 / 5040), the coefficients k.w .. k.x */
static inline float VU0_SinPoly(float x, const void *k)
{
    float x2 = x * x;

    return x * (VU0CV(k)->w + x2 * (-VU0CV(k)->z + x2 * (VU0CV(k)->y - x2 * VU0CV(k)->x)));
}
static inline void VU0_QuatSlerp(void *out, const void *a, const void *b, float t, float one, const void *coefs)
{
    const float *p = (const float *)a, *q = (const float *)b;
    float r[4], d, theta, sa, sb, k;
    int i;

    d = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3];
    __builtin_memcpy(r, p, 16);
    if (__builtin_fabsf(d) < one) {
        theta = FastAcos(__builtin_fabsf(d));
        sb = VU0_SinPoly(t * theta, coefs) * (d < 0.0f ? -1.0f : 1.0f);
        sa = VU0_SinPoly(theta - t * theta, coefs);
        k = 1.0f / VU0_SinPoly(theta, coefs);
        for (i = 0; i < 4; i++)
            r[i] = (p[i] * sa + q[i] * sb) * k;
    }
    __builtin_memcpy(out, r, 16);
}
#define VU0_QUAT_SLERP(out, a, b, t, one, coefs) VU0_QuatSlerp((out), (a), (b), *(t), *(one), (coefs))
#endif

/* A box's corners walked through a matrix and clipped (Vu0Clip.cpp). The
   walk's state is in VU0: the matrix in vf4-vf7, the corner in vf8, the
   box's size in vf9, the corner projected in vf10 (in C, the variable that
   VU0_BOX_WALK declares). A test reads the flags of a corner some
   instructions after its vclipw: meanwhile the next corner is projected, so
   each step clips the corner projected last, moves to the next one (an
   ADD or SUB of the size on one axis) and projects it. */
#ifdef __MWERKS__
#define VU0_BOX_WALK(w)
#define VU0_BOX_ADD_X   "vadd.x $vf8, $vf8, $vf9\n"
#define VU0_BOX_ADD_Y   "vadd.y $vf8, $vf8, $vf9\n"
#define VU0_BOX_ADD_Z   "vadd.z $vf8, $vf8, $vf9\n"
#define VU0_BOX_SUB_X   "vsub.x $vf8, $vf8, $vf9\n"
#define VU0_BOX_SUB_Z   "vsub.z $vf8, $vf8, $vf9\n"
/* the corner by the matrix: all four components, or as a point (w 1) */
#define VU0_BOX_PROJECT4 \
    "vmulax.wxyz $ACC, $vf4, $vf8x\n" \
    "vmadday.wxyz $ACC, $vf5, $vf8y\n" \
    "vmaddaz.wxyz $ACC, $vf6, $vf8z\n" \
    "vmaddw.wxyz $vf10, $vf7, $vf8w\n"
#define VU0_BOX_PROJECT_POINT \
    "vaddax.wxyz $ACC, $vf7, $vf0x\n" \
    "vmaddax.wxyz $ACC, $vf4, $vf8x\n" \
    "vmadday.wxyz $ACC, $vf5, $vf8y\n" \
    "vmaddz.wxyz $vf10, $vf6, $vf8z\n"
/* the matrix, the center and the half size loaded */
#define VU0_BOX_LOAD(w, m, center, half) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%0)\n" \
    "lqc2 $vf5, 16(%0)\n" \
    "lqc2 $vf6, 32(%0)\n" \
    "lqc2 $vf7, 48(%0)\n" \
    "lqc2 $vf8, 0(%1)\n" \
    "lqc2 $vf9, 0(%2)\n" \
    : : "r"(m), "r"(center), "r"(half))
/* all = the six planes' bits; all = 1 */
#define VU0_BOX_ALL_PLANES(all) __asm__ __volatile__("addi %0, $0, 63\n" : "=r"(all))
#define VU0_BOX_TRUE(all)       __asm__ __volatile__("addi %0, $0, 1\n" : "=r"(all))
/* the first corner (center - half), projected */
#define VU0_BOX_FIRST_CORNER(w) \
    __asm__ __volatile__( \
    "vsub.xyz $vf8, $vf8, $vf9\n" \
    "vadd.xyz $vf9, $vf9, $vf9\n" \
    VU0_BOX_PROJECT4 \
    )
/* the projected corner's flags ANDed into all; the next corner projected */
#define VU0_BOX_CLIP_NEXT(w, all, step) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    step \
    VU0_BOX_PROJECT4 \
    "cfc2.ni $8, $vi18\n" \
    "and %0, %0, $8\n" \
    : "=r"(all) : "0"(all) : "$8")
/* the same for the last corner (five vnops until its flags are there) */
#define VU0_BOX_CLIP_LAST(w, all) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "cfc2.ni $8, $vi18\n" \
    "and %0, %0, $8\n" \
    : "=r"(all) : "0"(all) : "$8")
/* The walk over the corners as points, which also ORs the flags (into $t1;
   the first corner's wait in $t3 for the second's). */
/* everything loaded, the first corner projected and the step to the second */
#define VU0_BOX_LOAD_POINTS(w, m, center, half, step) \
    __asm__ __volatile__( \
    "lqc2 $vf8, 0(%1)\n" \
    "lqc2 $vf9, 0(%2)\n" \
    "lqc2 $vf7, 48(%0)\n" \
    "vsub.xyz $vf8, $vf8, $vf9\n" \
    "vadd.xyz $vf9, $vf9, $vf9\n" \
    "lqc2 $vf4, 0(%0)\n" \
    "lqc2 $vf5, 16(%0)\n" \
    "lqc2 $vf6, 32(%0)\n" \
    VU0_BOX_PROJECT_POINT \
    "vnop\n" \
    step \
    "vnop\n" \
    : : "r"(m), "r"(center), "r"(half))
/* the first corner's flags; the second projected */
#define VU0_BOX_CLIP_1ST(w, step) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    VU0_BOX_PROJECT_POINT \
    "cfc2.ni $11, $vi18\n" \
    step \
    "vnop\n" \
    : : : "$11")
/* the second's: all = the two ANDed, any = the two ORed; the third projected */
#define VU0_BOX_CLIP_2ND(w, all, step) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    VU0_BOX_PROJECT_POINT \
    "cfc2.ni $10, $vi18\n" \
    step \
    "and %0, $11, $10\n" \
    "or $9, $11, $10\n" \
    : "=r"(all) : : "$9", "$10")
/* the next one's into both; the one after it projected */
#define VU0_BOX_CLIP_NTH(w, all, step) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    VU0_BOX_PROJECT_POINT \
    "cfc2.ni $10, $vi18\n" \
    step \
    "and %0, %0, $10\n" \
    "or $9, $9, $10\n" \
    : "=r"(all) : "0"(all) : "$9", "$10")
/* the seventh's, with no corner left to step to; the last projected */
#define VU0_BOX_CLIP_7TH(w, all) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    VU0_BOX_PROJECT_POINT \
    "cfc2.ni $10, $vi18\n" \
    "and %0, %0, $10\n" \
    "or $9, $9, $10\n" \
    : "=r"(all) : "0"(all) : "$9", "$10")
/* the last one's; the bits of older vclipws dropped, all made 0 or 1 */
#define VU0_BOX_CLIP_8TH(w, all) \
    __asm__ __volatile__( \
    "vclipw.xyz $vf10, $vf10w\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "cfc2.ni $10, $vi18\n" \
    "addi $11, $0, 1\n" \
    "and %0, %0, $10\n" \
    "or $9, $9, $10\n" \
    "andi %0, %0, 0x3f\n" \
    "andi $9, $9, 0x3f\n" \
    "movn %0, $11, %0\n" \
    : "=r"(all) : "0"(all) : "$9", "$10", "$11")
#define VU0_BOX_STORE_ANY(w, any)       __asm__ __volatile__("sw $9, 0(%0)\n" : : "r"(any) : "memory")
#else
typedef struct { VU0V_ m[4], corner, size, projected; s32 first, any; } VU0BoxWalk;
static inline void Vu0Box_Load(VU0BoxWalk *w, const void *m, const void *center, const void *half, int point)
{
    s32 i;

    for (i = 0; i < 4; i++)
        w->m[i] = VU0CV(m)[i];
    w->corner = *VU0CV(center);
    w->size = *VU0CV(half);
    w->corner.x -= w->size.x; w->corner.y -= w->size.y; w->corner.z -= w->size.z;
    w->size.x += w->size.x; w->size.y += w->size.y; w->size.z += w->size.z;
    if (point)
        w->corner.w = 1.0f;
    VU0_Transform4(&w->projected, &w->corner, w->m);
}
/* the projected corner's flags; the corner that `corner` has reached projected */
static inline s32 Vu0Box_Clip(VU0BoxWalk *w)
{
    s32 f = (s32)VU0_ClipFlags(&w->projected);

    VU0_Transform4(&w->projected, &w->corner, w->m);
    return f;
}
#define VU0_BOX_WALK(w)                 VU0BoxWalk w;
#define VU0_BOX_ADD_X                   corner.x += w.size.x
#define VU0_BOX_ADD_Y                   corner.y += w.size.y
#define VU0_BOX_ADD_Z                   corner.z += w.size.z
#define VU0_BOX_SUB_X                   corner.x -= w.size.x
#define VU0_BOX_SUB_Z                   corner.z -= w.size.z
#define VU0_BOX_LOAD(w, m, center, half) Vu0Box_Load(&(w), (m), (center), (half), 0)
#define VU0_BOX_ALL_PLANES(all)         ((all) = 0x3f)
#define VU0_BOX_TRUE(all)               ((all) = 1)
#define VU0_BOX_FIRST_CORNER(w)         ((void)0)
#define VU0_BOX_CLIP_NEXT(w, all, step) ((w).step, (all) &= Vu0Box_Clip(&(w)))
#define VU0_BOX_CLIP_LAST(w, all)       ((all) &= Vu0Box_Clip(&(w)))
#define VU0_BOX_LOAD_POINTS(w, m, center, half, step) (Vu0Box_Load(&(w), (m), (center), (half), 1), (w).step)
#define VU0_BOX_CLIP_1ST(w, step)       ((w).first = Vu0Box_Clip(&(w)), (w).step)
#define VU0_BOX_CLIP_2ND(w, all, step) \
    ((all) = Vu0Box_Clip(&(w)), (w).any = (w).first | (all), (all) &= (w).first, (w).step)
static inline s32 Vu0Box_ClipBoth(VU0BoxWalk *w, s32 all)
{
    s32 f = Vu0Box_Clip(w);

    w->any |= f;
    return all & f;
}
#define VU0_BOX_CLIP_NTH(w, all, step)  ((all) = Vu0Box_ClipBoth(&(w), (all)), (w).step)
#define VU0_BOX_CLIP_7TH(w, all)        ((all) = Vu0Box_ClipBoth(&(w), (all)))
#define VU0_BOX_CLIP_8TH(w, all)        ((all) = Vu0Box_ClipBoth(&(w), (all)) != 0)
#define VU0_BOX_STORE_ANY(w, p)         (*(p) = (w).any)
#endif

#endif /* CURATED_VU0_OPS_H */

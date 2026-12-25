/* vu0.h - the original's VU0 macro-mode operations.
 *
 * The game does its vector math on VU0 through inline asm (lqc2/sqc2,
 * vmul/vmadd, vrsqrt, vopmula...): 596 functions hold such blocks, and the
 * binary repeats a few of them (the default vector, the dot product,
 * normalize, the matrix transforms, the cross product, the matrix copy and
 * identity). Under MWCC these are that asm, which MWCC emits as the
 * original; any other compiler (ee-g++, the port) gets the same operation
 * in C. Vectors loaded or stored with lqc2/sqc2 must be 16-byte aligned.
 *
 * Each operation is a macro holding the asm (VU0_NORMALIZE, VU0_DOT3_TO...),
 * for a TU's own inline helpers, and an inline function over it
 * (VU0_Normalize...) for function bodies: MWCC does not expand an inline
 * function's call to another inline function with a long asm, so a helper
 * calling VU0_Normalize would call it out of line.
 */
#ifndef CURATED_VU0_H
#define CURATED_VU0_H

/* *p = (0, 0, 0, 1): VU0's vf0 stored (sqc2 vf0). The original's vector
   default constructor: an inline function (inlined, its asm pads a short
   loop around it as the original's does; asm written straight in the loop
   does not). VU0_STORE_DEFAULT is the statement alone, for a pointer that
   keeps its register */
#ifdef __MWERKS__
#define VU0_STORE_DEFAULT(p)    __asm__ __volatile__("sqc2 $vf0, 0(%0)" : : "r"(p) : "memory")
/* the same into the variable v itself, a memory operand */
#define VU0_STORE_DEFAULT_M(v)  __asm__ __volatile__("sqc2 $vf0, %0\n" : "=m"(v))
static inline void VU0_SetDefault(void *p)
{
    VU0_STORE_DEFAULT(p);
}
#define VU0_SET_DEFAULT(p)      VU0_SetDefault(p)
#else
#define VU0_SET_DEFAULT(p)      do { (p)->x = 0.0f; (p)->y = 0.0f; (p)->z = 0.0f; (p)->w = 1.0f; } while (0)
#define VU0_STORE_DEFAULT(p)    VU0_SET_DEFAULT(p)
#define VU0_STORE_DEFAULT_M(v)  VU0_SET_DEFAULT(&(v))
#endif

/* *dst = *src, a vector assigned as the original's 16-byte class: through
   the 128-bit integer (Sony's u_long128, mode(TI)), lq/sq. In C++ MWCC
   copies a struct member by member, whatever its alignment */
#ifdef __MWERKS__
/* a 4x4 matrix copied through vf1-vf4 (all four loaded, then stored) */
#define VU0_MATCOPY(dst, src) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 16(%1)\n" \
    "lqc2 $vf3, 32(%1)\n" \
    "lqc2 $vf4, 48(%1)\n" \
    "sqc2 $vf1, 0(%0)\n" \
    "sqc2 $vf2, 16(%0)\n" \
    "sqc2 $vf3, 32(%0)\n" \
    "sqc2 $vf4, 48(%0)\n" \
    : : "r"(dst), "r"(src) : "memory")
/* the same copy with the source operand first: the registers are taken in the operands' order, and the sites that
   use this form have the source in the lower one (VU0_MATCOPY there swaps the two) */
#define VU0_MATCOPY_S(dst, src) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%0)\n" \
    "lqc2 $vf2, 16(%0)\n" \
    "lqc2 $vf3, 32(%0)\n" \
    "lqc2 $vf4, 48(%0)\n" \
    "sqc2 $vf1, 0(%1)\n" \
    "sqc2 $vf2, 16(%1)\n" \
    "sqc2 $vf3, 32(%1)\n" \
    "sqc2 $vf4, 48(%1)\n" \
    : : "r"(src), "r"(dst) : "memory")
#else
#define VU0_MATCOPY(dst, src) \
    ((dst)[0] = (src)[0], (dst)[1] = (src)[1], (dst)[2] = (src)[2], (dst)[3] = (src)[3])
#endif

/* a 128-bit quadword (lq/sq); ee-gcc has TImode too */
typedef unsigned int VU0Qword __attribute__((mode(TI)));
#ifdef __MWERKS__
#define VU0_COPY(dst, src)      (*(VU0Qword *)(dst) = *(const VU0Qword *)(src))
#else
#define VU0_COPY(dst, src)      (*(dst) = *(src))
#endif

/* first .. last (exclusive) default-constructed, as C++ constructs a vector
   array: a pointer from the first to the end, tested after each */
#define VU0_SET_DEFAULT_ARRAY(first, last) \
    { \
        __typeof__(&(first)[0]) vu0_p = (first); \
        do { \
            VU0_SET_DEFAULT(vu0_p); \
            vu0_p++; \
        } while (vu0_p < (last)); \
    }       /* a block, not do { } while (0): MWCC pads the loops of a
               function that holds another one (the short-loop erratum) */

/* a->xyz . b->xyz: vmul, then x + y (ACC) + z through vf6.x = 1, the sum
   moved out of vf5.x (qmfc2) */
#ifdef __MWERKS__
#define VU0_DOT3(a, b)          VU0_Dot3((a), (b))
#define VU0_DOT3_TO(r, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 0(%2)\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(r) : "r"(a), "r"(b) : "$2")
static inline float VU0_Dot3(const void *a, const void *b)
{
    float r;

    VU0_DOT3_TO(r, a, b);
    return r;
}
/* r = a . b over x, y, z and w (through $8) */
#define VU0_DOT4_TO(r, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 0(%2)\n" \
    "vmul.xyzw $vf3, $vf1, $vf2\n" \
    "vmaxw.xyzw $vf4, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf3, $vf3y\n" \
    "vmaddaz.x $ACC, $vf4, $vf3z\n" \
    "vmaddw.x $vf5, $vf4, $vf3w\n" \
    "qmfc2 $8, $vf5\n" \
    "mtc1 $8, %0\n" \
        : "=f"(r) : "r"(a), "r"(b) : "$8")
static inline float VU0_Dot4(const void *a, const void *b)
{
    float r;

    VU0_DOT4_TO(r, a, b);
    return r;
}
#else
#define VU0_DOT3(a, b)          (((a)->x * (b)->x + (a)->y * (b)->y) + (a)->z * (b)->z)
#define VU0_LENSQ_TO(r, v) ((r) = ((v)->x * (v)->x + (v)->y * (v)->y) + (v)->z * (v)->z)
static inline float VU0_MaxDist(const void *a, const void *b)
{
    const float *p = (const float *)a, *q = (const float *)b;
    float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2];

    x = x < 0.0f ? -x : x;
    y = y < 0.0f ? -y : y;
    z = z < 0.0f ? -z : z;
    x = x < y ? y : x;
    return x < z ? z : x;
}
static inline float VU0_Dot4(const void *a, const void *b)
{
    const float *p = (const float *)a, *q = (const float *)b;

    return ((p[0] * q[0] + p[1] * q[1]) + p[2] * q[2]) + p[3] * q[3];
}
#endif

#ifdef __MWERKS__
/* out = in / |in.xyz|, w kept: vrsqrt of the dot, vmulq */
#define VU0_NORMALIZE(out, in) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "vmul.xyz $vf5, $vf4, $vf4\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vaddx.w $vf6, $vf4, $vf0x\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf6, $vf4, $Q\n" \
    "sqc2 $vf6, 0(%0)\n" \
        : : "r"(out), "r"(in) : "memory")
static inline void VU0_Normalize(void *out, const void *in)
{
    VU0_NORMALIZE(out, in);
}

/* out = m[0..2] * v.xyz, w 1 (a direction through a matrix) */
#define VU0_ROTATE(out, v, m) \
    __asm__ __volatile__( \
    "lqc2 $vf8, 0(%1)\n" \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 16(%2)\n" \
    "lqc2 $vf6, 32(%2)\n" \
    "vmove.w $vf9, $vf0\n" \
    "vmulax.xyz $ACC, $vf4, $vf8x\n" \
    "vmadday.xyz $ACC, $vf5, $vf8y\n" \
    "vmaddz.xyz $vf9, $vf6, $vf8z\n" \
    "sqc2 $vf9, 0(%0)\n" \
        : : "r"(out), "r"(v), "r"(m) : "memory")
static inline void VU0_Rotate(void *out, const void *v, const void *m)
{
    VU0_ROTATE(out, v, m);
}

/* out = m * v over all four components (the matrix loaded first) */
#define VU0_TRANSFORM4(out, v, m) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 16(%2)\n" \
    "lqc2 $vf6, 32(%2)\n" \
    "lqc2 $vf7, 48(%2)\n" \
    "lqc2 $vf8, 0(%1)\n" \
    "vmulax.xyzw $ACC, $vf4, $vf8x\n" \
    "vmadday.xyzw $ACC, $vf5, $vf8y\n" \
    "vmaddaz.xyzw $ACC, $vf6, $vf8z\n" \
    "vmaddw.xyzw $vf9, $vf7, $vf8w\n" \
    "nop\n" \
    "sqc2 $vf9, 0(%0)\n" \
        : : "r"(out), "r"(v), "r"(m) : "memory")
static inline void VU0_Transform4(void *out, const void *v, const void *m)
{
    VU0_TRANSFORM4(out, v, m);
}
/* the same without the nop before the store: the original has both forms */
#define VU0_TRANSFORM4N(out, v, m) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 16(%2)\n" \
    "lqc2 $vf6, 32(%2)\n" \
    "lqc2 $vf7, 48(%2)\n" \
    "lqc2 $vf8, 0(%1)\n" \
    "vmulax.xyzw $ACC, $vf4, $vf8x\n" \
    "vmadday.xyzw $ACC, $vf5, $vf8y\n" \
    "vmaddaz.xyzw $ACC, $vf6, $vf8z\n" \
    "vmaddw.xyzw $vf9, $vf7, $vf8w\n" \
    "sqc2 $vf9, 0(%0)\n" \
        : : "r"(out), "r"(v), "r"(m) : "memory")
static inline void VU0_Transform4N(void *out, const void *v, const void *m)
{
    VU0_TRANSFORM4N(out, v, m);
}

/* out = m[0..2] * v.xyz + m[3], w 1 (a point through a matrix) */
#define VU0_TRANSFORM(out, v, m) \
    __asm__ __volatile__( \
    "lqc2 $vf8, 0(%1)\n" \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 16(%2)\n" \
    "lqc2 $vf6, 32(%2)\n" \
    "lqc2 $vf7, 48(%2)\n" \
    "vmove.w $vf9, $vf0\n" \
    "vmulax.xyz $ACC, $vf4, $vf8x\n" \
    "vmadday.xyz $ACC, $vf5, $vf8y\n" \
    "vmaddaz.xyz $ACC, $vf6, $vf8z\n" \
    "vmaddw.xyz $vf9, $vf7, $vf0w\n" \
    "sqc2 $vf9, 0(%0)\n" \
        : : "r"(out), "r"(v), "r"(m) : "memory")
static inline void VU0_Transform(void *out, const void *v, const void *m)
{
    VU0_TRANSFORM(out, v, m);
}

/* out = a x b, w 0 (vopmula/vopmsub); the w cleared first */
#define VU0_CROSS(out, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 0(%2)\n" \
    "vsub.w $vf6, $vf6, $vf6\n" \
    "vopmula.xyz $ACC, $vf4, $vf5\n" \
    "vopmsub.xyz $vf6, $vf5, $vf4\n" \
    "sqc2 $vf6, 0(%0)\n" \
        : : "r"(out), "r"(a), "r"(b) : "memory")
static inline void VU0_Cross(void *out, const void *a, const void *b)
{
    VU0_CROSS(out, a, b);
}

/* the same with the w cleared last: the original has both orders, and MWCC does not reorder this asm */
#define VU0_CROSS2(out, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 0(%2)\n" \
    "vopmula.xyz $ACC, $vf4, $vf5\n" \
    "vopmsub.xyz $vf6, $vf5, $vf4\n" \
    "vsub.w $vf6, $vf6, $vf6\n" \
    "sqc2 $vf6, 0(%0)\n" \
        : : "r"(out), "r"(a), "r"(b) : "memory")
static inline void VU0_Cross2(void *out, const void *a, const void *b)
{
    VU0_CROSS2(out, a, b);
}

/* |v.xyz|^2: the dot of one load with itself (vmove) */
#define VU0_LENSQ_TO(r, v) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
        : "=f"(r) : "r"(v) : "$2")
static inline float VU0_LenSq(const void *v)
{
    float r;

    VU0_LENSQ_TO(r, v);
    return r;
}

/* r = max(|a.x - b.x|, |a.y - b.y|, |a.z - b.z|) (vsub, vabs, vmaxy, vmaxz; through $8) */
#define VU0_MAXDIST_TO(r, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 0(%2)\n" \
    "vsub.xyz $vf3, $vf1, $vf2\n" \
    "vabs.xyz $vf4, $vf3\n" \
    "vmaxy.x $vf4, $vf4, $vf4y\n" \
    "vmaxz.x $vf4, $vf4, $vf4z\n" \
    "qmfc2 $8, $vf4\n" \
    "mtc1 $8, %0\n" \
        : "=f"(r) : "r"(a), "r"(b) : "$8")
static inline float VU0_MaxDist(const void *a, const void *b)
{
    float r;

    VU0_MAXDIST_TO(r, a, b);
    return r;
}

/* out = a x b, 4 x 4 row vectors: out[i] = sum a[i].k * b[k] */
#define VU0_MATMUL(out, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 16(%1)\n" \
    "lqc2 $vf3, 32(%1)\n" \
    "lqc2 $vf4, 48(%1)\n" \
    "lqc2 $vf11, 0(%2)\n" \
    "lqc2 $vf12, 16(%2)\n" \
    "lqc2 $vf13, 32(%2)\n" \
    "lqc2 $vf14, 48(%2)\n" \
    "vmulax.wxyz $ACC, $vf11, $vf1x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf1y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf1z\n" \
    "vmaddw.wxyz $vf21, $vf14, $vf1w\n" \
    "vmulax.wxyz $ACC, $vf11, $vf2x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf2y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf2z\n" \
    "vmaddw.wxyz $vf22, $vf14, $vf2w\n" \
    "vmulax.wxyz $ACC, $vf11, $vf3x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf3y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf3z\n" \
    "vmaddw.wxyz $vf23, $vf14, $vf3w\n" \
    "vmulax.wxyz $ACC, $vf11, $vf4x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf4y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf4z\n" \
    "vmaddw.wxyz $vf24, $vf14, $vf4w\n" \
    "sqc2 $vf21, 0(%0)\n" \
    "sqc2 $vf22, 16(%0)\n" \
    "sqc2 $vf23, 32(%0)\n" \
    "sqc2 $vf24, 48(%0)\n" \
        : : "r"(out), "r"(a), "r"(b) : "memory")
/* VU0_MATMUL with the inputs first: MWCC takes the operands' registers in the order listed, and the original has both */
#define VU0_MATMUL_S(out, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%0)\n" \
    "lqc2 $vf2, 16(%0)\n" \
    "lqc2 $vf3, 32(%0)\n" \
    "lqc2 $vf4, 48(%0)\n" \
    "lqc2 $vf11, 0(%1)\n" \
    "lqc2 $vf12, 16(%1)\n" \
    "lqc2 $vf13, 32(%1)\n" \
    "lqc2 $vf14, 48(%1)\n" \
    "vmulax.wxyz $ACC, $vf11, $vf1x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf1y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf1z\n" \
    "vmaddw.wxyz $vf21, $vf14, $vf1w\n" \
    "vmulax.wxyz $ACC, $vf11, $vf2x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf2y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf2z\n" \
    "vmaddw.wxyz $vf22, $vf14, $vf2w\n" \
    "vmulax.wxyz $ACC, $vf11, $vf3x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf3y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf3z\n" \
    "vmaddw.wxyz $vf23, $vf14, $vf3w\n" \
    "vmulax.wxyz $ACC, $vf11, $vf4x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf4y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf4z\n" \
    "vmaddw.wxyz $vf24, $vf14, $vf4w\n" \
    "sqc2 $vf21, 0(%2)\n" \
    "sqc2 $vf22, 16(%2)\n" \
    "sqc2 $vf23, 32(%2)\n" \
    "sqc2 $vf24, 48(%2)\n" \
        : : "r"(a), "r"(b), "r"(out) : "memory")
static inline void VU0_MatMul(void *out, const void *a, const void *b)
{
    VU0_MATMUL(out, a, b);
}

/* out = (p - m[3]) through the transpose of m's rotation, w 1: p into the
   space of the rigid transform m */
#define VU0_TOLOCAL(out, p, m) \
    __asm__ __volatile__( \
    "lqc2 $vf20, 0(%1)\n" \
    "lqc2 $vf4, 48(%2)\n" \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf2, 16(%2)\n" \
    "lqc2 $vf3, 32(%2)\n" \
    "vsub.xyz $vf21, $vf20, $vf4\n" \
    "vmaxw.wxyz $vf8, $vf0, $vf0w\n" \
    "vmove.w $vf9, $vf0\n" \
    "vmul.xyz $vf5, $vf21, $vf1\n" \
    "vmul.xyz $vf6, $vf21, $vf2\n" \
    "vmul.xyz $vf7, $vf21, $vf3\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf9, $vf8, $vf5z\n" \
    "vaddax.y $ACC, $vf6, $vf6x\n" \
    "vmaddz.y $vf9, $vf8, $vf6z\n" \
    "vaddax.z $ACC, $vf7, $vf7x\n" \
    "vmaddy.z $vf9, $vf8, $vf7y\n" \
    "sqc2 $vf9, 0(%0)\n" \
        : : "r"(out), "r"(p), "r"(m) : "memory")
static inline void VU0_ToLocal(void *out, const void *p, const void *m)
{
    VU0_TOLOCAL(out, p, m);
}

/* out = v through the transpose of m's rotation, w 1 */
#define VU0_TOLOCALDIR(out, v, m) \
    __asm__ __volatile__( \
    "lqc2 $vf20, 0(%1)\n" \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf2, 16(%2)\n" \
    "lqc2 $vf3, 32(%2)\n" \
    "vmul.xyz $vf4, $vf20, $vf1\n" \
    "vmul.xyz $vf5, $vf20, $vf2\n" \
    "vmul.xyz $vf6, $vf20, $vf3\n" \
    "vmaxw.wxyz $vf7, $vf0, $vf0w\n" \
    "vmove.w $vf8, $vf0\n" \
    "vadday.x $ACC, $vf4, $vf4y\n" \
    "vmaddz.x $vf8, $vf7, $vf4z\n" \
    "vaddax.y $ACC, $vf5, $vf5x\n" \
    "vmaddz.y $vf8, $vf7, $vf5z\n" \
    "vaddax.z $ACC, $vf6, $vf6x\n" \
    "vmaddy.z $vf8, $vf7, $vf6y\n" \
    "sqc2 $vf8, 0(%0)\n" \
        : : "r"(out), "r"(v), "r"(m) : "memory")
static inline void VU0_ToLocalDir(void *out, const void *v, const void *m)
{
    VU0_TOLOCALDIR(out, v, m);
}

/* m = the identity: rows from vf0 (vmr32 turns (0, 0, 0, 1) into (0, 0, 1, 0)) */
#define VU0_IDENTITY(m) \
    __asm__ __volatile__( \
    "vsub.wxyz $vf1, $vf0, $vf0\n" \
    "vsub.wxyz $vf2, $vf0, $vf0\n" \
    "vmr32.wxyz $vf3, $vf0\n" \
    "sqc2 $vf0, 48(%0)\n" \
    "vaddw.x $vf1, $vf1, $vf0w\n" \
    "vaddw.y $vf2, $vf2, $vf0w\n" \
    "sqc2 $vf3, 32(%0)\n" \
    "sqc2 $vf1, 0(%0)\n" \
    "sqc2 $vf2, 16(%0)\n" \
        : : "r"(m) : "memory")
static inline void VU0_Identity(void *m)
{
    VU0_IDENTITY(m);
}
#endif

#ifdef __MWERKS__
/* a rotation [up x fwd, up, fwd] taken as given (w 0), out[3] kept as the
   position (its w 1) */
#define VU0_BASIS_EXACT(out, fwd, up) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 0(%1)\n" \
    "lqc2 $vf7, 48(%0)\n" \
    "vopmula.xyz $ACC, $vf4, $vf5\n" \
    "vopmsub.xyz $vf6, $vf5, $vf4\n" \
    "vsub.w $vf6, $vf0, $vf0\n" \
    "vsub.w $vf4, $vf0, $vf0\n" \
    "vsub.w $vf5, $vf0, $vf0\n" \
    "vaddx.w $vf7, $vf0, $vf0x\n" \
    "sqc2 $vf6, 0(%0)\n" \
    "sqc2 $vf4, 16(%0)\n" \
    "sqc2 $vf5, 32(%0)\n" \
    "sqc2 $vf7, 48(%0)\n" \
    : : "r"(out), "r"(fwd), "r"(up) : "memory")
/* VU0_BASIS_EXACT with the position from pos */
#define VU0_BASIS_EXACT_P(out, fwd, up, pos) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%2)\n" \
    "lqc2 $vf5, 0(%1)\n" \
    "lqc2 $vf7, 0(%3)\n" \
    "vopmula.xyz $ACC, $vf4, $vf5\n" \
    "vopmsub.xyz $vf6, $vf5, $vf4\n" \
    "vsub.w $vf6, $vf0, $vf0\n" \
    "vsub.w $vf4, $vf0, $vf0\n" \
    "vsub.w $vf5, $vf0, $vf0\n" \
    "vaddx.w $vf7, $vf0, $vf0x\n" \
    "sqc2 $vf6, 0(%0)\n" \
    "sqc2 $vf4, 16(%0)\n" \
    "sqc2 $vf5, 32(%0)\n" \
    "sqc2 $vf7, 48(%0)\n" \
    : : "r"(out), "r"(fwd), "r"(up), "r"(pos) : "memory")
/* the rotation [y x z, y, z] (normalized; mode 1 makes them perpendicular
   first, keep 1 keeping z, else y) with position pos; x is a scratch
   vector (loaded, unused). The original's asm, branches and all */
#define VU0_BASIS(out, x, y, z, pos, mode, keep) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%6)\n" \
    "lqc2 $vf2, 0(%0)\n" \
    "lqc2 $vf3, 0(%1)\n" \
    "lqc2 $vf4, 0(%3)\n" \
    "addi $9, $0, 1\n" \
    "addi $8, $0, 2\n" \
    "bne %4, $9, bbasis_norm\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf2, $vf3\n" \
    "vopmsub.xyz $vf5, $vf3, $vf2\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "bne %5, $9, bbasis_keep\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf3, $vf5\n" \
    "vopmsub.xyz $vf2, $vf5, $vf3\n" \
    "vsub.w $vf2, $vf2, $vf2\n" \
    "b bbasis_norm\n" \
    "nop\n" \
    "bbasis_keep:\n" \
    "vopmula.xyz $ACC, $vf5, $vf2\n" \
    "vopmsub.xyz $vf3, $vf2, $vf5\n" \
    "vsub.w $vf3, $vf3, $vf3\n" \
    "b bbasis_norm\n" \
    "nop\n" \
    "bbasis_norm:\n" \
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
    "sqc2 $vf5, 0(%2)\n" \
    "sqc2 $vf6, 16(%2)\n" \
    "sqc2 $vf7, 32(%2)\n" \
    "sqc2 $vf4, 48(%2)\n" \
    : : "r"(y), "r"(z), "r"(out), "r"(pos), "r"(mode), "r"(keep), "r"(x) : "$8", "$9", "memory")

/* the same with the operands in the order mode, keep, x, y, z, out, pos
   (their registers taken in that order): the copy called with constants */
#define VU0_BASIS_C(out, x, y, z, pos, mode, keep) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf2, 0(%3)\n" \
    "lqc2 $vf3, 0(%4)\n" \
    "lqc2 $vf4, 0(%6)\n" \
    "addi $9, $0, 1\n" \
    "addi $8, $0, 2\n" \
    "bne %0, $9, bbasisc_norm\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf2, $vf3\n" \
    "vopmsub.xyz $vf5, $vf3, $vf2\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "bne %1, $9, bbasisc_keep\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf3, $vf5\n" \
    "vopmsub.xyz $vf2, $vf5, $vf3\n" \
    "vsub.w $vf2, $vf2, $vf2\n" \
    "b bbasisc_norm\n" \
    "nop\n" \
    "bbasisc_keep:\n" \
    "vopmula.xyz $ACC, $vf5, $vf2\n" \
    "vopmsub.xyz $vf3, $vf2, $vf5\n" \
    "vsub.w $vf3, $vf3, $vf3\n" \
    "b bbasisc_norm\n" \
    "nop\n" \
    "bbasisc_norm:\n" \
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
    "sqc2 $vf5, 0(%5)\n" \
    "sqc2 $vf6, 16(%5)\n" \
    "sqc2 $vf7, 32(%5)\n" \
    "sqc2 $vf4, 48(%5)\n" \
    : : "r"(mode), "r"(keep), "r"(x), "r"(y), "r"(z), "r"(out), "r"(pos) : "$8", "$9", "memory")
#endif

#ifdef __MWERKS__
/* a matrix's position (row 3) moved by v (xyz; w left as the stale vf3) */
#define VU0_TRANSLATE(m, v) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 48(%0)\n" \
    "vadd.xyz $vf3, $vf1, $vf2\n" \
    "sqc2 $vf3, 48(%0)\n" \
    : : "r"(m), "r"(v) : "memory")
#endif

#ifdef __MWERKS__
/* out = a x b with rows 0-2 of a directions (their w not read), row 3 a point */
#define VU0_MATMUL_RIGID(out, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 16(%1)\n" \
    "lqc2 $vf3, 32(%1)\n" \
    "lqc2 $vf4, 48(%1)\n" \
    "lqc2 $vf11, 0(%2)\n" \
    "lqc2 $vf12, 16(%2)\n" \
    "lqc2 $vf13, 32(%2)\n" \
    "lqc2 $vf14, 48(%2)\n" \
    "vmulax.wxyz $ACC, $vf11, $vf1x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf1y\n" \
    "vmaddz.wxyz $vf21, $vf13, $vf1z\n" \
    "vmulax.wxyz $ACC, $vf11, $vf2x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf2y\n" \
    "vmaddz.wxyz $vf22, $vf13, $vf2z\n" \
    "vmulax.wxyz $ACC, $vf11, $vf3x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf3y\n" \
    "vmaddz.wxyz $vf23, $vf13, $vf3z\n" \
    "vmulax.wxyz $ACC, $vf11, $vf4x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf4y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf4z\n" \
    "vmaddw.wxyz $vf24, $vf14, $vf4w\n" \
    "sqc2 $vf21, 0(%0)\n" \
    "sqc2 $vf22, 16(%0)\n" \
    "sqc2 $vf23, 32(%0)\n" \
    "sqc2 $vf24, 48(%0)\n" \
        : : "r"(out), "r"(a), "r"(b) : "memory")
/* VU0_MATMUL_RIGID with the inputs first: as VU0_MATMUL_S */
#define VU0_MATMUL_RIGID_S(out, a, b) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%0)\n" \
    "lqc2 $vf2, 16(%0)\n" \
    "lqc2 $vf3, 32(%0)\n" \
    "lqc2 $vf4, 48(%0)\n" \
    "lqc2 $vf11, 0(%1)\n" \
    "lqc2 $vf12, 16(%1)\n" \
    "lqc2 $vf13, 32(%1)\n" \
    "lqc2 $vf14, 48(%1)\n" \
    "vmulax.wxyz $ACC, $vf11, $vf1x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf1y\n" \
    "vmaddz.wxyz $vf21, $vf13, $vf1z\n" \
    "vmulax.wxyz $ACC, $vf11, $vf2x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf2y\n" \
    "vmaddz.wxyz $vf22, $vf13, $vf2z\n" \
    "vmulax.wxyz $ACC, $vf11, $vf3x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf3y\n" \
    "vmaddz.wxyz $vf23, $vf13, $vf3z\n" \
    "vmulax.wxyz $ACC, $vf11, $vf4x\n" \
    "vmadday.wxyz $ACC, $vf12, $vf4y\n" \
    "vmaddaz.wxyz $ACC, $vf13, $vf4z\n" \
    "vmaddw.wxyz $vf24, $vf14, $vf4w\n" \
    "sqc2 $vf21, 0(%2)\n" \
    "sqc2 $vf22, 16(%2)\n" \
    "sqc2 $vf23, 32(%2)\n" \
    "sqc2 $vf24, 48(%2)\n" \
        : : "r"(a), "r"(b), "r"(out) : "memory")
/* out = the inverse of the rigid transform m: the rotation transposed (rows' w kept),
   the position -p R^T (its w kept) */
#define VU0_INVERT_RIGID(out, m) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 16(%1)\n" \
    "lqc2 $vf3, 32(%1)\n" \
    "lqc2 $vf4, 48(%1)\n" \
    "vmove.wxyz $vf12, $vf2\n" \
    "vmove.wxyz $vf13, $vf3\n" \
    "vmr32.x $vf2, $vf1\n" \
    "vmr32.y $vf3, $vf2\n" \
    "vaddz.x $vf3, $vf0, $vf1z\n" \
    "vaddx.y $vf1, $vf0, $vf12x\n" \
    "vaddx.z $vf1, $vf0, $vf13x\n" \
    "vaddy.z $vf2, $vf0, $vf13y\n" \
    "vmulax.xyz $ACC, $vf1, $vf4x\n" \
    "vmadday.xyz $ACC, $vf2, $vf4y\n" \
    "vmaddz.xyz $vf4, $vf3, $vf4z\n" \
    "vsub.xyz $vf4, $vf0, $vf4\n" \
    "sqc2 $vf1, 0(%0)\n" \
    "sqc2 $vf2, 16(%0)\n" \
    "sqc2 $vf3, 32(%0)\n" \
    "sqc2 $vf4, 48(%0)\n" \
        : : "r"(out), "r"(m) : "memory")
#endif

/* the Vec4 copy constructor: the copy goes through `this` (the address
   held in a register), unlike an assignment to the variable itself */
#ifdef __MWERKS__
/* the Vec4 copy constructor as the original's asm: lq $2 from the source, sq $2
   through `this` (so `this` is in a register and the data in v0) */
#define VEC4_COPY_ASM(dst, src) \
    __asm__ __volatile__("lq $2, 0(%0)\n" "sq $2, 0(%1)\n" : : "r"(src), "r"(dst) : "$2", "memory")
#else
#define VEC4_COPY_ASM(dst, src) (*(dst) = *(src))
#endif
#define VEC4_COPY_CTOR(dst, src) do { Vec4 *self_ = (dst); *self_ = *(src); } while (0)
/* two vectors copy-constructed in a row: their `this` pointers are taken
   last first, the copies made in order */
#define VEC4_COPY_CTOR2(d1, s1, d2, s2) \
    do { Vec4 *self2_ = (d2), *self1_ = (d1); *self1_ = *(s1); *self2_ = *(s2); } while (0)
#define VEC4_COPY_CTOR3(d1, s1, d2, s2, d3, s3) \
    do { Vec4 *self3_ = (d3), *self2_ = (d2), *self1_ = (d1); \
         *self1_ = *(s1); *self2_ = *(s2); *self3_ = *(s3); } while (0)
/* four of them (a function's four by-value vector parameters) */
#define VEC4_COPY_CTOR4(d1, s1, d2, s2, d3, s3, d4, s4) \
    do { Vec4 *self4_ = (d4), *self3_ = (d3), *self2_ = (d2), *self1_ = (d1); \
         *self1_ = *(s1); *self2_ = *(s2); *self3_ = *(s3); *self4_ = *(s4); } while (0)

#ifdef __MWERKS__
/* vf1-vf4 = the rows of m (for VU0_XFORM_LOADED) */
#define VU0_LOADMAT(m) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%0)\n" \
    "lqc2 $vf2, 16(%0)\n" \
    "lqc2 $vf3, 32(%0)\n" \
    "lqc2 $vf4, 48(%0)\n" \
        : : "r"(m) : "memory")
/* out = v (w taken as 1) through the matrix in vf1-vf4 (m: the same one, for the C branch) */
#define VU0_XFORM_LOADED(out, m, v) \
    __asm__ __volatile__( \
    "lqc2 $vf5, 0(%1)\n" \
    "vaddx.w $vf5, $vf0, $vf0x\n" \
    "vmulax.wxyz $ACC, $vf1, $vf5x\n" \
    "vmadday.wxyz $ACC, $vf2, $vf5y\n" \
    "vmaddaz.wxyz $ACC, $vf3, $vf5z\n" \
    "vmaddw.wxyz $vf6, $vf4, $vf5w\n" \
    "sqc2 $vf6, 0(%0)\n" \
        : : "r"(out), "r"(v) : "memory")
/* rows 0-2 of m = the rotation of the quaternion q (normalized on the way;
   its scalar part is x), w 0; row 3 untouched */
#define VU0_QUAT_TO_ROT(m, q) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%1)\n" \
    "vmul.wxyz $vf2, $vf1, $vf1\n" \
    "vadd.w $vf4, $vf0, $vf0\n" \
    "vaddax.w $ACC, $vf2, $vf2x\n" \
    "vmadday.w $ACC, $vf0, $vf2y\n" \
    "vmaddz.w $vf3, $vf0, $vf2z\n" \
    "vdiv $Q, $vf4w, $vf3w\n" \
    "vminix.w $vf10, $vf0, $vf0x\n" \
    "vminix.w $vf11, $vf0, $vf0x\n" \
    "vminix.w $vf12, $vf0, $vf0x\n" \
    "vmaxw.x $vf10, $vf0, $vf0w\n" \
    "vmaxw.y $vf11, $vf0, $vf0w\n" \
    "vmaxw.z $vf12, $vf0, $vf0w\n" \
    "vmulq.wxyz $vf4, $vf1, $Q\n" \
    "vmuly.wxyz $vf5, $vf4, $vf1y\n" \
    "vmulz.wxz $vf6, $vf4, $vf1z\n" \
    "vmulw.wx $vf7, $vf4, $vf1w\n" \
    "vsubx.w $vf20, $vf5, $vf6x\n" \
    "vaddx.z $vf20, $vf5, $vf7x\n" \
    "vsubx.z $vf21, $vf5, $vf7x\n" \
    "vaddw.x $vf21, $vf5, $vf6w\n" \
    "vaddw.x $vf12, $vf6, $vf5w\n" \
    "vsubx.w $vf22, $vf6, $vf5x\n" \
    "vaddw.z $vf23, $vf6, $vf7w\n" \
    "vmr32.wy $vf21, $vf21\n" \
    "vaddw.y $vf24, $vf5, $vf7w\n" \
    "vmr32.z $vf22, $vf22\n" \
    "vaddz.y $vf25, $vf5, $vf6z\n" \
    "vmr32.yz $vf10, $vf20\n" \
    "vmr32.xz $vf11, $vf21\n" \
    "vmr32.y $vf12, $vf22\n" \
    "vsubz.x $vf10, $vf10, $vf23z\n" \
    "vsuby.y $vf11, $vf11, $vf24y\n" \
    "vsuby.z $vf12, $vf12, $vf25y\n" \
    "sqc2 $vf10, 0(%0)\n" \
    "sqc2 $vf11, 16(%0)\n" \
    "sqc2 $vf12, 32(%0)\n" \
        : : "r"(m), "r"(q) : "memory")
#endif

#ifdef __MWERKS__
/* m scaled by *s (all four rows, all components) */
#define VU0_MATSCALE(m, s) \
    __asm__ __volatile__( \
    "lw $8, 0(%1)\n" \
    "lqc2 $vf1, 0(%0)\n" \
    "lqc2 $vf2, 16(%0)\n" \
    "qmtc2 $8, $vf11\n" \
    "lqc2 $vf3, 32(%0)\n" \
    "lqc2 $vf4, 48(%0)\n" \
    "vmulx.wxyz $vf21, $vf1, $vf11x\n" \
    "vmulx.wxyz $vf22, $vf2, $vf11x\n" \
    "vmulx.wxyz $vf23, $vf3, $vf11x\n" \
    "vmulx.wxyz $vf24, $vf4, $vf11x\n" \
    "sqc2 $vf21, 0(%0)\n" \
    "sqc2 $vf22, 16(%0)\n" \
    "sqc2 $vf23, 32(%0)\n" \
    "sqc2 $vf24, 48(%0)\n" \
        : : "r"(m), "r"(s) : "$8", "memory")
/* the same with the factor by value (the asm reads it from its stack slot) */
static inline void VU0_MatScale(void *m, float k)
{
    VU0_MATSCALE(m, &k);
}
#endif

#ifndef __MWERKS__
/* C versions of the VU0 asm above, for the non-MWCC build (same results) */
typedef struct { float x, y, z, w; } VU0V_;
#define VU0V(p)                 ((VU0V_ *)(p))
#define VU0CV(p)                ((const VU0V_ *)(p))
static inline void VU0_Normalize(void *out, const void *in)
{
    VU0V_ v = *VU0CV(in);
    float k = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);

    VU0V(out)->x = v.x * k; VU0V(out)->y = v.y * k; VU0V(out)->z = v.z * k; VU0V(out)->w = v.w;
}
#define VU0_NORMALIZE(out, in)  VU0_Normalize((out), (in))
static inline void VU0_Rotate(void *out, const void *v, const void *m)
{
    VU0V_ a = *VU0CV(v);
    const VU0V_ *r = VU0CV(m);
    VU0V_ o;

    o.x = r[0].x * a.x + r[1].x * a.y + r[2].x * a.z;
    o.y = r[0].y * a.x + r[1].y * a.y + r[2].y * a.z;
    o.z = r[0].z * a.x + r[1].z * a.y + r[2].z * a.z;
    o.w = 1.0f;
    *VU0V(out) = o;
}
#define VU0_ROTATE(out, v, m)   VU0_Rotate((out), (v), (m))
static inline void VU0_Transform(void *out, const void *v, const void *m)
{
    const VU0V_ *r = VU0CV(m);
    VU0V_ o;

    VU0_Rotate(&o, v, m);
    o.x += r[3].x; o.y += r[3].y; o.z += r[3].z;
    *VU0V(out) = o;
}
#define VU0_TRANSFORM(out, v, m) VU0_Transform((out), (v), (m))
static inline void VU0_Transform4(void *out, const void *v, const void *m)
{
    const VU0V_ *p = VU0CV(v), *r = VU0CV(m);
    VU0V_ o;

    o.x = r[0].x * p->x + r[1].x * p->y + r[2].x * p->z + r[3].x * p->w;
    o.y = r[0].y * p->x + r[1].y * p->y + r[2].y * p->z + r[3].y * p->w;
    o.z = r[0].z * p->x + r[1].z * p->y + r[2].z * p->z + r[3].z * p->w;
    o.w = r[0].w * p->x + r[1].w * p->y + r[2].w * p->z + r[3].w * p->w;
    *VU0V(out) = o;
}
#define VU0_TRANSFORM4(out, v, m)   VU0_Transform4((out), (v), (m))
#define VU0_TRANSFORM4N(out, v, m)  VU0_Transform4((out), (v), (m))
#define VU0_Transform4N(out, v, m)  VU0_Transform4((out), (v), (m))
static inline void VU0_Cross(void *out, const void *a, const void *b)
{
    VU0V_ p = *VU0CV(a), q = *VU0CV(b), o;

    o.x = p.y * q.z - p.z * q.y; o.y = p.z * q.x - p.x * q.z; o.z = p.x * q.y - p.y * q.x; o.w = 0.0f;
    *VU0V(out) = o;
}
#define VU0_CROSS(out, a, b)    VU0_Cross((out), (a), (b))
#define VU0_Cross2              VU0_Cross
#define VU0_CROSS2              VU0_CROSS
static inline void VU0_Identity(void *m)
{
    VU0V_ *r = VU0V(m);
    int i;

    for (i = 0; i < 4; i++) {
        r[i].x = i == 0; r[i].y = i == 1; r[i].z = i == 2; r[i].w = i == 3;
    }
}
#define VU0_IDENTITY(m)         VU0_Identity(m)
static inline void VU0_MatMul_(void *out, const void *a, const void *b, int rigid)
{
    const VU0V_ *p = VU0CV(a), *q = VU0CV(b);
    VU0V_ o[4];
    int i;

    for (i = 0; i < 4; i++) {
        float w = (rigid && i < 3) ? 0.0f : p[i].w;

        o[i].x = p[i].x * q[0].x + p[i].y * q[1].x + p[i].z * q[2].x + w * q[3].x;
        o[i].y = p[i].x * q[0].y + p[i].y * q[1].y + p[i].z * q[2].y + w * q[3].y;
        o[i].z = p[i].x * q[0].z + p[i].y * q[1].z + p[i].z * q[2].z + w * q[3].z;
        o[i].w = p[i].x * q[0].w + p[i].y * q[1].w + p[i].z * q[2].w + w * q[3].w;
    }
    for (i = 0; i < 4; i++)
        VU0V(out)[i] = o[i];
}
#define VU0_MatMul(out, a, b)           VU0_MatMul_((out), (a), (b), 0)
#define VU0_MATMUL(out, a, b)           VU0_MatMul_((out), (a), (b), 0)
#define VU0_MATMUL_S(out, a, b)         VU0_MatMul_((out), (a), (b), 0)
#define VU0_MATMUL_RIGID(out, a, b)     VU0_MatMul_((out), (a), (b), 1)
#define VU0_MATMUL_RIGID_S(out, a, b)   VU0_MatMul_((out), (a), (b), 1)
#define VU0_MATCOPY_S(dst, src)         VU0_MATCOPY(dst, src)
static inline void VU0_InvertRigid_(void *out, const void *in)
{
    const VU0V_ *m = VU0CV(in);
    VU0V_ r[4];
    int i;

    r[0].x = m[0].x; r[0].y = m[1].x; r[0].z = m[2].x; r[0].w = m[0].w;
    r[1].x = m[0].y; r[1].y = m[1].y; r[1].z = m[2].y; r[1].w = m[1].w;
    r[2].x = m[0].z; r[2].y = m[1].z; r[2].z = m[2].z; r[2].w = m[2].w;
    r[3].x = -(m[3].x * r[0].x + m[3].y * r[1].x + m[3].z * r[2].x);
    r[3].y = -(m[3].x * r[0].y + m[3].y * r[1].y + m[3].z * r[2].y);
    r[3].z = -(m[3].x * r[0].z + m[3].y * r[1].z + m[3].z * r[2].z);
    r[3].w = m[3].w;
    for (i = 0; i < 4; i++)
        VU0V(out)[i] = r[i];
}
#define VU0_INVERT_RIGID(out, m)        VU0_InvertRigid_((out), (m))
#define VU0_TRANSLATE(m, v) ( VU0V(m)[3].x += VU0CV(v)->x, VU0V(m)[3].y += VU0CV(v)->y, VU0V(m)[3].z += VU0CV(v)->z )
static inline float VU0_Dot3(const void *a, const void *b)
{
    const VU0V_ *p = VU0CV(a), *q = VU0CV(b);

    return (p->x * q->x + p->y * q->y) + p->z * q->z;
}
#define VU0_DOT3_TO(r, a, b)    ((r) = VU0_Dot3((a), (b)))
#define VU0_DOT4_TO(r, a, b)    ((r) = VU0_Dot4((a), (b)))
#define VU0_MAXDIST_TO(r, a, b) ((r) = VU0_MaxDist((a), (b)))
static inline float VU0_LenSq(const void *v)
{
    return VU0_Dot3(v, v);
}
static inline void VU0_ToLocalDir(void *out, const void *v, const void *m)
{
    const VU0V_ *r = VU0CV(m);
    VU0V_ o;

    o.x = VU0_Dot3(v, &r[0]); o.y = VU0_Dot3(v, &r[1]); o.z = VU0_Dot3(v, &r[2]); o.w = 1.0f;
    *VU0V(out) = o;
}
#define VU0_TOLOCALDIR(out, v, m)   VU0_ToLocalDir((out), (v), (m))
static inline void VU0_ToLocal(void *out, const void *p, const void *m)
{
    const VU0V_ *a = VU0CV(p), *t = VU0CV(m) + 3;
    VU0V_ d;

    d.x = a->x - t->x; d.y = a->y - t->y; d.z = a->z - t->z; d.w = 1.0f;
    VU0_ToLocalDir(out, &d, m);
}
#define VU0_TOLOCAL(out, p, m)  VU0_ToLocal((out), (p), (m))
#define VU0_LOADMAT(m)          ((void)0)
static inline void VU0_XformLoaded_(void *out, const void *m, const void *v)
{
    VU0V_ p = *VU0CV(v);

    p.w = 1.0f;
    VU0_Transform4(out, &p, m);
}
#define VU0_XFORM_LOADED(out, m, v)     VU0_XformLoaded_((out), (m), (v))
static inline void VU0_QuatToRot_(void *m, const void *q)
{
    const float *c = (const float *)q;                      /* c[0] the scalar part */
    float s = 2.0f / (c[0] * c[0] + c[1] * c[1] + c[2] * c[2] + c[3] * c[3]);
    float a = c[0] * s, x = c[1] * s, y = c[2] * s, z = c[3] * s;
    float x1 = c[1], y1 = c[2], z1 = c[3];
    VU0V_ *r = VU0V(m);

    r[0].x = 1.0f - (y * y1 + z * z1); r[0].y = x * y1 + a * z1; r[0].z = x * z1 - a * y1; r[0].w = 0.0f;
    r[1].x = x * y1 - a * z1; r[1].y = 1.0f - (x * x1 + z * z1); r[1].z = y * z1 + a * x1; r[1].w = 0.0f;
    r[2].x = x * z1 + a * y1; r[2].y = y * z1 - a * x1; r[2].z = 1.0f - (x * x1 + y * y1); r[2].w = 0.0f;
}
#define VU0_QUAT_TO_ROT(m, q)   VU0_QuatToRot_((m), (q))
static inline void VU0_MatScale(void *m, float k)
{
    int i;

    for (i = 0; i < 16; i++)
        ((float *)m)[i] *= k;
}
#define VU0_MATSCALE(m, s)      VU0_MatScale((m), *(s))
/* vclipw.xyz: p outside its w on +x, -x, +y, -y, +z, -z (bits 0 .. 5) */
static inline unsigned int VU0_ClipFlags(const void *v)
{
    const VU0V_ *p = VU0CV(v);
    float w = __builtin_fabsf(p->w);

    return (p->x > w) | (p->x < -w) << 1 | (p->y > w) << 2 | (p->y < -w) << 3 | (p->z > w) << 4 | (p->z < -w) << 5;
}
static inline unsigned int VU0_ProjectClip_(const void *m, const void *p, void *out)
{
    VU0V_ v;
    unsigned int f;
    float k;

    VU0_Transform4(&v, p, m);
    f = VU0_ClipFlags(&v);
    if (out) {
        k = 1.0f / v.w;
        v.x *= k; v.y *= k; v.z *= k; v.w *= k;
        *VU0V(out) = v;
    }
    return f;
}
#define VU0_PROJECT_CLIP(flags, m, p)           (*(flags) = VU0_ProjectClip_((m), (p), 0))
#define VU0_PROJECT_CLIP_DIV(flags, m, p, out)  (*(flags) = VU0_ProjectClip_((m), (p), (out)))
/* the basis builders: [up x fwd, up, fwd] with w 0, the position (w 1) */
static inline void VU0_Basis_(void *out, const void *fwd, const void *up, const void *pos, int mode, int keep,
                              int exact)
{
    VU0V_ y = *VU0CV(up), z = *VU0CV(fwd), x, *o = VU0V(out);

    if (!exact) {
        if (mode == 1) {
            VU0_Cross(&x, &y, &z);
            if (keep == 1)
                VU0_Cross(&y, &z, &x);
            else
                VU0_Cross(&z, &x, &y);
        }
        VU0_Normalize(&y, &y);
        VU0_Normalize(&z, &z);
    }
    VU0_Cross(&x, &y, &z);
    x.w = y.w = z.w = 0.0f;
    o[3] = *VU0CV(pos);
    o[3].w = 1.0f;
    o[0] = x; o[1] = y; o[2] = z;
}
#define VU0_BASIS_EXACT_P(out, fwd, up, pos)    VU0_Basis_((out), (fwd), (up), (pos), 0, 0, 1)
#define VU0_BASIS_EXACT(out, fwd, up)           VU0_Basis_((out), (fwd), (up), (const VU0V_ *)(out) + 3, 0, 0, 1)
#define VU0_BASIS(out, x, y, z, pos, mode, keep) VU0_Basis_((out), (z), (y), (pos), (mode), (keep), 0)
#define VU0_BASIS_C(out, x, y, z, pos, mode, keep) VU0_BASIS(out, x, y, z, pos, mode, keep)
#endif

#ifdef __MWERKS__
/* m = 0 (every row from vf0 - vf0) */
#define VU0_MATZERO(m) \
    __asm__ __volatile__( \
    "vsub.wxyz $vf1, $vf0, $vf0\n" \
    "sqc2 $vf1, 0(%0)\n" \
    "sqc2 $vf1, 16(%0)\n" \
    "sqc2 $vf1, 32(%0)\n" \
    "sqc2 $vf1, 48(%0)\n" \
        : : "r"(m) : "memory")
/* the original's matrix class assignment: one 64-byte aligned struct copy
   (four lq into GPRs, then four sq) */
typedef struct { VU0Qword q[4]; } VU0Mat;
#define VU0_MATASSIGN(dst, src)  (*(VU0Mat *)(dst) = *(const VU0Mat *)(src))
#else
typedef struct { VU0V_ q[4]; } VU0Mat;
#define VU0_MATZERO(m)           __builtin_memset((m), 0, 64)
#define VU0_MATASSIGN(dst, src)  __builtin_memcpy((dst), (src), 64)
#endif

#ifdef __MWERKS__
/* *flags = the clip bits (0x3f) of p through m (vclipw) */
#define VU0_PROJECT_CLIP(flags, m, p) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 16(%1)\n" \
    "lqc2 $vf6, 32(%1)\n" \
    "lqc2 $vf7, 48(%1)\n" \
    "lqc2 $vf8, 0(%2)\n" \
    "addi $2, $0, 63\n" \
    "vmulax.wxyz $ACC, $vf4, $vf8x\n" \
    "vmadday.wxyz $ACC, $vf5, $vf8y\n" \
    "vmaddaz.wxyz $ACC, $vf6, $vf8z\n" \
    "vmaddw.wxyz $vf10, $vf7, $vf8w\n" \
    "vclipw.xyz $vf10, $vf10w\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "cfc2.ni $3, $vi18\n" \
    "and $2, $2, $3\n" \
    "sw $2, 0(%0)\n" \
        : : "r"(flags), "r"(m), "r"(p) : "$2", "$3", "memory")
/* the same, and out = p through m divided by its w */
#define VU0_PROJECT_CLIP_DIV(flags, m, p, out) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "lqc2 $vf5, 16(%1)\n" \
    "lqc2 $vf6, 32(%1)\n" \
    "lqc2 $vf7, 48(%1)\n" \
    "lqc2 $vf8, 0(%2)\n" \
    "addi $2, $0, 63\n" \
    "vmulax.wxyz $ACC, $vf4, $vf8x\n" \
    "vmadday.wxyz $ACC, $vf5, $vf8y\n" \
    "vmaddaz.wxyz $ACC, $vf6, $vf8z\n" \
    "vmaddw.wxyz $vf10, $vf7, $vf8w\n" \
    "vclipw.xyz $vf10, $vf10w\n" \
    "vdiv $Q, $vf0w, $vf10w\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "vnop\n" \
    "cfc2.ni $3, $vi18\n" \
    "and $2, $2, $3\n" \
    "vwaitq\n" \
    "vmulq.wxyz $vf10, $vf10, $Q\n" \
    "sqc2 $vf10, 0(%3)\n" \
    "sw $2, 0(%0)\n" \
        : : "r"(flags), "r"(m), "r"(p), "r"(out) : "$2", "$3", "memory")
#endif

/* out = the transpose of m (Sony's MMI sequence: lq, pextlw/pextuw,
   pcpyld/pcpyud, sq) */
#ifdef __MWERKS__
#define VU0_TRANSPOSE(out, m) \
    __asm__ __volatile__( \
    "lq $8, 0(%1)\n" \
    "lq $9, 16(%1)\n" \
    "lq $10, 32(%1)\n" \
    "lq $11, 48(%1)\n" \
    "pextlw $12, $9, $8\n" \
    "pextuw $13, $9, $8\n" \
    "pextlw $14, $11, $10\n" \
    "pextuw $15, $11, $10\n" \
    "pcpyld $8, $14, $12\n" \
    "pcpyud $9, $12, $14\n" \
    "pcpyld $10, $15, $13\n" \
    "pcpyud $11, $13, $15\n" \
    "sq $8, 0(%0)\n" \
    "sq $9, 16(%0)\n" \
    "sq $10, 32(%0)\n" \
    "sq $11, 48(%0)\n" \
    : : "r"(out), "r"(m) : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "memory")
#else
static inline void VU0_Transpose(void *out, const void *m)
{
    const float *s = (const float *)m;
    float t[16];
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            t[i * 4 + j] = s[j * 4 + i];
    for (i = 0; i < 16; i++)
        ((float *)out)[i] = t[i];
}
#define VU0_TRANSPOSE(out, m)   VU0_Transpose((out), (m))
#endif

#endif /* CURATED_VU0_H */

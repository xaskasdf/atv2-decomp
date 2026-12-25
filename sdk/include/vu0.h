/* The instructions of VU0 in macro mode under their own names: one operation for each. The compiler does not know the vector registers,
   so an operation gets their numbers: vadd(xyz, SUM, A, B) is SUM = A + B in x, y and z, with SUM, A and B names of numbers 0-31.
   Register 0 is always (0, 0, 0, 1). In vmulx() and the like the second operand is only its x, for all components.
   ACC (..a) and Q (..q) are registers of VU0 with these names. The operations stay in the order in which they are written. */
#ifndef SDK_INCLUDE_VU0_H
#define SDK_INCLUDE_VU0_H

#include "hw.h"              /* VU0_GET, VU0_PUT: its control and integer registers; HwQuad */

#define VF(n)          VF_(n)
#define VF_(n)         "$vf" #n
#define VU0(text)      __asm__ volatile (text)

/* a quadword of memory to a register, and back */
#define lqc2(to, from)     __asm__ volatile ("lqc2 " VF(to) ",%0" : : "m" (*(from)))
#define sqc2(from, to)     __asm__ volatile ("sqc2 " VF(from) ",%0" : "=m" (*(to)))
/* a register of the EE, 128 bits, to one of VU0, and back; the bits of a float to a register of the EE, and back */
#define qmtc2(from, to)    __asm__ volatile ("qmtc2 %z0," VF(to) : : "rJ" (from))
#define qmfc2(to, from)    __asm__ volatile ("qmfc2 %0," VF(from) : "=r" (to))
/* the same, in any order with its neighbours */
#define qmfc2_any(to, from) __asm__ ("qmfc2 %0," VF(from) : "=r" (to))
#define mfc1(to, from)     __asm__ volatile ("mfc1 %0,%1" : "=r" (to) : "f" (from))
#define mtc1(from, to)     __asm__ volatile ("mtc1 %1,%0" : "=f" (to) : "r" (from))
/* the bits of a float to the x of a VU0 register, by way of $8 as the original does it */
#define load_x(to, value)  __asm__ volatile ("mfc1 $8,%0\n\tqmtc2 $8," VF(to) : : "f" (value) : "$8")
/* the status flags, which add up until they are cleared: 0x40 a result was zero, 0x80 negative */
#define getFlags(to)       __asm__ volatile ("cfc2 %0,$vi16" : "=r" (to))
#define clearFlags()       __asm__ volatile ("ctc2 $0,$vi16")

#define vadd(c, to, a, b)                VU0("vadd." #c " " VF(to) "," VF(a) "," VF(b))
#define vsub(c, to, a, b)                VU0("vsub." #c " " VF(to) "," VF(a) "," VF(b))
#define vmul(c, to, a, b)                VU0("vmul." #c " " VF(to) "," VF(a) "," VF(b))
#define vaddx(c, to, a, b)               VU0("vaddx." #c " " VF(to) "," VF(a) "," VF(b) "x")
#define vaddy(c, to, a, b)               VU0("vaddy." #c " " VF(to) "," VF(a) "," VF(b) "y")
#define vaddz(c, to, a, b)               VU0("vaddz." #c " " VF(to) "," VF(a) "," VF(b) "z")
#define vaddw(c, to, a, b)               VU0("vaddw." #c " " VF(to) "," VF(a) "," VF(b) "w")
#define vsubx(c, to, a, b)               VU0("vsubx." #c " " VF(to) "," VF(a) "," VF(b) "x")
#define vmulx(c, to, a, b)               VU0("vmulx." #c " " VF(to) "," VF(a) "," VF(b) "x")
#define vmulw(c, to, a, b)               VU0("vmulw." #c " " VF(to) "," VF(a) "," VF(b) "w")
#define vmaxx(c, to, a, b)               VU0("vmaxx." #c " " VF(to) "," VF(a) "," VF(b) "x")
#define vminix(c, to, a, b)              VU0("vminix." #c " " VF(to) "," VF(a) "," VF(b) "x")
/* ACC = a * b, ACC += a * b, to = ACC + a * b */
#define vmulax(c, a, b)                  VU0("vmulax." #c " ACC," VF(a) "," VF(b) "x")
#define vmadday(c, a, b)                 VU0("vmadday." #c " ACC," VF(a) "," VF(b) "y")
#define vmaddaz(c, a, b)                 VU0("vmaddaz." #c " ACC," VF(a) "," VF(b) "z")
#define vmaddx(c, to, a, b)              VU0("vmaddx." #c " " VF(to) "," VF(a) "," VF(b) "x")
#define vmaddz(c, to, a, b)              VU0("vmaddz." #c " " VF(to) "," VF(a) "," VF(b) "z")
#define vmaddw(c, to, a, b)              VU0("vmaddw." #c " " VF(to) "," VF(a) "," VF(b) "w")
/* the cross product takes both: ACC = a.yzx * b.zxy, to = ACC - a.yzx * b.zxy */
#define vopmula(a, b)                    VU0("vopmula.xyz ACC," VF(a) "," VF(b))
#define vopmsub(to, a, b)                VU0("vopmsub.xyz " VF(to) "," VF(a) "," VF(b))
/* a copy; the components moved round: to.xyzw = a.yzwx */
#define vmove(c, to, a)                  VU0("vmove." #c " " VF(to) "," VF(a))
#define vmr32(c, to, a)                  VU0("vmr32." #c " " VF(to) "," VF(a))
/* float to integer with 0 or 4 bits of fraction, and back */
#define vftoi0(c, to, a)                 VU0("vftoi0." #c " " VF(to) "," VF(a))
#define vftoi4(c, to, a)                 VU0("vftoi4." #c " " VF(to) "," VF(a))
#define vitof0(c, to, a)                 VU0("vitof0." #c " " VF(to) "," VF(a))
#define vitof4(c, to, a)                 VU0("vitof4." #c " " VF(to) "," VF(a))
/* Q = a.w / b.x and so on; vwaitq() waits for it */
#define vdivwx(a, b)                     VU0("vdiv Q," VF(a) "w," VF(b) "x")
#define vdivww(a, b)                     VU0("vdiv Q," VF(a) "w," VF(b) "w")
/* Q = the root of b.x, of b.w. As a number: this assembler leaves two bits, which mean nothing, in another state than the original's. */
#define vsqrtx(b)                        __asm__ volatile (".word %0" : : "i" (0x4a0003bd | (b) << 16))
#define vsqrtw(b)                        __asm__ volatile (".word %0" : : "i" (0x4b8003bd | (b) << 16))
#define vwaitq()                         VU0("vwaitq")
#define vaddq(c, to, a)                  VU0("vaddq." #c " " VF(to) "," VF(a) ",Q")
#define vmulq(c, to, a)                  VU0("vmulq." #c " " VF(to) "," VF(a) ",Q")
#define vnop()                           VU0("vnop")
/* calls a function without parameters from one which saves no registers: `back` keeps the return address meanwhile */
#define CALL_KEEPING_RA(function, back, given) \
    __asm__ volatile ("move %0,$31\n\tjal " #function "\n\tmove $31,%0" : "=&r" (back) : "r" (given))
/* negative = angle < 0; angle = pi/2 - |angle|. One block: the original jumps over its second half with `j`, which was written by
   hand (the compiler writes `b`, as in the function which is called next). */
#define quarterMinusAbs(angle, negative) \
    __asm__ volatile ("mtc1 $0,$f0\n\tc.lt.s %0,$f0\n\tli.s $f0,1.57079637\n\tbc1f 1f\n\t" \
                      "add.s %0,$f0,%0\n\tli %1,1\n\tj 2f\n" \
                      "1:\n\tsub.s %0,$f0,%0\n\tmove %1,$0\n2:" \
                      : "=f" (angle), "=r" (negative) : "0" (angle) : "$f0")
/* a register to VU0's own memory, back, at the quadword in the integer register `at`, which moves on by one */
#define vsqi(from, at)                   __asm__ volatile ("vsqi.xyzw " VF(from) ",($vi" #at "++)")
#define vlqi(to, at)                     __asm__ volatile ("vlqi.xyzw " VF(to) ",($vi" #at "++)")
/* starts the program at the address in VU0_CMSAR0 */
#define vcallmsr()                       __asm__ volatile ("vcallmsr $vi27")
#endif

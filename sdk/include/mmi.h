/* The 128-bit instructions of the EE (MMI) under their own names: one function for each, on 128-bit values. */
#ifndef SDK_INCLUDE_MMI_H
#define SDK_INCLUDE_MMI_H

typedef int Quad __attribute__((mode(TI)));

/* one function for each instruction, the result first: paddh(sum, a, b) is sum = a + b in 8 halfwords. A 0 is the register $0. */
#define paddh(to, a, b)  __asm__ volatile ("paddh %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define paddw(to, a, b)  __asm__ volatile ("paddw %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pcgth(to, a, b)  __asm__ volatile ("pcgth %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pinth(to, a, b)  __asm__ volatile ("pinth %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pmaxh(to, a, b)  __asm__ volatile ("pmaxh %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pminh(to, a, b)  __asm__ volatile ("pminh %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define ppach(to, a, b)  __asm__ volatile ("ppach %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define ppacb(to, a, b)  __asm__ volatile ("ppacb %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pextlb(to, a, b)  __asm__ volatile ("pextlb %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pextub(to, a, b)  __asm__ volatile ("pextub %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pextlw(to, a, b)  __asm__ volatile ("pextlw %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pextuw(to, a, b)  __asm__ volatile ("pextuw %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pand(to, a, b)  __asm__ volatile ("pand %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define por(to, a, b)  __asm__ volatile ("por %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pnor(to, a, b)  __asm__ volatile ("pnor %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pxor(to, a, b)  __asm__ volatile ("pxor %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pcpyld(to, a, b)  __asm__ volatile ("pcpyld %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pcpyud(to, a, b)  __asm__ volatile ("pcpyud %0,%z1,%z2" : "=d" (to) : "dJ" (a), "dJ" (b))
#define pcpyh(to, a)  __asm__ volatile ("pcpyh %0,%1" : "=d" (to) : "d" (a))
#define pexcw(to, a)  __asm__ volatile ("pexcw %0,%1" : "=d" (to) : "d" (a))
#define prevh(to, a)  __asm__ volatile ("prevh %0,%1" : "=d" (to) : "d" (a))
#define psllh(to, a, n)  __asm__ volatile ("psllh %0,%1,%2" : "=d" (to) : "d" (a), "i" (n))
#define psrlh(to, a, n)  __asm__ volatile ("psrlh %0,%1,%2" : "=d" (to) : "d" (a), "i" (n))
#define psrah(to, a, n)  __asm__ volatile ("psrah %0,%1,%2" : "=d" (to) : "d" (a), "i" (n))
#define psllw(to, a, n)  __asm__ volatile ("psllw %0,%1,%2" : "=d" (to) : "d" (a), "i" (n))
#define psraw(to, a, n)  __asm__ volatile ("psraw %0,%1,%2" : "=d" (to) : "d" (a), "i" (n))
/* the bytes from a place on in two registers side by side: mtsab() sets the place, qfsrv() takes them */
#define mtsab(place, n)  __asm__ volatile ("mtsab %0,%1" : : "d" (place), "i" (n))
#define qfsrv(to, high, low)  __asm__ volatile ("qfsrv %0,%z1,%z2" : "=d" (to) : "dJ" (high), "dJ" (low))
/* the compiler moves nothing over this place; no instruction */
#define keepOrder()  __asm__ volatile ("")
/* the value of a variable is of no use from here on; no instruction */
#define finished(variable)  __asm__ volatile ("" : "=d" (variable))
/* a constant of 4 equal words between the instructions, after two empty ones */
#define QUAD_IN_CODE(label, word) \
    __asm__ volatile ("nop\n\tnop\n" label ":\n\t.word %0,%0,%0,%0" : : "i" (word))
/* to = a + n, stopping the program if it overflows: the original counts with it, a compiler takes addiu */
#define addi(to, a, n)  __asm__ volatile ("addi %0,%z1,%2" : "=d" (to) : "dJ" (a), "i" (n))
#endif

/* Instructions of the EE which the assembly routines of LargeInt use in a way no compiler does: one operation for each, result first.
   The rest of those routines is C. The branches of the file have empty delay slots: `.set nomove` keeps the assembler from
   filling them; `.set noat` because they use $1 as well. */
#ifndef SDK_INCLUDE_EEASM_H
#define SDK_INCLUDE_EEASM_H

typedef int Quad __attribute__((mode(TI)));
__asm__ (".set nomove\n\t.set noat");

#define REG(n)               __asm__ ("$" #n)            /* a variable lives in register n */
/* the value is ready in the register of its variable at this point, and is not worked out somewhere else */
#define computed(variable)   __asm__ volatile ("" : "=r" (variable) : "0" (variable))
/* all 128 bits of register n to memory, and back */
#define save(n, to)          __asm__ volatile ("sq $" #n ",%0" : "=m" (to))
#define restore(n, from)     __asm__ volatile ("lq $" #n ",%0" : : "m" (from))
/* a word to a variable of 32 bits or a pointer, with `lwu`, as everywhere here */
#define lwu(to, from) __asm__ volatile ("lwu %0,%1" : "=r" (to) : "m" (from))
/* the low half of 64 bits to memory; a compiler makes 32 bits of them before */
#define sw(from, to)  __asm__ volatile ("sw %1,%0" : "=m" (to) : "r" (from))
/* a copy with `or`; a compiler takes daddu */
#define copy(to, from)       __asm__ volatile ("or %0,%z1,$0" : "=r" (to) : "rJ" (from))
#define set1(to)             __asm__ volatile ("ori %0,$0,1" : "=r" (to))
#define li(to, n)            __asm__ volatile ("addiu %0,$0,%1" : "=r" (to) : "i" (n))
#define addu(to, a, b)       __asm__ volatile ("addu %0,%1,%2" : "=r" (to) : "r" (a), "r" (b))
/* the address of something in the frame, worked out anew each time */
#define address_of(to, object) __asm__ volatile ("la %0,%1" : "=r" (to) : "m" (object))
#define nop()                __asm__ volatile ("nop")
/* shifts and sums of the whole 64 bits of variables which have 32 for the compiler */
#define dsll(to, a, n)       __asm__ volatile ("dsll %0,%1,%2" : "=r" (to) : "r" (a), "i" (n))
#define dsrl(to, a, n)       __asm__ volatile ("dsrl %0,%1,%2" : "=r" (to) : "r" (a), "i" (n))
#define dsrl32(to, a, n)     __asm__ volatile ("dsrl32 %0,%1,%2" : "=r" (to) : "r" (a), "i" (n))
#define daddu(to, a, b)      __asm__ volatile ("daddu %0,%1,%2" : "=r" (to) : "r" (a), "r" (b))
#define dsubu(to, a, b)      __asm__ volatile ("dsubu %0,%1,%2" : "=r" (to) : "r" (a), "r" (b))
/* the product of 32 by 32 bits, and its halves */
#define multu(a, b)          __asm__ volatile ("multu %0,%1" : : "r" (a), "r" (b))
#define mflo(to)             __asm__ volatile ("mflo %0" : "=r" (to))
#define mfhi(to)             __asm__ volatile ("mfhi %0" : "=r" (to))
/* jumps which a compiler does not write: to the next instruction (jump() names it); with the first instruction of the loop in the delay slot;
   and `branch likely` with nothing in the slot */
#define jump_to_next()       __asm__ volatile ("b 1f\n1:")
#define jump(label)          __asm__ volatile ("b %0" : : "i" (&&label))
#define jump_into(label)     __asm__ volatile (".set noreorder\n\tb %0\n\t.set reorder" : : "i" (&&label))
#define likely_ne(a, b, label) __asm__ volatile ("bnel %z0,%z1,%2" : : "rJ" (a), "rJ" (b), "i" (&&label))
/* calls from a function which takes care of its registers itself: some of them keep their value although a C function may change
   them, as the caller knows what is called */
#define call_for(result, function, a)  __asm__ volatile ("jal " #function : "=r" (result) : "r" (a) : "memory")
#define call_with(function, a, b)      __asm__ volatile ("jal " #function : : "r" (a), "r" (b) : "memory")

#endif

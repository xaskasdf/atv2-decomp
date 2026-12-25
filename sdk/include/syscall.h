/* A system call of the EE kernel: the number goes in $3, the arguments stay where the caller left them ($4 to $8) and the
   result comes back in $2. A negative number is the same call for use from an interrupt handler.
   The body of a stub is one instruction which C does not have, `syscall`; the rest (the number, the return) is C:

       int SignalSema(int id) SYSCALL(int, 66);

   With SDK_PORTABLE each of these lines is a prototype: whoever ports the program supplies the kernel. */
#ifndef SDK_INCLUDE_SYSCALL_H
#define SDK_INCLUDE_SYSCALL_H

#ifdef SDK_PORTABLE
#define SYSCALL(type, n)
#define SYSCALL_VOID(n)
#define SYSCALL_INLINE(type, n)
#define SYSCALL_0
#else
#define SYSCALL(type, n)                                                    \
    {                                                                       \
        register int callNumber __asm__("$3") = n;                          \
        register type result __asm__("$2");                                 \
        __asm__ volatile("syscall" : "=r"(result) : "r"(callNumber));       \
        return result;                                                      \
    }
#define SYSCALL_VOID(n)                                                     \
    {                                                                       \
        register int callNumber __asm__("$3") = n;                          \
        __asm__ volatile("syscall" : : "r"(callNumber));                    \
    }
/* The same inside another function (`static __inline__`): the number is set together with the call. */
#define SYSCALL_INLINE(type, n)                                             \
    {                                                                       \
        register type result __asm__("$2");                                 \
        __asm__ volatile("li $3," #n "\n\tsyscall" : "=r"(result) : : "$3"); \
        return result;                                                      \
    }
/* Number 0 on its own: the original has `li $3,0` as the assembler makes it (addiu), the compiler would use daddu. So the
   library's stubs were written in assembly. */
#define SYSCALL_0                                                           \
    {                                                                       \
        __asm__ volatile("li $3,0\n\tsyscall" : : : "$3");                  \
    }
#endif

#endif

/* For the few functions which stay in assembly from the first instruction to the last (each file says why): the frame of such a
   function, and the registers by what they are for. The old assembler knows a register's number only, not its name. */
#ifndef SDK_LIBKERNL_ASM_FUNCTION_H
#define SDK_LIBKERNL_ASM_FUNCTION_H

/* no prologue, no return, no instruction which is not written: the delay slots too are in `body` */
#define ASM_FUNCTION(name, align, body) \
    __asm__(".text\n.align " #align "\n.globl " #name "\n.ent " #name "\n.type " #name ",@function\n" #name ":\n" \
            ".set noreorder\n.set nomacro\n.set noat\n" body ".set at\n.set macro\n.set reorder\n" \
            ".size " #name ",.-" #name "\n.end " #name "\n")

#define ZERO     "$0"
#define AT       "$1"
#define V0       "$2"                   /* result */
#define V1       "$3"                   /* the number of a system call */
#define A0       "$4"                   /* arguments */
#define A1       "$5"
#define A2       "$6"
#define A3       "$7"
#define T0       "$8"                   /* the fifth argument, and */
#define T1       "$9"                   /* the sixth */
#define T2       "$10"
#define T3       "$11"
#define T9       "$25"
#define K0       "$26"                  /* the kernel's: the only one which is free when an exception starts, with $27 */
#define SP       "$29"
#define RA       "$31"

/* registers of coprocessor 0 */
#define BADVADDR "$8"                   /* the address which was not in the TLB */
#define STATUS   "$12"
#define CAUSE    "$13"
#define EPC      "$14"                  /* where `eret` goes */
#define BADPADDR "$23"                  /* the address of a bus error */

#define NOP      "nop\n"

/* the address of a variable; its word from memory; the same, and a word to memory, with the address in register `by` */
#define ADDRESS(reg, var)        "lui " reg ",%hi(" #var ")\naddiu " reg "," reg ",%lo(" #var ")\n"
#define LOAD_WORD(reg, var)      "lui " reg ",%hi(" #var ")\nlw " reg ",%lo(" #var ")(" reg ")\n"
#define LOAD_WORD_BY(reg, var, by) "lui " by ",%hi(" #var ")\nlw " reg ",%lo(" #var ")(" by ")\n"
#define STORE_WORD(reg, var, by) "lui " by ",%hi(" #var ")\nsw " reg ",%lo(" #var ")(" by ")\n"

#endif

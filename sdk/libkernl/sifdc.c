// cc: 2.9+2.96 -O2 -G0
/* libkernl: the data cache before a DMA. One function in assembly. The operations alone would not need it (hw.h could name them):
   the frame is not the compiler's. In the executable the function returns twice: `jr ra; nop`, and behind it a `jr ra` without a
   delay slot of its own. That is what a C function gives whose body is ONE asm statement with a return in it, left in noreorder:
   the second return is the compiler's. The rest agrees: t0 to t3 and t9 are used while v0, v1, a2 and a3 are free, which no
   compiler here does by itself, and there is a `nop` before a branch whose delay slot is filled. */
#include "../include/kernel.h"

#ifdef SDK_PORTABLE

/* Which lines are written back is plain C; writing one back is not (the `cache` instruction), and a processor whose
   DMA sees its caches has no need of it. */
#ifndef WRITE_BACK_LINE
#define WRITE_BACK_LINE(line)
#endif

void sceSifWriteBackDCache(void *p, int size)
{
    char *line = (char *)p - ((unsigned long)p & 63);
    char *end = (char *)p + size;

    if (size <= 0)
        return;
    for (; line < end; line += 64)
        WRITE_BACK_LINE(line);
}

#else

#include "asm_function.h"

#define P      A0                       /* the arguments */
#define SIZE   A1
#define LINE   T0                       /* the address of the line */
#define SINGLE T1                       /* lines to do one by one; before that, the last line */
#define EIGHTS T2                       /* groups of eight lines; before that, the last byte */
#define LINES  T3                       /* how many lines there are */
#define MASK   T9                       /* 0xffffffc0: an address to its line */

/* operation 0x18: write the line back when it is dirty, by address. Each one waits for the one before. */
#define WRITE_BACK(offset) "cache 0x18," #offset "(" LINE ")\nsync\n"

/* 0x0035c938 (176 B) asm: write the lines of p[0..size) back to memory, one by one until a multiple of eight is left, then eight at a time.
   Tried as C: 5 forms (do, while, for; free variables, bound to the registers; one asm for each loop) with 14 compilers and options: at best 42 of the 44 instructions, 4 others between them and 184 bytes for 176; never the second return */
void sceSifWriteBackDCache(void *p, int size);
ASM_FUNCTION(sceSifWriteBackDCache, 3,
    "lui " MASK ",0xffff\n"
    "ori " MASK "," MASK ",0xffc0\n"
    "blez " SIZE ",$LwbReturn\n"            /* if (size <= 0) return; */
    "addu " EIGHTS "," P "," SIZE "\n"      /* the end */
    "and " LINE "," P "," MASK "\n"         /* line = the first line */
    "addiu " EIGHTS "," EIGHTS ",-1\n"      /* the last byte, */
    "and " SINGLE "," EIGHTS "," MASK "\n"  /*   and its line */
    "subu " EIGHTS "," SINGLE "," LINE "\n"
    "srl " LINES "," EIGHTS ",6\n"
    "addiu " LINES "," LINES ",1\n"         /* lines = (last - first) / 64 + 1 */
    "andi " SINGLE "," LINES ",7\n"         /* single = lines % 8 */
    "beq " SINGLE "," ZERO ",$LwbEights\n"  /* if (single != 0) */
    "srl " EIGHTS "," LINES ",3\n"          /* eights = lines / 8 */
    "$LwbSingle:\n"                         /* do { */
    "sync\n"
    WRITE_BACK(0)
    "addiu " SINGLE "," SINGLE ",-1\n"
    NOP
    "bgtz " SINGLE ",$LwbSingle\n"          /* } while (--single > 0); */
    "addiu " LINE "," LINE ",64\n"          /*   line += 64 */
    "$LwbEights:\n"
    "beq " EIGHTS "," ZERO ",$LwbReturn\n"  /* if (eights == 0) return; */
    "$LwbEightLoop:\n"                      /* do { */
    "addiu " EIGHTS "," EIGHTS ",-1\n"      /*   eights--, the first time in the delay slot */
    "sync\n"
    WRITE_BACK(0)
    WRITE_BACK(64)
    WRITE_BACK(128)
    WRITE_BACK(192)
    WRITE_BACK(256)
    WRITE_BACK(320)
    WRITE_BACK(384)
    WRITE_BACK(448)
    "bgtz " EIGHTS ",$LwbEightLoop\n"       /* } while (eights > 0); */
    "addiu " LINE "," LINE ",512\n"         /*   line += 512 */
    "$LwbReturn:\n"
    "jr " RA "\n"
    NOP
    "jr " RA "\n");                         /* never reached */

#endif

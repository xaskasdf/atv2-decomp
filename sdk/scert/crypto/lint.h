/* Integers of 1024 bits: largeint.c, largeint_asm.c, rsa.c, prime.c, crypt.c */
#ifndef SDK_SCERT_CRYPTO_LINT_H
#define SDK_SCERT_CRYPTO_LINT_H
#include "../inc/types.h"

#define LINT_WORDS 32
#define LINT_BITS 1024
typedef struct LargeInt { u32 d[LINT_WORDS]; } LargeInt;    /* 1024 bits, the lowest word first */

extern void __assert(const char *file, int line, const char *expr);
#define ASSERT_AT(line, e) ((e) ? (void)0 : __assert(SOURCE_FILE, line, #e))    /* line: as in the original file */
#endif

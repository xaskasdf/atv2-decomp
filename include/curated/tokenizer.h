/* tokenizer.h - the string tokenizer (TU Tokenizer.cpp, 0x16d590-
 * 0x16d6ef), for the curated TUs: it cuts its string in place.
 */
#ifndef CURATED_TOKENIZER_H
#define CURATED_TOKENIZER_H

#include "types.h"

/* Tokenizer (8 B) */
typedef struct Tokenizer {
    char       *token;              /* +0x0 the last token */
    char       *next;               /* +0x4 where the next one starts, NULL at the end */
} Tokenizer;

Tokenizer *Tokenizer_Set(Tokenizer *self, char *s);                             /* 0x0016d590 */
char *Tokenizer_Next(Tokenizer *self, const char *delims);                      /* 0x0016d5e0 */
Tokenizer *Tokenizer_ctor(Tokenizer *self);                                     /* 0x0016d6e0 */

#endif /* CURATED_TOKENIZER_H */

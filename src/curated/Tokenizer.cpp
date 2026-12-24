/* Tokenizer.cpp - curated reconstruction of the TU between Tgafile.cpp and
 * TypeRegistry.cpp (0x16d590-0x16d6ef, no asserts; the name is a guess
 * from the alphabetical link order): a string tokenizer that cuts its
 * string in place. Used by the loaders (Cube, Cubedraw and others).
 *
 * None of the three is in the catalog by name. Checked against the
 * disassembly.
 */
#include "curated/psx_render.h"                /* strlen */
#include "curated/tokenizer.h"


extern char *strpbrk(const char *s, const char *set);                           /* FUN_00370320 */

/* 0x0016d590 (76 B) starts on s (an empty s: nothing to cut) */
Tokenizer *Tokenizer_Set(Tokenizer *self, char *s)
{
    if (!(strlen(s) == 0))
        self->next = s;
    else
        self->next = NULL;
    return self;
}

/* s's first c (NULL: none). The scanned char is a scratch PARAMETER: the original gives
   it the register after s's and c's (a0, a1, a2), and a local of the inline would take
   the first one. */
static inline const char *Tok_FindChar(const char *s, char c, char k)
{
    while ((k = *s) != '\0' && k != c)
        s++;
    return (k == c) ? s : NULL;
}

/* 0x0016d5e0 (252 B) the next token up to one of delims (NULL at the end);
   the delimiter is overwritten and the following delimiters skipped. A
   string that ends in delimiters runs past its end (as in the
   original). */
char *Tokenizer_Next(Tokenizer *self, const char *delims)
{
    char       *p;

    if (self->next == NULL)
        return NULL;
    self->token = self->next;
    self->next = strpbrk(self->token, delims);
    p = self->next;
    if (p != NULL) {
        self->next = p + 1;
        *p = '\0';
        if (*self->next == '\0') {
            self->next = NULL;
        } else {
            while (Tok_FindChar(delims, *self->next, 0) != NULL)
                self->next++;
        }
    }
    return self->token;
}

/* 0x0016d6e0 (16 B) Tokenizer::Tokenizer */
Tokenizer *Tokenizer_ctor(Tokenizer *self)
{
    self->token = NULL;
    self->next = NULL;
    return self;
}

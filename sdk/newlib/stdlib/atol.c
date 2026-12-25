// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/stdlib/atol.c (licence: COPYING.NEWLIB). */
/*
 * Andy Wilson, 2-Oct-89.
 */

#include <stdlib.h>
#include <_ansi.h>

/* symbols of the executable */
extern long strtol (const char *, char **, int); /* 0x003716b8 */

/* 0x00369598 (32 B) text to long */
long
atol (_CONST char *s)
{
  return strtol (s, NULL, 10);
}

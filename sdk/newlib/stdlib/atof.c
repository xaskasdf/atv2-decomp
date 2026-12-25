// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/stdlib/atof.c (licence: COPYING.NEWLIB). */
#include <stdlib.h>
#include <_ansi.h>

/* symbols of the executable */
extern double strtod (const char *, char **); /* 0x00371348 */

/* 0x00369558 (24 B) text to double */
double
atof (_CONST char *s)
{
  return strtod (s, NULL);
}

// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.8.2, libc/stdio/sscanf.c (licence: COPYING.NEWLIB and the notice below). */
/*
 * Copyright (c) 1990 The Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by the University of California, Berkeley.  The name of the
 * University may not be used to endorse or promote products derived
 * from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

#include <_ansi.h>
#include <reent.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "../include/local.h"

/* symbols of the executable */
extern struct _reent *_impure_ptr; /* 0x004124b8 */

/* | ARGSUSED */
/*SUPPRESS 590*/
/* 0x0036f490 (8 B) the read function of a string: always at its end */
static
int
eofread (cookie, buf, len)
     _PTR cookie;
     char *buf;
     int len;
{
  return 0;
}

/* 0x0036f498 (168 B) scan a string */
int 
sscanf (_CONST char *str, _CONST char *fmt, ...)
{
  int ret;
  va_list ap;
  FILE f;

  f._flags = __SRD;
  f._bf._base = f._p = (unsigned char *) str;
  f._bf._size = f._r = strlen (str);
  f._read = eofread;
  f._ub._base = NULL;
  f._lb._base = NULL;
  f._data = _REENT;
  va_start (ap, fmt);
  ret = __svfscanf (&f, fmt, ap);
  va_end (ap);
  return ret;
}

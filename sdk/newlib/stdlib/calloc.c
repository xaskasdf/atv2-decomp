// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/stdlib/calloc.c (licence: COPYING.NEWLIB). The locks are not in newlib. */
#include <string.h>
#include <stdlib.h>

/* symbols of the executable */
#include <reent.h>
#include <malloc.h>
extern struct _reent *_impure_ptr; /* 0x004124b8 */

/* 0x003695b8 (104 B) allocate and clear */
_PTR
calloc (size_t n, size_t size)
{
  _PTR ret;

  __malloc_lock (_REENT);
  ret = _calloc_r (_REENT, n, size);
  __malloc_unlock (_REENT);
  return ret;
}

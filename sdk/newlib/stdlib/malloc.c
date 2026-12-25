// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/stdlib/malloc.c (licence: COPYING.NEWLIB). The locks are not in newlib. */
/* VxWorks provides its own version of malloc, and we can't use this
   one because VxWorks does not provide sbrk.  So we have a hook to
   not compile this code.  */

/* The routines here are simple cover fns to the routines that do the real
   work (the reentrant versions).  */
/* FIXME: Does the warning below (see WARNINGS) about non-reentrancy still
   apply?  A first guess would be "no", but how about reentrancy in the *same*
   thread?  */

#include <_ansi.h>
#include <reent.h>
#include <stdlib.h>
#include <malloc.h>

/* symbols of the executable */
extern struct _reent *_impure_ptr; /* 0x004124b8 */

/* 0x0036bd98 (88 B) allocate */
_PTR
malloc (size_t nbytes)
{
  _PTR ret;

  __malloc_lock (_REENT);
  ret = _malloc_r (_REENT, nbytes);
  __malloc_unlock (_REENT);
  return ret;
}

/* 0x0036bdf0 (72 B) free */
void
free (_PTR aptr)
{
  __malloc_lock (_REENT);
  _free_r (_REENT, aptr);
  __malloc_unlock (_REENT);
}

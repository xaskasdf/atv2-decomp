// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/reent/sbrkr.c (licence: COPYING.NEWLIB). */
/* Reentrant version of sbrk system call. */

#include <reent.h>
#include <unistd.h>
#include <_syslist.h>

/* Some targets provides their own versions of these functions.  Those
   targets should define REENTRANT_SYSCALLS_PROVIDED in TARGET_CFLAGS.  */

/* If MALLOC_PROVIDED is defined, we don't need this function.  */

#undef errno
extern int errno; /* 0x00511a00 */
extern void *_sbrk (size_t); /* 0x0035a8a0 */

/* 0x0036efc0 (88 B) sbrk which sets the errno of a reentrancy structure */
void *
_sbrk_r (ptr, incr)
     struct _reent *ptr;
     size_t incr;
{
  char *ret;

  errno = 0;
  if ((ret = (char *)(_sbrk (incr))) == (void *) -1 && errno != 0)
    ptr->_errno = errno;
  return ret;
}

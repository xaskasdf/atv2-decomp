// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/reent/writer.c (licence: COPYING.NEWLIB). */
/* Reentrant versions of write system call. */

#include <reent.h>
#include <unistd.h>
#include <_syslist.h>

/* Some targets provides their own versions of this functions.  Those
   targets should define REENTRANT_SYSCALLS_PROVIDED in TARGET_CFLAGS.  */

#undef errno
extern int errno; /* 0x00511a00 */
extern int _write (int, const void *, size_t); /* 0x0035a768 */

/* 0x003751d0 (96 B) write which sets the errno of a reentrancy structure */
long
_write_r (ptr, fd, buf, cnt)
     struct _reent *ptr;
     int fd;
     _CONST _PTR buf;
     size_t cnt;
{
  long ret;

  errno = 0;
  if ((ret = _write (fd, buf, cnt)) == -1 && errno != 0)
    ptr->_errno = errno;
  return ret;
}

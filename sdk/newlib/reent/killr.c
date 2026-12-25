// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/reent/signalr.c (licence: COPYING.NEWLIB). */
/* Reentrant versions of syscalls need to support signal/raise.
   These implementations just call the usual system calls.  */

#include <reent.h>
#include <signal.h>
#include <unistd.h>
#include <_syslist.h>

/* Some targets provides their own versions of these functions.  Those
   targets should define REENTRANT_SYSCALLS_PROVIDED in TARGET_CFLAGS.  */

#undef errno
extern int errno; /* 0x00511a00 */
extern int _kill (int, int); /* 0x0035a978 */
extern int _getpid (void); /* 0x0035a970 */

/* 0x0036f300 (96 B) kill which sets the errno of a reentrancy structure */
int
_kill_r (ptr, pid, sig)
     struct _reent *ptr;
     int pid;
     int sig;
{
  int ret;

  errno = 0;
  if ((ret = _kill (pid, sig)) == -1 && errno != 0)
    ptr->_errno = errno;
  return ret;
}

/* 0x0036f360 (24 B) getpid */
int
_getpid_r (ptr)
     struct _reent *ptr;
{
  int ret;
  ret = _getpid ();
  return ret;
}

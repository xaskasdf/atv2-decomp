// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* The lock of malloc for the EE's threads, in place of newlib's empty mlock.c: a semaphore which its owner
   may take again. */

struct _reent;

extern int GetThreadId (void);
extern int WaitSema (int sema);
extern int SignalSema (int sema); /* 0x0035a1c0 */

extern int __malloc_sema; /* 0x00411210 */
extern int __malloc_owner; /* 0x00412920 */
extern int __malloc_count; /* 0x00412924 */

/* 0x0036cbe0 (128 B) take the lock */
void
__malloc_lock (struct _reent *ptr)
{
  int id = GetThreadId ();

  if (__malloc_owner == id)
    __malloc_count++;
  else
    {
      WaitSema (__malloc_sema);
      __malloc_owner = id;
      __malloc_count++;
    }
}

/* 0x0036cc60 (80 B) release it */
void
__malloc_unlock (struct _reent *ptr)
{
  if (--__malloc_count == 0)
    {
      __malloc_owner = -1;
      SignalSema (__malloc_sema);
    }
}

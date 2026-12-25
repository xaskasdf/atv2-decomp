// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/stdlib/mallocr.c (licence: COPYING.NEWLIB). The definitions are in mallocr.h. */
#define DEFINE_CALLOC
#include "../include/mallocr.h"

/*

  calloc calls malloc, then zeroes out the allocated chunk.

*/

/* 0x00369620 (184 B) allocate and clear */
Void_t* _calloc_r(struct _reent *reent_ptr, size_t n, size_t elem_size)
{
  mchunkptr p;
  INTERNAL_SIZE_T csz;

  INTERNAL_SIZE_T sz = n * elem_size;

#if MORECORE_CLEARS
  mchunkptr oldtop;
  INTERNAL_SIZE_T oldtopsize;
#endif
  Void_t* mem;

  /* check if expand_top called, in which case don't need to clear */
#if MORECORE_CLEARS
  MALLOC_LOCK;
  oldtop = top;
  oldtopsize = chunksize(top);
#endif

  mem = mALLOc (RCALL sz);

  if (mem == 0) 
  {
#if MORECORE_CLEARS
    MALLOC_UNLOCK;
#endif
    return 0;
  }
  else
  {
    p = mem2chunk(mem);

    /* Two optional cases in which clearing not necessary */

    csz = chunksize(p);

#if MORECORE_CLEARS
    if (p == oldtop && csz > oldtopsize) 
    {
      /* clear only the bytes from non-freshly-sbrked memory */
      csz = oldtopsize;
    }
    MALLOC_UNLOCK;
#endif

    MALLOC_ZERO(mem, csz - SIZE_SZ);
    return mem;
  }
}

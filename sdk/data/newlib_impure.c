// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include -fdata-sections
/* From newlib, libc/reent/impure.c (licence: COPYING.NEWLIB) */
#include <reent.h>

/* as _REENT_INIT of newlib 1.9.0, without the numbers of drand48 */
static struct _reent impure_data = {
  0, &impure_data.__sf[0], &impure_data.__sf[1], &impure_data.__sf[2], 0, "", 0, "C",
  0, _NULL, _NULL, 0, _NULL, _NULL, 0, _NULL, { {0, _NULL, "", { 0,0,0,0,0,0,0,0 }, 0, 1 } } }; /* 0x004121c8 */
struct _reent *_impure_ptr = &impure_data; /* 0x004124b8 */

/* reent.c defines it, whose functions are not in the game */
int errno; /* 0x00511a00 */

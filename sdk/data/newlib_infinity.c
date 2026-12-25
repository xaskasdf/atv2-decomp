// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include -fdata-sections
/* From newlib, libm/math/s_infconst.c (licence: COPYING.NEWLIB). Added by Cygnus Support */
#include <math.h>

const union __dmath __infinity[1] = { { { 0, 0x7ff00000 } } }; /* 0x00449440 */

// cc: 2.96 -O2 -g -G0 -fno-builtin -D_IEEE_LIBM -Inewlib/include
/* From newlib 1.10.0, libm/math/w_acos.c (licence: COPYING.NEWLIB and the notice below). */
/* @(#)w_acos.c 5.1 93/09/24 */
/*
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice 
 * is preserved.
 * ====================================================
 */

/*
 * wrap_acos(x)
 */

#include "../include/fdlibm.h"
#include <errno.h>

/* 0x003694a8 (24 B) arc cosine */
	double acos(double x)		/* wrapper acos */
{
	return __ieee754_acos(x);
}

// cc: 2.96 -O2 -g -G0 -fno-builtin -D_IEEE_LIBM -Inewlib/include
/* From newlib 1.10.0, libm/math/wf_pow.c (licence: COPYING.NEWLIB and the notice below). */
/* wf_pow.c -- float version of w_pow.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 */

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
 * wrapper powf(x,y) return x**y
 */

#include "../include/fdlibm.h"
#include <errno.h>

/* 0x003694f0 (24 B) x to the power y */
	float powf(float x, float y)	/* wrapper powf */
{
	return  __ieee754_powf(x,y);
}

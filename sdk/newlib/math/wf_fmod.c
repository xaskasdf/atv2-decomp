// cc: 2.96 -O2 -g -G0 -fno-builtin -D_IEEE_LIBM -Inewlib/include
/* From newlib 1.10.0, libm/math/wf_fmod.c (licence: COPYING.NEWLIB and the notice below). */
/* wf_fmod.c -- float version of w_fmod.c.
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
 * wrapper fmodf(x,y)
 */

#include "../include/fdlibm.h"
#include <errno.h>

/* 0x003694d8 (24 B) remainder of x / y */
	float fmodf(float x, float y)	/* wrapper fmodf */
{
	return __ieee754_fmodf(x,y);
}

// cc: 2.96 -O2 -g -G0 -DFINE_GRAINED_LIBRARIES -DFLOAT_BIT_ORDER_MISMATCH -DL_unpack_df
/* From fp-bit.c of GCC 2.96 (software floating point library).
   Copyright (C) 1994, 1995, 1996, 1997, 1998, 2000 Free Software Foundation, Inc.
   GNU General Public License, version 2 or later, with the permission to link the compiled
   file with other programs without restriction: the full notice is in fp-bit.h.
   Changed for the R5900 as the executable has it: no denormals; an infinity gets the
   largest exponent and fraction 1.0, for the conversion to float, which has no infinity. */
#include "fp-bit.h"

/* 0x003b4a98 (192 B) the parts of a double */
void
__unpack_d (FLO_union_type * src, fp_number_type * dst)
{
  fractype fraction;
  int exp;
  int sign;

  fraction = src->bits.fraction;
  exp = src->bits.exp;
  sign = src->bits.sign;

  dst->sign = sign;
  if (exp == 0)
    {
      /* a denormal counts as zero */
      dst->class = CLASS_ZERO;
    }
  else if (exp == EXPMAX)
    {
      /* Huge exponent*/
      dst->normal_exp = EXPBIAS;
      if (fraction == 0)
	{
	  /* Attached to a zero fraction - means infinity */
	  dst->class = CLASS_INFINITY;
	  dst->fraction.ll = IMPLICIT_1;
	}
      else
	{
	  /* Non zero fraction, means nan */
	  if (fraction & QUIET_NAN)
	    {
	      dst->class = CLASS_QNAN;
	    }
	  else
	    {
	      dst->class = CLASS_SNAN;
	    }
	  /* Keep the fraction part as the nan number */
	  dst->fraction.ll = fraction;
	}
    }
  else
    {
      /* Nothing strange about this number */
      dst->normal_exp = exp - EXPBIAS;
      dst->class = CLASS_NUMBER;
      dst->fraction.ll = (fraction << NGARDS) | IMPLICIT_1;
    }
}

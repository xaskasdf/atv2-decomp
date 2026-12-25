// cc: 2.96 -O2 -g -G0 -DFINE_GRAINED_LIBRARIES -DFLOAT_BIT_ORDER_MISMATCH -DFLOAT -DL_unpack_sf
/* From fp-bit.c of GCC 2.96 (software floating point library).
   Copyright (C) 1994, 1995, 1996, 1997, 1998, 2000 Free Software Foundation, Inc.
   GNU General Public License, version 2 or later, with the permission to link the compiled
   file with other programs without restriction: the full notice is in fp-bit.h.
   Changed for the R5900 as the executable has it: no infinity, NaN or denormals. */
#include "fp-bit.h"

/* 0x003b48f0 (96 B) the parts of a float */
void
__unpack_f (FLO_union_type * src, fp_number_type * dst)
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
  else
    {
      /* Nothing strange about this number */
      dst->normal_exp = exp - EXPBIAS;
      dst->class = CLASS_NUMBER;
      dst->fraction.ll = (fraction << NGARDS) | IMPLICIT_1;
    }
}

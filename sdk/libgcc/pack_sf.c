// cc: 2.96 -O2 -g -G0 -DFINE_GRAINED_LIBRARIES -DFLOAT_BIT_ORDER_MISMATCH -DFLOAT -DL_pack_sf
/* From fp-bit.c of GCC 2.96 (software floating point library).
   Copyright (C) 1994, 1995, 1996, 1997, 1998, 2000 Free Software Foundation, Inc.
   GNU General Public License, version 2 or later, with the permission to link the compiled
   file with other programs without restriction: the full notice is in fp-bit.h.
   Changed for the R5900 as the executable has it: no infinity, NaN or denormals (the
   largest exponent is a normal one), truncation instead of rounding. */
#include "fp-bit.h"

/* 0x003b4838 (184 B) a float from its parts */
SFtype
__pack_f (fp_number_type * src)
{
  FLO_union_type dst;
  fractype fraction = src->fraction.ll;
  int sign = src->sign;
  int exp = 0;

  if (iszero (src))
    {
      exp = 0;
      fraction = 0;
    }
  else if (fraction == 0)
    {
      exp = 0;
    }
  else if (src->normal_exp < NORMAL_EXPMIN)
    {
      /* Too small: there are no denormals, it becomes zero.  */
      exp = 0;
      fraction = 0;
    }
  else if (src->normal_exp > EXPBIAS + 1)
    {
      exp = EXPMAX;
      fraction = 0;
    }
  else if (src->normal_exp == EXPBIAS + 1 && fraction >= IMPLICIT_2)
    {
      exp = EXPMAX;
      fraction = 0;
    }
  else
    {
      exp = src->normal_exp + EXPBIAS;
      fraction >>= NGARDS;
    }

  dst.bits.fraction = fraction;
  dst.bits.exp = exp;
  dst.bits.sign = sign;
  return dst.value;
}

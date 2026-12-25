// cc: 2.96 -O2 -g -G0 -DFINE_GRAINED_LIBRARIES -DFLOAT_BIT_ORDER_MISMATCH -DFLOAT -DL_sf_to_df
/* From fp-bit.c of GCC 2.96 (software floating point library).
   Copyright (C) 1994, 1995, 1996, 1997, 1998, 2000 Free Software Foundation, Inc.
   GNU General Public License, version 2 or later, with the permission to link the compiled
   file with other programs without restriction: the full notice is in fp-bit.h.
   Changed for the R5900 as the executable has it: nothing. */
#include "fp-bit.h"

/* 0x003b4980 (64 B) (double) a */
DFtype
__extendsfdf2 (SFtype arg_a)
{
  fp_number_type in;
  FLO_union_type au;

  au.value = arg_a;
  unpack_d (&au, &in);

  return __make_dp (in.class, in.sign, in.normal_exp,
		    ((UDItype) in.fraction.ll) << F_D_BITOFF);
}

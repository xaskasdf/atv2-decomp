/* bit_string.h - GR_BitString (TU BitString.cpp, 0x1074c0-0x107fef), for
 * the curated TUs: a string of bits kept as big-endian words (the first
 * bit is the top one of the first word's first byte) - shifted, mirrored
 * and inverted in place - and a reader taking codes off one (Lzw.cpp).
 */
#ifndef CURATED_BIT_STRING_H
#define CURATED_BIT_STRING_H

#include "types.h"

/* GR_BitString (vtable 0x451c40 : GR_PixelString 0x451c60, all pure;
   0x28 B) */
typedef struct GR_BitString {
    s64         bits;               /* +0x00 the length (read as its low word) */
    void      **vptr;               /* +0x08 */
    u8          pad0c[4];
    u32        *data;               /* +0x10 */
    u32        *cur;                /* +0x14 the ctor's data */
    u8          mask;               /* +0x18 0x80 */
    u8          pad19[3];
    s32         field_1c;           /* +0x1c 0 */
    u32         fill;               /* +0x20 the bits shifted in: 0, or all set for a write */
    s32         borrowed;           /* +0x24 1: data is not deleted with it */
} GR_BitString;

/* vtable slots (byte offsets) */
#define BITS_SLOT_MIRROR_BYTES  0x08    /* (s32 *shift): the bytes' bits reversed */
#define BITS_SLOT_MIRROR        0x0c    /* the whole string reversed */
#define BITS_SLOT_SHIFT         0x10    /* (s32 n): < 0 toward the start, > 0 away */
#define BITS_SLOT_INVERT        0x14
#define BITS_SLOT_DTOR          0x18    /* (short flag) */

void  GR_BitString_ShiftLeft(GR_BitString *self, s32 n);                        /* 0x001074c0 */
void  GR_BitString_ShiftRight(GR_BitString *self, s32 n);                       /* 0x001075a0 */
void  GR_BitString_ShiftLeftBits(GR_BitString *self, s32 n);                    /* 0x00107680 */
void  GR_BitString_ShiftRightBits(GR_BitString *self, s32 n);                   /* 0x00107910 */
GR_BitString *GR_BitString_ctor(GR_BitString *self, u32 *data, u32 bits, int write); /* 0x00107bc0 */
GR_BitString *GR_BitString_dtor(GR_BitString *self, short flag);                /* 0x00107c80 */
void  GR_BitString_MirrorBytes(GR_BitString *self, s32 *shift);                 /* 0x00107d00 */
void  GR_BitString_Mirror(GR_BitString *self);                                  /* 0x00107dd0 */
void  GR_BitString_Shift(GR_BitString *self, s32 n);                            /* 0x00107e20 */
void  GR_BitString_Invert(GR_BitString *self);                                  /* 0x00107e80 */
u32   GR_BitString_Read(GR_BitString *self, s32 bits);                          /* 0x00107ee0 */

#endif /* CURATED_BIT_STRING_H */

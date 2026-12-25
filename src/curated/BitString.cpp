/* BitString.cpp - curated reconstruction of TU "BitString.cpp" (our name,
 * 0x1074c0-0x107fef, no asserts; class GR_BitString): the bit strings
 * (see curated/bit_string.h) - shifts by whole words and by bits, the
 * mirror and the inversion (its vtable slots) - and the reader Lzw.cpp
 * uses, whose position is kept in globals (one reader at a time). The
 * curated BaseObject.cpp ends before it; BlockAllocator.cpp follows at
 * 0x107ff0.
 *
 * The words are big-endian in memory: each one is byte-swapped to be
 * shifted and back (on the stack in the original, here Swap). It replaces
 * the legacy GR_BitString.cpp stub (whose entries are BaseObject.cpp's).
 * Checked against the disassembly.
 */
#include "curated/bit_string.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */

#define GR_BITSTRING_VTABLE     (GR_BitString_vtable)
#define GR_PIXELSTRING_VTABLE   ((void **)GR_PixelString_vtable)
#define BITS_FN(s, slot, T)     VIRTUAL_CALL((s), vptr, (slot), T)

/* each byte's bits reversed */
u8    g_reverseBits[256] = {                    /* 0x00404560 */
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0, 0x10, 0x90, 0x50, 0xd0,
    0x30, 0xb0, 0x70, 0xf0, 0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8, 0x04, 0x84, 0x44, 0xc4,
    0x24, 0xa4, 0x64, 0xe4, 0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec, 0x1c, 0x9c, 0x5c, 0xdc,
    0x3c, 0xbc, 0x7c, 0xfc, 0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2, 0x0a, 0x8a, 0x4a, 0xca,
    0x2a, 0xaa, 0x6a, 0xea, 0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6, 0x16, 0x96, 0x56, 0xd6,
    0x36, 0xb6, 0x76, 0xf6, 0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe, 0x01, 0x81, 0x41, 0xc1,
    0x21, 0xa1, 0x61, 0xe1, 0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9, 0x19, 0x99, 0x59, 0xd9,
    0x39, 0xb9, 0x79, 0xf9, 0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5, 0x0d, 0x8d, 0x4d, 0xcd,
    0x2d, 0xad, 0x6d, 0xed, 0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3, 0x13, 0x93, 0x53, 0xd3,
    0x33, 0xb3, 0x73, 0xf3, 0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb, 0x07, 0x87, 0x47, 0xc7,
    0x27, 0xa7, 0x67, 0xe7, 0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef, 0x1f, 0x9f, 0x5f, 0xdf,
    0x3f, 0xbf, 0x7f, 0xff,
};

/* the top n bits of a big-endian word set (as stored) */
u32   g_bitMaskHigh[33] = {                     /* 0x00404660 */
    0x00000000, 0x00000080, 0x000000c0, 0x000000e0, 0x000000f0, 0x000000f8,
    0x000000fc, 0x000000fe, 0x000000ff, 0x000080ff, 0x0000c0ff, 0x0000e0ff,
    0x0000f0ff, 0x0000f8ff, 0x0000fcff, 0x0000feff, 0x0000ffff, 0x0080ffff,
    0x00c0ffff, 0x00e0ffff, 0x00f0ffff, 0x00f8ffff, 0x00fcffff, 0x00feffff,
    0x00ffffff, 0x80ffffff, 0xc0ffffff, 0xe0ffffff, 0xf0ffffff, 0xf8ffffff,
    0xfcffffff, 0xfeffffff, 0xffffffff,
};

/* the low n bits set */
u32   g_bitMaskLow[33] = {                      /* 0x004046f0 */
    0x00000000, 0x00000001, 0x00000003, 0x00000007, 0x0000000f, 0x0000001f,
    0x0000003f, 0x0000007f, 0x000000ff, 0x000001ff, 0x000003ff, 0x000007ff,
    0x00000fff, 0x00001fff, 0x00003fff, 0x00007fff, 0x0000ffff, 0x0001ffff,
    0x0003ffff, 0x0007ffff, 0x000fffff, 0x001fffff, 0x003fffff, 0x007fffff,
    0x00ffffff, 0x01ffffff, 0x03ffffff, 0x07ffffff, 0x0fffffff, 0x1fffffff,
    0x3fffffff, 0x7fffffff, 0xffffffff,
};

/* the reader's position (GR_BitString_Read) */
u32  *g_bitReadPtr;                             /* 0x00461cc0 the word read from */
u32   g_bitReadWord;                            /* 0x00461cc8 it, swapped */
s32   g_bitReadPos;                             /* 0x00461cd0 its bits taken */

/* a big-endian word's value (and back) */
static inline u32 Swap(u32 w)
{
    return (w & 0xff000000) >> 24 | (w & 0x00ff0000) >> 8 | (w & 0x000000ff) << 24 | (w & 0x0000ff00) << 8;
}

/* a word's bytes reversed where it lies (the original goes through byte
   pointers: the word is in memory, a local one on the stack) */
#define SWAP_BYTES(x) \
    ((x) = ((u8 *)&(x))[0] << 24 | (((u8 *)&(x))[1] << 16 | (((u8 *)&(x))[3] | ((u8 *)&(x))[2] << 8)))

/* the string's whole words */
#define Words(self) (((s32)(self)->bits + 31) / 32)

/* 0x001074c0 (212 B) toward the start by n bits: whole words moved, the
   ones left at the end set to fill, then the bits */
void GR_BitString_ShiftLeft(GR_BitString *self, s32 n)
{
    u32 *dst, *src;
    s32 words, wn, k;

    if (!(n < 32)) {
        words = Words(self);
        wn = n / 32;
        n -= wn * 32;
        k = words - wn;
        if (k > 0) {
            dst = self->data;
            src = self->data + wn;
            do {
                *dst++ = *src++;
            } while (--k != 0);
            k = wn;
            do {
                *dst++ = self->fill;
            } while (--k != 0);
        } else {
            dst = self->data;
            do {
                *dst++ = self->fill;
            } while (--words != 0);
        }
    }
    if (n > 0)
        GR_BitString_ShiftLeftBits(self, n);
}

/* 0x001075a0 (216 B) away from the start by n bits */
void GR_BitString_ShiftRight(GR_BitString *self, s32 n)
{
    u32 *src, *dst;
    s32 words, k, wn;

    if (!(n < 32)) {
        words = Words(self);
        wn = n / 32;
        n -= wn * 32;
        k = words - wn;
        if (k > 0) {
            src = self->data + k;
            dst = self->data + words;
            do {
                *--dst = *--src;
            } while (--k != 0);
            k = wn;
            do {
                *--dst = self->fill;
            } while (--k != 0);
        } else {
            dst = self->data;
            do {
                *dst++ = self->fill;
            } while (--words != 0);
        }
    }
    if (n > 0)
        GR_BitString_ShiftRightBits(self, n);
}

/* 0x00107680 (656 B) toward the start by n (1 .. 31) bits: each word's
   top bits into the word before; fill into the last one's low bits */
void GR_BitString_ShiftLeftBits(GR_BitString *self, s32 n)
{
    u32 *prev;
    u32 *w;
    s32 count = Words(self);
    s32 rn;
    u32 tmp;

    prev = self->data;
    rn = 32 - n;

    count--;
    w = prev + 1;
    tmp = *prev;
    SWAP_BYTES(tmp);
    tmp = tmp << n;
    SWAP_BYTES(tmp);
    *prev = tmp;
    while (count != 0) {
        if (*w == 0L) {                         /* nothing to carry */
            prev++;
            w++;
        } else if (*w == 0xffffffffL) {
            *prev |= ~g_bitMaskHigh[rn];
            *w = g_bitMaskHigh[rn];
            prev++;
            w++;
        } else {
            SWAP_BYTES(*w);
            if ((tmp = *w >> rn) != 0L) {
                SWAP_BYTES(tmp);
                *prev |= tmp;
                prev++;
            } else {
                prev++;
            }
            *w = *w << n;
            if (*w != 0L)
                SWAP_BYTES(*w);
            w++;
        }
        count--;
    }
    if (self->fill == 0L)
        *prev &= g_bitMaskHigh[rn];
    else
        *prev |= ~g_bitMaskHigh[rn];
}

/* 0x00107910 (676 B) away from the start by n (1 .. 31) bits, from the
   last word back; fill into the first one's top bits */
void GR_BitString_ShiftRightBits(GR_BitString *self, s32 n)
{
    u32 *next;
    u32 *w;
    s32 count = Words(self);
    s32 rn;
    u32 tmp;

    next = self->data + count - 1;
    rn = 32 - n;
    count--;
    w = next - 1;
    tmp = *next;
    SWAP_BYTES(tmp);
    tmp = tmp >> n;
    SWAP_BYTES(tmp);
    *next = tmp;
    next++;
    w++;
    while (count != 0) {
        if (*--w == 0L) {
            next--;
        } else if (*w == 0xffffffffL) {
            next--;
            *next |= g_bitMaskHigh[n];
            *w = ~g_bitMaskHigh[n];
        } else {
            SWAP_BYTES(*w);
            if ((tmp = *w << rn) != 0L) {
                next--;
                SWAP_BYTES(tmp);
                *next |= tmp;
            } else {
                next--;
            }
            *w = *w >> n;
            if (*w != 0L)
                SWAP_BYTES(*w);
        }
        count--;
    }
    if (self->fill == 0L)
        *--next &= ~g_bitMaskHigh[n];
    else
        *--next |= g_bitMaskHigh[n];
}

/* 0x00107bc0 (180 B) bits of data (not deleted with it); write fills with
   set bits. The reader starts at data */
GR_BitString *GR_BitString_ctor(GR_BitString *self, u32 *data, u32 bits, int write)
{
    self->vptr = GR_PIXELSTRING_VTABLE;
    self->vptr = GR_BITSTRING_VTABLE;
    self->bits = (s64)bits;
    self->data = data;
    self->fill = write ? 0xffffffffL : 0;
    self->borrowed = 1;
    self->cur = data;
    self->mask = 0x80;
    self->field_1c = 0;
    g_bitReadPtr = data;
    g_bitReadPos = 0;
    g_bitReadWord = Swap(*data);
    return self;
}

/* 0x00107c80 (120 B) vtable slot 4 */
GR_BitString *GR_BitString_dtor(GR_BitString *self, short flag)
{
    if (self != NULL) {
        self->vptr = GR_BITSTRING_VTABLE;
        if (self->borrowed == 0 && self->data != NULL)
            Mem_Delete(self->data);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00107d00 (204 B) vtable slot 0: the bytes in reverse order, each one's
   bits reversed (the middle one of an odd count left; a single byte loops
   on, as the original); *shift the shift putting the string back at the
   start */
void GR_BitString_MirrorBytes(GR_BitString *self, s32 *shift)
{
    s32 pairs;
    u8 *b;
    u8 t;
    s32 bytes;
    u8 *a = (u8 *)self->data;

    if (a == NULL || self->bits == 0)
        return;
    bytes = ((s32)self->bits + 7) / 8;
    pairs = bytes / 2;
    b = a + bytes;
    do {
        b--;
        pairs--;
        t = g_reverseBits[*a];
        *a = g_reverseBits[*b];
        *b = t;
        a++;
    } while (pairs != 0);
    *shift = -((8 - (s32)self->bits % 8) % 8);
}

/* 0x00107dd0 (68 B) vtable slot 1 */
void GR_BitString_Mirror(GR_BitString *self)
{
    s32 shift;

    BITS_FN(self, BITS_SLOT_MIRROR_BYTES, void (*)(GR_BitString *, s32 *))(self, &shift);
    BITS_FN(self, BITS_SLOT_SHIFT, void (*)(GR_BitString *, s32))(self, shift);
}

/* 0x00107e20 (92 B) vtable slot 2 */
void GR_BitString_Shift(GR_BitString *self, s32 n)
{
    if (self->data == NULL || self->bits == 0)
        return;
    if (n < 0)
        GR_BitString_ShiftLeft(self, -n);
    else if (n > 0)
        GR_BitString_ShiftRight(self, n);
}

/* 0x00107e80 (96 B) vtable slot 3 */
void GR_BitString_Invert(GR_BitString *self)
{
    u32 *p = self->data;
    s32 words;

    if (p == NULL || self->bits == 0)
        return;
    words = Words(self);
    do {
        words--;
        *p = ~*p;
        p++;
    } while (words != 0);
}

/* 0x00107ee0 (268 B) the next bits (1 .. 32) of the string the last one
   made reads */
u32 GR_BitString_Read(GR_BitString *self, s32 bits)
{
    u32 v;
    s32 pos;

    g_bitReadPos += bits;
    if (!(g_bitReadPos < 32)) {
        g_bitReadPos -= 32;
        pos = g_bitReadPos;
        v = (g_bitReadWord << pos) & g_bitMaskLow[bits];
        g_bitReadPtr++;
        {
            u32 *dst = (u32 *)&g_bitReadWord;

            *dst = Swap(*g_bitReadPtr);
        }
        if (pos != 0)
            v |= g_bitReadWord >> (32 - pos);
    } else {
        return (g_bitReadWord >> (32 - g_bitReadPos)) & g_bitMaskLow[bits];
    }
    return v;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *GR_PixelString_typeinfo[2] = { "GR_PixelString", 0 };      /* 0x0041db18 */
void *GR_PixelString_vtable[5] = {            /* 0x00451c60 pure */
    (void *)GR_PixelString_typeinfo, 0, 0, 0, 0 };
static const void *GR_BitString_typeinfo_bases[] = {         /* 0x0041db20 */
    (void *)GR_PixelString_typeinfo, 0, 0, 0,
};
static const void *GR_BitString_typeinfo[2] = { "GR_BitString", GR_BitString_typeinfo_bases };        /* 0x0041db30 */
void *GR_BitString_vtable[] = {               /* 0x00451c40 */
    (void *)GR_BitString_typeinfo, 0, (void *)GR_BitString_MirrorBytes, (void *)GR_BitString_Mirror,
    (void *)GR_BitString_Shift, (void *)GR_BitString_Invert, (void *)GR_BitString_dtor,
};

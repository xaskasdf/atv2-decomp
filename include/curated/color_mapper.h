/* color_mapper.h - ColorMapper (TU ColorMapper.cpp, 0x2b8e60-0x2b93af):
 * a palette with its 16-bit forms and the inverse tables that map a 555
 * or 565 colour to its nearest entry; the sky cube's 8-bit faces are
 * reduced through it (Pixtrans).
 */
#ifndef CURATED_COLOR_MAPPER_H
#define CURATED_COLOR_MAPPER_H

#include "curated/game_object.h"        /* BaseObject */
#include "curated/vtables.h"

/* ColorMapper (vtable 0x45d990 : BaseObject, 0x18b18 B) */
typedef struct ColorMapper {
    BaseObject  base;               /* +0x00 */
    s32         first;              /* +0x10 the first entry used */
    s32         count;              /* +0x14 the entries (magenta added after them when
                                       short of 256: the key) */
    u8          palette[256][3];    /* +0x18 RGB */
    u16         palette555[256];    /* +0x318 */
    u16         palette565[256];    /* +0x518 */
    u8          inverse[0x8000];    /* +0x718 a 555 colour's entry */
    u8          inverse565[0x10000]; /* +0x8718 a 565 colour's entry */
    u8          pad18718[0x400];
} ColorMapper;

#define COLORMAPPER_VTABLE      (ColorMapper_vtable)

void  ColorMapper_Make16(ColorMapper *self);                                    /* 0x002b8e60 */
ColorMapper *ColorMapper_ctor(ColorMapper *self, s64 file);                     /* 0x002b8ef0 */
ColorMapper *ColorMapper_dtor(ColorMapper *self, short flag);                   /* 0x002b9300 */
u8   *ColorMapper_Palette(ColorMapper *self);                                   /* 0x002b9380 */
u8   *ColorMapper_Inverse(ColorMapper *self);                                   /* 0x002b9390 */
u8   *ColorMapper_Inverse565(ColorMapper *self);                                /* 0x002b93a0 */

#endif /* CURATED_COLOR_MAPPER_H */

/* pixtrans.h - curated: the pixel conversions of Pixtrans.cpp
 * (0x147b40-0x14d90f) that other TUs call, and the colour mapper they
 * take for 8-bit images.
 *
 * Layouts are named by their decimal codes: 8 (8-bit palette), 555, 565,
 * 1555, 4444 (ARGB), 888, 8888. Pitches are in pixels.
 */
#ifndef CURATED_PIXTRANS_H
#define CURATED_PIXTRANS_H

#include "types.h"
#include "curated/color_mapper.h"

/* the colour mapper: curated/color_mapper.h */

/* 0x00149110 8-bit shrunk by the whole factor srcPitch / width */
int Pixtrans_Shrink8(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                     s32 srcPitch);

/* 0x0014d3c0 an image of layout halved levels times (8-bit through the
 * mapper, 555 and 565 with the halving flags) */
int Pixtrans_Reduce(void *dst, const void *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, s32 levels, s32 layout, ColorMapper *mapper, u32 flags);

/* 0x0014d490 an image converted from srcLayout to dstLayout (0 for a pair
 * not handled); the last argument is not read */
int Pixtrans_Convert(void *dst, const void *src, s32 width, s32 height, s32 dstPitch,
                     s32 srcPitch, s32 dstLayout, s32 srcLayout, s32 dither,
                     ColorMapper *mapper, s32 alphaRef, u32 key, s32 unused);

#endif

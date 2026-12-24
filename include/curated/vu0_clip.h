/* vu0_clip.h - the VU0 box clip tests (Vu0Clip.cpp, 0x1001e0-0x1004cf):
 * a box, center +- half, put through a matrix and clipped against w. */
#ifndef CURATED_VU0_CLIP_H
#define CURATED_VU0_CLIP_H

#include "curated/psx_render.h"         /* Vec4 */

s32   Vu0_BoxOutside(const Vec4 *m, const Vec4 *center, const Vec4 *half);     /* 0x001001e0 */
s32   Vu0_BoxClip(const Vec4 *m, const Vec4 *center, const Vec4 *half, s32 *any); /* 0x00100360 */

#endif /* CURATED_VU0_CLIP_H */

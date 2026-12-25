/* Vu0Clip.cpp - curated reconstruction of the two VU0 box clip tests
 * between crt0 and MemoryPoolManager.cpp (0x1001e0-0x1004cf; our name -
 * the original was likely an assembly file): a box's eight corners,
 * center +- half, put through a matrix and clipped against their own w.
 * The steps are vu0_ops.h's VU0_BOX_ operations. AgeManager and a
 * game-layer TU (0x1b1d48) call them.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0_clip.h"
#include "curated/vu0.h"
#include "curated/v4.h"
#include "curated/vu0_ops.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461750 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461760 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00461770 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00461780 (not used) */

/* 0x001001e0 (384 B) the box is wholly outside one clip plane: the eight
   corners (w the center's) by m, their flags ANDed - stopping when none
   is left */
s32 Vu0_BoxOutside(const Vec4 *m, const Vec4 *center, const Vec4 *half)
{
    VU0_BOX_WALK(w)
    s32 all;

    VU0_BOX_LOAD(w, m, center, half);
    VU0_BOX_ALL_PLANES(all);
    VU0_BOX_FIRST_CORNER(w);
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_ADD_X);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_ADD_Z);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_SUB_X);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_ADD_Y);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_ADD_X);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_SUB_Z);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_NEXT(w, all, VU0_BOX_SUB_X);
    if (all == 0)
        goto done;
    VU0_BOX_CLIP_LAST(w, all);
    if (all == 0)
        goto done;
    VU0_BOX_TRUE(all);
done:
    return all;
}

/* 0x00100360 (360 B) the same for all eight corners (as points: m's
   translation added): nonzero when wholly outside one plane; the planes
   any corner is outside of in *any */
s32 Vu0_BoxClip(const Vec4 *m, const Vec4 *center, const Vec4 *half, s32 *any)
{
    VU0_BOX_WALK(w)
    s32 all;

    VU0_BOX_LOAD_POINTS(w, m, center, half, VU0_BOX_ADD_X);
    VU0_BOX_CLIP_1ST(w, VU0_BOX_ADD_Z);
    VU0_BOX_CLIP_2ND(w, all, VU0_BOX_SUB_X);
    VU0_BOX_CLIP_NTH(w, all, VU0_BOX_ADD_Y);
    VU0_BOX_CLIP_NTH(w, all, VU0_BOX_ADD_X);
    VU0_BOX_CLIP_NTH(w, all, VU0_BOX_SUB_Z);
    VU0_BOX_CLIP_NTH(w, all, VU0_BOX_SUB_X);
    VU0_BOX_CLIP_7TH(w, all);
    VU0_BOX_CLIP_8TH(w, all);
    VU0_BOX_STORE_ANY(w, any);
    return all;
}

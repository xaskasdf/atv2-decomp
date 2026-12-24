/* Vu0Clip.cpp - curated reconstruction of the two VU0 box clip tests
 * between crt0 and MemoryPoolManager.cpp (0x1001e0-0x1004cf; our name -
 * hand-scheduled VU0 code, likely an assembly file): a box's eight
 * corners, center +- half, put through a matrix and VCLIPped against
 * their own w. The VCLIP flags are written out as C. AgeManager and a
 * game-layer TU (0x1b1d48) call them.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0_clip.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461750 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461760 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00461770 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00461780 (not used) */

extern float fabsf(float x);                                                    /* abs.s */

#ifndef __MWERKS__        /* the C versions' helpers (the asm ones need none) */
/* VCLIPw.xyz: p outside its w on +x, -x, +y, -y, +z, -z (bits 0 .. 5) */
static inline u32 Vu0_ClipFlags(const Vec4 *p)
{
    float w = FABSF(p->w);
    u32 f = 0;

    if (p->x > w)
        f |= 0x01;
    if (p->x < -w)
        f |= 0x02;
    if (p->y > w)
        f |= 0x04;
    if (p->y < -w)
        f |= 0x08;
    if (p->z > w)
        f |= 0x10;
    if (p->z < -w)
        f |= 0x20;
    return f;
}

/* the box's corners in the order the tests walk them: from center - half,
   stepping 2 half along x, z, -x, y, x, -z, -x */
static inline void Vu0_Corners(Vec4 *c, const Vec4 *center, const Vec4 *half)
{
    static const s8 s_steps[7][3] = {
        { 1, 0, 0 }, { 0, 0, 1 }, { -1, 0, 0 }, { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, -1 }, { -1, 0, 0 },
    };
    Vec4 p, d;
    s32 i;

    p.x = center->x - half->x;
    p.y = center->y - half->y;
    p.z = center->z - half->z;
    p.w = center->w;
    d.x = half->x + half->x;
    d.y = half->y + half->y;
    d.z = half->z + half->z;
    c[0] = p;
    for (i = 0; i < 7; i++) {
        p.x += s_steps[i][0] * d.x;
        p.y += s_steps[i][1] * d.y;
        p.z += s_steps[i][2] * d.z;
        c[i + 1] = p;
    }
}
#endif

/* 0x001001e0 (384 B) the box is wholly outside one clip plane: the eight
   corners (w the center's) by m, their flags ANDed - stopping when none
   is left */
#ifdef __MWERKS__
asm s32 Vu0_BoxOutside(const Vec4 *m, const Vec4 *center, const Vec4 *half)
{
    .set noreorder
    lqc2 vf4, 0(a0)
    lqc2 vf5, 16(a0)
    lqc2 vf6, 32(a0)
    lqc2 vf7, 48(a0)
    lqc2 vf8, 0(a1)
    lqc2 vf9, 0(a2)
    addi v0, zero, 63
    vsub.xyz vf8, vf8, vf9
    vadd.xyz vf9, vf9, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    vclipw.xyz vf10, vf10w
    vadd.x vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vadd.z vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vsub.x vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vadd.y vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vadd.x vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vsub.z vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vsub.x vf8, vf8, vf9
    vmulax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddaz.wxyz ACC, vf6, vf8z
    vmaddw.wxyz vf10, vf7, vf8w
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    vclipw.xyz vf10, vf10w
    vnop
    vnop
    vnop
    vnop
    vnop
    cfc2.ni t0, vi18
    and v0, v0, t0
    beqz v0, L100358
    nop
    addi v0, zero, 1
L100358:
    jr ra
    nop
    .set reorder
}
#else
s32 Vu0_BoxOutside(const Vec4 *m, const Vec4 *center, const Vec4 *half)
{
    Vec4 c[8], p;
    u32 all = 0x3f;
    s32 i;

    Vu0_Corners(c, center, half);
    for (i = 0; i < 8; i++) {
        p.x = ((m[0].x * c[i].x + m[1].x * c[i].y) + m[2].x * c[i].z) + m[3].x * c[i].w;
        p.y = ((m[0].y * c[i].x + m[1].y * c[i].y) + m[2].y * c[i].z) + m[3].y * c[i].w;
        p.z = ((m[0].z * c[i].x + m[1].z * c[i].y) + m[2].z * c[i].z) + m[3].z * c[i].w;
        p.w = ((m[0].w * c[i].x + m[1].w * c[i].y) + m[2].w * c[i].z) + m[3].w * c[i].w;
        all &= Vu0_ClipFlags(&p);
        if (all == 0)
            return 0;
    }
    return 1;
}
#endif

/* 0x00100360 (360 B) the same for all eight corners (as points: m's
   translation added): nonzero when wholly outside one plane; the planes
   any corner is outside of in *any */
#ifdef __MWERKS__
asm s32 Vu0_BoxClip(const Vec4 *m, const Vec4 *center, const Vec4 *half, s32 *any)
{
    .set noreorder
    lqc2 vf8, 0(a1)
    lqc2 vf9, 0(a2)
    lqc2 vf7, 48(a0)
    vsub.xyz vf8, vf8, vf9
    vadd.xyz vf9, vf9, vf9
    lqc2 vf4, 0(a0)
    lqc2 vf5, 16(a0)
    lqc2 vf6, 32(a0)
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    vnop
    vadd.x vf8, vf8, vf9
    vnop
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t3, vi18
    vadd.z vf8, vf8, vf9
    vnop
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t2, vi18
    vsub.x vf8, vf8, vf9
    and v0, t3, t2
    or t1, t3, t2
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t2, vi18
    vadd.y vf8, vf8, vf9
    and v0, v0, t2
    or t1, t1, t2
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t2, vi18
    vadd.x vf8, vf8, vf9
    and v0, v0, t2
    or t1, t1, t2
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t2, vi18
    vsub.z vf8, vf8, vf9
    and v0, v0, t2
    or t1, t1, t2
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t2, vi18
    vsub.x vf8, vf8, vf9
    and v0, v0, t2
    or t1, t1, t2
    vclipw.xyz vf10, vf10w
    vaddax.wxyz ACC, vf7, vf0x
    vmaddax.wxyz ACC, vf4, vf8x
    vmadday.wxyz ACC, vf5, vf8y
    vmaddz.wxyz vf10, vf6, vf8z
    cfc2.ni t2, vi18
    and v0, v0, t2
    or t1, t1, t2
    vclipw.xyz vf10, vf10w
    vnop
    vnop
    vnop
    vnop
    cfc2.ni t2, vi18
    addi t3, zero, 1
    and v0, v0, t2
    or t1, t1, t2
    andi v0, v0, 0x3f
    andi t1, t1, 0x3f
    movn v0, t3, v0
    jr ra
    sw t1, 0(a3)
    .set reorder
}
#else
s32 Vu0_BoxClip(const Vec4 *m, const Vec4 *center, const Vec4 *half, s32 *any)
{
    Vec4 c[8], p;
    u32 all = 0xffffffff, some = 0, f;
    s32 i;

    Vu0_Corners(c, center, half);
    for (i = 0; i < 8; i++) {
        p.x = m[3].x + ((m[0].x * c[i].x + m[1].x * c[i].y) + m[2].x * c[i].z);
        p.y = m[3].y + ((m[0].y * c[i].x + m[1].y * c[i].y) + m[2].y * c[i].z);
        p.z = m[3].z + ((m[0].z * c[i].x + m[1].z * c[i].y) + m[2].z * c[i].z);
        p.w = m[3].w + ((m[0].w * c[i].x + m[1].w * c[i].y) + m[2].w * c[i].z);
        f = Vu0_ClipFlags(&p);
        all &= f;
        some |= f;
    }
    *any = (s32)(some & 0x3f);
    return (all & 0x3f) != 0 ? 1 : 0;
}
#endif

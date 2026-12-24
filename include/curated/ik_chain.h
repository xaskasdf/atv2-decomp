/* ik_chain.h - IKChain (TU IKChain.cpp, our name: assert-less,
 * 0x2b7070-0x2b8e5f; its profiler section "IK Solution"): a two-bone
 * chain (root, mid, end) bent to put its end on a target - about a hinge
 * axis of the mid node (the arms' elbows), or freely in the bones' plane;
 * the root then turned at the target. The first person arms reach their
 * grips with it; a character's attachments are such chains.
 */
#ifndef CURATED_IK_CHAIN_H
#define CURATED_IK_CHAIN_H

#include "curated/soultree.h"           /* SoultreeNode, Vec4 */

/* IKChain (0x60 B) */
typedef struct IKChain {
    SoultreeNode *root;             /* +0x00 the shoulder */
    SoultreeNode *mid;              /* +0x04 the elbow */
    SoultreeNode *end;              /* +0x08 the hand */
    u8          pad0c[4];
    s32         hinge;              /* +0x10 bent about axis (1 from the ctor; 0 free) */
    float       lenSum;             /* +0x14 the bones' lengths squared, summed (a² + b²) */
    float       inv2ab;             /* +0x18 1 / 2ab */
    float       hingeLenSum;        /* +0x1c the same in the plane across axis (with the
                                       offset along it) */
    float       hingeInv2ab;        /* +0x20 */
    float       cosRest;            /* +0x24 the bones' angle in that plane at the ctor */
    float       sinRest;            /* +0x28 */
    float       angleRest;          /* +0x2c its angle, signed by the axis */
    Vec4        midPos;             /* +0x30 the mid node's local position */
    s32         debug;              /* +0x40 timed and printed on the debug console */
    u8          pad44[0xc];
    Vec4        axis;               /* +0x50 the hinge, in the mid node's frame */
} IKChain;

IKChain *IKChain_ctor(IKChain *self, SoultreeNode *root, SoultreeNode *mid, SoultreeNode *end,
                      const Vec4 *axis);                                        /* 0x002b7070 */
void  IKChain_Solve(IKChain *self, const Vec4 *target);                         /* 0x002b7a60 */
void  IKChain_SolveFree(IKChain *self, Vec4 t);                                /* 0x002b8450 */
void  IKChain_Reach(IKChain *self, SoultreeNode *target);                       /* 0x002b8dd0 */

#endif /* CURATED_IK_CHAIN_H */

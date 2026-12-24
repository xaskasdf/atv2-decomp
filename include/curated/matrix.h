/* matrix.h - the 4x4 matrix helpers (TU Matrix.cpp, 0x325770-0x325f0f;
 * our name), for the curated TUs: the inverse by the adjoint, a turn
 * about z, the view from a position and three axes, the frustum and the
 * perspective projections. Row vectors: a point is multiplied as p M.
 */
#ifndef CURATED_MATRIX_H
#define CURATED_MATRIX_H

#include "curated/collision_object.h"  /* Vec4 */

float Mat4_Det3(const Vec4 *m);                                                 /* 0x00325770 */
void  Mat4_Adjoint(Vec4 *out, const Vec4 *m, s32 transpose);                   /* 0x003257d0 */
int   Mat4_Invert(Vec4 *dst, const Vec4 *src);                                  /* 0x00325ac0 */
void  Mat_RotationZ(Vec4 *m, float angle);                                      /* 0x00325b90 */
void  Mat_View(Vec4 *m, const Vec4 *pos, const Vec4 *x, const Vec4 *y,
               const Vec4 *z);                                                  /* 0x00325c10 */
void  Mat_Frustum(float l, float r, float b, float t, float n, float f, Vec4 *out,
                  s32 zeroToOne);                                               /* 0x00325d50 */
void  Mat_Perspective(Vec4 *m, int flag, float fov, float aspect, float zNear,
                      float zFar);                                              /* 0x00325e80 */

#endif /* CURATED_MATRIX_H */

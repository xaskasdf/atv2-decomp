/* quat_matrix.h - a quaternion's rotation as a 4x4 matrix returned by value.
 *
 * The original builds the matrix in the function's local, copies it into
 * the return temporary (the compiler's struct copy) and assigns that to the
 * caller's matrix through the class's assignment (the VU0 copy): three
 * matrices on the caller's frame - the named one, the temporary and, last,
 * the function's local.
 *
 * Needs Quat (physics_object.h), Vec4 and the VU0 macros (vu0.h) first.
 */
#ifndef CURATED_QUAT_MATRIX_H
#define CURATED_QUAT_MATRIX_H

#ifdef __cplusplus
/* a 4x4 matrix as a value (its assignment a VU0 copy) */
struct QuatMatrix {
    Vec4 r[4];

    QuatMatrix &operator=(const QuatMatrix &o) { VU0_MATCOPY(r, o.r); return *this; }
};

/* q's rotation as a matrix, row 3 (0, 0, 0, 1) (inlined) */
static inline QuatMatrix Quat_ToMatrix(const Quat *q)
{
    QuatMatrix m;
    float two = 2.0f;
    float x2 = q->x * two, y2 = q->y * two, z2 = q->z * two;
    float wx = q->w * x2;
    float wy = q->w * y2;
    float wz = q->w * z2;
    float xy = q->x * y2;
    float xz = q->x * z2;
    float xx = q->x * x2;
    float yz = q->y * z2;
    float yy = q->y * y2;
    float zz = q->z * z2;

    m.r[0].x = 1.0f - (yy + zz);
    m.r[0].y = xy + wz;
    m.r[0].z = xz - wy;
    m.r[0].w = 0.0f;
    m.r[1].x = xy - wz;
    m.r[1].y = 1.0f - (xx + zz);
    m.r[1].z = yz + wx;
    m.r[1].w = 0.0f;
    m.r[2].x = xz + wy;
    m.r[2].y = yz - wx;
    m.r[2].z = 1.0f - (xx + yy);
    m.r[2].w = 0.0f;
    m.r[3].x = 0.0f;
    m.r[3].y = 0.0f;
    m.r[3].z = 0.0f;
    m.r[3].w = 1.0f;
    return m;
}
#endif

#endif /* CURATED_QUAT_MATRIX_H */

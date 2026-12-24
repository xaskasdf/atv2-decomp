/* vec4_make.h - the original's vector temporaries.
 *
 * Where the original builds a vector into a stack temporary and then
 * copies it (lq/sq, Vec4's operator=) into a local, it wrote a constructor
 * expression: a temporary of a class derived from Vec4. MWCC places such a
 * temporary after its own temporaries, as the original's are; a named
 * block local (Vec4 t; VEC4_SET(&t, ..); v = t;) lands before them.
 *
 * Needs Vec4 and VEC4_SET (game_object.h) included first.
 */
#ifndef CURATED_VEC4_MAKE_H
#define CURATED_VEC4_MAKE_H

#ifdef __cplusplus
/* a vector made from its four components, as a temporary */
struct Vec4Make : Vec4 {
    Vec4Make(float x, float y, float z, float w) { VEC4_SET(this, x, y, z, w); }
};

/* a vector's x, y and z scaled by k, w 1, as a temporary */
struct Vec4Scaled : Vec4 {
    Vec4Scaled(const Vec4 &v, float k) { VEC4_SET(this, k * v.x, k * v.y, k * v.z, 1.0f); }
};

/* a - b (x, y, z), w 1, as a temporary */
struct Vec4Diff : Vec4 {
    Vec4Diff(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x - b.x, a.y - b.y, a.z - b.z, 1.0f); }
};

/* a + b (x, y, z), w 1, as a temporary */
struct Vec4Sum : Vec4 {
    Vec4Sum(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x + b.x, a.y + b.y, a.z + b.z, 1.0f); }
};

/* the same built member by member (each store before the next read: the
   original's where a and b are behind pointers that may alias it) */
struct Vec4DiffM : Vec4 {
    Vec4DiffM(const Vec4 &a, const Vec4 &b) { x = a.x - b.x; y = a.y - b.y; z = a.z - b.z; w = 1.0f; }
};
struct Vec4SumM : Vec4 {
    Vec4SumM(const Vec4 &a, const Vec4 &b) { x = a.x + b.x; y = a.y + b.y; z = a.z + b.z; w = 1.0f; }
};
struct Vec4ScaledM : Vec4 {
    Vec4ScaledM(const Vec4 &v, float k) { x = k * v.x; y = k * v.y; z = k * v.z; w = 1.0f; }
};
#endif

#endif

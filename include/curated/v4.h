/* v4.h - the original's vector class.
 *
 * The shipped code builds its vectors with a C++ class: a default
 * constructor (0, 0, 0, 1 through VU0), a copy constructor (one quadword
 * copy), setters around the VU0 sequences, and functions and operators
 * that return the class by value. From such source MWCC leaves, for each
 * call, the function's local `r`, a copy of it in the return temporary
 * and - when the result initializes a named local - a second copy there
 * (`lq` once, `sq` twice); the stack comes out as named locals, return
 * temporaries (in statement order, the outer call first), constructor
 * temporaries and last the functions' own locals. Writing the same
 * expressions with this class reproduces the original's copies and frame.
 *
 * V4 derives from Vec4 so that the curated structs keep their fields:
 * cast the lvalue (`*(V4 *)&self->dir = V4_Normalized(...)`) so that the
 * assignment is between vectors of the class (assigning to a plain Vec4
 * reads the temporary back through a pointer). The VU0 sequences are
 * member setters: an explicit `&r` in the returning function would keep
 * the address in a register for the copy.
 *
 * Needs Vec4 and VEC4_SET (game_object.h) and the VU0 macros (vu0.h)
 * included first.
 */
#ifndef CURATED_V4_H
#define CURATED_V4_H

#ifdef __cplusplus
/* (for V4M: the tag of the constructor that leaves the vector unset) */
enum V4Unset { V4_UNSET };

struct V4 : Vec4 {
    V4() { VU0_SET_DEFAULT(this); }
    V4(V4Unset) { }
    V4(const V4 &o) { *(Vec4 *)this = o; }
    V4(float x_, float y_, float z_, float w_) { VEC4_SET(this, x_, y_, z_, w_); }
    void SetNormalized(const V4 &v) { VU0_NORMALIZE(this, &v); }
    void SetCross(const V4 &a, const V4 &b) { VU0_CROSS(this, &a, &b); }
    void SetCross2(const V4 &a, const V4 &b) { VU0_CROSS2(this, &a, &b); }
};

/* a V4 whose default constructor stores vf0 through a memory operand. The
   store's address is then its own short-lived register, and a later `&v`
   (the result of a VU0 sequence run on it in place) is a new register
   node, the newest one: `V4M t; t.SetCross(a, b);` takes a, b and then t,
   where V4 keeps t's register from the constructor (the oldest). The
   original has this shape for vectors default-constructed in a function's
   own body and worked on in place; the `r` locals of the by-value
   functions below keep the plain V4 (SpringCollisionModel_ApplyForce,
   QuadzillaCameraWreck_GetView against MarkerLights_SetTarget) */
struct V4M : V4 {
    V4M() : V4(V4_UNSET) { __asm__ __volatile__("sqc2 $vf0, %0\n" : "=m"(*(Vec4 *)this)); }
};

/* a V4 whose default constructor holds the store of vf0 itself, one inline
   level less than V4()'s: the address operand is then numbered with the
   function's other first-level asm operands, not after them all, and it is
   no optimizer temporary (V4() converts `this` for VU0_SetDefault). For
   vectors the original colours in the order of their first use
   (DynamicRayCollisionObject_GetBounds, BBT_CapsuleWalk's edges) */
struct V4D : V4 {
    V4D() : V4(V4_UNSET) { __asm__ __volatile__("sqc2 $vf0, 0(%0)\n" : : "r"(this) : "memory"); }
    V4D &operator=(const V4 &o) { *(Vec4 *)this = o; return *this; }
};

/* a matrix row's x, y and z as a vector (inlined) */
static inline V4 V4_Row(const Vec4 *row)
{
    V4 r;

    r.x = row->x;
    r.y = row->y;
    r.z = row->z;
    return r;
}

/* v / |v| (inlined) */
static inline V4 V4_Normalized(const V4 &v)
{
    V4 r;

    r.SetNormalized(v);
    return r;
}

/* a x b, the VU0_CROSS sequence (inlined) */
static inline V4 V4_Cross(const V4 &a, const V4 &b)
{
    V4 r;

    r.SetCross(a, b);
    return r;
}

/* a x b, the VU0_CROSS2 sequence (inlined) */
static inline V4 V4_Cross2(const V4 &a, const V4 &b)
{
    V4 r;

    r.SetCross2(a, b);
    return r;
}

static inline V4 operator-(const V4 &v)
{
    return V4(-v.x, -v.y, -v.z, 1.0f);
}

static inline V4 operator+(const V4 &a, const V4 &b)
{
    return V4(a.x + b.x, a.y + b.y, a.z + b.z, 1.0f);
}

static inline V4 operator-(const V4 &a, const V4 &b)
{
    return V4(a.x - b.x, a.y - b.y, a.z - b.z, 1.0f);
}

static inline V4 operator*(const V4 &v, float k)
{
    return V4(k * v.x, k * v.y, k * v.z, 1.0f);
}

/* (the reciprocal in a local, then v's members first: `/ 2.0f` is the
   original's `mul.s x, 0.5` with the constant in the last register) */
static inline V4 operator/(const V4 &v, float k)
{
    float inv = 1.0f / k;

    return V4(v.x * inv, v.y * inv, v.z * inv, 1.0f);
}
#endif

#endif

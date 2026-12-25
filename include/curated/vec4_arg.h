/* included right after each definition of Vec4 */
#ifndef CURATED_VEC4_ARG_H
#define CURATED_VEC4_ARG_H

/* a vector parameter passed by value: 16-byte aligned, as the original's
   vector class, so MWCC passes the address and the callee copies the 128 bits
   (`addiu v1,sp,N; lq v0,0(a1); sq v0,0(v1)`). A plain 4-byte aligned Vec4 by
   value is copied by words. VEC4_ARG(p) passes the vector at p. */
#ifdef __cplusplus
struct Vec4Arg : Vec4 { } __attribute__((aligned(16)));
#define VEC4_ARG(p)     (*(const Vec4Arg *)(p))
#endif

#endif

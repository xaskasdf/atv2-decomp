/* car_procedural.h - CarProcedural (TU CarProcedural.cpp, 0x11b650-0x11e02f),
 * for the curated TUs.
 *
 * A CarProcedural is a vehicle driven along a recorded path instead of by
 * its physics: a PhysicsAnimatedBody (game layer, 0x2dacc0) whose model
 * follows a Hermite spline through the path's keys (a ".vue" text export
 * or its binary ".cpb" form, shared between the cars reading the same
 * file), sits on the ground (the terrain, or a ray cast down through the
 * collision meshes), leans to the ground's normal, spins its wheels by
 * the distance covered and steers its front wheels toward the path ahead.
 */
#ifndef CURATED_CAR_PROCEDURAL_H
#define CURATED_CAR_PROCEDURAL_H

#include "curated/soultree.h"           /* SoultreeNode, PhysicsRigidBody, CollisionObject */

/* a key of the path (0x20 B; CarPathKey_ctor) */
typedef struct CarPathKey {
    float       time;               /* +0x00 its frame */
    float       length;             /* +0x04 the spline's length to the next key */
    u8          pad8[8];
    Vec4        pos;                /* +0x10 */
} CarPathKey;

/* a path (0x18 B), shared: the file's owner (DataAccess_SetOwner) */
typedef struct CarPath {
    s32         count;              /* +0x00 keys */
    s32         refs;               /* +0x04 the cars using it */
    CarPathKey *keys;               /* +0x08 new[] */
    float       time;               /* +0x0c along it (seconds, wrapping) */
    float       groundY;            /* +0x10 the ground's height at the last Tick */
    float       rate;               /* +0x14 1 / the last Tick's dt */
} CarPath;

/* CarProcedural (vtable 0x451d30 : PhysicsAnimatedBody : PhysicsBody,
   0x540 B). Its PhysicsBody part is PhysicsRigidBody's first 0x2b0 bytes
   (CP_BODY); PhysicsAnimatedBody's fields (to +0x330) are not named */
typedef struct CarProcedural {
    GameObject  base;               /* +0x000 */
    u8          pad30[0x300];       /* PhysicsBody's (CP_BODY), PhysicsAnimatedBody's */
    char        name[0x100];        /* +0x330 the model's */
    SoultreeNode *model;            /* +0x430 a PSXRenderableObject (child) */
    s32         pathLoaded;         /* +0x434 */
    CollisionObject *ray;           /* +0x438 RayCollisionObject: down to the ground */
    CollisionObject *mesh;          /* +0x43c SoultreeCollisionObject (the ".col") */
    CollisionObject *rayMesh;       /* +0x440 RayCollisionObject ("<col>m.col"), or NULL */
    CarPath    *path;               /* +0x444 */
    u8          pad448[8];
    Vec4        field_450;          /* +0x450 */
    Vec4        prevPos;            /* +0x460 the path's position at the last Tick */
    Vec4        pos;                /* +0x470 at this one */
    Vec4        offset;             /* +0x480 added to the path's x, z */
    Vec4        dir;                /* +0x490 forward, smoothed */
    Vec4        up;                 /* +0x4a0 smoothed toward the ground's normal */
    Vec4        field_4b0;          /* +0x4b0 */
    Vec4        field_4c0;          /* +0x4c0 */
    s32         keepHeight;         /* +0x4d0 the orientation from dir and the normal; the
                                       height frozen once it stops changing */
    s32         heightFrozen;       /* +0x4d4 */
    s32         turnWheels;         /* +0x4d8 the front wheels steer (1) */
    s32         initialized;        /* +0x4dc the first Tick's set-up done */
    s32         field_4e0;          /* +0x4e0 */
    s32         fixedDir;           /* +0x4e4 dir and up not smoothed */
    s32         castRay;            /* +0x4e8 the ground also found by the ray (1) */
    u32         wheelCount;         /* +0x4ec 0 to 6 */
    u32         cursor;             /* +0x4f0 the key at or before the time looked up last */
    s32         field_4f4;          /* +0x4f4 */
    float       duration;           /* +0x4f8 frames per second of the path (120) */
    float       invDuration;        /* +0x4fc */
    float       field_500;          /* +0x500 */
    float       field_504;          /* +0x504 */
    float       field_508;          /* +0x508 */
    float       invWheelRadius;     /* +0x50c 1 / the first wheel's half height */
    float       rayHeight;          /* +0x510 the ray's reach above and below (5) */
    float       wheelAngle;         /* +0x514 radians, wrapping */
    float       steer;              /* +0x518 the front wheels', within +-30 degrees */
    float       wheelbase;          /* +0x51c the front wheels' z */
    float       lag;                /* +0x520 > 0: the path followed this far behind */
    float       field_524;          /* +0x524 */
    float       dirSmoothing;       /* +0x528 the old dir's share (0.5) */
    float       upSmoothing;        /* +0x52c the old up's share (0.2) */
    float       lastGroundY;        /* +0x530 -FLT_MAX */
    struct Terrain *terrain;        /* +0x534 */
    SoultreeNode **wheels;          /* +0x538 Mem_Alloc'd: TireFrontL, TireFrontR,
                                       TireBackL, TireBackR, TireMidL, TireMidR */
    u8          pad53c[4];
} CarProcedural;

#define CP_BODY(c)              ((PhysicsRigidBody *)(c))   /* its PhysicsBody fields */

/* CarProcedural's own vtable slots (byte offsets; PhysicsBody's to 0xc0) */
#define CP_SLOT_CREATE          0xc4    /* 47 */
#define CP_SLOT_SET_TIME        0xc8    /* 48 (float time, s32 fixedDir) */
#define CP_SLOT_LOAD_PATH       0xcc    /* 49 (char *file, const char *name) */
#define CP_SLOT_READ_PATH       0xd0    /* 50 (s64 file) */
#define CP_SLOT_WRITE_PATH      0xd4    /* 51 (s64 file) */
#define CP_SLOT_COMPUTE_LENGTHS 0xd8    /* 52 */
#define CP_SLOT_TIME_AT         0xdc    /* 53 (float time, float dist): float */
#define CP_SLOT_POSITION_AT     0xe0    /* 54 (Vec4 *out first, float time) */

CarPathKey *CarPathKey_ctor(CarPathKey *self);                                  /* 0x0011c5d0 */
CarProcedural *CarProcedural_ctor(CarProcedural *self, int active);             /* 0x0011b660 */
CarProcedural *CarProcedural_dtor(CarProcedural *self, short flag);             /* 0x0011b880 */
CarProcedural *CarProcedural_Create(CarProcedural *self, const char *modelName, char *colName,
                                    struct Terrain *terrain, const char *pathName,
                                    const Vec4 *offset, s32 keepHeight, s32 turnWheels,
                                    float duration, float lag, float unused, float f500,
                                    float f504, float f508, u32 wheelCount, s32 castRay,
                                    s32 withRayMesh);                           /* 0x0011b950 */
int   CarProcedural_LoadPath(CarProcedural *self, char *file, const char *name); /* 0x0011c0b0 */
void  CarProcedural_ComputeLengths(CarProcedural *self);                        /* 0x0011c5e0 */
void  CarProcedural_SetTime(CarProcedural *self, float time, s32 fixedDir);     /* 0x0011c820 */
int   CarProcedural_Tick(CarProcedural *self, float dt);                        /* 0x0011c840 */
float CarProcedural_TimeAt(CarProcedural *self, float time, float dist);        /* 0x0011d5d0 */
struct V4 CarProcedural_PositionAt(CarProcedural *self, float time);              /* 0x0011d8a0 (by value) */
void  CarProcedural_HermiteBasis(CarProcedural *self, float u, float *h00, float *h01,
                                 float *h10, float *h11);                       /* 0x0011de20 */
void  CarProcedural_ReadPath(CarProcedural *self, s64 file);                    /* 0x0011de70 */
void  CarProcedural_WritePath(CarProcedural *self, s64 file);                   /* 0x0011df60 */

#endif /* CURATED_CAR_PROCEDURAL_H */

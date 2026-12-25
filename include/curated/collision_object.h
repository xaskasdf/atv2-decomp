/* collision_object.h - CollisionObject (TU CollisionObject.cpp,
 * 0x11e6e0-0x121c3f), the base of the collision shapes, for the curated
 * TUs.
 *
 * A collision object is a searchable (placed in the search nodes with
 * SearchPlacement) GameObject with a bounding sphere and a shape
 * interface (its own vptr at +0xc0). Collide finds the objects near it
 * and asks the shape whether it touches each one (slot COLLIDE); a hit
 * sets COLLF_HIT and calls both sides' callbacks. Who may collide with
 * whom is filtered by groups (bits named by CollisionGroups), two object
 * lists and a list of group masks, each list including or excluding.
 * The shapes (Box, DynamicRay, Ray, RadiusLine, SoultreeHierarchy, Sphere
 * and SoultreeCollisionObject, 0x325f10-0x3313af) are laid out below and
 * in bounding_box_tree.h.
 */
#ifndef CURATED_COLLISION_OBJECT_H
#define CURATED_COLLISION_OBJECT_H

#include "curated/game_object.h"

#ifndef CURATED_VEC4_DEFINED
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#include "curated/vec4_arg.h"
#endif

typedef struct SearchPlacement SearchPlacement; /* search_node.h, 0x30 B */

/* SearchableObject (4 B, no vtable): the part a SearchPlacement indexes */
typedef struct SearchableObject {
    u16     field_0;                /* +0x0 0 */
    u8      field_2;                /* +0x2 0xff; the class's TypeRegistry id */
    u8      flags;                  /* +0x3 bits 0-2 cleared by the ctor */
} SearchableObject;

/* the collision groups (0x404 B): up to 32 names, each a bit; the bits
   are fixed at start-up (the g_coll* below) */
typedef struct CollisionGroups {
    s32         count;              /* +0x000 */
    char        names[32][0x20];    /* +0x004 */
#if defined(__cplusplus) && defined(CURATED_COLLISION_GROUPS_CLASS)
    /* the original's constructor (0x0011e6e0, compiled from CollisionGroups_ctor; config/symbol_aliases.csv):
       the static initializer 0x0044c4f0 builds CollisionObject.cpp's groups with it (no destructor). Declared
       only there (a declaration in every TU can shift other TUs' scheduling ties) */
    CollisionGroups();
#endif
} CollisionGroups;

extern CollisionGroups *g_collisionGroups;     /* 0x00404788 (= 0x00462910) */
extern u32  g_collSoftFoliage;                 /* 0x00462d18 "SOFTFOLIAGE" */
extern u32  g_collSolidFoliage;                /* 0x00462d20 "SOLIDFOLIAGE" */
extern u32  g_collPhysicsBody;                 /* 0x00462d28 "PHYSICSBODY" */
extern u32  g_collPhysicsObject;               /* 0x00462d30 "PHYSICSOBJECT" */
extern u32  g_collStaticObject;                /* 0x00462d38 "STATICOBJECT" */
extern u32  g_collTrigger;                     /* 0x00462d40 "TRIGGER" */
extern u32  g_collCharacter;                   /* 0x00462d48 "CHARACTER" */
extern u32  g_collVehicle;                     /* 0x00462d50 "VEHICLE" */
extern u32  g_collRider;                       /* 0x00462d58 "RIDER" */

/* the TypeRegistry ids of the searchables a collision meets (0xff until
   the first CollisionObject is made) */
extern u8   g_collisionObjectType;             /* 0x00460f00 (gp-0x7ff0) "CollisionObject" */
extern u8   g_vegetationType;                  /* 0x00460f04 (gp-0x7fec) "Vegetation" (an
                                                  EcoInstance) */

/* a hit record (0xa0 B; the shapes keep theirs at CollisionObject.hit;
   physics_object.h's RayHit is its first part) */
typedef struct CollisionHit {
    Vec4        field_00;           /* +0x00 the nearest hit segment's start (a sphere's:
                                       +0x04 its contact count) */
    Vec4        field_10;           /* +0x10 its end */
    Vec4        normal;             /* +0x20 */
    Vec4        point;              /* +0x30 */
    Vec4        field_40;           /* +0x40 the nearest ray hit's push-out (what is left
                                       of the ray, unscaled, along the normal) */
    Vec4        field_50;           /* +0x50 the segment hits' push-outs (what is left of
                                       each along its triangle's normal): min */
    Vec4        field_60;           /* +0x60 max */
    s32         rayCount;           /* +0x70 */
    s32         segCount;           /* +0x74 */
    Vec4       *segs;               /* +0x78 per segment hit: its two ends; NULL: only the
                                       nearest is kept */
    Vec4       *normals;            /* +0x7c per ray or segment hit */
    Vec4       *points;             /* +0x80 per ray or segment hit */
    struct CollisionObject **objects; /* +0x84 per segment hit: the object (RayCollisionObject) */
    s32        *field_88;           /* +0x88 per segment: 0 (a mesh's) */
    s32        *hits;               /* +0x8c per ray: nonzero when it hit */
    float      *dists;              /* +0x90 per ray (-1 when it missed) or segment */
    u16        *field_94;           /* +0x94 per segment: 0 (a mesh's; the first such
                                       entry keeps the nearest) */
    float       t;                  /* +0x98 the nearest hit along a segment, 1: none */
    u8          flags;              /* +0x9c HIT_* (bounding_box_tree.h) */
    u8          pad9d[3];
} CollisionHit;

extern CollisionHit *g_collisionHit;            /* 0x00461d28 the record the box tree
                                                   tests fill */

/* CollisionObject (0xc8 B, 8-aligned): SearchableObject, GameObject at
   +0x8 (vtable 0x451eb8), the shape interface's vptr at +0xc0 (vtable
   0x451eb0; SHAPE_SLOT_*) */
typedef struct CollisionObject {
    SearchableObject search;        /* +0x00 */
    u8          pad4[4];
    GameObject  node;               /* +0x08 */
    u8          pad38[8];
    Vec4        center;             /* +0x40 the bounding sphere's */
    Vec4        prevCenter;         /* +0x50 at the last Collide; far below after a hit */
    float       radius;             /* +0x60 */
    float       clearance;          /* +0x64 the distance to the nearest object at the last
                                       Collide, less the moves since */
    s32         type;               /* +0x68 COLLTYPE_*, COLL_SPHERE, COLL_BOX */
    void       *hit;                /* +0x6c the shape's CollisionHit (FREE_HIT deletes it) */
    s32         field_70;           /* +0x70 */
    s32         field_74;           /* +0x74 */
    void       *owner;              /* +0x78 */
    void       *field_7c;           /* +0x7c PhysicsObject: its rigid body */
    u32         field_80;           /* +0x80 the object's groups (g_coll* bits) */
    u8          field_84;           /* +0x84 */
    u8          field_85;           /* +0x85 */
    u8          pad86[2];
    u32         mask;               /* +0x88 the groups it collides with (-1) */
    s32         paired;             /* +0x8c 1: the pairs are never collided with; 0: only
                                       they are */
    struct CollisionObject **pairs; /* +0x90 cleared entries stay as NULL */
    s32         pairCount;          /* +0x94 */
    s32         contactMode;        /* +0x98 the same for contacts (1) */
    struct CollisionObject **contacts; /* +0x9c (a trigger's: the objects inside) */
    s32         contactCount;       /* +0xa0 */
    s32         groupMode;          /* +0xa4 1: no object of a group here is collided with;
                                       0: only those of one */
    u32        *groups;             /* +0xa8 group masks (unique) */
    s32         groupCount;         /* +0xac */
    SearchPlacement *placement;     /* +0xb0 NULL unless placed (and not COLLF_STATIC) */
    void      (*onContact)(struct CollisionObject *self, struct CollisionObject *other); /* +0xb4
                                       each hit, on the colliding object */
    void      (*onHit)(struct CollisionObject *self, struct CollisionObject *other); /* +0xb8
                                       and on the one it hit */
    u16         field_bc;           /* +0xbc */
    u8          field_be;           /* +0xbe */
    u8          collFlags;          /* +0xbf COLLF_* */
    void      **shapeVptr;          /* +0xc0 */
    u8          padC4[4];
} CollisionObject;

/* rays (COLLTYPE_DYNAMIC_RAY; DynamicRayCollisionObject, shape vtable
   0x460170, node vtable 0x460178, 0x120 B; TU DynamicRayCollisionObject.cpp) */
typedef struct RaysCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    s32         count;              /* +0x0d0 the rays (SetRays) */
    struct SoultreeNode **nodes;    /* +0x0d4 [2 count] each end's space, or NULL: world */
    Vec4       *ends;               /* +0x0d8 [2 count] each ray's start and end (SetPath) */
    Vec4       *localOrigins;       /* +0x0dc in the space of the mesh tested */
    Vec4       *localDirs;          /* +0x0e0 */
    float      *lengths;            /* +0x0e4 */
    Vec4       *origins;            /* +0x0e8 the starts in world space (ResetHit) */
    Vec4       *dirs;               /* +0x0ec unit, world */
    Vec4        localCenter;        /* +0x0f0 */
    Vec4        center;             /* +0x100 the rays' bounding sphere */
    float       radius;             /* +0x110 */
    s32         normalMode;         /* +0x114 g_collNormalMode for its tests */
    struct RayCache **caches;       /* +0x118 [count] or NULL (deleted with the hit) */
    u8          pad11c[4];
} RaysCollision;

/* DynamicRayCollisionObject (TU DynamicRayCollisionObject.cpp) */
CollisionObject *DynamicRayCollisionObject_ctor(CollisionObject *self, int active); /* 0x00326bb0 */
CollisionObject *DynamicRayCollisionObject_dtor(CollisionObject *self, short flag); /* 0x00326c50 */
GameObject *DynamicRayCollisionObject_SetFlags(CollisionObject *self, u32 flags); /* 0x00326cd0 */
void  DynamicRayCollisionObject_FreeHit(CollisionObject *self);                 /* 0x00326ce0 */
void  DynamicRayCollisionObject_SetRays(CollisionObject *self, s32 count, const Vec4 *ends,
                                        struct SoultreeNode **nodes);           /* 0x00326f00 */
void  DynamicRayCollisionObject_SetPath(CollisionObject *self, const Vec4 *ends,
                                        struct SoultreeNode **nodes);           /* 0x003272e0 */
void  DynamicRayCollisionObject_ResetHit(CollisionObject *self);                /* 0x00327360 */
int   DynamicRayCollisionObject_Collide(CollisionObject *self, CollisionObject *obj); /* 0x00327810 */
int   DynamicRayCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);   /* 0x003280c0 */
int   DynamicRayCollisionObject_Tick(CollisionObject *self, float dt);          /* 0x003280d0 */
void  DynamicRayCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half); /* 0x00328140 */

/* a capsule (COLLTYPE_RADIUS_LINE; RadiusLineCollisionObject, shape vtable
   0x4602b0, node vtable 0x4602b8, 0x140 B; TU
   RadiusLineCollisionObject.cpp): the segment a .. b, radius about it */
typedef struct RadiusLineCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    Vec4        world[4];           /* +0x0d0 (Set: the identity) */
    Vec4        a;                  /* +0x110 */
    Vec4        b;                  /* +0x120 */
    float       radius;             /* +0x130 */
    float       radius2;            /* +0x134 */
    float       radiusScale;        /* +0x138 1: the bounds' */
    float       scale;              /* +0x13c 1: the bounds' */
} RadiusLineCollision;

/* a box (COLL_BOX; BoxCollisionObject, shape vtable 0x4600d0, node vtable
   0x4600d8, 0x130 B; TU BoxCollisionObject.cpp): center +- half in the
   space of world */
typedef struct BoxCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    Vec4        world[4];           /* +0x0d0 (SetMatrix; SetBox: the identity) */
    Vec4        center;             /* +0x110 */
    Vec4        half;               /* +0x120 */
} BoxCollision;

CollisionObject *BoxCollisionObject_ctor(CollisionObject *self, int active);    /* 0x00325f10 */
CollisionObject *BoxCollisionObject_dtor(CollisionObject *self, short flag);    /* 0x00325f80 */
void  BoxCollisionObject_FreeHit(CollisionObject *self);                        /* 0x00326000 */
GameObject *BoxCollisionObject_SetFlags(CollisionObject *self, u32 flags);      /* 0x00326040 */
void  BoxCollisionObject_SetBox(CollisionObject *self, const Vec4 *center,
                                const Vec4 *half);                              /* 0x00326050 */
void  BoxCollisionObject_SetExtents(CollisionObject *self, const Vec4 *center,
                                    const Vec4 *half);                          /* 0x003260d0 */
int   BoxCollisionObject_Overlaps(CollisionObject *self, CollisionObject *obj); /* 0x00326100 */
int   BoxCollisionObject_Collide(CollisionObject *self, CollisionObject *obj);  /* 0x00326790 */
int   BoxCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);          /* 0x003267e0 */
int   BoxCollisionObject_Tick(CollisionObject *self, float dt);                 /* 0x003267f0 */
void  BoxCollisionObject_Update(CollisionObject *self);                         /* 0x00326820 */
void  BoxCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m);       /* 0x00326840 */
void  BoxCollisionObject_Place(CollisionObject *self);                          /* 0x00326910 */
void  BoxCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half); /* 0x00326930 */

CollisionObject *RadiusLineCollisionObject_ctor(CollisionObject *self, int active); /* 0x0032aa50 */
CollisionObject *RadiusLineCollisionObject_dtor(CollisionObject *self, short flag); /* 0x0032aad0 */
GameObject *RadiusLineCollisionObject_SetFlags(CollisionObject *self, u32 flags); /* 0x0032ab50 */
void  RadiusLineCollisionObject_Set(CollisionObject *self, float radius, const Vec4 *a,
                                    const Vec4 *b);                             /* 0x0032ab60 */
int   RadiusLineCollisionObject_Collide(CollisionObject *self, CollisionObject *obj); /* 0x0032ac00 */
int   RadiusLineCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);   /* 0x0032b0f0 */
int   RadiusLineCollisionObject_Tick(CollisionObject *self, float dt);          /* 0x0032b100 */
void  RadiusLineCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half); /* 0x0032b170 */


/* CollisionObject.type: the shape */
#define COLLTYPE_SOULTREE       0       /* SoultreeCollisionObject (0x200 B): a mesh */
#define COLLTYPE_HIERARCHY      1       /* SoultreeHierarchyCollisionObject (0x1d0 B): meshes */
#define COLLTYPE_RAY            2       /* RayCollisionObject (0x130 B): segments */
#define COLLTYPE_DYNAMIC_RAY    3       /* DynamicRayCollisionObject: rays */
#define COLLTYPE_RADIUS_LINE    4       /* RadiusLineCollisionObject: a capsule */
#define COLL_SPHERE             5       /* SphereCollisionObject */
#define COLL_BOX                6       /* BoxCollisionObject */

/* CollisionObject.collFlags (bit fields from bit 0) */
#define COLLF_01                0x01    /* the vegetation is not collided with */
#define COLLF_ACTIVE            0x02    /* SetFlags 2: it collides (else Collide only
                                           clears the hit) */
#define COLLF_TARGET            0x04    /* SetFlags 4: others collide with it */
#define COLLF_STATIC            0x08    /* SetFlags 8: placed but not tracked */
#define COLLF_TESTED            0x10    /* tested this frame (Tick clears it) */
#define COLLF_HIT               0x20    /* hit something at the last Collide */
#define COLLF_40                0x40    /* tested or hit while g_collShowTested /
                                           g_collShowHits */

/* shape interface slots (byte offsets from shapeVptr) */
#define SHAPE_SLOT_DTOR         0x7c
#define SHAPE_SLOT_FREE_HIT     0x80
#define SHAPE_SLOT_RESET_HIT    0x84    /* clears COLLF_HIT */
#define SHAPE_SLOT_COLLIDE      0x88    /* (other): touches it */
#define SHAPE_SLOT_KEYDOWN      0x8c    /* (GameObject slot 23) */
#define SHAPE_SLOT_TICK         0x90    /* (GameObject slot 12) */
#define SHAPE_SLOT_GET_BOUNDS   0x94    /* (Vec4 *center, Vec4 *half): pure */
#define SHAPE_SLOT_UPDATE       0x98    /* the shape after its owner moved */
#define SHAPE_SLOT_SET_MATRIX   0x9c    /* (const Vec4 m[4]) */

CollisionGroups *CollisionGroups_ctor(CollisionGroups *self);                   /* 0x0011e6e0 */
u32   CollisionGroups_Add(CollisionGroups *self, const char *name);             /* 0x0011e6f0 */
int   Collision_ReadS32(s64 file, s32 *out);                                    /* 0x0011e7a0 */
CollisionObject *CollisionObject_ctor(CollisionObject *self, int active);       /* 0x0011e7e0 */
CollisionObject *CollisionObject_dtor(CollisionObject *self, short flag);       /* 0x0011eac0 */
GameObject *CollisionObject_SetFlags(CollisionObject *self, u32 flags);         /* 0x0011eb90 */
void  CollisionObject_FreeHit(CollisionObject *self);                           /* 0x0011ec20 */
int   CollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);             /* 0x0011ec60 */
void  CollisionObject_ResetHit(CollisionObject *self);                          /* 0x0011ec70 */
void  CollisionObject_Update(CollisionObject *self);                            /* 0x0011eca0 */
void  CollisionObject_UpdateMatrix(CollisionObject *self, const Vec4 *m);       /* 0x0011ece0 */
void  CollisionObject_Place(CollisionObject *self, void *space, s32 mode);      /* 0x0011ed20 */
void  CollisionObject_Replace(CollisionObject *self);                           /* 0x0011ee00 */
void  CollisionObject_Remove(CollisionObject *self);                            /* 0x0011ee60 */
int   CollisionObject_CanCollide(CollisionObject *self, CollisionObject *other); /* 0x0011eeb0 */
int   CollisionObject_Touches(CollisionObject *self, CollisionObject *other);   /* 0x0011f2b0 */
float CollisionObject_Collide(CollisionObject *self, s32 lazy);                 /* 0x0011f2c0 */
int   CollisionObject_CollideWith(CollisionObject *self, s32 count,
                                  CollisionObject **objs);                      /* 0x0011f9a0 */
int   CollisionObject_CollideList(CollisionObject *self, struct CollisionList *list); /* 0x0011fd30 */
int   CollisionObject_Tick(CollisionObject *self, float dt);                    /* 0x00120090 */
void  CollisionObject_SetPaired(CollisionObject *self, s32 paired);             /* 0x001200c0 */
void  CollisionObject_AddPair(CollisionObject *self, CollisionObject *other);   /* 0x001200d0 */
void  CollisionObject_RemovePair(CollisionObject *self, CollisionObject *other); /* 0x001201c0 */
void  CollisionObject_SetContactMode(CollisionObject *self, s32 mode);          /* 0x00120210 */
void  CollisionObject_AddContact(CollisionObject *self, CollisionObject *other); /* 0x00120220 */
void  CollisionObject_RemoveContact(CollisionObject *self, CollisionObject *other); /* 0x00120310 */
void  CollisionObject_ClearContacts(CollisionObject *self);                     /* 0x00120360 */
void  CollisionObject_SetGroupMode(CollisionObject *self, s32 mode);            /* 0x001203a0 */
void  CollisionObject_AddGroup(CollisionObject *self, u32 groups);              /* 0x001203b0 */
void  CollisionObject_ClearGroups(CollisionObject *self);                       /* 0x001204a0 */
void  CollisionObject_SetOwner(CollisionObject *self, void *owner, u32 groups); /* 0x001204e0 */
void  CollisionObject_UpdateShape(CollisionObject *self);                       /* 0x001204f0 */
void  CollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m);          /* 0x00120500 */
CollisionObject *CollisionObject_Load(void *owner, const char *name, u32 flags); /* 0x00120510 */
int   Collision_RayCast(Vec4 *seg, Vec4 *hit, Vec4 *normal, s32 objectsOnly,
                        s32 ignoreCount, CollisionObject **ignore, u32 groups,
                        SearchPlacement *from, s32 mode);                       /* 0x00120fe0 */
void  Collision_SetHit(CollisionHit *hit);                                      /* 0x001212a0 */
float CollisionObject_SphereDistance(CollisionObject *self, const Vec4 *p, float r); /* 0x001212b0 */
float CollisionObject_DistanceXZ(CollisionObject *self, const Vec4 *p, float r); /* 0x00121340 */
float CollisionObject_Distance(CollisionObject *self, CollisionObject *other);  /* 0x001213b0 */
int   CollisionObject_RaysHit(CollisionObject *rays, CollisionObject *obj,
                              CollisionHit *out);                               /* 0x00121440 */

#endif /* CURATED_COLLISION_OBJECT_H */

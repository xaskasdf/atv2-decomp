/* PhysicsObject.cpp - curated reconstruction of TU "PhysicsObject.cpp"
 * (0x16f4d0-0x171aef, asserts at 0x420560): PhysicsObject (vtable
 * 0x453210 : SearchableGameObject), a prop with rigid-body physics. It
 * owns its soultree model, a PhysicsRigidBody, a SelectiveGravityModel,
 * a SpringCollisionModel with its detection model, and three collision
 * objects; all are children in the object tree. AgeManager.cpp ends at
 * 0x16f4cf; TriggerObject.cpp follows at 0x171af0.
 *
 * Part 1: setup and the simple slots (0x16f4d0-0x1705bf, plus the
 * PrepareGeom override 0x1710c0).
 * Part 2: the simulation: Resolve (bouncing), Sweep, Tick, Step (the
 * forces, with water) and Settle (0x1705c0-0x171aef).
 *
 * The readable module TriggerObject.c.gen holds most of this TU, plus
 * PhysicsObject.c (0x170020) and AuralScape.c.gen (0x171600); 0x1710c0
 * and 0x1710d0 are missing from the catalog. Checked against the
 * disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/physics_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"          /* SoultreeObject_UpdateSearch */
#include "curated/bounding_box_tree.h"  /* RayCollisionObject_* */
#include "curated/v4.h"                 /* V4: the vector class */
#include "curated/vec4_make.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a260 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a270 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x0048a280 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x0048a290 (not used) */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}
#ifndef CURATED_STRRCHR
#define CURATED_STRRCHR
#ifdef __MWERKS__
/* strrchr: inlined everywhere in the binary (a header inline): the end
   found, then back to the first character or c */
extern "C" inline char *strrchr(const char *s, int c)
{
    char *p = (char *)s;
    char *b = p;

    while (*p++ != '\0')
        ;
    do {
        p--;
    } while (p != b && *p != c);
    return (*p == c) ? p : 0;
}
#else
extern "C" char *strrchr(const char *s, int c);
#endif
#endif

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

/* GameObject (GameObject.cpp) and SearchableGameObject */
extern int  GameObject_PrepareGeom(GameObject *self);                           /* 0x00106240 */
extern GameObject *SearchableGameObject_ctor(GameObject *self, int active);     /* FUN_001c7760 */

/* search spaces */
extern SearchPlacement *SearchPlacement_ctor(SearchPlacement *self);            /* SearchPlacement_
                                                                                   internal_001a4eb0 */
extern SearchPlacement *SearchPlacement_dtor(SearchPlacement *self, short flag); /* FUN_001a4f50 */
extern void Search_Insert(SearchPlacement *p, SearchableObject *obj, void *space, s32 mode,
                          const Vec4 *a, const Vec4 *b, float f);              /* FUN_001a4ff0 */
extern void Search_Update(SearchPlacement *p, SearchableObject *obj, const Vec4 *a,
                          const Vec4 *b, float f);                             /* FUN_001a5230 */

/* soultree.c: the model (PSXRenderableObject) */
extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *self, int active);  /* FUN_001b10d0 */
extern void SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);             /* 0x00165ad0: local */
extern void SoultreeObject_SetPositionVal(SoultreeNode *self, const Vec4 *p);    /* 0x001657c0 */
extern void SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                     Vec4 *up);                                /* 0x00165420 */
extern void SoultreeObject_SetPositionIn(SoultreeNode *self, SoultreeNode *space,
                                         const Vec4 *p);                       /* 0x001658e0 */
extern void SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                            const Vec4 *fwd, const Vec4 *up, s32 mode,
                                            s32 keep, s32 exact);              /* 0x00164f60 */
extern void SoultreeObject_GetSearchBox(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x00167ab0 */
extern void SoultreeObject_GetTreeBox(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x001673e0 */
extern void SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern void SoultreeObject_RemoveFromSpace(SoultreeNode *self);                 /* 0x00168180 */
extern void SoultreeObject_Hide(SoultreeNode *self);                            /* 0x00166950: sets bit 2
                                                                                   of +0x3 */
extern void SoultreeObject_Show(SoultreeNode *self);                            /* 0x00166970: clears it */
extern void SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400:
                                                                                   a world direction
                                                                                   in the model's
                                                                                   frame */
extern void Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0: the water
                                                                                   surface at pos
                                                                                   (General_Info.c);
                                                                                   Step reads pos->y
                                                                                   back */

/* physics */
extern PhysicsRigidBody *PhysicsRigidBody_ctor(PhysicsRigidBody *self, int active); /* FUN_001465f0 */
extern SelectiveGravityModel *SelectiveGravityModel_ctor(SelectiveGravityModel *self, int active); /* FUN_00164220 */
extern int  SelectiveGravityModel_Apply(SelectiveGravityModel *self, float step); /* FUN_00164390: adds
                                                                                   -mass x gravity to
                                                                                   each body's force */
extern SpringCollisionModel *SpringCollisionModel_ctor(SpringCollisionModel *self, int active); /* FUN_00193f60 */
extern void SpringCollisionModel_Alloc(SpringCollisionModel *self, s32 capacity); /* 0x00194190 */
extern void SpringCollisionModel_SetBody(SpringCollisionModel *self, PhysicsRigidBody *body); /* FUN_001942b0 */
extern void SpringCollisionModel_AddCollisionPoints(SpringCollisionModel *self,
                                                    CollisionObject *coll, s32 flag,
                                                    SoultreeNode *node); /* 0x00194650 */
extern void SpringCollisionModel_SetSprings(SpringCollisionModel *self, float maxDepth,
                                            float stiffness, float damping, float stiffness2,
                                            float damping2, float d0, float d4,
                                            float d8);                          /* 0x001942c0 */
extern void SpringCollisionModel_SetFriction(SpringCollisionModel *self, s32 surface,
                                             float friction);                   /* 0x001943b0 */
extern SpringCollisionDetectionModel *SpringCollisionDetectionModel_ctor(
    SpringCollisionDetectionModel *self, int active);                         /* FUN_00193720 */
extern void SpringCollisionDetectionModel_Init(SpringCollisionDetectionModel *self,
                                               SpringCollisionModel *springs,
                                               struct Terrain *terrain, s32 dynamic, s32 fixed,
                                               const Vec4 *origin, void *space); /* 0x00193830 */
extern void SpringCollisionDetectionModel_SetCollision(SpringCollisionDetectionModel *self,
                                                       CollisionObject *coll); /* 0x00193ac0 */

/* collision objects */


static const char kFile[] = "PhysicsObject.cpp";

#define RB_CALL(b, slot, T)     VIRTUAL_CALL((b), base.vptr, (slot), T)

/* g_gameConfig (DAT_00404818) +0x120: the game is paused */
extern void *g_gameConfig;
#define GAME_PAUSED()   (*(s32 *)((u8 *)g_gameConfig + 0x120))

void PhysicsObject_Init(PhysicsObject *self, void *detectArg, void *water, const char *name,
                        void *renderSpace, void *collisionSpace);
void PhysicsObject_Search(PhysicsObject *self, void *space, s32 mode);

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline int Vec4_EqualXYZ(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* name with its extension (from the last '.') replaced by suffix, or
   suffix appended (inlined twice in Init) */
static inline void MakeCollisionName(char *dst, const char *name, const char *suffix)
{
    char *p;

    strcpy(dst, name);
    p = dst;
    p = strrchr(dst, '.');
    if (p != NULL)
        strcpy(p, suffix);
    else
        strcat(dst, suffix);
}

/* 0x0016f4d0 (56 B) the f.col collision object's hit callback: wakes the
   body when wakeOnHit is set */
void PhysicsObject_OnShapeHit(CollisionObject *coll, CollisionObject *other)
{
    PhysicsRigidBody *body = (PhysicsRigidBody *)coll->field_7c;

    if (((PhysicsObject *)coll->owner)->wakeOnHit != 0) {
        RB_CALL(body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(body, 1);
    }
}

/* 0x0016f510 (44 B) a trigger action (data: the PhysicsObject) that wakes
   the body on entry */
void PhysicsObject_WakeAction(CollisionObject *other, TriggerObject *trigger, void *data,
                              int entering)
{
    PhysicsRigidBody *body;

    if (entering) {
        body = ((PhysicsObject *)data)->body;
        RB_CALL(body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(body, 1);
    }
}

/* 0x0016f540 (432 B) PhysicsObject::PhysicsObject */
PhysicsObject *PhysicsObject_ctor(PhysicsObject *self, int active)
{
    Vec4 *v;

    SearchableGameObject_ctor(&self->base, active);
    self->base.vptr = PhysicsObject_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->axisA);
    Vec4_Default(&self->axisB);
    VU0_SET_DEFAULT_ARRAY(self->sweep, &self->sweep[2]);
    Vec4_Default(&self->hitNormal);
    Vec4_Default(&self->impulse);
    Vec4_Default(&self->spinDrag);
    Vec4_Default(&self->spinDragBase);
    Vec4_Default(&self->spinDragRest);
    self->position = s_origin;
    self->axisA = s_origin;
    self->axisB = s_origin;
    self->hitNormal = s_origin;
    self->sweep[0] = s_origin;
    self->sweep[1] = s_origin;
    self->enteredWater = 0;
    self->inWater = 0;
    self->water = 0;
    self->model = NULL;
    self->field_194 = 0;
    self->wakeOnHit = 1;
    self->sleepOffscreen = 1;
    self->bounces = 0;
    self->geomPrepared = 0;
    self->bouncing = 0;
    self->bounceDelay = 0.5f;
    self->restitution = 0.0f;
    self->spinScale = 1.0f;
    self->size = 0.0f;
    self->invSize = 1.0f;
    self->airDrag = 0.0f;
    self->spinDrag.x = 0.0f;
    self->spinDrag.y = 0.0f;
    self->spinDrag.z = 0.0f;
    self->spinDrag.w = 1.0f;
    self->waterDrag = 0.0f;
    self->waterSpinDrag = 0.0f;
    self->buoyancy = 0.0f;
    self->righting = 0.0f;
    self->floatOffset = 0.0f;
    self->airDragBase = 0.0f;
    self->spinDragBase.x = 0.0f;
    self->spinDragBase.y = 0.0f;
    self->spinDragBase.z = 0.0f;
    self->spinDragBase.w = 1.0f;
    self->spinDragRest.x = 200.0f;
    self->spinDragRest.y = 200.0f;
    self->spinDragRest.z = 200.0f;
    self->spinDragRest.w = 1.0f;
    self->airDragRest = 50.0f;
    self->airTime = 0.0f;
    self->maxSpeed = 0.0f;
    self->maxSpin = 0.0f;
    self->restTimer = 0;
    self->settleTime = 0.0f;
    self->sleepSpeed = 10.0f;
    self->sleepSpin = 0.5f;
    self->sleepMaxSpeed = 10.0f;
    self->sleepMaxSpin = 1.0f;
    self->rayCount = NULL;
    self->rayObjects = NULL;
    self->placement = NULL;
    return self;
}

/* 0x0016f6f0 (140 B) PhysicsObject::~PhysicsObject (vtable slot 0); the
   parts go with the tree */
PhysicsObject *PhysicsObject_dtor(PhysicsObject *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PhysicsObject_vtable;
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);       /* delete */
        if (self != NULL) {                                 /* ~SearchableGameObject, inlined */
            self->base.vptr = SearchableGameObject_vtable;
            GameObject_dtor(&self->base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016f780 (444 B) loads model name and builds the object at pos (the
   model's own position when pos is s_origin, which the model's then
   gets) */
PhysicsObject *PhysicsObject_Create(PhysicsObject *self, Vec4 pos, Vec4 axisA,
                                    Vec4 axisB, void *detectArg, void *water,
                                    const char *name, void *renderSpace,
                                    void *collisionSpace)
{
    void *mem;

    self->position = pos;
    self->axisA = axisA;
    self->axisB = axisB;
    self->water = water;
    mem = Mem_New(0x1d0, kFile, 139);
    if (mem != NULL)
        mem = (__typeof__(mem))PSXRenderableObject_ctor((SoultreeNode *)mem, 1);
    self->model = (__typeof__(self->model))mem;
    VIRTUAL_CALL_AT(0x168, MODEL_SLOT2_LOAD, void (*)(SoultreeNode *, const char *, s32, s32))(
        self->model, name, 0, 0);
    BIT_OF(MODEL_FLAGS173(self->model), 0, 3) = 0;
    GameObject_AddChild(&self->base, UPCAST_M(self->model, go), 0);
    if (Vec4_EqualXYZ(&self->position, &s_origin))
        SoultreeObject_GetPosition(self->model, &self->position);
    SoultreeObject_SetPositionVal(self->model, &s_origin);
    PhysicsObject_Init(self, detectArg, water, name, renderSpace, collisionSpace);
    return self;
}

/* 0x0016f940 (164 B) builds the object on an existing model, at its node */
PhysicsObject *PhysicsObject_Attach(PhysicsObject *self, SoultreeNode *model, void *detectArg,
                                    void *water, const char *name, void *renderSpace,
                                    void *collisionSpace)
{
    self->model = model;
    SoultreeObject_GetPositionIn(self->model, NULL, &self->position);
    SoultreeObject_GetAxesIn(self->model, NULL, &self->axisA, &self->axisB);
    PhysicsObject_Init(self, detectArg, water, name, renderSpace, collisionSpace);
    return self;
}

/* 0x0016f9f0 (1580 B) creates the physics parts and the collision objects
   (from <name>m.col and <name>f.col), pairs the collision objects so they
   ignore each other, and enters the object in renderSpace */
void PhysicsObject_Init(PhysicsObject *self, void *detectArg, void *water, const char *name,
                        void *renderSpace, void *collisionSpace)
{
    char  meshName[0x110];
    char  shapeName[0x110];
    void *mem;

    GameObject_Self(&self->base);
    self->renderSpace = renderSpace;
    self->collisionSpace = collisionSpace;

    mem = Mem_New(sizeof(PhysicsRigidBody), kFile, 192);
    if (mem != NULL)
        mem = (__typeof__(mem))PhysicsRigidBody_ctor((PhysicsRigidBody *)mem, 1);
    self->body = (__typeof__(self->body))mem;
    RB_CALL(self->body, GO_SLOT_SELF, void (*)(PhysicsRigidBody *))(self->body);
    RB_CALL(self->body, RB_SLOT_SET_MODEL, void (*)(PhysicsRigidBody *, SoultreeNode *))(self->body,
                                                                                      self->model);
    self->body->field_338 = 1;
    RB_CALL(self->body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->body, 0);
    GameObject_AddChild(&self->base, &self->body->base, GOEVENT_ALL);

    mem = Mem_New(0x60, kFile, 202);
    if (mem != NULL)
        mem = (__typeof__(mem))SelectiveGravityModel_ctor((SelectiveGravityModel *)mem, 1);
    self->gravity = (__typeof__(self->gravity))mem;
    VIRTUAL_CALL(self->gravity, base.vptr, GRAV_SLOT_INIT, void (*)(SelectiveGravityModel *, int))(self->gravity, 1);
    VIRTUAL_CALL(self->gravity, base.vptr, GRAV_SLOT_ADD_BODY, void (*)(SelectiveGravityModel *, PhysicsRigidBody *))(self->gravity, self->body);
    GameObject_AddChild(&self->base, &self->gravity->base, 0);

    MakeCollisionName(meshName, name, "m.col");             /* 0x420578 */
    mem = Mem_New(0x130, kFile, 224);
    if (mem != NULL)
        mem = (__typeof__(mem))RayCollisionObject_ctor((CollisionObject *)mem, 1);
    self->meshColl = (__typeof__(self->meshColl))mem;
    RayCollisionObject_SetFlags(self->meshColl, 3);
    self->meshColl->field_80 = g_collPhysicsBody;
    self->meshColl->owner = self;
    self->meshColl->field_7c = self->body;
    RayCollisionObject_Load(self->meshColl, self->model, meshName, 0);
    RayCollisionObject_Update(self->meshColl);
    GameObject_AddChild(&self->base, UPCAST_M(self->meshColl, node),
                        GOEVENT_TICK);

    mem = Mem_New(sizeof(SpringCollisionModel), kFile, 236);
    if (mem != NULL)
        mem = (__typeof__(mem))SpringCollisionModel_ctor((SpringCollisionModel *)mem, 1);
    self->springs = (__typeof__(self->springs))mem;
    SpringCollisionModel_Alloc(self->springs, 50);
    SpringCollisionModel_SetBody(self->springs, self->body);
    SpringCollisionModel_AddCollisionPoints(self->springs, self->meshColl, 1, self->model);
    self->springs->field_34 = 1;
    self->springs->useImpulses = 1;
    self->springs->useSprings = 0;
    self->springs->pushOut = 1;
    self->springs->useFriction = 1;
    self->springs->field_c4 = 1.0f;
    self->springs->impulseSpin = 1.0f;
    self->springs->springTorque = 1.0f;
    self->springs->frictionTorque = 1.0f;
    self->springs->pushLinear = 0.005f;
    self->springs->pushAngular = 0.0f;
    self->springs->restScale = 1.0f;
    GameObject_AddChild(&self->base, &self->springs->base, 0);

    mem = Mem_New(sizeof(SpringCollisionDetectionModel), kFile, 256);
    if (mem != NULL)
        mem = (__typeof__(mem))SpringCollisionDetectionModel_ctor((SpringCollisionDetectionModel *)mem, 1);
    self->detection = (__typeof__(self->detection))mem;
    SpringCollisionDetectionModel_Init(self->detection, self->springs, (struct Terrain *)detectArg,
                                       0, 0, &s_origin, NULL);
    self->detection->field_64 = 1;
    SpringCollisionDetectionModel_SetCollision(self->detection, self->meshColl);
    GameObject_AddChild(&self->base, &self->detection->base, 0);

    MakeCollisionName(shapeName, name, "f.col");            /* 0x420580 */
    mem = Mem_New(0x200, kFile, 276);
    if (mem != NULL)
        mem = (__typeof__(mem))SoultreeCollisionObject_ctor((CollisionObject *)mem, 1);
    self->shapeColl = (__typeof__(self->shapeColl))mem;
    SoultreeCollisionObject_SetFlags(self->shapeColl, 5);
    self->shapeColl->field_80 = g_collPhysicsBody | g_collPhysicsObject;
    SoultreeCollisionObject_Load(self->shapeColl, self->model, shapeName);
    self->shapeColl->onHit = PhysicsObject_OnShapeHit;
    self->shapeColl->owner = self;
    self->shapeColl->field_7c = self->body;
    SoultreeCollisionObject_00330270(self->shapeColl);
    GameObject_AddChild(&self->base, UPCAST_M(self->shapeColl, node), 0);

    mem = Mem_New(0x120, kFile, 289);
    if (mem != NULL)
        mem = (__typeof__(mem))DynamicRayCollisionObject_ctor((CollisionObject *)mem, 1);
    self->ray = (__typeof__(self->ray))mem;
    DynamicRayCollisionObject_SetFlags(self->ray, 3);
    GameObject_AddChild(&self->base, UPCAST_M(self->ray, node), 0);
    self->ray->owner = self;
    self->ray->field_80 = g_collPhysicsBody;
    DynamicRayCollisionObject_SetRays(self->ray, 1, NULL, NULL);
    CollisionObject_SetGroupMode(self->ray, 1);
    CollisionObject_AddGroup(self->ray, g_collPhysicsBody);
    BIT_OF(self->ray->collFlags, 0, 0) = 1;

    CollisionObject_SetPaired(self->meshColl, 1);
    CollisionObject_SetPaired(self->shapeColl, 1);
    CollisionObject_AddPair(self->meshColl, self->shapeColl);
    CollisionObject_AddPair(self->meshColl, self->ray);
    CollisionObject_AddPair(self->shapeColl, self->meshColl);
    CollisionObject_AddPair(self->shapeColl, self->ray);
    PhysicsObject_Search(self, renderSpace, 1);
    BIT_OF(self->search.flags, 0, 0) = 1;
    BIT_OF(self->search.flags, 0, 1) = 1;
    BIT_OF(self->search.flags, 0, 2) = 0;
}

/* 0x00170020 (164 B) enters the object in space (with a new placement) */
void PhysicsObject_Search(PhysicsObject *self, void *space, s32 mode)
{
    void *mem;
    Vec4  a, b;

    mem = Mem_New(0x30, kFile, 325);
    if (mem != NULL)
        mem = (__typeof__(mem))SearchPlacement_ctor((SearchPlacement *)mem);
    self->placement = (__typeof__(self->placement))mem;
    Vec4_Default(&a);
    Vec4_Default(&b);
    SoultreeObject_GetSearchBox(self->model, &a, &b);
    Search_Insert(self->placement, UPCAST(SearchableObject, 0x30, self), space, mode, &a, &b, 0.0f);
}

/* 0x001700d0 (100 B) refreshes the placement after a move */
void PhysicsObject_UpdateSearch(PhysicsObject *self)
{
    Vec4 a, b;

    if (self->placement != NULL) {
        Vec4_Default(&a);
        Vec4_Default(&b);
        SoultreeObject_GetSearchBox(self->model, &a, &b);
        {
            char *s = (char *)self;             /* the upcast: NULL stays NULL */

            if (s != NULL)
                s += 0x30;
            Search_Update(self->placement, (SearchableObject *)s, &a, &b, 0.0f);
        }
    }
}

/* 0x00170140 (696 B) vtable slot 27: the physics constants. The body's
   mass is weight / 32.2 and its inertia that of a box twice the model's
   bounds vector, scaled by inertiaScale; the spring model gets springA-E
   and spring (three times), and its ten surfaces' friction stiffness. The drags are
   also kept as the settling's base values. */
void PhysicsObject_SetPhysics(PhysicsObject *self, float weight, float inertiaScale,
                              float springA, float springB, float springC, float springD,
                              float springE, float stiffness, float spring, float airDrag,
                              float spinDrag, float waterDrag, float waterSpinDrag,
                              float buoyancy, float righting, float floatOffset)
{
    Vec4  lo, ext;
    Vec4  inertia[4];
    float len;
    s32   i;
    s32 j;

    Vec4_Default(&lo);
    Vec4_Default(&ext);
    SoultreeObject_GetTreeBox(self->model, &lo, &ext);
    len = SQRTF(ext.x * ext.x + ext.y * ext.y + ext.z * ext.z);
    self->size = len;
    if (!(len <= 0.0f))
        self->invSize = 1.0f / len;
    RB_CALL(self->body, RB_SLOT_SET_MASS, void (*)(PhysicsRigidBody *, float))(self->body,
                                                                            weight / 32.2f);
    *(V4 *)&ext = V4(2.0f * ext.x, 2.0f * ext.y, 2.0f * ext.z, 1.0f);
    VU0_MATZERO(inertia);
    inertia[0].x = inertiaScale * (self->body->mass / 12.0f) * (ext.y * ext.y + ext.z * ext.z);
    inertia[1].y = inertiaScale * (self->body->mass / 12.0f) * (ext.x * ext.x + ext.z * ext.z);
    inertia[2].z = inertiaScale * (self->body->mass / 12.0f) * (ext.x * ext.x + ext.y * ext.y);
    inertia[3].w = 1.0f;
    RB_CALL(self->body, RB_SLOT_SET_INERTIA, void (*)(PhysicsRigidBody *, const Vec4 *))(self->body,
                                                                                        inertia);
    SpringCollisionModel_SetSprings(self->springs, springA, springB, springC, springD, springE,
                                    spring, spring, spring);
    for (j = 0; j < 10; j++)
        SpringCollisionModel_SetFriction(self->springs, j, stiffness);
    self->airDrag = airDrag;
    self->spinDrag.x = spinDrag;
    self->spinDrag.y = spinDrag;
    self->spinDrag.z = spinDrag;
    self->spinDrag.w = 1.0f;
    self->waterDrag = waterDrag;
    self->waterSpinDrag = waterSpinDrag;
    self->buoyancy = buoyancy;
    self->righting = righting;
    self->floatOffset = floatOffset;
    self->airDragBase = self->airDrag;
    self->spinDragBase = self->spinDrag;
}

/* 0x00170400 (256 B) vtable slot 29: takes the object out of its spaces,
   moves the model's node to position/axes, updates the collision shapes,
   enters everything again and puts the body to sleep */
void PhysicsObject_Place(PhysicsObject *self)
{
    SoultreeObject_RemoveFromSpace(self->model);
    CollisionObject_Remove(self->shapeColl);
    CollisionObject_Remove(self->meshColl);
    CollisionObject_Remove(self->ray);
    SoultreeObject_SetPositionIn(self->model, NULL, &self->position);
    SoultreeObject_SetOrientationIn(self->model, NULL, &self->axisA, &self->axisB, 0, 1, 0);
    VIRTUAL_CALL(self->shapeColl, shapeVptr, 0x98, void (*)(CollisionObject *))(self->shapeColl);
    VIRTUAL_CALL(self->meshColl, shapeVptr, 0x98, void (*)(CollisionObject *))(self->meshColl);
    SoultreeObject_InsertInSpace(self->model, self->renderSpace, 2);
    CollisionObject_Place(self->shapeColl, self->collisionSpace, 2);
    CollisionObject_Place(self->meshColl, self->collisionSpace, 2);
    CollisionObject_Place(self->ray, self->collisionSpace, 2);
    RB_CALL(self->body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->body, 0);
    RB_CALL(self->body, RB_SLOT_47, void (*)(PhysicsRigidBody *))(self->body);
}

/* 0x00170500 (84 B) vtable slot 6 */
void PhysicsObject_Activate(PhysicsObject *self)
{
    self->restTimer = 0;
    GameObject_Activate(&self->base);
    RB_CALL(self->body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->body, 1);
    SoultreeObject_Show(self->model);
    VIRTUAL_CALL(self, base.vptr, PO_SLOT_PLACE, void (*)(PhysicsObject *))(self);
}

/* 0x00170560 (96 B) vtable slot 4: leaves the spaces */
void PhysicsObject_Deactivate(PhysicsObject *self)
{
    GameObject_Deactivate(&self->base);
    RB_CALL(self->body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->body, 0);
    SoultreeObject_Hide(self->model);
    SoultreeObject_RemoveFromSpace(self->model);
    CollisionObject_Remove(self->meshColl);
    CollisionObject_Remove(self->shapeColl);
    CollisionObject_Remove(self->ray);
}

/* casts the ray, against rayObjects when they are set (inlined twice) */
static inline void CastRay(PhysicsObject *self)
{
    if (self->rayObjects != NULL)
        CollisionObject_CollideWith(self->ray, *self->rayCount, self->rayObjects);
    else
        CollisionObject_Collide(self->ray, 0);
}

static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static inline float Length3(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* v / |v| (VU0 rsqrt), w kept */
static inline void Normalize3(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float inv = 1.0f / SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * inv;
    out->y = v->y * inv;
    out->z = v->z * inv;
    out->w = v->w;
#endif
}

/* v.xyz += d.xyz (inlined) */
static inline void Vec4_AddTo3(Vec4 *v, const Vec4 *d)
{
    v->x += d->x;
    v->y += d->y;
    v->z += d->z;
}

/* v.xyz *= k (inlined) */
static inline void Vec4_ScaleBy3(Vec4 *v, float k)
{
    v->x *= k;
    v->y *= k;
    v->z *= k;
}

/* 0x001705c0 (1268 B) a bouncing frame: steps the forces and the body,
   then casts the ray from where the body was to where it is now. On a hit
   (the body counts as on the ground) it bounces the velocity off the
   surface while the body still moves into it fast enough, spins it about
   normal x the remaining velocity, pushes the model out along the normal
   and casts again, until the ray is clear. */
void PhysicsObject_Resolve(PhysicsObject *self, float dt)
{
    static float s_minPush = 0.025f;                        /* 0x0048a2a0, guarded */
    static float s_minBounce = 50.0f;                       /* 0x0048a2a8, guarded */
    Vec4         unused0, unused1, tangent, vn, pushed, unused2, toHit;
    Vec4         ends[2];
    float        n, kb, ks, kp, push;
    int          done;

    Vec4_Default(&unused0);
    Vec4_Default(&unused1);
    Vec4_Default(&tangent);
    Vec4_Default(&vn);
    Vec4_Default(&pushed);
    Vec4_Default(&unused2);
    Vec4_Default(&toHit);
    Vec4_Default(&ends[0]);
    Vec4_Default(&ends[1]);
    SoultreeObject_GetPositionIn(self->body->model, NULL, &ends[0]);
    VIRTUAL_CALL(self, base.vptr, PO_SLOT_STEP, void (*)(PhysicsObject *, float))(self, dt);
    RB_CALL(self->body, RB_SLOT_STEP, void (*)(PhysicsRigidBody *, float))(self->body, dt);
    done = 0;
    self->springs->onGround = 0;
    while (!done) {
        SoultreeObject_GetPositionIn(self->body->model, NULL, &ends[1]);
        DynamicRayCollisionObject_SetPath(self->ray, ends, NULL);
        CollisionObject_Update(self->ray);
        CastRay(self);
        if (BIT_OF(self->ray->collFlags, 0, 5)) {
            Vec4         tmp1, tmp2, tmp3, tmp4, tmp5, tmp6, tmp7;
            RayHit      *hit;

            hit = (RayHit *)self->ray->hit;
            self->springs->onGround = 1;
            self->hitNormal = hit->normal;
            if (FABSF(VU0_DOT3(&self->hitNormal, &self->body->velocity)) < s_minBounce)
                self->bouncing = 0;
            if (self->bouncing != 0) {
                n = VU0_DOT3(&self->body->velocity, &self->hitNormal);
                VEC4_SET(&tmp1, n * self->hitNormal.x, n * self->hitNormal.y, n * self->hitNormal.z, 1.0f);
                vn = tmp1;
                kb = -(1.0f + self->restitution);
                VEC4_SET(&tmp2, kb * vn.x, kb * vn.y, kb * vn.z, 1.0f);
                self->impulse = tmp2;
                Vec4_AddTo3(&self->body->velocity, &self->impulse);
                VEC4_SET(&tmp3, self->body->velocity.x - vn.x, self->body->velocity.y - vn.y, self->body->velocity.z - vn.z, 1.0f);
                tangent = tmp3;
                VU0_Cross(&self->body->spin, &hit->normal, &tangent);
                Normalize3(&self->body->spin, &self->body->spin);
                SoultreeObject_DirToLocal(&tmp4, self->body->model, &self->body->spin);
                self->body->spin = tmp4;
                ks = self->invSize * (self->spinScale * self->body->speed);
                Vec4_ScaleBy3(&self->body->spin, ks);
            }
            VEC4_SET(&tmp5, hit->point.x - ends[1].x, hit->point.y - ends[1].y, hit->point.z - ends[1].z, 1.0f);
            toHit = tmp5;
            push = FMAX(VU0_DOT3(&toHit, &self->hitNormal), s_minPush);
            kp = 2.0f * push;
            VEC4_SET(&tmp7, kp * self->hitNormal.x, kp * self->hitNormal.y, kp * self->hitNormal.z, 1.0f);
            VEC4_SET(&tmp6, ends[1].x + tmp7.x, ends[1].y + tmp7.y, ends[1].z + tmp7.z, 1.0f);
            pushed = tmp6;
            SoultreeObject_SetPositionIn(self->model, NULL, &pushed);
            SoultreeObject_UpdateSearch(self->model);
        } else {
            done = 1;
        }
    }
}

/* 0x00170ac0 (472 B) keeps the body from passing through things: casts
   the ray from the last safe position to the current one and, on a hit,
   puts the model just off the surface */
void PhysicsObject_Sweep(PhysicsObject *self)
{
    static float s_pushOut = 1.0f;                          /* 0x0048a2b0, guarded */
    Vec4         p, tmp, off;
    RayHit      *hit;

    Vec4_Default(&p);
    SoultreeObject_GetPositionIn(self->body->model, NULL, &self->sweep[1]);
    if (Vec4_EqualXYZ(&self->sweep[0], &s_origin))
        self->sweep[0] = self->sweep[1];
    DynamicRayCollisionObject_SetPath(self->ray, self->sweep, NULL);
    CollisionObject_Update(self->ray);
    CastRay(self);
    if (BIT_OF(self->ray->collFlags, 0, 5)) {
        hit = (RayHit *)self->ray->hit;
        self->hitNormal = hit->normal;
        VEC4_SET(&off, s_pushOut * hit->normal.x, s_pushOut * hit->normal.y, s_pushOut * hit->normal.z, 1.0f);
        VEC4_SET(&tmp, hit->point.x + off.x, hit->point.y + off.y, hit->point.z + off.z, 1.0f);
        p = tmp;
        SoultreeObject_SetPositionIn(self->model, NULL, &p);
        SoultreeObject_UpdateSearch(self->model);
        self->sweep[0] = p;
    } else {
        self->sweep[0] = self->sweep[1];
    }
}

void PhysicsObject_Settle(PhysicsObject *self, float dt);

static inline void PhysicsObject_Measure(PhysicsObject *self)
{
    self->maxSpeed = Length3(&self->body->field_80);
    self->maxSpin = Length3(&self->body->field_90);
}

/* 0x00170ca0 (1044 B) vtable slot 12: nothing while the game is paused.
   An awake body either bounces (Resolve), or is stepped in parts of at
   most 1/60 s with the spring collision model, tracking the largest
   impulse components and speeds; then it settles. */
int PhysicsObject_Tick(PhysicsObject *self, float dt)
{
    Vec4         unused0, unused1;
    PhysicsRigidBody *body;
    float        t, step, len;

    if (GAME_PAUSED() != 0)
        return 1;
    static float s_maxStep = 0.016666668f;                  /* 0x0048a2b8, guarded */
    Vec4_Default(&unused0);
    Vec4_Default(&unused1);
    static u32   s_unused = 0xffffffff;                     /* 0x0048a2c0, never read */
    (void)s_unused;
    self->maxSpeed = 0.0f;
    self->maxSpin = 0.0f;
    if (self->body->awake != 0) {
        if (self->bounces != 0 && self->bouncing != 0) {
            PhysicsObject_Resolve(self, dt);
            PhysicsObject_Measure(self);
        } else if (self->bounces != 0 && self->bouncing != 0) {
            /* never reached: the original repeats the test */
        } else {
            VIRTUAL_CALL(self->detection, base.vptr, RB_SLOT_STEP, void (*)(SpringCollisionDetectionModel *, float))(
                self->detection, dt);
            t = 0.0f;
            step = FMIN(dt, s_maxStep);       /* min.s */
            self->impulse = s_origin;
            while (t < dt) {
                VIRTUAL_CALL(self, base.vptr, PO_SLOT_STEP, void (*)(PhysicsObject *, float))(self, step);
                VIRTUAL_CALL(self->springs, base.vptr, RB_SLOT_STEP, void (*)(SpringCollisionModel *, float))(
                    self->springs, step);
                body = self->body;
                if (!(FABSF(body->field_180.x) <= FABSF(self->impulse.x)))
                    self->impulse.x = self->body->field_180.x;
                if (!(FABSF(self->body->field_180.y) <= FABSF(self->impulse.y)))
                    self->impulse.y = self->body->field_180.y;
                if (!(FABSF(self->body->field_180.z) <= FABSF(self->impulse.z)))
                    self->impulse.z = self->body->field_180.z;
                RB_CALL(self->body, RB_SLOT_STEP, void (*)(PhysicsRigidBody *, float))(self->body, step);
                len = Length3(&self->body->field_80);
                self->maxSpeed = FMAX(self->maxSpeed, len);
                len = Length3(&self->body->field_90);
                self->maxSpin = FMAX(self->maxSpin, len);
                t = t + step;
                step = FMIN(s_maxStep, dt - t);
            }
            PhysicsObject_Sweep(self);
            PhysicsObject_UpdateSearch(self);
            CollisionObject_Update(self->meshColl);
            CollisionObject_Update(self->shapeColl);
            if (self->bounces != 0) {
                if (self->springs->onGround != 0)
                    self->airTime = 0.0f;
                else
                    self->airTime = self->airTime + dt;
                if (!(self->airTime <= self->bounceDelay))
                    self->bouncing = 1;
            }
        }
        PhysicsObject_Settle(self, dt);
    }
    self->geomPrepared = 0;
    return GameObject_Tick(&self->base, dt);
}

/* 0x001710c0 (16 B, missing from the catalog) vtable slot 14 */
int PhysicsObject_PrepareGeom(PhysicsObject *self)
{
    self->geomPrepared = 1;
    return GameObject_PrepareGeom(&self->base);
}

/* the vector temporaries of the step (a class each, inlined) */
struct PO_Vec4Mul : Vec4 {
    PO_Vec4Mul(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x * b.x, a.y * b.y, a.z * b.z, 1.0f); }
};

/* |v| (sqrt.s; inlined) */
static inline float PO_Length(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* v's x, y and z scaled by k (inlined) */
static inline void PO_Scale3(Vec4 *v, float k)
{
    float x = v->x * k, y = v->y * k, z = v->z * k;

    v->x = x;
    v->y = y;
    v->z = z;
}

/* the body's force plus f (f by value; inlined) */
static inline void PO_AddForce(PhysicsRigidBody *b, Vec4 f)
{
    b->force.x = b->force.x + f.x;
    b->force.y = b->force.y + f.y;
    b->force.z = b->force.z + f.z;
}

/* the body's torque plus t (t by value; inlined) */
static inline void PO_AddTorque(PhysicsRigidBody *b, Vec4 t)
{
    b->torque.x = b->torque.x + t.x;
    b->torque.y = b->torque.y + t.y;
    b->torque.z = b->torque.z + t.z;
}

/* t (world, by value) as a torque in the body's model space (inlined) */
static inline void PO_AddWorldTorque(PhysicsRigidBody *body, Vec4 t)
{
    if (body->model != NULL) {
        Vec4 n, r;

        SoultreeObject_DirToLocal(&r, body->model, &t);
        n = r;
        body->torque.x = body->torque.x + n.x;
        body->torque.y = body->torque.y + n.y;
        body->torque.z = body->torque.z + n.z;
    }
}

/* 0x001710d0 (1316 B, missing from the catalog) vtable slot 28: the forces
   of one step (dt is not used). Gravity, then air drag (-airDrag * speed^2
   along the velocity) and spin drag (-spinDrag per component). In water
   (the surface above the body's height less floatOffset) also water drag,
   water spin drag, buoyancy (up, proportional to the depth, at most
   springs->maxDepth) and a torque that turns axisB towards
   s_axisY. */
void PhysicsObject_Step(PhysicsObject *self, float dt)
{
    Vec4  axisA, axisB, surface, dir, spinForce, lift, upright;
    float k, depth, sub;

    Vec4_Default(&axisA);
    Vec4_Default(&axisB);
    Vec4_Default(&surface);
    Vec4_Default(&dir);
    Vec4_Default(&spinForce);
    Vec4_Default(&lift);
    Vec4_Default(&upright);
    SelectiveGravityModel_Apply(self->gravity, dt);
    Normalize3(&dir, &self->body->velocity);
    self->body->speed = PO_Length(&self->body->velocity);
    k = self->body->speed * (-self->airDrag * self->body->speed);
    dir = Vec4Scaled(dir, k);
    PO_AddForce(self->body, dir);
    spinForce = PO_Vec4Mul(Vec4Make(-self->spinDrag.x, -self->spinDrag.y, -self->spinDrag.z, 1.0f),
                           self->body->spin);
    PO_AddTorque(self->body, spinForce);
    if (self->water != NULL) {
        surface = self->body->position;
        Water_GetHeight((struct Water *)self->water, &surface, NULL, 0);
        depth = surface.y - (self->body->position.y - self->floatOffset);
        if (!(depth <= 0.0f)) {
            if (self->inWater == 0)
                self->enteredWater = 1;
            else
                self->enteredWater = 0;
            self->inWater = 1;
            Normalize3(&dir, &self->body->velocity);
            k = self->body->speed * (-self->waterDrag * self->body->speed);
            dir = Vec4Scaled(dir, k);
            PO_AddForce(self->body, dir);
            k = -self->waterSpinDrag;
            spinForce = Vec4Scaled(self->body->spin, k);
            PO_AddTorque(self->body, spinForce);
            lift.x = 0.0f;
            sub = FMIN(self->springs->maxDepth, depth);  /* min.s */
            lift.y = self->gravity->gravity * (self->body->mass * (self->buoyancy * sub));
            lift.z = 0.0f;
            PO_AddForce(self->body, lift);
            SoultreeObject_GetAxesIn(self->body->model, NULL, &axisA, &axisB);
            VU0_Cross(&upright, &axisB, &s_axisY);
            PO_Scale3(&upright, self->righting);
            PO_AddWorldTorque(self->body, upright);
        } else {
            self->inWater = 0;
            self->enteredWater = 0;
        }
    } else {
        self->inWater = 0;
        self->enteredWater = 0;
    }
}

/* the inlined ramp of Settle: from a at t0 to b at t1, clamped between
   them; 0 when t1 == t0 (Settle passes 2 x t0 for t1) */
static inline float Ramp(float t, float t0, float t1, float a, float b)
{
    float v;

    if (!(t1 == t0)) {
        v = a + ((t - t0) * (b - a)) / (t1 - t0);
        if (!(b <= a)) {
            if (!(v <= b))
                v = b;
            else if (v < a)
                v = a;
        } else {
            if (v < b)
                v = b;
            else if (!(v <= a))
                v = a;
        }
        return v;
    }
    return 0.0f;
}

static inline void SetXYZ(Vec4 *v, float f)
{
    v->x = f;
    v->y = f;
    v->z = f;
    v->w = 1.0f;
}

/* 0x00171600 (1256 B) while the body lies on the ground (and does not
   bounce) restTimer runs up to 2 x settleTime, else back down to 0; the
   drags ramp between their base and rest values on it. Each spin drag
   component is set to all three, so the z ramp wins (as in the
   original). The body sleeps once slow on the ground, or on the ground
   and not drawn when sleepOffscreen is set. */
void PhysicsObject_Settle(PhysicsObject *self, float dt)
{
    float spin;

    if (self->settleTime > 0.0f) {
        if (!(self->bounces != 0 && self->bouncing != 0) && self->springs->onGround != 0) {
            self->restTimer = self->restTimer + dt;
            self->restTimer = FMIN(self->restTimer, 2.0f * self->settleTime);
        } else {
            self->restTimer = self->restTimer - dt;
            self->restTimer = FMAX(self->restTimer, 0.0f);
        }
        SetXYZ(&self->spinDrag, Ramp(self->restTimer, self->settleTime, 2.0f * self->settleTime, self->spinDragBase.x,
                                     self->spinDragRest.x));
        SetXYZ(&self->spinDrag, Ramp(self->restTimer, self->settleTime, 2.0f * self->settleTime, self->spinDragBase.y,
                                     self->spinDragRest.y));
        SetXYZ(&self->spinDrag, Ramp(self->restTimer, self->settleTime, 2.0f * self->settleTime, self->spinDragBase.z,
                                     self->spinDragRest.z));
        self->airDrag = Ramp(self->restTimer, self->settleTime, 2.0f * self->settleTime, self->airDragBase,
                             self->airDragRest);
    }
    {
        const Vec4 *s = &self->body->spin;

        spin = SQRTF(s->x * s->x + s->y * s->y + s->z * s->z);
    }
    if (self->body->speed < self->sleepSpeed && spin < self->sleepSpin &&
        self->maxSpeed < self->sleepMaxSpeed && self->maxSpin < self->sleepMaxSpin &&
        self->springs->onGround != 0) {
        RB_CALL(self->body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->body, 0);
    } else if (self->sleepOffscreen != 0 && self->geomPrepared == 0 &&
               self->springs->onGround != 0) {
        RB_CALL(self->body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->body, 0);
        RB_CALL(self->body, RB_SLOT_47, void (*)(PhysicsRigidBody *))(self->body);
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x004205b8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004205d0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004205e8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004205f8 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x00420620 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x00420640 */
static const void *PhysicsObject_typeinfo_bases[] = {        /* 0x00420650 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsObject_typeinfo[2] = { "PhysicsObject", PhysicsObject_typeinfo_bases };       /* 0x00420678 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *PhysicsObject_vtable[] = {              /* 0x00453210 */
    (void *)PhysicsObject_typeinfo, 0, (void *)PhysicsObject_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)PhysicsObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)PhysicsObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PhysicsObject_Tick, (void *)GameObject_Slot13,
    (void *)PhysicsObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PhysicsObject_SetPhysics, (void *)PhysicsObject_Step,
    (void *)PhysicsObject_Place,
};

/* wrecker2.cpp - curated reconstruction of TU "wrecker2.cpp"
 * (0x1ede70-0x1f095f, asserts at 0x4288e0): Wrecker (see
 * curated/wrecker.h), the rider thrown off the quad. TireModel.cpp ends
 * before it; AirborneControlModel.cpp follows at 0x1f0960.
 *
 * QuadzillaRider builds it: Init (the body, gravity, the spring points'
 * model and a ray), the points on the bones (AddPoint; AddFloatPoint for
 * the buoyancy), the detection, the collision mesh and the motions of
 * each set. Separate throws the rider off in one direction (a random
 * separation motion of that kind); Tick then plays the separation until
 * near its end, launches the body (with the quad's motion, or the
 * animation's) and runs it through the air, bounce and swim sets.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/wrecker.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/buoyancy_model.h"
#include "curated/bounding_box_tree.h"  /* SoultreeCollisionObject_* */
#include "curated/soultree.h"
#include "curated/psx_render.h"         /* Mem_*, memset */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/quadzilla_game.h"     /* QuadzillaGame (g_gameConfig) */
#include "curated/quad_vehicle.h"       /* QuadVehicle.candidates */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

extern PhysicsRigidBody *PhysicsRigidBody_ctor(PhysicsRigidBody *self, int active); /* FUN_001465f0 */
extern SelectiveGravityModel *SelectiveGravityModel_ctor(SelectiveGravityModel *self, int active); /* FUN_00164220 */
extern SpringCollisionModel *SpringCollisionModel_ctor(SpringCollisionModel *self, int active); /* FUN_00193f60 */
extern void  SpringCollisionModel_Alloc(SpringCollisionModel *self, s32 capacity); /* 0x00194190 */
extern void  SpringCollisionModel_SetBody(SpringCollisionModel *self, PhysicsRigidBody *body); /* FUN_001942b0 */
extern void  SpringCollisionModel_SetFriction(SpringCollisionModel *self, s32 surface,
                                              float friction);                  /* 0x001943b0 */
extern void  SpringCollisionModel_AddPoint(SpringCollisionModel *self, const Vec4 *p, s32 flag,
                                           SoultreeNode *node, float radius);   /* 0x001943d0 */
extern SpringCollisionDetectionModel *SpringCollisionDetectionModel_ctor(
    SpringCollisionDetectionModel *self, int active);                           /* FUN_00193720 */
extern void  SpringCollisionDetectionModel_Init(SpringCollisionDetectionModel *self,
                                                SpringCollisionModel *springs,
                                                struct Terrain *terrain, s32 dynamic, s32 fixed,
                                                const Vec4 *origin, void *space); /* 0x00193830 */
extern void  SpringCollisionDetectionModel_OnContact(CollisionObject *self,
                                                     CollisionObject *other);   /* 0x00193060 */
extern void  SoultreeObject_SetPositionInVal(SoultreeObject *self, SoultreeObject *space,
                                             const Vec4 *p);                    /* 0x00165820 */
extern void  SoultreeObject_GetPositionIn(SoultreeObject *self, SoultreeObject *space, Vec4 *p); /* 0x00165af0 */
extern SoultreeObject *SoultreeObject_FindByName(SoultreeObject *self, const char *name); /* 0x001668b0 */
extern void  Character_ResetPose(Character *self);                              /* 0x0013e960 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern void  QuadWaterSplashParticleEmitter_Splash(struct QuadWaterSplashParticleEmitter *self,
                                                   const Vec4 *pos, const Vec4 *vel,
                                                   float scale);                /* 0x001dc0a0 */
struct QuadzillaCollisionSoundEmitter;
extern int   QuadzillaCollisionSoundEmitter_Splash(struct QuadzillaCollisionSoundEmitter *self,
                                                   float volume);  /* 0x002cdad0 */
extern int   SelectiveGravityModel_Apply(SelectiveGravityModel *self, float step); /* FUN_00164390: adds
                                                                                   -mass x gravity to
                                                                                   each body's force */
extern void  SoultreeObject_GetMatrixIn(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00165cd0 */
extern void  SoultreeObject_SetMatrix(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00164c00 */
extern void  SoultreeObject_TranslateIn(SoultreeObject *self, SoultreeObject *space,
                                        const Vec4 *d);                         /* 0x00165a10 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x00166400 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *p); /* 0x00166510 */
extern void  SoultreeObject_UpdateSearch(SoultreeObject *self);                 /* 0x00168120 */
extern void  Character_Update(Character *self, float dt, int mirrored, const s32 *skip); /* 0x0013d7a0 */
extern void  Character_BlendToTime(Character *self, CharacterMotion *e, int keepPhase,
                                   float blend);                                /* 0x0013ec20 */
extern void  Water_Disturb(struct Water *self, const Vec4 *pos, float amount);   /* 0x00199f80 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "wrecker2.cpp";

void  Wrecker_SetInertia(Wrecker *self);
void  Wrecker_Splash(Wrecker *self, float dt);
void  Wrecker_Animate(Wrecker *self, float dt);
void  Wrecker_Simulate(Wrecker *self, float dt);
void  Wrecker_Launch(Wrecker *self, float dt, s32 fromAnim);
void  Wrecker_Anchor(Wrecker *self);

#define WRECKER_VTABLE          (Wrecker_vtable)

#define GO_VCALL(o, slot, T)    VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define NODE_DEACTIVATE(c)      VIRTUAL_CALL(&((c))->node, vptr, GO_SLOT_DEACTIVATE, void (*)(GameObject *))( \
                                    &(c)->node)
#define RB_SLOT_SET_FIELD40     0x90    /* 34 (const Vec4 *) */
#define RB_SLOT_SET_FIELD50     0x94    /* 35 (const Vec4 *) */
#define RIDER_QUAD(r)           (*(u8 **)((u8 *)(r) + 0x238))   /* QuadzillaRider: its quad */
#define QUAD_COLLISION_SOUND    0x9d4   /* QuadzillaVehicle.collisionSound */
#define NODE_ACTIVATE(c)        VIRTUAL_CALL(&((c))->node, vptr, GO_SLOT_ACTIVATE, void (*)(GameObject *))( \
                                    &(c)->node)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define EV_RACERS(e)            (*(u8 **)((u8 *)(e) + 0x40))    /* QuadzillaRacers: +0x34 the
                                                                   quads, +0x88 their count */
#define QS_NETWORK              0x7d8   /* u8: a network game */
#define QS_PAD_USED             0x554   /* u8 a pad slot */

/* the vector header (static initializer 0x0044ed90) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a71f0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7200 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7210 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7220 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* min.s (inlined) */
static inline float FMin(float a, float b)
{
    return (a < b) ? a : b;
}

/* k v, a +- b, w 1 (inlined) */
static inline void Scale3(Vec4 *out, const Vec4 *v, float k)
{
    out->x = k * v->x;
    out->y = k * v->y;
    out->z = k * v->z;
    out->w = 1.0f;
}

static inline void Add3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = b->x + a->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
    out->w = 1.0f;
}

static inline void Sub3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
    out->w = 1.0f;
}

/* a x b, w 0 (VU0 outer product) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(r, a, b);
#else
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* xyz == xyz (inlined) */
#define Vec4_Equal3(a, b) ((a)->x == (b)->x && (a)->y == (b)->y && (a)->z == (b)->z)

/* v / |v| (VU0 rsqrt), w kept */
static inline void Normalize3(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float inv = 1.0f / SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z);

    out->x = v->x * inv;
    out->y = v->y * inv;
    out->z = v->z * inv;
    out->w = v->w;
#endif
}

/* the inverse of a rigid transform: the rotation transposed (the rows'
   w kept), the position -p R^T (VU0) */
static inline void Mat_InvertRigid(Vec4 *out, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_INVERT_RIGID(out, m);
#else
    Vec4 r[4];
    s32  i;

    r[0].x = m[0].x; r[0].y = m[1].x; r[0].z = m[2].x; r[0].w = m[0].w;
    r[1].x = m[0].y; r[1].y = m[1].y; r[1].z = m[2].y; r[1].w = m[1].w;
    r[2].x = m[0].z; r[2].y = m[1].z; r[2].z = m[2].z; r[2].w = m[2].w;
    r[3].x = -(m[3].x * r[0].x + m[3].y * r[1].x + m[3].z * r[2].x);
    r[3].y = -(m[3].x * r[0].y + m[3].y * r[1].y + m[3].z * r[2].y);
    r[3].z = -(m[3].x * r[0].z + m[3].y * r[1].z + m[3].z * r[2].z);
    r[3].w = m[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* out = a x b, 4 x 4 (rows; VU0) */
static inline void Mat_Mul4(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL(out, a, b);
#else
    Vec4 r[4];
    s32  i;

    for (i = 0; i < 4; i++) {
        r[i].x = a[i].x * b[0].x + a[i].y * b[1].x + a[i].z * b[2].x + a[i].w * b[3].x;
        r[i].y = a[i].x * b[0].y + a[i].y * b[1].y + a[i].z * b[2].y + a[i].w * b[3].y;
        r[i].z = a[i].x * b[0].z + a[i].y * b[1].z + a[i].z * b[2].z + a[i].w * b[3].z;
        r[i].w = a[i].x * b[0].w + a[i].y * b[1].w + a[i].z * b[2].w + a[i].w * b[3].w;
    }
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* 0x001ede70 (312 B) */
Wrecker *Wrecker_ctor(Wrecker *self, int active)
{
    Vec4 *v;
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = WRECKER_VTABLE;
    VU0_SET_DEFAULT_ARRAY(self->field_70, self->root);
    Vec4_Default(&self->peakAccel);
    Vec4_Default(&self->peakImpulse);
    self->water = NULL;
    self->terrain = NULL;
    self->springs = NULL;
    self->buoyancy = NULL;
    self->candidates = NULL;
    self->sepMotions = NULL;
    self->sepMotionCount = 0;
    self->sepKindCount[0] = 0;
    self->sepKindCount[1] = 0;
    self->sepKindCount[2] = 0;
    self->sepKindCount[3] = 0;
    self->airMotions = NULL;
    self->airMotionCount = 0;
    self->bounceMotions = NULL;
    self->bounceMotionCount = 0;
    self->swimMotions = NULL;
    self->swimMotionCount = 0;
    self->paired = NULL;
    self->pairedCount = 0;
    self->state = WRECKER_OFF;
    self->motionSet = 0.0f;
    self->lastMotionSet = 0.0f;
    self->landed = 0;
    self->field_16c = 0;
    self->field_170 = 0;
    self->anchored = 0;
    self->motion = 0;
    self->blendTime = 0.5f;
    self->linearDrag = 0.03f;
    self->angularDrag = 0.0f;
    self->speedChange = 0.0f;
    self->wasInWater = 0;
    self->splash = NULL;
    self->peakAccel = s_origin;
    self->peakImpulse = s_origin;
    self->bodyColl = NULL;
    for (i = 0; i < 6; i++)
        self->sepKindCount[i] = 0;
    return self;
}

/* 0x001edfb0 (220 B) */
Wrecker *Wrecker_dtor(Wrecker *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = WRECKER_VTABLE;
        if (self->bounceMotions != NULL)
            Mem_Free(self->bounceMotions, kFile, 89);
        if (self->airMotions != NULL)
            Mem_Free(self->airMotions, kFile, 93);
        if (self->swimMotions != NULL)
            Mem_Free(self->swimMotions, kFile, 97);
        if (self->sepMotions != NULL)
            Mem_Free(self->sepMotions, kFile, 101);
        if (self->paired != NULL)
            Mem_Free(self->paired, kFile, 105);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ee090 (1008 B) the rider's model parked 120 ft up; the gravity, the
   body (150 lb: 4.66 slugs), the spring model (60 points, no springs, the
   depth pushed out), over water the buoyancy, the root bone, the ray. The
   collision file and the space are LoadCollision's and CreateDetection's
   (not used here) */
Wrecker *Wrecker_Init(Wrecker *self, Character *rider, struct Terrain *terrain,
                      struct Water *water, PhysicsRigidBody *quadBody,
                      const char *colFile, void *space)
{
    Vec4 park;
    GameObject *go;
    void *mem;

    (void)colFile;
    (void)space;
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    GameObject_Self(&self->base);
    self->rider = rider;
    VEC4_SET(&park, 0.0f, 120.0f, 0.0f, 1.0f);
    SoultreeObject_SetPositionInVal(self->rider->model, NULL, &park);
    self->terrain = terrain;
    self->water = water;
    self->quadBody = quadBody;

    mem = Mem_New(sizeof(SelectiveGravityModel), kFile, 128);
    self->gravity = (mem != NULL) ? SelectiveGravityModel_ctor((SelectiveGravityModel *)mem, 1)
                                  : (SelectiveGravityModel *)mem;
    GO_VCALL(self->gravity, GRAV_SLOT_INIT, void (*)(SelectiveGravityModel *, s32))(self->gravity, 1);
    GameObject_AddChild(&self->base, &self->gravity->base, 2);

    mem = Mem_New(sizeof(PhysicsRigidBody), kFile, 132);
    self->body = (mem != NULL) ? PhysicsRigidBody_ctor((PhysicsRigidBody *)mem, 1)
                               : (PhysicsRigidBody *)mem;
    GO_VCALL(self->body, GO_SLOT_SELF, GameObject *(*)(PhysicsRigidBody *))(self->body);
    GameObject_AddChild(&self->base, &self->body->base, 2);

    mem = Mem_New(sizeof(SpringCollisionModel), kFile, 136);
    self->springs = (mem != NULL) ? SpringCollisionModel_ctor((SpringCollisionModel *)mem, 1)
                                  : (SpringCollisionModel *)mem;
    SpringCollisionModel_Alloc(self->springs, 60);
    GameObject_AddChild(&self->base, &self->springs->base, 2);

    GO_VCALL(self->body, RB_SLOT_SET_MODEL, void (*)(PhysicsRigidBody *, SoultreeNode *))(
        self->body, self->rider->model);
    GO_VCALL(self->gravity, GRAV_SLOT_ADD_BODY,
             void (*)(SelectiveGravityModel *, PhysicsRigidBody *))(self->gravity, self->body);
    GO_VCALL(self->body, RB_SLOT_SET_MASS, void (*)(PhysicsRigidBody *, float))(self->body,
                                                                                4.658385f);
    self->body->maxSpin2 = 5.0f;
    Wrecker_SetInertia(self);
    self->body->awake = 0;
    GO_VCALL(self->body, RB_SLOT_SET_FIELD50, void (*)(PhysicsRigidBody *, const Vec4 *))(
        self->body, (const Vec4 *)&s_origin.x);
    GO_VCALL(self->body, RB_SLOT_SET_FIELD40, void (*)(PhysicsRigidBody *, const Vec4 *))(
        self->body, (const Vec4 *)&s_origin.x);
    GO_VCALL(self->body, RB_SLOT_47, void (*)(PhysicsRigidBody *))(self->body);
    SpringCollisionModel_SetBody(self->springs, self->body);
    self->springs->useSprings = 0;
    self->springs->pushOut = 1;
    self->springs->pushLinear = 0.25f;

    if (self->water) {
        mem = Mem_New(0x70, kFile, 167);
        self->buoyancy = (mem != NULL) ? BuoyancyModel_ctor((BuoyancyModel *)mem, 1)
                                       : (BuoyancyModel *)mem;
        BuoyancyModel_SetBody(self->buoyancy, self->body, water);
        BuoyancyModel_SetParams(self->buoyancy, 1.0f, 5.0f, 0.1f, 0.4f, 0.3f, 58.6664f, -5.0f);
        GameObject_AddChild(&self->base, (GameObject *)self->buoyancy, (u32)-1);
    }
    SpringCollisionModel_SetFriction(self->springs, 0, 0.2f);
    self->rootBone = self->rider->model->firstChild;
    self->springs->field_34 = 1;
    self->body->field_338 = 1;

    mem = Mem_New(0x120, kFile, 183);
    self->ray = (mem != NULL) ? DynamicRayCollisionObject_ctor((CollisionObject *)mem, 1)
                              : (CollisionObject *)mem;
    DynamicRayCollisionObject_SetFlags(self->ray, 2);
    go = UPCAST_M(self->ray, node);
    GameObject_AddChild(&self->base, go, 2);
    self->ray->owner = self;
    DynamicRayCollisionObject_SetRays(self->ray, 1, NULL, NULL);
    VIRTUAL_CALL(self->ray, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(self->ray);
    CollisionObject_SetGroupMode(self->ray, 1);
    CollisionObject_AddGroup(self->ray, g_collVehicle | g_collRider);
    self->ray->owner = self->springs;
    self->ray->field_7c = self->body;
    self->ray->onContact = SpringCollisionDetectionModel_OnContact;
    return self;
}

/* 0x001ee480 (252 B) the rider's collision mesh (file, on the model's
   nodes): a target of physics bodies and riders, the body's; placed in
   space, off until a wreck */
void Wrecker_LoadCollision(Wrecker *self, void *space, const char *file, SoultreeNode *model)
{
    void *mem;
    GameObject *go;

    mem = Mem_New(0x200, kFile, 204);
    self->bodyColl = (mem != NULL) ? SoultreeCollisionObject_ctor((CollisionObject *)mem, 1)
                                   : (CollisionObject *)mem;
    SoultreeCollisionObject_SetFlags(self->bodyColl, 4);
    self->bodyColl->field_80 = g_collPhysicsBody | g_collRider;
    self->bodyColl->field_7c = self->body;
    SoultreeCollisionObject_Load(self->bodyColl, model, file);
    self->bodyColl->field_74 = (s32)self;
    SoultreeCollisionObject_00330270(self->bodyColl);
    NODE_DEACTIVATE(self->bodyColl);
    CollisionObject_Place(self->bodyColl, space, 2);
    go = UPCAST_M(self->bodyColl, node);
    GameObject_AddChild(&self->base, go, 2);
}

/* 0x001ee580 (168 B) the spring points' detection (dynamic rays, on the
   terrain), its object a physics body and a rider */
void Wrecker_CreateDetection(Wrecker *self, void *space)
{
    void *mem;

    mem = Mem_New(sizeof(SpringCollisionDetectionModel), kFile, 218);
    self->detection = (mem != NULL)
        ? SpringCollisionDetectionModel_ctor((SpringCollisionDetectionModel *)mem, 1)
        : (SpringCollisionDetectionModel *)mem;
    SpringCollisionDetectionModel_Init(self->detection, self->springs, self->terrain, 1, 0,
                                       &s_origin, space);
    self->detection->coll->field_80 = g_collPhysicsBody | g_collRider;
    GameObject_AddChild(&self->base, &self->detection->base, 2);
}

/* 0x001ee630 (28 B) */
void Wrecker_SetCandidates(Wrecker *self, CollisionList *list)
{
    self->candidates = list;
    if (self->detection != NULL)
        self->detection->list = list;
}

/* 0x001ee650 (112 B) */
void Wrecker_AddBounceMotion(Wrecker *self, CharacterMotion *motion)
{
    self->bounceMotions = (CharacterMotion **)Mem_Realloc(
        self->bounceMotions, (self->bounceMotionCount + 1) * sizeof(CharacterMotion *), kFile, 234);
    self->bounceMotions[self->bounceMotionCount] = motion;
    self->bounceMotionCount++;
}

/* 0x001ee6c0 (152 B) */
s32 Wrecker_AddAirMotion(Wrecker *self, CharacterMotion *motion, s32 next)
{
    self->airMotions = (WreckerMotion *)Mem_Realloc(
        self->airMotions, (self->airMotionCount + 1) * sizeof(WreckerMotion), kFile, 241);
    self->airMotions[self->airMotionCount].motion = motion;
    self->airMotions[self->airMotionCount].next = next;
    self->airMotionCount++;
    return self->airMotionCount - 1;
}

/* 0x001ee760 (152 B) */
s32 Wrecker_AddSwimMotion(Wrecker *self, CharacterMotion *motion, s32 next)
{
    self->swimMotions = (WreckerMotion *)Mem_Realloc(
        self->swimMotions, (self->swimMotionCount + 1) * sizeof(WreckerMotion), kFile, 252);
    self->swimMotions[self->swimMotionCount].motion = motion;
    self->swimMotions[self->swimMotionCount].next = next;
    self->swimMotionCount++;
    return self->swimMotionCount - 1;
}

/* 0x001ee800 (236 B) */
s32 Wrecker_AddSepMotion(Wrecker *self, s32 kind, CharacterMotion *motion, s32 next)
{
    self->sepMotions = (WreckerSepMotion *)Mem_Realloc(
        self->sepMotions, (self->sepMotionCount + 1) * sizeof(WreckerSepMotion), kFile, 263);
    self->sepMotions[self->sepMotionCount].kind = kind;
    self->sepMotions[self->sepMotionCount].motion = motion;
    self->sepMotions[self->sepMotionCount].next = next;
    self->sepKindCount[kind]++;
    self->sepMotionCount++;
    return self->sepMotionCount - 1;
}

/* 0x001ee8f0 (144 B) an object the detection's and it never collide */
void Wrecker_AddPaired(Wrecker *self, CollisionObject *coll)
{
    self->paired = (CollisionObject **)Mem_Realloc(
        self->paired, (self->pairedCount + 1) * sizeof(CollisionObject *), kFile, 277);
    self->paired[self->pairedCount] = coll;
    self->pairedCount++;
    CollisionObject_AddPair(self->detection->coll, coll);
    CollisionObject_AddPair(coll, self->detection->coll);
}

/* 0x001ee980 (8 B) */
void Wrecker_SetField170(Wrecker *self, struct CollisionObject *coll)
{
    self->field_170 = (s32)coll;
}

/* a direction turned into world space from a node's frame, as a temporary */
struct WreckToWorld : Vec4 {
    WreckToWorld(SoultreeObject *n, const Vec4 *v) { SoultreeObject_DirToWorld(this, n, v); }
};

/* a world push added to a body's momentum and velocity (inlined; w by value) */
static inline void Wreck_Push(PhysicsRigidBody *b, Vec4 w)
{
    b->field_180.x += w.x;
    b->field_180.y += w.y;
    b->field_180.z += w.z;
    b->velocity.x += w.x;
    b->velocity.y += w.y;
    b->velocity.z += w.z;
}

/* 0x001ee990 (2784 B) the wreck's frame. Air, bounce, swim: the mesh on,
   the physics, the next set (air: grounded to bounce, in water to swim;
   bounce: on a vehicle a nudge, in water to swim; swim: grounded to
   bounce; each the motion's next or a random one), the root bone noted,
   the motion, the model anchored once a blend is done. Separating: the
   physics and the motion, the launch near its end (to air), on the
   ground (not a vehicle) or in water at once. Off: the motion only.
   Wrecked, the splash and the mesh follows */
void Wrecker_Tick(Wrecker *self, float dt)
{
    CollisionObject *c;
    CharacterMotion *cur;
    Vec4 nudge, tmp;
    float left;
    s32 next;

    GameObject_Tick(&self->base, dt);
    self->touching = 0;
    self->peakImpulse = s_origin;
    switch (self->state) {
    case WRECKER_OFF:
        self->landed = 0;
        self->anchored = 0;
        self->body->awake = 0;
        self->motionSet = 0.0f;
        Wrecker_Animate(self, dt);
        break;
    case WRECKER_SEPARATING:
        self->motionSet = WRECKER_SET_SEP;
        Wrecker_Simulate(self, dt);
        SoultreeObject_GetMatrixIn(self->rootBone, NULL, self->root);
        Wrecker_Animate(self, dt);
        cur = self->rider->current;
        left = (cur != NULL) ? cur->motion->duration - self->rider->time : 0.0f;
        if (left <= self->blendTime) {
            Wrecker_Launch(self, dt, 1);
            self->body->awake = 1;
            next = self->sepMotions[self->motion].next;
            if (next >= 0)
                self->motion = next;
            else
                self->motion = Random_Range(0, self->airMotionCount - 1);
            self->state = WRECKER_AIR;
        }
        if (self->buoyancy != NULL && self->buoyancy->inWater) {
            Wrecker_Launch(self, dt, 0);
            self->body->awake = 1;
            self->motion = Random_Range(0, self->swimMotionCount - 1);
            self->state = WRECKER_SWIM;
        } else {
            if (self->springs->onGround &&
                ((c = self->springs->lastContact) == NULL || !(c->field_80 & g_collVehicle))) {
                Wrecker_Launch(self, dt, 0);
                self->body->awake = 1;
                self->motion = Random_Range(0, self->bounceMotionCount - 1);
                self->state = WRECKER_BOUNCE;
            }
        }
        self->lastBlend = self->rider->blendTime;
        break;
    case WRECKER_AIR:
    case WRECKER_BOUNCE:
    case WRECKER_SWIM:
        if (self->state == WRECKER_AIR)
            self->motionSet = WRECKER_SET_AIR;
        else if (self->state == WRECKER_BOUNCE)
            self->motionSet = WRECKER_SET_BOUNCE;
        else
            self->motionSet = WRECKER_SET_SWIM;
        NODE_ACTIVATE(self->bodyColl);
        Wrecker_Simulate(self, dt);
        if (self->state == WRECKER_AIR) {
            if (self->springs->onGround) {
                next = self->airMotions[self->motion].next;
                if (next >= 0)
                    self->motion = next;
                else
                    self->motion = Random_Range(0, self->bounceMotionCount - 1);
                self->state = WRECKER_BOUNCE;
            } else if (self->buoyancy != NULL && self->buoyancy->inWater) {
                next = self->airMotions[self->motion].next;
                if (next >= 0)
                    self->motion = next;
                else
                    self->motion = Random_Range(0, self->swimMotionCount - 1);
                self->state = WRECKER_SWIM;
            }
        } else if (self->state == WRECKER_BOUNCE) {
            if (self->springs->onGround && (c = self->springs->lastContact) != NULL &&
                (c->field_80 & g_collVehicle)) {
                VEC4_SET(&nudge, 0.25f, 0.0f, 0.0f, 1.0f);
                tmp = WreckToWorld(self->body->model, &nudge);
                Wreck_Push(self->body, tmp);
            }
            if (self->buoyancy != NULL && self->buoyancy->inWater) {
                self->motion = Random_Range(0, self->swimMotionCount - 1);
                self->state = WRECKER_SWIM;
            }
        } else if (self->state == WRECKER_SWIM && self->springs->onGround) {
            next = self->swimMotions[self->motion].next;
            if (next >= 0)
                self->motion = next;
            else
                self->motion = Random_Range(0, self->bounceMotionCount - 1);
            self->state = WRECKER_BOUNCE;
        }
        SoultreeObject_GetMatrixIn(self->rootBone, NULL, self->root);
        Wrecker_Animate(self, dt);
        if (self->anchored || self->rider->blendLength - self->rider->blendTime <= dt ||
            self->rider->blendTime < self->lastBlend) {
            Wrecker_Anchor(self);
            self->anchored = 1;
        }
        self->lastBlend = self->rider->blendTime;
        break;
    }
    if (self->state != WRECKER_OFF && self->state != WRECKER_SEPARATING) {
        Wrecker_Splash(self, dt);
        CollisionObject_Update(self->bodyColl);
    }
}

/* the index i within 0..n (inlined) */
static inline s32 ClampIndex(s32 i, s32 n)
{
    if (0 > i)
        i = 0;
    return (i < n) ? i : n;
}

/* 0x001ef470 (540 B) the motion set changed: blend into its motion (in
   the water, the swim churns it); the character steps */
void Wrecker_Animate(Wrecker *self, float dt)
{
    float set = self->motionSet;

    if (set != 0.0f) {
        if (set != self->lastMotionSet) {
            if (set == WRECKER_SET_SEP) {
                Character_BlendToTime(self->rider,
                                      self->sepMotions[ClampIndex(self->motion,
                                                                  self->sepMotionCount - 1)].motion,
                                      0, self->blendTime);
            } else if (set == WRECKER_SET_AIR) {
                Character_BlendToTime(self->rider,
                                      self->airMotions[ClampIndex(self->motion,
                                                                  self->airMotionCount - 1)].motion,
                                      0, self->blendTime);
            } else if (set == WRECKER_SET_BOUNCE) {
                Character_BlendToTime(self->rider,
                                      self->bounceMotions[ClampIndex(self->motion,
                                                                     self->bounceMotionCount - 1)],
                                      0, self->blendTime);
            } else {
                Character_BlendToTime(self->rider,
                                      self->swimMotions[ClampIndex(0, self->swimMotionCount - 1)].motion,
                                      0, self->blendTime);
                if (self->water != NULL)
                    Water_Disturb(self->water, &self->body->position, self->body->velocity.y / 10.0f);
            }
        }
        Character_Update(self->rider, dt, 0, NULL);
        SoultreeObject_UpdateSearch(self->rider->model);
    }
    self->lastMotionSet = self->motionSet;
}

/* |v| (inlined) */
static inline float Len3(const Vec4 *v)
{
    return SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z);
}

/* 0x001ef690 (1088 B) the physics in steps of 1/90 s at most: the
   detection, then each step the gravity (not while separating), the
   buoyancy and the springs (touching anything wakes the body), the body;
   the peaks of the spring impulses and of the accelerations kept. On the
   ground the drags, last */
void Wrecker_Simulate(Wrecker *self, float dt)
{
    PhysicsRigidBody *b;
    float speed0, step, t;
    Vec4 tmp;

    speed0 = Len3(&self->body->velocity);
    self->peakAccel = s_origin;
    self->peakImpulse = s_origin;
    GO_VCALL(self->detection, RB_SLOT_STEP, void (*)(SpringCollisionDetectionModel *, float))(
        self->detection, dt);
    SoultreeObject_PointToLocal(&tmp, self->body->model, &self->detection->centre);
    self->body->centreOfMass = tmp;
    t = 0.0f;
    step = FMIN(dt, 0.011111111f);
    while (t < dt) {
        if (self->state != WRECKER_SEPARATING)
            SelectiveGravityModel_Apply(self->gravity, step);
        if (self->buoyancy != NULL)
            GO_VCALL(self->buoyancy, RB_SLOT_STEP, int (*)(BuoyancyModel *, float))(
                self->buoyancy, step);
        GO_VCALL(self->springs, RB_SLOT_STEP, void (*)(SpringCollisionModel *, float))(
            self->springs, step);
        if (self->springs->onGround ||
            (self->buoyancy != NULL && self->buoyancy->inWater)) {
            self->body->awake = 1;
            self->touching = 1;
            self->landed = 1;
        }
        if (!(FABSF(self->body->field_180.x) <= FABSF(self->peakImpulse.x)))
            self->peakImpulse.x = self->body->field_180.x;
        if (!(FABSF(self->body->field_180.y) <= FABSF(self->peakImpulse.y)))
            self->peakImpulse.y = self->body->field_180.y;
        if (!(FABSF(self->body->field_180.z) <= FABSF(self->peakImpulse.z)))
            self->peakImpulse.z = self->body->field_180.z;
        GO_VCALL(self->body, RB_SLOT_STEP, void (*)(PhysicsRigidBody *, float))(self->body, step);
        t += step;
        step = FMIN(0.011111111f, dt - t);
        if (!(FABSF(self->body->field_80.x) <= FABSF(self->peakAccel.x)))
            self->peakAccel.x = self->body->field_80.x;
        if (!(FABSF(self->body->field_80.y) <= FABSF(self->peakAccel.y)))
            self->peakAccel.y = self->body->field_80.y;
        if (!(FABSF(self->body->field_80.z) <= FABSF(self->peakAccel.z)))
            self->peakAccel.z = self->body->field_80.z;
    }
    if (self->springs->onGround) {
        float k = 1.0f - self->angularDrag;

        b = self->body;
        b->spin.x *= k;
        b->spin.y *= k;
        b->spin.z *= k;
        {
            float k2 = 1.0f - self->linearDrag;

            b = self->body;
            b->velocity.x *= k2;
            b->velocity.y *= k2;
            b->velocity.z *= k2;
        }
    }
    {
        float now = Len3(&self->body->velocity);

        self->speedChange = FABSF(now - speed0);
    }
}

/* 0x001efad0 (188 B) a diagonal inertia of 10 x mass / 12 */
void Wrecker_SetInertia(Wrecker *self)
{
    Vec4 m[4], tmp[4], zero[4];
    float k;

    VU0_MATZERO(zero);
    VU0_MATASSIGN(tmp, zero);
    VU0_MATASSIGN(m, tmp);
    k = 10.0f * (self->body->mass / 12.0f);
    m[3].w = 1.0f;
    m[0].x = k;
    m[1].y = k;
    m[2].z = k;
    GO_VCALL(self->body, RB_SLOT_SET_INERTIA, void (*)(PhysicsRigidBody *, const Vec4 *))(
        self->body, m);
}

/* CollisionObject.collFlags as the original's bitfields (64-bit fields:
   a set bit is a daddiu constant, a cleared one goes through andi) */
typedef struct CollBits {
    u64 b0 : 1;
    u64 active : 1;
    u64 target : 1;
} CollBits;

/* 0x001efb90 (912 B) thrown off, kind WRECK_SEP_* (5: a random one): the
   detection's object on (not a target), the near lists to refresh (the
   local players' quads'), a random separation motion of the kind, the
   body at rest */
void Wrecker_Separate(Wrecker *self, s32 kind, s32 unused)
{
    CollisionObject *c;
    u8 *racers;
    CollisionList *list;
    s32 i, target, found;

    (void)unused;
    if (kind == 5)
        kind = Random_Range(0, 4);
    c = self->detection->coll;
    VIRTUAL_CALL(&(c)->node, vptr, GO_SLOT_ACTIVATE, void (*)(GameObject *))(&c->node);
    ((CollBits *)&self->detection->coll->collFlags)->active = 1;
    ((CollBits *)&self->detection->coll->collFlags)->target = 0;
    if (self->detection->list != NULL)
        self->detection->list->valid = 0;
    racers = EV_RACERS(GAME()->event);
    for (i = 0; i < *(s32 *)(racers + 0x88); i++) {
        if (((u8 *)GAME()->settings)[QS_NETWORK] == 0 || ((u8 *)GAME()->settings)[QS_PAD_USED + (u32)i] != 0) {
            list = (*(QuadVehicle ***)(racers + 0x34))[i]->candidates;
            if (list != NULL)
                list->valid = 0;
        }
    }
    self->field_70[0] = s_origin;
    self->field_70[1] = s_origin;
    target = Random_Range(0, self->sepKindCount[kind] - 1);
    self->motion = 0;
    found = -1;
    while (self->motion < self->sepMotionCount && found != target) {
        if (kind == self->sepMotions[self->motion].kind)
            found++;
        self->motion++;
    }
    self->motion--;
    self->state = WRECKER_SEPARATING;
    GO_VCALL(self->body, RB_SLOT_47, void (*)(PhysicsRigidBody *))(self->body);
    self->body->spin = s_origin;
    self->body->velocity = s_origin;
}

/* a direction turned into a node's frame, as a temporary */
struct WreckToLocal : Vec4 {
    WreckToLocal(SoultreeNode *n, const Vec4 *v) { SoultreeObject_DirToLocal(this, n, v); }
};

/* a's x, y and z plus d's, member by member (inlined) */
static inline void Wreck_AddTo(Vec4 *a, const Vec4 &d)
{
    a->x = a->x + d.x;
    a->y = a->y + d.y;
    a->z = a->z + d.z;
}

/* 0x001eff20 (1208 B) the body takes the quad's motion, plus (fromAnim)
   the root bone's since the Tick's start: its move over dt and its turn
   (the change of its y row, else of its z row); then a random spin of up
   to 2 about each axis */
void Wrecker_Launch(Wrecker *self, float dt, s32 fromAnim)
{
    Vec4 m[4];
    float k;

    if (fromAnim) {
        SoultreeObject_GetMatrixIn(self->rootBone, NULL, m);
        V4 d = V4_Row(&self->root[3]);
        d = V4_Row(&m[3]) - d;
        V4 oldY = V4_Row(&self->root[1]);
        V4 newY = V4_Row(&m[1]);
        V4 oldZ = V4_Row(&self->root[2]);
        V4 newZ = V4_Row(&m[2]);
        V4 w;
        if (!Vec4_Equal3(&oldY, &newY)) {
            Vec4_Cross(&w, &oldY, &newY);
        } else if (!Vec4_Equal3(&oldZ, &newZ)) {
            Vec4_Cross(&w, &oldZ, &newZ);
        } else {
            w = V4(0.0f, 0.0f, 0.0f, 1.0f);
        }
        k = 1.0f / dt;
        d = d * k;
        w = w * k;
        Vec4 lw_;
        lw_ = WreckToLocal(self->body->model, &w);
#define lw (*(V4 *)&lw_)
        *(V4 *)&self->body->velocity = *(V4 *)&self->quadBody->velocity + d;
        *(V4 *)&self->body->spin = *(V4 *)&self->quadBody->spin + lw;
    } else {
        self->body->velocity = self->quadBody->velocity;
        self->body->spin = self->quadBody->spin;
    }
    Wreck_AddTo(&self->body->spin, V4(4.0f * (4.656613e-10f * (float)rand()) - 2.0f, 4.0f * (4.656613e-10f * (float)rand()) - 2.0f,
                                      4.0f * (4.656613e-10f * (float)rand()) - 2.0f, 1.0f));
}
#undef lw

/* m's y and z rows made square to each other and unit, its x row their
   cross; the three rows' w cleared (inlined) */
static inline void Wreck_SquareUp(Vec4 *m)
{
    V4 y = V4(m[1].x, m[1].y, m[1].z, 1.0f);
    V4 z = V4(m[2].x, m[2].y, m[2].z, 1.0f);
    V4 x;

    z.SetNormalized(z);
    x.SetCross(y, z);
    x.SetNormalized(x);
    y.SetCross(z, x);
    m[0].w = 0.0f;
    m[1].w = 0.0f;
    m[2].w = 0.0f;
    m[0].x = x.x;
    m[0].y = x.y;
    m[0].z = x.z;
    m[1].x = y.x;
    m[1].y = y.y;
    m[1].z = y.z;
    m[2].x = z.x;
    m[2].y = z.y;
    m[2].z = z.z;
}

/* 0x001f03e0 (856 B) the model moved (and turned, orthonormal again) so
   the root bone is back where it was at the Tick's start (root): a blend
   of the motions does not move the body */
void Wrecker_Anchor(Wrecker *self)
{
    Vec4 m[4];

    SoultreeObject_GetMatrixIn(self->rootBone, NULL, m);
    V4 was = V4_Row(&self->root[3]);
    Vec4 d[4];

    Mat_InvertRigid(m, m);
    Mat_Mul4(d, m, self->root);
    SoultreeObject_GetMatrixIn(self->rider->model, NULL, m);
    Mat_Mul4(m, m, d);
    Wreck_SquareUp(m);
    SoultreeObject_SetMatrix(self->rider->model, NULL, m);
    V4 at;

    SoultreeObject_GetPositionIn(self->rootBone, NULL, &at);
    V4 off = was - at;

    SoultreeObject_TranslateIn(self->rider->model, NULL, &off);
}

/* 0x001f0740 (116 B) back on the quad: off, out of the water, the
   collision objects off, the rider's pose reset */
void Wrecker_Stop(Wrecker *self)
{
    CollisionObject *c;

    if (!(self->state == WRECKER_OFF)) {
        self->state = WRECKER_OFF;
        self->field_16c = 0;
        if (self->buoyancy != NULL)
            self->buoyancy->inWater = 0;
        c = self->detection->coll;
        NODE_DEACTIVATE(c);
        NODE_DEACTIVATE(self->bodyColl);
        Character_ResetPose(self->rider);
    }
}

/* 0x001f07c0 (8 B) GameObject slot 23 */
int Wrecker_KeyDown(Wrecker *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x001f07d0 (8 B) */
void Wrecker_SetQuadBody(Wrecker *self, PhysicsRigidBody *body)
{
    self->quadBody = body;
}

/* 0x001f07e0 (56 B) a spring point at offset on a bone */
void Wrecker_AddPoint(Wrecker *self, const Vec4 *offset, SoultreeNode *bone)
{
    Vec4 p;
    VEC4_COPY_SQD(&p, offset);

    SpringCollisionModel_AddPoint(self->springs, &p, 1, bone, 0.0f);
}

/* 0x001f0820 (52 B) a buoyancy point */
void Wrecker_AddFloatPoint(Wrecker *self, const Vec4 *offset, SoultreeNode *bone)
{
    Vec4 p;
    VEC4_COPY_SQ(&p, offset);

    if (self->buoyancy != NULL)
        BuoyancyModel_AddPoint(self->buoyancy, &p, bone);
}

/* 0x001f0860 (244 B) into the water: the splash at the pelvis (on the
   surface) and the quad's collision sound */
void Wrecker_Splash(Wrecker *self, float dt)
{
    Character *rider;
    Vec4 p;

    if (!(self->water == NULL || self->splash == NULL)) {
        rider = self->rider;
        Vec4_Default(&p);
        SoultreeObject_GetPositionIn(SoultreeObject_FindByName(self->rider->model, "Pelvis"), NULL,
                                     &p);
        Water_GetHeight(self->water, &p, NULL, 0);
        if (self->buoyancy->inWater && !self->wasInWater) {
            static float s_splashScale = 1.0f;      /* 0x004a7230, guarded */

            QuadWaterSplashParticleEmitter_Splash(self->splash, &p, &self->body->velocity,
                                                  s_splashScale);
            {
                float vol = 100.0f;

                QuadzillaCollisionSoundEmitter_Splash(
                    *(struct QuadzillaCollisionSoundEmitter **)(RIDER_QUAD(rider) + QUAD_COLLISION_SOUND),
                    vol);
            }
        }
        self->wasInWater = self->buoyancy->inWater;
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428910 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00428928 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00428938 */
static const void *Wrecker_typeinfo_bases[] = {              /* 0x00428940 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Wrecker_typeinfo[2] = { "Wrecker", Wrecker_typeinfo_bases };             /* 0x00428958 */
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
void *Wrecker_vtable[] = {                    /* 0x00456280 */
    (void *)Wrecker_typeinfo, 0, (void *)Wrecker_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)Wrecker_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

/* QuadVehicle.cpp - curated reconstruction of TU "QuadVehicle.cpp"
 * (0x1dc910-0x1def0f, asserts at 0x426d10): QuadVehicle (vtable 0x455dc0,
 * see curated/quad_vehicle.h), the quad's physics. QuadzillaParticleManager.cpp
 * ends before it; QuadzillaGame.cpp follows at 0x1def10. (Its subclass,
 * AnimatedQuadVehicle, is the TU at 0x1d5120.)
 *
 * The quad is a rigid body (PhysicsRigidBody) with its gravity, four tire
 * models with their rays, the arcade handling, the engine, the air
 * control and two spring collision models (60 points for the body, 4 that
 * stop it), all children in the object tree. Each Tick gathers the
 * collision objects near the quad (a sphere), casts a ray down for a
 * ground the springs missed (every 3 s), updates the engine and tires,
 * then steps the models in steps of 1/60 s at most. The Tick is
 * instrumented with the profiler's named sections.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/bounding_box_tree.h"  /* SphereCollisionObject_* */
#include "curated/soultree.h"
#include "curated/hires_meter.h"        /* g_profiler, Profiler_Section */
#include "curated/psx_render.h"         /* Mem_*, strcpy */
#include "curated/v4.h"
#include "curated/vec4_make.h"

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncat(char *dst, const char *src, u32 n);                        /* FUN_0036fdf8 */
extern float sqrtf(float x);                                                    /* (VU0 RSQRT) */
extern float fabsf(float x);                                                    /* abs.s */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0: local */
extern void  SoultreeObject_PositionIn(Vec4 *out, SoultreeNode *self, SoultreeNode *space); /* 0x00165b90 */
extern void  SoultreeObject_SetPositionIn(SoultreeNode *self, SoultreeNode *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_SetPositionInVal(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *p);                    /* 0x00165820 */
extern void  SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode,
                                             s32 keep, s32 exact);              /* 0x00164f60 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_UpdateWorld(SoultreeNode *self);                    /* 0x00164a30 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern PhysicsRigidBody *PhysicsRigidBody_ctor(PhysicsRigidBody *self, int active); /* FUN_001465f0 */
extern SelectiveGravityModel *SelectiveGravityModel_ctor(SelectiveGravityModel *self, int active); /* FUN_00164220 */
extern int   SelectiveGravityModel_Apply(SelectiveGravityModel *self, float step); /* 0x00164390 (the
                                                                                   step is unused) */
extern SpringCollisionModel *SpringCollisionModel_ctor(SpringCollisionModel *self, int active); /* FUN_00193f60 */
extern void  SpringCollisionModel_Alloc(SpringCollisionModel *self, s32 capacity); /* 0x00194190 */
extern void  SpringCollisionModel_SetBody(SpringCollisionModel *self, PhysicsRigidBody *body); /* FUN_001942b0 */
extern SpringCollisionDetectionModel *SpringCollisionDetectionModel_ctor(
    SpringCollisionDetectionModel *self, int active);                           /* FUN_00193720 */
extern void  SpringCollisionDetectionModel_Init(SpringCollisionDetectionModel *self,
                                                SpringCollisionModel *springs,
                                                struct Terrain *terrain, s32 dynamic, s32 fixed,
                                                const Vec4 *origin, void *space); /* 0x00193830 */
extern TireCollisionModel *TireCollisionModel_ctor(TireCollisionModel *self, int active); /* 0x001ebbb0 */
extern GameObject *TireCollisionModel_Init(TireCollisionModel *self, TireModel *tire,
                                           struct Terrain *terrain);            /* 0x001ebcc0 */
extern TireModel *TireModel_ctor(TireModel *self, int active);                  /* 0x001ec200 */
extern void  TireModel_SetNode(TireModel *self, SoultreeNode *node);            /* 0x001ec600 */
extern void  TireModel_SetBody(TireModel *self, PhysicsRigidBody *body);        /* 0x001ec700 */
extern void  TireModel_Reset(TireModel *self);                                  /* 0x001ecae0 */
extern int   TireModel_Update(TireModel *self, float dt);                       /* 0x001ecc40 */
extern int   TireModel_Step(TireModel *self, float dt);                         /* 0x001ed330 */
extern void  TireModel_UpdateNode(TireModel *self, float dt);                   /* 0x001edcd0: the wheel
                                                                                   node placed */
extern AirborneControlModel *AirborneControlModel_ctor(AirborneControlModel *self, int active); /* 0x001f0960 */

static const char kFile[] = "QuadVehicle.cpp";

#define QV_VTABLE               (QuadVehicle_vtable)
#define QV_RACE_VTABLE          (QuadVehicle_vtable_30)
#define QV_AI_VTABLE            (QuadVehicle_vtable_40)
#define RACE_VTABLE             (RaceStatusVehicleInterface_vtable)   /* RaceStatusVehicleInterface */
#define AI_VTABLE               (VehicleAIInterface_vtable)   /* VehicleAIInterface */

#define GRAVITY                 32.2f   /* ft/s/s */
#define RB_SLOT_37              0x9c
#define COLLF_08                0x08
#define COLL_TYPE_ID(c)         (((u8 *)(c))[2])        /* the SearchableObject's type id */
#define SPHERE_F60(c)           (*(float *)((u8 *)(c) + 0x60))
#define RAY_DIR(c)              (*(Vec4 **)((u8 *)(c) + 0xec))

#define STEP(o, dt)             (VIRTUAL_CALL((o), base.vptr, RB_SLOT_STEP, void (*)(void *, float))((o), (dt)))


/* the vector header's origin and Y axis (static initializer; its X and Z
   axes, 0x004a6fc0 and 0x004a6fe0, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a6fb0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a6fc0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a6fd0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a6fe0 (not used) */

/* a . b (VU0) (inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a Vec4 member's default, (0, 0, 0, 1) from vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x001dc910 (144 B) the ray's contact callback (CollisionObject.onContact):
   a hit, unless other is a g_collTrigger object, or a physics object whose
   body does not move against the quad's */
void QuadVehicle_RayContact(CollisionObject *self, CollisionObject *other)
{
    QuadVehicle *quad;
    PhysicsRigidBody *body;

    if (other->field_80 & g_collTrigger)
        return;
    quad = (QuadVehicle *)self->owner;
    if (other->field_80 & g_collPhysicsBody) {
        other = (CollisionObject *)other->field_7c;
        body = quad->body;
        if (other != NULL) {
            if (VU0_DOT3(&((PhysicsRigidBody *)other)->velocity, &body->velocity) < 0.0f)
                quad->rayHit = 1;
        }
    } else
        quad->rayHit = 1;
}

/* 0x001dc9a0 (576 B) */
QuadVehicle *QuadVehicle_ctor(QuadVehicle *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->raceVptr = RACE_VTABLE;
    self->driver = NULL;
    self->racers = 0;
    self->field_38 = 0;
    self->aiVptr = AI_VTABLE;
    self->ai = NULL;
    self->field_44 = 40.0f;
    self->field_48 = 20.0f;
    self->field_4c = 1.0f;
    self->base.vptr = QV_VTABLE;
    self->raceVptr = QV_RACE_VTABLE;
    self->aiVptr = QV_AI_VTABLE;
    Vec4_Default(&self->pos);
    Vec4_Default(&self->dir);
    VU0_SET_DEFAULT_ARRAY(&self->rayPath[0], &self->rayPath[3]);
    Vec4_Default(&self->halfSize);
    Vec4_Default(&self->peakAccel);
    Vec4_Default(&self->peakForce);
    Vec4_Default(&self->field_e0);
    Vec4_Default(&self->field_f0);
    Vec4_Default(&self->wreckLimit);
    Vec4_Default(&self->hardLanding);
    Vec4_Default(&self->cofG);
    Vec4_Default(&self->wreckCofG);
    Vec4_Default(&self->cofGRange);

    self->airControl = NULL;
    self->field_3b8 = -1;
    self->rayHit = 0;
    self->nearCount = 0;
    self->typedCount = 0;
    self->steerAngle = 0.0f;
    self->steer = 0.0f;
    self->steerSpeed1 = 10.0f;
    self->steerSpeed2 = 70.0f;
    self->steerScale1 = 1.0f;
    self->steerScale2 = 0.3f;
    self->xRate = 0.3f;
    self->yRate = 0.6f;
    self->xDeadZone = 0.0f;
    self->stuntXRate = 0.15f;
    self->stuntYRate = 0.3f;
    self->rayTimer = 0.0f;
    self->pitchUpLimit = 1.2217304f;                           /* 70 degrees */
    self->pitchDownLimit = 0.78539807f;                           /* 45 */
    self->rollLimit = 1.2217304f;
    self->airPitchUpLimit = 1.2217304f;
    self->airPitchDownLimit = 0.78539807f;
    self->airRollLimit = 1.2217304f;
    self->field_e0.x = 1000.0f;
    self->field_e0.y = 1000.0f;
    self->field_e0.z = 1000.0f;
    self->field_f0.x = 1000.0f;
    self->field_f0.y = 1000.0f;
    self->field_f0.z = 1000.0f;
    self->wreckLimit.x = 1000.0f;
    self->wreckLimit.y = 1000.0f;
    self->wreckLimit.z = 1000.0f;
    self->hardLanding.x = 1000.0f;
    self->hardLanding.y = 1000.0f;
    self->hardLanding.z = 1000.0f;
    self->airWeight = 0.0f;
    self->cofG = s_origin;
    self->wreckCofG = s_origin;
    self->cofGRange = s_origin;
    self->rayPath[0] = s_origin;
    self->rayPath[1] = s_origin;
    self->rayPath[2] = s_origin;
    self->halfSize = s_origin;
    self->placing = 0;
    self->water = NULL;
    self->terrain = NULL;
    self->highContact = 0;
    self->candidates = NULL;
    return self;
}

/* 0x001dcbe0 (144 B) vtable slot 0 */
QuadVehicle *QuadVehicle_dtor(QuadVehicle *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = QV_VTABLE;
        self->raceVptr = QV_RACE_VTABLE;
        self->aiVptr = QV_AI_VTABLE;
        if (self->candidates != NULL)
            Mem_Delete(self->candidates);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001dd2e0 (336 B) tire i on node (Init's, for each wheel): its model
   and its ray, both children, the ray colliding with the near objects */
void QuadVehicle_AddTire(QuadVehicle *self, s32 i, SoultreeNode *node)
{
    TireModel *t;
    TireCollisionModel *c;

    t = (TireModel *)Mem_New(sizeof(TireModel), kFile, 312);
    if (t != NULL)
        t = TireModel_ctor(t, 1);
    self->tires[i] = t;
    GO_VCALL0(&self->tires[i]->base, GO_SLOT_SELF);
    TireModel_SetNode(self->tires[i], node);
    TireModel_SetBody(self->tires[i], self->body);
    self->tires[i]->terrain = self->terrain;
    self->tires[i]->field_218 = 1;
    GameObject_AddChild(&self->base, &self->tires[i]->base, (u32)-1);

    c = (TireCollisionModel *)Mem_New(sizeof(TireCollisionModel), kFile, 322);
    if (c != NULL)
        c = (TireCollisionModel *)TireCollisionModel_ctor(c, 1);
    self->tireColls[i] = c;
    TireCollisionModel_Init(self->tireColls[i], self->tires[i], self->terrain);
    self->tireColls[i]->field_120 = 1;
    CollisionObject_SetPaired(&self->tireColls[i]->base, 1);
    c = self->tireColls[i];
    c->nearCount = &self->nearCount;
    c->near = self->near;
    GameObject_AddChild(&self->base,
                        UPCAST_M(self->tireColls[i], base.node),
                        (u32)-1);
}

/* the detection model's candidate list (inlined) */
static inline void SpringCollisionDetectionModel_SetCandidates(SpringCollisionDetectionModel *self,
                                                               __typeof__(((SpringCollisionDetectionModel *)0)->candidateCount) count,
                                                               __typeof__(((SpringCollisionDetectionModel *)0)->candidates) list)
{
    self->candidateCount = count;
    self->candidates = list;
}

/* 0x001dcc70 (1648 B) the quad's models, all children: the body (at
   vel and spin), its gravity, the springs (60 points, impulses and
   friction) and their detection against the near objects, the stopping
   springs (4 points), the ground ray, the near sphere, the air control,
   the four tires on the model's wheel nodes, the arcade handling and the
   engine on the rear tires; then the collision list */
QuadVehicle *QuadVehicle_Init(QuadVehicle *self, const char *name, const Vec4 *pos,
                              const Vec4 *dir, const Vec4 *vel, const Vec4 *spin,
                              struct Terrain *terrain, struct Water *water, SoultreeNode *model)
{
    Vec4 p, d, v, s;
    PhysicsRigidBody *body;
    SelectiveGravityModel *grav;
    SpringCollisionModel *spr;
    SpringCollisionDetectionModel *det;
    CollisionObject *coll;
    AirborneControlModel *air;
    ArcadeTireModel *arc;
    CarEngineModel *eng;
    CollisionList *list;

    VEC4_COPY_SQD4(&p, pos, &d, dir, &v, vel, &s, spin);
    strcpy(self->name, name);
    GameObject_Self(&self->base);

    body = (PhysicsRigidBody *)Mem_New(sizeof(PhysicsRigidBody), kFile, 163);
    self->body = (body != NULL) ? PhysicsRigidBody_ctor(body, 1) : body;
    GO_VCALL0(&self->body->base, GO_SLOT_SELF);
    GameObject_AddChild(&self->base, &self->body->base, (u32)-1);
    *(Vec4 *)((u8 *)self->body + 0x40) = v;                 /* the starting velocity */
    *(Vec4 *)((u8 *)self->body + 0x50) = s;                 /* ... spin */
    self->body->velocity = *(Vec4 *)((u8 *)self->body + 0x40);
    self->body->spin = *(Vec4 *)((u8 *)self->body + 0x50);
    self->body->field_338 = 1;
    self->pos = p;
    self->dir = d;

    grav = (SelectiveGravityModel *)Mem_New(sizeof(SelectiveGravityModel), kFile, 180);
    self->gravity = (grav != NULL) ? SelectiveGravityModel_ctor(grav, 1) : grav;
    VIRTUAL_CALL(self->gravity, base.vptr, GRAV_SLOT_INIT, void (*)(SelectiveGravityModel *, s32))(
        self->gravity, 1);
    GameObject_AddChild(&self->base, &self->gravity->base, (u32)-1);
    VIRTUAL_CALL(self->gravity, base.vptr, GRAV_SLOT_ADD_BODY, void (*)(SelectiveGravityModel *, PhysicsRigidBody *))(self->gravity, self->body);
    self->model = model;
    VIRTUAL_CALL(self->body, base.vptr, RB_SLOT_SET_MODEL, void (*)(PhysicsRigidBody *, SoultreeNode *))(
        self->body, self->model);
    self->terrain = terrain;
    self->water = water;

    spr = (SpringCollisionModel *)Mem_New(sizeof(SpringCollisionModel), kFile, 196);
    self->springs = (spr != NULL) ? SpringCollisionModel_ctor(spr, 1) : spr;
    SpringCollisionModel_Alloc(self->springs, 60);
    GameObject_AddChild(&self->base, &self->springs->base, (u32)-1);
    SpringCollisionModel_SetBody(self->springs, self->body);
    self->springs->field_34 = 1;
    self->springs->useSprings = 0;
    self->springs->useFriction = 1;
    self->springs->bodyFriction = 0;
    self->springs->useImpulses = 1;
    self->springs->pushOut = 1;
    self->springs->bodyImpulses = 1;
    self->springs->restByForce = 1;
    self->springs->springTorque = 0.0f;
    self->springs->impulseSpin = 0.0f;
    self->springs->pushLinear = 0.3f;
    self->springs->pushAngular = 0.0f;
    self->springs->frictionTorque = 0.1f;
    self->springs->restScale = 0.95f;

    det = (SpringCollisionDetectionModel *)Mem_New(sizeof(SpringCollisionDetectionModel), kFile,
                                                   220);
    self->detection = (det != NULL) ? SpringCollisionDetectionModel_ctor(det, 1) : det;
    SpringCollisionDetectionModel_Init(self->detection, self->springs, self->terrain, 0, 0,
                                       &s_origin, NULL);
    GameObject_AddChild(&self->base, &self->detection->base, (u32)-1);
    self->detection->field_64 = 1;
    SpringCollisionDetectionModel_SetCandidates(self->detection, &self->nearCount, self->near);

    spr = (SpringCollisionModel *)Mem_New(sizeof(SpringCollisionModel), kFile, 229);
    self->springs2 = (spr != NULL) ? SpringCollisionModel_ctor(spr, 1) : spr;
    SpringCollisionModel_Alloc(self->springs2, 4);
    self->springs2->useSprings = 0;
    self->springs2->useImpulses = 0;
    self->springs2->useFriction = 0;
    self->springs2->alwaysStop = 1;
    self->springs2->impulseSpin = 0.0f;
    GameObject_AddChild(&self->base, &self->springs2->base, (u32)-1);
    SpringCollisionModel_SetBody(self->springs2, self->body);
    self->springs2->field_34 = 1;

    coll = (CollisionObject *)Mem_New(0x120, kFile, 244);
    self->ray = (coll != NULL) ? DynamicRayCollisionObject_ctor(coll, 1) : coll;
    DynamicRayCollisionObject_SetFlags(self->ray, 2);
    GameObject_AddChild(&self->base, UPCAST_M(self->ray, node), 2);
    self->ray->owner = self;
    self->ray->onContact = QuadVehicle_RayContact;
    CollisionObject_SetPaired(self->ray, 1);
    self->ray->field_80 = g_collPhysicsBody | g_collVehicle;
    DynamicRayCollisionObject_SetRays(self->ray, 1, NULL, NULL);
    VIRTUAL_CALL(self->ray, shapeVptr, 0x98, void (*)(CollisionObject *))(self->ray);

    coll = (CollisionObject *)Mem_New(0x140, kFile, 258);
    self->sphere = (coll != NULL) ? SphereCollisionObject_ctor(coll, 1) : coll;
    SphereCollisionObject_SetFlags(self->sphere, 3);
    self->sphere->field_80 = g_collTrigger;
    GameObject_AddChild(&self->base, UPCAST_M(self->sphere, node), 2);

    air = (AirborneControlModel *)Mem_New(sizeof(AirborneControlModel), kFile, 265);
    self->airControl = (air != NULL) ? AirborneControlModel_ctor(air, 1) : air;
    GO_VCALL0(&self->airControl->base, GO_SLOT_SELF);
    GameObject_AddChild(&self->base, &self->airControl->base, (u32)-1);
    VIRTUAL_CALL(self->airControl, base.vptr, AIR_SLOT_SET_BODY, void (*)(AirborneControlModel *, PhysicsRigidBody *))(self->airControl, self->body);
    self->airControl->field_34 = 1;

    QuadVehicle_AddTire(self, 0, SoultreeObject_FindByName(self->model, "wheelfrontleft"));
    QuadVehicle_AddTire(self, 1, SoultreeObject_FindByName(self->model, "wheelfrontright"));
    QuadVehicle_AddTire(self, 2, SoultreeObject_FindByName(self->model, "wheelrearleft"));
    QuadVehicle_AddTire(self, 3, SoultreeObject_FindByName(self->model, "wheelrearright"));

    arc = (ArcadeTireModel *)Mem_New(sizeof(ArcadeTireModel), kFile, 289);
    self->arcade = (arc != NULL) ? ArcadeTireModel_ctor(arc, 1) : arc;
    GameObject_AddChild(&self->base, &self->arcade->base, (u32)-1);
    self->arcade->field_30 = 1;
    ArcadeTireModel_SetBody(self->arcade, self->body);

    eng = (CarEngineModel *)Mem_New(sizeof(CarEngineModel), kFile, 297);
    self->engine = (eng != NULL) ? CarEngineModel_ctor(eng, 1) : eng;
    GO_VCALL0(&self->engine->base, GO_SLOT_SELF);
    GameObject_AddChild(&self->base, &self->engine->base, (u32)-1);
    CarEngineModel_AddTire(self->engine, self->tires[2]);
    CarEngineModel_AddTire(self->engine, self->tires[3]);
    self->engine->field_c8 = 1;

    list = (CollisionList *)Mem_New(sizeof(CollisionList), kFile, 306);
    self->candidates = (list != NULL) ? CollisionList_ctor(list, 40.0f, 50.0f) : list;
    return self;
}

/* 0x001dd430 (8 B) vtable slot 16: the base's (a tail call) */
int QuadVehicle_Render3D(QuadVehicle *self)
{
    return GameObject_Render3D(&self->base);
}

/* a += b over x, y, z (inlined) */
static inline V4 &operator+=(V4 &a, const V4 &b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}

/* 0x001dd440 (1000 B) the quad put at pos (NULL: where it is) facing dir
   (NULL: its heading), upright along up (NULL: the ground's normal under
   it), and not below that ground; then raised until no tire is under the
   ground, and the body told (slot 47) */
void QuadVehicle_Place(QuadVehicle *self, const Vec4 *pos, const Vec4 *dir, const Vec4 *up)
{
    V4 fwd, unused0, upv, p, ground, unused1, unused2, bodyPos;
    float depth;
    s32 i;

    SoultreeObject_GetPosition(SoultreeObject_FindByName(self->model, "Body"), &bodyPos);
    if (pos != NULL) {
        p = *(const V4 *)pos;
        self->pos = p;
    } else {
        p = *(const V4 *)&self->pos;
    }
    ground = p;
    if (dir != NULL) {
        Normalized(&fwd, dir);
        self->dir = fwd;
    } else {
        Normalized(&fwd, &self->dir);
    }
    if (up != NULL)
        upv = *(const V4 *)up;
    else
        Terrain_GetGround(self->terrain, &ground, &upv, 0, NULL);
    V4 side;

    Cross3(&side, &upv, &fwd);
    Cross3(&upv, &fwd, &side);
    SoultreeObject_SetOrientationIn(self->model, NULL, &fwd, &upv, 0, 1, 0);
    if (!(ground.y <= p.y))
        p = ground;
    SoultreeObject_SetPositionIn(self->model, NULL, &p);
    SoultreeObject_UpdateWorld(self->model);

    /* the deepest a tire's bottom (less the Body node's offset) is under
       the ground */
    depth = 0.0f;
    for (i = 0; i < 4; i++) {
        V4 w(V4_UNSET), probe(V4_UNSET), ground2(V4_UNSET), normal(V4_UNSET), tw(V4_UNSET);

        TireModel_Reset(self->tires[i]);
        SoultreeObject_PointToWorld(&tw, self->model, &self->tires[i]->offset);
        w = tw;
        probe = w - upv * self->tires[i]->radius + bodyPos;
        ground2 = probe;
        VU0_SET_DEFAULT(&normal);
        Terrain_GetGround(self->terrain, &ground2, &normal, 0, NULL);
        depth = FMAX(depth, ground2.y - probe.y);
    }
    if (!(depth <= 0.0f)) {
        p += *(const V4 *)&s_axisY * depth;
        SoultreeObject_SetPositionIn(self->model, NULL, &p);
        SoultreeObject_UpdateWorld(self->model);
    }
    self->placing = 1;
    GO_VCALL0(&self->body->base, RB_SLOT_47);
}

/* v through m's rotation (VU0), returned (inlined) */
static inline Vec4 QuadVehicle_Rotate(Vec4 v, const Vec4 *m)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_ROTATE(&r, &v, m);
    return r;
}

/* d.xyz += s.xyz (inlined) */
static inline void QuadVehicle_AddTo(Vec4 *d, const Vec4 *s)
{
    d->x += s->x;
    d->y += s->y;
    d->z += s->z;
}

/* d.xyz += a copy of *s (inlined) */
static inline void QuadVehicle_AddCopy(Vec4 *d, const Vec4 *s)
{
    Vec4 f;

    VEC4_COPY_CTOR(&f, s);
    QuadVehicle_AddTo(d, &f);
}

/* v added to the body's force (inlined) */
static inline void QuadBody_AddForce(PhysicsRigidBody *body, const Vec4 *s)
{
    Vec4 f;

    VEC4_COPY_SQ(&f, s);
    body->force.x += f.x;
    body->force.y += f.y;
    body->force.z += f.z;
}

/* d.xyz *= k (inlined) */
static inline void QuadVehicle_ScaleBy(Vec4 *d, float k)
{
    d->x = d->x * k;
    d->y = d->y * k;
    d->z = d->z * k;
}

/* v through m's rotation (VU0), as a temporary (inlined) */
struct QV_Rotated : Vec4 {
    QV_Rotated(Vec4 v, const Vec4 *m)
    {
        VU0_SET_DEFAULT(this);
        VU0_ROTATE(this, &v, m);
    }
};

/* the detection's candidate list and its count (inlined) */
#define QV_SET_CANDIDATES(det, cnt, list)     do { __typeof__(det) d_ = (det); d_->candidateCount = (cnt); d_->candidates = (list); } while (0)
static inline void QV_SetCandidates(SpringCollisionDetectionModel *d, s32 *count, CollisionObject **list)

{
    d->candidateCount = count;
    d->candidates = list;
}

/* a node's position in the world, as a temporary (inlined) */
struct QV_PositionIn : Vec4 {
    QV_PositionIn(SoultreeNode *n) { SoultreeObject_PositionIn(this, n, NULL); }
};

/* v through m's rotation (VU0) into *out (inlined) */
static inline void QV_Rotate(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_ROTATE(&r, &v, m);
    *out = r;
}

/* 0x001dd830 (5856 B) vtable slot 12: with a driver and the physics on,
   the models fed from each other (the arcade handling from the tires and
   engine, the air control from the throttle and brake), the near objects
   gathered (the springs' detection and the tire rays collide only with
   them), the ground ray cast when its timer is out, the engine and tires
   updated, then the models stepped in steps of 1/60 s at most; after,
   the typed near objects get a second springs pass, and the wheel nodes
   are placed */
int QuadVehicle_Tick(QuadVehicle *self, float dt)
{
    ArcadeTireModel *arc;
    CarEngineModel *eng;
    PhysicsRigidBody *body;
    CollisionListEntry *e;
    RayHit *hit;
    Vec4 v, off, q;
    float t, step, k;
    s32 i;

    if (self->driver == NULL)
        return 0;
    static s32 s_profTick = Profiler_Section("QuadVehicle::Tick");  /* 0x004a6ff0, guarded */
    static float s_maxStep = 0.016666668f;                  /* 0x004a6ff8, guarded */
    (void)s_profTick;

    if (self->tires[0]->onGround && self->tires[1]->onGround && self->tires[2]->onGround &&
        self->tires[3]->onGround)
        self->placing = 0;
    if (!(self->driver[1] & 0x10)) {

        /* the models fed from each other */
        self->arcade->steer = self->steer;
        self->arcade->useRearGrip = self->engine->throttle;
        self->arcade->holding = self->tires[0]->brake;
        self->airControl->throttle = (self->engine->throttle > 0.0f);
        self->airControl->braking = (self->tires[0]->brake > 0.0f);
        self->airControl->field_40 = (self->engine->field_4c == 0.0f);
        self->arcade->surface = self->tires[0]->surface;
        self->arcade->fullFront = (self->tires[0]->onGround || self->tires[1]->onGround);
        self->arcade->tiresOn = (self->tires[0]->onGround || self->tires[1]->onGround ||
                        self->tires[2]->onGround || self->tires[3]->onGround);
        self->arcade->slopeOn = (self->tires[0]->onGround && self->tires[1]->onGround &&
                        self->tires[2]->onGround && self->tires[3]->onGround);
        self->arcade->groundNormal = self->tires[0]->groundNormal;
        QuadVehicle_AddTo(&self->arcade->groundNormal, &self->tires[1]->groundNormal);
        QuadVehicle_AddTo(&self->arcade->groundNormal, &self->tires[2]->groundNormal);
        QuadVehicle_AddTo(&self->arcade->groundNormal, &self->tires[3]->groundNormal);
        QuadVehicle_ScaleBy(&self->arcade->groundNormal, 0.25f);
        self->engine->rearOnGround = (self->tires[2]->onGround || self->tires[3]->onGround);
        self->engine->speed = self->body->speed * (float)((self->body->localVelocity.z < 0.0f) ? -1 : 1);
        GO_VCALL0(&self->body->base, RB_SLOT_37);
        /* tipped over (the model's up below 0.4): the springs' points meet
           the terrain too */
        if (!(self->model->world[1].y <= 0.4f))
            self->springs->groundContacts = 0;
        else
            self->springs->groundContacts = 1;

        /* the near objects: within the sphere about the model */
        CollisionObject_UpdateMatrix(self->sphere, self->model->world);
        self->nearCount = 0;
        self->typedCount = 0;
        CollisionList_Gather(self->candidates, self->sphere, 3);
        {
            s32 lv_;

            for (lv_ = 0; lv_ < self->candidates->count; lv_++) {
                if (self->candidates->entries[lv_].dist < SPHERE_F60(self->sphere)) {
                    self->near[self->nearCount] = self->candidates->entries[lv_].obj;
                    self->nearCount++;
                    if (g_collisionObjectType == COLL_TYPE_ID(self->candidates->entries[lv_].obj) && !BIT_OF(self->candidates->entries[lv_].obj->collFlags, 0, 3)) {
                        self->typed[self->typedCount] = self->candidates->entries[lv_].obj;
                        self->typedCount++;
                    }
                }
            }
        }
        if (self->nearCount > 0) {
            self->tireColls[0]->enabled = 1;
            self->tireColls[1]->enabled = 1;
            self->tireColls[2]->enabled = 1;
            self->tireColls[3]->enabled = 1;
            self->detection->enabled = 1;
            self->detection2->enabled = 1;
        } else {
            self->tireColls[0]->enabled = 0;
            self->tireColls[1]->enabled = 0;
            self->tireColls[2]->enabled = 0;
            self->tireColls[3]->enabled = 0;
            self->detection->enabled = 0;
            self->detection2->enabled = 0;
        }

        static s32 s_profCollA = Profiler_Section("CollisionDetectionA"); /* 0x004a7000, guarded */
        (void)s_profCollA;
        VIRTUAL_CALL(self->tireColls[0], base.shapeVptr, TIRECOLL_SLOT_STEP, void (*)(TireCollisionModel *, float))(self->tireColls[0], dt);
        VIRTUAL_CALL(self->tireColls[1], base.shapeVptr, TIRECOLL_SLOT_STEP, void (*)(TireCollisionModel *, float))(self->tireColls[1], dt);
        VIRTUAL_CALL(self->tireColls[2], base.shapeVptr, TIRECOLL_SLOT_STEP, void (*)(TireCollisionModel *, float))(self->tireColls[2], dt);
        VIRTUAL_CALL(self->tireColls[3], base.shapeVptr, TIRECOLL_SLOT_STEP, void (*)(TireCollisionModel *, float))(self->tireColls[3], dt);
        /* the self->body under the tires (the first found) */
        if (self->tireColls[0]->touching == NULL && self->tireColls[1]->touching == NULL &&
            self->tireColls[2]->touching == NULL && self->tireColls[3]->touching == NULL)
            self->arcade->towed = NULL;
        else if (self->tireColls[0]->touching != NULL)
            self->arcade->towed = self->tireColls[0]->touching;
        else if (self->tireColls[1]->touching != NULL)
            self->arcade->towed = self->tireColls[1]->touching;
        else if (self->tireColls[2]->touching != NULL)
            self->arcade->towed = self->tireColls[2]->touching;
        else if (self->tireColls[3]->touching != NULL)
            self->arcade->towed = self->tireColls[3]->touching;

        /* the ground ray: from 2.5 ft above the model (in its frame) back
           along twice the step's motion; a hit puts the model there, backed
           off along the ray, and waits 3 s for the next */
        if (self->rayTimer <= 0.0f) {
            self->rayHit = 0;
            VU0_SET_DEFAULT(&v);
            off = Vec4Make(0.0f, 2.5f, 0.0f, 1.0f);
            QV_Rotate(&v, off, self->model->world);
            self->rayPath[1] = Vec4Sum(QV_PositionIn(self->model), v);
            self->rayPath[0] = Vec4Diff(self->rayPath[1], Vec4Scaled(Vec4Scaled(self->body->velocity, 2.0f), dt));
            DynamicRayCollisionObject_SetPath(self->ray, self->rayPath, NULL);
            CollisionObject_CollideList(self->ray, self->candidates);
            if (BIT_OF(self->ray->collFlags, 0, 5) && self->rayHit) {
                hit = (RayHit *)self->ray->hit;
                q = Vec4Diff(Vec4Diff(hit->point, Vec4Scaled(*RAY_DIR(self->ray), 0.25f * self->halfSize.z)), v);
                SoultreeObject_SetPositionInVal(self->model, NULL, &q);
                self->rayTimer = 3.0f;
            }
        } else {
            self->rayTimer = self->rayTimer - dt;
        }

        self->highContact = 0;
        STEP(self->detection, dt);
        STEP(self->detection2, dt);
        static s32 s_profGravity = Profiler_Section("GravityModel");  /* 0x004a7008, guarded */
        static s32 s_profEngine = Profiler_Section("EngineModel");    /* 0x004a7010, guarded */
        (void)s_profGravity;
        (void)s_profEngine;
        CarEngineModel_Update(self->engine, dt);
        static s32 s_profTireUpdate = Profiler_Section("TireModelUpdate"); /* 0x004a7018, guarded */
        (void)s_profTireUpdate;
        TireModel_Update(self->tires[0], dt);
        TireModel_Update(self->tires[1], dt);
        TireModel_Update(self->tires[2], dt);
        TireModel_Update(self->tires[3], dt);

        /* the steps */
        self->peakAccel = s_origin;
        self->peakForce = s_origin;
        t = 0.0f;
        step = dt;
        step = FMIN(step, s_maxStep);
        while (t < dt) {
            SelectiveGravityModel_Apply(self->gravity, step);
            if (!self->arcade->tiresOn) {
                /* no tire down: airWeight more of gravity */
                {
                    const Vec4 &s = Vec4Scaled(s_axisY, GRAVITY * -self->airWeight);

                    QuadBody_AddForce(self->body, &s);
                }
            }
            static s32 s_profArcade = Profiler_Section("ArcadeModel");     /* 0x004a7020, guarded */
            (void)s_profArcade;
            STEP(self->arcade, step);
            CarEngineModel_Step(self->engine, step);
            static s32 s_profAir = Profiler_Section("AirControlModel");    /* 0x004a7028, guarded */
            (void)s_profAir;
            STEP(self->airControl, step);
            STEP(self->springs2, step);
            static s32 s_profTireSet = Profiler_Section("TireModelSet");   /* 0x004a7030, guarded */
            (void)s_profTireSet;
            TireModel_Step(self->tires[0], step);
            TireModel_Step(self->tires[1], step);
            TireModel_Step(self->tires[2], step);
            TireModel_Step(self->tires[3], step);
            static s32 s_profColl = Profiler_Section("CollisionModel");    /* 0x004a7038, guarded */
            (void)s_profColl;
            STEP(self->springs, step);
            if (!(FABSF(self->body->field_180.x) <= FABSF(self->peakForce.x)))
                self->peakForce.x = self->body->field_180.x;
            if (!(FABSF(self->body->field_180.y) <= FABSF(self->peakForce.y)))
                self->peakForce.y = self->body->field_180.y;
            if (!(FABSF(self->body->field_180.z) <= FABSF(self->peakForce.z)))
                self->peakForce.z = self->body->field_180.z;
            static s32 s_profBody = Profiler_Section("QuadBody");          /* 0x004a7040, guarded */
            (void)s_profBody;
            STEP(self->body, step);
            if (!(FABSF(self->body->field_80.x) <= FABSF(self->peakAccel.x)))
                self->peakAccel.x = self->body->field_80.x;
            if (!(FABSF(self->body->field_80.y) <= FABSF(self->peakAccel.y)))
                self->peakAccel.y = self->body->field_80.y;
            if (!(FABSF(self->body->field_80.z) <= FABSF(self->peakAccel.z)))
                self->peakAccel.z = self->body->field_80.z;
            t = t + step;
            step = FMIN(s_maxStep, (dt - t));
        }

        /* a spring contact high on the model (the first one each time, as
           the original) */
        if (self->springs->onGround) {
            static float s_highContact = 4.0f;                  /* 0x004a7048, guarded */
            __typeof__(self->springs->contacts) c = self->springs->contacts;

            for (i = 0; i < self->springs->contactCount; i++)
                if (!(c->local.y <= s_highContact))
                    self->highContact = 1;
        }
        /* the typed near objects: a springs pass against them alone, pushed
           out fully */
        if (self->typedCount > 0) {
            QV_SetCandidates(self->detection, &self->typedCount, self->typed);
            STEP(self->detection, dt);
            k = self->springs->pushLinear;
            self->springs->pushLinear = 1.0f;
            STEP(self->springs, step);
            self->springs->pushLinear = k;
            QV_SetCandidates(self->detection, &self->nearCount, self->near);
        }
        TireModel_UpdateNode(self->tires[0], dt);
        TireModel_UpdateNode(self->tires[1], dt);
        TireModel_UpdateNode(self->tires[2], dt);
        TireModel_UpdateNode(self->tires[3], dt);
    }
    return GameObject_Tick(&self->base, dt);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusVehicleInterface_typeinfo[2] = { "RaceStatusVehicleInterface", 0 }; /* 0x00426e80 */
static const void *VehicleAIInterface_typeinfo[2] = { "VehicleAIInterface", 0 };  /* 0x00426e58 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00426e98 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00426eb0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00426ec0 */
static const void *QuadVehicle_typeinfo_bases[] = {          /* 0x00426ed0 */
    (void *)VehicleAIInterface_typeinfo, (void *)64, (void *)RaceStatusVehicleInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadVehicle_typeinfo[2] = { "QuadVehicle", QuadVehicle_typeinfo_bases };         /* 0x00426ef8 */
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
int RaceStatusVehicleInterface_0(void *);
int RaceStatusVehicleInterface_1(void *);
int RaceStatusVehicleInterface_10(void *);
int RaceStatusVehicleInterface_11(void *);
int RaceStatusVehicleInterface_12(void *);
int RaceStatusVehicleInterface_13(void *);
int RaceStatusVehicleInterface_14(void *);
int RaceStatusVehicleInterface_15(void *);
int RaceStatusVehicleInterface_16(void *);
int RaceStatusVehicleInterface_17(void *);
int RaceStatusVehicleInterface_18(void *);
int RaceStatusVehicleInterface_19(void *);
int RaceStatusVehicleInterface_2(void *);
int RaceStatusVehicleInterface_20(void *);
int RaceStatusVehicleInterface_21(void *);
int RaceStatusVehicleInterface_22(void *);
int RaceStatusVehicleInterface_23(void *);
int RaceStatusVehicleInterface_24(void *);
int RaceStatusVehicleInterface_25(void *);
int RaceStatusVehicleInterface_3(void *);
int RaceStatusVehicleInterface_4(void *);
int RaceStatusVehicleInterface_5(void *);
int RaceStatusVehicleInterface_6(void *);
int RaceStatusVehicleInterface_7(void *);
int RaceStatusVehicleInterface_8(void *);
int RaceStatusVehicleInterface_9(void *);
int VehicleAIInterface_0(void *);
int VehicleAIInterface_1(void *);
int VehicleAIInterface_2(void *);
int VehicleAIInterface_3(void *);
int VehicleAIInterface_4(void *);
int VehicleAIInterface_5(void *);
int VehicleAIInterface_6(void *);
int VehicleAIInterface_7(void *);
int VehicleAIInterface_Preload(struct VehicleAIInterface *, float);
void *QuadVehicle_vtable[] = {                /* 0x00455dc0 */
    (void *)QuadVehicle_typeinfo, 0, (void *)QuadVehicle_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadVehicle_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadVehicle_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadVehicle_vtable_30[] = {             /* 0x00455e34 */
    (void *)QuadVehicle_typeinfo, (void *)-48, (void *)RaceStatusVehicleInterface_0,
    (void *)RaceStatusVehicleInterface_1, (void *)RaceStatusVehicleInterface_2,
    (void *)RaceStatusVehicleInterface_3, (void *)RaceStatusVehicleInterface_4,
    (void *)RaceStatusVehicleInterface_5, (void *)RaceStatusVehicleInterface_6,
    (void *)RaceStatusVehicleInterface_7, (void *)RaceStatusVehicleInterface_8,
    (void *)RaceStatusVehicleInterface_9, (void *)RaceStatusVehicleInterface_10,
    (void *)RaceStatusVehicleInterface_11, (void *)RaceStatusVehicleInterface_12,
    (void *)RaceStatusVehicleInterface_13, (void *)RaceStatusVehicleInterface_14,
    (void *)RaceStatusVehicleInterface_15, (void *)RaceStatusVehicleInterface_16,
    (void *)RaceStatusVehicleInterface_17, (void *)RaceStatusVehicleInterface_18,
    (void *)RaceStatusVehicleInterface_19, (void *)RaceStatusVehicleInterface_20,
    (void *)RaceStatusVehicleInterface_21, (void *)RaceStatusVehicleInterface_22,
    (void *)RaceStatusVehicleInterface_23, (void *)RaceStatusVehicleInterface_24,
    (void *)RaceStatusVehicleInterface_25,
};
void *QuadVehicle_vtable_40[] = {             /* 0x00455ea4 */
    (void *)QuadVehicle_typeinfo, (void *)-64, (void *)VehicleAIInterface_0, (void *)VehicleAIInterface_1,
    (void *)VehicleAIInterface_2, (void *)VehicleAIInterface_3, (void *)VehicleAIInterface_4,
    (void *)VehicleAIInterface_5, (void *)VehicleAIInterface_6, (void *)VehicleAIInterface_7,
    (void *)VehicleAIInterface_Preload,
};
void *RaceStatusVehicleInterface_vtable[] = { /* 0x00455ed0 */
    (void *)RaceStatusVehicleInterface_typeinfo, 0, (void *)RaceStatusVehicleInterface_0,
    (void *)RaceStatusVehicleInterface_1, (void *)RaceStatusVehicleInterface_2,
    (void *)RaceStatusVehicleInterface_3, (void *)RaceStatusVehicleInterface_4,
    (void *)RaceStatusVehicleInterface_5, (void *)RaceStatusVehicleInterface_6,
    (void *)RaceStatusVehicleInterface_7, (void *)RaceStatusVehicleInterface_8,
    (void *)RaceStatusVehicleInterface_9, (void *)RaceStatusVehicleInterface_10,
    (void *)RaceStatusVehicleInterface_11, (void *)RaceStatusVehicleInterface_12,
    (void *)RaceStatusVehicleInterface_13, (void *)RaceStatusVehicleInterface_14,
    (void *)RaceStatusVehicleInterface_15, (void *)RaceStatusVehicleInterface_16,
    (void *)RaceStatusVehicleInterface_17, (void *)RaceStatusVehicleInterface_18,
    (void *)RaceStatusVehicleInterface_19, (void *)RaceStatusVehicleInterface_20,
    (void *)RaceStatusVehicleInterface_21, (void *)RaceStatusVehicleInterface_22,
    (void *)RaceStatusVehicleInterface_23, (void *)RaceStatusVehicleInterface_24,
    (void *)RaceStatusVehicleInterface_25,
};

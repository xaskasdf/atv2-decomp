/* SpringCollisionDetectionModel.cpp - curated reconstruction of TU
 * "SpringCollisionDetectionModel.cpp" (0x193060-0x193f5f, asserts at
 * 0x420ea0): SpringCollisionDetectionModel (vtable 0x453830 : GameObject,
 * 0x80 B; see curated/physics_object.h). PSXWaterDisplacement.cpp ends
 * before it; SpringCollisionModel.cpp follows at 0x193f60.
 *
 * The detection model finds the contacts of a SpringCollisionModel's
 * points: each step the points are placed (and set on the terrain), then
 * its collision object collides; the contact callback (onContact) hands
 * each contact to the spring model in its body's frame. The collision
 * object is either rays from the points' box centre to each point
 * (DynamicRayCollisionObject), fixed rays (RayCollisionObject) or one set
 * from outside (SetCollision).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/soultree.h"                   /* SoultreeNode (name, world) */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/bounding_box_tree.h"  /* RayCollisionObject_* */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void *Mem_Alloc(u32 size, const char *file, int line);                  /* FUN_00103ee0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" u32   strlen(const char *s);                                             /* FUN_0036fb98 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern Vec4 *Vec4_ctor(Vec4 *self);                                             /* FUN_0011a3d0:
                                                                                   (0, 0, 0, 1) */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166370 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */

/* collision objects */

/* the spring model (SpringCollisionModel.cpp) */
extern void  SpringCollisionModel_AddContact(SpringCollisionModel *self, s32 isNew,
                                             Vec4Arg from, Vec4Arg to,
                                             Vec4Arg normal, Vec4Arg point, u32 group,
                                             PhysicsRigidBody *other, SoultreeNode *node,
                                             s32 surface);                      /* FUN_00194820 */
extern void  SpringCollisionModel_ClearContacts(SpringCollisionModel *self);   /* FUN_001948f0 */


/* the collision object types the callback reads the hits of (besides
   COLL_SPHERE) */
#define COLL_SEGMENTS           2       /* its hits are segments (from, to) */
#define COLL_RAYS               3       /* rays: an origin, direction and length each */

/* the hits of those (CollisionObject.hit) */
typedef struct RayHits {
    u8          pad0[0x70];
    s32         rayCount;           /* +0x70 rays */
    s32         segCount;           /* +0x74 COLL_SEGMENTS: segments hit */
    Vec4       *segs;               /* +0x78 their from, to */
    Vec4       *normals;            /* +0x7c */
    Vec4       *points;             /* +0x80 */
    u8          pad84[8];
    s32        *hit;                /* +0x8c per ray: nonzero when it hit */
} RayHits;

/* the hits of a sphere (COLL_SPHERE) */
typedef struct SphereHits {
    u8          pad0[4];
    s32         count;              /* +0x04 */
    u8          pad8[0x18];
    Vec4        centre;             /* +0x20 */
    Vec4        normals[3];         /* +0x30 */
    Vec4        points[3];          /* +0x60 */
} SphereHits;

/* the subclasses' fields read here: the nodes their hits are on, ... */
#define RAY_NODES(c)            (*(SoultreeNode ***)((u8 *)(c) + 0xd4))    /* per ray */
#define RAY_LENGTHS(c)          (*(float **)((u8 *)(c) + 0xe4))
#define RAY_ORIGINS(c)          (*(Vec4 **)((u8 *)(c) + 0xe8))
#define RAY_DIRS(c)             (*(Vec4 **)((u8 *)(c) + 0xec))
#define SEGS_NODE(c)            (*(SoultreeNode **)((u8 *)(c) + 0x114))
#define SPHERE_RADIUS(c)        (*(float *)((u8 *)(c) + 0x120))
#define SPHERE_NODE(c)          (*(SoultreeNode **)((u8 *)(c) + 0x130))

/* PhysicsRigidBody slots (byte offsets) */
#define RB_SLOT_TOUCHING        0xac    /* 41 (PhysicsRigidBody *other): already touching */
#define RB_SLOT_40              0xa8    /* 40 (other) */
#define RB_SLOT_TOUCH           0xa0    /* 38 (other) */
#define RB_CALL(b, slot, T)     VIRTUAL_CALL((b), base.vptr, (slot), T)

/* set by the TU's static initializer (0x0044d8f0): the vector header's
   origin (its X, Y and Z axes follow at 0x004979b0-0x004979d0, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004979a0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004979b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004979c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004979d0 (not used) */

static const char kFile[] = "SpringCollisionDetectionModel.cpp";

void SpringCollisionDetectionModel_OnContact(CollisionObject *self, CollisionObject *other);

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the original's vector type is 16-byte aligned (its by-value copies are
   lq / sq); our Vec4 is not, as the collision classes hold it unaligned */
typedef struct Vec4Q : Vec4 {
} __attribute__((aligned(16))) Vec4Q;

/* pin (taken by copy) in the space of the rigid m, through VU0 (inlined) */
static inline void V4_ToLocalTo(V4 &out, const V4 &pin, const Vec4 *m)
{
    Vec4Q p = *(const Vec4Q *)&pin;
    V4D r;

    VU0_ToLocal(&r, &p, m);
    out = r;
}

/* the first c in s, or NULL (strchr, inlined) */
static inline const char *Str_Chr(const char *s, int c)
{
    char ch;

    while ((ch = *s) != 0 && ch != (char)c)
        s++;
    return (*s == (char)c) ? s : NULL;
}

/* the surface a node's name gives: the digit of "fr<n>" ending it, before
   the extension; else surface as it is (written out in both branches) */
#define SURFACE_OF_NAME(node, surface) \
    { \
        const char *p = Str_Chr((node)->name, '.'); \
 \
        if (p == NULL) \
            p = (node)->name + strlen((node)->name); \
        { \
            const char *q = p - 3; \
 \
            if (q[0] == 'f' && q[1] == 'r') \
                surface = q[2] - '0'; \
        } \
    }

/* 0x00193060 (1728 B) the collision object's onContact: other touched
   self (the spring model's collision object). Triggers are ignored. The
   spring model keeps the first object touched (a physics object gives
   way to another); against a physics object the bodies are told (isNew
   when they were not touching already) and its model's name may give the
   surface, as the owner's name does for g_collStaticObject. Each hit goes to
   the spring model, in its body's frame for rays and spheres. */
void SpringCollisionDetectionModel_OnContact(CollisionObject *self, CollisionObject *other)
{
    u32                   group = other->field_80;
    s32 i;
    SpringCollisionModel *springs;
    PhysicsRigidBody     *body, *otherBody;
    SoultreeNode         *node;
    RayHits              *segs, *rays;
    SphereHits           *sphere;
    s32 isNew, surface;
    CollisionObject *coll = self;

    if (group & g_collTrigger)
        return;
    springs = (SpringCollisionModel *)coll->owner;
    body = (PhysicsRigidBody *)coll->field_7c;
    otherBody = NULL;
    if (springs->lastContact == NULL || (springs->lastContact->field_80 & g_collPhysicsBody) != 0)
        springs->lastContact = other;
    isNew = 1;
    surface = 0;
    if (group & g_collPhysicsBody) {
        otherBody = (PhysicsRigidBody *)other->field_7c;
        if (RB_CALL(body, RB_SLOT_TOUCHING, int (*)(PhysicsRigidBody *, PhysicsRigidBody *))(
                body, otherBody) != 0) {
            isNew = 0;
        } else {
            RB_CALL(otherBody, RB_SLOT_40, void (*)(PhysicsRigidBody *, PhysicsRigidBody *))(
                otherBody, body);
            RB_CALL(body, RB_SLOT_TOUCH, void (*)(PhysicsRigidBody *, PhysicsRigidBody *))(
                body, otherBody);
            RB_CALL(otherBody, RB_SLOT_TOUCH, void (*)(PhysicsRigidBody *, PhysicsRigidBody *))(
                otherBody, body);
        }
        node = otherBody->model;
        if (node != NULL)
            SURFACE_OF_NAME(node, surface)
    } else if (group & g_collStaticObject) {
        node = (SoultreeNode *)other->owner;
        if (node != NULL)
            SURFACE_OF_NAME(node, surface)
    }

    switch (coll->type) {
    case COLL_SEGMENTS:
        /* each segment as it is */
        segs = (RayHits *)coll->hit;
        for (i = 0; i < segs->segCount; i++)
            SpringCollisionModel_AddContact(springs, isNew, VEC4_ARG(&segs->segs[i * 2]),
                                            VEC4_ARG(&segs->segs[i * 2 + 1]), VEC4_ARG(&segs->normals[i]),
                                            VEC4_ARG(&segs->points[i]), group, otherBody,
                                            SEGS_NODE(coll), surface);
        break;
    case COLL_RAYS: {
        /* each ray that hit, from its origin to the hit */
        V4 from, to, p;

        rays = (RayHits *)coll->hit;
        for (i = 0; i < rays->rayCount; i++) {
            if (rays->hit[i] == 0)
                continue;
            p = (V4 &)RAY_ORIGINS(coll)[i] + (V4 &)RAY_DIRS(coll)[i] * RAY_LENGTHS(coll)[i];
            V4_ToLocalTo(to, p, body->model->world);
            V4_ToLocalTo(from, (V4 &)RAY_ORIGINS(coll)[i], body->model->world);
            SpringCollisionModel_AddContact(springs, isNew, VEC4_ARG(&from), VEC4_ARG(&to), VEC4_ARG(&rays->normals[i]),
                                            VEC4_ARG(&rays->points[i]), group, otherBody,
                                            RAY_NODES(coll)[i], surface);
        }
        break;
    }
    case COLL_SPHERE: {
        /* from the centre to where the sphere touches */

        sphere = (SphereHits *)coll->hit;
        V4 from, to;
        V4_ToLocalTo(from, (V4 &)sphere->centre, body->model->world);
        for (i = 0; i < sphere->count; i++) {
            V4 p = (V4 &)sphere->centre - (V4 &)sphere->normals[i] * SPHERE_RADIUS(coll);
            V4_ToLocalTo(to, p, body->model->world);
            SpringCollisionModel_AddContact(springs, isNew, VEC4_ARG(&from), VEC4_ARG(&to), VEC4_ARG(&sphere->normals[i]),
                                            VEC4_ARG(&sphere->points[i]), group, otherBody,
                                            SPHERE_NODE(coll), surface);
        }
        break;
    }
    }
}

/* 0x00193720 (136 B) */
SpringCollisionDetectionModel *SpringCollisionDetectionModel_ctor(
    SpringCollisionDetectionModel *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SpringCollisionDetectionModel_vtable;
    Vec4_Default(&self->centre);
    Vec4_Default(&self->halfSize);
    self->field_64 = 0;
    self->enabled = 1;
    self->clearContacts = 1;
    self->springs = NULL;
    self->terrain = NULL;
    self->coll = NULL;
    self->rays = NULL;
    self->candidateCount = NULL;
    self->candidates = NULL;
    self->list = NULL;
    self->centre = s_origin;
    self->halfSize = s_origin;
    return self;
}

/* 0x001937b0 (128 B) vtable slot 0; the collision object is a child, not
   deleted here */
SpringCollisionDetectionModel *SpringCollisionDetectionModel_dtor(
    SpringCollisionDetectionModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SpringCollisionDetectionModel_vtable;
        if (self->rays != NULL) {
            if (self->rays != NULL)                             /* delete[]: its own test */
                Mem_FreeUntagged((u8 *)self->rays - 0x10);
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a ray as the fixed object takes it: its two ends (one pointer per
   ray: the original adds 0x20 a turn and stores at +0 and +0x10) */
struct RaySegment {
    Vec4 from;
    Vec4 to;
};

/* 0x00193830 (656 B) for springs, on terrain (none: the spring model
   leaves the ground alone); with dynamic, a DynamicRayCollisionObject (a
   ray a point, from the points' box centre, set each Step), else with
   fixed a RayCollisionObject (from origin to each point, on the first
   point's node). The collision object is placed in space, calls
   OnContact, and is in the physics objects' group. */
void SpringCollisionDetectionModel_Init(SpringCollisionDetectionModel *self,
                                        SpringCollisionModel *springs, struct Terrain *terrain,
                                        s32 dynamic, s32 fixed, Vec4Arg o, void *space)
{
    CollisionObject *coll;
    s32              n, i;

    self->springs = springs;
    self->terrain = terrain;
    if (self->terrain == NULL)
        self->springs->groundContacts = 0;
    if (dynamic || fixed) {
        if (dynamic) {
            coll = (__typeof__(coll))Mem_New(0x120, kFile, 251);
            if (coll != NULL)
                coll = (__typeof__(coll))DynamicRayCollisionObject_ctor((CollisionObject *)coll, 1);
            DynamicRayCollisionObject_SetFlags(coll, 2);
            n = self->springs->pointCount * 2;
            self->rays = (Vec4 *)__construct_new_array(Mem_Alloc(n * sizeof(Vec4) + 0x10, kFile, 253),
                                                       (void *)Vec4_ctor, NULL, sizeof(Vec4),
                                                       n);
            DynamicRayCollisionObject_SetRays(coll, self->springs->pointCount, NULL, NULL);
            self->coll = coll;
        } else if (fixed) {
            CollisionObject *ray;
            s32 count;
            Vec4 *segs;

            ray = (__typeof__(ray))Mem_New(0x130, kFile, 261);
            if (ray != NULL)
                ray = (__typeof__(ray))RayCollisionObject_ctor((CollisionObject *)ray, 1);
            RayCollisionObject_SetFlags(ray, 2);
            count = self->springs->pointCount * 2;
            segs = (Vec4 *)__construct_new_array(Mem_Alloc(count * sizeof(Vec4) + 0x10, kFile, 263),
                                                 (void *)Vec4_ctor, NULL, sizeof(Vec4), count);
            for (i = 0; i < self->springs->pointCount; i++) {
                ((RaySegment *)segs)[i].from = o;
                ((RaySegment *)segs)[i].to = self->springs->points[i].local;
            }
            RayCollisionObject_SetSegments(ray, self->springs->pointCount, segs, 1,
                                           self->springs->points[0].node);
            if (segs != NULL)
                Mem_FreeUntagged((u8 *)segs - 0x10);        /* delete[] */
            self->coll = ray;
        }
        GameObject_AddChild(&self->base, UPCAST_M(self->coll, node), 2);
        CollisionObject_Place(self->coll, space, 2);
        self->coll->onContact = SpringCollisionDetectionModel_OnContact;
        self->coll->field_80 = g_collPhysicsBody;
        self->coll->owner = self->springs;
        self->coll->field_7c = self->springs->body;
        CollisionObject_SetPaired(self->coll, 1);
    }
    GameObject_Self(&self->base);
}

/* 0x00193ac0 (116 B) coll (made elsewhere) used for the contacts; the
   spring model takes its group */
void SpringCollisionDetectionModel_SetCollision(SpringCollisionDetectionModel *self,
                                                CollisionObject *coll)
{
    self->coll = coll;
    self->coll->owner = self->springs;
    self->coll->field_7c = self->springs->body;
    self->coll->onContact = SpringCollisionDetectionModel_OnContact;
    CollisionObject_SetPaired(self->coll, 1);
    self->springs->group = coll->field_80;
}

/* 0x00193b40 (1052 B) vtable slot 13: the points placed (on the terrain
   when there is one, their box when there are rays), the spring model's
   contacts cleared, the collision object moved (the rays from the box
   centre) and collided. 1 */
int SpringCollisionDetectionModel_Step(SpringCollisionDetectionModel *self, float dt)
{
    Vec4         p, lo, hi;

    (void)dt;
    if (self->springs != NULL) {
        s32          i;

        static u32 s_unused0 = 0xffffffff;                      /* 0x004979e0, guarded */

        (void)s_unused0;
        if (self->rays != NULL || (self->springs->groundContacts != 0 && self->terrain != NULL)) {
            SpringContact *sp;

            sp = self->springs->points;
            Vec4_Default(&p);
            {
                Vec4 t_;
                VEC4_SET(&t_, 3.4028235e38f, 3.4028235e38f, 3.4028235e38f, 1.0f);
                lo = t_;
            }
            {
                Vec4 t_;
                VEC4_SET(&t_, -3.4028235e38f, -3.4028235e38f, -3.4028235e38f, 1.0f);
                hi = t_;
            }
            for (i = 0; i < self->springs->pointCount; sp++, i++) {
                Vec4 w;

                SoultreeObject_PointToWorld(&w, sp->node, &sp->local);
                p = w;
                if (self->terrain != NULL && self->springs->groundContacts != 0) {
                    u8           material;

                    sp->point = p;
                    Terrain_GetGround(self->terrain, &sp->point, &sp->normal, 0, &material);
                    sp->surface = material & 7;
                    self->springs->surface = sp->surface;
                }
                if (self->rays != NULL) {
                    self->rays[i * 2 + 1] = p;
                    lo.x = FMIN(p.x, lo.x);                 /* min.s */
                    lo.y = FMIN(p.y, lo.y);
                    lo.z = FMIN(p.z, lo.z);
                    hi.x = FMAX(p.x, hi.x);                 /* max.s */
                    hi.y = FMAX(p.y, hi.y);
                    hi.z = FMAX(p.z, hi.z);
                }
            }
            if (self->rays != NULL) {
                self->centre = Vec4Scaled(Vec4Sum(hi, lo), 0.5f);
                self->halfSize = Vec4Scaled(Vec4Diff(hi, lo), 0.5f);
            }
        }
        static u32 s_unused1 = 0xffffffff;                      /* 0x004979e8, guarded */
        (void)s_unused1;
        if (self->clearContacts)
            SpringCollisionModel_ClearContacts(self->springs);
        if (self->coll != NULL && self->enabled) {
            if (self->rays != NULL) {
                for (i = 0; i < self->springs->pointCount; i++)
                    self->rays[i * 2] = self->centre;
                DynamicRayCollisionObject_SetPath(self->coll, self->rays, NULL);
            } else {
                CollisionObject_Update(self->coll);
            }
            if (self->list != NULL)
                CollisionObject_CollideList(self->coll, self->list);
            else if (self->candidates != NULL)
                CollisionObject_CollideWith(self->coll, *self->candidateCount, self->candidates);
            else
                CollisionObject_Collide(self->coll, 0);
        }
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420f00 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420f18 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420f28 */
static const void *SpringCollisionDetectionModel_typeinfo_bases[] = { /* 0x00420f30 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SpringCollisionDetectionModel_typeinfo[2] = { "SpringCollisionDetectionModel", SpringCollisionDetectionModel_typeinfo_bases }; /* 0x00420f48 */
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
int GameObject_TickInactive(struct GameObject *, float);
void *SpringCollisionDetectionModel_vtable[] = { /* 0x00453830 */
    (void *)SpringCollisionDetectionModel_typeinfo, 0, (void *)SpringCollisionDetectionModel_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)SpringCollisionDetectionModel_Step, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

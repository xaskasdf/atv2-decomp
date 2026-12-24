/* SpringCollisionModel.cpp - curated reconstruction of TU
 * "SpringCollisionModel.cpp" (0x193f60-0x196eaf, asserts at 0x420f50):
 * SpringCollisionModel (vtable 0x4538b0 : GameObject, 0x180 B; see
 * curated/physics_object.h). SpringCollisionDetectionModel.cpp ends
 * before it; PSXSignatureWave.cpp follows at 0x196eb0.
 *
 * The model keeps a rigid body off what it touches: each Step, every
 * point (fixed on the model) and every contact (found by the detection
 * model) pressed into a surface pushes the body back with a spring and
 * damper along the surface normal, plus friction against the sliding,
 * applied at the touching point (force and torque). Contacts with
 * another physics body push both.
 *
 * Part 1: everything but Impulse (0x195b40). Part 2: Impulse.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/soultree.h"                   /* SoultreeNode (world) */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/v4.h"

extern void *Mem_AllocTemp(u32 size, const char *file, int line);              /* FUN_00103c20 */
extern void  Mem_Free(void *ptr, const char *file, int line);                  /* FUN_00103df0 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400:
                                                                                   a world direction
                                                                                   in the model's
                                                                                   frame */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

extern float g_meshVertScale;                   /* 0x00408608: 32767, packed vertices' scale */

/* PhysicsRigidBody slots (byte offsets) */
#define RB_SLOT_GET_VELOCITY    0xb8    /* 44 (Vec4 *out): the velocity (world) */
#define RB_SLOT_GET_SPIN        0xc0    /* 46 (Vec4 *out): the spin (world) */
/* a virtual returning a Vec4 by value (MWCC: the result's address in $a0) */
#define RB_GET(b, slot, out)  (*(out) = VIRTUAL_CALL((b), base.vptr, (slot), Vec4 (*)(PhysicsRigidBody *))((b)))

/* the collision objects a model takes points from (AddCollisionPoints) */
#define COLL_MESH               0       /* +0x1ec vertex count, +0x1f4 the mesh */
#define COLL_TREE               2       /* +0x110 root, +0x11c nodes, +0x120 leaves */

/* a mesh's vertices (COLL_MESH) */
typedef struct CollMesh {
    u8          pad0[0x14];
    void       *verts;              /* +0x14 float x, y, z, or packed s16 x, y, z */
    u8          pad18[4];
    s32         packed;             /* +0x1c */
} CollMesh;

/* a tree of points (COLL_TREE): a node's children are node numbers, or
   leaves with 0x8000 set */
typedef struct CollTreeNode {
    u8          pad0[8];
    u16         child[2];           /* +0x08 */
    u8          padC[0x18];
} CollTreeNode;                     /* 0x24 B */

typedef struct CollTreeLeaf {
    u8          pad0[0x10];
    Vec4        point;              /* +0x10 */
} CollTreeLeaf;                     /* 0x20 B */

typedef struct CollTree {
    CollTreeNode *nodes;
    CollTreeLeaf *leaves;
} CollTree;

/* set by the TU's static initializer (0x0044d970): the vector header's
   origin (its X, Y and Z axes follow at 0x00497a00-0x00497a20, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004979f0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497a00 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00497a10 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00497a20 (not used) */

static const char kFile[] = "SpringCollisionModel.cpp";

void SpringCollisionModel_AddPoint(SpringCollisionModel *self, const Vec4 *p, s32 flag,
                                   SoultreeNode *node, float radius);
void SpringCollisionModel_AddTreePoints(SpringCollisionModel *self, u16 idx,
                                        const CollTree *tree, s32 flag, SoultreeNode *node);
void SpringCollisionModel_ClearContacts(SpringCollisionModel *self);
void SpringCollisionModel_ApplyForce(SpringCollisionModel *self, PhysicsRigidBody *body,
                                     const Vec4 *force, const Vec4 *at, float torqueScale);
void SpringCollisionModel_RelVelocity(SpringCollisionModel *self, const Vec4 *at,
                                      PhysicsRigidBody *other);
void SpringCollisionModel_SpringForce(SpringCollisionModel *self, float depth, const Vec4 *normal,
                                      const Vec4 *at, PhysicsRigidBody *other, u32 group);
void SpringCollisionModel_FrictionForce(SpringCollisionModel *self, float mu,
                                        const Vec4 *normal, const Vec4 *at,
                                        PhysicsRigidBody *other, u32 group);
int  SpringCollisionModel_Impulse(SpringCollisionModel *self, float depth, const Vec4 *normal,
                                  const Vec4 *at, PhysicsRigidBody *other, u32 group);
void SpringCollisionModel_Stop(SpringCollisionModel *self, const Vec4 *normal, const Vec4 *at,
                               PhysicsRigidBody *other);

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a . b (VU0: x and y summed first) (inlined) */
static inline float Vec4_Dot3(const Vec4 *a, const Vec4 *b)
{
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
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

/* v at length 1, its w kept; the VU's 1 / 0 is the largest float, so a
   zero v stays zero (VU0 RSQRT) (inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = Vec4_Dot3(v, v);
    float k = !(d <= 0.0f) ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* p (on node) in world terms, w 1 (VU0) (inlined) */
static inline void SpringCollisionModel_ToWorld(Vec4 *r, const SoultreeNode *node, const Vec4 *p)
{
    VU0_Transform(r, p, node->world);
}

/* p (world) on node: less the world position, against each world axis
   (VU0, in its order of sums) (inlined) */
#define SpringCollisionModel_ToLocal(r, node, p) \
    do { \
    const Vec4 *m = (node)->world; \
    float       dx = (p)->x - m[3].x, dy = (p)->y - m[3].y, dz = (p)->z - m[3].z; \
 \
    (r)->x = (dx * m[0].x + dy * m[0].y) + dz * m[0].z; \
    (r)->y = (dy * m[1].y + dx * m[1].x) + dz * m[1].z; \
    (r)->z = (dz * m[2].z + dx * m[2].x) + dy * m[2].y; \
    (r)->w = 1.0f; \
    } while (0)

/* the same for a direction (inlined) */
static inline void SpringCollisionModel_DirToLocal(Vec4 *r, const SoultreeNode *node, const Vec4 *v)
{
    const Vec4 *m = node->world;
    float       x = (v->x * m[0].x + v->y * m[0].y) + v->z * m[0].z;
    float       y = (v->y * m[1].y + v->x * m[1].x) + v->z * m[1].z;
    float       z = (v->z * m[2].z + v->x * m[2].x) + v->y * m[2].y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 1.0f;
}

/* 0x00193f60 (400 B) */
SpringCollisionModel *SpringCollisionModel_ctor(SpringCollisionModel *self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = SpringCollisionModel_vtable;
    Vec4_Default(&self->centre);
    Vec4_Default(&self->worldCentre);
    Vec4_Default(&self->relVel);
    Vec4_Default(&self->contactPoint);
    Vec4_Default(&self->contactNormal);
    self->pointCount = 0;
    self->contactCount = 0;
    self->capacity = 0;
    self->group = 0;
    self->body = NULL;
    self->points = NULL;
    self->contacts = NULL;
    self->lastContact = NULL;
    self->field_34 = 0;
    self->onGround = 0;
    self->fresh = 0;
    self->useCentre = 0;
    self->groundContacts = 1;
    self->useSprings = 1;
    self->useImpulses = 1;
    self->useFriction = 1;
    self->bodyFriction = 1;
    self->impulseAtCentre = 0;
    self->wallImpulseAtCentre = 0;
    self->bodyImpulseAtCentre = 0;
    self->bodySprings = 0;
    self->bodyImpulses = 0;
    self->stopAtMaxDepth = 0;
    self->pushOut = 0;
    self->alwaysStop = 0;
    self->yawOnly = 0;
    self->restByForce = 0;
    self->pointsTouching = 0;
    self->contactsTouching = 0;
    self->onFloor = 0;
    self->onBody = 0;
    self->maxDepth = 0.0f;
    self->maxSpeed = 10000.0f;
    self->stiffness = 0.0f;
    self->damping = 0.0f;
    self->stiffness2 = 0.0f;
    self->damping2 = 0.0f;
    self->field_c4 = 1.0f;
    self->impulseSpin = 1.0f;
    self->springTorque = 1.0f;
    self->frictionTorque = 1.0f;
    self->pushLinear = 0.05f;
    self->pushAngular = 0.0f;
    self->restScale = 1.0f;
    self->centre = s_origin;
    self->relVel = s_origin;
    self->contactPoint = s_origin;
    self->contactNormal = s_origin;
    for (i = 0; i < 10; i++)
        self->friction[i] = 0.0f;
    self->surface = 0;
    self->bounceWall = 0.0f;
    self->bounceLight = 0.0f;
    self->bounceFloor = 0.0f;
    return self;
}

/* 0x001940f0 (148 B) vtable slot 0 */
SpringCollisionModel *SpringCollisionModel_dtor(SpringCollisionModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SpringCollisionModel_vtable;
        if (self->points != NULL)
            Mem_Free(self->points, kFile, 95);
        if (self->contacts != NULL)
            Mem_Free(self->contacts, kFile, 100);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00194190 (116 B) room for capacity points and as many contacts */
void SpringCollisionModel_Alloc(SpringCollisionModel *self, s32 capacity)
{
    self->capacity = capacity;
    self->points = (SpringContact *)Mem_AllocTemp(self->capacity * sizeof(SpringContact), kFile,
                                                  109);
    self->contacts = (SpringContact *)Mem_AllocTemp(self->capacity * sizeof(SpringContact), kFile,
                                                    111);
    GameObject_Self(&self->base);
}

/* 0x00194210 (52 B) a spring's stiffness for k (in g's a unit of depth) on
   mass */
float SpringCollisionModel_Stiffness(SpringCollisionModel *self, float k, float mass)
{
    return FABSF(32.2f * (k * mass));
}

/* 0x00194250 (92 B) the damping of ratio c (1: critical) for a spring of
   stiffness on mass */
float SpringCollisionModel_Damping(SpringCollisionModel *self, float c, float mass, float stiffness)
{
    if (!(mass <= 0.0f) && !(stiffness <= 0.0f))
        return 2.0f * c * SQRTF(mass * stiffness);
    return 0.0f;
}

/* 0x001942b0 (8 B) */
void SpringCollisionModel_SetBody(SpringCollisionModel *self, PhysicsRigidBody *body)
{
    self->body = body;
}

/* 0x001942c0 (228 B) the springs, for the body's mass (needs the body) */
void SpringCollisionModel_SetSprings(SpringCollisionModel *self, float maxDepth, float stiffness,
                                     float damping, float stiffness2, float damping2, float d0,
                                     float d4, float d8)
{
    if (self->body != NULL) {
        self->maxDepth = maxDepth;
        self->stiffness = SpringCollisionModel_Stiffness(self, stiffness, self->body->mass);
        self->damping = SpringCollisionModel_Damping(self, damping, self->body->mass, self->stiffness);
        self->stiffness2 = SpringCollisionModel_Stiffness(self, stiffness2, self->body->mass);
        self->damping2 = SpringCollisionModel_Damping(self, damping2, self->body->mass, self->stiffness2);
        self->bounceWall = d0;
        self->bounceFloor = d4;
        self->bounceLight = d8;
    }
}

/* 0x001943b0 (32 B) */
void SpringCollisionModel_SetFriction(SpringCollisionModel *self, s32 surface, float friction)
{
    if (surface >= 0 && surface < 10)
        self->friction[surface] = friction;
}

/* 0x001943d0 (444 B) a point p on node, unless there is one there already
   or no room */
void SpringCollisionModel_AddPoint(SpringCollisionModel *self, const Vec4 *p, s32 flag,
                                   SoultreeNode *node, float radius)
{
    Vec4 v;
    VEC4_COPY_SQ(&v, p);
    s32            n = self->pointCount, found, same, i;
    const Vec4 *l;
    SpringContact *c;

    if (!(n < self->capacity))
        return;
    found = 0;
    for (i = 0; i < self->pointCount; i++) {
        l = &self->points[i].local;
        same = v.x == l->x && v.y == l->y && v.z == l->z;
        if (same && node == self->points[i].node)
            found = 1;
    }
    if (found)
        return;
    self->points[n].node = node;
    self->points[self->pointCount].local = v;
    c = &self->points[self->pointCount];
    BIT_OF(c->flags, 0, 0) = flag;
    self->points[self->pointCount].radius = radius;
    self->points[self->pointCount].normal = s_origin;
    self->points[self->pointCount].point = s_origin;
    self->pointCount++;
}

/* 0x00194590 (192 B) the points of tree's leaves under idx */
void SpringCollisionModel_AddTreePoints(SpringCollisionModel *self, u16 idx,
                                        const CollTree *tree, s32 flag, SoultreeNode *node)
{
    const CollTreeNode *n;
    Vec4                p;

    if (idx & 0x8000) {
        p = tree->leaves[idx & 0x7fff].point;
        SpringCollisionModel_AddPoint(self, &p, flag, node, 0.0f);
    } else {
        n = &tree->nodes[idx];
        SpringCollisionModel_AddTreePoints(self, n->child[0], tree, flag, node);
        SpringCollisionModel_AddTreePoints(self, n->child[1], tree, flag, node);
    }
}

/* 0x00194650 (460 B) points from coll: a sphere's centre (with its
   radius), a tree's leaves or a mesh's vertices */
void SpringCollisionModel_AddCollisionPoints(SpringCollisionModel *self, CollisionObject *coll,
                                             s32 flag, SoultreeNode *node)
{
    CollMesh *mesh;
    CollTree  tree;
    Vec4      p, q;
    const s16 *ps;
    const float *pf;
    s32       i;
    CollisionObject *m;
    CollTreeNode *nodes;
    CollTreeLeaf *leaves;
    CollisionObject *s;

    if (coll == NULL)
        return;
    switch (coll->type) {
    case COLL_MESH:
        m = coll;
        for (i = 0; i < (s32)*(u16 *)((u8 *)m + 0x1ec); i++) {
            Vec4_Default(&p);
            mesh = *(CollMesh **)((u8 *)m + 0x1f4);
            if (mesh->packed != 0) {
                ps = (const s16 *)mesh->verts + i * 3;
                q.x = g_meshVertScale * (3.051851e-5f * (float)ps[0]);
                q.y = g_meshVertScale * (3.051851e-5f * (float)ps[1]);
                q.z = g_meshVertScale * (3.051851e-5f * (float)ps[2]);
                q.w = 1.0f;
                p = q;
            } else {
                pf = (const float *)mesh->verts + i * 3;
                p.x = pf[0];
                p.y = pf[1];
                p.z = pf[2];
                p.w = 1.0f;
            }
            SpringCollisionModel_AddPoint(self, &p, flag, node, 0.0f);
        }
        break;
    case COLL_TREE:
        leaves = *(CollTreeLeaf **)((u8 *)coll + 0x120);
        nodes = *(CollTreeNode **)((u8 *)coll + 0x11c);
        tree.nodes = nodes;
        tree.leaves = leaves;
        SpringCollisionModel_AddTreePoints(self, *(u16 *)((u8 *)coll + 0x110), &tree, flag, node);
        break;
    case COLL_SPHERE:
        s = coll;
        SpringCollisionModel_AddPoint(self, (const Vec4 *)((u8 *)s + 0xd0), flag, node,
                                      *(float *)((u8 *)s + 0x120));
        break;
    }
}

/* 0x00194820 (200 B) a contact (from the detection model): from and to in
   the frame of node (the body's model when NULL), the surface's normal and
   point, the other's group and body; apply: the forces are worked out
   here. Dropped when full. */
void SpringCollisionModel_AddContact(SpringCollisionModel *self, s32 apply, const Vec4 *from,
                                     const Vec4 *to, const Vec4 *normal, const Vec4 *point,
                                     u32 group, PhysicsRigidBody *other, SoultreeNode *node,
                                     s32 surface)
{
    Vec4 f, t, n, p;
    VEC4_COPY_SQD4(&f, from, &t, to, &n, normal, &p, point);
    SpringContact *c;

    if (!(self->contactCount < self->capacity))
        return;
    c = &self->contacts[self->contactCount];
    c->from = f;
    c->local = t;
    c->normal = n;
    c->point = p;
    c->other = other;
    c->node = node;
    c->surface = surface;
    c->group = group;
    BIT_OF(c->flags, 0, 2) = apply;
    self->contactCount++;
    self->surface = surface;
}

/* 0x001948f0 (52 B) before the detection model collides */
void SpringCollisionModel_ClearContacts(SpringCollisionModel *self)
{
    self->contactCount = 0;
    self->fresh = 1;
    self->lastContact = NULL;
    self->onGround = 0;
    self->pointsTouching = 0;
    self->contactsTouching = 0;
    self->onFloor = 0;
    self->onBody = 0;
    self->contactNormal = s_origin;
}

/* 0x00194930 (1948 B) vtable slot 13 (dt is not used): the centre of mass
   placed; each point (with groundContacts) then each contact to apply,
   pressed into its surface (the depth along the normal), pushes: the
   Impulse (useImpulses), Stop (alwaysStop, or at maxDepth),
   SpringForce (useSprings) and FrictionForce (useFriction) by the
   surface's friction; contacts with a body use SpringForce alone with
   bodySprings, and friction with bodyFriction. 1 */
int SpringCollisionModel_Step(SpringCollisionModel *self, float dt)
{
    s32            i;
    SpringContact *c;
    Vec4           w, d, at;
    float          depth;

    (void)dt;
    Vec4_Default(&w);
    Vec4_Default(&d);
    if (self->groundContacts != 0 || self->contactCount > 0) {
        if (self->useCentre != 0)
            SpringCollisionModel_ToWorld(&self->worldCentre, self->body->model, &self->centre);
        else
            VU0_Transform(&self->worldCentre, &self->body->centreOfMass, self->body->model->world);
    }
    static u32 s_unused0 = 0xffffffff;                      /* 0x00497a30, guarded */

    (void)s_unused0;

    /* the points */
    if (self->groundContacts != 0) {
        c = self->points;
        for (i = 0; i < self->pointCount; c++, i++) {
            SpringCollisionModel_ToWorld(&w, c->node, &c->local);
            *(V4 *)&d = *(const V4 *)&c->point - *(const V4 *)&w;
            depth = c->radius + VU0_DOT3(&d, &c->normal);
            if (depth > 0.0f) {
                self->onGround = 1;
                self->pointsTouching = 1;
                BIT_OF(c->flags, 0, 1) = 1;
                self->contactNormal = c->normal;
                *(V4 *)&self->contactPoint = *(const V4 *)&w + *(const V4 *)&c->normal * depth;
                SpringCollisionModel_RelVelocity(self, &self->contactPoint, NULL);
                if (self->useImpulses != 0)
                    SpringCollisionModel_Impulse(self, depth, &c->normal, &self->contactPoint, NULL, 0);
                if (self->alwaysStop != 0)
                    SpringCollisionModel_Stop(self, &c->normal, &self->contactPoint, NULL);
                if (self->useSprings != 0) {
                    if (self->stopAtMaxDepth != 0 && !(depth < self->maxDepth) && self->useImpulses == 0)
                        SpringCollisionModel_Stop(self, &c->normal, &self->contactPoint, NULL);
                    SpringCollisionModel_SpringForce(self, depth, &c->normal, &self->contactPoint,
                                                     NULL, 0);
                }
                if (self->useFriction != 0)
                    SpringCollisionModel_FrictionForce(self, self->friction[c->surface], &c->normal,
                                                       &self->contactPoint, NULL, 0);
            } else {
                BIT_OF(c->flags, 0, 1) = 0;
            }
        }
    }
    static u32 s_unused1 = 0xffffffff;                      /* 0x00497a38, guarded */
    (void)s_unused1;

    /* the contacts */
    c = self->contacts;
    for (i = 0; i < self->contactCount; i++) {
        if (!BIT_OF(c->flags, 0, 2))
            continue;
        if (c->node != NULL)
            VU0_Transform(&w, &c->local, c->node->world);
        else
            SpringCollisionModel_ToWorld(&w, self->body->model, &c->local);
        *(V4 *)&d = *(const V4 *)&c->point - *(const V4 *)&w;
        depth = VU0_DOT3(&d, &c->normal);
        if (depth > 0.0f) {
            self->onGround = 1;
            self->contactsTouching = 1;
            if (c->other != NULL)
                self->onBody = 1;
            else if (!(c->normal.y <= 0.8f))
                self->onFloor = 1;
            self->contactNormal = c->normal;
            *(V4 *)&self->contactPoint = *(const V4 *)&w + *(const V4 *)&c->normal * depth;
            BIT_OF(c->flags, 0, 1) = 1;
            SpringCollisionModel_RelVelocity(self, &self->contactPoint, c->other);
            if (c->other != NULL && self->bodySprings != 0) {
                SpringCollisionModel_SpringForce(self, depth, &c->normal, &self->contactPoint,
                                                 c->other, c->group);
                if (self->useFriction != 0 && self->bodyFriction != 0)
                    SpringCollisionModel_FrictionForce(self, self->friction[c->surface], &c->normal,
                                                       &self->contactPoint, c->other, c->group);
            } else {
            if (self->useImpulses != 0)
                SpringCollisionModel_Impulse(self, depth, &c->normal, &self->contactPoint, c->other,
                                            c->group);
            if (self->alwaysStop != 0)
                SpringCollisionModel_Stop(self, &c->normal, &self->contactPoint, c->other);
            if (self->useSprings != 0) {
                if (self->stopAtMaxDepth != 0 && !(depth < self->maxDepth) && self->useImpulses == 0)
                    SpringCollisionModel_Stop(self, &c->normal, &self->contactPoint, c->other);
                SpringCollisionModel_SpringForce(self, depth, &c->normal, &self->contactPoint,
                                                 c->other, c->group);
            }
            if (self->useFriction != 0 && (c->other == NULL || self->bodyFriction != 0))
                SpringCollisionModel_FrictionForce(self, self->friction[c->surface], &c->normal,
                                                   &self->contactPoint, c->other, c->group);
            }
        } else {
            BIT_OF(c->flags, 0, 1) = 0;
        }
        c++;   /* only here: a contact skipped by the continue above stalls c (the original's) */
    }
    self->fresh = 0;
    return 1;
}

/* a and b at the same point: the chain evaluated as a bool (an inline operator==) */
static inline bool Vec3_Eq(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a's x, y and z plus d's (d by value), member by member (inlined) */
static inline void Spring_AddTo(Vec4 *a, Vec4 d)
{
    a->x = a->x + d.x;
    a->y = a->y + d.y;
    a->z = a->z + d.z;
}

/* a's x, y and z plus those of a copy of v, member by member (inlined) */
static inline void Spring_AddCopy(Vec4 *a, const Vec4 &v)
{
    Vec4 d;
    VEC4_COPY_CTOR(&d, &v);

    a->x = a->x + d.x;
    a->y = a->y + d.y;
    a->z = a->z + d.z;
}

/* v (by value) as a direction on node, into out (VU0; inlined) */
static inline void Spring_DirToLocal(Vec4 *out, const SoultreeNode *node, Vec4 v)
{
    const Vec4 *m = node->world;
    V4 r;

    VU0_TOLOCALDIR(&r, &v, m);
    *out = r;
}

/* p (by value, world) on node, into out (VU0; inlined) */
static inline void Spring_ToLocal(Vec4 *out, const SoultreeNode *node, Vec4 p)
{
    const Vec4 *m = node->world;
    V4 r;

    VU0_TOLOCAL(&r, &p, m);
    *out = r;
}

/* 0x001950d0 (756 B) force at at (world) onto body: added to its force,
   and (unless at is the origin) its torque about the centre of mass, in
   the body's frame and scaled by torqueScale (about y alone with yawOnly) */
void SpringCollisionModel_ApplyForce(SpringCollisionModel *self, PhysicsRigidBody *body,
                                     const Vec4 *force, const Vec4 *at, float torqueScale)
{
    Vec4 f, a;
    VEC4_COPY_CTOR2(&f, force, &a, at);

    Spring_AddTo(&body->force, f);
    bool same0 = Vec3_Eq(&a, &(Vec4 &)s_origin);

    if (same0)
        return;
    V4 fl;
    V4 r;
    Spring_DirToLocal(&fl, body->model, f);
    Spring_ToLocal(&r, body->model, a);
    if (self->useCentre != 0)
        r = r - *(V4 *)&self->centre;
    else
        r = r - *(V4 *)&self->body->centreOfMass;
    V4M t;
    t.SetCross(r, fl);
    if (self->yawOnly != 0) {
        t.x = 0.0f;
        t.z = 0.0f;
    }
    Spring_AddCopy(&body->torque, t * torqueScale);
}

/* a direction taken to a node's space / to the world, as a temporary */
struct SpringDirToLocal : Vec4 {
    SpringDirToLocal(SoultreeNode *n, const Vec4 *v) { SoultreeObject_DirToLocal(this, n, v); }
};
struct SpringDirToWorld : Vec4 {
    SpringDirToWorld(SoultreeNode *n, const Vec4 *v) { SoultreeObject_DirToWorld(this, n, v); }
};
/* a body's vector getter (the vector returned by value) */
#define RB_GETV(b, slot)        VIRTUAL_CALL((b), base.vptr, (slot), V4 (*)(PhysicsRigidBody *))((b))

/* a's x, y and z plus b's, member by member (inlined) */
static inline void Spring_AddIn(V4 &a, const Vec4 &b)
{
    a.x = a.x + b.x;
    a.y = a.y + b.y;
    a.z = a.z + b.z;
}

/* p through the matrix m into out (VU0; inlined) */
static inline void Spring_Transform(Vec4 *out, const Vec4 *p, const Vec4 *m)
{
    VU0_Transform(out, p, m);
}

/* 0x001953d0 (664 B) relVel: the velocity of the body at at (world, from
   its velocity and spin about the centre of mass) less other's there */
void SpringCollisionModel_RelVelocity(SpringCollisionModel *self, const Vec4 *at,
                                      PhysicsRigidBody *other)
{
    Vec4 a;
    VEC4_COPY_CTOR(&a, at);
    V4 r, w, v, ov, oc, orr, spare;

    r = *(V4 *)&a - *(V4 *)&self->worldCentre;
    *(Vec4 *)&r = SpringDirToLocal(self->body->model, &r);
    w.SetCross(*(V4 *)&self->body->spin, r);
    *(Vec4 *)&v = SpringDirToWorld(self->body->model, &w);
    Spring_AddIn(v, self->body->velocity);
    if (other == NULL) {
        *(Vec4 *)&ov = s_origin;
    } else {
        Spring_Transform(&oc, &other->centreOfMass, other->model->world);
        orr = *(V4 *)&a - oc;
        w.SetCross(RB_GETV(other, RB_SLOT_GET_SPIN), orr);
        ov = RB_GETV(other, RB_SLOT_GET_VELOCITY) + w;
    }
    *(V4 *)&self->relVel = v - ov;
}

/* 0x00195670 (540 B) the spring along normal: stiffness x depth (at most
   maxDepth) less damping x the speed into it (within maxSpeed), never
   pulling; against a body scaled by the lighter's mass over the
   heavier's, and the opposite force on it. A body ignores the groups in
   its ignoreGroups. (Unoptimized, as every function with VU0 code: v is
   one register for the speed and for its clamped value, so the load of
   the limit beside the first decides the register of both) */
void SpringCollisionModel_SpringForce(SpringCollisionModel *self, float depth, const Vec4 *normal,
                                      const Vec4 *at, PhysicsRigidBody *other, u32 group)
{
    Vec4 n, a;
    VEC4_COPY_CTOR2(&n, normal, &a, at);
    V4 force;
    float scale, k, c, d, v, f;

    if (self->useImpulses != 0 && (other == NULL || self->bodySprings == 0)) {
        k = self->stiffness2;
        c = self->damping2;
    } else {
        k = self->stiffness;
        c = self->damping;
    }
    if (other != NULL) {
        if (!(self->body->mass <= other->mass))
            scale = self->body->invMass * other->mass;
        else
            scale = self->body->mass * other->invMass;
    } else {
        scale = 1.0f;
    }
    f = k * FMIN(depth, self->maxDepth);
    v = VU0_DOT3(&self->relVel, &n);
    v = FMIN(FMAX(v, -self->maxSpeed), self->maxSpeed);
    f = FMAX(f - c * v, 0.0f);
    scale = scale * f;
    force = *(V4 *)&n * scale;
    if ((self->body->ignoreGroups & group) == 0)
        SpringCollisionModel_ApplyForce(self, self->body, &force, &a, self->springTorque);
    if (other != NULL && (other->ignoreGroups & self->group) == 0)
        SpringCollisionModel_ApplyForce(self, other, &(-force), &a, self->springTorque);
}

/* |v| (0 for the zero vector; inlined) */
static inline float Spring_Length(const V4 &v)
{
    float sq = v.x * v.x + v.y * v.y + v.z * v.z;

    if (sq == 0.0f)
        return 0.0f;
    return 1.0f / RSQRTF(1.0f, sq);
}

/* 0x00195890 (676 B) friction against the sliding (relVel across normal):
   mu x the weight, full from a sliding speed of 2 up */
void SpringCollisionModel_FrictionForce(SpringCollisionModel *self, float mu,
                                        const Vec4 *normal, const Vec4 *at,
                                        PhysicsRigidBody *other, u32 group)
{
    Vec4 n, a;
    VEC4_COPY_CTOR2(&n, normal, &a, at);
    V4 vn, vt, dir, force;
    float s, len, t;

    vn = *(V4 *)&n * VU0_DOT3(&self->relVel, &n);
    vt = *(V4 *)&self->relVel - vn;
    dir.SetNormalized(vt);
    dir = -dir;
    len = Spring_Length(vt);
    t = FMIN(0.5f * len, 1.0f);
    s = 32.2f * (self->body->mass * (t * mu));
    force = dir * s;
    if ((self->body->ignoreGroups & group) == 0)
        SpringCollisionModel_ApplyForce(self, self->body, &force, &a, self->frictionTorque);
    if (other != NULL && (other->ignoreGroups & self->group) == 0)
        SpringCollisionModel_ApplyForce(self, other, &(-force), &a, self->frictionTorque);
}

/* b's field_180 and velocity plus d's (d by value), member by member (inlined) */
static inline void Spring_AddVelocity(PhysicsRigidBody *b, Vec4 d)
{
    b->field_180.x = b->field_180.x + d.x;
    b->field_180.y = b->field_180.y + d.y;
    b->field_180.z = b->field_180.z + d.z;
    b->velocity.x = b->velocity.x + d.x;
    b->velocity.y = b->velocity.y + d.y;
    b->velocity.z = b->velocity.z + d.z;
}

/* 0x00196cf0 (420 B) no moving or pushing into the surface: the body's
   velocity (and +0x180) and force lose their parts against normal */
void SpringCollisionModel_Stop(SpringCollisionModel *self, const Vec4 *normal, const Vec4 *at,
                               PhysicsRigidBody *other)
{
    Vec4 dv;
    float v, f;

    (void)at;
    (void)other;
    v = FMIN(VU0_DOT3(&self->body->velocity, normal), 0.0f);
    *(V4 *)&dv = *(V4 *)normal * -v;
    Spring_AddVelocity(self->body, dv);
    f = FMIN(VU0_DOT3(&self->body->force, normal), 0.0f);
    Spring_AddCopy(&self->body->force, *(V4 *)normal * -f);
}

/* --------------------------------------------------------------- part 2 */

extern void  PhysicsRigidBody_AddShift(PhysicsRigidBody *self, const Vec4 *d); /* FUN_00146250: into
                                                                                   +0x160, the most
                                                                                   along each way */
extern void  PhysicsRigidBody_AddTurn(PhysicsRigidBody *self, const Vec4 *d);  /* FUN_00146410: the
                                                                                   same, +0x170 */

/* rows x v: v.x row 0 + v.y row 1 + v.z row 2, w 1 (VU0) (inlined) */
static inline void SpringCollisionModel_MulRows(Vec4 *r, const Vec4 *rows, const Vec4 *v)
{
    float x = (rows[0].x * v->x + rows[1].x * v->y) + rows[2].x * v->z;
    float y = (rows[0].y * v->x + rows[1].y * v->y) + rows[2].y * v->z;
    float z = (rows[0].z * v->x + rows[1].z * v->y) + rows[2].z * v->z;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 1.0f;
}

/* out = rows x v (VU0; inlined) */
static inline void Spring_Rotate3x3(V4 *out, const V4 *v, const Vec4 *rows)
{
    VU0_ROTATE(out, v, rows);
}

/* out = rows x v (inlined) */
static inline void Spring_Rotate(V4 *out, const V4 *v, const Vec4 *rows)
{
    Spring_Rotate3x3(out, v, rows);
}

/* rows x v (v.x row 0 + v.y row 1 + v.z row 2, w 1) as a value (inlined; the
   VU0 code sits two inlines deeper, as in the original's registers) */
static inline V4 Spring_MulRows(const V4 &v, const Vec4 *rows)
{
    V4 r;

    Spring_Rotate(&r, &v, rows);
    return r;
}

/* b's field_190 and spin plus d's (d by value), member by member (inlined) */
static inline void Spring_AddSpin(PhysicsRigidBody *b, Vec4 d)
{
    b->field_190.x = b->field_190.x + d.x;
    b->field_190.y = b->field_190.y + d.y;
    b->field_190.z = b->field_190.z + d.z;
    b->spin.x = b->spin.x + d.x;
    b->spin.y = b->spin.y + d.y;
    b->spin.z = b->spin.z + d.z;
}

/* a . b (VU0; inlined) */
static inline float Spring_Dot(const V4 &a, const Vec4 &b)
{
    return VU0_DOT3(&a, &b);
}

/* 0x00195b40 (4524 B) the impulse response (useImpulses). Moving into the
   surface, the contact's velocity is reversed (by 1 + bounce: bounceWall,
   bounceFloor, or against a body bounceLight, 0.25 for heavy ones),
   through the effective mass of both bodies at the point (at the centre
   of mass with the *AtCentre flags): the velocity and spin (and +0x180,
   +0x190) take the impulse. Then the push into the surface is taken out
   (restByForce: the force; else the acceleration, through the same
   effective mass), and with pushOut the body is shifted and turned out by
   the depth (pushLinear, pushAngular). The other body takes the opposite
   with bodyImpulses. A body ignores the groups in its ignoreGroups (the
   resting and pushing parts are skipped then). 1 */
int SpringCollisionModel_Impulse(SpringCollisionModel *self, float depth, const Vec4 *normal,
                                 const Vec4 *at, PhysicsRigidBody *other, u32 group)
{
    Vec4 n, a;
    VEC4_COPY_CTOR2(&n, normal, &a, at);
    V4 t2, t1, t3, ot2, ot1, r, rl, orr, orl, oc, la, acc, oacc, u1, aw, u2, wa, wd, f, nl, onl, j;
    V4 dv, jl, tq, dw, u3, u4, u5, u6, u7, u8, p, dp, pl, ptq, dr;
    float bounce, invM, oInvM, k1, k2, inv, vn, s;
    s32   atCentre;

    if (other != NULL) {
        if (!(other->mass <= 1000.0f))
            bounce = 0.25f;
        else
            bounce = self->bounceLight;
    } else if (!(n.y <= 0.8f)) {
        bounce = self->bounceFloor;
    } else {
        bounce = self->bounceWall;
    }
    atCentre = 0;
    if (self->impulseAtCentre != 0 || (self->wallImpulseAtCentre != 0 && n.y < 0.8f) ||
        (self->bodyImpulseAtCentre != 0 && other != NULL))
        atCentre = 1;

    /* the arms from the centres of mass, in the bodies' frames */
    if (atCentre) {
        *(Vec4 *)&rl = s_origin;
        *(Vec4 *)&orl = s_origin;
    } else {
        r = *(V4 *)&a - *(V4 *)&self->worldCentre;
        Spring_DirToLocal(&rl, self->body->model, r);
        if (other != NULL) {
            Spring_Transform(&oc, &other->centreOfMass, other->model->world);
            orr = *(V4 *)&a - oc;
            Spring_DirToLocal(&orl, other->model, orr);
        }
    }

    /* 1 / the effective mass along the normal */
    invM = self->body->invMass;
    Spring_DirToLocal(&nl, self->body->model, n);
    t1.SetCross(rl, nl);
    t2 = Spring_MulRows(t1, self->body->invInertia);
    t3.SetCross(t2, rl);
    k1 = VU0_DOT3(&nl, &t3);
    if (other != NULL) {
        oInvM = other->invMass;
        Spring_DirToLocal(&onl, other->model, n);
        ot1.SetCross(orl, onl);
        ot2 = Spring_MulRows(ot1, other->invInertia);
        t3.SetCross(ot2, orl);
        k2 = VU0_DOT3(&onl, &t3);
    } else {
        *(Vec4 *)&onl = s_origin;
        oInvM = 0.0f;
        k2 = 0.0f;
    }
    inv = 1.0f / (k2 + (oInvM + (invM + k1)));

    /* the impulse */
    vn = VU0_DOT3(&self->relVel, &n);
    if (vn < 0.0f) {
        if ((self->body->ignoreGroups & group) == 0) {
            s = inv * (-(1.0f + bounce) * vn);
            j = *(V4 *)&n * s;
            dv = j * self->body->invMass;
            Spring_AddVelocity(self->body, dv);
            *(Vec4 *)&jl = SpringDirToLocal(self->body->model, &j);
            tq.SetCross(rl, jl);
            dw = Spring_MulRows(tq, self->body->invInertia);
            if (self->yawOnly != 0) {
                dw.x = 0.0f;
                dw.z = 0.0f;
            }
            Spring_AddSpin(self->body, dw * self->impulseSpin);
        }
        if (other != NULL && self->bodyImpulses != 0 &&
            (other->ignoreGroups & self->group) == 0) {
            dv = -j * other->invMass;
            Spring_AddVelocity(other, dv);
            *(Vec4 *)&jl = SpringDirToLocal(other->model, &j);
            tq.SetCross(orl, jl);
            dw = Spring_MulRows(tq, other->invInertia);
            if (self->yawOnly != 0) {
                dw.x = 0.0f;
                dw.z = 0.0f;
            }
            Spring_AddSpin(other, dw * -self->impulseSpin);
        }
    }
    if ((self->body->ignoreGroups & group) == 0) {

        /* resting: the push into the surface taken out */
        if (self->restByForce != 0) {
            vn = VU0_DOT3(&self->body->force, &n);
            if (vn < 0.0f) {
                f = *(V4 *)&n * (-self->restScale * vn);
                SpringCollisionModel_ApplyForce(self, self->body, &f, &a, self->springTorque);
                if (other != NULL && self->bodyImpulses != 0 &&
                    (other->ignoreGroups & self->group) == 0)
                    SpringCollisionModel_ApplyForce(self, other, &(-f), &a, self->springTorque);
            }
        } else {
            aw = Spring_MulRows(*(V4 *)&self->body->torque, self->body->invInertia);
            wa.SetCross(aw, rl);
            *(Vec4 *)&wd = SpringDirToWorld(self->body->model, &wa);
            la = *(V4 *)&self->body->force * self->body->invMass;
            acc = la + wd;
            if (other != NULL) {
                wa.SetCross(*(V4 *)&other->field_90, orl);
                *(Vec4 *)&wd = SpringDirToWorld(other->model, &wa);
                la = *(V4 *)&other->field_80;
                oacc = la + wd;
            } else {
                *(Vec4 *)&oacc = s_origin;
            }
            vn = Spring_Dot(acc - oacc, n);
            if (vn < 0.0f) {
                f = *(V4 *)&n * (inv * (-self->restScale * vn));
                SpringCollisionModel_ApplyForce(self, self->body, &f, &a, self->springTorque);
                if (other != NULL && self->bodyImpulses != 0)
                    SpringCollisionModel_ApplyForce(self, other, &(-f), &a, self->springTorque);
            }
        }

        /* pushed out by the depth */
        if (self->pushOut != 0 && !(depth <= 0.0f)) {
            p = *(V4 *)&n * (depth * inv);
            dp = p * self->pushLinear * self->body->invMass;
            PhysicsRigidBody_AddShift(self->body, &dp);
            *(Vec4 *)&pl = SpringDirToLocal(self->body->model, &p);
            ptq.SetCross(rl, pl);
            dr = Spring_MulRows(ptq, self->body->invInertia);
            s = self->pushAngular;
            dr.x *= s;
            dr.y *= s;
            dr.z *= s;
            if (self->yawOnly != 0) {
                dr.x = 0.0f;
                dr.z = 0.0f;
            }
            PhysicsRigidBody_AddTurn(self->body, &dr);
            if (other != NULL && self->bodyImpulses != 0) {
                dp = p * -self->pushLinear * other->invMass;
                PhysicsRigidBody_AddShift(other, &dp);
                *(Vec4 *)&pl = SpringDirToLocal(other->model, &p);
                ptq.SetCross(orl, pl);
                dr = Spring_MulRows(ptq, other->invInertia);
                s = -self->pushAngular;
                dr.x *= s;
                dr.y *= s;
                dr.z *= s;
                if (self->yawOnly != 0) {
                    dr.x = 0.0f;
                    dr.z = 0.0f;
                }
                PhysicsRigidBody_AddTurn(other, &dr);
            }
        }
    }
    return 1;
}

/* 0x00196ea0 (8 B) vtable slot 16: the base's (a tail call) */
int SpringCollisionModel_Render3D(SpringCollisionModel *self)
{
    return GameObject_Render3D(&self->base);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420f98 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420fb0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420fc0 */
static const void *SpringCollisionModel_typeinfo_bases[] = { /* 0x00420fd0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SpringCollisionModel_typeinfo[2] = { "SpringCollisionModel", SpringCollisionModel_typeinfo_bases }; /* 0x00420fe8 */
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
void *SpringCollisionModel_vtable[] = {       /* 0x004538b0 */
    (void *)SpringCollisionModel_typeinfo, 0, (void *)SpringCollisionModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)SpringCollisionModel_Step,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)SpringCollisionModel_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

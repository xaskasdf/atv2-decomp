/* BuoyancyModel.cpp - curated reconstruction of TU "BuoyancyModel.cpp"
 * (0x33d960-0x33e29f, asserts at 0x446f60): BuoyancyModel
 * (curated/buoyancy_model.h; vtable 0x460c90 : GameObject), a rigid
 * body's floating on a Water. QuadzillaUIObjects.cpp's code ends before
 * it; the collision lists (CollisionList, 0x33e2a0-) follow.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/buoyancy_model.h"
#include "curated/vtables.h"
#include "curated/water.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166510 */
extern void  Water_GetHeight(Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern void  Water_Disturb(Water *self, const Vec4 *pos, float amount);         /* 0x00199f80 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "BuoyancyModel.cpp";

#define BUOYANCY_VTABLE         (BuoyancyModel_vtable)

#define GRAVITY                 32.2f   /* ft/s^2 */

/* the vector header (static initializer 0x004514a0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b84c0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b84d0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b84e0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b84f0 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    VEC4_SET(&r, a->y * b->z - a->z * b->y, a->z * b->x - a->x * b->z,
             a->x * b->y - a->y * b->x, 0.0f);
    *out = r;
#endif
}

/* a model's direction / point in its frame, a point in the world, as temporaries */
struct BM_LocalDir : Vec4 {
    BM_LocalDir(SoultreeNode *m, const Vec4 &v) { SoultreeObject_DirToLocal(this, m, &v); }
};
struct BM_LocalPoint : Vec4 {
    BM_LocalPoint(SoultreeNode *m, const Vec4 &p) { SoultreeObject_PointToLocal(this, m, &p); }
};
struct BM_WorldPoint : Vec4 {
    BM_WorldPoint(SoultreeNode *m, const Vec4 &p) { SoultreeObject_PointToWorld(this, m, &p); }
};
/* a x b, the operands temporaries (inlined) */
static inline void BM_Cross(Vec4 *out, const Vec4 &a, const Vec4 &b)
{
    Cross3(out, &a, &b);
}

/* a world force at a world point: the force, and the torque about the
   centre of mass in local terms; nothing without a model
   (PhysicsRigidBody::AddForceAt, inlined) */
static inline void Body_AddForceAt(PhysicsRigidBody *body, Vec4 f, Vec4 at)
{
    Vec4 lf, r, t;

    if (body->model != NULL) {
        lf = BM_LocalDir(body->model, f);
        r = BM_LocalPoint(body->model, at);
        r = Vec4Diff(r, body->centreOfMass);
        body->force.x += f.x;
        body->force.y += f.y;
        body->force.z += f.z;
        Vec4_Default(&t);
        Cross3(&t, &r, &lf);
        body->torque.x += t.x;
        body->torque.y += t.y;
        body->torque.z += t.z;
    }
}

/* a world force through the centre of mass (PhysicsRigidBody::AddForce,
   inlined) */
static inline void Body_AddForce(PhysicsRigidBody *body, Vec4 f)
{
    body->force.x += f.x;
    body->force.y += f.y;
    body->force.z += f.z;
}

/* 0x0033d960 (120 B) */
BuoyancyModel *BuoyancyModel_ctor(BuoyancyModel *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = BUOYANCY_VTABLE;
    self->body = NULL;
    self->water = NULL;
    self->inWater = 0;
    self->fastCount = 0;
    self->fastPoints = NULL;
    self->fastLast = NULL;
    self->count = 0;
    self->points = NULL;
    self->last = NULL;
    self->maxDepth = 0.0f;
    self->fastK = 0.0f;
    self->fastC = 0.0f;
    self->k = 0.0f;
    self->c = 0.0f;
    self->drag = 0.0f;
    self->fastSpeed = 0.0f;
    return self;
}

/* 0x0033d9e0 (148 B) GameObject vtable slot 0 */
BuoyancyModel *BuoyancyModel_dtor(BuoyancyModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = BUOYANCY_VTABLE;
        if (self->fastPoints != NULL)
            Mem_Free(self->fastPoints, kFile, 34);
        if (self->points != NULL)
            Mem_Free(self->points, kFile, 37);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0033da80 (16 B) */
BuoyancyModel *BuoyancyModel_SetBody(BuoyancyModel *self, PhysicsRigidBody *body,
                                     struct Water *water)
{
    self->body = body;
    self->water = water;
    return self;
}

/* the critical damping coefficient 2 d sqrt(m k) (inlined) */
static inline float Buoyancy_Damping(float d, float m, float k)
{
    return 2.0f * d * SQRTF(m * k);
}

/* 0x0033da90 (320 B) the depth limit, the springs (stiffness: the body's
   weight times the factor, per foot; damping: the ratio of critical), the
   speed above which the fast set is used and the drag */
void BuoyancyModel_SetParams(BuoyancyModel *self, float maxDepth, float fastStiffness,
                             float fastDamping, float stiffness, float damping, float fastSpeed,
                             float drag)
{
    self->maxDepth = maxDepth;
    self->drag = drag;
    self->fastSpeed = fastSpeed;
    self->fastK = FABSF(GRAVITY * (fastStiffness * self->body->mass));
    if (!(self->body->mass <= 0.0f || self->fastK <= 0.0f))
        self->fastC = Buoyancy_Damping(fastDamping, self->body->mass, self->fastK);
    else
        self->fastC = 0.0f;
    self->k = FABSF(GRAVITY * (stiffness * self->body->mass));
    if (!(self->body->mass <= 0.0f || self->k <= 0.0f))
        self->c = Buoyancy_Damping(damping, self->body->mass, self->k);
    else
        self->c = 0.0f;
}

/* the two points' x, y and z equal (inlined) */
static inline int Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* 0x0033dbd0 (444 B) a point p on node (unless there is one already) */
void BuoyancyModel_AddPoint(BuoyancyModel *self, const Vec4 *p, SoultreeNode *node)
{
    Vec4 v;
    VEC4_COPY_SQ(&v, p);
    BuoyancyPoint *pt;
    s32 found = 0;
    s32 i;

    for (i = 0; i < self->count; i++) {
        pt = &self->points[i];
        if (Vec4_Equal3(&v, &pt->local) && node == pt->node)
            found = 1;
    }
    if (found)
        return;
    self->points = (BuoyancyPoint *)Mem_Realloc(self->points, (self->count + 1) * 0x30, kFile,
                                                104);
    self->points[self->count].node = node;
    self->points[self->count].local = v;
    self->points[self->count].field_24 = 0;
    self->points[self->count].world = s_origin;
    self->last = &self->points[self->count];
    self->count++;
}

/* 0x0033dd90 (1288 B) GameObject vtable slot 13 (dt not used): each point
   under the surface (its depth at most maxDepth) pushes the body up with
   k depth - c (the point's vertical speed) and stirs the water by 0.02 of
   that speed (at most 0.2); in the water the drag too. 1 */
int BuoyancyModel_Step(BuoyancyModel *self, float dt)
{
    PhysicsRigidBody *body;
    BuoyancyPoint *pt, *last;
    Vec4 origin, up, spin, p, v, rel, f, drag;
    float k, c, depth, vy, stir, push;

    (void)dt;
    (void)s_axisX;
    (void)s_axisZ;
    Vec4_Default(&origin);
    Vec4_Default(&up);
    up = s_axisY;
    origin = s_origin;
    if (!(self->body->speed <= self->fastSpeed) && (pt = self->fastPoints) != NULL) {
        last = self->fastLast;
        k = self->fastK;
        c = self->fastC;
    } else {
        pt = self->points;
        if (pt != NULL) {
            last = self->last;
            k = self->k;
            c = self->c;
        } else
            return 1;
    }
    Vec4_Default(&spin);
    Vec4_Default(&p);
    Vec4_Default(&v);
    Vec4_Default(&rel);
    Vec4_Default(&f);
    Vec4_Default(&drag);
    self->inWater = 0;
    do {
        p = BM_WorldPoint(pt->node, pt->local);
        pt->world = p;
        Water_GetHeight((Water *)self->water, &pt->world, NULL, 0);
        depth = pt->world.y - p.y;
        depth = FMIN(depth, self->maxDepth);
        if (!(depth <= 0.0f)) {
            self->inWater = 1;
            BM_Cross(&spin, self->body->worldSpin, Vec4Diff(p, self->body->position));
            v = Vec4Sum(self->body->velocity, spin);
            rel = Vec4Diff(v, origin);
            vy = rel.y;
            stir = 0.02f * vy;
            if (stir < -0.2f)
                stir = -0.2f;
            else if (!(stir <= 0.2f))
                stir = 0.2f;
            Water_Disturb((Water *)self->water, &p, stir);
            push = k * depth - c * vy;
            f = Vec4Scaled(up, push);
            Body_AddForceAt(self->body, f, p);
        }
        pt++;
    } while (pt <= last);
    if (self->inWater) {
        body = self->body;
        rel = Vec4Diff(body->velocity, origin);
        drag = Vec4Scaled(rel, self->drag);
        Body_AddForce(self->body, drag);
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00446f98 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446fb0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00446fc0 */
static const void *BuoyancyModel_typeinfo_bases[] = {        /* 0x00446fd0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *BuoyancyModel_typeinfo[2] = { "BuoyancyModel", BuoyancyModel_typeinfo_bases };       /* 0x00446fe8 */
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
void *BuoyancyModel_vtable[] = {              /* 0x00460c90 */
    (void *)BuoyancyModel_typeinfo, 0, (void *)BuoyancyModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)BuoyancyModel_Step,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

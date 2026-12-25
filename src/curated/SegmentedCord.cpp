/* SegmentedCord.cpp - curated reconstruction of TU "SegmentedCord.cpp"
 * (0x334970-0x33522f, asserts at 0x4463f0): SegmentedCord (vtable
 * 0x460670 : GameObject; curated/particle_physics.h), a cord of model
 * segments hanging from a point on a node (the toys' ropes): a particle
 * per segment under gravity and drag, each kept its length from the one
 * above (the first from the hanging point). ConstrainedParticlePhysics.cpp
 * ends before it; QuadzillaEventHockey.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/particle_physics.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/renderable_object.h"  /* RO_SLOT_LOAD */
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/v4.h"                 /* V4: the vector class */

extern void  SoultreeObject_GetPositionIn(SoultreeObject *self, SoultreeObject *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_SetPositionVal(SoultreeObject *self, Vec4Arg p); /* 0x001657c0 */
extern void  SoultreeObject_SetOrientation(SoultreeObject *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_SetOrientationIn(SoultreeObject *self, SoultreeObject *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode, s32 keep,
                                             s32 exact);                        /* 0x00164f60 */
extern void  SoultreeObject_GetAxesIn(SoultreeObject *self, SoultreeObject *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_SetPositionIn(SoultreeObject *self, SoultreeObject *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode); /* 0x00168080 */
extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *node, int active);  /* 0x001b10d0 */
extern GameObject *GameObject_AddChild(GameObject *self, GameObject *child, u32 events); /* 0x00105fa0 */
extern float sqrtf(float x);                                                    /* VU0 rsqrt */

static const char kFile[] = "SegmentedCord.cpp";

#define CORD_VTABLE             (SegmentedCord_vtable)
#define GRAVITY                 32.2f
#define OWNER_SPACE(o, i)       ((*(void ***)((u8 *)(o) + 0x4c8))[i])

/* the vector header (static initializer 0x004511f0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8340 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8350 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8360 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8370 */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x00334970 (136 B) its system's forces: gravity and a drag of 2.4 the
   velocity */
static void Cord_Forces(PhysicsParticle *p, ParticleSystem *sys)
{

    (void)sys;
    p->accel.y = p->accel.y - GRAVITY;
    static float s_drag = 2.4f;    /* 0x004b8380 (function-local, set once to 2.4); gp-0x792c */
    {
        float vx, vy, vz, k;

        k = s_drag;
        vx = k * p->vel.x;
        vz = k * p->vel.z;
        vy = k * p->vel.y;
        p->accel.x = p->accel.x - vx;
        p->accel.y = p->accel.y - vy;
        p->accel.z = p->accel.z - vz;
    }
}

/* 0x00334a00 (112 B) */
SegmentedCord *SegmentedCord_ctor(SegmentedCord *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = CORD_VTABLE;
    Vec4_Default(&self->offset);
    Vec4_Default(&self->anchor);
    self->count = 0;
    self->offset = s_origin;
    self->segments = NULL;
    self->attach = NULL;
    self->links = NULL;
    self->system = NULL;
    return self;
}

/* 0x00334a70 (252 B) GameObject vtable slot 0: the segment list and the
   links (the segments and the system are its children) */
SegmentedCord *SegmentedCord_dtor(SegmentedCord *self, short flag)
{
    ParticleDistanceConstraint *c;
    s32 i;

    if (self != NULL) {
        self->base.vptr = CORD_VTABLE;
        if (self->segments != NULL)
            Mem_Free(self->segments, kFile, 35);
        if (self->links != NULL) {
            for (i = 0; i < self->count; i++) {
                c = self->links[i];
                if (c != NULL && c != NULL)
                    VIRTUAL_CALL(&(c)->base, vptr, ((2) * 4), void (*)(ParticleConstraint *, short))(&c->base, 1);
            }
            Mem_Free(self->links, kFile, 43);
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the hanging point in the world, from the node (inlined twice) */
static inline void Cord_Anchor(SegmentedCord *self)
{
    Vec4 d;

    SoultreeObject_GetPositionIn(self->attach, NULL, &self->anchor);
    SoultreeObject_DirToWorld(&d, self->attach, &self->offset);
    self->anchor.x = self->anchor.x + d.x;
    self->anchor.y = self->anchor.y + d.y;
    self->anchor.z = self->anchor.z + d.z;
}

/* 0x00334b70 (1036 B) count segments of model (the last of lastModel when
   given) hung length apart below offset on attach, in owner's search
   space, as its children; the particles where they are, linked */
void SegmentedCord_Init(SegmentedCord *self, s32 count, float length, const char *model,
                        void *owner, s32 space, struct SoultreeNode *attach, const Vec4 *offset,
                        const char *lastModel)
{
    Vec4 off;
    VEC4_COPY_CTOR(&off, offset);
    SoultreeNode *n;
    ParticleSystem *sys;
    ParticleDistanceConstraint *c;
    Vec4 pos, unused0, unused1;
    s32 i;

    (void)s_axisX;
    self->count = count;
    self->attach = attach;
    self->offset = off;
    self->owner = owner;
    self->segments = (SoultreeNode **)Mem_AllocTemp(self->count * 4, kFile, 61);
    self->links = (ParticleDistanceConstraint **)Mem_AllocTemp(self->count * 4, kFile, 62);
    Cord_Anchor(self);
    Vec4_Default(&pos);
    pos = self->anchor;
    for (i = 0; i < self->count; i++) {
        n = (SoultreeNode *)Mem_New(0x1d0, kFile, 73);
        if (n != NULL)
            n = PSXRenderableObject_ctor(n, 1);
        self->segments[i] = n;
        if (!(lastModel == NULL || i != self->count - 1))
            VIRTUAL_CALL(self->segments[i], vptr, RO_SLOT_LOAD, void (*)(SoultreeNode *, const char *, s32, s32))(
                self->segments[i], lastModel, 0, 0);
        else
            VIRTUAL_CALL(self->segments[i], vptr, RO_SLOT_LOAD, void (*)(SoultreeNode *, const char *, s32, s32))(
                self->segments[i], model, 0, 0);
        SoultreeObject_SetPositionVal(self->segments[i], VEC4_ARG(&pos));
        SoultreeObject_SetOrientation(self->segments[i], &s_axisZ, &s_axisY, 0, 1, 0);
        SoultreeObject_InsertInSpace(self->segments[i], OWNER_SPACE(self->owner, space), 2);
        GameObject_AddChild(&self->base, UPCAST_M(self->segments[i], go), 0);
        pos.y = pos.y - length;
        c = (ParticleDistanceConstraint *)Mem_New(0x18, kFile, 95);
        if (c != NULL)
            c = ParticleDistanceConstraint_ctor(c);
        self->links[i] = c;
    }
    Vec4_Default(&unused0);
    Vec4_Default(&unused1);
    sys = (ParticleSystem *)Mem_New(0x58, kFile, 102);
    if (sys != NULL)
        sys = ParticleSystem_ctor(sys, 1);
    self->system = sys;
    ParticleSystem_Init(self->system, self->count, 0, NULL, self->count,
                        (ParticleConstraint **)self->links, self);
    self->system->forces = Cord_Forces;
    GameObject_AddChild(&self->base, &self->system->base, 2);
    for (i = 0; i < self->count; i++)
        SoultreeObject_GetPositionIn(self->segments[i], NULL, &self->system->particles[i].pos);
    ParticleDistanceConstraint_Set(self->links[0], length, NULL, &self->system->particles[0],
                                   &self->anchor, 1);
    for (i = 0; i < self->count - 1; i++)
        ParticleDistanceConstraint_Set(self->links[i + 1], length, &self->system->particles[i],
                                       &self->system->particles[i + 1], NULL, 1);
    GameObject_Self(&self->base);
}

/* x, y and z equal (inlined) */
static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a direction turned to the world by a node, as a temporary */
struct CordToWorld : Vec4 {
    CordToWorld(SoultreeNode *n, const Vec4 *v) { SoultreeObject_DirToWorld(this, n, v); }
};

/* a's x, y and z plus d's, member by member (inlined) */
static inline void Cord_AddTo(Vec4 *a, const Vec4 &d)
{
    a->x = a->x + d.x;
    a->y = a->y + d.y;
    a->z = a->z + d.z;
}

/* Cord_Anchor at the caller's level: the turned offset is a temporary
   there, before the loop's */
#define Cord_AnchorM(self) \
    { \
        SoultreeObject_GetPositionIn((self)->attach, NULL, &(self)->anchor); \
        Cord_AddTo(&(self)->anchor, CordToWorld((self)->attach, &(self)->offset)); \
    }

/* 0x00334f80 (688 B) GameObject vtable slot 12: the hanging point
   followed; each segment at its particle, its up axis along its link
   (straight up when the link is 0), its forward kept */
int SegmentedCord_Tick(SegmentedCord *self, float dt)
{
    static s32 s_unused = -1;       /* 0x004b8388, guarded (gp-0x7928) */
    s32 i;
    ParticleDistanceConstraint *c;

    (void)s_unused;
    Cord_AnchorM(self);
    V4 fwd;
    V4 d;
    for (i = 0; i < self->count; i++) {
        c = (ParticleDistanceConstraint *)self->system->post[i];
        if (c->anchor != NULL)
            d = *(V4 *)c->anchor - *(V4 *)&c->b->pos;
        else
            d = *(V4 *)&c->a->pos - *(V4 *)&c->b->pos;
        d.SetNormalized(d);
        if (Vec4_Equal3(&d, &s_origin) != false)
            *(Vec4 *)&d = s_axisY;
        SoultreeObject_GetAxesIn(self->segments[i], NULL, &fwd, NULL);
        SoultreeObject_SetPositionIn(self->segments[i], NULL, &c->b->pos);
        SoultreeObject_SetOrientationIn(self->segments[i], NULL, &fwd, &d, 1, 0, 0);
    }
    return GameObject_Tick(&self->base, dt);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00446428 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446440 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00446450 */
static const void *SegmentedCord_typeinfo_bases[] = {        /* 0x00446460 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SegmentedCord_typeinfo[2] = { "SegmentedCord", SegmentedCord_typeinfo_bases };       /* 0x00446478 */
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
void *SegmentedCord_vtable[] = {              /* 0x00460670 */
    (void *)SegmentedCord_typeinfo, 0, (void *)SegmentedCord_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SegmentedCord_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

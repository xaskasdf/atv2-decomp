/* QuadzillaRider.cpp - curated reconstruction of TU "QuadzillaRider.cpp"
 * (0x2d5930-0x2dacbf, its name at 0x439d20): the rider (see
 * curated/quadzilla_rider.h) - QuadzillaRider, a Character seated on its
 * QuadzillaVehicle: its 64 motions (the man's "M_" or the woman's "F_"
 * set), the poses blended from the quad's steering and lean, the tricks'
 * and the stunts' poses, its Wrecker (the body thrown off the quad), the
 * woman's hair (a chain of seven particles), the first-person arms of a
 * local player, the voice and the body's impacts; and before it the
 * homogeneous polygon clipper the portals use. Three GameObject thunks
 * close the TU. QuadzillaUIManagers.cpp ends before it; the
 * PhysicsAnimatedBody TU follows at 0x2dacc0.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/quadzilla_rider.h"
#include "curated/quadzilla_event.h"    /* QuadzillaEvent, QuadzillaScene, QuadzillaGame, the emitters */
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"  /* QuadzillaVehicle: the controls, the dirt */
#include "curated/first_person_arms.h"  /* the left and right arms */
#include "curated/wrecker.h"            /* Wrecker */
#include "curated/ik_chain.h"           /* IKChain */
#include "curated/particle_physics.h"   /* ParticleSystem, the constraints */
#include "curated/physics_object.h"     /* PhysicsRigidBody */
#include "curated/motion.h"             /* MotionLibrary_Find, g_motionLibrary */
#include "curated/renderable_object.h"  /* RenderableObject, PSXRenderableObject_SetNearDistance */
#include "curated/screen_text_font.h"   /* ScreenTextFont_*, ScreenTextFontManager_Find */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/sound_emitters.h"     /* AuralScape_AddEmitter */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, strcat, g_materialTable */
#include "curated/psx_control.h"        /* ControlInterface (the trick buttons) */
#include "curated/game_random.h"        /* rand, Noise1 */
#include "curated/v4.h"                 /* V4: the vector class */

extern float fabsf(float x);                                                    /* abs.s */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode); /* 0x00168080 */
extern CharacterMotion *Character_FindEntry(Character *self, Motion *m);       /* 0x0013eb50 */
extern void  Character_SaveBlendSource(Character *self);                        /* 0x0013ea60 */
extern void  Character_PoseMixAt(Character *self, CharacterMotion *a, CharacterMotion *b,
                                 int mirrored, const Vec4 *rots, const Vec4 *poss, float phase,
                                 float mix, float blend);                       /* 0x0013f230 */
extern void  Character_PoseMix4At(Character *self, CharacterMotion *a, CharacterMotion *b,
                                  CharacterMotion *c, CharacterMotion *d, int mirrored,
                                  const Vec4 *rots, const Vec4 *poss, float phase, float mixAB,
                                  float mixAC, float blend);                    /* 0x0013f870 */
extern void  SoultreeObject_SetMatrix(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00164c00 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_SetPositionIn(SoultreeNode *self, SoultreeNode *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode,
                                             s32 keep, s32 exact);              /* 0x00164f60 */

extern char  g_riderDir[];                      /* 0x004059d0 "rider\" */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */

static const char kFile[] = "QuadzillaRider.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define CHAR(r)                 ((Character *)(r))
#define GO_DELTA(go)            (*(s32 *)((u8 *)(go) + 0x30))   /* the vbase's distance */
#define GO_SLOT_RELEASE         0x10    /* BaseObject's Release */
#define GO_RELEASE(o)           VIRTUAL_CALL(((GameObject *)(o)), vptr, GO_SLOT_RELEASE, int (*)(GameObject *))( \
                                    (GameObject *)(o))
#define CONSTRAINT_DELETE(c)    VIRTUAL_CALL(((ParticleConstraint *)(c)), vptr, ((2) * 4), void (*)(ParticleConstraint *, s32))( \
                                    (ParticleConstraint *)(c), 1)
#define QUAD_DRIVER(q)          ((q)->base.base.driver)
#define RECORD(q)               ((RaceRecord *)(q)->base.base.driver)
#define RACERS(q)               ((RaceStatus *)(q)->base.base.racers)
#define EVENT()                 (GAME()->event)
#define EVENT_CALL(slot)        VIRTUAL_CALL(EVENT(), vptr, (slot), void (*)(GameObject *, RaceRecord *))
#define TRICK_OVERLAY(i)        (((GameObject **)((u8 *)((QuadzillaEvent *)EVENT())->overlays + 0x50))[i])
#define CONTROL()               (&GAME()->base.base.control->base)
/* the control's (its vptr at +0xd20) slot 0x18: an action held on player's pad */
#define CONTROL_HELD(action, player) \
    VIRTUAL_CALL(CONTROL(), vptr, 0x18, int (*)(ControlInterface *, u32, s32, u32, s32))( \
        CONTROL(), action, 2, 0x3f, player)
#define RAND01()                (4.656613e-10f * (float)rand())
/* rand() as a float in [0, 1] (inlined) */
static inline float R_Rand01(void)
{
    return 4.656613e-10f * (float)rand();
}
#define FLT_MAX_                3.4028235e38f

/* a trick's times (24, the stunts' order; 0x00408770) */
typedef struct RiderTrick {
    float       holdStart;          /* +0x0 the time into it a held button holds it */
    float       field_4;            /* +0x4 */
    float       seatTime;           /* +0x8 0.5: seated again with this much of the motion left */
    float       points;             /* +0xc 500 .. 2000 */
} RiderTrick;

static const RiderTrick s_tricks[24] = {
    { 0.91f, 1.01f, 0.5f, 500.0f },  { 0.83f, 0.93f, 0.5f, 500.0f },
    { 0.66f, 0.76f, 0.5f, 500.0f },  { 1.0f, 1.1f, 0.5f, 500.0f },
    { 0.91f, 1.01f, 0.5f, 500.0f },  { 0.83f, 0.93f, 0.5f, 500.0f },
    { 0.66f, 0.76f, 0.5f, 500.0f },  { 0.91f, 1.01f, 0.5f, 500.0f },
    { 0.83f, 0.93f, 0.5f, 1000.0f }, { 1.0f, 1.1f, 0.5f, 1000.0f },
    { 1.08f, 1.18f, 0.5f, 1000.0f }, { 1.08f, 1.18f, 0.5f, 1000.0f },
    { 0.83f, 0.93f, 0.5f, 1500.0f }, { 1.0f, 1.1f, 0.5f, 1500.0f },
    { 0.91f, 1.01f, 0.5f, 1500.0f }, { 1.07f, 1.17f, 0.5f, 1500.0f },
    { 1.16f, 1.26f, 0.5f, 1500.0f }, { 0.83f, 0.93f, 0.5f, 1500.0f },
    { 0.91f, 1.01f, 0.5f, 1500.0f }, { 1.0f, 1.1f, 0.5f, 1500.0f },
    { 0.91f, 1.01f, 0.5f, 2000.0f }, { 1.0f, 1.1f, 0.5f, 2000.0f },
    { 0.66f, 0.76f, 0.5f, 2000.0f }, { 1.16f, 1.26f, 0.5f, 2000.0f },
};

/* the vector header (static initializer 0x00450070) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9430 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9440 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9450 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a9460 (not used) */

/* the virtual base's vptr and distance set (inlined in the ctor and dtor) */
static inline void QuadzillaRider_SetBase(QuadzillaRider *self)
{
    self->vptr = QUADZILLARIDER_VTABLE;
    self->vbase->vptr = QUADZILLARIDER_GO_VTABLE;
    GO_DELTA(self->vbase) = (s32)(((u8 *)self + 0x5c8) - (u8 *)self->vbase);
}

/* VU0 CLIPw.xyz: the sides of the view volume p is out of (+x, -x, +y,
   -y, +z, -z in bits 0 .. 5) (inlined) */
static inline u32 Vec4_ClipFlags(const Vec4 *p)
{
    float w = FABSF(p->w);
    u32 f = 0;

    if (p->x > w)
        f |= 0x01;
    if (p->x < -w)
        f |= 0x02;
    if (p->y > w)
        f |= 0x04;
    if (p->y < -w)
        f |= 0x08;
    if (p->z > w)
        f |= 0x10;
    if (p->z < -w)
        f |= 0x20;
    return f;
}

/* a + t (b - a), all four (inlined) */
static inline void Vec4_Lerp(Vec4 *r, const Vec4 *a, const Vec4 *b, float t)
{
    r->x = a->x + t * (b->x - a->x);
    r->y = a->y + t * (b->y - a->y);
    r->z = a->z + t * (b->z - a->z);
    r->w = a->w + t * (b->w - a->w);
}

/* how far p is out past a side of the view volume: positive out (+axis,
   side 0) or negative out (-axis, side 1) (inlined) */
static inline float ClipDistance(const Vec4 *p, s32 axis, s32 side)
{
    float v = (&p->x)[axis];

    if (side == 0)
        return v - p->w;
    return p->w + v;
}

#ifdef __MWERKS__
/* VU0 CLIPw.xyz: the sides of the view volume p is out of (bits 0 .. 5),
   through vi18 and a local (inlined) */
static inline u32 Vec4_ClipVU0(const Vec4 *p)
{
    u32 f;

    __asm__ __volatile__(
    "lqc2 $vf1, 0(%1)\n"
    "vclipw.xyz $vf1, $vf1w\n"
    "vnop\n"
    "vnop\n"
    "vnop\n"
    "vnop\n"
    "cfc2.ni $8, $vi18\n"
    "andi $8, $8, 0x3f\n"
    "sw $8, 0(%0)\n"
        : : "r"(&f), "r"(p) : "$8", "memory");
    return f;
}
#else
#define Vec4_ClipVU0 Vec4_ClipFlags
#endif

extern Vec4 *Vec4_ctor(Vec4 *self);                                             /* 0x0011a3d0 */
extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */

/* a point copied a member at a time (inlined) */
static inline void Vec4_Copy(Vec4 *d, const Vec4 *s)
{
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
    d->w = s->w;
}

/* n points copied, a member at a time (inlined) */
static inline void Vec4_CopyN(Vec4 *d, const Vec4 *s, s32 n)
{
    for (; n > 0; n--) {
        d->x = s->x;
        d->y = s->y;
        d->z = s->z;
        d->w = s->w;
        d++;
        s++;
    }
}

/* 0x002d5930 (968 B) the polygon in (count points, at most 10)
   clipped to the view volume in homogeneous space, plane by plane (z-,
   z+, y-, y+, x-, x+); the points left into out. Their count: 0 when
   none is left (or there were too many) */
int Poly_ClipHomogeneous(Vec4 *out, Vec4 *in, int count)
{
    static Vec4 s_clip[2][16];          /* 0x004a9230 (constructed once, guarded) */
    static s8 s_clipMade;
    Vec4 unused;
    Vec4 *dst;
    Vec4 *prev;
    float d0;
    float d1;
    float t;
    s32 side;
    u32 bit;
    u32 prevFlags;
    u32 curFlags;
    s32 i;
    s32 plane;
    s32 n;
    s32 axis;

    if (!s_clipMade) {
        __construct_array(s_clip, (void *)Vec4_ctor, NULL, 0x10, 0x20);
        s_clipMade = 1;
    }
    VU0_SET_DEFAULT(&unused);
    if (count > 10)
        return 0;
    dst = s_clip[0];
    for (i = count; i > 0; i--) {
        Vec4_Copy(dst, in);
        in++;
        dst++;
    }
    for (plane = 5; plane >= 0; plane--) {
        side = plane & 1;
        axis = plane >> 1;
        bit = 1u << plane;
        in = s_clip[side ^ 1];
        dst = s_clip[side];
        prev = &in[count - 1];
        n = 0;
        for (i = 0; i < count; i++) {
            prevFlags = Vec4_ClipVU0(prev) & bit;
            curFlags = Vec4_ClipVU0(in) & bit;
            if ((prevFlags | curFlags) == 0) {
                Vec4_Copy(&dst[n++], prev);
            } else if ((prevFlags & curFlags) == 0) {
                if (side != 0) {
                    d0 = prev->w + ((float *)prev)[axis];
                    d1 = in->w + ((float *)in)[axis];
                } else {
                    d0 = ((float *)prev)[axis] - prev->w;
                    d1 = ((float *)in)[axis] - in->w;
                }
                t = 1.0f / (d0 - d1);
                if (prevFlags != 0) {
                    d0 = -d1;
                    t = t * d0;
                    Vec4_Lerp(&dst[n++], in, prev, t);
                } else {
                    Vec4_Copy(&dst[n++], prev);
                    t = t * d0;
                    Vec4_Lerp(&dst[n++], prev, in, t);
                }
            }
            prev = in;
            in++;
        }
        count = n;
        if (count == 0)
            return 0;
    }
    in = s_clip[0];
    dst = out;
    for (i = count; i > 0; i--) {
        Vec4_Copy(dst, in);
        in++;
        dst++;
    }
    return count;
}

/* 0x002d5d00 (92 B) the rider's materials' shader callback: the quad's
   dirt into bits 4-11 of the packet's register at +0xe0. 0 */
int QuadzillaRider_MaterialCallback(void *arg, ShaderAnim *anim)
{
    QuadzillaVehicle *quad = (QuadzillaVehicle *)arg;
    PSXPixelAnimationData *pix = anim->pixelAnim;

    if (pix != NULL) {
        static u64 s_mask = 0xff0;      /* 0x004a9470, guarded */
        u64 *reg = (u64 *)((u8 *)pix->packet + 0xe0);

        *reg = (*reg & ~s_mask) | ((u64)quad->dirt << 4);
    }
    return 0;
}

/* 0x002d5d60 (100 B) the hair's forces: gravity (32.2 ft/s^2) and the
   rider's drag on the particle's velocity */
static void QuadzillaRider_HairForce(PhysicsParticle *p, ParticleSystem *sys)
{
    QuadzillaRider *rider;
    float x, y, z, k;

    p->accel.y -= 32.2f;
    rider = (QuadzillaRider *)sys->userData;
    k = rider->hairDrag;
    x = k * p->vel.x;
    z = k * p->vel.z;
    y = k * p->vel.y;
    p->accel.x += x;
    p->accel.y += y;
    p->accel.z += z;
}

/* 0x002d5dd0 (1084 B) on no quad: the seat at the origin, the poses
   centered, no trick, no landing, the stand-up speed 10 */
/* "this" kept in its stack slot: reloaded at each statement */
#define self ((QuadzillaRider *)rider)
void *QuadzillaRider_ctor(void *volatile rider, s32 vbase, int active)
{
    s32 i;

    if ((short)vbase != 0) {
        QuadzillaRider *p = self;

        p->vbase = &p->go;
        GameObject_ctor(&self->go, 1);
    }
    Character_ctor(CHAR(self), 0, active);
    self->vptr = QUADZILLARIDER_VTABLE;
    self->vbase->vptr = QUADZILLARIDER_GO_VTABLE;
    {
        QuadzillaRider *p = self;

        GameObject *vb = p->vbase;

        GO_DELTA(vb) = (s32)(((u8 *)p + 0x5c8) - (u8 *)vb);
    }
    VU0_SET_DEFAULT(&self->seatOffset);
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->lastPos);
    VU0_SET_DEFAULT(&self->vel);
    VU0_SET_DEFAULT(&self->hairAnchor);
    VU0_SET_DEFAULT(&self->hairPlaneA);
    VU0_SET_DEFAULT(&self->hairNormalA);
    VU0_SET_DEFAULT(&self->hairPlaneB);
    VU0_SET_DEFAULT(&self->hairNormalB);
    self->quad = NULL;
    self->terrain = NULL;
    self->wrecker = NULL;
    self->water = NULL;
    self->steerAxis = NULL;
    self->leanAxis = NULL;
    strcpy(self->name, "Default Rider");
    self->male = 0;
    self->local = 0;
    self->seatOffset = s_origin;
    self->pos = s_origin;
    self->vel = s_origin;
    self->lastPos = s_origin;
    for (i = 0; i < QRM_STUNT; i++)
        ((CharacterMotion **)self->motions)[i] = NULL;
    for (i = 0; i < RIDER_POSE_WEIGHTS; i++) {
        ((CharacterMotion **)self->motions)[QRM_STUNT + i] = NULL;
        ((CharacterMotion **)self->motions)[QRM_HOLD + i] = NULL;
        ((float *)self->trickWeights)[i] = 1.0f;
        ((float *)self->trickWeightsB)[i] = 1.0f;
    }
    for (i = 0; i < 2; i++)
        ((CharacterMotion **)self->motions)[QRM_LAND_HARD_F + i] = NULL;
    self->lookGoal = 0.5f;
    self->look = 0.5f;
    self->lookAccel = 0.0f;
    self->lookVel = 0.0f;
    self->steerPose = 0.0f;
    self->leanPose = 0.0f;
    self->crouch = 0.5f;
    self->standUpSpeed = 10.0f;
    self->trick = QRS_NONE;
    self->armed = 1;
    self->ikLeft = NULL;
    self->ikRight = NULL;
    self->reach = 0;
    self->blend = 0.0f;
    self->phase = 0.0f;
    self->leanMix = 0.0f;
    self->crouchMix = 0.0f;
    self->trickTime = 0.0f;
    self->holdTime = 0.0f;
    self->newTrick = 0;
    self->letGo = 0;
    self->lastState = QRP_AIR;
    self->state = QRP_AIR;
    self->holding = 0;
    self->combo = QRS_NONE;
    self->landing = QRS_NONE;
    self->voice = NULL;
    self->impacts = NULL;
    self->hairAnchor = s_origin;
    self->hairPlaneA = s_origin;
    self->hairNormalA = s_origin;
    self->hairPlaneB = s_origin;
    self->hairNormalB = s_origin;
    self->hair = NULL;
    self->canLook = 0;
    /* nine of each: the links and the two planes after them, the nodes and the
       head and flag after them */
    for (i = 0; i < RIDER_HAIR + 2; i++) {
        ((void **)self->hairLinks)[i] = NULL;
        ((SoultreeNode **)self->hairNodes)[i] = NULL;
    }
    self->hairParent = NULL;
    self->hairCollision = NULL;
    self->armRight = NULL;
    self->armLeft = NULL;
    self->firstPerson = 0;
    self->field_4d4 = 0;
    self->field_4d8 = 0;
    self->remoteTrickPoints = 0.0f;
    self->remoteCombo = 0;
    self->lookTimer = 4.0f;
    self->lookHold = 0.0f;
    self->headMask = NULL;
    self->lookTarget = NULL;
    self->lookDistance = FLT_MAX_;
    return self;
}
#undef self

/* 0x002d6210 (368 B) vtable slot 0 (GameObject slot 0: a thunk): the IK
   chains, the hair's constraints, the head mask; flag non-zero: the
   GameObject too (above 0: deleted) */
QuadzillaRider *QuadzillaRider_dtor(QuadzillaRider *self, short flag)
{
    s32 i;

    if (self != NULL) {
        QuadzillaRider_SetBase(self);
        if (self->ikLeft != NULL)
            Mem_Delete(self->ikLeft);
        if (self->ikRight != NULL)
            Mem_Delete(self->ikRight);
        for (i = 0; i < RIDER_HAIR; i++) {
            if (self->hairLinks[i] != NULL)
                if (self->hairLinks[i] != NULL)                 /* delete: its own test */
                    CONSTRAINT_DELETE(self->hairLinks[i]);
        }
        if (self->hairPlanes[0] != NULL)
            if (self->hairPlanes[0] != NULL)                 /* delete: its own test */
                CONSTRAINT_DELETE(self->hairPlanes[0]);
        if (self->hairPlanes[1] != NULL)
            if (self->hairPlanes[1] != NULL)                 /* delete: its own test */
                CONSTRAINT_DELETE(self->hairPlanes[1]);
        if (self->headMask != NULL)
            Mem_Free(self->headMask, kFile, 300);
        Character_dtor(CHAR(self), 0);
        if (flag)
            GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a - b (x, y, z), w 1, as a temporary */
struct RiderVec4Diff : Vec4 {
    RiderVec4Diff(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x - b.x, a.y - b.y, a.z - b.z, 1.0f); }
};

/* the distance from a's place to b's, through the caller's pa and pb (inlined) */
static inline float Rider_Dist(const Vec4 *pa, const Vec4 *pb)
{
    RiderVec4Diff d(*pa, *pb);

    return SQRTF(d.x * d.x + d.y * d.y + d.z * d.z);
}

#define NodeDistance(a, b, pa, pb)                                                (SoultreeObject_GetPositionIn((a), NULL, (pa)),                                SoultreeObject_GetPositionIn((b), NULL, (pb)), Rider_Dist((pa), (pb)))

/* the woman's hair: seven particles at the "Hair01" .. nodes, the first
   held at hairAnchor's distance from "HairParent", each next at its
   node's distance from the one before, all kept on the two planes'
   sides; a child of the rider (inlined in Init) */
static inline void QuadzillaRider_CreateHair(QuadzillaRider *self)
{
    PhysicsParticle *particles[RIDER_HAIR + 1];
    ParticleConstraint *post[RIDER_HAIR + 2];
    Vec4 pb, pa;
    char name[0x10];
    void *p;
    s32 i;

    VU0_SET_DEFAULT(&pa);
    VU0_SET_DEFAULT(&pb);
    for (i = 0; i < RIDER_HAIR; i++) {
        p = Mem_New(0x18, kFile, 0x18b);
        if (p != NULL)
            p = (__typeof__(p))ParticleDistanceConstraint_ctor((ParticleDistanceConstraint *)p);
        self->hairLinks[i] = (__typeof__(self->hairLinks[i]))p;
        post[i] = (ParticleConstraint *)self->hairLinks[i];
        snprintf(name, 0x10, "Hair%02d", i + 1);
        self->hairNodes[i] = SoultreeObject_FindByName(self->model, name);
    }
    self->hairCollision = SoultreeObject_FindByName(self->model, "HairCollision");
    p = Mem_New(0x14, kFile, 0x197);
    if (p != NULL)
        p = (__typeof__(p))ParticlePlaneConstraint_ctor((ParticlePlaneConstraint *)p);
    self->hairPlanes[0] = (__typeof__(self->hairPlanes[0]))p;
    post[RIDER_HAIR] = (ParticleConstraint *)self->hairPlanes[0];
    p = Mem_New(0x14, kFile, 0x19a);
    if (p != NULL)
        p = (__typeof__(p))ParticlePlaneConstraint_ctor((ParticlePlaneConstraint *)p);
    self->hairPlanes[1] = (__typeof__(self->hairPlanes[1]))p;
    post[RIDER_HAIR + 1] = (ParticleConstraint *)self->hairPlanes[1];
    p = Mem_New(0x58, kFile, 0x19f);
    if (p != NULL)
        p = (__typeof__(p))ParticleSystem_ctor((ParticleSystem *)p, 1);
    self->hair = (__typeof__(self->hair))p;
    ParticleSystem_Init(self->hair, RIDER_HAIR, 0, NULL, RIDER_HAIR + 2, post, self);
    self->hair->forces = QuadzillaRider_HairForce;
    GameObject_AddChild(self->vbase, &self->hair->base, 2);
    for (i = 0; i < RIDER_HAIR; i++) {
        SoultreeObject_GetPositionIn(self->hairNodes[i], NULL, &self->hair->particles[i].pos);
        particles[i] = &self->hair->particles[i];
    }
    ParticleDistanceConstraint_Set(self->hairLinks[0],
                                   NodeDistance(self->hairParent, self->hairNodes[0], &pa, &pb), NULL,
                                   self->hair->particles, &self->hairAnchor, 1);
    for (i = 0; i < RIDER_HAIR - 1; i++)
        ParticleDistanceConstraint_Set(self->hairLinks[i + 1],
                                       NodeDistance(self->hairNodes[i], self->hairNodes[i + 1], &pa, &pb),
                                       &self->hair->particles[i], &self->hair->particles[i + 1], NULL, 1);
    ParticlePlaneConstraint_Set(self->hairPlanes[0], &self->hairPlaneA, &self->hairNormalA,
                                RIDER_HAIR, particles);
    ParticlePlaneConstraint_Set(self->hairPlanes[1], &self->hairPlaneB, &self->hairNormalB,
                                RIDER_HAIR, particles);
}

/* several local players outside hockey: the models' near distance off
   (inlined, three times) */
static inline void QuadzillaRider_NearOff(void)
{
    if (SETTINGS()->players > 1 && SETTINGS()->eventType != EVENT_HOCKEY)
        ((void (*)(float))PSXRenderableObject_SetNearDistance)(0.0f);
}

/* the rider's parameter file: a ParameterBlock with its constructor and
   destructor (the original's automatic object) */
struct RiderParams : ParameterBlock {
    RiderParams() { ParameterBlock_ctor(this); }
    ~RiderParams() { ParameterBlock_dtor(this, -1); }
};

/* 0x002d6380 (2368 B) the rider of the quad a1 (index: its racer; male:
   the man) in the event's scene: "<rider\>{m|f}rider.phy" read, its
   "MotionControlFile" loaded (from "anim\Rider\"), its wrecker made in
   the first zone's collision space, its model put in the first zone's
   space, the motions found, the head left out of the looks' mask, the
   arms' IK made, the woman's hair, the voice and the impacts in the sound
   world, a local player's first-person arms. Its GameObject (the virtual
   base); 0 when a file does not load */
int QuadzillaRider_Init(QuadzillaRider *riderp, s32 a1, QuadzillaEvent *event, QuadzillaScene *scene,
                        InputAxisBinding *steer, InputAxisBinding *lean, s32 index, s32 male)
{
    QuadzillaSettings *settings;
    char phy[0x110];
    char mcf[0x110];
    char path[0x110];
    void *p;

    riderp->quad = (QuadzillaVehicle *)a1;
    riderp->terrain = scene->base.terrain;
    riderp->water = scene->base.water;
    riderp->steerAxis = steer;
    riderp->leanAxis = lean;
    riderp->male = male;
    settings = SETTINGS();
    if (settings->network != 0)
        riderp->local = (index == settings->local.id) ? 1 : 0;
    else
        riderp->local = index < event->players;
    RiderParams pb;

    snprintf(phy, 0x104, "%s%srider.phy", g_riderDir, (riderp->male != 0) ? "m" : "f");
    if (ParameterBlock_Open(&pb, phy, 0) == 0) {
        return 0;
    }
    QuadzillaRider_ReadProperties(riderp, &pb);
    ParameterBlock_SelectSection(&pb, "Rider Properties");
    ParameterBlock_GetText(&pb, "MotionControlFile", mcf, 0x104);
    snprintf(path, 0x104, "%sRider\\%s", g_animPath, mcf);
    if (Character_Load(CHAR(riderp), path, NULL, 1, 1, 1) == NULL) {
        return 0;
    }
    QuadzillaRider_CreateWrecker(riderp, scene->base.collSpaces[0]);
    BIT_OF(riderp->model->flags150, 0, 3) = 1;
    SoultreeObject_InsertInSpace(riderp->model, scene->base.visSpaces[0], 2);
    QuadzillaRider_LoadMotions(riderp);
    Character_MakeMask(CHAR(riderp), &riderp->headMask, 1);
    Character_SetMaskBone(CHAR(riderp), riderp->headMask, "Head", 0);
    QuadzillaRider_SetupIK(riderp);
    riderp->head = SoultreeObject_FindByName(riderp->model, "Head");
    riderp->hairParent = SoultreeObject_FindByName(riderp->model, "HairParent");
    if (riderp->male == 0 && riderp->hairParent != NULL)
        QuadzillaRider_CreateHair(riderp);

    p = Mem_New(0x270, kFile, 0x1d8);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaRiderSoundEmitter_ctor((QuadzillaRiderSoundEmitter *)p, GAME()->base.base.sound, GAME()->sfxGroup, 10, 0);
    riderp->voice = (__typeof__(riderp->voice))p;
    if (riderp->voice != NULL) {
        if (QuadzillaRiderSoundEmitter_Init(100.0f, riderp->voice, riderp, event->riderSounds) != NULL)
            AuralScape_AddEmitter(GAME()->base.base.sound, (SoundEmitter *)riderp->voice, 1);
        else if (riderp->voice != NULL && GO_RELEASE(riderp->voice) == 0)
            riderp->voice = NULL;
    }
    p = Mem_New(0x210, kFile, 0x1e2);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaRiderImpactSoundEmitter_ctor((QuadzillaRiderImpactSoundEmitter *)p, GAME()->base.base.sound, GAME()->sfxGroup, 10, 0);
    riderp->impacts = (__typeof__(riderp->impacts))p;
    if (riderp->impacts != NULL) {
        if (QuadzillaRiderImpactSoundEmitter_Init(100.0f, riderp->impacts, riderp,
                                                  event->riderSounds) != NULL)
            AuralScape_AddEmitter(GAME()->base.base.sound, (SoundEmitter *)riderp->impacts, 1);
        else if (riderp->impacts != NULL && GO_RELEASE(riderp->impacts) == 0)
            riderp->impacts = NULL;
    }

    if (riderp->local != 0) {
        snprintf(path, 0x104, "%sRider\\riderarmleft.mcf", g_animPath);
        p = Mem_New(0x2f0, kFile, 0x1f2);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaFirstPersonLeftArm_ctor((QuadzillaFirstPersonLeftArm *)p, 1, 1);
        riderp->armLeft = (__typeof__(riderp->armLeft))p;
        if (QuadzillaFirstPersonLeftArm_Init(riderp->armLeft, path, riderp, scene, NULL) != NULL) {
            GameObject_AddChild(riderp->vbase,
                                (riderp->armLeft != NULL) ? riderp->armLeft->vbase : (GameObject *)riderp->armLeft,
                                GOEVENT_ALL);
            QuadzillaRider_NearOff();
        }
        snprintf(path, 0x104, "%sRider\\riderarmright.mcf", g_animPath);
        p = Mem_New(0x300, kFile, 0x205);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaFirstPersonRightArm_ctor((QuadzillaFirstPersonRightArm *)p, 1, 1);
        riderp->armRight = (__typeof__(riderp->armRight))p;
        if (QuadzillaFirstPersonRightArm_Init(riderp->armRight, path, riderp, scene, NULL) != NULL) {
            GameObject_AddChild(riderp->vbase,
                                (riderp->armRight != NULL) ? riderp->armRight->vbase : (GameObject *)riderp->armRight,
                                GOEVENT_ALL);
            QuadzillaRider_NearOff();
        }
    }
    QuadzillaRider_NearOff();
    riderp->wrecker->body->maxSpeed2 = 18225.0f;          /* 135 ft/s */
    return (int)((riderp != NULL) ? riderp->vbase : (GameObject *)riderp);
}

/* one motion: its name with the rider's prefix, found in the library and added */
#define RIDER_LOAD_MOTION(i, n) \
    QuadzillaRider_MotionName(self, name, n); \
    self->motions[i] = Character_AddMotion(CHAR(self), MotionLibrary_Find(g_motionLibrary, name, 1))

/* 0x002d6cc0 (3612 B) the 64 motions (QRM_*) from the motion library,
   added to the character */
void QuadzillaRider_LoadMotions(QuadzillaRider *self)
{
    char name[0x110];

    RIDER_LOAD_MOTION(0, "TurnFwd");
    RIDER_LOAD_MOTION(1, "TurnMid");
    RIDER_LOAD_MOTION(2, "TurnBck");
    RIDER_LOAD_MOTION(3, "LeanFwd");
    RIDER_LOAD_MOTION(4, "LeanMid");
    RIDER_LOAD_MOTION(5, "LeanBck");
    RIDER_LOAD_MOTION(6, "LeanFwdD");
    RIDER_LOAD_MOTION(7, "LeanMidD");
    RIDER_LOAD_MOTION(8, "LeanBckD");
    RIDER_LOAD_MOTION(9, "CrosFwd");
    RIDER_LOAD_MOTION(10, "CrosMid");
    RIDER_LOAD_MOTION(11, "CrosBck");
    RIDER_LOAD_MOTION(12, "Reverse");
    RIDER_LOAD_MOTION(13, "Look_LR");
    RIDER_LOAD_MOTION(14, "StuntCirUp");
    RIDER_LOAD_MOTION(15, "StuntCirDown");
    RIDER_LOAD_MOTION(16, "StuntCirLeft");
    RIDER_LOAD_MOTION(17, "StuntCirRight");
    RIDER_LOAD_MOTION(18, "StuntTriUp");
    RIDER_LOAD_MOTION(19, "StuntTriDown");
    RIDER_LOAD_MOTION(20, "StuntTriLeft");
    RIDER_LOAD_MOTION(21, "StuntTriRight");
    RIDER_LOAD_MOTION(22, "StuntCirTriUp");
    RIDER_LOAD_MOTION(23, "StuntCirTriDown");
    RIDER_LOAD_MOTION(24, "StuntCirTriLeft");
    RIDER_LOAD_MOTION(25, "StuntCirTriRight");
    RIDER_LOAD_MOTION(26, "StuntCirL1Up");
    RIDER_LOAD_MOTION(27, "StuntCirL1Down");
    RIDER_LOAD_MOTION(28, "StuntCirL1Left");
    RIDER_LOAD_MOTION(29, "StuntCirL1Right");
    RIDER_LOAD_MOTION(30, "StuntTriL1Up");
    RIDER_LOAD_MOTION(31, "StuntTriL1Down");
    RIDER_LOAD_MOTION(32, "StuntTriL1Left");
    RIDER_LOAD_MOTION(33, "StuntTriL1Right");
    RIDER_LOAD_MOTION(34, "StuntCirTriL1Up");
    RIDER_LOAD_MOTION(35, "StuntCirTriL1Down");
    RIDER_LOAD_MOTION(36, "StuntCirTriL1Left");
    RIDER_LOAD_MOTION(37, "StuntCirTriL1Right");
    RIDER_LOAD_MOTION(38, "HoldCirUp");
    RIDER_LOAD_MOTION(39, "HoldCirDown");
    RIDER_LOAD_MOTION(40, "HoldCirLeft");
    RIDER_LOAD_MOTION(41, "HoldCirRight");
    RIDER_LOAD_MOTION(42, "HoldTriUp");
    RIDER_LOAD_MOTION(43, "HoldTriDown");
    RIDER_LOAD_MOTION(44, "HoldTriLeft");
    RIDER_LOAD_MOTION(45, "HoldTriRight");
    RIDER_LOAD_MOTION(46, "HoldCirTriUp");
    RIDER_LOAD_MOTION(47, "HoldCirTriDown");
    RIDER_LOAD_MOTION(48, "HoldCirTriLeft");
    RIDER_LOAD_MOTION(49, "HoldCirTriRight");
    RIDER_LOAD_MOTION(50, "HoldCirL1Up");
    RIDER_LOAD_MOTION(51, "HoldCirL1Down");
    RIDER_LOAD_MOTION(52, "HoldCirL1Left");
    RIDER_LOAD_MOTION(53, "HoldCirL1Right");
    RIDER_LOAD_MOTION(54, "HoldTriL1Up");
    RIDER_LOAD_MOTION(55, "HoldTriL1Down");
    RIDER_LOAD_MOTION(56, "HoldTriL1Left");
    RIDER_LOAD_MOTION(57, "HoldTriL1Right");
    RIDER_LOAD_MOTION(58, "HoldCirTriL1Up");
    RIDER_LOAD_MOTION(59, "HoldCirTriL1Down");
    RIDER_LOAD_MOTION(60, "HoldCirTriL1Left");
    RIDER_LOAD_MOTION(61, "HoldCirTriL1Right");
    RIDER_LOAD_MOTION(62, "LandHardF");
    RIDER_LOAD_MOTION(63, "LandHard");
}

/* 0x002d7ae0 (728 B) the model's materials animated with the quad's dirt
   (the arms' too); a player's (or a remote player's) name and racer
   number painted on the jersey's texture, in the suit's colors */
void QuadzillaRider_EnableColor(void *rider)
{
    QuadzillaRider *self = (QuadzillaRider *)rider;
    s32 player;
    QuadzillaSettings *settings;
    PSXSurfaceMaterial *mat;
    ScreenTextFont *nameFont;
    ScreenTextFont *numberFont;
    FontNode *node;
    PSXTexMap *tex;
    u64 flags;
    u64 *driver;
    char number[0x10];
    char name[0x10];
    char *c;
    s32 x;
    s32 x2;

    RenderableObject_RegisterAnimVariants(((RenderableObject *)self->model), -1);
    RenderableObject_SetAnimCallback(((RenderableObject *)self->model), QuadzillaRider_MaterialCallback, self->quad, -1);
    if (self->armLeft != NULL)
        QuadzillaFirstPersonArm_HookMaterials((QuadzillaFirstPersonArm *)self->armLeft);
    if (self->armRight != NULL)
        QuadzillaFirstPersonArm_HookMaterials((QuadzillaFirstPersonArm *)self->armRight);
    driver = QUAD_DRIVER(self->quad);
    flags = driver[1];
    if ((flags & DRIVERF_HUMAN) == 0 && (flags & DRIVERF_REMOTE) == 0)
        return;
    player = *(s32 *)driver;
    settings = SETTINGS();
    if (settings->field_6bc[player] == 0) {
        node = ScreenTextFontManager_Find(GAME()->fonts, "wname");
        nameFont = (node != NULL) ? node->font : NULL;
        node = ScreenTextFontManager_Find(GAME()->fonts, "wnumber");
        numberFont = (node != NULL) ? node->font : NULL;
    } else {
        node = ScreenTextFontManager_Find(GAME()->fonts, "bname");
        nameFont = (node != NULL) ? node->font : NULL;
        node = ScreenTextFontManager_Find(GAME()->fonts, "bnumber");
        numberFont = (node != NULL) ? node->font : NULL;
    }
    mat = (PSXSurfaceMaterial *)
        g_materialTable->entries[((RenderableObject *)self->model)->materialIds[((RenderableObject *)self->model)->data->levels->parts[1].materialId]].object;
    tex = (PSXTexMap *)g_textureTable->entries[mat->passes[0]->texId[0]].object;
    strcpy(name, SETTINGS()->playerNames[player]);
    for (c = name; *c != '\0'; c++) {
        if ((s8)*c >= 'a' && (s8)*c <= 'z')
            *c -= 0x20;
    }
    x = 0x80 - ScreenTextFont_TextWidth(nameFont, name) / 2;
    snprintf(number, 10, "%d", SETTINGS()->racerNumbers[player]);
    x2 = 0x80 - ScreenTextFont_TextWidth(numberFont, number) / 2;
    ScreenTextFont_DrawString(nameFont, tex, name, x, 0x28);
    ScreenTextFont_DrawString(numberFont, tex, number, x2, 0x58);
    PSXTEXMAP_CALL(tex, PSXTEXMAP_SLOT_BUILD_MIPS, int (*)(PSXTexMap *, s32))(tex, 2);
}

/* a point of the body's collision at offset (x, y, z) in bone's frame;
   floats: a float point (the water's) (inlined) */
static inline void QuadzillaRider_AddPoint(QuadzillaRider *self, float x, float y, float z,
                                    const char *bone, int floats)
{
    Vec4 offset;
    SoultreeNode *node;

    offset.x = x;
    offset.y = y;
    offset.z = z;
    offset.w = 1.0f;
    node = SoultreeObject_FindByName(self->wrecker->rider->model, bone);
    if (floats)
        Wrecker_AddFloatPoint(self->wrecker, &offset, node);
    else
        Wrecker_AddPoint(self->wrecker, &offset, node);
}

/* the character's entry of name's motion ("M_"/"F_" put before)
   (inlined) */
static inline CharacterMotion *QuadzillaRider_Entry(QuadzillaRider *self, const char *name)
{
    char full[0x100];

    QuadzillaRider_MotionName(self, full, name);
    return Character_FindEntry(CHAR(self), MotionLibrary_Find(g_motionLibrary, full, 1));
}

/* QuadzillaRider_Entry into the caller's buffer (inlined) */
static inline CharacterMotion *QuadzillaRider_EntryIn(QuadzillaRider *self, char *full,
                                                      const char *name)
{
    QuadzillaRider_MotionName(self, full, name);
    return Character_FindEntry(CHAR(self), MotionLibrary_Find(g_motionLibrary, full, 1));
}

/* 0x002d7dc0 (2432 B) the wrecker (the body thrown off the quad) in
   space: its collision ("mrider.col"/"frider.col"), the body's points on
   the bones, four float points on the torso, the detection
   ("mriderF.col"/"friderF.col"), the bounce, air, separation and swim
   motions; a child of the rider */
void QuadzillaRider_CreateWrecker(QuadzillaRider *self, void *space)
{
    char col[0x40];
    char full[0x100];
    void *p;

    strcpy(col, (self->male != 0) ? "mrider.col" : "frider.col");
    p = Mem_New(0x1a0, kFile, 0x2fc);
    if (p != NULL)
        p = (__typeof__(p))Wrecker_ctor((Wrecker *)p, 1);
    self->wrecker = (__typeof__(self->wrecker))p;
    Wrecker_Init(self->wrecker, CHAR(self), self->terrain, (struct Water *)self->water, NULL, col,
                 space);
    QuadzillaRider_AddPoint(self, 0.0f, 0.0f, -0.35f, "Pelvis", 0);
    QuadzillaRider_AddPoint(self, 0.0f, 0.0f, -0.45f, "UprTorso", 0);
    QuadzillaRider_AddPoint(self, 0.0f, 0.9f, 0.0f, "Head", 0);
    QuadzillaRider_AddPoint(self, 0.0f, 0.0f, -0.2f, "LwrArmL", 0);
    QuadzillaRider_AddPoint(self, -0.3f, -0.4f, 0.0f, "HandL", 0);
    QuadzillaRider_AddPoint(self, 0.0f, 0.0f, -0.2f, "LwrArmR", 0);
    QuadzillaRider_AddPoint(self, 0.3f, -0.4f, 0.0f, "HandR", 0);
    QuadzillaRider_AddPoint(self, 0.0f, 0.0f, 0.25f, "LwrLegL", 0);
    QuadzillaRider_AddPoint(self, 0.0f, -0.3f, -0.1f, "FootL", 0);
    QuadzillaRider_AddPoint(self, 0.0f, -0.3f, 0.75f, "FootL", 0);
    QuadzillaRider_AddPoint(self, 0.0f, 0.0f, 0.25f, "LwrLegR", 0);
    QuadzillaRider_AddPoint(self, 0.0f, -0.3f, -0.1f, "FootR", 0);
    QuadzillaRider_AddPoint(self, 0.0f, -0.3f, 0.75f, "FootR", 0);
    QuadzillaRider_AddPoint(self, 0.362f, 0.5f, 0.3f, "UprTorso", 1);
    QuadzillaRider_AddPoint(self, -0.362f, 0.5f, -0.3f, "UprTorso", 1);
    QuadzillaRider_AddPoint(self, 0.362f, 0.5f, -0.3f, "UprTorso", 1);
    QuadzillaRider_AddPoint(self, -0.362f, 0.5f, 0.3f, "UprTorso", 1);
    Wrecker_CreateDetection(self->wrecker, space);
    strcpy(col, (self->male != 0) ? "mriderF.col" : "friderF.col");
    Wrecker_LoadCollision(self->wrecker, space, col, self->wrecker->rider->model);
    Wrecker_AddBounceMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "BounceLeft01"));
    Wrecker_AddBounceMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "BounceLeft02"));
    Wrecker_AddBounceMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "BounceRight01"));
    Wrecker_AddBounceMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "BounceRight02"));
    Wrecker_AddAirMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "Air01"), -1);
    Wrecker_AddAirMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "Air02"), -1);
    Wrecker_AddAirMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "Air03"), -1);
    Wrecker_AddAirMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "Air04"), -1);
    Wrecker_AddSepMotion(self->wrecker, WRECK_SEP_FRONT, QuadzillaRider_EntryIn(self, full, "SepFront"), -1);
    Wrecker_AddSepMotion(self->wrecker, WRECK_SEP_LEFT, QuadzillaRider_EntryIn(self, full, "SepLeft"), -1);
    Wrecker_AddSepMotion(self->wrecker, WRECK_SEP_REAR, QuadzillaRider_EntryIn(self, full, "SepRear"), -1);
    Wrecker_AddSepMotion(self->wrecker, WRECK_SEP_RIGHT, QuadzillaRider_EntryIn(self, full, "SepRight"), -1);
    Wrecker_AddSepMotion(self->wrecker, WRECK_SEP_UP, QuadzillaRider_EntryIn(self, full, "SepUp"), -1);
    Wrecker_AddSwimMotion(self->wrecker, QuadzillaRider_EntryIn(self, full, "Swim"), -1);
    GameObject_AddChild(self->vbase, (GameObject *)self->wrecker, 2);
}

/* 0x002d8740 (116 B) name with the rider's set's prefix ("M_" the man's,
   "F_" the woman's) into out */
void QuadzillaRider_MotionName(QuadzillaRider *self, char *out, const char *name)
{
    if (self->male != 0)
        {
        strcpy(out, "M_");
        strcat(out, name);
    }
    else
        {
        strcpy(out, "F_");
        strcat(out, name);
    }
}

/* 0x002d87c0 (80 B) "Rider Properties": "RiderStandUpSpeed" */
void QuadzillaRider_ReadProperties(QuadzillaRider *self, ParameterBlock *pb)
{
    ParameterBlock_SelectSection(pb, "Rider Properties");
    ParameterBlock_ReadFloat(pb, "RiderStandUpSpeed", &self->standUpSpeed);
}

/* 0x002d8810 (340 B) from the rest pose: the hands' IK chains (the hand,
   its forearm, its upper arm; the left bending about +y, the right about
   -y), then the centered turn's pose. 1 */
int QuadzillaRider_SetupIK(QuadzillaRider *self)
{
    SoultreeNode *hand;
    SoultreeNode *top;
    SoultreeNode *mid;
    Vec4 axis;
    void *p;

    Character_ResetPose(CHAR(self));
    hand = SoultreeObject_FindByName(self->model, "HandL");
    if (hand) {
        mid = hand->parent;
        top = mid->parent;
        p = Mem_New(0x60, kFile, 0x376);
        if (p != NULL)
            p = (__typeof__(p))IKChain_ctor((IKChain *)p, top, mid, hand, &s_axisY);
        self->ikLeft = (__typeof__(self->ikLeft))p;
    }
    hand = SoultreeObject_FindByName(self->model, "HandR");
    if (hand != NULL) {
        mid = hand->parent;
        top = mid->parent;
        p = Mem_New(0x60, kFile, 0x37f);
        if (p != NULL) {
            axis.x = -s_axisY.x;
            axis.y = -s_axisY.y;
            axis.z = -s_axisY.z;
            axis.w = 1.0f;
            p = (__typeof__(p))IKChain_ctor((IKChain *)p, top, mid, hand, &axis);
        }
        self->ikRight = (__typeof__(self->ikRight))p;
    }
    {
        float w = 1.0f;

        Character_PoseAt(CHAR(self), self->motions[QRM_TURN_FWD + 1], 0, NULL, NULL, NULL, w, 0.0f);
    }
    return 1;
}

/* 0x002d8970 (164 B) the first-person arms shown (on) or hidden; hidden
   while racing: the head turns (it stays ahead while they show) */
void QuadzillaRider_ShowArms(void *rider, s32 on)
{
    QuadzillaRider *self = (QuadzillaRider *)rider;

    if (on != 0)
        {
        BIT_OF(self->armLeft->model->flags151, 0, 0) = 1;
        BIT_OF(self->armRight->model->flags151, 0, 0) = 1;
        self->canLook = 0;
    }
    else
        {
        BIT_OF(self->armLeft->model->flags151, 0, 0) = 0;
        BIT_OF(self->armRight->model->flags151, 0, 0) = 0;
        if (QUAD_DRIVER(self->quad)[1] & RECF_RACING)
            self->canLook = 1;
    }
}

/* 0x002d8a20 (96 B) back in the seat: no trick, or less than its seat
   time of the trick's motion left */
int QuadzillaRider_Seated(void *rider)
{
    QuadzillaRider *self = (QuadzillaRider *)rider;
    s32 trick = self->trick;

    if (!(trick != QRS_NONE))
        return 1;
    return self->motions[QRM_STUNT + trick]->motion->duration - self->trickTime
           < s_tricks[trick].seatTime;
}

/* 0x002d8a80 (288 B) the first-person arms posed from the quad's
   controls: the clutch held in (field_4d8, or field_4d4 until the lever is
   all the way in) or let out with the gas; the gas and the brake both
   down: the brake hand let go, the clutch held in while still rolling
   forward */
void QuadzillaRider_UpdateArms(QuadzillaRider *self, float dt)
{
    QuadzillaVehicle *quad;
    float clutch;
    float brake;

    if (self->armLeft != NULL) {
        if (self->field_4d8 != 0 || (self->field_4d4 != 0 && self->armLeft->clutchPos < 1.0f)) {
            clutch = 1.0f;
        } else {
            self->field_4d4 = 0;
            clutch = 1.0f - self->quad->gas;
        }
        quad = self->quad;
        brake = quad->brake;
        if (brake > 0.0f && quad->gas > 0.0f) {
            if (quad->groundSpeed <= 0.0f) {
                brake = 0.0f;
            } else {
                clutch = 1.0f;
                brake = 1.0f;
            }
        }
        self->field_4d8 = 0;
        QuadzillaFirstPersonLeftArm_Update(self->armLeft, dt, clutch);
        QuadzillaFirstPersonRightArm_Update(self->armRight, dt, self->quad->gas, brake);
    }
}

/* the jump's tricks scored: the trick on ended, the combo's points
   given, the event told (inlined, twice) */
static inline void QuadzillaRider_ScoreTricks(QuadzillaRider *self)
{
    RaceRecord *rec = RECORD(self->quad);

    if (rec->flags & RECF_TRICK)
        RaceStatus_EndTrick(RACERS(self->quad), 1.0f, rec, 1);
    rec = RECORD(self->quad);
    RaceStatus_EndTricks(RACERS(self->quad), (float)rec->combo, rec, 1);
    EVENT_CALL(EVENT_SLOT_SCORED)(EVENT(), RECORD(self->quad));
}

/* 0x002d8ba0 (688 B) on the quad (the wrecker off): the steering's and
   the lean's poses from the stick; a trick over when its motion is, a
   hard landing when its pose is; the state picked (a landing, a held
   trick, a trick, else reverse, the air, seated below the stand-up speed
   or standing) and posed; back on the ground with tricks counted, the
   jump's tricks scored half a second on */
void QuadzillaRider_Tick(QuadzillaRider *rider, float dt)
{
    static s32 s_unused = -1;           /* 0x004a9478, guarded */
    QuadzillaRider *self = rider;
    QuadzillaVehicle *quad;

    (void)s_unused;
    if (self->wrecker->state != WRECKER_OFF)
        return;
    self->steerPose = self->quad->stickX * -0.5f + 0.5f;
    self->leanPose = (self->quad->stickY + 1.0f) * 0.5f;
    if (self->trick != QRS_NONE &&
        self->trickTime >= self->motions[QRM_STUNT + self->trick]->motion->duration) {
        RaceStatus_EndTrick(RACERS(self->quad), 1.0f, RECORD(self->quad), 1);
        self->trick = QRS_NONE;
    }
    if (self->landing != QRS_NONE && self->phase >= 1.0f)
        self->landing = QRS_NONE;
    if (self->landing != QRS_NONE) {
        self->state = QRP_LAND;
    } else if (self->holding != 0) {
        self->state = QRP_HOLD;
        self->holdTime += dt;
    } else if (self->trick != QRS_NONE) {
        self->state = QRP_TRICK;
        self->trickTime += dt;
    } else {
        quad = self->quad;
        if (quad->base.base.engine->field_4c == -1.0f || quad->field_860 != 0)
            self->state = QRP_REVERSE;
        else if (quad->onGround == 0)
            self->state = QRP_AIR;
        else if (quad->base.base.body->localVelocity.z < self->standUpSpeed)
            self->state = QRP_SIT;
        else
            self->state = QRP_STAND;
    }
    QuadzillaRider_UpdatePose(self, dt);
    if ((RECORD(self->quad)->flags & RECF_TRICKS) && self->quad->onGround != 0) {
        if (self->comboTimer > 0.0f) {
            self->comboTimer -= dt;
        } else {
            self->comboTimer = 0.5f;
            QuadzillaRider_ScoreTricks(self);
        }
    }
}

/* the pair of a lean set (first: its "Fwd") the lean falls between, and
   its mix (1: a) (inlined) */
static inline void QuadzillaRider_LeanPair(QuadzillaRider *self, s32 first, CharacterMotion **a,
                                    CharacterMotion **b)
{
    if (self->leanPose >= 0.5f) {
        *a = self->motions[first + 2];
        *b = self->motions[first + 1];
        self->leanMix = (self->leanPose - 0.5f) * 2.0f;
    } else {
        *a = self->motions[first + 1];
        *b = self->motions[first];
        self->leanMix = self->leanPose * 2.0f;
    }
}

/* v clamped to [0, 1] (min.s, max.s; inlined) */
static inline float Clamp01(float v)
{
    return FMAX(FMIN(v, 1.0f), 0.0f);
}

#define POSE_ONE                0       /* one motion */
#define POSE_MIX                1       /* two mixed by the lean */
#define POSE_MIX4               2       /* four: the lean's and the crouch's */
#define POSE_MIX_LOOK           3       /* two, the head turned after */

/* the two lean pairs at once (standing: upright and crouched; inlined) */
static inline void QuadzillaRider_LeanQuad(QuadzillaRider *self, s32 first, s32 second,
                                           CharacterMotion **a, CharacterMotion **b,
                                           CharacterMotion **c, CharacterMotion **d)
{
    if (self->leanPose >= 0.5f) {
        *a = self->motions[first + 2];
        *b = self->motions[first + 1];
        *c = self->motions[second + 2];
        *d = self->motions[second + 1];
        self->leanMix = (self->leanPose - 0.5f) * 2.0f;
    } else {
        *a = self->motions[first + 1];
        *b = self->motions[first];
        *c = self->motions[second + 1];
        *d = self->motions[second];
        self->leanMix = self->leanPose * 2.0f;
    }
}

/* 0x002d8e50 (1572 B) the pose of the state: a change blended from the
   pose before over a quarter second (not after LetGo); the seated and
   standing poses' phase the steering, mixed by the lean (standing: and
   the crouch), the head turned by the look while seated; a trick's, a
   held trick's (a looping one swayed by noise) and a landing's played
   through. The hands reach for the quad's grips while reach is set */
void QuadzillaRider_UpdatePose(void *rider, float dt)
{
    CharacterMotion *a = NULL;
    CharacterMotion *b = NULL;
    CharacterMotion *c = NULL;
    CharacterMotion *d = NULL;
    s32 mirrored = 0;
    SoultreeNode *grip;
    Vec4 target;
    s32 changed;
    s32 kind;
    QuadzillaRider *riderp;

    riderp = (QuadzillaRider *)rider;
    changed = 0;
    riderp->blend -= dt * 4.0f;
    if (riderp->blend < 0.0f)
        riderp->blend = 0.0f;
    else if (riderp->blend > 1.0f)
        riderp->blend = 1.0f;
    if (riderp->letGo == 0 && (riderp->state != riderp->lastState || riderp->newTrick != 0)) {
        Character_SaveBlendSource(CHAR(riderp));
        changed = 1;
        riderp->blend = 1.0f;
        riderp->phase = 0.0f;
        riderp->crouchMix = 0.0f;
        riderp->leanMix = 0.0f;
        riderp->lastState = riderp->state;
    }
    riderp->letGo = 0;
    switch (riderp->state) {
    case QRP_REVERSE:
        a = riderp->motions[QRM_REVERSE];
        kind = POSE_ONE;
        riderp->phase = riderp->steerPose;
        riderp->reach = 0;
        break;
    case QRP_SIT:
        riderp->phase = riderp->steerPose;
        QuadzillaRider_LeanPair(riderp, QRM_TURN_FWD, &a, &b);
        riderp->reach = 0;
        kind = POSE_MIX_LOOK;
        break;
    case QRP_STAND:
        riderp->phase = riderp->steerPose;
        riderp->crouchMix = riderp->crouch;
        QuadzillaRider_LeanQuad(riderp, QRM_LEAN_FWD, QRM_LEAN_DOWN_FWD, &a, &b, &c, &d);
        riderp->reach = 0;
        kind = POSE_MIX4;
        break;
    case QRP_AIR:
        riderp->phase = riderp->steerPose;
        QuadzillaRider_LeanPair(riderp, QRM_CROSS_FWD, &a, &b);
        riderp->reach = 0;
        kind = POSE_MIX;
        break;
    case QRP_TRICK:
        a = riderp->motions[QRM_STUNT + riderp->trick];
        if (!changed)
            riderp->phase = riderp->trickTime / a->motion->duration;
        riderp->reach = 0;
        kind = POSE_ONE;
        break;
    case QRP_HOLD:
        a = riderp->motions[QRM_HOLD + riderp->trick];
        if (!changed) {
            if (a->motion->looping) {
                static float s_swayRate = 1.25f;    /* 0x004a9480, guarded */
                static float s_swayScale = 3.0f;    /* 0x004a9488, guarded */
                static float s_swayBase = 0.4f;     /* 0x004a9490, guarded */

                riderp->phase = s_swayBase + s_swayScale * Noise1(s_swayRate * riderp->holdTime);
            } else {
                riderp->phase = riderp->holdTime / a->motion->duration;
            }
        }
        riderp->reach = 0;
        kind = POSE_ONE;
        break;
    case QRP_LAND:
        kind = POSE_ONE;
        a = riderp->motions[QRM_LAND_HARD_F + riderp->landing];
        riderp->phase += dt * (1.0f / a->motion->duration);
        riderp->reach = 0;
        break;
    default:
        kind = -1;
        break;
    }
    riderp->phase = Clamp01(riderp->phase);
    riderp->leanMix = Clamp01(riderp->leanMix);
    riderp->crouchMix = Clamp01(riderp->crouchMix);
    switch (kind) {
    case POSE_ONE:
        Character_PoseAt(CHAR(riderp), a, mirrored, NULL, NULL, NULL, riderp->phase, riderp->blend);
        break;
    case POSE_MIX:
        Character_PoseMixAt(CHAR(riderp), a, b, mirrored, NULL, NULL, riderp->phase, riderp->leanMix,
                            riderp->blend);
        break;
    case POSE_MIX4:
        Character_PoseMix4At(CHAR(riderp), a, b, c, d, mirrored, NULL, NULL, riderp->phase, riderp->leanMix,
                             riderp->crouchMix, riderp->blend);
        break;
    case POSE_MIX_LOOK:
        Character_PoseMixAt(CHAR(riderp), a, b, mirrored, NULL, NULL, riderp->phase, riderp->leanMix,
                            riderp->blend);
        Character_PoseAt(CHAR(riderp), riderp->motions[QRM_LOOK_LR], mirrored, riderp->headMask, NULL, NULL,
                         riderp->look, riderp->blend);
        break;
    }
    VU0_SET_DEFAULT(&target);   /* (VU0) */
    if (riderp->reach != 0) {
        grip = SoultreeObject_FindByName(riderp->quad->character->model, "IKNullHandL");
        SoultreeObject_GetPositionIn(grip, NULL, &target);
        IKChain_Solve(riderp->ikLeft, &target);
        grip = SoultreeObject_FindByName(riderp->quad->character->model, "IKNullHandR");
        SoultreeObject_GetPositionIn(grip, NULL, &target);
        IKChain_Solve(riderp->ikRight, &target);
    }
}

/* 0x002d9480 (16 B) vtable slot 2: the GameObject's */
int QuadzillaRider_Render3D(QuadzillaRider *self)
{
    return GameObject_Render3D(self->vbase);
}

/* the tricks' names (the stunts' order; 0x004088f0) */
static const char *const s_trickNames[24] = {
    "Nac Nac", "No Footed Can Can", "Suicide No Hander", "Bar Hop",
    "Heel Clicker", "CliffHanger", "Nothing", "Point Back",
    "Cat Nac", "Cordova", "Scorpion", "Double Heart Attack",
    "Indian Air", "Disco Can", "Tsunami", "Shaolin",
    "One Hand Indian Air", "Tweak Air", "Lazy Boy", "Boogie Nights",
    "Heart Attack Indian Air", "One Foot Cordova", "Holyman", "Sidewinder",
};

/* 0x002d9490 (156 B) a local player's record: its last trick's name on
   the player's trick overlay (the first in a network game) */
void QuadzillaRider_ShowTrick(void *rider, u64 *driver)
{
    RaceRecord *rec = (RaceRecord *)driver;
    GameObject *overlay;
    char text[0x30];
    s32 player;

    if ((rec->flags & RECF_PLAYER) == 0)
        return;
    strcpy(text, s_trickNames[rec->tricks->id]);
    if (SETTINGS()->network != 0)
        player = 0;
    else
        player = rec->index;
    overlay = TRICK_OVERLAY(player);
    if (overlay != NULL)
        QuadzillaStuntText_ShowTrick((QuadzillaStuntText *)overlay, text);
}

/* the trick of a button group (base) in the stick's direction started, when
   the rider is armed: the combo is the group (inlined in each case) */
static inline void QuadzillaRider_TryTrick(QuadzillaRider *self, s32 dir, s32 held, s32 base)
{
    if (dir != -1 && self->armed != 0 && QuadzillaRider_StartTrick(self, dir + base) != 0) {
        self->combo = held;
        self->armed = 0;
    }
}

/* 0x002d9530 (820 B) a local player's trick buttons (circle, triangle,
   L1: the stunts' six groups of four, the stick's direction picks one):
   a new press starts the trick while moving (faster than 4 ft/s) and
   armed (the buttons let go since); the combo still held past the
   trick's hold start holds it */
void QuadzillaRider_CheckTricks(QuadzillaRider *self, float dt)
{
    u32 held;
    s32 player;
    s32 wasHolding;

    if (SETTINGS()->network != 0)
        player = 0;
    else
        player = RECORD(self->quad)->index;
    held = 0;
    if (CONTROL_HELD(0xc, player) != 0)
        held |= QRB_CIRCLE;
    if (CONTROL_HELD(0xd, player) != 0)
        held |= QRB_TRIANGLE;
    if (CONTROL_HELD(0xe, player) != 0)
        held |= QRB_L1;
    wasHolding = self->holding != 0;
    self->holding = 0;
    if ((u32)self->combo == ((u32)self->combo & held) &&
        ((float *)&self->quad->base.base.body->velocity)[0] * self->quad->base.base.body->velocity.x + self->quad->base.base.body->velocity.z * self->quad->base.base.body->velocity.z > 16.0f) {
        if (self->trickTime >= s_tricks[self->trick].holdStart) {
            self->holding = 1;
            if (wasHolding == 0)
                RaceStatus_HoldTrick(RACERS(self->quad), RECORD(self->quad), 1);
        }
    } else {
        s32 dir;

        dir = QuadzillaRider_StickDirection(self);
        if (wasHolding != 0)
            RaceStatus_HoldTrick(RACERS(self->quad), RECORD(self->quad), 0);
        self->combo = QRS_NONE;
        switch (held) {
        case 0:
            self->armed = 1;
            break;
        case QRB_CIRCLE:
            QuadzillaRider_TryTrick(self, dir, held, 0);
            break;
        case QRB_TRIANGLE:
            QuadzillaRider_TryTrick(self, dir, held, 4);
            break;
        case QRB_CIRCLE | QRB_TRIANGLE:
            QuadzillaRider_TryTrick(self, dir, held, 8);
            break;
        case QRB_L1:
            self->armed = 1;
            break;
        case QRB_CIRCLE | QRB_L1:
            QuadzillaRider_TryTrick(self, dir, held, 12);
            break;
        case QRB_TRIANGLE | QRB_L1:
            QuadzillaRider_TryTrick(self, dir, held, 16);
            break;
        case QRB_CIRCLE | QRB_TRIANGLE | QRB_L1:
            QuadzillaRider_TryTrick(self, dir, held, 20);
            break;
        }
    }
}

/* 0x002d9870 (420 B) the trick's direction: the steering stick pushed
   past a quarter (up, down past a quarter of the lean, else left or
   right), else the pad's directions (actions 2, 3, 0, 1); 0 up, 1 down,
   2 left, 3 right, -1 none */
s32 QuadzillaRider_StickDirection(QuadzillaRider *self)
{
    float x = self->steerAxis->value;
    float y = self->leanAxis->value;
    s32 player;

    if (y * y + x * x > 0.25f) {
        if (y < -0.25f)
            return 0;
        if (y > 0.25f)
            return 1;
        return (x < 0.0f) ? 2 : 3;
    }
    player = SETTINGS()->network ? 0 : RECORD(self->quad)->index;
    if (CONTROL_HELD(2, player) != 0)
        return 0;
    if (CONTROL_HELD(3, player) != 0)
        return 1;
    if (CONTROL_HELD(0, player) != 0)
        return 2;
    if (CONTROL_HELD(1, player) != 0)
        return 3;
    return -1;
}

/* v / |v| (the length of xyz; VU0 RSQRT, the w scaled too) (inlined) */
static inline void Vec4_Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float k = 1.0f / SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    v->x *= k;
    v->y *= k;
    v->z *= k;
    v->w *= k;
#endif
}

/* 0x002d9a20 (484 B) the hair's nodes on its particles: each at its
   link's end, up along the link (toward the anchor for the first), facing
   back from the rider */
void QuadzillaRider_UpdateHair(QuadzillaRider *self)
{
    static s32 s_unused = -1;           /* 0x004a9498, guarded */
    V4 fwd;
    V4 dir;
    s32 i;
    ParticleDistanceConstraint *link;

    (void)s_unused;
    for (i = 0; i < RIDER_HAIR; i++) {
        link = (ParticleDistanceConstraint *)self->hair->post[i];
        if (link->anchor != NULL)
            dir = *(V4 *)link->anchor - *(V4 *)&link->b->pos;
        else
            dir = *(V4 *)&link->a->pos - *(V4 *)&link->b->pos;
        Vec4_Normalize3(&dir);
        SoultreeObject_GetAxesIn(self->model, NULL, &fwd, NULL);
        fwd = -fwd;
        SoultreeObject_SetPositionIn(self->hairNodes[i], NULL, &link->b->pos);
        SoultreeObject_SetOrientationIn(self->hairNodes[i], NULL, &fwd, &dir, 1, 0, 0);
    }
}

/* the line through (x0, y0) and (x1, y1) at x, held between y0 and y1; 0
   when x1 is x0 (inlined) */
static inline float MapClamped(float x, float x0, float y0, float x1, float y1)
{
    float v_;

    if (!(x1 == x0)) {
        v_ = y0 + ((x - x0) * (y1 - y0)) / (x1 - x0);
        if (!(y1 <= y0)) {
            if (!(v_ <= y1))
                v_ = y1;
            else if (v_ < y0)
                v_ = y0;
        } else {
            if (v_ < y1)
                v_ = y1;
            else if (!(v_ <= y0))
                v_ = y0;
        }
        return v_;
    }
    return 0.0f;
}

/* a vector's x, y and z negated, w 1, as a temporary */
struct RiderVec4Neg : Vec4 {
    RiderVec4Neg(const Vec4 &v) { VEC4_SET(this, -v.x, -v.y, -v.z, 1.0f); }
};

/* the hair's anchor and planes from the head's nodes ("HairParent";
   "HairCollision"'s place and forward; "Hair01"'s place and the head's
   back), its drag from the quad's speed: -8 standing to -2 at 20 mph
   (inlined, twice) */
static inline void QuadzillaRider_PlaceHair(QuadzillaRider *self, const float &dragSlow,
                                            const float &fastSpeed, const float &dragFast)
{
    SoultreeObject_GetPositionIn(self->hairParent, NULL, &self->hairAnchor);
    SoultreeObject_GetPositionIn(self->hairCollision, NULL, &self->hairPlaneA);
    SoultreeObject_GetAxesIn(self->hairCollision, NULL, &self->hairNormalA, NULL);
    SoultreeObject_GetPositionIn(self->hairNodes[0], NULL, &self->hairPlaneB);
    SoultreeObject_GetAxesIn(self->head, NULL, &self->hairNormalB, NULL);
    self->hairNormalB = RiderVec4Neg(self->hairNormalB);
    self->hairDrag = MapClamped(self->quad->base.base.body->speed, 0.0f, dragSlow, fastSpeed,
                                dragFast);
}

/* out = d normalised (VU0; d a temporary) */
static inline void Rider_NormalizeTo(Vec4 *out, const Vec4 &d)
{
    VU0_NORMALIZE(out, &d);
}

/* the next glance's time: this one's hold and the wait after it (inlined;
   the hold read after the wait is made) */
static inline void Rider_SetLookTimer(QuadzillaRider *self, float wait)
{
    float hold = self->lookHold;

    self->lookTimer = hold + wait;
}

/* k times a random fraction (inlined; k made before the roll) */
static inline float Rider_Rand(float k)
{
    float n = k;

    return n * (4.656613e-10f * (float)rand());
}

/* |v| (x, y, z; inlined) */
static inline float Rider_Length(const Vec4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* the head turned toward the nearest racer ahead (within 500 ft) by the
   side it is on, else now and then glancing to a side for a moment;
   ahead while it cannot look; eased (inlined) */
static inline void QuadzillaRider_Look(QuadzillaRider *self, float dt, Vec4 &side, Vec4 &to)
{
    QuadzillaVehicle *quad = self->quad;
    QuadzillaVehicle *target;
    s32 fire;
    float stop;
    float reach;
    float stop2;
    float reach2;
    float diff;
    float t;
    float d;

    if (quad->ahead == NULL || !(quad->aheadDistance <= 500.0f)) {
        self->lookTarget = NULL;
        self->lookDistance = FLT_MAX_;
    } else {
        if (self->lookTarget == NULL || self->lookDistance > 500.0f) {
            self->lookTarget = self->quad->ahead;
            self->lookDistance = self->quad->aheadDistance;
        } else {
            target = self->lookTarget;
            self->lookDistance = Rider_Length(RiderVec4Diff(target->pos, quad->pos));
        }
    }
    if (self->lookTarget != NULL) {
        self->lookAccel = RAND01() + 0.5f;
        self->lookTimer = 4.0f;
        self->lookHold = 0.0f;
        VU0_SET_DEFAULT(&side);
        VU0_Cross(&side, &self->quad->dir, &self->quad->up);
        VU0_SET_DEFAULT(&to);
        {
            RiderVec4Diff t(self->quad->ahead->pos, self->quad->pos);

            Rider_NormalizeTo(&to, t);
        }
        d = VU0_Dot3(&side, &to);
        if (d > 0.0f) {
            t = 0.5f * d;
            t = FMIN(t, 0.5f);
            float dc = FMAX(t, 0.0f);
            self->lookGoal = 0.5f - dc;
        } else {
            t = d * -0.5f + 0.5f;
            float dc = FMIN(t, 1.0f);
            self->lookGoal = FMAX(dc, 0.5f);
        }
    } else {
        fire = 0;
        if (self->lookTimer <= 0.0f) {
            self->lookHold = Rider_Rand(0.9f) + 0.6f;
            Rider_SetLookTimer(self, 4.0f + Rider_Rand(4.0f));
            self->lookAccel = RAND01() + 0.5f;
            fire = 1;
        }
        if (self->lookHold > 0.0f) {
            self->lookHold -= dt;
            if (fire) {
                if (RAND01() < 0.5f)
                    self->lookGoal = RAND01() * 0.2f;
                else
                    self->lookGoal = 1.0f - R_Rand01() * 0.2f;
            }
        } else {
            self->lookGoal = 0.5f;
        }
        self->lookTimer -= dt;
    }
    if (self->canLook == 0)
        self->lookGoal = 0.5f;
    diff = self->lookGoal - self->look;
    stop = self->lookVel / self->lookAccel;
    stop2 = stop * stop;
    reach = diff / self->lookVel;
    reach2 = reach * reach;
    if (!(reach2 <= stop2))
        self->lookVel += self->lookAccel * dt;
    else
        self->lookVel -= self->lookAccel * dt;
    self->lookVel = FMAX(self->lookVel, 0.0f);
    t = self->lookVel * dt;
    if (diff > t)
        diff = t;
    else if (diff < -t)
        diff = -t;
    self->look += diff;
    if (self->look > 1.0f)
        self->look = 1.0f;
    else if (self->look < 0.0f)
        self->look = 0.0f;
}

/* x, y or z different (inlined) */
static inline bool Vec4_NotEqual3(const Vec4 *a, const Vec4 *b)
{
    return a->x != b->x || a->y != b->y || a->z != b->z;
}

/* a vector's x, y and z scaled by k, w 1, as a temporary */
struct RiderVec4Scaled : Vec4 {
    RiderVec4Scaled(const Vec4 &v, float k) { VEC4_SET(this, k * v.x, k * v.y, k * v.z, 1.0f); }
};

/* 0x002d9c10 (2736 B) vtable slot 1 (GameObject slot 12: a thunk): the
   velocity from the place a frame ago; racing, a local player's tricks
   and looks; the woman's hair placed, the children ticked, the hair's
   nodes put on its particles; seen from inside: the arms posed */
int QuadzillaRider_GOTick(QuadzillaRider *self, float dt)
{
    Vec4 side;
    Vec4 to;
    float rate;
    int ret;

    if (Vec4_NotEqual3(&self->lastPos, &s_origin) != false) {
        rate = GAME()->base.base.frameRate;
        self->vel = RiderVec4Scaled(RiderVec4Diff(self->pos, self->lastPos), rate);
    }
    self->lastPos = self->pos;
    if (RECORD(self->quad)->flags & RECF_OUT) {
        if (self->male == 0) {
            static float s_dragFast = -2.0f;       /* 0x004a94a0, guarded */
            static float s_dragSlow = -8.0f;       /* 0x004a94a8, guarded */
            static float s_fastSpeed = 29.3332f;    /* 0x004a94b0, guarded: 20 mph */

            QuadzillaRider_PlaceHair(self, s_dragSlow, s_fastSpeed, s_dragFast);
        }
        ret = GameObject_Tick(self->vbase, dt);
        if (self->male == 0)
            QuadzillaRider_UpdateHair(self);
        return ret;
    }
    self->newTrick = 0;
    if (self->local != 0) {
        QuadzillaRider_CheckTricks(self, dt);
        QuadzillaRider_Look(self, dt, side, to);
    }
    if (self->male == 0) {
        static float s_dragFast = -2.0f;       /* 0x004a94b8, guarded */
        static float s_dragSlow = -8.0f;       /* 0x004a94c0, guarded */
        static float s_fastSpeed = 29.3332f;    /* 0x004a94c8, guarded: 20 mph */

        QuadzillaRider_PlaceHair(self, s_dragSlow, s_fastSpeed, s_dragFast);
    }
    ret = GameObject_Tick(self->vbase, dt);
    if (self->male == 0)
        QuadzillaRider_UpdateHair(self);
    if (self->firstPerson != 0)
        QuadzillaRider_UpdateArms(self, dt);
    return ret;
}

/* 0x002da6c0 (900 B) trick (QRM_STUNT + trick's motion) started: only in
   the air, on the quad, past the launch, moving faster than 4 ft/s; a
   scored wheelie ended (its overlay cleared); the jump's tricks so far
   scored when the last combo check is near; the jump's tricks started (not
   when done or out of time), or the trick on ended once past its hold
   start (else none). Its points (at 750 a second held, its multiplier
   worn down outside king of the hill) added; the event told. 1 when
   started */
int QuadzillaRider_StartTrick(QuadzillaRider *rider, s32 trick)
{
    QuadzillaVehicle *quad = rider->quad;
    PhysicsRigidBody *body;
    RaceRecord *rec;
    GameObject *overlay;
    int ok;
    __typeof__(body->velocity.z * body->velocity.z) vz2;

    if (quad->onGround == 0 && rider->wrecker->state == WRECKER_OFF &&
        quad->field_810 <= 0.0f &&
        ((body = quad->base.base.body), (vz2 = body->velocity.z * body->velocity.z) + body->velocity.x * body->velocity.x > 16.0f)) {
        rec = RECORD(quad);
        if (quad->wheelieScored != 0) {
            QuadzillaVehicle_EndWheelie(quad);
            if ((RECORD(rider->quad)->flags & RECF_PLAYER) && TRICK_OVERLAY(rec->index) != NULL) {
                QuadzillaStuntText_ClearTrick(TRICK_OVERLAY(rec->index));
                overlay = TRICK_OVERLAY(rec->index);
                VIRTUAL_CALL(overlay, vptr, GO_SLOT_DEACTIVATE, int (*)(GameObject *))(overlay);
            }
        }
        ok = 1;
        if (rider->comboTimer < 0.43f) {
            if (rec->flags & RECF_TRICKS) {
                if (rec->flags & RECF_TRICK)
                    RaceStatus_EndTrick(RACERS(rider->quad), 1.0f, rec, 1);
                RaceStatus_EndTricks(RACERS(rider->quad), (float)rec->combo, rec, 1);
                VIRTUAL_CALL_ON1(EVENT(), __typeof__(*EVENT()), vptr, EVENT_SLOT_SCORED, void, RaceRecord *)(RECORD(rider->quad));
            }
            rider->comboTimer = 0.5f;
        }
        if ((rec->flags & RECF_TRICKS) == 0) {
            if ((rec->flags & RECF_DONE) == 0 && (rec->flags & RECF_TIME_UP) == 0)
                RaceStatus_StartTricks(RACERS(rider->quad), rec);
            else
                ok = 0;
        } else if (rec->flags & RECF_TRICK) {
            if (rider->trickTime < s_tricks[rider->trick].holdStart)
                ok = 0;
            else
                RaceStatus_EndTrick(RACERS(rider->quad), 1.0f, rec, 1);
        }
        if (ok) {
        {
            float k750 = 750.0f;
            float one = 1.0f;
            RaceStatus *racers = RACERS(rider->quad);

            RaceStatus_AddTrick(s_tricks[trick].points, rider->motions[QRM_STUNT + trick]->motion->duration,
                                k750, rider->trickWeights[trick], one, racers, rec, trick, 0xc);
        }
        rider->trick = trick;
        rider->trickTime = 0.0f;
        rider->holdTime = 0.0f;
        rider->newTrick = 1;
        if (SETTINGS()->eventType != EVENT_KING_OF_THE_HILL) {
            rider->trickWeights[trick] *= 0.85f;
            rider->trickWeights[trick] = FMAX(rider->trickWeights[trick], (1.0f / s_tricks[trick].points));
        }
        EVENT_CALL(EVENT_SLOT_ON_STUNT)(EVENT(), rec);
        QuadzillaEvent_ForceSamples((QuadzillaEvent *)EVENT());
        return 1;
        }
    }
    return 0;
}

/* 0x002daa50 (56 B) a hard landing's pose (kind 0 "LandHardF", 1
   "LandHard") and a grunt */
void QuadzillaRider_Wince(void *rider, s32 kind)
{
    QuadzillaRider *self = (QuadzillaRider *)rider;

    if (kind >= 0 && kind < 2) {
        self->landing = kind;
        QuadzillaRiderSoundEmitter_Say(self->voice, QRV_JOSTLE, 0.0f);
    }
}

/* 0x002daa90 (204 B) off the quad: the jump's tricks ended unlanded; the
   poses reset (the next one not blended), the head ahead */
void QuadzillaRider_LetGo(void *rider)
{
    QuadzillaRider *self = (QuadzillaRider *)rider;
    RaceRecord *rec = RECORD(self->quad);

    if (rec->flags & RECF_TRICKS) {
        if (rec->flags & RECF_TRICK)
            RaceStatus_EndTrick(RACERS(self->quad), 1.0f, rec, 0);
        rec = RECORD(self->quad);
        RaceStatus_EndTricks(RACERS(self->quad), (float)rec->combo, rec, 0);
    }
    self->letGo = 1;
    self->blend = 0.0f;
    self->phase = 0.0f;
    self->leanMix = 0.0f;
    self->crouchMix = 0.0f;
    self->trickTime = 0.0f;
    self->holdTime = 0.0f;
    self->comboTimer = 0.5f;
    self->lastState = QRP_AIR;
    self->state = QRP_AIR;
    self->holding = 0;
    self->combo = QRS_NONE;
    self->trick = QRS_NONE;
    self->landing = QRS_NONE;
    self->lookGoal = 0.5f;
    self->look = 0.5f;
    self->lookAccel = 0.0f;
    self->lookVel = 0.0f;
}

/* 0x002dab60 (304 B) on quad: the sounds told, the model placed at seat
   with the matrix m, the arms following the rear tires' compression; the
   wrecker given the quad's body, its collision, and the objects it does
   not hit (its own body's, the quad's rays, tires and sphere), the
   quad's splash. 1 */
int QuadzillaRider_Mount(QuadzillaRider *self, QuadzillaVehicle *quad, const Vec4 *seat, const Vec4 *m)
{

    self->quad = quad;
    self->impacts->quad = quad;
    self->voice->quad = quad;
    SoultreeObject_SetMatrix(self->model, NULL, (Vec4 *)m);
    SoultreeObject_SetPositionIn(self->model, NULL, seat);
    if (self->armLeft != NULL)
        self->armLeft->lean = &quad->base.base.tires[2]->compression;
    if (self->armRight != NULL)
        self->armRight->lean = &quad->base.base.tires[3]->compression;
    Wrecker_SetQuadBody(self->wrecker, quad->base.base.body);
    Wrecker_SetField170(self->wrecker, quad->bodyColl);
    Wrecker_AddPaired(self->wrecker, self->wrecker->bodyColl);
    Wrecker_AddPaired(self->wrecker, quad->aoRay);
    Wrecker_AddPaired(self->wrecker, quad->arRay);
    Wrecker_AddPaired(self->wrecker, quad->base.base.ray);
    Wrecker_AddPaired(self->wrecker, (CollisionObject *)quad->base.base.tireColls[0]);
    Wrecker_AddPaired(self->wrecker, (CollisionObject *)quad->base.base.tireColls[1]);
    Wrecker_AddPaired(self->wrecker, (CollisionObject *)quad->base.base.tireColls[2]);
    Wrecker_AddPaired(self->wrecker, (CollisionObject *)quad->base.base.tireColls[3]);
    Wrecker_AddPaired(self->wrecker, quad->base.base.sphere);
    self->wrecker->splash = quad->base.splash[1];
    return 1;
}

/* the rider from its GameObject (the thunks') */
#define RIDER_FROM_GO(go)       ((QuadzillaRider *)((u8 *)(go) - 0x5c8 + GO_DELTA(go)))

/* 0x002dac90 (16 B) GameObject vtable slot 16 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x5c8 */
asm int QuadzillaRider_Render3DThunk(GameObject *go)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -1480
    j QuadzillaRider_Render3D
    addu a0, a0, t9
}
#else
int QuadzillaRider_Render3DThunk(GameObject *go)
{
    return QuadzillaRider_Render3D(RIDER_FROM_GO(go));
}
#endif

/* 0x002daca0 (16 B) GameObject vtable slot 12 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x5c8 */
asm int QuadzillaRider_TickThunk(GameObject *go, float dt)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -1480
    j QuadzillaRider_GOTick
    addu a0, a0, t9
}
#else
int QuadzillaRider_TickThunk(GameObject *go, float dt)
{
    return QuadzillaRider_GOTick(RIDER_FROM_GO(go), dt);
}
#endif

/* 0x002dacb0 (16 B) GameObject vtable slot 0 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x5c8 */
asm QuadzillaRider *QuadzillaRider_GameObjectDtor(GameObject *go, short flag)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -1480
    j QuadzillaRider_dtor
    addu a0, a0, t9
}
#else
QuadzillaRider *QuadzillaRider_GameObjectDtor(GameObject *go, short flag)
{
    return QuadzillaRider_dtor(RIDER_FROM_GO(go), flag);
}
#endif

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043a450 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043a468 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043a478 */
static const void *Character_typeinfo_bases[] = {            /* 0x0043a490 */
    (void *)BaseObject_typeinfo, (void *)568, (void *)GameObject_typeinfo, (void *)568, 0, 0,
};
static const void *Character_typeinfo[2] = { "Character", Character_typeinfo_bases };           /* 0x0043a4a8 */
static const void *QuadzillaRider_typeinfo_bases[] = {       /* 0x0043a4b0 */
    (void *)BaseObject_typeinfo, (void *)1480, (void *)GameObject_typeinfo, (void *)1480, (void *)Character_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRider_typeinfo[2] = { "QuadzillaRider", QuadzillaRider_typeinfo_bases };      /* 0x0043a4d0 */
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
void *QuadzillaRider_vtable[] = {             /* 0x0045e8b0 */
    (void *)QuadzillaRider_typeinfo, 0, (void *)QuadzillaRider_dtor, (void *)QuadzillaRider_GOTick,
    (void *)QuadzillaRider_Render3D,
};
void *QuadzillaRider_vtable_5c8[] = {         /* 0x0045e8c4 */
    (void *)QuadzillaRider_typeinfo, (void *)-1480, (void *)QuadzillaRider_GameObjectDtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaRider_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaRider_Render3DThunk, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

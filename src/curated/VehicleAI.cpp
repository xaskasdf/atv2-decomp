/* VehicleAI.cpp - curated reconstruction of TU "VehicleAI.cpp"
 * (0x24ebb0-0x253cff, its name at 0x42fcc0): VehicleAI
 * (curated/vehicle_ai.h), the computer's driver - each tick its quad
 * writes its state in (VehicleAIInterface slot 0); a race follows the
 * track's line at a lane offset, an enduro the track (or the gates) to its
 * next gate; a fan of rays and the race records steer it off obstacles and
 * the others; it jumps where the track marks a jump; the steering, lean,
 * gas and brake go back to the quad (slot 1). The interface's preload slot
 * default (0x24ebb0) opens the TU; three GameObject thunks (this - 8) close
 * it. RaceStatus.cpp ends before it; ObjectShadow.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/vehicle_ai.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_scene.h"    /* QuadzillaScene (SetScene) */
#include "curated/search_node.h"        /* NodeSearch, SearchPlacement, Search_* */
#include "curated/eco_system.h"         /* EcoInstance, g_ecoSystem */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, memset, memcpy */
#include "curated/vec4_make.h"
#include "curated/track.h"           /* TrackPoint */
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */
extern float FastSin(float x);                                                  /* 0x001aafe0 */
extern float FastCos(float x);                                                  /* 0x001ab060 */
extern float FastAtan2Precise(float y, float x);                                /* 0x001ab8f0 */
extern Vec4 *Vec4_ctor(Vec4 *self);                                             /* 0x0011a3d0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern int   Track_NearestOnSegment(Track *self, const TrackPos *from, const Vec4 *point,
                                    TrackSegment *seg, TrackPos *out, float *dist,
                                    s32 skipExcluded);                          /* 0x0017b6a0 */
extern int   Track_InsideCell(Track *self, TrackPoint point, TrackNode *a, TrackNode *b); /* 0x0017bb50 */
extern int   Track_LookAhead(Track *self, float dist, float target, TrackPos from,
                             TrackPos *out, TrackPoint point, TrackPos *outNear,
                             const float *random);                              /* 0x0017cf10 */
extern int   Track_NearestUnreached(Track *self, const Vec4 *point, TrackPos *out, s32 *inside,
                                    float *dist, s32 mustBeInside);             /* 0x0017e420 */

static const char kFile[] = "VehicleAI.cpp";

#define VEHICLEAI_VTABLE        (VehicleAIClass_vtable_8)   /* the GameObject's (at +8) */
#define VEHICLEAI_VTABLE2       ((void **)VehicleAIClass_vtable)   /* +0x420's (no slots) */
#define VAII_CALL(l, slot, T)   VIRTUAL_CALL((l), vptr, (slot), T)
#define RAND01()                ((float)rand() * 4.656613e-10f)
#define HALF_PI                 1.5707964f

/* the vector header (static initializer 0x0044fad0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7be0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7bf0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7c00 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7c10 (not used) */

/* v at length 1, its w kept (VU0 RSQRT; inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = !(d <= 0.0f) ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = k * v->x;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* (0, 0, 0, 1) (VU0's vf0; inlined) */
#define Vec4_Default(v) \
    do { \
    VU0_SET_DEFAULT((v)); \
    } while (0)

/* a . b over x, y, z (VU0; inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return a->x * b->x + a->y * b->y + a->z * b->z;
#endif
}

/* |v| (0 for none; inlined) */
static inline float Length3(const Vec4 *v)
{
#ifdef __MWERKS__
    float r_;

    VU0_LENSQ_TO(r_, v);
    return SQRTF(r_);
#else
    float d = v->z * v->z + v->y * v->y + v->x * v->x;

    if (!(d != 0.0f))
        return 0.0f;
    return 1.0f / (1.0f / SQRTF(d));
#endif
}

/* the distance on the ground (x, z) from a to b (inlined) */
static inline float FlatDistance(const Vec4 *a, const Vec4 *b)
{
    float dx = a->x - b->x;
    float dz = a->z - b->z;

    return SQRTF(dx * dx + dz * dz);
}

/* x in -lim .. lim (inlined) */
static inline float Clamp(float x, float lim)
{
    if (lim < x)
        return lim;
    if (x < -lim)
        return -lim;
    return x;
}

/* no driving: every control off (inlined) */
static inline void VehicleAI_Idle(VehicleAI *self)
{
    self->controls.x = 0.0f;
    self->controls.y = 0.0f;
    self->gas = 0.0f;
    self->brake = 0.0f;
}

/* the speed wanted at the place followed: its node's (-1: 150), blended
   toward the next one's along it (inlined in both ticks) */
static inline void VehicleAI_NodeSpeed(VehicleAI *self)
{
    TrackNode *next;
    float s;

    if (self->record->onTrack) {
        if (self->lookPos.node->field_44 == -1.0f)
            self->targetSpeed = 150.0f;
        else
            self->targetSpeed = self->lookPos.node->field_44;
        if ((self->flags & VAIF_BLEND_SPEED) && (next = self->lookPos.node->next) != NULL) {
            if (next->field_44 == -1.0f)
                self->targetSpeed = self->lookPos.t * 150.0f +
                                    self->targetSpeed * (1.0f - self->lookPos.t);
            else
                self->targetSpeed = self->lookPos.t * next->field_44 +
                                    self->targetSpeed * (1.0f - self->lookPos.t);
        }
    } else {
        self->targetSpeed = self->offTrackSpeed;
    }
}

/* the lane eased toward laneWant (at most laneRate a second, within
   laneMax) from the side offset measured at the record's place (inlined in
   both ticks) */
#define VehicleAI_EaseLane(self, dt, p, here, step) \
    { \
    float d; \
 \
    (self)->lane = (p)->z * (here)->x - (p)->x * (here)->z; \
    d = (self)->laneWant - (self)->lane; \
    (step) = (self)->laneRate * (dt); \
    if (d > (step)) \
        d = (step); \
    else if (d < -(step)) \
        d = -(step); \
    (self)->lane += d; \
    if ((self)->lane > (self)->laneMax) \
        (self)->lane = (self)->laneMax; \
    else if ((self)->lane < -(self)->laneMax) \
        (self)->lane = -(self)->laneMax; \
    }

/* the way to the target eased 5% toward the target, flat, unit (inlined in
   both ticks) */
/* a += b over x, y, z (inlined) */
static inline void Vec4_AddTo(Vec4 *a, const Vec4 &b)
{
    a->x += b.x;
    a->y += b.y;
    a->z += b.z;
}

/* Dot3 of two vectors by reference (temporaries; VU0; inlined) */
static inline float Dot3R(const Vec4 &a, const Vec4 &b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, &a, &b);
    return r_;
#else
    return a.x * b.x + a.y * b.y + a.z * b.z;
#endif
}

static inline void Vec4_CrossTo(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    Vec4 t;
    Vec4 r;

    VU0_SET_DEFAULT(&t);
    VU0_CROSS2(&t, a, b);
    r = t;
    *out = r;
}

/* x in lo .. hi (an expression) */
#define VAI_CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

#define VehicleAI_TurnToTarget(self) \
    { \
    Vec4_AddTo(&(self)->targetDir, Vec4Scaled(Vec4Diff((self)->target, (self)->pos), 0.05f)); \
    (self)->targetDir.y = 0.0f; \
    Vec4_Normalize(&(self)->targetDir, &(self)->targetDir); \
    }

/* the driving shared by the ticks (inlined in both; only the race checks
   the track): the turns wanted toward the target (round obstacles), a jump
   when it may, the steering (and the slope's), the lean, the preload, the
   speed's gas and brake, the quad's assist */
static inline void VehicleAI_JumpHeight(VehicleAI *self)
{
    if (self->flags & VAIF_JUMP_ANYWHERE) {
        if (self->velocity.y > 0.0f)
            self->jumpHeight = 0.0625f * self->velocity.y;
        else
            self->jumpHeight = 0.03125f * self->velocity.y +
                               SQRTF(0.0625f * (self->pos.y - self->groundHeight));
    } else {
        self->jumpHeight = self->lookPos.node->field_48 - self->airTime;
    }
}

#define VehicleAI_Drive(self, dt, race, toTarget, v, a) \
    { \
    float h; \
 \
    *(toTarget) = Vec4Diff((self)->target, (self)->pos); \
    (toTarget)->y = 0.0f; \
    Vec4_Normalize((toTarget), (toTarget)); \
    if ((self)->flags & VAIF_AVOID) \
        VehicleAI_Avoid((self), (self)->ignoreCount, (self)->ignore, &(self)->pos, (toTarget), (toTarget), \
                        (self)->speed, &(self)->targetSpeed); \
    (v)->x = (self)->heading.z; \
    (v)->z = -(self)->heading.x; \
    (v)->y = 0.0f; \
    Vec4_Normalize((v), (v)); \
    (self)->flatHeading = (self)->heading; \
    (self)->flatHeading.y = 0.0f; \
    Vec4_Normalize(&(self)->flatHeading, &(self)->flatHeading); \
    (self)->angles.y = (self)->yawGain * FastAtan2Precise(Dot3((toTarget), (v)), \
                                                      Dot3((toTarget), &(self)->flatHeading)); \
    if (!((self)->flags & VAIF_ON_GROUND)) { \
        /* in the air: aimed 11 degrees down */ \
        (self)->targetDir.x *= 0.9816f; \
        (self)->targetDir.z *= 0.9816f; \
        (self)->targetDir.y = -0.1908f; \
    } \
    (self)->angles.x = -(self)->pitchGain * \
                     FastAtan2Precise(Dot3R(Vec4Diff((self)->targetDir, (self)->heading), (self)->up), \
                                      Dot3R(Vec4Diff((self)->targetDir, (self)->heading), (self)->heading)); \
    (self)->angles.z = (self)->yawGain * FastAtan2Precise(Dot3(&(self)->up, (v)), (self)->up.y); \
    if ((race) && ((self)->flags & VAIF_CHECK_TRACK)) { \
        if ((self)->record->onTrack != 0) \
            (self)->flags |= VAIF_ON_TRACK; \
        else \
            (self)->flags &= ~VAIF_ON_TRACK; \
    } \
 \
    /* a jump: only where the node allows (or anywhere), every jumpDelay s, \
       jumpChance % of the time */ \
    if ((self)->link != NULL && ((self)->flags & (VAIF_JUMPS | VAIF_JUMP_READY)) && \
        !((self)->flags & (VAIF_WRECKED | VAIF_ON_GROUND)) && \
        (((self)->lookPos.node != NULL && ((self)->lookPos.node->field_4 & TNODE_JUMP)) || \
         ((self)->flags & VAIF_JUMP_ANYWHERE))) { \
        if ((self)->jumpTimer >= (self)->jumpDelay) { \
            VehicleAI_JumpHeight((self)); \
            if (RAND01() * 100.0f <= (self)->jumpChance) { \
                if (VAII_CALL((self)->link, VAII_SLOT_FIND_JUMP, \
                              int (*)(VehicleAIInterface *, float, s32 *))( \
                        (self)->link, (self)->jumpHeight - 0.5f, &(self)->jumpId)) { \
                    VAII_CALL((self)->link, VAII_SLOT_JUMP, void (*)(VehicleAIInterface *, s32))( \
                        (self)->link, (self)->jumpId); \
                    (self)->flags |= VAIF_JUMPED; \
                } \
            } else { \
                (self)->flags &= ~VAIF_JUMP_READY; \
            } \
        } else { \
            (self)->flags &= ~VAIF_JUMP_READY; \
        } \
    } else { \
        (self)->jumpTimer += (dt); \
        if ((self)->flags & VAIF_ON_GROUND) \
            (self)->flags |= VAIF_JUMP_READY; \
    } \
    if (((self)->flags & VAIF_ON_GROUND)) \
        { \
        if ((self)->flags & VAIF_JUMPED) { \
            (self)->jumpTimer = 0.0f; \
            (self)->flags &= ~VAIF_JUMPED; \
        } \
        (self)->airTime = 0.0f; \
    } \
    else \
        { \
        (self)->airTime += (dt); \
    } \
 \
    /* the steering: the sine of the yaw wanted (or of its difference from \
       the spin), and across a slope near the ground */ \
    a = ((self)->flags & VAIF_DAMP_YAW) ? (self)->turnGain * ((self)->angles.y - (self)->spin.y) \
                                      : (self)->angles.y; \
    if (a < -HALF_PI) \
        a = -HALF_PI; \
    else if (a > HALF_PI) \
        a = HALF_PI; \
    (self)->controls.x = FastSin(a); \
    a = Dot3(&(self)->groundNormal, &(self)->up); \
    if ((self)->pos.y - (self)->groundHeight <= (self)->slopeHeight && a < (self)->slopeDot) { \
        Vec4_CrossTo((v), &(self)->heading, &(self)->up); \
        (self)->controls.x += (self)->slopeGain * Dot3(&(self)->groundNormal, (v)); \
        if ((self)->controls.x > 1.0f) \
            (self)->controls.x = 1.0f; \
        else if ((self)->controls.x < -1.0f) \
            (self)->controls.x = -1.0f; \
    } \
 \
    /* the lean: in the air to the pitch wanted (high) or the ground's slope \
       ahead (low); on the ground forward on fast straights or TNODE_LEAN */ \
    if (!((self)->flags & VAIF_ON_GROUND)) { \
        h = (self)->pos.y - (self)->groundHeight; \
        if (h > (self)->airLeanHeight) { \
            a = (self)->turnGain * ((self)->spin.x - (self)->angles.x); \
            if (a < -HALF_PI) \
                a = -HALF_PI; \
            else if (a > HALF_PI) \
                a = HALF_PI; \
            (self)->controls.y = FastSin(a); \
        } else if (h <= (self)->airLeanHeight) { \
            (self)->controls.y = (self)->controls.y * (1.0f - (self)->leanBlend) + \
                               (self)->leanBlend * ((self)->leanGain * -Dot3(&(self)->groundNormal, &(self)->heading)); \
            if ((self)->controls.y > 1.0f) \
                (self)->controls.y = 1.0f; \
            else if ((self)->controls.y < -1.0f) \
                (self)->controls.y = -1.0f; \
        } \
    } else if ((((self)->flags & VAIF_LEAN_FORWARD) && (self)->level != 2 && \
                (self)->speed > (self)->leanSpeed && FABSF((self)->controls.x) < 0.3f) || \
               ((self)->record->place.node != NULL && ((self)->record->place.node->field_4 & TNODE_LEAN))) { \
        (self)->controls.y = (self)->leanForward; \
    } else { \
        (self)->controls.y = 0.0f; \
    } \
    if ((self)->link != NULL) \
        VAII_CALL((self)->link, VAII_SLOT_PRELOAD, int (*)(VehicleAIInterface *, float))( \
            (self)->link, (dt)); \
    if ((self)->controls.y > 1.0f) \
        (self)->controls.y = 1.0f; \
    else if ((self)->controls.y < -1.0f) \
        (self)->controls.y = -1.0f; \
 \
    if ((self)->flags & VAIF_LIMIT_SPEED) \
        VehicleAI_LimitSpeed((self), &(self)->targetSpeed); \
    if ((self)->speed < (self)->targetSpeed - (self)->gasBand) { \
        (self)->gas = 1.0f; \
        (self)->brake = 0.0f; \
    } else if ((self)->speed > (self)->targetSpeed + (self)->brakeBand) { \
        (self)->gas = 0.0f; \
        (self)->brake = 1.0f; \
    } else { \
        (self)->gas = 0.0f; \
        (self)->brake = 0.0f; \
    } \
    if ((self)->flags & VAIF_ASSIST) { \
        (self)->wantVelocity.x = (toTarget)->x * (self)->targetSpeed; \
        (self)->wantVelocity.z = (toTarget)->z * (self)->targetSpeed; \
        (self)->spin.x = (self)->spin.x * 0.99f + (self)->angles.x * 0.01f; \
        (self)->spin.y = (self)->spin.y * 0.5f + (self)->angles.y * 0.5f; \
        (self)->spin.z = (self)->spin.z * 0.9f + (self)->angles.z * 0.1f; \
        VAII_CALL((self)->link, VAII_SLOT_ASSIST, int (*)(VehicleAIInterface *))((self)->link); \
    } \
    }

/* 0x0024ebb0 (644 B) VehicleAIInterface slot 8 (the default): a ramp
   (TNODE_RAMP, the air control preloading) sets the throttle once from the
   node's speed and preload, and leans forward (back once the air control
   leans); a drop or a step leans back till that far under, the steering
   straight once down. 1 */
int VehicleAIInterface_Preload(VehicleAIInterface *self, float dt)
{
    VehicleAI *ai = self->ai;
    TrackNode *node = ai->lookPos.node;
    u32 f;
    float s;
    float t;

    if (node != NULL) {
        f = (u32)node->field_4;
        if (f & TNODE_DROP) {
            if (ai->pos.y - ai->groundHeight > ai->dropHeight && ai->flags & VAIF_LEAN_BACK) {
                ai->controls.y = -1.0f;
                self->ai->controls.x = 0.0f;
            } else {
                ai->flags &= ~VAIF_LEAN_BACK;
                if (self->ai->pos.y - self->ai->groundHeight < 0.0f) {
                    self->ai->controls.x = 0.0f;
                    self->ai->controls.y = 0.3f;
                }
            }
        } else if (f & TNODE_STEP) {
            if (ai->pos.y - ai->groundHeight > ai->stepHeight && ai->flags & VAIF_LEAN_BACK) {
                ai->controls.y = -1.0f;
                self->ai->controls.x = 0.0f;
            } else {
                ai->flags &= ~VAIF_LEAN_BACK;
                if (self->ai->pos.y - self->ai->groundHeight < 0.0f)
                    self->ai->controls.x = 0.0f;
            }
        } else if (!(!(self->ai->flags & VAIF_AIR_PRELOAD) || !(f & TNODE_RAMP))) {
            if (!(self->ai->flags & VAIF_PRELOADED)) {
                if (node->field_44 < 0.0f)
                    s = 150.0f;
                else
                    s = node->field_44;
                t = ai->preloadBase + ai->preloadScale * (node->field_4c * (s - ai->speed));
                self->throttle = t;
                if (t > 1.0f)
                    self->throttle = 1.0f;
                else if (t < 0.0f)
                    self->throttle = 0.0f;
                self->ai->flags |= VAIF_PRELOADED;
            }
            if (!(self->ai->flags & VAIF_AIR_LEAN) && self->ai->controls.y < 0.9f)
                self->ai->controls.y = 1.0f;
            else if (self->ai->flags & VAIF_AIR_LEAN)
                self->ai->controls.y = -1.0f;
        } else {
            self->ai->flags |= VAIF_LEAN_BACK;
            self->ai->flags &= ~VAIF_PRELOADED;
        }
    }
    return 1;
}

/* 0x0024ee40 (212 B) vtable slot 28 (through the thunk 0x253ce0): the
   quad's state read, the kind's driving, the controls eased, then given
   to the quad; the children's tick. Nonzero when both did */
int VehicleAI_Tick(VehicleAI *self, float dt)
{
    s32 r = 0;

    if (self->link != NULL)
        VAII_CALL(self->link, VAII_SLOT_WRITE_STATE, int (*)(VehicleAIInterface *))(self->link);
    switch (self->kind) {
    case VAI_KIND_RACE:
        r = VehicleAI_RaceTick(self, dt);
        break;
    case VAI_KIND_ENDURO:
        r = VehicleAI_EnduroTick(self, dt);
        break;
    case 3:
        break;
    }
    if (self->flags & VAIF_SMOOTH)
        VehicleAI_Smooth(self, dt);
    VAII_CALL(self->link, VAII_SLOT_READ_CONTROLS, int (*)(VehicleAIInterface *))(self->link);
    return r & GameObject_Tick(&self->go, dt);
}

/* 0x0024ef20 (1888 B) the defaults; a random lane and look-ahead noise */
VehicleAI *VehicleAI_ctor(VehicleAI *volatile self, int active)
{
    s32 i;

    self->search.field_0 = 0;
    self->search.field_2 = 0xff;
    BIT_OF(self->search.flags, 0, 0) = 0;
    BIT_OF(self->search.flags, 0, 1) = 0;
    BIT_OF(self->search.flags, 0, 2) = 0;
    GameObject_ctor(&self->go, active);
    self->vptr2 = VEHICLEAI_VTABLE2;
    self->go.vptr = VEHICLEAI_VTABLE;
    Vec4_Default(&self->pos);
    Vec4_Default(&self->velocity);
    Vec4_Default(&self->accel);
    Vec4_Default(&self->spin);
    Vec4_Default(&self->heading);
    Vec4_Default(&self->up);
    Vec4_Default(&self->controls);
    Vec4_Default(&self->controlRate);
    Vec4_Default(&self->controlFine);
    Vec4_Default(&self->smoothed);
    Vec4_Default(&self->controlStep);
    Vec4_Default(&self->field_180);
    Vec4_Default(&self->target);
    Vec4_Default(&self->wantVelocity);
    Vec4_Default(&self->targetDir);
    Vec4_Default(&self->field_1e0);
    Vec4_Default(&self->angles);
    Vec4_Default(&self->searchHalf);
    Vec4_Default(&self->flatHeading);
    Vec4_Default(&self->keptPos);
    {
        Vec4 *p = &self->rayDirs[0];
        VehicleAI *s;

        do {
            VU0_SET_DEFAULT(p);
            p++;
        } while (p < (s = self)->rayDirs + 8);
        Vec4_Default(&s->groundNormal);
    }
    self->link = NULL;
    self->leadMax = 50.0f;
    self->leadSpeed = 0.5f;
    self->field_4c = 0.8f;
    self->leadSlow = 0.5f;
    self->pos.x = 0.0f;
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    self->pos.w = 1.0f;
    self->velocity.x = 0.0f;
    self->velocity.y = 0.0f;
    self->velocity.z = 0.0f;
    self->velocity.w = 1.0f;
    self->accel.x = 0.0f;
    self->accel.y = 0.0f;
    self->accel.z = 0.0f;
    self->accel.w = 1.0f;
    self->speed = 0.0f;
    self->heading.x = 0.0f;
    self->heading.y = 0.0f;
    self->heading.z = 1.0f;
    self->up.x = 0.0f;
    self->up.y = 1.0f;
    self->up.z = 0.0f;
    self->kind = 0;
    self->mode = 0;
    self->record = NULL;
    self->status = NULL;
    self->track = NULL;
    self->gas = 0.0f;
    self->brake = 0.0f;
    self->controls.x = 0.0f;
    self->controls.y = 0.0f;
    self->controls.z = 0.0f;
    self->controls.w = 1.0f;
    self->controlRate.x = 2.0f;
    self->controlRate.y = 2.0f;
    self->controlRate.z = 2.0f;
    self->controlRate.w = 1.0f;
    self->controlFine.x = 0.2f;
    self->controlFine.y = 0.2f;
    self->controlFine.z = 0.2f;
    self->controlFine.w = 1.0f;
    self->smoothed.x = 0.0f;
    self->smoothed.y = 0.0f;
    self->smoothed.z = 0.0f;
    self->smoothed.w = 1.0f;
    self->controlStep.x = 0.1f;
    self->controlStep.y = 0.1f;
    self->controlStep.z = 0.1f;
    self->controlStep.w = 1.0f;
    self->ignoreCount = 0;
    self->ignore = NULL;
    self->jumpDelay = 10.0f;
    self->jumpTimer = 0.0f;
    self->jumpChance = 0.0f;
    self->field_154 = 0.0f;
    self->lane = RAND01() * 12.0f - 6.0f;
    self->laneRate = 10.0f;
    self->laneMax = 5.0f;
    self->field_16c = 0.0f;
    self->field_170 = 1.0f;
    self->field_174 = 0.0f;
    self->field_180.x = 0.0f;
    self->field_180.y = 0.0f;
    self->field_180.z = 0.0f;
    self->field_180.w = 1.0f;
    self->level = 0;
    self->field_194 = 0;
    self->jumpHeight = 0.0f;
    self->jumpId = 0;
    memset(self->field_1a0, 0, 0xc);
    self->flags = 0;
    self->field_25c = 0.0f;
    self->preloadScale = 0.1f;
    self->preloadBase = 0.0f;
    self->field_268 = -10.0f;
    self->stepHeight = -2.5f;
    self->dropHeight = -1.0f;
    self->lookPos.segment = NULL;
    self->lookPos.node = NULL;
    self->lookPos.t = 0.0f;
    for (i = 0; i < 10; i++)
        self->random[i] = RAND01();
    self->gateLook = 160.0f;
    self->yawGain = 2.5f;
    self->pitchGain = 0.5f;
    self->lookMax = 100.0f;
    self->lookPerDist = 3.0f;
    self->lookMin = 20.0f;
    self->turnGain = 1.5f;
    self->field_250 = 0.7853982f;
    self->leanSpeed = 50.0f;
    self->leanForward = 0.6f;
    self->gateSpeed = 40.0f;
    self->gateSpeedScale = 100.0f;
    self->placement = NULL;
    self->gasBand = 10.0f;
    self->brakeBand = 10.0f;
    self->borderPush = 1.0f;
    self->borderProbe = 20.0f;
    self->racerPushFar = 100.0f;
    self->racerPush = 1.0f;
    self->racerNear2 = 144.0f;
    self->racerFar2 = 10000.0f;
    self->plantPushFar = 200.0f;
    self->plantPush = 1.0f;
    self->plantNear2 = 144.0f;
    self->plantFar2 = 10000.0f;
    self->repel = 1.0f;
    self->field_2fc = 0.707f;
    self->field_300 = 0.707f;
    self->rays = NULL;
    self->rayCount = 8;
    self->rayHeight = 1.0f;
    self->rayLength = 100.0f;
    self->field_3d0 = 5.0f;
    self->slopeHeight = 1.0f;
    self->airLeanHeight = 20.0f;
    self->slopeDot = 0.8f;
    self->field_3e0 = 2.0f;
    self->groundNormal = s_axisY;
    self->leanGain = 10.0f;
    self->slopeGain = 10.0f;
    self->field_40c = 0.1f;
    self->leanBlend = 0.1f;
    self->offTrackSpeed = 50.0f;
    self->minSpeed = 60.0f;
    self->leadMin = 25.0f;
    self->groundLook = 0.5f;
    return self;
}

/* 0x0024f680 (92 B) linked to its quad; its GameObject (to make a child) */
GameObject *VehicleAI_Init(VehicleAI *self, VehicleAIInterface *link, s32 flags)
{
    GameObject_Self(&self->go);
    self->link = link;
    self->flags = (u64)(s64)flags;
    {
        GameObject *g = (GameObject *)self;         /* the upcast: NULL stays NULL */

        if (self != NULL)
            g = &self->go;
        return g;
    }
}

/* 0x0024f6e0 (160 B) placed in the scene's first collision space, 50 ft
   about it searched. 0 without a scene */
int VehicleAI_SetScene(VehicleAI *self, QuadzillaScene *scene)
{
    void *p;

    if (scene == NULL)
        return 0;
    self->searchHalf.x = 50.0f;
    self->searchHalf.y = 50.0f;
    self->searchHalf.z = 50.0f;
    p = Mem_New(0x30, kFile, 264);
    if (p != NULL)
        p = (__typeof__(p))SearchPlacement_ctor((SearchPlacement *)p);
    self->placement = (__typeof__(self->placement))p;
    if (self->placement != NULL)
        Search_Insert(self->placement, &self->search, scene->base.collSpaces[0], 2, &self->pos,
                      &self->searchHalf, 0.0f);
    return 1;
}

/* 0x0024f780 (184 B) vtable slot 27 (through the thunk 0x253cf0) */
VehicleAI *VehicleAI_dtor(VehicleAI *self, short flag)
{
    CollisionObject *rays;

    if (self != NULL) {
        self->vptr2 = VEHICLEAI_VTABLE2;
        self->go.vptr = VEHICLEAI_VTABLE;
        if (self->ignore != NULL)
            Mem_Free(self->ignore, kFile, 281);
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        rays = self->rays;
        if (rays != NULL)
            BASEOBJECT_RELEASE(&rays->node);
        GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0024f840 (396 B) the way dir (at speed) bent off what Sense finds
   ahead of pos: flat, unit, into outDir. 1 */
int VehicleAI_Avoid(VehicleAI *self, s32 count, CollisionObject **ignore, const Vec4 *pos,
                    const Vec4 *dir, Vec4 *outDir, float speed, float *speedOut)
{
    Vec4 p, d;

    VEC4_COPY_CTOR2(&p, pos, &d, dir);
    Vec4 x0;
    Vec4 x1;
    Vec4 x2;
    Vec4 v;
    Vec4 out;
    Vec4 x5;
    float l;
    float k;

    VU0_SET_DEFAULT(&x0);
    VU0_SET_DEFAULT(&x1);
    VU0_SET_DEFAULT(&x2);
    VU0_SET_DEFAULT(&v);
    VU0_SET_DEFAULT(&out);
    VU0_SET_DEFAULT(&x5);
    self->flags &= ~VAIF_SENSED;
    v = Vec4Scaled(d, speed);
    if (VehicleAI_Sense(self, 2.0f, &p, count, ignore, &v, &out) &&
        (out.x != 0.0f || out.z != 0.0f)) {
        l = out.x * out.x + out.y * out.y + out.z * out.z;
        k = (l == 0.0f) ? 0.0f : RSQRTF(1.0f, l);
        out.y = 0.0f;
        Vec4_Normalize(&out, &out);
        if (outDir != NULL)
            *outDir = out;
    }
    return 1;
}

/* 0x0024f9d0 (4368 B) a race: in a relay only the runner drives. From the
   place followed (the record's when off the track) a look ahead (farther
   off the line) along the track to the target, offset by the lane (eased
   toward a new random one each node), the way there eased toward it, the
   speed from the nodes; then the driving. 0 without a status, record,
   track or the track's line */
int VehicleAI_RaceTick(VehicleAI *self, float dt)
{
    Vec4 p;
    Vec4 u1;
    Vec4 u2;
    Vec4 u3;
    Vec4 u4;
    Vec4 u5;
    Vec4 u6;
    Vec4 dir;
    Vec4 u8;
    Vec4 u9;
    Vec4 u10;
    Vec4 u11;
    Vec4 here;

    VU0_SET_DEFAULT(&p);
    VU0_SET_DEFAULT(&u1);
    VU0_SET_DEFAULT(&u2);
    VU0_SET_DEFAULT(&u3);
    VU0_SET_DEFAULT(&u4);
    VU0_SET_DEFAULT(&u5);
    VU0_SET_DEFAULT(&u6);
    VU0_SET_DEFAULT(&dir);
    VU0_SET_DEFAULT(&u8);
    VU0_SET_DEFAULT(&u9);
    VU0_SET_DEFAULT(&u10);
    VU0_SET_DEFAULT(&u11);
    VU0_SET_DEFAULT(&here);
    static s32 s_unused = -1;                   /* 0x004a7c20 (guard 0x004614fc), never read */
    TrackPos *line;
    RaceRecord *rec;
    Track *track;
    TrackPos aim;
    TrackPos near;
    float look;
    float lim;
    s32 i;

    (void)s_unused;
    if (self->status != NULL && self->status->mode == 4 &&
        !(self->record->flags & RECF_IT)) {
        VehicleAI_Idle(self);
        return 1;
    }
    if (self->status == NULL || (rec = self->record) == NULL || (track = self->track) == NULL)
        return 0;
    if (!(rec->flags & RECF_RACING)) {
        VehicleAI_Idle(self);
        return 1;
    }
    if (rec->keptPlace.segment == NULL || rec->keptPlace.node == NULL ||
        (line = track->gates[1]->trackPos)->segment == NULL || line->node == NULL)
        return 0;

    if (track != NULL) {
        if (self->lookPos.segment == NULL || rec->onTrack == 0) {
            self->lookPos = self->record->keptPlace;
            Track_PlaceOf(self->track, &self->record->place, &p);
            look = self->lookMin + self->lookPerDist * FlatDistance(&p, &self->pos);
            lim = self->track->field_34 * 0.5f;
            if (look > lim)
                look = lim;
        } else {
            Track_PlaceOf(track, &rec->place, &p);
            look = self->lookMin + self->lookPerDist * FlatDistance(&p, &self->pos);
            if (look > self->lookMax)
                look = self->lookMax;
        }
        if (self->record->place.segment == self->lookPos.segment && !(self->record->flags & RECF_DONE)) {
            self->lookPos.node = self->record->place.node;
            self->lookPos.t = self->record->place.t;
        }
        if (!(!Track_LookAhead(self->track, look, self->speed, self->lookPos, &aim,
                             *(const TrackPoint *)&self->pos, &near, self->random))) {
            if (near.segment != self->lookPos.segment) {
                for (i = 0; i < 10; i++)
                    self->random[i] = RAND01();
            }
            if (near.node != self->lookPos.node)
                self->laneWant = self->laneMax * (RAND01() * 2.0f) - self->laneMax;
            self->lookPos = near;
            Track_PlaceOf(self->track, &aim, &self->target);
            Track_Direction(self->track, aim.node, &self->targetDir);
            Track_Direction(self->track, self->record->place.node, &here);
            Track_PlaceOf(self->track, &self->record->place, &p);
            p.x -= self->pos.x;
            p.y -= self->pos.y;
            p.z -= self->pos.z;
            switch (self->record->place.node->field_4 & TNODE_NARROW) {
            case 0:
                VehicleAI_EaseLane(self, dt, &p, &here, lim);
            }
            self->target.x += self->lane * self->targetDir.z;
            self->target.z = self->target.z - self->lane * self->targetDir.x;
            VehicleAI_TurnToTarget(self);
            VehicleAI_NodeSpeed(self);
        } else {
            self->targetSpeed = self->speed;
            self->target = self->pos;
            self->targetDir = self->heading;
        }
        self->angles = s_origin;
    }
    VehicleAI_Drive(self, dt, 1, &dir, &p, lim);
    return 1;
}

/* 0x00250ae0 (5536 B) an enduro (toward the record's next gate): without a
   track straight at the gate (from its far side, gateLook out at most),
   faster headed at it; on a track the place followed is the record's (or
   the last on the track; off it the nearest unreached place), the look
   ahead that far from the gate, then as a race (the lane reversed on
   TNODE_NARROW nodes) */
int VehicleAI_EnduroTick(VehicleAI *self, float dt)
{
    Vec4 p;
    Vec4 u1;
    Vec4 u2;
    Vec4 u3;
    Vec4 u4;
    Vec4 u5;
    Vec4 u6;
    Vec4 dir;
    Vec4 u8;
    Vec4 u9;
    Vec4 u10;
    Vec4 u11;
    Vec4 here;

    VU0_SET_DEFAULT(&p);
    VU0_SET_DEFAULT(&u1);
    VU0_SET_DEFAULT(&u2);
    VU0_SET_DEFAULT(&u3);
    VU0_SET_DEFAULT(&u4);
    VU0_SET_DEFAULT(&u5);
    VU0_SET_DEFAULT(&u6);
    VU0_SET_DEFAULT(&dir);
    VU0_SET_DEFAULT(&u8);
    VU0_SET_DEFAULT(&u9);
    VU0_SET_DEFAULT(&u10);
    VU0_SET_DEFAULT(&u11);
    VU0_SET_DEFAULT(&here);
    static s32 s_unused = -1;                   /* 0x004a7c28 (guard 0x00461500), never read */
    GateClass *gate;
    Track *track;
    TrackPos aim;
    const Vec4 *gd;
    TrackPos near;
    float look;
    float f;

    (void)s_unused;
    if (self->status == NULL || self->record == NULL)
        return 0;
    if (!(self->record->flags & RECF_RACING)) {
        VehicleAI_Idle(self);
        return 1;
    }
    if (self->track == NULL && self->record->nextGate == NULL)
        return 0;

    if (self->track != NULL) {
        if (self->record->place.segment == NULL)
            Track_FindNearest(self->track, &self->pos, &self->record->place, NULL, 1);
        if (self->record->keptPlace.segment == NULL)
            self->record->keptPlace = self->record->place;
        self->record->dist = Track_Distance(self->track, &self->record->place, self->record->nextGate->trackPos, 1);
        self->record->lineDist = Track_Distance(self->track, &self->record->keptPlace, self->record->nextGate->trackPos, 1);
        if (!(self->record->flags & RECF_DONE)) {
            if (self->record->dist > self->lookMax && self->record->dist < self->record->lineDist) {
                self->record->keptPlace = self->record->place;
                self->keptPos = self->pos;
            }
            track = self->track;
            self->record->onTrack = Track_Locate(track, track->field_34, track->field_38, &self->record->pos,
                                                 &self->record->keptPlace, NULL, &self->record->place, NULL);
            gate = self->record->nextGate;
            f = (gate->pos.x - self->keptPos.x) * (gate->pos.x - self->pos.x) +
                (gate->pos.z - self->keptPos.z) * (gate->pos.z - self->pos.z);
            if (self->record->onTrack == 0) {
                if (Track_NearestUnreached(self->track, &self->pos, &self->lookPos, NULL, NULL, 1)) {
                    Track_PlaceOf(self->track, &self->lookPos, &p);
                    look = self->lookMin + self->lookPerDist * FlatDistance(&p, &self->pos);
                    if (look > self->lookMax)
                        look = self->lookMax;
                } else {
                    self->lookPos = self->record->keptPlace;
                    Track_PlaceOf(self->track, &self->lookPos, &p);
                    look = self->lookMin + self->lookPerDist * FlatDistance(&p, &self->pos);
                    f = self->track->field_34 * 0.5f;
                    if (look > f)
                        look = f;
                }
            } else if (f >= 0.0f) {
                /* the gate still ahead */
                if (self->record->dist > self->lookMax) {
                    self->lookPos = self->record->place;
                    Track_PlaceOf(self->track, &self->record->place, &p);
                    look = self->lookMin + self->lookPerDist * FlatDistance(&p, &self->pos);
                    if (look > self->lookMax)
                        look = self->lookMax;
                } else {
                    self->lookPos = self->record->keptPlace;
                    look = self->lookMax * 2.0f - self->record->dist;
                }
            } else {
                look = Track_Distance(self->track, gate->trackPos, &self->record->place, 1);
                self->lookPos = self->record->keptPlace;
            }
        } else {
            self->record->keptPlace = self->record->place;
            self->keptPos = self->pos;
            track = self->track;
            self->record->onTrack = Track_Locate(track, track->field_34, track->field_38, &self->record->pos,
                                                 &self->record->keptPlace, NULL, &self->record->place, NULL);
            Track_PlaceOf(self->track, &self->record->place, &p);
            look = self->lookMin + self->lookPerDist * FlatDistance(&p, &self->pos);
            if (look > self->lookMax)
                look = self->lookMax;
            self->lookPos = self->record->place;
        }
        aim = self->lookPos;
        if (!(!Track_LookAhead(self->track, look, self->speed, self->lookPos, &aim,
                             *(const TrackPoint *)&self->pos, &near, self->random))) {
            if (near.node != self->lookPos.node)
                self->laneWant = self->laneMax * (RAND01() * 2.0f) - self->laneMax;
            self->lookPos = near;
            Track_PlaceOf(self->track, &aim, &self->target);
            Track_Direction(self->track, aim.node, &self->targetDir);
            Track_Direction(self->track, self->record->place.node, &here);
            Track_PlaceOf(self->track, &self->record->place, &p);
            p.x -= self->pos.x;
            p.y -= self->pos.y;
            p.z -= self->pos.z;
            if (self->record->place.node->field_4 & TNODE_NARROW) {
                f = -1.0f;
            } else {
                VehicleAI_EaseLane(self, dt, &p, &here, f);
                f = 1.0f;
            }
            self->target.x += self->targetDir.z * (f * self->lane);
            self->target.z = self->target.z - self->targetDir.x * (f * self->lane);
            VehicleAI_TurnToTarget(self);
            VehicleAI_NodeSpeed(self);
        } else {
            self->targetSpeed = self->speed;
            self->target = self->pos;
            self->targetDir = self->heading;
        }
    } else {
        /* the gates: at the next one from the side it is crossed from */
        if (Dot3(&self->heading, gd = &self->record->nextGate->dir) > 0.0f)
            p = Vec4Make(-gd->x, -gd->y, -gd->z, 1.0f);
        else
            p = *gd;
        if (self->record->dist > self->gateLook)
            self->target = Vec4Sum(self->record->nextGate->pos, Vec4Scaled(p, self->gateLook - self->lookMax));
        else
            self->target = Vec4Sum(self->record->nextGate->pos, Vec4Scaled(p, self->record->dist - self->lookMax));
        self->targetDir = Vec4Diff(self->target, self->pos);
        self->targetDir.y = 0.0f;
        Vec4_Normalize(&self->targetDir, &self->targetDir);
        self->targetSpeed = self->gateSpeed +
                            self->gateSpeedScale * FABSF(Dot3(&self->targetDir, &self->heading));
    }
    VehicleAI_Drive(self, dt, 0, &dir, &p, f);
    return 1;
}

/* a -= b over x, y, z (inlined) */
static inline void Vec4_SubFrom(Vec4 *a, const Vec4 &b)
{
    a->x -= b.x;
    a->y -= b.y;
    a->z -= b.z;
}

/* v's x, y and z times k, w 1, as a temporary (v * k) */
struct Vec4ScaledR : Vec4 {
    Vec4ScaledR(const Vec4 &v, float k) { VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};

/* d = |v.xyz|^2 and v made unit, one load (VU0) */
#ifdef __MWERKS__
#define VU0_LENSQ_NORMALIZE(d, v) \
    __asm__ __volatile__( \
    "lqc2 $vf4, 0(%1)\n" \
    "vmove.wxyz $vf5, $vf4\n" \
    "vmul.xyz $vf5, $vf4, $vf5\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "qmfc2 $2, $vf5\n" \
    "mtc1 $2, %0\n" \
    "vmul.xyz $vf5, $vf4, $vf4\n" \
    "vaddw.x $vf6, $vf0, $vf0w\n" \
    "vadday.x $ACC, $vf5, $vf5y\n" \
    "vmaddz.x $vf5, $vf6, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vaddx.w $vf6, $vf4, $vf0x\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf6, $vf4, $Q\n" \
    "sqc2 $vf6, 0(%1)\n" \
        : "=f"(d) : "r"(v) : "$2", "memory")
#else
#define VU0_LENSQ_NORMALIZE(d, v) \
    do { (d) = Dot3((v), (v)); Vec4_Normalize((v), (v)); } while (0)
#endif

/* |v| in C (0 for none): 1 / rsqrt (inlined) */
static inline float Length3C(const Vec4 *v)
{
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float one;

    if (d == 0.0f)
        return 0.0f;
    one = 1.0f;
    return one / RSQRTF(one, d);
}

/* the push from one sensed thing at rel (unit; d2 its squared distance):
   near, its approach (v = vexpr, dot rel) along rel taken off with nearPush
   and a repel; then less on a narrow node; farther, the approach over
   distance with farPush; found set when it counts (a macro over the
   caller's vectors, for the plants and the racers) */
#define VehicleAI_Repel(self, push, v, vexpr, rel, d2, near2, far2, nearPush, farPush, found) \
    { \
    if ((d2) < (near2)) { \
        (found) = 1; \
        (v) = (vexpr); \
        rk = Dot3(&(v), &(rel)); \
        if (rk > 0.0f) \
            Vec4_SubFrom(&(push), Vec4Scaled(Vec4Scaled((rel), rk), (nearPush))); \
        Vec4_SubFrom(&(push), Vec4Scaled((rel), (self)->repel)); \
        if ((self)->lookPos.node != NULL && ((self)->lookPos.node->field_4 & TNODE_NARROW)) { \
            (push).x *= 0.8f; \
            (push).y *= 0.8f; \
            (push).z *= 0.8f; \
        } \
    } else if ((d2) <= (far2)) { \
        (found) = 1; \
        (v) = (vexpr); \
        rk = Dot3(&(v), &(rel)); \
        if (rk > 0.0f) { \
            float inv_; \
 \
            (d2) = (d2) + 1.0f; \
            inv_ = 1.0f / (d2); \
 \
            Vec4_SubFrom(&(push), Vec4ScaledR(Vec4Scaled(Vec4Scaled((rel), rk), (farPush)), inv_)); \
        } \
    } \
    }

/* a direction bent 1% off the way (one 45 degrees ahead or less) (a macro) */
#define Bend(rel, dir, c) \
    { \
    if ((c) > 0.707f) { \
        Vec4_SubFrom(&(rel), Vec4Scaled((dir), (c) * 0.01f)); \
        Vec4_Normalize(&(rel), &(rel)); \
    } \
    }

/* a CollisionHit's vectors constructed (inlined: new CollisionHit) */
static inline CollisionHit *CollisionHit_Ctor(CollisionHit *hit)
{
    Vec4 *q = &hit->field_00;

    do {
        VU0_SET_DEFAULT(q);
        q++;
    } while (q < &hit->field_00 + 2);
    Vec4_Default(&hit->normal);
    Vec4_Default(&hit->point);
    Vec4_Default(&hit->field_40);
    Vec4_Default(&hit->field_50);
    Vec4_Default(&hit->field_60);
    return hit;
}

#define SENSE_RAYS ((RaysCollision *)self->rays)
#define SENSE_HIT ((CollisionHit *)SENSE_RAYS->base.hit)

static u8 s_collType = 0xff;                    /* (small data) Sense: "CollisionObject" */
static u8 s_plantType = 0xff;                   /* (small data) Sense's "Vegetation" */

/* 0x00252080 (5676 B) what lies ahead of pos (moving at vel), the way
   pushed off it into out: off the track a fan of rays (45 degrees about
   the way, rayLength long) against the collision objects found nearby
   (not the ignored, nor quads and riders unless physics bodies; none on
   the track's surface) and the vegetation; the other racers (rammed when
   aggressive and a player's, else avoided); with VAIF_STAY_ON_TRACK, back
   from the border when the probe ahead leaves the track. 1 when something
   counted */
int VehicleAI_Sense(VehicleAI *self, float unused, const Vec4 *pos, s32 count,
                    CollisionObject **ignore, const Vec4 *vel, Vec4 *out)
{
    s32 skip;
    s32 *hits;
    CollisionObject *o;
    EcoInstance *plant;
    void *p;
    RaceRecord *r;
    Vec4 *pts;
    s32 i;
    s32 n;
    CollisionHit *hit;
    CollisionObject **end;
    s32 found = 0;
    CollisionObject **ig;
    Vec4 vv;

    VEC4_COPY_SQ(&vv, vel);
    Vec4 v;
    Vec4 push;
    Vec4 rel;

    VU0_SET_DEFAULT(&v);
    VU0_SET_DEFAULT(&push);
    VU0_SET_DEFAULT(&rel);
    Vec4 half;

    VEC4_SET(&half, self->rayLength, self->rayLength, self->rayLength, 1.0f);
    NodeSearch ns;

    NodeSearch_Init(&ns);
    Vec4 lo;
    Vec4 hi;

    VU0_SET_DEFAULT(&lo);
    VU0_SET_DEFAULT(&hi);
    u32 mask = g_collVehicle | g_collRider;
    Vec4 dir;
    Vec4 rpos;
    Vec4 rvel;
    Vec4 x190;
    Vec4 x1a0;

    VU0_SET_DEFAULT(&dir);
    VU0_SET_DEFAULT(&rpos);
    VU0_SET_DEFAULT(&rvel);
    VU0_SET_DEFAULT(&x190);
    VU0_SET_DEFAULT(&x1a0);
    float d2;
    float f;
    float c;
    float len;
    float dc;
    float rk;
    float s;

    (void)unused;
    (void)half;
    Vec4_Normalize(&dir, &vv);
    push = vv;
    if (out != NULL) {
        VEC4_SET(out, 0.0f, 0.0f, 0.0f, 1.0f);
    }

    /* the rays, made once */
    if (self->rays == NULL) {
        p = Mem_New(0x120, kFile, 1133);
        if (p != NULL)
            p = (__typeof__(p))DynamicRayCollisionObject_ctor((CollisionObject *)p, 1);
        self->rays = (__typeof__(self->rays))p;
        DynamicRayCollisionObject_SetFlags(self->rays, 2);
        SENSE_RAYS->count = self->rayCount;
        n = self->rayCount;
        SENSE_RAYS->dirs = (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, 1137),
                                                         (void *)Vec4_ctor, NULL, 0x10, n);
        n = self->rayCount;
        SENSE_RAYS->localDirs = (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, 1138),
                                                              (void *)Vec4_ctor, NULL, 0x10, n);
        n = self->rayCount;
        SENSE_RAYS->origins = (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, 1139),
                                                            (void *)Vec4_ctor, NULL, 0x10, n);
        n = self->rayCount;
        SENSE_RAYS->localOrigins = (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, 1140),
                                                                 (void *)Vec4_ctor, NULL, 0x10, n);
        SENSE_RAYS->lengths = (float *)Mem_Alloc(self->rayCount << 2, kFile, 1141);
        SENSE_RAYS->radius = self->rayLength;
        hit = (CollisionHit *)Mem_New(0xa0, kFile, 1147);
        if (hit != NULL)
            hit = CollisionHit_Ctor(hit);
        SENSE_RAYS->base.hit = hit;
        SENSE_HIT->rayCount = self->rayCount;
        SENSE_HIT->field_88 = NULL;
        SENSE_HIT->hits = (s32 *)Mem_Alloc(self->rayCount << 2, kFile, 1155);
        SENSE_HIT->dists = (float *)Mem_Alloc(self->rayCount << 2, kFile, 1156);
        SENSE_HIT->field_94 = (u16 *)Mem_Alloc(self->rayCount << 1, kFile, 1157);
        SENSE_HIT->segs = NULL;
        n = self->rayCount;
        SENSE_HIT->normals = (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, 1159),
                                                           (void *)Vec4_ctor, NULL, 0x10, n);
        n = self->rayCount;
        SENSE_HIT->points = (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, 1160),
                                                          (void *)Vec4_ctor, NULL, 0x10, n);
    }

    /* off the track: the obstacles */
    if (self->record->onTrack == 0) {
        SENSE_RAYS->center = *pos;
        for (i = 0; i < self->rayCount; i++) {
            f = ((((float)i - (float)self->rayCount * 0.5f) + 0.5f) * 0.7853982f) /
                (float)self->rayCount;
            c = FastCos(f);
            s = FastSin(f);
            SENSE_RAYS->dirs[i].x = dir.x * c + dir.z * s;
            SENSE_RAYS->dirs[i].z = dir.z * c - dir.x * s;
            SENSE_RAYS->dirs[i].y = dir.y;
            Vec4_Normalize(&SENSE_RAYS->dirs[i], &SENSE_RAYS->dirs[i]);
            SENSE_RAYS->origins[i] = *pos;
            SENSE_RAYS->origins[i].y += self->rayHeight;
            SENSE_RAYS->lengths[i] = self->rayLength;
        }
        memset(SENSE_HIT->dists, 0, self->rayCount << 2);
        memset(SENSE_HIT->points, 0, self->rayCount << 4);
        memset(SENSE_HIT->normals, 0, self->rayCount << 4);
        memcpy(self->rayDirs, SENSE_RAYS->dirs, self->rayCount << 4);
        memset(self->rayHits, 0, self->rayCount << 2);
        if (s_collType == 0xff)
            s_collType = TypeRegistry_GetId(g_typeRegistry, "CollisionObject");
        if (s_plantType == 0xff)
            s_plantType = TypeRegistry_GetId(g_typeRegistry, "Vegetation");
        end = ignore + count;
        if (self->placement != NULL) {
            Search_Update(self->placement, &self->search, &self->pos, &self->searchHalf, 50.0f);
            NodeSearch_Begin(&ns, self->placement, 1, &self->pos, &self->searchHalf, &lo, &hi, 0);
            while ((o = (CollisionObject *)NodeSearch_Next(&ns)) != NULL) {
                if (o->search.field_2 == s_collType) {
                    skip = 0;
                    if (!(o->node.flags & GOFLAG_ACTIVE))
                        skip = 1;
                    for (ig = ignore; ig < end && !skip; ig++) {
                        if (o == *ig)
                            skip = 1;
                    }
                    if (!skip && (o->field_80 & mask) && !(o->field_80 & g_collPhysicsBody))
                        skip = 1;
                    if (skip || (self->flags & VAIF_ON_TRACK) ||
                        !CollisionObject_RaysHit(self->rays, o,
                                                 (CollisionHit *)self->rays->hit))
                        continue;
                    hit = SENSE_HIT;
                    hits = hit->hits;
                    pts = hit->points;
                    for (i = 0; i < self->rayCount; hits++, pts++, i++) {
                        if (*hits == 0)
                            continue;
                        f = (100.0f - Dot3R(Vec4Diff(*pts, *pos), SENSE_RAYS->dirs[i])) * 0.01f;
                        if (f < 0.0f)
                            f = 0.0f;
                        dc = Dot3(&push, &SENSE_RAYS->dirs[i]);
                        Vec4_SubFrom(&push, Vec4Scaled(Vec4Scaled(SENSE_RAYS->dirs[i], dc), f));
                    }
                    found = 1;
                } else if (!(self->flags & (VAIF_ON_TRACK | 0x40)) &&    /* 0x40: never set */
                           o->search.field_2 == s_plantType) {
                    plant = (EcoInstance *)o;
                    EcoInstance_ShapeCount(plant);
                    rel.x = (float)plant->pos[0] * g_ecoSystem->posScale - pos->x;
                    rel.z = (float)plant->pos[2] * g_ecoSystem->posScale - pos->z;
                    rel.y = 0.0f;
                    VU0_LENSQ_NORMALIZE(d2, &rel);
                    f = Dot3(&rel, &dir);
                    Bend(rel, dir, f);
                    VehicleAI_Repel(self, push, v, push, rel, d2, self->plantNear2, self->plantFar2,
                                    self->plantPush, self->plantPushFar, found);
                }
            }
            NodeSearch_End(&ns);
        }
    }

    /* the other racers */
    if (self->status != NULL) {
        for (r = self->status->records; r != NULL; r = r->next) {
            if (r == self->record || r->link == NULL)
                continue;
            rpos = r->pos;
            rvel = r->velocity;
            rel = Vec4Diff(rpos, *pos);
            VU0_LENSQ_NORMALIZE(d2, &rel);
            f = Dot3(&rel, &dir);
            Bend(rel, dir, f);
            if (!(self->flags & VAIF_RAM_PLAYERS) || !(r->flags & RECF_PLAYER)) {
                VehicleAI_Repel(self, push, v, Vec4Diff(push, rvel), rel, d2, self->racerNear2,
                                self->racerFar2, self->racerPush, self->racerPushFar, found);
            } else if (f < 0.5f && d2 <= self->racerFar2 && Dot3(&dir, &r->heading) >= 0.0f) {
                /* a player alongside going the same way: steered into */
                len = Length3C(&push);
                push = Vec4Sum(Vec4Scaled(push, 0.8f), Vec4Scaled(rel, len * 0.2f));
                found = 1;
            }
        }
    }

    /* the track's border ahead */
    if ((self->flags & VAIF_STAY_ON_TRACK) && self->track != NULL) {
        TrackPos tp;

        v = Vec4Sum(*pos, Vec4Scaled(dir, self->borderProbe));
        if (Track_NearestOnSegment(self->track, NULL, &v, self->lookPos.segment, &tp, NULL, 0) &&
            tp.node != NULL && tp.node->next != NULL && tp.node->next->next != NULL &&
            !Track_InsideCell(self->track, *(const TrackPoint *)&v, tp.node, tp.node->next) &&
            !Track_InsideCell(self->track, *(const TrackPoint *)&v, tp.node->next, tp.node->next->next)) {
            Track_Direction(self->track, self->record->place.node, &v);
            rk = push.x * v.z - push.z * v.x;
            if (rk > 0.0f)
                Vec4_SubFrom(&push, Vec4Scaled(Vec4Scaled(v, rk), self->borderPush));
        }
    }
    if (out != NULL)
        *out = push;
    return found;
}

/* 0x002536b0 (280 B) the speed wanted (*speed) held back when ahead of the
   first player: past leadMax down to its floor (the player's speed, at
   least minSpeed) x leadSpeed, or leadSlow of itself; past leadMin a
   cap growing with the lead. 0 without speed */
int VehicleAI_LimitSpeed(VehicleAI *self, float *speed)
{
    RaceRecord *pl;
    float floor;
    float slowed;
    float want;
    float lead;
    float slow;

    if (speed == NULL)
        return 0;
    if (self->status != NULL && (pl = self->status->current) != NULL) {
        floor = pl->speed;
        if (floor < self->minSpeed)
            floor = self->minSpeed;
        want = *speed;
        lead = self->record->progress - pl->progress;
        slowed = floor * self->leadSpeed;
        slow = want * self->leadSlow;
        if (lead > 0.0f) {
            if (lead > self->leadMax) {
                if (want > slowed) {
                    if (slowed > slow)
                        *speed = slowed;
                    else
                        *speed = slow;
                }
            } else if (lead > self->leadMin) {
                floor += lead * ((floor + 5.0f) * (self->leadSpeed - 1.0f)) / self->leadMax + 5.0f;
                if (want > floor)
                    *speed = floor;
            }
        }
    }
    return 1;
}

/* 0x002537d0 (12 B) the place followed found again (the quad's reset) */
int VehicleAI_Refind(VehicleAI *self)
{
    self->lookPos.segment = NULL;
    return 1;
}

static inline void AI_DebugColor(s32 c)
{
    (void)c;
}

/* the steering line's end (inlined) */
static inline void VehicleAI_SteerEnd(VehicleAI *self, Vec4 *b)
{
    float s;

    s = SQRTF(1.0f - self->controls.x * self->controls.x);
    b->x = self->pos.x + 10.0f * (self->controls.x * self->heading.z + self->heading.x * s);
    s = SQRTF(1.0f - self->controls.x * self->controls.x);
    b->z = self->pos.z + 10.0f * (self->heading.z * s - self->controls.x * self->heading.x);
}

/* 0x002537e0 (580 B) vtable slot 29 (through the thunk 0x253cd0): with
   VAIF_DEBUG the heading, the target, the gas or brake and the steering
   as lines 10 ft up - their drawing compiled out (as the original); then
   the children's */
int VehicleAI_Render3D(VehicleAI *self)
{
    Vec4 a;
    Vec4 b;

    Vec4_Default(&a);
    Vec4_Default(&b);
    if (self->flags & VAIF_DEBUG) {
        a = Vec4Sum(self->pos, Vec4Scaled(self->heading, 10.0f));
        a.y += 10.0f;
        b = self->target;
        b.y += 10.0f;
        if (self->gas > 0.0f && self->brake == 0.0f)
            AI_DebugColor(1);
        else if (self->gas == 0.0f && self->brake > 0.0f)
            AI_DebugColor(2);
        else if (self->gas <= 0.0f)
            AI_DebugColor(3);
        a = self->pos;
        a.y += 5.0f;
        b = self->pos;
        b.y += 20.0f;
        a = self->pos;
        a.y += 5.0f;
        VehicleAI_SteerEnd(self, &b);
        b.y = 5.0f + self->pos.y;
        if (FABSF(self->controls.x) < 1.0f)
            AI_DebugColor(4);
    }
    return GameObject_Render3D(&self->go);
}

/* 0x00253a30 (668 B) the controls eased: each moves at most controlRate a
   second toward the wanted, and by controlFine x controlStep when within
   controlFine. 1 */
int VehicleAI_Smooth(VehicleAI *self, float dt)
{
    Vec4 d;
    Vec4 r;

    VU0_SET_DEFAULT(&d);
    r = Vec4Scaled(self->controlRate, dt);
    d = Vec4Diff(self->controls, self->smoothed);
    if (d.x >= 0.0f) {
        if (d.x < self->controlFine.x)
            d.x = self->controlFine.x * self->controlStep.x;
        else if (d.x > r.x)
            d.x = r.x;
    } else if (d.x > -self->controlFine.x) {
        d.x = -self->controlFine.x * self->controlStep.x;
    } else if (d.x < -r.x) {
        d.x = -r.x;
    }
    if (d.y >= 0.0f) {
        if (d.y < self->controlFine.y)
            d.y = self->controlFine.y * self->controlStep.y;
        else if (d.y > r.y)
            d.y = r.y;
    } else if (d.y > -self->controlFine.y) {
        d.y = -self->controlFine.y * self->controlStep.y;
    } else if (d.y < -r.y) {
        d.y = -r.y;
    }
    if (d.z >= 0.0f) {
        if (d.z < self->controlFine.z)
            d.z = self->controlFine.z * self->controlStep.z;
        else if (d.z > r.z)
            d.z = r.z;
    } else if (d.z > -self->controlFine.z) {
        d.z = -self->controlFine.z * self->controlStep.z;
    } else if (d.z < -r.z) {
        d.z = -r.z;
    }
    self->smoothed.x += d.x;
    self->smoothed.y += d.y;
    self->smoothed.z += d.z;
    self->controls = self->smoothed;
    return 1;
}

/* 0x00253cd0 (8 B) */
int VehicleAI_Render3DThunk(GameObject *go)
{
    return VehicleAI_Render3D((VehicleAI *)((u8 *)go - 8));
}

/* 0x00253ce0 (8 B) */
int VehicleAI_TickThunk(GameObject *go, float dt)
{
    return VehicleAI_Tick((VehicleAI *)((u8 *)go - 8), dt);
}

/* 0x00253cf0 (8 B) */
VehicleAI *VehicleAI_dtorThunk(GameObject *go, short flag)
{
    return VehicleAI_dtor((VehicleAI *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042fd10 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042fd28 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042fd38 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0042fd58 */
static const void *VehicleAIClass_typeinfo_bases[] = {       /* 0x0042fd60 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *VehicleAIClass_typeinfo[2] = { "VehicleAIClass", VehicleAIClass_typeinfo_bases };      /* 0x0042fd80 */
static const void *VehicleAIInterface_typeinfo[2] = { "VehicleAIInterface", 0 };  /* 0x0042fda8 */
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
int VehicleAIInterface_0(void *);
int VehicleAIInterface_1(void *);
int VehicleAIInterface_2(void *);
int VehicleAIInterface_3(void *);
int VehicleAIInterface_4(void *);
int VehicleAIInterface_5(void *);
int VehicleAIInterface_6(void *);
int VehicleAIInterface_7(void *);
void *VehicleAIClass_vtable_8[] = {           /* 0x00459548 */
    (void *)VehicleAIClass_typeinfo, (void *)-8, (void *)VehicleAI_dtorThunk, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)VehicleAI_TickThunk, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)VehicleAI_Render3DThunk,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)VehicleAI_dtor, (void *)VehicleAI_Tick,
    (void *)VehicleAI_Render3D,
};
void *VehicleAIInterface_vtable[] = {         /* 0x004595d0 */
    (void *)VehicleAIInterface_typeinfo, 0, (void *)VehicleAIInterface_0, (void *)VehicleAIInterface_1,
    (void *)VehicleAIInterface_2, (void *)VehicleAIInterface_3, (void *)VehicleAIInterface_4,
    (void *)VehicleAIInterface_5, (void *)VehicleAIInterface_6, (void *)VehicleAIInterface_7,
    (void *)VehicleAIInterface_Preload,
};

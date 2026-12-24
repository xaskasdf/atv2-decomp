/* QuadzillaFirstPersonArms.cpp - curated reconstruction of TU
 * "QuadzillaFirstPersonArms.cpp" (0x313090-0x31409f, its name at
 * 0x43d830): the rider's arms in the first-person view (see
 * curated/first_person_arms.h) - QuadzillaFirstPersonArm (Character)
 * loads one, keeps it on the quad's model at the shoulder's offset and
 * turns it with the steering; the left arm adds the clutch lever, the
 * right the throttle and the brake lever; each hand is brought to its
 * grip by a two-bone IK chain. Nine GameObject thunks close the TU.
 * PSXLoadingIcon.cpp ends before it; QuadzillaUINetworkManager.cpp
 * follows at 0x3140a0.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/first_person_arms.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/ik_chain.h"          /* IKChain */
#include "curated/quadzilla_vehicle.h"  /* QuadzillaVehicle: the shoulders, the steering */
#include "curated/renderable_object.h"  /* RenderableObject */
#include "curated/psx_render.h"         /* Mem_*, ShaderAnimCallback */
#include "curated/v4.h"

extern void  SoultreeObject_SetMatrix(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00164c00 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetLocal(SoultreeObject *self, Vec4 *m);            /* 0x00165ca0 */
extern void  SoultreeObject_GetMatrixIn(SoultreeNode *self, SoultreeNode *space, Vec4 *m); /* 0x00165cd0 */
extern void  SoultreeObject_SetPosition(SoultreeObject *self, const Vec4 *p);   /* 0x00165800 */
extern void  SoultreeObject_Rotate(SoultreeNode *self, const Vec4 *axis, float angle); /* 0x00165fc0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_UpdateSearch(SoultreeObject *self);                 /* 0x00168120 */
extern int   QuadzillaRider_MaterialCallback(void *arg, struct ShaderAnim *anim); /* 0x002d5d00 */

static const char kFile[] = "QuadzillaFirstPersonArms.cpp";

#define FPARM_VTABLE            (QuadzillaFirstPersonArm_vtable)
#define FPARM_GO_VTABLE         (QuadzillaFirstPersonArm_vtable_2a8)
#define FPARM_LEFT_VTABLE       (QuadzillaFirstPersonLeftArm_vtable)
#define FPARM_LEFT_GO_VTABLE    (QuadzillaFirstPersonLeftArm_vtable_2b8)
#define FPARM_RIGHT_VTABLE      (QuadzillaFirstPersonRightArm_vtable)
#define FPARM_RIGHT_GO_VTABLE   (QuadzillaFirstPersonRightArm_vtable_2c0)
#define QUARTER_PI              0.7853982f
#define MIN(a, b)               FMIN(a, b)                          /* min.s */
#define MAX(a, b)               FMAX(a, b)                          /* max.s */
#define ARM(o)                  ((QuadzillaFirstPersonArm *)(o))
#define VCALL(o, slot, T)       VIRTUAL_CALL(ARM(o), vptr, (slot), T)
#define GO_DELTA(go)            (*(s32 *)((u8 *)(go) + 0x30))   /* the vbase's distance */
#define RIDER_VEHICLE(r)        (*(QuadzillaVehicle **)((u8 *)(r) + 0x238))
#define SCENE_SPACE(s)          (**(void ***)((u8 *)(s) + 0x4c8))

/* the vector header (static initializer 0x00450870) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7db0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7dc0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7dd0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7de0 */

/* the virtual base's vptr and distance set (inlined in each ctor and dtor) */
static inline void Arm_SetBase(QuadzillaFirstPersonArm *self, void **vt, void **goVt, s32 goOffset)
{
    self->vptr = vt;
    self->vbase->vptr = goVt;
    { QuadzillaFirstPersonArm *s_ = self; GameObject *vb_ = s_->vbase; GO_DELTA(vb_) = (s32)(((u8 *)s_ + goOffset) - (u8 *)vb_); }
}

/* -v, w 1 (inlined) */
static inline Vec4 Negated(const Vec4 *v)
{
    Vec4 r;

    r.x = -v->x;
    r.y = -v->y;
    r.z = -v->z;
    r.w = 1.0f;
    return r;
}

/* 0x00313090 (352 B) the upper arm's matrix identity, the rest cleared */
QuadzillaFirstPersonArm *QuadzillaFirstPersonArm_ctor(QuadzillaFirstPersonArm *volatile self,
                                                      s32 inCharge, int active)
{
    if ((short)inCharge) {
        { QuadzillaFirstPersonArm * s_ = self; s_->vbase = &s_->go; }
        GameObject_ctor(&self->go, 1);
    }
    Character_ctor((Character *)self, 0, active);
    Arm_SetBase(self, FPARM_VTABLE, FPARM_GO_VTABLE, 0x2a8);
    self->vehicle = NULL;
    self->rider = NULL;
    self->hand = NULL;
    self->forearm = NULL;
    self->upperArm = NULL;
    self->grip = NULL;
    {
        Vec4 m[4];

        {
            Vec4 t[4];

            VU0_IDENTITY(t);
            VU0_MATASSIGN(m, t);
        }
        VU0_MATCOPY(self->rest, m);
    }
    self->ik = NULL;
    self->turn = NULL;
    self->lean = NULL;
    self->shoulder = 0.0f;
    return self;
}

/* 0x003131f0 (172 B) vtable slot 0 (GameObject slot 0: thunk 0x314030):
   the IK chain; flag non-zero: the GameObject too (above 0: deleted) */
QuadzillaFirstPersonArm *QuadzillaFirstPersonArm_dtor(QuadzillaFirstPersonArm *self, short flag)
{
    if (self != NULL) {
        Arm_SetBase(self, FPARM_VTABLE, FPARM_GO_VTABLE, 0x2a8);
        if (self->ik != NULL)
            Mem_Delete(self->ik);
        Character_dtor((Character *)self, 0);
        if (flag)
            GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003132a0 (192 B) the arm of rider (its quad noted, lean followed)
   from mcf, its model put into the scene's space (its tree bounds
   rebuilt); the GameObject, NULL when it does not load */
GameObject *QuadzillaFirstPersonArm_Init(QuadzillaFirstPersonArm *self, const char *mcf,
                                         void *rider, void *scene, float *lean)
{
    self->rider = rider;
    self->vehicle = RIDER_VEHICLE(self->rider);
    self->lean = lean;
    if (Character_Load((Character *)self, mcf, NULL, 1, 1, 1) == NULL)
        return NULL;
    BIT_OF(self->model->flags150, 0, 3) = 1;
    SoultreeObject_InsertInSpace(self->model, SCENE_SPACE(scene), 2);
    VCALL(self, FPARM_SLOT_LOADED, void (*)(QuadzillaFirstPersonArm *))(self);
    {
        GameObject *g = (GameObject *)self;

        if (self != NULL)
            g = self->vbase;
        return g;
    }
}

/* 0x00313360 (8 B) vtable slot 1 */
void QuadzillaFirstPersonArm_Loaded(QuadzillaFirstPersonArm *self)
{
    (void)self;
}

/* 0x00313370 (76 B) the model's animated materials keyed and driven by
   the rider's callback with its quad */
void QuadzillaFirstPersonArm_HookMaterials(QuadzillaFirstPersonArm *self)
{
    RenderableObject_RegisterAnimVariants((RenderableObject *)self->model, -1);
    RenderableObject_SetAnimCallback((RenderableObject *)self->model,
                                     QuadzillaRider_MaterialCallback,
                                     RIDER_VEHICLE(self->rider), -1);
}

/* 0x003133c0 (8 B) vtable slot 2 */
int QuadzillaFirstPersonArm_BuildIK(QuadzillaFirstPersonArm *self)
{
    (void)self;
    return 1;
}

/* 0x003133d0 (16 B) vtable slot 3, GameObject slot 16 (thunks 0x314010,
   0x314040, 0x314070) */
int QuadzillaFirstPersonArm_Render3D(QuadzillaFirstPersonArm *self)
{
    return GameObject_Render3D(self->vbase);
}

/* 0x003133e0 (16 B) vtable slot 4, GameObject slot 12 (thunks 0x314020,
   0x314050, 0x314080) */
int QuadzillaFirstPersonArm_Tick(QuadzillaFirstPersonArm *self, float dt)
{
    return GameObject_Tick(self->vbase, dt);
}

/* 0x003133f0 (192 B) */
QuadzillaFirstPersonLeftArm *QuadzillaFirstPersonLeftArm_ctor(QuadzillaFirstPersonLeftArm *volatile self,
                                                              short inCharge, int active)
{
    if (inCharge != 0) {
        { QuadzillaFirstPersonLeftArm * s_ = self; s_->vbase = &s_->go; }
        GameObject_ctor(&self->go, 1);
    }
    QuadzillaFirstPersonArm_ctor(ARM(self), 0, active);
    Arm_SetBase(ARM(self), FPARM_LEFT_VTABLE, FPARM_LEFT_GO_VTABLE, 0x2b8);
    self->clutch = NULL;
    self->clutchMask = NULL;
    self->clutchPos = 0.0f;
    self->field_2b4 = 0;
    return self;
}

/* 0x003134b0 (176 B) vtable slot 0 (GameObject slot 0: thunk 0x314060):
   the clutch's bones */
QuadzillaFirstPersonLeftArm *QuadzillaFirstPersonLeftArm_dtor(QuadzillaFirstPersonLeftArm *self,
                                                              short flag)
{
    if (self != NULL) {
        Arm_SetBase(ARM(self), FPARM_LEFT_VTABLE, FPARM_LEFT_GO_VTABLE, 0x2b8);
        if (self->clutchMask != NULL)
            Mem_Free(self->clutchMask, kFile, 130);
        QuadzillaFirstPersonArm_dtor(ARM(self), 0);
        if (flag)
            GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00313560 (272 B) the left arm (loaded or not): "LeftHand", its
   forearm and upper arm (that one's matrix kept), the IK chain, the
   clutch's bones ("LeftLever", "LeftFingers") and motions ("ClutchL",
   "TurnL") */
GameObject *QuadzillaFirstPersonLeftArm_Init(QuadzillaFirstPersonLeftArm *self, const char *mcf,
                                             void *rider, void *scene, float *lean)
{
    QuadzillaFirstPersonArm_Init(ARM(self), mcf, rider, scene, lean);
    self->hand = SoultreeObject_FindByName(self->model, "LeftHand");
    self->forearm = self->hand->parent;
    self->upperArm = self->forearm->parent;
    SoultreeObject_GetLocal(self->upperArm, self->rest);
    VCALL(self, FPARM_SLOT_BUILD_IK, int (*)(QuadzillaFirstPersonArm *))(ARM(self));
    Character_MakeMask((Character *)self, &self->clutchMask, 1);
    Character_SetMaskBone((Character *)self, self->clutchMask, "LeftLever", 0);
    Character_SetMaskBone((Character *)self, self->clutchMask, "LeftFingers", 0);
    self->clutch = Character_AddMotion((Character *)self,
                                       MotionLibrary_Find(g_motionLibrary, "ClutchL", 1));
    self->turn = Character_AddMotion((Character *)self,
                                     MotionLibrary_Find(g_motionLibrary, "TurnL", 1));
    return (self != NULL) ? self->vbase : (GameObject *)self;
}

/* 0x00313670 (8 B) vtable slot 1 */
void QuadzillaFirstPersonLeftArm_Loaded(QuadzillaFirstPersonLeftArm *self)
{
    (void)self;
}

/* 0x00313680 (124 B) vtable slot 2: the pose saved back, the chain from
   the upper arm to the hand (bending about y) */
int QuadzillaFirstPersonLeftArm_BuildIK(QuadzillaFirstPersonLeftArm *self)
{
    struct IKChain *ik;

    Character_ResetPose((Character *)self);
    if (self->hand != NULL) {
        ik = (struct IKChain *)Mem_New(0x60, kFile, 174);
        if (ik != NULL)
            ik = IKChain_ctor(ik, self->upperArm, self->forearm, self->hand, &s_axisY);
        self->ik = ik;
    }
    return QuadzillaFirstPersonArm_BuildIK(ARM(self));
}

/* the arm where its shoulder is on the quad, turned with its steering
   (inlined in both Updates) */
#define Arm_Place(self, shoulder) \
    do { \
    QuadzillaVehicle *v = RIDER_VEHICLE((self)->rider); \
    Vec4 m[4], p, off; \
 \
    SoultreeObject_GetMatrixIn(v->base.base.body->model, NULL, m); \
    SoultreeObject_SetMatrix((self)->model, NULL, m); \
    VU0_SET_DEFAULT(&p); \
    SoultreeObject_GetPositionIn((self)->model, NULL, &p); \
    SoultreeObject_DirToWorld(&off, (self)->model, (shoulder)); \
    p.x += off.x; \
    p.y += off.y; \
    p.z += off.z; \
    SoultreeObject_SetPosition((self)->model, &p); \
    Character_PoseAt((Character *)(self), (self)->turn, 0, NULL, NULL, NULL, \
                     RIDER_VEHICLE((self)->rider)->stickX * -0.5f + 0.5f, 0.0f); \
    } while (0)

/* target eased toward at rate a second (inlined three times) */
#define ARM_EASE(pos, target, rate, dt)                                         \
    {                                                                           \
        float d_ = (target) - (pos);                                            \
                                                                                \
        d_ = MAX(d_, -(rate) * (dt));                                           \
        d_ = MIN(d_, (rate) * (dt));                                                     \
        (pos) = (pos) + d_;                                                     \
    }

/* the upper arm turned with the lean about axis, the hand to the quad's
   grip, the model's place in its space (inlined in both Updates) */
static inline void Arm_ReachNeg(QuadzillaFirstPersonArm *self, const char *grip)
{
    float a = MAX(MIN((0.8f - *self->lean) * QUARTER_PI, QUARTER_PI), -QUARTER_PI);
    Vec4 axis;

    VEC4_SET(&axis, -s_axisZ.x, -s_axisZ.y, -s_axisZ.z, 1.0f);
    SoultreeObject_Rotate(self->upperArm, &axis, a - self->shoulder);
    self->shoulder = a;
    self->grip = SoultreeObject_FindByName(RIDER_VEHICLE(self->rider)->character->model, grip);
    IKChain_Reach(self->ik, self->grip);
    SoultreeObject_UpdateSearch(self->model);
}

static inline void Arm_Reach(QuadzillaFirstPersonArm *self, const Vec4 *axis, const char *grip)
{
    float a = MAX(MIN((0.8f - *self->lean) * QUARTER_PI, QUARTER_PI), -QUARTER_PI);

    SoultreeObject_Rotate(self->upperArm, axis, a - self->shoulder);
    self->shoulder = a;
    self->grip = SoultreeObject_FindByName(RIDER_VEHICLE(self->rider)->character->model, grip);
    IKChain_Reach(self->ik, self->grip);
    SoultreeObject_UpdateSearch(self->model);
}

/* 0x00313700 (624 B) on the quad at its left shoulder, turned with the
   steering, the clutch lever pulled toward clutch (5 a second), the hand
   on "IKNullHandL" */
void QuadzillaFirstPersonLeftArm_Update(QuadzillaFirstPersonLeftArm *self, float dt, float clutch)
{
    Arm_Place(ARM(self), &RIDER_VEHICLE(self->rider)->leftShoulder);
    ARM_EASE(self->clutchPos, clutch, 5.0f, dt);
    Character_PoseAt((Character *)self, self->clutch, 0, self->clutchMask, NULL, NULL,
                     self->clutchPos, 0.0f);
    Arm_ReachNeg(ARM(self), "IKNullHandL");
}

/* 0x00313970 (208 B) */
QuadzillaFirstPersonRightArm *QuadzillaFirstPersonRightArm_ctor(QuadzillaFirstPersonRightArm *volatile self,
                                                                short inCharge, int active)
{
    if (inCharge != 0) {
        { QuadzillaFirstPersonRightArm * s_ = self; s_->vbase = &s_->go; }
        GameObject_ctor(&self->go, 1);
    }
    QuadzillaFirstPersonArm_ctor(ARM(self), 0, active);
    Arm_SetBase(ARM(self), FPARM_RIGHT_VTABLE, FPARM_RIGHT_GO_VTABLE, 0x2c0);
    self->throttle = NULL;
    self->throttleMask = NULL;
    self->brake = NULL;
    self->brakeMask = NULL;
    self->throttlePos = 0.0f;
    self->brakePos = 0.0f;
    return self;
}

/* 0x00313a40 (196 B) vtable slot 0 (GameObject slot 0: thunk 0x314090):
   the levers' bones */
QuadzillaFirstPersonRightArm *QuadzillaFirstPersonRightArm_dtor(QuadzillaFirstPersonRightArm *self,
                                                                short flag)
{
    if (self != NULL) {
        Arm_SetBase(ARM(self), FPARM_RIGHT_VTABLE, FPARM_RIGHT_GO_VTABLE, 0x2c0);
        if (self->throttleMask != NULL)
            Mem_Free(self->throttleMask, kFile, 236);
        if (self->brakeMask != NULL)
            Mem_Free(self->brakeMask, kFile, 237);
        QuadzillaFirstPersonArm_dtor(ARM(self), 0);
        if (flag)
            GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00313b10 (384 B) the right arm (loaded or not): "RightHand" and the
   rest as the left's; the throttle's bones ("throttle", "RightThumb"),
   the brake's ("RightLever", "RightFingers"), the motions "BrakeR",
   "ThrottleR" and "TurnR" */
GameObject *QuadzillaFirstPersonRightArm_Init(QuadzillaFirstPersonRightArm *self, const char *mcf,
                                              void *rider, void *scene, float *lean)
{
    QuadzillaFirstPersonArm_Init(ARM(self), mcf, rider, scene, lean);
    self->hand = SoultreeObject_FindByName(self->model, "RightHand");
    self->forearm = self->hand->parent;
    self->upperArm = self->forearm->parent;
    SoultreeObject_GetLocal(self->upperArm, self->rest);
    VCALL(self, FPARM_SLOT_BUILD_IK, int (*)(QuadzillaFirstPersonArm *))(ARM(self));
    Character_MakeMask((Character *)self, &self->throttleMask, 1);
    Character_SetMaskBone((Character *)self, self->throttleMask, "throttle", 0);
    Character_SetMaskBone((Character *)self, self->throttleMask, "RightThumb", 0);
    Character_MakeMask((Character *)self, &self->brakeMask, 1);
    Character_SetMaskBone((Character *)self, self->brakeMask, "RightLever", 0);
    Character_SetMaskBone((Character *)self, self->brakeMask, "RightFingers", 0);
    self->brake = Character_AddMotion((Character *)self,
                                      MotionLibrary_Find(g_motionLibrary, "BrakeR", 1));
    self->throttle = Character_AddMotion((Character *)self,
                                         MotionLibrary_Find(g_motionLibrary, "ThrottleR", 1));
    self->turn = Character_AddMotion((Character *)self,
                                     MotionLibrary_Find(g_motionLibrary, "TurnR", 1));
    return (self != NULL) ? self->vbase : (GameObject *)self;
}

/* 0x00313c90 (8 B) vtable slot 1 */
void QuadzillaFirstPersonRightArm_Loaded(QuadzillaFirstPersonRightArm *self)
{
    (void)self;
}

/* 0x00313ca0 (176 B) vtable slot 2: as the left's, bending about -y */
int QuadzillaFirstPersonRightArm_BuildIK(QuadzillaFirstPersonRightArm *self)
{
    struct IKChain *ik;
    Vec4 pole;

    Character_ResetPose((Character *)self);
    if (self->hand != NULL) {
        ik = (struct IKChain *)Mem_New(0x60, kFile, 286);
        if (ik != NULL) {
            pole.x = -s_axisY.x;
            pole.y = -s_axisY.y;
            pole.z = -s_axisY.z;
            pole.w = 1.0f;
            ik = IKChain_ctor(ik, self->upperArm, self->forearm, self->hand, &pole);
        }
        self->ik = ik;
    }
    return QuadzillaFirstPersonArm_BuildIK(ARM(self));
}

/* 0x00313d50 (704 B) on the quad at its right shoulder, turned with the
   steering, the throttle toward throttle (5 a second) and the brake
   lever toward brake (6), the hand on "IKNullHandR" */
void QuadzillaFirstPersonRightArm_Update(QuadzillaFirstPersonRightArm *self, float dt,
                                         float throttle, float brake)
{
    Arm_Place(ARM(self), &RIDER_VEHICLE(self->rider)->rightShoulder);
    ARM_EASE(self->throttlePos, throttle, 5.0f, dt);
    Character_PoseAt((Character *)self, self->throttle, 0, self->throttleMask, NULL, NULL,
                     self->throttlePos, 0.0f);
    ARM_EASE(self->brakePos, brake, 6.0f, dt);
    Character_PoseAt((Character *)self, self->brake, 0, self->brakeMask, NULL, NULL,
                     self->brakePos, 0.0f);
    Arm_Reach(ARM(self), &s_axisZ, "IKNullHandR");
    (void)s_origin;
    (void)s_axisX;
}

/* 0x00314010 (16 B) GameObject vtable slot 16: this through the virtual
   base's offset */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2a8 */
asm int QuadzillaFirstPersonArm_Render3DThunk(GameObject *go)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -680
    j QuadzillaFirstPersonArm_Render3D
    addu a0, a0, t9
}
#else
int QuadzillaFirstPersonArm_Render3DThunk(GameObject *go)
{
    return QuadzillaFirstPersonArm_Render3D(ARM((u8 *)go - 0x2a8 + GO_DELTA(go)));
}
#endif

/* 0x00314020 (16 B) GameObject vtable slot 12 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2a8 */
asm int QuadzillaFirstPersonArm_TickThunk(GameObject *go, float dt)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -680
    j QuadzillaFirstPersonArm_Tick
    addu a0, a0, t9
}
#else
int QuadzillaFirstPersonArm_TickThunk(GameObject *go, float dt)
{
    return QuadzillaFirstPersonArm_Tick(ARM((u8 *)go - 0x2a8 + GO_DELTA(go)), dt);
}
#endif

/* 0x00314030 (16 B) GameObject vtable slot 0 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2a8 */
asm QuadzillaFirstPersonArm *QuadzillaFirstPersonArm_GameObjectDtor(GameObject *go, short flag)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -680
    j QuadzillaFirstPersonArm_dtor
    addu a0, a0, t9
}
#else
QuadzillaFirstPersonArm *QuadzillaFirstPersonArm_GameObjectDtor(GameObject *go, short flag)
{
    return QuadzillaFirstPersonArm_dtor(ARM((u8 *)go - 0x2a8 + GO_DELTA(go)), flag);
}
#endif

/* 0x00314040 (16 B) GameObject vtable slot 16 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2b8 */
asm int QuadzillaFirstPersonLeftArm_Render3DThunk(GameObject *go)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -696
    j QuadzillaFirstPersonArm_Render3D
    addu a0, a0, t9
}
#else
int QuadzillaFirstPersonLeftArm_Render3DThunk(GameObject *go)
{
    return QuadzillaFirstPersonArm_Render3D(ARM((u8 *)go - 0x2b8 + GO_DELTA(go)));
}
#endif

/* 0x00314050 (16 B) GameObject vtable slot 12 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2b8 */
asm int QuadzillaFirstPersonLeftArm_TickThunk(GameObject *go, float dt)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -696
    j QuadzillaFirstPersonArm_Tick
    addu a0, a0, t9
}
#else
int QuadzillaFirstPersonLeftArm_TickThunk(GameObject *go, float dt)
{
    return QuadzillaFirstPersonArm_Tick(ARM((u8 *)go - 0x2b8 + GO_DELTA(go)), dt);
}
#endif

/* 0x00314060 (16 B) GameObject vtable slot 0 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2b8 */
asm QuadzillaFirstPersonLeftArm *QuadzillaFirstPersonLeftArm_GameObjectDtor(GameObject *go, short flag)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -696
    j QuadzillaFirstPersonLeftArm_dtor
    addu a0, a0, t9
}
#else
QuadzillaFirstPersonLeftArm *QuadzillaFirstPersonLeftArm_GameObjectDtor(GameObject *go, short flag)
{
    return QuadzillaFirstPersonLeftArm_dtor(
        (QuadzillaFirstPersonLeftArm *)((u8 *)go - 0x2b8 + GO_DELTA(go)), flag);
}
#endif

/* 0x00314070 (16 B) GameObject vtable slot 16 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2c0 */
asm int QuadzillaFirstPersonRightArm_Render3DThunk(GameObject *go)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -704
    j QuadzillaFirstPersonArm_Render3D
    addu a0, a0, t9
}
#else
int QuadzillaFirstPersonRightArm_Render3DThunk(GameObject *go)
{
    return QuadzillaFirstPersonArm_Render3D(ARM((u8 *)go - 0x2c0 + GO_DELTA(go)));
}
#endif

/* 0x00314080 (16 B) GameObject vtable slot 12 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2c0 */
asm int QuadzillaFirstPersonRightArm_TickThunk(GameObject *go, float dt)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -704
    j QuadzillaFirstPersonArm_Tick
    addu a0, a0, t9
}
#else
int QuadzillaFirstPersonRightArm_TickThunk(GameObject *go, float dt)
{
    return QuadzillaFirstPersonArm_Tick(ARM((u8 *)go - 0x2c0 + GO_DELTA(go)), dt);
}
#endif

/* 0x00314090 (16 B) GameObject vtable slot 0 */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x2c0 */
asm QuadzillaFirstPersonRightArm *QuadzillaFirstPersonRightArm_GameObjectDtor(GameObject *go,
                                                                          short flag)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -704
    j QuadzillaFirstPersonRightArm_dtor
    addu a0, a0, t9
}
#else
QuadzillaFirstPersonRightArm *QuadzillaFirstPersonRightArm_GameObjectDtor(GameObject *go,
                                                                          short flag)
{
    return QuadzillaFirstPersonRightArm_dtor(
        (QuadzillaFirstPersonRightArm *)((u8 *)go - 0x2c0 + GO_DELTA(go)), flag);
}
#endif

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043d950 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043d968 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043d978 */
static const void *Character_typeinfo_bases[] = {            /* 0x0043d990 */
    (void *)BaseObject_typeinfo, (void *)568, (void *)GameObject_typeinfo, (void *)568, 0, 0,
};
static const void *Character_typeinfo[2] = { "Character", Character_typeinfo_bases };           /* 0x0043d9a8 */
static const void *QuadzillaFirstPersonArm_typeinfo_bases[] = { /* 0x0043d9d0 */
    (void *)BaseObject_typeinfo, (void *)680, (void *)GameObject_typeinfo, (void *)680, (void *)Character_typeinfo, 0, 0, 0,
};
static const void *QuadzillaFirstPersonArm_typeinfo[2] = { "QuadzillaFirstPersonArm", QuadzillaFirstPersonArm_typeinfo_bases }; /* 0x0043d9f0 */
static const void *QuadzillaFirstPersonRightArm_typeinfo_bases[] = { /* 0x0043da00 */
    (void *)BaseObject_typeinfo, (void *)704, (void *)GameObject_typeinfo, (void *)704, (void *)Character_typeinfo, 0, (void *)QuadzillaFirstPersonArm_typeinfo, 0, 0, 0,
};
static const void *QuadzillaFirstPersonRightArm_typeinfo[2] = { "QuadzillaFirstPersonRightArm", QuadzillaFirstPersonRightArm_typeinfo_bases }; /* 0x0043da28 */
static const void *QuadzillaFirstPersonLeftArm_typeinfo_bases[] = { /* 0x0043da50 */
    (void *)BaseObject_typeinfo, (void *)696, (void *)GameObject_typeinfo, (void *)696, (void *)Character_typeinfo, 0, (void *)QuadzillaFirstPersonArm_typeinfo, 0, 0, 0,
};
static const void *QuadzillaFirstPersonLeftArm_typeinfo[2] = { "QuadzillaFirstPersonLeftArm", QuadzillaFirstPersonLeftArm_typeinfo_bases }; /* 0x0043da78 */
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
void *QuadzillaFirstPersonRightArm_vtable[] = { /* 0x0045fae0 */
    (void *)QuadzillaFirstPersonRightArm_typeinfo, 0, (void *)QuadzillaFirstPersonRightArm_dtor,
    (void *)QuadzillaFirstPersonRightArm_Loaded, (void *)QuadzillaFirstPersonRightArm_BuildIK,
    (void *)QuadzillaFirstPersonArm_Render3D, (void *)QuadzillaFirstPersonArm_Tick,
};
void *QuadzillaFirstPersonRightArm_vtable_2c0[] = { /* 0x0045fafc */
    (void *)QuadzillaFirstPersonRightArm_typeinfo, (void *)-704,
    (void *)QuadzillaFirstPersonRightArm_GameObjectDtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaFirstPersonRightArm_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaFirstPersonRightArm_Render3DThunk, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaFirstPersonLeftArm_vtable[] = { /* 0x0045fb70 */
    (void *)QuadzillaFirstPersonLeftArm_typeinfo, 0, (void *)QuadzillaFirstPersonLeftArm_dtor,
    (void *)QuadzillaFirstPersonLeftArm_Loaded, (void *)QuadzillaFirstPersonLeftArm_BuildIK,
    (void *)QuadzillaFirstPersonArm_Render3D, (void *)QuadzillaFirstPersonArm_Tick,
};
void *QuadzillaFirstPersonLeftArm_vtable_2b8[] = { /* 0x0045fb8c */
    (void *)QuadzillaFirstPersonLeftArm_typeinfo, (void *)-696,
    (void *)QuadzillaFirstPersonLeftArm_GameObjectDtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)QuadzillaFirstPersonLeftArm_TickThunk, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)QuadzillaFirstPersonLeftArm_Render3DThunk,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaFirstPersonArm_vtable[] = {    /* 0x0045fc00 */
    (void *)QuadzillaFirstPersonArm_typeinfo, 0, (void *)QuadzillaFirstPersonArm_dtor,
    (void *)QuadzillaFirstPersonArm_Loaded, (void *)QuadzillaFirstPersonArm_BuildIK,
    (void *)QuadzillaFirstPersonArm_Render3D, (void *)QuadzillaFirstPersonArm_Tick,
};
void *QuadzillaFirstPersonArm_vtable_2a8[] = { /* 0x0045fc1c */
    (void *)QuadzillaFirstPersonArm_typeinfo, (void *)-680, (void *)QuadzillaFirstPersonArm_GameObjectDtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaFirstPersonArm_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaFirstPersonArm_Render3DThunk, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

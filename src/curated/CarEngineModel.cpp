/* CarEngineModel.cpp - curated reconstruction of TU "CarEngineModel.cpp"
 * (0x1f55d0-0x1f611f, asserts at 0x428cd0): CarEngineModel (vtable
 * 0x4565e0 : GameObject; curated/quad_vehicle.h), the quad's engine and
 * gearbox: the rpm from the driven tires' spin, the horsepower curve's
 * torque (eased throttle, faded out between two speeds) back to them.
 * QuadzillaCameraController.cpp ends before it; QuadzillaRacers.cpp
 * follows.
 *
 * Checked against the disassembly.
 */
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_*, memcpy */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7310 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7320 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7330 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7340 (not used) */

extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "CarEngineModel.cpp";

#define ENGINE_VTABLE           (CarEngineModel_vtable)
#define ENGINE_SLOT_STEP_ALL    0x3c    /* 13 (this, dt) */
#define RAD_S_TO_RPM            9.549296f
#define HP_TO_LBFT              5252.0f

/* 0x001f55d0 (364 B) */
CarEngineModel *CarEngineModel_ctor(CarEngineModel *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = ENGINE_VTABLE;
    Curve_ctor(&self->curve);
    self->throttle = 0.0f;
    self->smoothThrottle = 0.0f;
    self->boost = 0.0f;
    self->boostPower = 0.0f;
    self->boostSpeed = 0.0f;
    self->field_4c = 1.0f;
    self->lastDir = 1.0f;
    self->rise = 0.02f;
    self->fall = 0.02f;
    self->limitLo = 200.0f;
    self->limitHi = 200.0f;
    self->speed = 0.0f;
    self->rearOnGround = 0;
    self->tireCount = 0;
    self->gear = 1;
    self->curveCount = 0;
    self->rpms = NULL;
    self->horsepower = NULL;
    self->maxRpm = 0.0f;
    self->peakRpm = 0.0f;
    self->minRpm = 0.0f;
    self->gearCount = 0;
    self->ratios = NULL;
    self->finalRatio = 1.0f;
    self->loss = 0.0f;
    self->powerBonus = 0.0f;
    self->speedBonus = 0.0f;
    self->invTires = 0.0f;
    self->wheelSpeed = 0.0f;
    self->field_30 = 0.2f;
    self->driveTorque = 0.0f;
    self->tires = NULL;
    self->field_c8 = 0;
    CarEngineModel_Reset(self);
    return self;
}

/* 0x001f5740 (180 B) GameObject vtable slot 0 */
CarEngineModel *CarEngineModel_dtor(CarEngineModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = ENGINE_VTABLE;
        if (self->rpms != NULL)
            Mem_FreeUntagged(self->rpms);
        if (self->horsepower != NULL)
            Mem_FreeUntagged(self->horsepower);
        if (self->ratios != NULL)
            Mem_FreeUntagged(self->ratios);
        if (self->tires != NULL)
            Mem_Free(self->tires, kFile, 87);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001f5800 (348 B) count points of hp at rpm (copied): the range and
   the rpm of the most power */
void CarEngineModel_SetPowerCurve(CarEngineModel *self, s32 count, const float *hp,
                                  const float *rpm)
{
    float best;
    s32 i;

    if (self->horsepower != NULL)
        Mem_FreeUntagged(self->horsepower);
    if (self->rpms != NULL)
        Mem_FreeUntagged(self->rpms);
    self->curveCount = count;
    self->rpms = (float *)Mem_Alloc(count * 4, kFile, 104);
    self->horsepower = (float *)Mem_Alloc(count * 4, kFile, 105);
    memcpy(self->rpms, rpm, count * 4);
    memcpy(self->horsepower, hp, count * 4);
    self->minRpm = self->rpms[0];
    self->maxRpm = self->rpms[self->curveCount - 1];
    Curve_Set(&self->curve, self->curveCount, self->rpms);
    best = 0.0f;
    for (i = 0; i < self->curveCount; i++) {
        if (self->horsepower[i] >= best) {
            self->peakRpm = self->rpms[i];
            best = self->horsepower[i];
        }
    }
}

/* 0x001f5960 (160 B) the gears' ratios (copied), the final ratio and the
   loss */
void CarEngineModel_SetGears(CarEngineModel *self, float finalRatio, s32 count, float loss,
                             const float *ratios)
{
    if (self->ratios != NULL)
        Mem_FreeUntagged(self->ratios);
    self->gearCount = count;
    self->ratios = (float *)Mem_Alloc(self->gearCount * 4, kFile, 140);
    memcpy(self->ratios, ratios, self->gearCount * 4);
    self->finalRatio = finalRatio;
    self->loss = loss;
}

/* 0x001f5a00 (132 B) another driven tire */
void CarEngineModel_AddTire(CarEngineModel *self, TireModel *tire)
{
    self->tires = (TireModel **)Mem_Realloc(self->tires, (self->tireCount + 1) * 4, kFile, 151);
    self->tires[self->tireCount] = tire;
    self->tireCount++;
    self->invTires = 1.0f / (float)self->tireCount;
}

/* 0x001f5a90 (32 B) first gear, stopped */
void CarEngineModel_Reset(CarEngineModel *self)
{
    self->gear = 1;
    self->gearF = (float)self->gear;
    self->rpm = 0.0f;
}

/* 0x001f5ab0 (80 B) GameObject vtable slot 12: stepped here unless its
   owner steps it */
int CarEngineModel_Tick(CarEngineModel *self, float dt)
{
    if (self->field_c8 == 0)
        VIRTUAL_CALL(self, base.vptr, ENGINE_SLOT_STEP_ALL, int (*)(CarEngineModel *, float))(self, dt);
    return GameObject_Tick(&self->base, dt);
}

/* 0x001f5b00 (64 B) GameObject vtable slot 13 */
int CarEngineModel_StepAll(CarEngineModel *self, float dt)
{
    CarEngineModel_Update(self, dt);
    CarEngineModel_Step(self, dt);
    return 1;
}

/* 0x001f6100 (24 B) a tire's spin summed (inlined at its one use as a
   call) */
void CarEngineModel_AddSpin(CarEngineModel *self, TireModel *tire)
{
    self->wheelSpeed += tire->spinRate;
}

/* x mapped from [lo, hi] onto [k0, k1], clamped to it; 0 for an empty range (inlined) */
static inline float Ramp(float x, float lo, float hi, float k0, float k1)
{
    float k;

    if (hi != lo) {
        k = ((x - lo) * (k1 - k0)) / (hi - lo) + k0;
        if (k1 > k0) {
            if (!(k <= k1))
                k = k1;
            else if (k < k0)
                k = k0;
        } else {
            if (k < k1)
                k = k1;
            else if (!(k <= k0))
                k = k0;
        }
        return k;
    }
    return 0.0f;
}

/* 0x001f5b40 (1452 B) the engine for this frame (dt not used): a braking
   tire puts it in neutral; the rpm from the throttle (neutral) or the
   tires' mean spin through the gear, clamped to the curve; the throttle
   eased (dropped when going from reverse to forward); the torque from the
   curve's horsepower (with the bonuses) faded between the speed limits;
   the box shifted (up past the peak or the top, down at the curve's second
   key, only with the rear on the ground); each tire's torque by its
   surface's traction (reverse at 0.4). 1 */
int CarEngineModel_Update(CarEngineModel *self, float dt)
{
    float hp, power, torque, s, k, drive;
    s32 i;

    (void)dt;
    i = 0;
    if (self->tireCount < 1)
        goto done;
    for (; i < self->tireCount; i++) {
        if (!(0.0f == self->tires[i]->brake))
            self->field_4c = 0.0f;
    }
    if (0.0f == self->field_4c) {
        self->rpm = self->throttle * self->peakRpm;
    } else {
        self->wheelSpeed = 0.0f;
        for (i = 0; i < self->tireCount; i++)
            CarEngineModel_AddSpin(self, self->tires[i]);
        self->wheelSpeed = self->wheelSpeed * self->invTires;
        self->rpm = FABSF(self->finalRatio *
                          ((RAD_S_TO_RPM * self->wheelSpeed) * self->ratios[self->gear - 1]));
    }
    self->rpm = FMAX(self->minRpm, FMIN(self->rpm, self->maxRpm));
    if (0.0f == self->field_4c) {
        self->smoothThrottle = self->throttle;
    } else if (-1.0f == self->lastDir && 1.0f == self->field_4c) {
        self->smoothThrottle = 0.0f;
    } else if (!(self->throttle <= 0.0f)) {
        self->smoothThrottle = self->throttle * self->rise +
                               self->smoothThrottle * (1.0f - self->rise);
    } else {
        self->smoothThrottle = self->throttle * self->fall +
                               self->smoothThrottle * (1.0f - self->fall);
    }
    Curve_Locate(&self->curve, self->rpm);
    power = (self->powerBonus + Curve_Eval(&self->curve, self->horsepower)) + self->boost * self->boostPower;
    if (!(self->rpm <= 0.9f * self->maxRpm))
        power = power - 2.0f * self->powerBonus;
    else
        power = power + self->powerBonus;
    torque = (HP_TO_LBFT * power) / self->rpm;
    s = FMAX(self->smoothThrottle, 0.0f);
    torque = torque * s;
    torque = torque * Ramp(self->speed, (self->limitLo + self->speedBonus) + self->boost * self->boostSpeed,
                           (self->limitHi + self->speedBonus) + self->boost * self->boostSpeed, 1.0f, 0.0f);
    if (-1.0f == self->field_4c || 0.0f == self->field_4c) {
        self->gear = 1;
    } else if (self->rearOnGround != 0 && self->gear < self->gearCount &&
               !(self->rpm < self->peakRpm && self->rpm < self->maxRpm)) {
        self->gear++;
    } else if (self->rearOnGround != 0 && !(self->gear <= 1) && self->rpm <= self->rpms[1]) {
        self->gear--;
    }
    self->gearF = (float)self->gear;
    if (-1.0f == self->field_4c) {
        drive = self->finalRatio * ((0.4f * (-torque * (1.0f - self->loss))) * self->ratios[self->gear - 1]);
    } else {
        drive = self->finalRatio * ((torque * (1.0f - self->loss)) * self->ratios[self->gear - 1]);
    }
    self->driveTorque = drive * self->invTires;
    if (0.0f == self->field_4c)
        self->driveTorque = 0.0f;
    for (i = 0; i < self->tireCount; i++) {
        TireModel *t = self->tires[i];

        t->torque = t->torque + self->driveTorque * QUAD_SURFACES(t->scene)[t->surface].traction;
    }
done:
    self->lastDir = self->field_4c;
    return 1;
}

/* 0x001f60f0 (8 B) */
int CarEngineModel_Step(CarEngineModel *self, float dt)
{
    (void)self;
    (void)dt;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428d08 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00428d20 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00428d30 */
static const void *CarEngineModel_typeinfo_bases[] = {       /* 0x00428d40 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CarEngineModel_typeinfo[2] = { "CarEngineModel", CarEngineModel_typeinfo_bases };      /* 0x00428d58 */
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
void *CarEngineModel_vtable[] = {             /* 0x004565e0 */
    (void *)CarEngineModel_typeinfo, 0, (void *)CarEngineModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)CarEngineModel_Tick, (void *)CarEngineModel_StepAll,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

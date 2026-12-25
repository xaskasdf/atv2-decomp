/* QuadzillaEventNational.cpp - the nationals (0x221190-0x223f7f):
 * NationalRaceEvent, a QuadzillaRaceEvent whose track ("<track>.toy" and
 * the event's file) may have the start's funnel blocks (a trigger raises
 * them), the triple light zones (lit while a player's quad is in them),
 * the leader's lap indicators, the firework triggers and the pre-race
 * fireworks, and the start's drop gate. Its helpers: DropGateAction,
 * TripleZoneLightController, FireworkController, NationalRaceObjectMover.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/quadzilla_event.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/particle_emitter.h"   /* ParticleEmitter, PE_SLOT_* */
#include "curated/renderable_object.h"  /* PSXRenderableObject_ctor, RO_SLOT_LOAD */
#include "curated/bounding_box_tree.h"  /* SoultreeCollisionObject_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_materialTable */
#include "curated/quadzilla_racers.h"
#include "curated/v4.h"

extern void  SoultreeObject_Rotate(SoultreeNode *self, const Vec4 *axis, float angle); /* 0x00165fc0 */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, Vec4Arg p);  /* 0x001657c0 */
extern void  SoultreeObject_SetOrientation(SoultreeObject *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_SetPositionIn(SoultreeNode *self, SoultreeNode *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern "C" int   stricmp(const char *a, const char *b);                             /* 0x0036f6b0 */
extern "C" char *strcat(char *dst, const char *src);                               /* 0x0036f788 */
extern "C" u32   strlen(const char *s);                                             /* 0x0036fb98 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* 0x0036cb20 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern float sqrtf(float x);                                                    /* sqrt.s, VU0 */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "QuadzillaEventNational.cpp";

/* the vector header (static initializer, not yet curated) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a76e0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a76f0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7700 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7710 */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RO_CALL(o, slot, T)     VIRTUAL_CALL_AT(0x168, (slot), T)
#define SOUND_SLOT_PLAY         0x1c    /* 5 (s32) a PSXSound's */
/* a rider's (QuadzillaRider.cpp, not yet curated): the player's own */
#define RIDER_ARMS_HIDDEN(r)    (*(s32 *)(*(u8 **)((u8 *)(r) + 0x24c) + 0xd0))

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline float Vec4_Dot3(const Vec4 *a, const Vec4 *b)
{
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
}

/* a model's materials' animation callback set: "textures\<model's name>"
   less its extension, as a material */
static inline void National_SetModelCallback(RenderableObject *model, ShaderAnimCallback fn,
                                             void *arg)
{
    char name[0x110];
    char *p;
    s32 material;

    strcpy(name, g_texturePath);
    strcat(name, model->node.name);
    for (p = name; *p++ != '\0';)
        ;
    do {
        p--;
    } while (p != name && *p != '.');
    p = (*p == '.') ? p : NULL;
    if (p != NULL)
        memset(p, 0, strlen(p));
    material = NamedTable_FindIndex(g_materialTable, name, 1);
    RenderableObject_RegisterAnimVariants(model, material);
    RenderableObject_SetAnimCallback(model, fn, arg, material);
}

/* National_SetModelCallback over Build's own variables (model, name_, dot,
   material) */
#define National_SetCallback(fn, arg) \
    { \
        strcpy(name_, g_texturePath); \
        strcat(name_, model->node.name); \
        dot = strrchr(name_, '.'); \
        if (dot != NULL) \
            memset(dot, 0, strlen(dot)); \
        material = NamedTable_FindIndex(g_materialTable, name_, 1); \
        RenderableObject_RegisterAnimVariants(model, material); \
        RenderableObject_SetAnimCallback(model, fn, arg, material); \
    }

/* 0x00221190 (112 B) a triple light zone's materials' animation callback
   (arg the controller): both layers at frame 1 while a player is in the
   zone, else 0. 0 */
int TripleZoneLight_AnimCallback(void *arg, struct ShaderAnim *anim)
{
    TripleZoneLightController *self = (TripleZoneLightController *)arg;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (anim->layerFrame[i] == NULL)
            continue;
        if (self->occupied != 0)
            anim->layerFrame[i]->frame = 1.1f;
        else
            anim->layerFrame[i]->frame = 0.0f;
        anim->layerFrame[i]->lastTimeMs = GAME()->base.base.now;
    }
    return 0;
}

/* ---- DropGateAction (vtable 0x457db0 : GameObject, 0x60 B) ---- */

/* 0x00221200 (104 B) 45 degrees about x in 2 s */
DropGateAction *DropGateAction_ctor(DropGateAction *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = DropGateAction_vtable;
    Vec4_Default(&self->axis);
    self->model = NULL;
    self->axis = s_axisX;
    self->angle = 0.78539819f;                  /* pi/4 */
    self->duration = 2.0f;
    self->field_58 = 0;
    self->turned = 0.0f;
    return self;
}

/* 0x00221270 (96 B) */
DropGateAction *DropGateAction_dtor(DropGateAction *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = DropGateAction_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002212d0 (24 B) the gate (model) turned angle (radians) about axis in
   duration seconds */
DropGateAction *DropGateAction_Init(DropGateAction *self, float angle, float duration,
                                    SoultreeNode *model, const Vec4 *axis)
{
    self->model = model;
    self->axis = *axis;
    self->angle = angle;
    self->duration = duration;
    return (DropGateAction *)GameObject_Self(&self->base);
}

/* 0x002212f0 (128 B) vtable slot 12: turned on (off once all the way). 1 */
int DropGateAction_Tick(DropGateAction *self, float dt)
{
    float left;
    float step;

    if (self->angle < self->turned) {
        GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(DropGateAction *))(self);
    } else {
        left = self->angle - self->turned;
        step = FMIN(left, self->angle * (dt / self->duration));
        self->turned = self->turned + step;
        SoultreeObject_Rotate(self->model, &self->axis, step);
    }
    return 1;
}

/* 0x00221370 (56 B) turned back */
void DropGateAction_Reset(DropGateAction *self)
{
    SoultreeObject_Rotate(self->model, &self->axis, -self->turned);
    self->turned = 0.0f;
}

/* ---- TripleZoneLightController (vtable 0x457d30 : GameObject, 0x80 B) ---- */

/* 0x002213b0 (92 B) */
TripleZoneLightController *TripleZoneLightController_ctor(TripleZoneLightController *self,
                                                          int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = TripleZoneLightController_vtable;
    Vec4_Default(&self->center);
    Vec4_Default(&self->dir);
    Vec4_Default(&self->side);
    self->racers = NULL;
    self->halfWidth = 0.0f;
    self->halfLength = 0.0f;
    self->occupied = 0;
    return self;
}

/* 0x00221410 (96 B) */
TripleZoneLightController *TripleZoneLightController_dtor(TripleZoneLightController *self,
                                                          short flag)
{
    if (self != NULL) {
        self->base.vptr = TripleZoneLightController_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00221470 (120 B) the box: its center, its look (normalized) and the
   side (up x look), its half width and length */
TripleZoneLightController *TripleZoneLightController_Init(float width, float length,
                                                          TripleZoneLightController *self,
                                                          struct QuadzillaRacers *racers,
                                                          const Vec4 *center, const Vec4 *look)
{
    self->racers = racers;
    self->center = *center;
    VU0_NORMALIZE(&self->dir, look);
    self->halfWidth = width / 2.0f;
    self->halfLength = length / 2.0f;
    VU0_Cross(&self->side, &s_axisY, &self->dir);
    return (TripleZoneLightController *)GameObject_Self(&self->base);
}

/* 0x002214f0 (380 B) vtable slot 12: occupied while a player's quad (a
   local one online) is within the box */
int TripleZoneLightController_Tick(TripleZoneLightController *self, float dt)
{
    QuadzillaVehicle *quad;
    Vec4 d;
    s32 i;

    self->occupied = 0;
    for (i = 0; i < RACERS_COUNT(self->racers); i++) {
        if (GAME()->settings->network && !GAME()->settings->padUsed[i])
            continue;
        quad = RACERS_VEHICLES(self->racers)[i];
        if (RIDER_ARMS_HIDDEN(quad->rider) == 0)
            continue;
        {
            Vec4 t;
            VEC4_SET(&t, self->center.x - quad->pos.x, self->center.y - quad->pos.y, self->center.z - quad->pos.z, 1.0f);
            d = t;
        }
        if (FABSF(VU0_DOT3(&d, &self->side)) <= self->halfWidth &&
            FABSF(VU0_DOT3(&d, &self->dir)) <= self->halfLength) {
            self->occupied = 1;
            break;
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* ---- FireworkController (vtable 0x457cb0 : GameObject, 0x48 B) ---- */

/* 0x00221670 (76 B) */
FireworkController *FireworkController_ctor(FireworkController *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = FireworkController_vtable;
    self->info = NULL;
    self->timer = 0.0f;
    self->first = 0;
    self->group = -1;
    self->last = 0;
    return self;
}

/* 0x002216c0 (96 B) */
FireworkController *FireworkController_dtor(FireworkController *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = FireworkController_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00221720 (12 B) a firework trigger's, the scene's emitters */
FireworkController *FireworkController_Init(FireworkController *self, FireworkTriggerInfo *info,
                                            ToyList *emitters)
{
    self->info = info;
    self->emitters = emitters;
    return (FireworkController *)GameObject_Self(&self->base);
}

/* 0x00221730 (184 B) vtable slot 12: a group each "TimeBetweenGroups" (the
   one before stopped), off after the last */
int FireworkController_Tick(FireworkController *self, float dt)
{
    if (self->timer < dt) {
        if (self->group != self->first)
            FireworkController_StopGroup(self, self->group - 1);
        if (!(self->group > self->last))
        {
            FireworkController_StartGroup(self, self->group++);
            self->timer = self->info->groupDelay;
        }
    else
        {
            self->group = -1;
            GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(FireworkController *))(self);
        }
    } else {
        self->timer = self->timer - dt;
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x002217f0 (68 B) groups first .. last fired (unless firing) */
void FireworkController_Fire(FireworkController *self, s32 first, s32 last)
{
    if (!(self->group != -1)) {
        self->group = first;
        self->first = first;
        self->last = last;
        self->timer = 0.0f;
        GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(FireworkController *))(self);
    }
}

/* the scene's emitter (from 1) instance (from 1) */
static inline ParticleEmitter *Firework_Emitter(FireworkController *self, FireworkEmitter *e)
{
    return (*(ParticleEmitter ***)self->emitters->items[e->emitter - 1])[e->instance - 1];
}

/* 0x00221840 (228 B) the group's emitters started (one shot) */
void FireworkController_StartGroup(FireworkController *self, s32 group)
{
    FireworkEmitter *e;
    ParticleEmitter *em;
    s32 i;

    for (i = 0; i < self->info->emitterCount; i++) {
        e = &self->info->emitters[i];
        if (group != e->group)
            continue;
        em = Firework_Emitter(self, e);
        em->emitMode = PE_MODE_ONE_SHOT;
        GO_CALL(em, PE_SLOT_RESET, void (*)(ParticleEmitter *))(em);
        GO_CALL(em, PE_SLOT_START, void (*)(ParticleEmitter *))(em);
        GO_CALL(em, GO_SLOT_ACTIVATE, void (*)(ParticleEmitter *))(em);
    }
}

/* 0x00221930 (212 B) the group's emitters stopped */
void FireworkController_StopGroup(FireworkController *self, s32 group)
{
    FireworkEmitter *e;
    ParticleEmitter *em;
    s32 i;

    for (i = 0; i < self->info->emitterCount; i++) {
        e = &self->info->emitters[i];
        if (group != e->group)
            continue;
        em = Firework_Emitter(self, e);
        GO_CALL(em, PE_SLOT_STOP, void (*)(ParticleEmitter *))(em);
        GO_CALL(em, GO_SLOT_DEACTIVATE, void (*)(ParticleEmitter *))(em);
        em->emitMode = PE_MODE_RANDOM;
    }
}

/* ---- NationalRaceObjectMover (vtable 0x457c30 : GameObject, 0x70 B) ---- */

/* 0x00221a10 (120 B) 5 up at 1 a second */
NationalRaceObjectMover *NationalRaceObjectMover_ctor(NationalRaceObjectMover *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = NationalRaceObjectMover_vtable;
    Vec4_Default(&self->dir);
    Vec4_Default(&self->start);
    self->moved = 0.0f;
    self->dir = s_axisY;
    self->start = s_origin;
    self->distance = 5.0f;
    self->rate = 1.0f;
    self->model = NULL;
    self->coll = NULL;
    return self;
}

/* 0x00221a90 (96 B) */
NationalRaceObjectMover *NationalRaceObjectMover_dtor(NationalRaceObjectMover *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = NationalRaceObjectMover_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00221af0 (80 B) model (and its collision) moved distance along dir at
   rate a second; its start kept */
NationalRaceObjectMover *NationalRaceObjectMover_Init(float distance, float rate,
                                                      NationalRaceObjectMover *self,
                                                      SoultreeNode *model, CollisionObject *coll,
                                                      const Vec4 *dir)
{
    self->model = model;
    self->coll = coll;
    self->dir = *dir;
    self->distance = distance;
    self->rate = rate;
    SoultreeObject_GetPositionIn(model, NULL, &self->start);
    return (NationalRaceObjectMover *)GameObject_Self(&self->base);
}

/* 0x00221b40 (280 B) vtable slot 12: moved on (off once all the way) */
int NationalRaceObjectMover_Tick(NationalRaceObjectMover *self, float dt)
{
    Vec4 p;
    float step;

    if (self->moved >= self->distance) {
        GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(NationalRaceObjectMover *))(self);
    } else {
        step = self->rate * dt;
        self->moved = self->moved + step;
        Vec4_Default(&p);
        SoultreeObject_GetPositionIn(self->model, NULL, &p);
        {
            Vec4 d;

            VEC4_SET(&d, step * self->dir.x, step * self->dir.y, step * self->dir.z, 1.0f);
            p.x = p.x + d.x;
            p.y = p.y + d.y;
            p.z = p.z + d.z;
        }
        SoultreeObject_SetPositionIn(self->model, NULL, &p);
        SoultreeObject_UpdateSearch(self->model);
        SoultreeCollisionObject_SetPosition(self->coll, &p);
        CollisionObject_Update(self->coll);
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x00221c60 (80 B) back at the start */
void NationalRaceObjectMover_Reset(NationalRaceObjectMover *self)
{
    self->moved = 0.0f;
    SoultreeObject_SetPositionIn(self->model, NULL, &self->start);
    SoultreeObject_UpdateSearch(self->model);
    SoultreeCollisionObject_SetPosition(self->coll, &self->start);
    CollisionObject_Update(self->coll);
}

/* ---- NationalRaceEvent (vtables 0x457a70, 0x457ae4; 0x230 B) ---- */

/* 0x00221cb0 (152 B) nothing read yet */
NationalRaceEvent *NationalRaceEvent_ctor(NationalRaceEvent *self, int active)
{
    QuadzillaRaceEvent_ctor(&self->base, active);
    self->base.base.base.vptr = NATIONALRACEEVENT_VTABLE;
    self->base.base.iface.vptr = NATIONALRACEEVENT_VTABLE2;
    self->funnelUp = NULL;
    self->upTrigger = NULL;
    self->upMover = NULL;
    self->funnelDown = NULL;
    self->downTrigger = NULL;
    self->downMover = NULL;
    self->indicatorCount = 0;
    self->indicatorTriggers = NULL;
    self->indicatorInfos = NULL;
    self->indicators = NULL;
    self->fireworkCount = 0;
    self->fireworkTriggers = NULL;
    self->fireworkInfos = NULL;
    self->fireworks = NULL;
    self->preRaceCount = 0;
    self->preRaceInfos = NULL;
    self->preRaceFireworks = NULL;
    self->zoneCount = 0;
    self->zoneInfos = NULL;
    self->gateInfo = NULL;
    self->gate = NULL;
    self->gateSound = NULL;
    return self;
}

/* 0x00221d50 (756 B) the infos and the arrays freed (the objects are the
   tree's), the pre-race fireworks released */
NationalRaceEvent *NationalRaceEvent_dtor(NationalRaceEvent *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.base.vptr = NATIONALRACEEVENT_VTABLE;
        self->base.base.iface.vptr = NATIONALRACEEVENT_VTABLE2;
        if (self->indicatorTriggers != NULL)
            Mem_Free(self->indicatorTriggers, kFile, 396);
        if (self->fireworkTriggers != NULL)
            Mem_Free(self->fireworkTriggers, kFile, 397);
        if (self->fireworks != NULL)
            Mem_Free(self->fireworks, kFile, 398);
        if (self->funnelDown != NULL)
            Mem_Free(self->funnelDown, kFile, 399);
        if (self->funnelUp != NULL)
            Mem_Free(self->funnelUp, kFile, 400);
        if (self->gateInfo != NULL)
            Mem_Free(self->gateInfo, kFile, 401);
        if (self->indicatorInfos != NULL) {
            for (i = 0; i < self->indicatorCount; i++) {
                if (self->indicatorInfos[i] != NULL)
                    Mem_Free(self->indicatorInfos[i], kFile, 407);
            }
            Mem_Free(self->indicatorInfos, kFile, 411);
        }
        if (self->indicators != NULL)
            Mem_Free(self->indicators, kFile, 416);
        if (self->zoneInfos != NULL) {
            for (i = 0; i < self->zoneCount; i++) {
                if (self->zoneInfos[i] != NULL)
                    Mem_Free(self->zoneInfos[i], kFile, 423);
            }
            Mem_Free(self->zoneInfos, kFile, 427);
        }
        if (self->fireworkInfos != NULL) {
            for (i = 0; i < self->fireworkCount; i++) {
                if (self->fireworkInfos[i] != NULL) {
                    if (self->fireworkInfos[i]->emitters != NULL)
                        Mem_Free(self->fireworkInfos[i]->emitters, kFile, 436);
                    Mem_Free(self->fireworkInfos[i], kFile, 437);
                }
            }
            Mem_Free(self->fireworkInfos, kFile, 441);
        }
        if (self->preRaceInfos != NULL) {
            for (i = 0; i < self->preRaceCount; i++) {
                if (self->preRaceInfos[i] != NULL)
                    Mem_Free(self->preRaceInfos[i], kFile, 451);
            }
            Mem_Free(self->preRaceInfos, kFile, 455);
        }
        if (self->preRaceFireworks != NULL)
            GO_CALL(self->preRaceFireworks, GO_SLOT_RELEASE,
                    void (*)(ParticleGroupController *))(self->preRaceFireworks);
        QuadzillaRaceEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00222050 (152 B) vtable slot 10: the race event's and the tree's, then
   the national's objects built. NULL on a failure */
GameObject *NationalRaceEvent_Initialize(NationalRaceEvent *self)
{
    Vec4 unused[3];
    int failed = 0;

    if (QuadzillaRaceEvent_Initialize(&self->base) == NULL)
        failed = 1;
    if (!failed && !GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(NationalRaceEvent *))(self))
        failed = 1;
    NationalRaceEvent_Build(self);
    Vec4_Default(&unused[0]);
    Vec4_Default(&unused[1]);
    Vec4_Default(&unused[2]);
    RetrieveTweak_Run(NULL);
    if (!(failed))
        return &self->base.base.base;
    return NULL;
}

/* 0x002220f0 (60 B) vtable slot 58: the national's sections, then the
   event's (twice, as the original) */
int NationalRaceEvent_ReadTrackInfo(NationalRaceEvent *self, ParameterBlock *pb)
{
    NationalRaceEvent_ReadInfo(self, pb);
    return QuadzillaEvent_ReadTrackInfo(&self->base.base, pb);
}

/* 0x00222130 (60 B) vtable slot 59: the national's sections, then the
   event's */
int NationalRaceEvent_ReadEventInfo(NationalRaceEvent *self, ParameterBlock *pb)
{
    NationalRaceEvent_ReadInfo(self, pb);
    return QuadzillaEvent_ReadEventInfo(&self->base.base, pb);
}

/* a funnel block's section ("FunnelBlockUp", "FunnelBlockDown") */
static inline void National_ReadFunnel(ParameterBlock *pb, FunnelBlockInfo **f, s32 line)
{
    *f = (FunnelBlockInfo *)Mem_AllocTemp(0xf0, kFile, line);

    ParameterBlock_GetVector(pb, "TriggerPosition", &s_origin.x, &(*f)->triggerPos.x);
    ParameterBlock_GetVector(pb, "TriggerLook", &s_axisZ.x, &(*f)->triggerLook.x);
    ParameterBlock_GetFloat(pb, "TriggerWidth", 10.0f, &(*f)->triggerWidth);
    ParameterBlock_GetFloat(pb, "TriggerHeight", 10.0f, &(*f)->triggerHeight);
    ParameterBlock_GetVector(pb, "MoveDirection", &s_axisY.x, &(*f)->moveDir.x);
    ParameterBlock_GetFloat(pb, "MoveRate", 5.0f, &(*f)->moveRate);
    ParameterBlock_GetFloat(pb, "MoveDistance", 5.0f, &(*f)->moveDistance);
    ParameterBlock_GetString(pb, "MoveObject", "NONE", (*f)->object, 0x80);
    ParameterBlock_GetVector(pb, "MoveObjectPosition", &s_origin.x, &(*f)->objectPos.x);
    ParameterBlock_GetVector(pb, "MoveObjectLook", &s_axisZ.x, &(*f)->objectLook.x);
    ParameterBlock_GetInt(pb, "SoundMaterialID", 0, &(*f)->soundMaterial);
}

/* 0x00222170 (2912 B) the national's sections: the funnel blocks, the
   triple light zones, the leader indicators, the firework triggers (their
   lap at most the last; the emitters' numbers past the scene's own), the
   pre-race fireworks, the drop gate (its sound "gate.vag"); then the
   event's track info */
int NationalRaceEvent_ReadInfo(NationalRaceEvent *self, ParameterBlock *pb)
{
    char key[0x40];
    s32 i;

    if (ParameterBlock_SelectSection(pb, "FunnelBlockUp"))
        National_ReadFunnel(pb, &self->funnelUp, 524);
    if (ParameterBlock_SelectSection(pb, "FunnelBlockDown"))
        National_ReadFunnel(pb, &self->funnelDown, 542);
    if (ParameterBlock_SelectSection(pb, "TripleLights")) {
        ParameterBlock_GetInt(pb, "NumberOfTripleLightZones", 0, &self->zoneCount);
        if (self->zoneCount > 0) {
            self->zoneInfos = (TripleLightZoneInfo **)Mem_AllocTemp(self->zoneCount << 2, kFile,
                                                                    564);
            for (i = 0; i < self->zoneCount; i++) {
                TripleLightZoneInfo *z;

                snprintf(key, 0x40, "TripleLightZone%d", i + 1);
                if (!ParameterBlock_SelectSection(pb, key))
                    continue;
                z = (TripleLightZoneInfo *)Mem_AllocTemp(0xb0, kFile, 572);
                self->zoneInfos[i] = z;
                ParameterBlock_GetVector(pb, "BoxCenter", &s_origin.x, &z->center.x);
                ParameterBlock_GetVector(pb, "LookVector", &s_origin.x, &z->look.x);
                ParameterBlock_GetFloat(pb, "Width", 100.0f, &z->width);
                ParameterBlock_GetFloat(pb, "Length", 200.0f, &z->length);
                ParameterBlock_GetString(pb, "SLTName", "NONE", z->slt, 0x80);
            }
        }
    }
    if (ParameterBlock_SelectSection(pb, "LeaderIndicators")) {
        ParameterBlock_GetInt(pb, "NumberOfIndicators", 0, &self->indicatorCount);
        if (self->indicatorCount > 0) {
            self->indicatorInfos = (LeaderIndicatorInfo **)Mem_AllocTemp(
                self->indicatorCount << 2, kFile, 592);
            for (i = 0; i < self->indicatorCount; i++) {
                LeaderIndicatorInfo *ind;

                snprintf(key, 0x40, "IndicatorTrigger%d", i + 1);
                if (!ParameterBlock_SelectSection(pb, key))
                    continue;
                ind = (LeaderIndicatorInfo *)Mem_AllocTemp(0xb0, kFile, 600);
                self->indicatorInfos[i] = ind;
                ParameterBlock_GetVector(pb, "TriggerPosition", &s_origin.x, &ind->pos.x);
                ParameterBlock_GetVector(pb, "TriggerLook", &s_axisZ.x, &ind->look.x);
                ParameterBlock_GetFloat(pb, "TriggerWidth", 10.0f, &ind->width);
                ParameterBlock_GetFloat(pb, "TriggerHeight", 10.0f, &ind->height);
                ParameterBlock_GetString(pb, "SLTName", "NONE", ind->slt, 0x80);
            }
        }
    }
    if (ParameterBlock_SelectSection(pb, "FireworkTriggers")) {
        ParameterBlock_GetInt(pb, "NumberOfTriggers", 0, &self->fireworkCount);
        if (self->fireworkCount > 0) {
            self->fireworkInfos = (FireworkTriggerInfo **)Mem_AllocTemp(
                self->fireworkCount << 2, kFile, 621);
            for (i = 0; i < self->fireworkCount; i++) {
                s32 k;
                s32 last;
                FireworkTriggerInfo *fw;

                snprintf(key, 0x40, "FireworkTrigger%d", i + 1);
                if (!ParameterBlock_SelectSection(pb, key))
                    continue;
                fw = (FireworkTriggerInfo *)Mem_AllocTemp(0x50, kFile, 629);
                self->fireworkInfos[i] = fw;
                ParameterBlock_GetVector(pb, "TriggerPosition", &s_origin.x, &fw->pos.x);
                ParameterBlock_GetVector(pb, "TriggerLook", &s_axisZ.x, &fw->look.x);
                ParameterBlock_GetFloat(pb, "TriggerWidth", 10.0f, &fw->width);
                ParameterBlock_GetFloat(pb, "TriggerHeight", 10.0f, &fw->height);
                ParameterBlock_GetInt(pb, "TriggerEveryLap", 0, &fw->everyLap);
                ParameterBlock_GetInt(pb, "TriggerOnLap", 0x7fffffff, &fw->onLap);
                ParameterBlock_GetInt(pb, "RaceOrderMatters", 0, &fw->orderMatters);
                ParameterBlock_GetInt(pb, "DontTriggerForAI", 0, &fw->noAI);
                ParameterBlock_GetFloat(pb, "TimeBetweenGroups", 0.5f, &fw->groupDelay);
                ParameterBlock_GetInt(pb, "TotalGroups", 0, &fw->groups);
                ParameterBlock_GetInt(pb, "NumberOfEmitters", 0, &fw->emitterCount);
                last = GAME()->settings->laps - 1;
                last = (last < fw->onLap) ? last : fw->onLap;
                fw->onLap = last;
                fw->emitters = (FireworkEmitter *)Mem_AllocTemp(fw->emitterCount * 0xc, kFile, 647);
                for (k = 0; k < fw->emitterCount; k++) {
                    FireworkEmitter *e;

                    snprintf(key, 0x40, "FireworkTrigger%dEmitter%d", i + 1, k + 1);
                    ParameterBlock_SelectSection(pb, key);
                    ParameterBlock_GetInt(pb, "EmitterNumber", 0, &fw->emitters[k].emitter);
                    ParameterBlock_GetInt(pb, "InstanceNumber", 0, &fw->emitters[k].instance);
                    ParameterBlock_GetInt(pb, "GroupNumber", 0, &fw->emitters[k].group);
                    e = &fw->emitters[k];
                    e->emitter = e->emitter + self->base.base.scene->base.particleEmitterBase;
                }
            }
        }
    }
    if (ParameterBlock_SelectSection(pb, "PreRaceFireworks")) {
        ParameterBlock_GetInt(pb, "NumberOfEmitters", 0, &self->preRaceCount);
        if (self->preRaceCount > 0) {
            self->preRaceInfos = (PreRaceFirework **)Mem_AllocTemp(self->preRaceCount << 2, kFile,
                                                                   677);
            for (i = 0; i < self->preRaceCount; i++) {
                PreRaceFirework *pre;

                snprintf(key, 0x40, "PreRaceFireworkEmitter%d", i + 1);
                if (!ParameterBlock_SelectSection(pb, key))
                    continue;
                pre = (PreRaceFirework *)Mem_AllocTemp(8, kFile, 685);
                self->preRaceInfos[i] = pre;
                ParameterBlock_GetInt(pb, "EmitterNumber", 0, &pre->emitter);
                ParameterBlock_GetInt(pb, "InstanceNumber", 0, &pre->instance);
                pre->emitter = pre->emitter + self->base.base.scene->base.particleEmitterBase;
            }
        }
    }
    if (ParameterBlock_SelectSection(pb, "DropGate")) {
        self->gateInfo = (DropGateInfo *)Mem_AllocTemp(0xd0, kFile, 705);
        ParameterBlock_GetString(pb, "SLTName", "NONE", self->gateInfo->slt, 0x80);
        ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->gateInfo->pos.x);
        ParameterBlock_GetVector(pb, "LookVector", &s_axisZ.x, &self->gateInfo->look.x);
        ParameterBlock_GetVector(pb, "UpVector", &s_axisY.x, &self->gateInfo->up.x);
        ParameterBlock_GetVector(pb, "RotationAxisLocal", &s_axisX.x, &self->gateInfo->axis.x);
        ParameterBlock_GetFloat(pb, "RotationAngleDegrees", 45.0f, &self->gateInfo->angle);
        ParameterBlock_GetFloat(pb, "RotationRateInSeconds", 1.0f, &self->gateInfo->duration);
        QuadzillaAudio_LoopSound(&self->gateSound, "gate.vag", 1,
                                 self->base.base.scene->base.soundGroup);
    }
    return QuadzillaEvent_ReadTrackInfo(&self->base.base, pb);
}

/* a trigger's half side across its look (in the ground plane) */
#define National_TriggerSide(side, width, look, half) \
    do { \
        *(half) = (width) * 0.5f; \
        (side)->x = (look)->z * *(half); \
        (side)->z = -(look)->x * *(half); \
        (side)->y = 0.0f; \
    } while (0)

/* a funnel block built: its trigger, its model (in the scene's zone 0,
   "SoundMaterialID" its collision's sound) and the mover raising it. The
   info freed. A macro over Build's own variables (side, half, p, model,
   coll): the original colours them as one variable each */
#define National_BuildFunnel(info, trigger, mover, l0, l1, l2, l3) \
    { \
        National_TriggerSide(&side, (info)->triggerWidth, &(info)->triggerLook, &half); \
        trigger = RaceStatus_AddTrigger(self->base.base.iface.status, (info)->triggerWidth, \
                                         (info)->triggerHeight, half * half, -1.0f, 5, VEC4_ARG(&(info)->triggerPos), VEC4_ARG(\
                                         &(info)->triggerLook), VEC4_ARG(&side)); \
        p = Mem_New(0x1d0, kFile, l0); \
        if (p != NULL) \
            p = (__typeof__(p))PSXRenderableObject_ctor((SoultreeNode *)p, 1); \
        model = (RenderableObject *)p; \
        if (RO_CALL(model, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))( \
                model, (info)->object, 0, 1)) { \
            SoultreeObject_SetPositionVal(&model->node, VEC4_ARG(&(info)->objectPos)); \
            SoultreeObject_SetOrientation(&model->node, &(info)->objectLook, &s_axisY, 1, 0, 0); \
            BIT_OF(model->flags173, 0, 3) = 1; \
            GameObject_AddChild(&self->base.base.base, \
                                (GameObject *)UPCASTV(8, model), 0); \
            p = Mem_New(0x200, kFile, l1); \
            if (p != NULL) \
                p = (__typeof__(p))SoultreeCollisionObject_ctor((CollisionObject *)p, 1); \
            coll = (CollisionObject *)p; \
            SoultreeCollisionObject_SetFlags(coll, 5); \
            coll->field_80 = g_collStaticObject; \
            coll->owner = model; \
            coll->field_85 = (u8)(info)->soundMaterial; \
            SoultreeCollisionObject_Load(coll, &model->node, (info)->object); \
            GameObject_AddChild((GameObject *)((u8 *)model + 8), \
                                (GameObject *)UPCASTV(8, coll), 0); \
            ((VCall0<OFFSET_OF(CollisionObject, shapeVptr), (SHAPE_SLOT_UPDATE - 8) / 4, void> *)(coll))->call(); \
            CollisionObject_Place(coll, self->base.base.scene->base.collSpaces[0], 2); \
            SoultreeObject_InsertInSpace(&model->node, self->base.base.scene->base.visSpaces[0], 2); \
            p = Mem_New(0x70, kFile, l2); \
            if (p != NULL) \
                p = (__typeof__(p))NationalRaceObjectMover_ctor((NationalRaceObjectMover *)p, 0); \
            mover = (__typeof__(mover))p; \
            mover = NationalRaceObjectMover_Init((info)->moveDistance, (info)->moveRate, mover, \
                                                  &model->node, coll, &(info)->moveDir); \
            if (mover != NULL) \
                GameObject_AddChild(&self->base.base.base, &(mover)->base, 2); \
        } \
        Mem_Free(info, kFile, l3); \
        info = NULL; \
    }


/* the event's infos (inlined) */
/* 0x00222cd0 (3464 B) the national's objects from the infos read: the
   funnel blocks, the leader indicators (a trigger each, their model's
   materials animated by an IndicatorEnabler), the triple light zones
   (their controllers, the models' materials lit by them), the firework
   triggers and controllers and the pre-race fireworks (with the scene's
   particles), the drop gate. The infos are freed but the fireworks'. 1 */
int NationalRaceEvent_Build(NationalRaceEvent *self)
{
    Vec4 side;
    char name_[0x110];
    QuadzillaScene *scene;
    LeaderIndicatorInfo *ind;
    TripleLightZoneInfo *z;
    FireworkTriggerInfo *fw;
    PreRaceFirework *pre;
    RenderableObject *model;
    CollisionObject *coll;
    StandardStaticModel *m;
    StandardStaticModel *n;
    void *p;
    float half;
    char *dot;
    s32 material;
    s32 i;
    s32 k;
    GameObject *ctrl;
    SceneObjectList *models2;
    SceneObjectList *models;

    Vec4_Default(&side);
    if (self->funnelUp != NULL)
        National_BuildFunnel(self->funnelUp, self->upTrigger, self->upMover, 785, 793, 806, 819);
    if (self->funnelDown != NULL)
        National_BuildFunnel(self->funnelDown, self->downTrigger, self->downMover, 840, 848, 861, 874);
    if (self->indicatorCount != 0) {
        self->indicatorTriggers = (void **)Mem_AllocTemp(self->indicatorCount << 2, kFile, 880);
        self->indicators = (IndicatorEnabler **)Mem_AllocTemp(self->indicatorCount << 2, kFile,
                                                              881);
        for (i = 0; i < self->indicatorCount; i++) {
            ind = self->indicatorInfos[i];
            National_TriggerSide(&side, ind->width, &ind->look, &half);
            self->indicatorTriggers[i] = RaceStatus_AddTrigger(
                self->base.base.iface.status, ind->width, ind->height, half * half, -1.0f, 3,
                VEC4_ARG(&ind->pos), VEC4_ARG(&ind->look), VEC4_ARG(&side));
            models2 = self->base.base.scene->base.zoneModels[0];
            for (k = 0; k < models2->count; k++) {
                m = (StandardStaticModel *)models2->items[k];
                if (m != NULL && m->model != NULL && stricmp(m->model->node.name, ind->slt) == 0) {
                    model = m->model;
                    break;
                }
            }
            if (model != NULL) {
                p = Mem_New(0x38, kFile, 921);
                if (p != NULL)
                    p = (__typeof__(p))IndicatorEnabler_ctor((IndicatorEnabler *)p, 0);
                self->indicators[i] = (__typeof__(self->indicators[i]))p;
                self->indicators[i] = IndicatorEnabler_SetPeriod(self->indicators[i], 5.0f);
                if (self->indicators[i] != NULL)
                    GameObject_AddChild(&self->base.base.base, &self->indicators[i]->base, 2);
                National_SetCallback(IndicatorEnabler_AnimCallback, self->indicators[i]);
            }
            Mem_Free(ind, kFile, 938);
        }
        Mem_Free(self->indicatorInfos, kFile, 942);
        self->indicatorInfos = NULL;
    }
    if (self->zoneCount != 0) {
        for (i = 0; i < self->zoneCount; i++) {
            z = self->zoneInfos[i];
            p = Mem_New(0x80, kFile, 954);
            if (p != NULL)
                p = (__typeof__(p))&TripleZoneLightController_ctor( (TripleZoneLightController *)p, 1)->base;
            ctrl = (__typeof__(ctrl))p;
            ctrl = &TripleZoneLightController_Init(z->width, z->length,
                                                   (TripleZoneLightController *)ctrl,
                                                   self->base.base.racers, &z->center,
                                                   &z->look)->base;
            if (ctrl != NULL)
                GameObject_AddChild(&self->base.base.base, ctrl, 2);
            models = self->base.base.scene->base.zoneModels[0];
            for (k = 0; k < models->count; k++) {
                n = (StandardStaticModel *)models->items[k];
                if (n != NULL && n->model != NULL && stricmp(n->model->node.name, z->slt) == 0) {
                    model = n->model;
                    if (model != NULL)
                        National_SetCallback(TripleZoneLight_AnimCallback, ctrl);
                }
            }
            Mem_Free(z, kFile, 993);
        }
        Mem_Free(self->zoneInfos, kFile, 997);
        self->zoneInfos = NULL;
    }
    scene = self->base.base.scene;
    if (scene->base.particles != NULL && self->fireworkCount != 0) {
        self->fireworkTriggers = (void **)Mem_AllocTemp(self->fireworkCount << 2, kFile, 1004);
        self->fireworks = (FireworkController **)Mem_AllocTemp(self->fireworkCount << 2, kFile,
                                                               1005);
        for (i = 0; i < self->fireworkCount; i++) {
            fw = self->fireworkInfos[i];
            half = fw->width / 2.0f;
            side.x = fw->look.z * half;
            side.z = -fw->look.x * half;
            side.y = 0.0f;
            self->fireworkTriggers[i] = RaceStatus_AddTrigger(
                self->base.base.iface.status, fw->width, fw->height, half * half, -1.0f, 3,
                VEC4_ARG(&fw->pos), VEC4_ARG(&fw->look), VEC4_ARG(&side));
            p = Mem_New(0x48, kFile, 1028);
            if (p != NULL)
                p = (__typeof__(p))FireworkController_ctor((FireworkController *)p, 0);
            self->fireworks[i] = (__typeof__(self->fireworks[i]))p;
            self->fireworks[i] = FireworkController_Init(
                self->fireworks[i], fw, self->base.base.scene->base.particleEmitters);
            if (self->fireworks[i] != NULL)
                GameObject_AddChild(&self->base.base.base, &self->fireworks[i]->base, 2);
        }
    }
    scene = self->base.base.scene;
    if (scene->base.particles != NULL && self->preRaceCount != 0) {
        p = Mem_New(0x48, kFile, 1040);
        if (p != NULL)
            p = (__typeof__(p))ParticleGroupController_ctor((ParticleGroupController *)p, 0);
        self->preRaceFireworks = (__typeof__(self->preRaceFireworks))p;
        self->preRaceFireworks = ParticleGroupController_SetEmitters(
            self->preRaceFireworks, self->base.base.scene->base.particleEmitters);
        if (self->preRaceFireworks != NULL) {
            for (i = 0; i < self->preRaceCount; i++) {
                pre = self->preRaceInfos[i];
                ParticleGroupController_Add(self->preRaceFireworks, pre->emitter, pre->instance);
                Mem_Free(self->preRaceInfos[i], kFile, 1047);
            }
        }
        Mem_Free(self->preRaceInfos, kFile, 1051);
        self->preRaceInfos = NULL;
    }
    if (self->gateInfo != NULL) {
        p = Mem_New(0x1d0, kFile, 1057);
        if (p != NULL)
            p = (__typeof__(p))PSXRenderableObject_ctor((SoultreeNode *)p, 1);
        model = (RenderableObject *)p;
        if (RO_CALL(model, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
                model, self->gateInfo->slt, 0, 1)) {
            SoultreeObject_SetPositionVal(&model->node, VEC4_ARG(&self->gateInfo->pos));
            SoultreeObject_SetOrientation(&model->node, &self->gateInfo->look,
                                          &self->gateInfo->up, 1, 0, 0);
            BIT_OF(model->flags173, 0, 3) = 1;
            GameObject_AddChild(&self->base.base.base,
                                (GameObject *)UPCASTV(8, model), 0);
            SoultreeObject_InsertInSpace(&model->node, self->base.base.scene->base.visSpaces[0],
                                         2);
            p = Mem_New(0x60, kFile, 1068);
            if (p != NULL)
                p = (__typeof__(p))DropGateAction_ctor((DropGateAction *)p, 0);
            self->gate = (__typeof__(self->gate))p;
            self->gate = DropGateAction_Init(self->gate, self->gateInfo->angle * 0.01745329f, self->gateInfo->duration, &model->node,
                                             &self->gateInfo->axis);
            if (self->gate != NULL)
                GameObject_AddChild(&self->base.base.base, &self->gate->base, 2);
        }
        Mem_Free(self->gateInfo, kFile, 1080);
        self->gateInfo = NULL;
    }
    return 1;
}

/* 0x00223a60 (260 B) vtable slot 68: the event's; the funnel blocks back
   down and their trigger armed, the gate back up, the firework triggers
   armed */
int NationalRaceEvent_Restart(NationalRaceEvent *self)
{
    int ok;
    s32 i;

    ok = QuadzillaEvent_Restart(&self->base.base);
    if (self->upMover != NULL) {
        GO_CALL(self->upMover, GO_SLOT_DEACTIVATE,
                void (*)(NationalRaceObjectMover *))(self->upMover);
        NationalRaceObjectMover_Reset(self->upMover);
        if (self->upTrigger != NULL)
            TRIGGER_FLAGS(self->upTrigger) |= TRIGGERF_ARMED;
    }
    if (self->downMover != NULL) {
        GO_CALL(self->downMover, GO_SLOT_DEACTIVATE,
                void (*)(NationalRaceObjectMover *))(self->downMover);
        NationalRaceObjectMover_Reset(self->downMover);
        if (self->downTrigger != NULL)
            TRIGGER_FLAGS(self->downTrigger) |= TRIGGERF_ARMED;
    }
    if (self->gate != NULL) {
        GO_CALL(self->gate, GO_SLOT_DEACTIVATE, void (*)(DropGateAction *))(self->gate);
        DropGateAction_Reset(self->gate);
    }
    for (i = 0; i < self->fireworkCount; i++)
        TRIGGER_FLAGS(self->fireworkTriggers[i]) |= TRIGGERF_ARMED;
    return ok;
}

/* 0x00223b70 (8 B) vtable slot 12 */
int NationalRaceEvent_Tick(NationalRaceEvent *self, float dt)
{
    return QuadzillaRaceEvent_Tick(&self->base, dt);
}

/* 0x00223b80 (112 B) interface slot 18: the pre-race fireworks stopped */
int NationalRaceEvent_OnCountdown(NationalRaceEvent *self, float total, float elapsed, float arg3)
{
    if (self->preRaceFireworks != NULL)
        GO_CALL(self->preRaceFireworks, GO_SLOT_DEACTIVATE,
                void (*)(ParticleGroupController *))(self->preRaceFireworks);
    return QuadzillaEvent_OnCountdown(&self->base.base, total, elapsed, arg3);
}

/* 0x00223bf0 (108 B) interface slot 23: the gate dropped (its sound) */
int NationalRaceEvent_OnRaceStart(NationalRaceEvent *self, struct RaceStatus *status)
{
    if (self->gate != NULL)
        GO_CALL(self->gate, GO_SLOT_ACTIVATE, void (*)(DropGateAction *))(self->gate);
    if (self->gateSound != NULL)
        GO_CALL(self->gateSound, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->gateSound, 0);
    return QuadzillaEvent_OnRaceStart(&self->base.base, status);
}

/* 0x00223c60 (600 B) interface slot 7: a trigger crossed - the funnel's
   raises the blocks (once); a firework trigger fires its groups (not for
   the computer when so set; the first only behind the leader when the
   order matters) on its lap (then disarmed) or every lap; a leader
   indicator lights for the leader */
int NationalRaceEvent_OnTrigger(NationalRaceEvent *self, struct RaceStatus *status, void *rec,
                                void *trigger)
{
    FireworkTriggerInfo *fw;
    s32 i;
    float period = -1.0f;

    if (trigger == self->upTrigger) {
        if (self->upMover != NULL)
            GO_CALL(self->upMover, GO_SLOT_ACTIVATE,
                    void (*)(NationalRaceObjectMover *))(self->upMover);
        if (self->downMover != NULL)
            GO_CALL(self->downMover, GO_SLOT_ACTIVATE,
                    void (*)(NationalRaceObjectMover *))(self->downMover);
        TRIGGER_FLAGS(trigger) &= ~TRIGGERF_ARMED;
    } else {
        for (i = 0; i < self->fireworkCount; i++) {
            if (trigger == self->fireworkTriggers[i]) {
                fw = self->fireworkInfos[i];
                if (!(fw->noAI != 0 && (REC_FLAGS(rec) & RECF_AI))) {
                    if (REC_POSITION(rec) == 1 || fw->orderMatters == 0) {
                        if (REC_LAP(rec) == fw->onLap) {
                            FireworkController_Fire(self->fireworks[i], 0, fw->groups - 1);
                            TRIGGER_FLAGS(trigger) &= ~TRIGGERF_ARMED;
                        } else if (fw->everyLap != 0) {
                            FireworkController_Fire(self->fireworks[i], 0, fw->groups - 1);
                        }
                    } else {
                        if (REC_LAP(rec) == fw->onLap) {
                            FireworkController_Fire(self->fireworks[i], 0, 0);
                            TRIGGER_FLAGS(trigger) &= ~TRIGGERF_ARMED;
                        } else if (fw->everyLap != 0) {
                            FireworkController_Fire(self->fireworks[i], 0, 0);
                        }
                    }
                }
                return 1;
            }
        }
        for (i = 0; i < self->indicatorCount; i++) {
            if (trigger == self->indicatorTriggers[i]) {
                if (REC_POSITION(rec) == 1)
                    IndicatorEnabler_Enable(self->indicators[i], period);
                return 1;
            }
        }
    }
    return 1;
}

/* 0x00223ec0 (8 B) vtable slot 97 */
int NationalRaceEvent_OnStunt(NationalRaceEvent *self, void *rec)
{
    return QuadzillaEvent_OnStunt(&self->base.base, rec);
}

/* 0x00223ed0 (96 B) interface slot 3: the crowd applauds */
int NationalRaceEvent_OnFinish(NationalRaceEvent *self, struct RaceStatus *status, void *rec)
{
    GameObject *crowd = ((QuadzillaEvent *)GAME()->event)->crowd;

    if (crowd != NULL)
        QuadzillaCrowdReactionSoundEmitter_StopStomp((QuadzillaCrowdReactionSoundEmitter *)crowd);
    return QuadzillaRaceEvent_OnFinish(&self->base, status, rec);
}

/* ---- the interface thunks (this - 0x30) ---- */

#define NATIONAL_OF(iface)      ((NationalRaceEvent *)((u8 *)(iface) - 0x30))

/* 0x00223f40 (8 B) interface slot 23 */
int NationalRaceEvent_OnRaceStartThunk(RaceStatusEventInterface *iface, struct RaceStatus *status)
{
    return NationalRaceEvent_OnRaceStart(NATIONAL_OF(iface), status);
}

/* 0x00223f50 (8 B) interface slot 18 */
int NationalRaceEvent_OnCountdownThunk(RaceStatusEventInterface *iface, float total, float elapsed, float arg3)
{
    return NationalRaceEvent_OnCountdown(NATIONAL_OF(iface), total, elapsed, arg3);
}

/* 0x00223f60 (8 B) interface slot 7 */
int NationalRaceEvent_OnTriggerThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                     void *rec, void *trigger)
{
    return NationalRaceEvent_OnTrigger(NATIONAL_OF(iface), status, rec, trigger);
}

/* 0x00223f70 (8 B) interface slot 3 */
int NationalRaceEvent_OnFinishThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                    void *rec)
{
    return NationalRaceEvent_OnFinish(NATIONAL_OF(iface), status, rec);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0042d040 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042d058 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042d070 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042d080 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0042d0a0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0042d0c0 */
static const void *QuadzillaRaceEvent_typeinfo_bases[] = {   /* 0x0042d0f0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRaceEvent_typeinfo[2] = { "QuadzillaRaceEvent", QuadzillaRaceEvent_typeinfo_bases };  /* 0x0042d118 */
static const void *NationalRaceEvent_typeinfo_bases[] = {    /* 0x0042d120 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, (void *)QuadzillaRaceEvent_typeinfo, 0, 0, 0,
};
static const void *NationalRaceEvent_typeinfo[2] = { "NationalRaceEvent", NationalRaceEvent_typeinfo_bases };   /* 0x0042d150 */
static const void *NationalRaceObjectMover_typeinfo_bases[] = { /* 0x0042d180 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *NationalRaceObjectMover_typeinfo[2] = { "NationalRaceObjectMover", NationalRaceObjectMover_typeinfo_bases }; /* 0x0042d198 */
static const void *FireworkController_typeinfo_bases[] = {   /* 0x0042d1c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *FireworkController_typeinfo[2] = { "FireworkController", FireworkController_typeinfo_bases };  /* 0x0042d1d8 */
static const void *TripleZoneLightController_typeinfo_bases[] = { /* 0x0042d200 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TripleZoneLightController_typeinfo[2] = { "TripleZoneLightController", TripleZoneLightController_typeinfo_bases }; /* 0x0042d218 */
static const void *DropGateAction_typeinfo_bases[] = {       /* 0x0042d230 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *DropGateAction_typeinfo[2] = { "DropGateAction", DropGateAction_typeinfo_bases };      /* 0x0042d248 */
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
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceOverThunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaRaceEvent_OnAirTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaRaceEvent_OnLapThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaRaceEvent_OnStuntsEndThunk(struct RaceStatusEventInterface *, float, void *, int);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *NationalRaceEvent_vtable[] = {          /* 0x00457a70 */
    (void *)NationalRaceEvent_typeinfo, 0, (void *)NationalRaceEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaRaceEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaRaceEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)NationalRaceEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)NationalRaceEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *NationalRaceEvent_vtable_30[] = {       /* 0x00457ae4 */
    (void *)NationalRaceEvent_typeinfo, (void *)-48, (void *)QuadzillaRaceEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)NationalRaceEvent_OnFinishThunk, (void *)QuadzillaEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)NationalRaceEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)QuadzillaRaceEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)NationalRaceEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)NationalRaceEvent_OnRaceStartThunk, (void *)QuadzillaRaceEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene,
    (void *)NationalRaceEvent_ReadTrackInfo, (void *)NationalRaceEvent_ReadEventInfo,
    (void *)QuadzillaEvent_LoadRacers, (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)QuadzillaEvent_Start,
    (void *)NationalRaceEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaRaceEvent_Exit, (void *)QuadzillaEvent_ArenaCenter,
    (void *)QuadzillaRaceEvent_CloseMenus, (void *)QuadzillaRaceEvent_ShowPopup,
    (void *)QuadzillaRaceEvent_Quit, (void *)QuadzillaEvent_Finish, (void *)QuadzillaRaceEvent_End,
    (void *)QuadzillaEvent_Slot79, (void *)QuadzillaRaceEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)QuadzillaEvent_Scored, (void *)QuadzillaRaceEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)NationalRaceEvent_OnFinish, (void *)QuadzillaEvent_OnRaceOver,
    (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8,
    (void *)NationalRaceEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10,
    (void *)QuadzillaEvent_Iface11, (void *)QuadzillaRaceEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)NationalRaceEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)NationalRaceEvent_OnCountdown,
    (void *)NationalRaceEvent_OnRaceStart, (void *)QuadzillaRaceEvent_OnAirTime,
};
void *NationalRaceObjectMover_vtable[] = {    /* 0x00457c30 */
    (void *)NationalRaceObjectMover_typeinfo, 0, (void *)NationalRaceObjectMover_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)NationalRaceObjectMover_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *FireworkController_vtable[] = {         /* 0x00457cb0 */
    (void *)FireworkController_typeinfo, 0, (void *)FireworkController_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)FireworkController_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *TripleZoneLightController_vtable[] = {  /* 0x00457d30 */
    (void *)TripleZoneLightController_typeinfo, 0, (void *)TripleZoneLightController_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)TripleZoneLightController_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *DropGateAction_vtable[] = {             /* 0x00457db0 */
    (void *)DropGateAction_typeinfo, 0, (void *)DropGateAction_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)DropGateAction_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

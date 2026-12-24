/* QuadzillaScene.cpp - curated reconstruction of TU "QuadzillaScene.cpp"
 * (0x208250-0x20c90f, asserts at 0x42aa40): QuadzillaScene (vtable
 * 0x457050 : BasicScene; see curated/quadzilla_scene.h), the game's
 * level: the racers' starts, mud, weather, terrain zone tracks,
 * championship points, camera flashes and shadows, and the game's
 * trigger actions. Scene.cpp ends before it; the animation manager's TU
 * follows at 0x20c910.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_settings.h"
#include "curated/game_object.h"
#include "curated/quadzilla_scene.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/screen_rain.h"         /* ScreenRain_ctor, ScreenRain_Init */
#include "curated/quadzilla_game.h"     /* QuadzillaGame, EVENT_* */
#include "curated/search_node.h"
#include "curated/particle_emitter.h"   /* ParticleEmitter, Particles, snow */
#include "curated/camera.h"
#include "curated/fog.h"
#include "curated/water.h"
#include "curated/terrain_shadow.h"     /* ProjectedShadow, TerrainShadow */
#include "curated/light.h"
#include "curated/sky_cube.h"
#include "curated/data_access.h"        /* File_Exists */
#include "curated/game_random.h"        /* rand */
#include "curated/hires_meter.h"
#include "curated/psx_render.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                      /* 0x0036fd20 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern float sqrtf(float x);                                                    /* VU0 rsqrt */
extern float cosf(float x);                                                     /* 0x00369120 */
extern float sinf(float x);                                                     /* 0x003693c0 */
extern void *Mem_Calloc(u32 count, u32 size, const char *file, int line);       /* 0x00103d80 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetTreeBounds(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x00167a00 */
extern s32   QuadzillaSettings_RacerCount(struct QuadzillaSettings *self);      /* 0x0021d9f0 */
extern void  HillKing_HillAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                 int entering);                                 /* 0x00220150 */
extern void  Treasure_Action(CollisionObject *other, TriggerObject *trigger, void *data,
                             int entering);                                     /* 0x002d0210 */
extern void  CherryPick_TargetAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                    int entering);                              /* 0x002fc610 */
extern void  Hockey_GoalAction(CollisionObject *other, TriggerObject *trigger, void *data,
                               int entering);                                   /* 0x00335230 */
extern s32   g_waterSimEnabled;                 /* 0x00404f30 */
extern u32   g_mudGroup;                        /* 0x004a71a0 "MUD" (TireCollisionModel.cpp) */
extern char  g_audioDir[];                      /* 0x00405590 "audio\\": the sounds' directory */
extern char  g_rootDir[];                       /* 0x00406030 "" */
extern char  g_audioBase[];                     /* 0x00405480 "audio\\" */

static const char kFile[] = "QuadzillaScene.cpp";
static const char kListFile[] = "ContainerList.h";

#define QUADZILLA_START_VTABLE      (QuadzillaPlayerStart_vtable)
#define QUADZILLA_COLLOBJ_VTABLE    (QuadzillaCollisionObject_vtable)
#define QUADZILLA_COLLOBJS_VTABLE   (QuadzillaCollisionObjects_vtable)
#define QUADZILLA_COLL_CREATION_VTABLE (QuadzillaCollisionObjectsCreation_vtable)
#define QUADZILLA_SCENE_VTABLE      (QuadzillaScene_vtable)
#define WEATHER_EMITTER_VTABLE      (WeatherParticleEmitter_vtable)
#define WEATHER_INFO_VTABLE         (WeatherInfo_vtable)
#define HOCKEY_TRIGACT_VTABLE       (HockeyGoalTriggerAction_vtable)
#define TREASURE_TRIGACT_VTABLE     (TreasureTriggerAction_vtable)
#define CHERRY_TRIGACT_VTABLE       (CherryPickTriggerAction_vtable)
#define HILLTOP_TRIGACT_VTABLE      (HilltopTriggerAction_vtable)
#define ALPHA_TRIGACT_VTABLE        (AlphaTestDecTriggerAction_vtable)
#define QUADZILLA_TRIGACT_CREATION_VTABLE (QuadzillaTriggerActionCreation_vtable)
#define VCALL(o, vp, slot, T)   VIRTUAL_CALL((o), vp, (slot), T)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              ((u8 *)GAME()->settings)
#define SET_EVENT_TYPE()        (*(s32 *)(SETTINGS() + 0x4))
#define SETTINGS_HUMAN          0x554   /* u8 per racer */
#define SETTINGS_TRACK          ((char *)SETTINGS() + 0x584)  /* the track's name */
#define SETTINGS_ATTRACT        0x7d8   /* u8 */
#define EVENT_VIEWS()           (*(s32 *)((u8 *)GAME()->event + 0x88))  /* the views past the first */
#define EV_VIEWS(e)             (*(s32 *)((u8 *)(e) + 0x88))    /* the event's views past the first */
#define EVENT_RACERS()          (*(ToyList **)((u8 *)GAME()->event + 0x40))
#define RACER_QUAD_MODEL(r)     (*(SoultreeNode **)(*(u8 **)((r) + 0x150) + 0x264))
#define RACER_RIDER(r)          (*(u8 **)((r) + 0x884))
#define RACER_RIDER_MODEL(r)    (*(SoultreeNode **)(RACER_RIDER(r) + 4))
#define RACER_WRECKED(r)        (*(s32 *)((r) + 0x7f0))

/* the vector header (static initializer 0x44f1d4, not yet curated) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7440 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7450 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7460 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7470 */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* ---- the game's trigger actions ---- */

/* 0x00208250 (52 B) a trigger action (data: the action): the alpha test
   reference down a step on entering (not below 0) */
void AlphaTestDec_Run(CollisionObject *other, TriggerObject *trigger, void *data, int entering)
{
    AlphaTestDecTriggerAction *self = (AlphaTestDecTriggerAction *)data;
    s32 a;

    if (entering != 0) {
        a = self->alpha - self->step;
        self->alpha = (a > 0) ? a : 0;
    }
}

/* 0x00208290 (96 B) the model's shader animation callback (arg: the
   action): the pixel animation's TEST register gets the alpha
   reference */
int AlphaTestDec_OnPass(void *arg, struct ShaderAnim *anim)
{
    PSXPixelAnimationData *pix = anim->pixelAnim;

    if (pix != NULL) {
        static u64 s_mask = 0xff0;                          /* 0x004a7480, guarded */
        u64 *test = (u64 *)(*(u8 **)((u8 *)pix + 0xc) + 0xe0);

        *test = ((u64)((AlphaTestDecTriggerAction *)arg)->alpha << 4) | (*test & ~s_mask);
    }
    return 0;
}

/* 0x002082f0 (452 B) creation slot 0: the game's kinds, else Toy.cpp's:
   the event's action (king of the hill's hill, a treasure, a hockey goal)
   for the event running */
void QuadzillaTriggerActionCreation_Make(SceneCreation *self, s32 *kind, BasicTriggerAction **out)
{
    void *a;

    if (*kind == TRIGACT_ALPHA_TEST_DEC) {
        a = Mem_New(0x118, kFile, 0x4d);
        if (a != NULL)
            a = (void *)&AlphaTestDecTriggerAction_ctor((AlphaTestDecTriggerAction *)a)->base;
        *out = (BasicTriggerAction *)a;
    } else if (*kind == TRIGACT_CHERRY) {
        a = Mem_New(0x10c, kFile, 0x51);
        if (a != NULL)
            a = (void *)CherryPickTriggerAction_ctor((BasicTriggerAction *)a);
        *out = (BasicTriggerAction *)a;
    } else {
        switch (SET_EVENT_TYPE()) {
        case EVENT_KING_OF_THE_HILL:
            if (*kind == TRIGACT_EVENT) {
                a = Mem_New(0x114, kFile, 0x59);
                if (a != NULL)
                    a = (void *)&HilltopTriggerAction_ctor((HilltopTriggerAction *)a)->base;
                *out = (BasicTriggerAction *)a;
            } else {
                BasicTriggerActionCreation_Make(self, kind, out);
            }
            break;
        case EVENT_TREASURE_HUNT:
            if (*kind == TRIGACT_EVENT) {
                a = Mem_New(0x10c, kFile, 0x61);
                if (a != NULL)
                    a = (void *)TreasureTriggerAction_ctor((BasicTriggerAction *)a);
                *out = (BasicTriggerAction *)a;
            } else {
                BasicTriggerActionCreation_Make(self, kind, out);
            }
            break;
        case EVENT_HOCKEY:
            if (*kind == TRIGACT_EVENT) {
                a = Mem_New(0x10c, kFile, 0x69);
                if (a != NULL)
                    a = (void *)HockeyGoalTriggerAction_ctor((BasicTriggerAction *)a);
                *out = (BasicTriggerAction *)a;
            } else {
                BasicTriggerActionCreation_Make(self, kind, out);
            }
            break;
        default:
            BasicTriggerActionCreation_Make(self, kind, out);
        }
    }
}

/* 0x002084c0 (200 B) creation slot 1: "Hilltop", "Treasure", "Goal" (the
   event's), "Cherry", "AlphaTestDec", else Toy.cpp's kinds */
s32 QuadzillaTriggerActionCreation_TypeOf(SceneCreation *self, const char *name)
{
    if (strcmp(name, "Hilltop") == 0)
        return TRIGACT_EVENT;
    if (strcmp(name, "Cherry") == 0)
        return TRIGACT_CHERRY;
    if (strcmp(name, "Treasure") == 0)
        return TRIGACT_EVENT;
    if (strcmp(name, "Goal") == 0)
        return TRIGACT_EVENT;
    if (!(strcmp(name, "AlphaTestDec")))
        return TRIGACT_ALPHA_TEST_DEC;
    return BasicTriggerActionCreation_TypeOf(self, name);
}

/* 0x00208590 (72 B) */
AlphaTestDecTriggerAction *AlphaTestDecTriggerAction_ctor(AlphaTestDecTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = ALPHA_TRIGACT_VTABLE;
    self->model = NULL;
    self->alpha = 0xff;
    self->step = 10;
    return self;
}

/* 0x002085e0 (96 B) vtable slot 0 */
void AlphaTestDecTriggerAction_Read(AlphaTestDecTriggerAction *self, ParameterBlock *pb,
                                    BasicScene *scene)
{
    ParameterBlock_GetInt(pb, "AlphaStep", 0, &self->step);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* the next first-zone model named name after the last one found (the
   scene's cursor, restarted for a new name) into *out, its trigger moved
   onto it (inlined twice) */
static inline void Action_FindModelTo(QuadzillaScene *scene, const char *name, TriggerObject *trigger,
                                      SoultreeNode **out)
{
    s32 i;
    StandardStaticModel *m;
    SceneObjectList *l;

    if (strcmp(scene->cursorName, name) != 0) {
        scene->cursor = -1;
        strcpy(scene->cursorName, name);
    }
    l = scene->base.zoneModels[0];
    for (i = scene->cursor + 1; i < l->count; i++) {
        m = (StandardStaticModel *)l->items[i];
        if (m != NULL && m->model != NULL && stricmp(m->model->node.name, name) == 0) {
            Vec4 pos, up, look;

            *out = &m->model->node;
            scene->cursor = i;
            Vec4_Default(&look);
            Vec4_Default(&up);
            Vec4_Default(&pos);
            look.x = trigger->orientation[2].x;
            look.y = trigger->orientation[2].y;
            look.z = trigger->orientation[2].z;
            up.x = trigger->orientation[1].x;
            up.y = trigger->orientation[1].y;
            up.z = trigger->orientation[1].z;
            SoultreeObject_GetPositionIn(*out, NULL, &pos);
            TriggerObject_SetShape(trigger, &pos, &trigger->extents, &look, &up, trigger->radius);
            break;
        }
    }
}

/* the same for the alpha-test action: the model found also gets its
   animation variants and the pass callback (data) (inlined) */
static inline void Action_FindModelAlpha(QuadzillaScene *scene, const char *name, TriggerObject *trigger,
                                         SoultreeNode **out, void *data)
{
    s32 i;
    StandardStaticModel *m;
    SceneObjectList *l;

    if (strcmp(scene->cursorName, name) != 0) {
        scene->cursor = -1;
        strcpy(scene->cursorName, name);
    }
    l = scene->base.zoneModels[0];
    for (i = scene->cursor + 1; i < l->count; i++) {
        m = (StandardStaticModel *)l->items[i];
        if (m != NULL && m->model != NULL && stricmp(m->model->node.name, name) == 0) {
            Vec4 pos, up, look;

            *out = &m->model->node;
            scene->cursor = i;
            Vec4_Default(&look);
            Vec4_Default(&up);
            Vec4_Default(&pos);
            look.x = trigger->orientation[2].x;
            look.y = trigger->orientation[2].y;
            look.z = trigger->orientation[2].z;
            up.x = trigger->orientation[1].x;
            up.y = trigger->orientation[1].y;
            up.z = trigger->orientation[1].z;
            SoultreeObject_GetPositionIn(*out, NULL, &pos);
            TriggerObject_SetShape(trigger, &pos, &trigger->extents, &look, &up, trigger->radius);
            {
                RenderableObject_RegisterAnimVariants((RenderableObject *)*out, -1);
                RenderableObject_SetAnimCallback((RenderableObject *)*out, AlphaTestDec_OnPass, data,
                                                 -1);
            }
            break;
        }
    }
}


/* 0x00208640 (436 B) vtable slot 1: the zone model named (its trigger
   moved onto it, its shader's alpha test following the action); fades on
   entering. 0 without a name */
int AlphaTestDecTriggerAction_Setup(AlphaTestDecTriggerAction *self, QuadzillaScene *scene,
                                    TriggerObject *trigger)
{
    if (strcmp(self->base.specificObject, "") == 0)
        return 0;
    Action_FindModelAlpha(scene, self->base.specificObject, trigger, &self->model, self);
    TriggerObject_AddAction(trigger, self, AlphaTestDec_Run);
    return 1;
}

/* 0x00208800 (64 B) */
HilltopTriggerAction *HilltopTriggerAction_ctor(HilltopTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = HILLTOP_TRIGACT_VTABLE;
    self->hill = 1;
    self->model = NULL;
    return self;
}

/* 0x00208840 (96 B) vtable slot 0 */
void HilltopTriggerAction_Read(HilltopTriggerAction *self, ParameterBlock *pb, BasicScene *scene)
{
    ParameterBlock_GetInt(pb, "HillNumber", 0, &self->hill);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x002088a0 (404 B) vtable slot 1: the hill's zone model (its trigger
   moved onto it); king of the hill's on entering. 0 without a name */
int HilltopTriggerAction_Setup(HilltopTriggerAction *self, QuadzillaScene *scene,
                               TriggerObject *trigger)
{
    if (strcmp(self->base.specificObject, "") == 0)
        return 0;
    Action_FindModelTo(scene, self->base.specificObject, trigger, &self->model);
    TriggerObject_AddAction(trigger, self, HillKing_HillAction);
    return 1;
}

/* 0x00208a40 (52 B) */
BasicTriggerAction *CherryPickTriggerAction_ctor(BasicTriggerAction *self)
{
    BasicTriggerAction_ctor(self);
    self->vptr = CHERRY_TRIGACT_VTABLE;
    return self;
}

/* 0x00208a80 (8 B) vtable slot 0 */
int CherryPickTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb, BasicScene *scene)
{
    return BasicTriggerAction_Read(self, pb, scene);
}

/* 0x00208a90 (44 B) vtable slot 1. 1 */
int CherryPickTriggerAction_Setup(BasicTriggerAction *self, BasicScene *scene,
                                  TriggerObject *trigger)
{
    TriggerObject_AddAction(trigger, self, CherryPick_TargetAction);
    return 1;
}

/* 0x00208ac0 (52 B) */
BasicTriggerAction *TreasureTriggerAction_ctor(BasicTriggerAction *self)
{
    BasicTriggerAction_ctor(self);
    self->vptr = TREASURE_TRIGACT_VTABLE;
    return self;
}

/* 0x00208b00 (8 B) vtable slot 0 */
int TreasureTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb, BasicScene *scene)
{
    return BasicTriggerAction_Read(self, pb, scene);
}

/* 0x00208b10 (44 B) vtable slot 1. 1 */
int TreasureTriggerAction_Setup(BasicTriggerAction *self, BasicScene *scene,
                                TriggerObject *trigger)
{
    TriggerObject_AddAction(trigger, self, Treasure_Action);
    return 1;
}

/* 0x00208b40 (52 B) */
BasicTriggerAction *HockeyGoalTriggerAction_ctor(BasicTriggerAction *self)
{
    BasicTriggerAction_ctor(self);
    self->vptr = HOCKEY_TRIGACT_VTABLE;
    return self;
}

/* 0x00208b80 (8 B) vtable slot 0 */
int HockeyGoalTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb, BasicScene *scene)
{
    return BasicTriggerAction_Read(self, pb, scene);
}

/* 0x00208b90 (44 B) vtable slot 1. 1 */
int HockeyGoalTriggerAction_Setup(BasicTriggerAction *self, BasicScene *scene,
                                  TriggerObject *trigger)
{
    TriggerObject_AddAction(trigger, self, Hockey_GoalAction);
    return 1;
}

/* ---- the weather ---- */

/* 0x00208bc0 (124 B) */
WeatherInfo *WeatherInfo_ctor(WeatherInfo *self)
{
    self->vptr = WEATHER_INFO_VTABLE;
    VU0_SET_DEFAULT(&self->color);
    self->emitterCount = 0;
    self->emitters = NULL;
    self->chance = 0.0f;
    strcpy(self->sltName, "NONE");
    self->maxLensDrops = 20;
    self->maxWorldDrops = 100;
    self->color = s_origin;
    self->colorOffsetStart = 0;
    self->colorOffsetStart = 0;                             /* (twice, as the original) */
    self->type = WEATHER_NONE;
    return self;
}

/* 0x00208c40 (116 B) */
WeatherInfo *WeatherInfo_dtor(WeatherInfo *self, short flag)
{
    if (self != NULL) {
        self->vptr = WEATHER_INFO_VTABLE;
        if (self->emitters != NULL)
            Mem_Free(self->emitters, kFile, 0x166);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00208cc0 (768 B) vtable slot 0: "Weather": its chance, the models it
   needs, the drops, colour and kind, the rings or the emitters'
   places. 0 without the section */
int WeatherInfo_Read(WeatherInfo *self, ParameterBlock *pb)
{
    char type[0x40];
    char section[0x40];
    s32 i;

    if (ParameterBlock_SelectSection(pb, "Weather") == 0)
        return 0;
    ParameterBlock_GetFloat(pb, "ChanceOfWeather", 0.0f, &self->chance);
    ParameterBlock_GetString(pb, "SltName", "NONE", self->sltName, 0x40);
    ParameterBlock_GetInt(pb, "MaxLensDrops", 20, &self->maxLensDrops);
    ParameterBlock_GetInt(pb, "MaxWorldDrops", 100, &self->maxWorldDrops);
    ParameterBlock_GetVector(pb, "Color", &s_origin.x, &self->color.x);
    ParameterBlock_GetInt(pb, "ColorOffsetStart", 0, &self->colorOffsetStart);
    ParameterBlock_GetInt(pb, "ColorOffsetEnd", 0, &self->colorOffsetEnd);
    ParameterBlock_GetString(pb, "WeatherType", "NONE", type, 0x40);
    if (stricmp(type, "RAIN") == 0)
        self->type = WEATHER_RAIN;
    else if (stricmp(type, "SNOW") == 0)
        self->type = WEATHER_SNOW;
    ParameterBlock_GetInt(pb, "UseRingEmitters", 0, &self->useRings);
    if (self->useRings != 0) {
        ParameterBlock_GetInt(pb, "NumberOfRings", 4, &self->ringCount);
        ParameterBlock_GetFloat(pb, "RingHeight", 60.0f, &self->ringHeight);
        ParameterBlock_GetFloat(pb, "RingInitialRadius", 50.0f, &self->ringRadius);
        ParameterBlock_GetFloat(pb, "RingDeltaRadius", 50.0f, &self->ringDelta);
        ParameterBlock_GetInt(pb, "RingInitialDivisions", 4, &self->ringDivisions);
    }
    ParameterBlock_GetInt(pb, "NumParticleEmitters", 0, &self->emitterCount);
    if (self->emitterCount > 0 && self->useRings == 0) {
        self->emitters = (WeatherEmitterInfo *)Mem_AllocTemp(self->emitterCount << 5, kFile, 0x18c);
        for (i = 0; i < self->emitterCount; i++) {
            snprintf(section, 0x40, "WeatherEmitter%d", i + 1);
            ParameterBlock_SelectSection(pb, section);
            ParameterBlock_GetVector(pb, "OffsetFromCamera", &s_origin.x, &self->emitters[i].offset.x);
            ParameterBlock_GetInt(pb, "EmitterNumber", 0, &self->emitters[i].group);
            ParameterBlock_GetInt(pb, "InstanceNumber", 0, &self->emitters[i].instance);
        }
    }
    return 1;
}

/* ContainerList.h's methods for the weather emitters (weak copies in
   this TU) */

/* 0x0020c720 (48 B) */
ContainerList *ContainerList_Weather_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x0020c750 (124 B) room for capacity, growing by growBy */
int ContainerList_Weather_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x0020c7d0 (124 B) item added (grown first when full) */
int ContainerList_Weather_Add(ContainerList *self, WeatherEmitter *item)
{
    if (self->count >= self->capacity
        && ContainerList_Weather_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = item;
    self->count++;
    return 1;
}

/* 0x0020c850 (20 B) */
WeatherEmitter *ContainerList_Weather_Get(ContainerList *self, s32 i)
{
    return (WeatherEmitter *)self->items[i];
}

/* 0x0020c870 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_Weather_Grow(ContainerList *self, s32 n)
{
    void **items;
    void **old;

    if (n <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(n << 2, kListFile, 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* 0x00208fc0 (116 B) */
WeatherParticleEmitter *WeatherParticleEmitter_ctor(WeatherParticleEmitter *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = WEATHER_EMITTER_VTABLE;
    ContainerList_Weather_ctor(&self->emitters);
    self->groups = NULL;
    self->camera = NULL;
    ContainerList_Weather_Init(&self->emitters, 1, 8);
    self->ringEmitters = NULL;
    self->ringEmitterCount = 0;
    return self;
}

/* 0x00209040 (212 B) vtable slot 0 */
WeatherParticleEmitter *WeatherParticleEmitter_dtor(WeatherParticleEmitter *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = WEATHER_EMITTER_VTABLE;
        for (i = 0; i < self->emitters.count; i++)
            Mem_Free(ContainerList_Weather_Get(&self->emitters, i), kFile, 0x1b4);
        if (self->ringEmitters != NULL) {
            Mem_FreeUntagged(self->ringEmitters);
            self->ringEmitters = NULL;
        }
        if (&self->emitters != NULL)
            Mem_FreeUntagged(self->emitters.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00209120 (8 B) the scene's emitter groups */
GameObject *WeatherParticleEmitter_SetGroups(WeatherParticleEmitter *self, ToyList *groups)
{
    self->groups = groups;
    return GameObject_Self(&self->base);
}

/* 0x00209130 (8 B) */
void WeatherParticleEmitter_SetCamera(WeatherParticleEmitter *self, struct Camera *camera)
{
    self->camera = camera;
}

/* an emitter's place kept (the direction normalized) and the emitter on
   (inlined twice) */
/* a new weather emitter w (its emitter set) kept at offset: its direction, the list, the
   emitter's bit 2 (the original allocates first, then reads the emitter: C++ new) */
static inline void Weather_Add(WeatherParticleEmitter *self, WeatherEmitter *w, const Vec4 *offset)
{
    w->offset = *offset;
    {
        Vec4 r, t;                      /* the normalized offset, returned by value */

        Vec4_Default(&r);
#ifdef __MWERKS__
        VU0_NORMALIZE(&r, &w->offset);
#else
        {
            float k = 1.0f / sqrtf(w->offset.x * w->offset.x + w->offset.y * w->offset.y
                                   + w->offset.z * w->offset.z);

            r.x = w->offset.x * k;
            r.y = w->offset.y * k;
            r.z = w->offset.z * k;
            r.w = w->offset.w;
        }
#endif
        t = r;
        w->dir = t;
    }
    ContainerList_Weather_Add(&self->emitters, w);
    BIT_OF(w->emitter->flags, 0, 2) = 1;
}

/* 0x00209140 (244 B) the group's instance kept at offset */
void WeatherParticleEmitter_AddInstance(WeatherParticleEmitter *self, s32 group, s32 instance,
                                        const Vec4 *offset)
{
    WeatherEmitter *w = (WeatherEmitter *)Mem_AllocTemp(0x30, kFile, 0x1c9);

    w->emitter = (struct ParticleEmitter *)((SceneParticleEmitter *)self->groups->items[group - 1])
                     ->emitters[instance - 1];
    Weather_Add(self, w, offset);
}

/* 0x00209240 (196 B) e kept at offset */
void WeatherParticleEmitter_Add(WeatherParticleEmitter *self, struct ParticleEmitter *e,
                                const Vec4 *offset)
{
    WeatherEmitter *w = (WeatherEmitter *)Mem_AllocTemp(0x30, kFile, 0x1d6);

    w->emitter = e;
    Weather_Add(self, w, offset);
}

/* 0x00209310 (324 B) vtable slot 12: each emitter at the camera's offset
   while it is ahead, else off */
int WeatherParticleEmitter_Tick(WeatherParticleEmitter *self, float dt)
{
    WeatherEmitter *w;
    Vec4 p;
    s32 i;

    if (self->camera != NULL) {
        for (i = 0; i < self->emitters.count; i++) {
            w = ContainerList_Weather_Get(&self->emitters, i);
            if (VU0_DOT3(&self->camera->dir, &w->dir) < 0.0f) {
                BIT_OF(w->emitter->flags, 0, 2) = 0;
            } else {
                BIT_OF(w->emitter->flags, 0, 2) = 1;
                VEC4_SET(&p, self->camera->pos.x + w->offset.x, self->camera->pos.y + w->offset.y, self->camera->pos.z + w->offset.z, 1.0f);
                ParticleEmitter_SetPosition(w->emitter, &p);
            }
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* ---- QuadzillaScene ---- */

/* 0x00209460 (300 B) the shadows' light at the origin, 150 out */
QuadzillaScene *QuadzillaScene_ctor(QuadzillaScene *self, int active)
{
    s32 i;

    BasicScene_ctor(&self->base, active);
    self->base.base.vptr = QUADZILLA_SCENE_VTABLE;
    VU0_SET_DEFAULT(&self->shadowLightPos);
    VU0_SET_DEFAULT(&self->shadowLightDir);
    self->resetOpacity = 0.2f;
    self->ghostOpacity = 0.4f;
    self->renderRoot = NULL;
    self->weather = NULL;
    self->weatherType = WEATHER_NONE;
    self->screenRain = NULL;
    self->weatherEmitter = NULL;
    self->cursorName[0] = '\0';
    self->cursor = -1;
    self->shadowLightPos = s_origin;
    self->shadowLightDir = s_origin;
    self->shadowDistance = 150.0f;
    self->racerShadows = 0;
    self->splitScreen = 0;
    self->field_64c = 0;
    self->shadowLod = 2;
    self->field_654 = 2;
    self->crowdPresent = 0;
    self->mudTexture = NULL;
    self->champQuadGroup = -1;
    for (i = 0; i < 8; i++) {
        self->zoneTracks[i].dirtAnimChangeTime = 3.4028235e38f;
        self->zoneTracks[i].dirtAnimChangeAmount = 0;
        self->zoneTracks[i].generateTireTrack = 0;
    }
    self->burstDuration = 2.0f;
    self->playerWinBurst = 0.4f;
    self->playerStuntBurst = 0.4f;
    self->aiFinishBurst = 0.3f;
    self->aiStuntWinBurst = 0.3f;
    self->constantFlash = 0.1f;
    return self;
}

/* 0x00209590 (172 B) vtable slot 0: the mud texture's name freed; the
   player's start deleted here (not for an objective event, whose start
   is kept) */
QuadzillaScene *QuadzillaScene_dtor(QuadzillaScene *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QUADZILLA_SCENE_VTABLE;
        if (self->mudTexture != NULL)
            Mem_Free(self->mudTexture, kFile, 0x254);
        if (SET_EVENT_TYPE() != EVENT_OBJECTIVE)
            QuadzillaPlayerStart_dtor((QuadzillaPlayerStart *)self->base.start, 1);
        self->base.start = NULL;
        BasicScene_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00209640 (8 B) vtable slot 28 */
void QuadzillaScene_Clear(QuadzillaScene *self)
{
    BasicScene_Clear(&self->base);
}

/* 0x00209650 (48 B) vtable slot 10: cleared (slot 28) */
QuadzillaScene *QuadzillaScene_Self(QuadzillaScene *self)
{
    VCALL(&self->base, base.vptr, SCENE_SLOT_CLEAR, void (*)(BasicScene *))(&self->base);
    return self;
}

/* 0x00209680 (256 B) vtable slot 30: "Sounds"' "CrowdPresent",
   "Environment"'s mud texture and opacities, then the scene's info */
int QuadzillaScene_LoadInfo(QuadzillaScene *self)
{
    char mud[0x110];
    ParameterBlock *pb = self->base.scn;

    if (ParameterBlock_SelectSection(pb, "Sounds") != 0)
        ParameterBlock_GetInt(self->base.scn, "CrowdPresent", 0, &self->crowdPresent);
    if (ParameterBlock_SelectSection(self->base.scn, "Environment") != 0) {
        ParameterBlock_GetString(self->base.scn, "MudTrackTexture", "NONE", mud, -1);
        ParameterBlock_GetFloat(self->base.scn, "GhostOpacity", 0.4f, &self->ghostOpacity);
        ParameterBlock_GetFloat(self->base.scn, "ResetOpacity", 0.2f, &self->resetOpacity);
    }
    self->mudTexture = (char *)Mem_AllocTemp(strlen(mud) + 1, kFile, 0x273);
    strcpy(self->mudTexture, mud);
    return BasicScene_LoadInfo(&self->base);
}

/* 0x00209780 (8 B) vtable slot 68 */
int QuadzillaScene_CreateLights(QuadzillaScene *self)
{
    return BasicScene_CreateLights(&self->base);
}

/* 0x00209790 (244 B) the environment's particles (1500, VU: 650 in
   batches of 10, 100 each), the environment's node made first when there
   is no quad tree. 0 for "none" */
int QuadzillaScene_CreateParticles(QuadzillaScene *self)
{
    Particles *p;
    BasicScene *s = &self->base;

    if (s->environment == NULL)
        return 1;
    if (strcmp(s->environment->particleTexture, "none") == 0)
        return 0;
    if (g_visibilityQuadTree == NULL) {
        s->useEnvironmentNode = 1;
        VCALL(s, base.vptr, SCENE_SLOT_ENVIRONMENT_NODE, int (*)(BasicScene *))(s);
    }
    p = (Particles *)Mem_New(0x1e0, kFile, 0x28d);
    if (p != NULL)
        p = Particles_ctor(p, 1);
    s->particles = p;
    if (VCALL(s->particles, base.vptr, 0x74,
              Particles *(*)(Particles *, const char *, s32, s32, s32, s32, s32))(
            s->particles, s->environment->particleTexture, 1500, 1, 650, 10, 100) == NULL) {
        VIRTUAL_CALL(&(s->particles)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&s->particles->base);
        s->particles = NULL;
        return 0;
    }
    return 1;
}

/* 0x00209890 (8 B) vtable slot 72 */
int QuadzillaScene_CreateZoneModels(QuadzillaScene *self)
{
    return BasicScene_CreateZoneModels(&self->base);
}

/* 0x002098a0 (8 B) vtable slot 73 */
int QuadzillaScene_CreateAnimations(QuadzillaScene *self)
{
    return BasicScene_CreateAnimations(&self->base);
}

/* path's extension made ext (added when it has none) (inlined five
   times) */
static inline void Str_SetExtension(char *path, const char *ext)
{
    char *dot;

    dot = strrchr(path, '.');
    if (dot != NULL)
        strcpy(dot, ext);
    else
        strcat(path, ext);
}

/* 0x002098b0 (672 B) vtable slot 77: the terrain (".tr2", else ".tri")
   with its detail texture ("<terrain>_d.tga"), coarse at the lower
   detail settings. 0 when neither file exists, 1 without an
   environment */
int QuadzillaScene_CreateTerrain(QuadzillaScene *self)
{
    char path[0x110];
    char texture[0x110];
    Terrain *t;
    s32 coarse;

    if (self->base.environment == NULL)
        return 1;
    snprintf(path, 0x104, "%s%s", self->base.dir, self->base.environment->terrainFile);
    Str_SetExtension(path, ".tr2");
    if (File_Exists(g_fileReader, path) == 0) {
        Str_SetExtension(path, ".tri");
        if (File_Exists(g_fileReader, path) == 0)
            return 0;
    }
    strcpy(texture, self->base.environment->terrainFile);
    Str_SetExtension(texture, "_d.tga");
    coarse = (u8)(*(s32 *)(SETTINGS() + 0x10) >= 2);
    t = (Terrain *)Mem_New(0xdc0, kFile, 0x2c2);
    if (t != NULL)
        t = Terrain_ctor(t, 1);
    self->base.terrain = t;
    self->base.terrain = Terrain_Load(self->base.terrain, path, (void *)1, 8, texture, 0, coarse, 0,
                                      8);
    return 1;
}

/* 0x00209b50 (436 B) vtable slot 78: the water ("WaterFile"; none for
   "none"), its size and detail by quality (0: 120, otherwise 90).
   1 when there is water (or none wanted) */
int QuadzillaScene_CreateWater(QuadzillaScene *self, s32 quality, s32 layers)
{
    char path[0x110];
    PSXWater *w;
    float arg6, scale;
    s32 size;

    if (self->base.environment == NULL)
        return 1;
    if (strcmp(self->base.environment->waterFile, "none") == 0)
        return 1;
    switch (quality) {
    case 0:
        scale = 0.75f;
        size = 0x78;
        arg6 = 5.0f;
        break;
    case 1:
        scale = 0.5f;
        size = 0x5a;
        arg6 = 4.0f;
        break;
    case 2:
        scale = 0.5f;
        size = 0x5a;
        arg6 = 4.0f;
        break;
    case 3:
    case 4:
        scale = 0.5f;
        size = 0x5a;
        arg6 = 4.0f;
        break;
    default:
        scale = 0.0f;
        size = 0x5a;
        arg6 = 4.0f;
        break;
    }
    snprintf(path, 0x104, "%s%s", self->base.dir, self->base.environment->waterFile);
    if (File_Exists(g_fileReader, path) != 0) {
        w = (PSXWater *)Mem_New(0x450, kFile, 0x2f8);
        if (w != NULL)
            w = PSXWater_ctor(w, 1);
        self->base.water = w;
        VCALL(self->base.water, water.base.vptr, 0x74,
              PSXWater *(*)(PSXWater *, const char *, void *, s32, s32, s32, float, float))(
            self->base.water, path, g_lightManager, layers, size, 0, arg6, scale);
    }
    if (self->base.water == NULL)
        return 0;
    return 1;
}

/* 0x00209d10 (144 B) vtable slot 79: the base's displacement, then the
   fog given to it and the water's simulation off */
int QuadzillaScene_CreateWaterDisplacement(QuadzillaScene *self, s32 arg, s32 count)
{
    if (strcmp(self->base.environment->waterFile, "none") == 0)
        return 1;
    if (BasicScene_CreateWaterDisplacement(&self->base, arg, count) != 0) {
        *(Fog **)((u8 *)self->base.waterDisplacement + 0x38) = self->base.distanceFog;
        g_waterSimEnabled = 0;
        return 1;
    }
    return 0;
}

/* 0x00209da0 (8 B) vtable slot 35 */
void QuadzillaScene_LoadDynamicModels(QuadzillaScene *self)
{
    BasicScene_LoadDynamicModels(&self->base);
}

/* 0x00209db0 (8 B) vtable slot 80 */
int QuadzillaScene_CreateEcoSystem(QuadzillaScene *self)
{
    return BasicScene_CreateEcoSystem(&self->base);
}

/* 0x00209dc0 (8 B) the sky cubes without the VU */
int QuadzillaScene_CreateSkyCubes(QuadzillaScene *self)
{
    return BasicScene_CreateSkyCubes(&self->base, 0);
}

/* a weather turned on by a draw against its chance (inlined) */
static inline bool Weather_Happens(const QuadzillaScene *s)
{
    return (float)rand() * 4.656613e-10f <= s->weather->chance;
}

/* 0x00209dd0 (1076 B) the weather: on its chance missing, the models it
   needs hidden; the screen's rain; else emitters kept around the camera
   (rings of snow, or the toy file's emitters at their offsets). 0
   without weather */
int QuadzillaScene_CreateWeather(QuadzillaScene *self)
{
    s32 i;
    WeatherInfo *w;
    GameObject *e;
    s32 total;
    GameObject **arr;
    s32 div, k, j;
    float r, step, a;

    if (self->weather == NULL)
        goto fail;
    {
        bool on = Weather_Happens(self);

        if (on) {
        if (self->weather->emitterCount > 0 || self->weather->useRings != 0) {
            WeatherParticleEmitter *we;

            we = (WeatherParticleEmitter *)Mem_New(0x58, kFile, 0x339);
            if (we != NULL)
                we = WeatherParticleEmitter_ctor(we, 1);
            self->weatherEmitter = we;
            WeatherParticleEmitter_SetGroups(self->weatherEmitter, self->base.particleEmitters);
            if (self->weatherEmitter == NULL) {
                /* (the release of a NULL emitter, as the original) */
                VIRTUAL_CALL(&(self->weatherEmitter)->base, vptr, GO_SLOT_RELEASE,
                             void (*)(GameObject *))(&self->weatherEmitter->base);
                self->weatherEmitter = NULL;
            } else {
        w = self->weather;
        if (w->useRings != 0) {
            {
                s32 d = w->ringDivisions;

                for (total = 0, i = 0; i < w->ringCount; i++) {
                    total += d;
                    d <<= 1;
                }
            }
            arr = (GameObject **)Mem_Alloc(total << 2, kFile, 0x34d);
            for (i = 0; i < total; i++) {
                e = (GameObject *)Mem_New(0x260, kFile, 0x350);
                if (e != NULL)
                    e = (__typeof__(e))(GameObject *)SnowParticleEmitter_ctor((SnowParticleEmitter *)e, 1);
                arr[i] = (__typeof__(arr[i]))e;
                SnowParticleEmitter_Setup((SnowParticleEmitter *)arr[i], self->base.particles,
                                          "snow.emt", NULL, NULL);
                GameObject_AddChild(&self->weatherEmitter->base, arr[i], 0x402);
            }
            k = 0;
            self->weatherEmitter->ringEmitters = arr;
            self->weatherEmitter->ringEmitterCount = total;
            div = self->weather->ringDivisions;
            r = self->weather->ringRadius;
            for (j = 0; j < self->weather->ringCount; j++) {
                step = 6.2831855f / (float)div;
                for (i = 0; i < div; i++) {
                    Vec4 offset;

                    Vec4_Default(&offset);
                    a = (float)i * step;
                    offset.x = r * cosf(a);
                    offset.z = r * sinf(a);
                    offset.y = self->weather->ringHeight;
                    WeatherParticleEmitter_Add(self->weatherEmitter, (struct ParticleEmitter *)arr[k],
                                               &offset);
                    k++;
                }
                div <<= 1;
                r += self->weather->ringDelta;
            }
        } else {
            for (i = 0; i < self->weather->emitterCount; i++) {
                WeatherEmitterInfo *info = &self->weather->emitters[i];

                WeatherParticleEmitter_AddInstance(self->weatherEmitter, info->group, info->instance,
                                                   &info->offset);
            }
        }
            }
        } else if (stricmp(self->weather->sltName, "screenrain") == 0) {
            e = (GameObject *)Mem_New(0xc0, kFile, 0x37c);
            if (e != NULL)
                e = (__typeof__(e))ScreenRain_ctor((struct ScreenRain *)e, 1);
            self->screenRain = (__typeof__(self->screenRain))e;
            {
                WeatherInfo *wi = self->weather;
                ScreenRain_Init(self->screenRain, wi->maxLensDrops, wi->maxWorldDrops, &wi->color,
                                wi->colorOffsetStart, wi->colorOffsetEnd);
                return 1;
            }
        }
        self->weatherType = self->weather->type;
    } else {
        __typeof__(self->base.zoneModels[0]) l = self->base.zoneModels[0];

        for (i = 0; i < l->count; i++) {
            __typeof__(((StandardStaticModel *)0)->model) model;

            model = ((StandardStaticModel *)l->items[i])->model;
            if (model != NULL && stricmp(model->node.name, self->weather->sltName) == 0)
                VCALL(&model->node, vptr, ST_SLOT_DEACTIVATE, void (*)(SoultreeNode *))(
                    &model->node);
        }
    }
    }
    return 1;
fail:
    return 0;
}

/* 0x0020a210 (136 B) the weather's values (once); 0 (as the original) */
int QuadzillaScene_LoadWeather(QuadzillaScene *self)
{
    WeatherInfo *w;

    if (self->weather == NULL) {
        w = (WeatherInfo *)Mem_New(0xa0, kFile, 0x3a3);
        if (w != NULL)
            w = WeatherInfo_ctor(w);
        self->weather = w;
        if (VCALL(self->weather, vptr, 0x08, int (*)(WeatherInfo *, ParameterBlock *))(
                self->weather, self->base.scn) == 0) {
            WeatherInfo_dtor(self->weather, 1);
            self->weather = NULL;
            return 0;
        }
    }
    return 0;
}

/* 0x0020a2a0 (220 B) the eight terrain zones' tracks ("TerrainZone<n>"). 1 */
int QuadzillaScene_LoadZoneTracks(QuadzillaScene *self)
{
    char section[0x40];
    s32 i;

    for (i = 1; i <= 8; i++) {
        snprintf(section, 0x40, "TerrainZone%d", i);
        if (!ParameterBlock_SelectSection(self->base.scn, section))
            continue;
        ParameterBlock_GetFloat(self->base.scn, "DirtAnimChangeTime", 3.4028235e38f,
                                &self->zoneTracks[i - 1].dirtAnimChangeTime);
        ParameterBlock_GetInt(self->base.scn, "DirtAnimChangeAmount", 0,
                              &self->zoneTracks[i - 1].dirtAnimChangeAmount);
        ParameterBlock_GetInt(self->base.scn, "GenerateTireTrack", 0,
                              &self->zoneTracks[i - 1].generateTireTrack);
    }
    return 1;
}

/* 0x0020a380 (248 B) "CameraFlash": the crowd's camera flashes. 1 */
int QuadzillaScene_LoadCameraFlash(QuadzillaScene *self)
{
    ParameterBlock *pb = self->base.scn;

    if (ParameterBlock_SelectSection(pb, "CameraFlash") != 0) {
        ParameterBlock_GetFloat(self->base.scn, "BurstDuration", 2.0f, &self->burstDuration);
        ParameterBlock_GetFloat(self->base.scn, "PlayerWinBurstPercent", 0.4f,
                                &self->playerWinBurst);
        ParameterBlock_GetFloat(self->base.scn, "PlayerStuntBurstPercent", 0.4f,
                                &self->playerStuntBurst);
        ParameterBlock_GetFloat(self->base.scn, "AIFinishBurstPercent", 0.3f,
                                &self->aiFinishBurst);
        ParameterBlock_GetFloat(self->base.scn, "AIStuntWinBurstPercent", 0.3f,
                                &self->aiStuntWinBurst);
        ParameterBlock_GetFloat(self->base.scn, "ConstantFlashPercent", 0.1f,
                                &self->constantFlash);
    }
    return 1;
}

/* 0x0020a480 (856 B) set for the event's views: per view shadows when
   split, the shadows' reach, the fog's distance (and density) and the
   sky and sun flares by the views and the crowd */
void QuadzillaScene_SetupForEvent(QuadzillaScene *self)
{
    u8 *event = (u8 *)GAME()->event;
    float far;
    s32 i;
    s32 one;

    self->splitScreen = EV_VIEWS(event) > 0 && SET_EVENT_TYPE() != EVENT_HOCKEY;
    self->shadowDistance = SET_EVENT_TYPE() == EVENT_HOCKEY ? 250.0f : 150.0f;
    if (self->base.distanceFog != NULL) {
        switch (EV_VIEWS(event)) {
        case 0:
            far = (self->crowdPresent != 0) ? 1600.0f : 768.0f;
            break;
        case 1:
        case 2:
            far = (self->crowdPresent != 0) ? 768.0f : 300.0f;
            self->base.distanceFog->density = FMAX(0.75f, self->base.distanceFog->density);
            break;
        case 3:
            far = 300.0f;
            self->base.distanceFog->density = 1.0f;
            break;
        case 4:
            far = 300.0f;
            self->base.distanceFog->density = 1.0f;
            break;
        default:
            far = 300.0f;
            self->base.distanceFog->density = 1.0f;
            break;
        }
        if (SET_EVENT_TYPE() == EVENT_TRAINING || SET_EVENT_TYPE() == EVENT_HOCKEY)
            far = 1600.0f;
        Fog_SetRange(self->base.distanceFog, far, 64.0f, 64.0f);
    }
    switch (EV_VIEWS(event)) {
    case 1:
    case 2:
        BIT_OF(self->base.flags4f8, 0, 1) = (self->crowdPresent != 0) ^ 1;
        break;
    case 3:
    case 4:
        BIT_OF(self->base.flags4f8, 0, 1) = 0;
        break;
    default:
        BIT_OF(self->base.flags4f8, 0, 1) = 1;
        break;
    }
    if (SET_EVENT_TYPE() == EVENT_TRAINING || SET_EVENT_TYPE() == EVENT_HOCKEY)
        BIT_OF(self->base.flags4f8, 0, 1) = 0;
    if (self->base.sunFlares != NULL) {
        one = 0;
        if (EV_VIEWS(event) != 0) {
            i = 0;
        } else {
            one = 1;
            i = 0;
        }
        for (i = i; i < self->base.sunFlareCount; i++) {
            if (one && BIT_OF(self->base.flags4f8, 0, 1))
                VCALL((GameObject *)self->base.sunFlares[i], vptr, GO_SLOT_ACTIVATE, void (*)(GameObject *))((GameObject *)self->base.sunFlares[i]);
            else
                VCALL((GameObject *)self->base.sunFlares[i], vptr, GO_SLOT_DEACTIVATE, void (*)(GameObject *))((GameObject *)self->base.sunFlares[i]);
        }
    }
}

/* 0x0020a7e0 (76 B) vtable slot 39: the starts, championship, weather,
   zone tracks and flashes, then the toy file */
int QuadzillaScene_LoadToy(QuadzillaScene *self)
{
    QuadzillaScene_LoadStartPositions(self);
    QuadzillaScene_LoadChampionship(self);
    QuadzillaScene_LoadWeather(self);
    QuadzillaScene_LoadZoneTracks(self);
    QuadzillaScene_LoadCameraFlash(self);
    return BasicScene_LoadToy(&self->base);
}

/* 0x0020a830 (8 B) vtable slot 63: (the starts come with the toy
   file) */
int QuadzillaScene_LoadStart(QuadzillaScene *self)
{
    return 0;
}

/* 0x0020a840 (136 B) the racers' starts; 0 without a file or when they
   do not read */
int QuadzillaScene_LoadStartPositions(QuadzillaScene *self)
{
    QuadzillaPlayerStart *s;

    if (self->base.start == NULL) {
        s = (QuadzillaPlayerStart *)Mem_New(0x40, kFile, 0x45c);
        if (s != NULL)
            s = QuadzillaPlayerStart_ctor(s);
        self->base.start = &s->base;
    }
    if (self->base.scn == NULL
        || VCALL(self->base.start, vptr, 0x08, int (*)(PlayerStart *, ParameterBlock *))(
               self->base.start, self->base.scn) == 0)
        return 0;
    return 1;
}

/* 0x0020a8d0 (320 B) "ChampionshipInfo": the quad group and the five
   places' points. 0 without the section */
int QuadzillaScene_LoadChampionship(QuadzillaScene *self)
{
    char key[0x40];
    s32 i;

    if (ParameterBlock_SelectSection(self->base.scn, "ChampionshipInfo") == 0)
        return 0;
    ParameterBlock_GetInt(self->base.scn, "ChampQuadGroup", -1, &self->champQuadGroup);
    for (i = 0; i < 5; i++) {
        snprintf(key, 0x40, "AmNormalPoints%d", i + 1);
        ParameterBlock_GetInt(self->base.scn, key, 0, &self->amNormalPoints[i]);
        snprintf(key, 0x40, "AmHardPoints%d", i + 1);
        ParameterBlock_GetInt(self->base.scn, key, 0, &self->amHardPoints[i]);
        snprintf(key, 0x40, "ProNormalPoints%d", i + 1);
        ParameterBlock_GetInt(self->base.scn, key, 0, &self->proNormalPoints[i]);
        snprintf(key, 0x40, "ProHardPoints%d", i + 1);
        ParameterBlock_GetInt(self->base.scn, key, 0, &self->proHardPoints[i]);
    }
    return 1;
}

/* an object a child of the render root when there is one (inlined) */
static inline void Render_Add(QuadzillaScene *self, void *o, u32 events)
{
    if (o != NULL)
        GameObject_AddChild(self->renderRoot, (GameObject *)o, events);
}

/* 0x0020aa10 (1000 B) what is drawn, under a root made once: the spaces,
   lights, displacement, sky, fog, terrain, models, colliders, toys,
   weather, emitters, particles, shadows, flares, the count extra objects,
   triggers, water, eco system, sounds and screen rain */
QuadzillaScene *QuadzillaScene_MakeRenderList(QuadzillaScene *self, GameObject **extra, s32 count)
{
    GameObject *root;
    BasicScene *s = &self->base;
    s32 i;

    if (self->renderRoot == NULL) {
        root = (GameObject *)Mem_New(0x30, kFile, 0x491);
        if (root != NULL)
            root = GameObject_ctor(root, 1);
        self->renderRoot = root;
        GameObject_AddChild(&s->base, self->renderRoot, GOEVENT_ALL);
    }
    Render_Add(self, s->spaces, GOEVENT_ALL);
    Render_Add(self, s->lights, 2);
    Render_Add(self, s->waterDisplacement, GOEVENT_ALL);
    if (s->skyCubes != NULL)
        GameObject_AddChild(self->renderRoot, (GameObject *)s->skyCubes[0], GOEVENT_ALL);
    Render_Add(self, s->distanceFog, GOEVENT_ALL);
    Render_Add(self, s->terrain, GOEVENT_ALL);
    if (s->zoneModels != NULL)
        for (i = 0; i < s->zoneCount; i++)
            GameObject_AddChild(self->renderRoot, &s->zoneModels[i]->base, 0x402);
    if (s->zoneColliders != NULL)
        for (i = 0; i < s->zoneCount; i++)
            GameObject_AddChild(self->renderRoot, &s->zoneColliders[i]->base, 0x402);
    Render_Add(self, s->animations, GOEVENT_ALL);
    Render_Add(self, s->dynamicModels, GOEVENT_ALL);
    Render_Add(self, self->weatherEmitter, 2);
    Render_Add(self, s->particleEmitters, 0x402);
    Render_Add(self, s->particles, GOEVENT_ALL);
    if (s->shadowCount > 0) {
        for (i = 0; i < s->shadowCount; i++) {
            Render_Add(self, s->shadowCasters[i], GOEVENT_ALL);
            Render_Add(self, s->shadowReceivers[i], GOEVENT_ALL);
            Render_Add(self, s->terrainShadows[i], GOEVENT_ALL);
        }
    }
    if (s->sunFlares != NULL)
        for (i = 0; i < s->sunFlareCount; i++)
            GameObject_AddChild(self->renderRoot, (GameObject *)s->sunFlares[i], GOEVENT_ALL);
    for (i = 0; i < count; i++)
        GameObject_AddChild(self->renderRoot, extra[i], 0xfffffffd);
    Render_Add(self, s->triggers, GOEVENT_ALL);
    Render_Add(self, s->water, 0x402);
    Render_Add(self, s->ecoSystem, 0x402);
    Render_Add(self, s->ambientSounds, 2);
    Render_Add(self, s->soultreeSounds, 2);
    Render_Add(self, s->collisionSounds, 0);
    Render_Add(self, s->driveOnSounds, 0);
    Render_Add(self, self->screenRain, GOEVENT_ALL);
    return self;
}

/* 0x0020ae00 (168 B) vtable slot 40: the triggers with the game's
   actions (released only when none were read) */
void QuadzillaScene_LoadTriggers(QuadzillaScene *self)
{
    SceneCreation creation;
    ToyList *l;

    if (self->base.triggers == NULL) {
        l = (ToyList *)Mem_New(0x38, kFile, 0x511);
        if (l != NULL)
            l = Triggers_ctor(l, 1);
        self->base.triggers = l;
    }
    creation.vptr = QUADZILLA_TRIGACT_CREATION_VTABLE;
    if (VCALL(self->base.triggers, base.vptr, TOYLIST_SLOT_LOAD,
              int (*)(ToyList *, BasicScene *, ParameterBlock *, SceneCreation *, s32))(
            self->base.triggers, &self->base, self->base.scn, &creation, 0) == 0
        && self->base.triggers->count == 0) {
        VIRTUAL_CALL(&(self->base.triggers)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
            &self->base.triggers->base);
        self->base.triggers = NULL;
    }
}

/* 0x0020aeb0 (8 B) vtable slot 23 */
int QuadzillaScene_KeyDown(QuadzillaScene *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base.base, a, b);
}

/* 0x0020aec0 (200 B) p is within margin of the terrain's edges (or off
   it) */
int QuadzillaScene_IsOffTerrain(QuadzillaScene *self, float margin, const Vec4 *p)
{
    EnvironmentInfo *e = self->base.environment;

    return p->x < margin * e->widthScale ||
                p->x > e->widthScale * (e->terrainWidth * 256.0f - margin) ||
                p->z < margin * e->breadthScale ||
                p->z > e->breadthScale * (e->terrainBreadth * 256.0f - margin);
}

/* a vector's x, y and z times k, w 1, as a temporary */
struct Vec4Times : Vec4 {
    Vec4Times(const Vec4 &v, float k) { VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};
static inline float Vec4_Len3(const Vec4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline void Vec4_Add3(Vec4 *c, const Vec4 &a)
{
    c->x += a.x;
    c->y += a.y;
    c->z += a.z;
}

/* 0x0020af90 (720 B) with a crowd, the centre of the camera flash
   models ("cameraflash") and half their spread across x, z; 0 without
   any */
int QuadzillaScene_CrowdCenter(QuadzillaScene *self, Vec4 *center, float *radius)
{
    Vec4 sum, p;
    float minX, minZ, maxX, maxZ;
    s32 n, z, i;

    if (self->crowdPresent == 0)
        return 0;
    n = 0;
    sum = s_origin;
    minX = minZ = 3.4028235e38f;
    maxX = maxZ = 0.0f;
    Vec4_Default(&p);
    for (z = 0; z < self->base.zoneCount; z++) {
        for (i = 0; i < self->base.zoneModels[z]->count; i++) {
            RenderableObject *model;

            model = ((StandardStaticModel *)self->base.zoneModels[z]->items[i])->model;
            if (strstr(model->node.name, "cameraflash") == NULL)
                continue;
            SoultreeObject_GetPositionIn(&model->node, NULL, &p);
            Vec4_Add3(&sum, p);
            minX = FMIN(minX, p.x);
            minZ = FMIN(minZ, p.z);
            maxX = FMAX(maxX, p.x);
            maxZ = FMAX(maxZ, p.z);
            n++;
        }
    }
    if (!(n <= 0)) {
        *center = Vec4Times(sum, 1.0f / (float)n);
        *radius = Vec4_Len3(Vec4Diff(Vec4Make(maxX, 0.0f, maxZ, 0.0f), Vec4Make(minX, 0.0f, minZ, 0.0f))) / 2.0f;
        return 1;
    }
    return 0;
}

/* 0x0020b260 (64 B) vtable slot 93: the sounds from "audio\\" */
int QuadzillaScene_UseGlobalSounds(QuadzillaScene *self)
{
    snprintf(g_audioDir, 0x104, "%s%s", g_rootDir, g_audioBase);
    return 1;
}

/* 0x0020b2a0 (64 B) vtable slot 94: from "tracks\audio\\" */
int QuadzillaScene_UseTrackSounds(QuadzillaScene *self)
{
    snprintf(g_audioDir, 0x104, "%s%s", "tracks\\", g_audioBase);
    return 1;
}

/* 0x0020b2e0 (144 B) vtable slot 76: each zone's collision objects made */
int QuadzillaScene_CreateColliders(QuadzillaScene *self)
{
    SceneObjectList *l;
    s32 i;

    if (self->base.zoneColliders == NULL)
        return 1;
    for (i = 0; i < self->base.zoneCount; i++) {
        self->base.zone = i;
        l = self->base.zoneColliders[i];
        if (l->count > 0)
            VCALL(l, base.vptr, OBJLIST_SLOT_CREATE, int (*)(SceneObjectList *, BasicScene *))(
                l, &self->base);
    }
    return 1;
}

/* 0x0020b370 (324 B) vtable slot 33: each zone's collision objects, the
   game's (mud) kind */
void QuadzillaScene_LoadZoneColliders(QuadzillaScene *self)
{
    SceneCreation creation;
    SceneObjectList *l;
    s32 i, made;

    made = 0;
    creation.vptr = QUADZILLA_COLL_CREATION_VTABLE;
    self->base.zoneColliders = (SceneObjectList **)Mem_Alloc(self->base.zoneCount << 2, kFile,
                                                             0x59a);
    for (i = 0; i < self->base.zoneCount; i++) {
        l = (SceneObjectList *)Mem_New(0x38, kFile, 0x59c);
        if (l != NULL)
            l = QuadzillaCollisionObjects_ctor(l, 1);
        self->base.zoneColliders[i] = l;
        l = self->base.zoneColliders[i];
        if (VCALL(l, base.vptr, OBJLIST_SLOT_LOAD,
                  int (*)(SceneObjectList *, ParameterBlock *, ZoneInfo *, SceneCreation *))(
                l, self->base.scn, &self->base.zones[i], &creation) == 0) {
            VIRTUAL_CALL(&(self->base.zoneColliders[i])->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
                &self->base.zoneColliders[i]->base);
            self->base.zoneColliders[i] = NULL;
        } else {
            made++;
        }
    }
    if (made == 0) {
        Mem_FreeUntagged(self->base.zoneColliders);
        self->base.zoneColliders = NULL;
    }
}

/* 0x0020b4c0 (52 B) */
SceneObjectList *QuadzillaCollisionObjects_ctor(SceneObjectList *self, int active)
{
    CollisionObjects_ctor(self, active);
    self->base.vptr = QUADZILLA_COLLOBJS_VTABLE;
    return self;
}

/* 0x0020b500 (476 B) vtable slot 27: the zone's objects (sections as
   CollisionObjects_Load names them), each made by creation of its
   "StaticType". 0 without objects */
int QuadzillaCollisionObjects_Load(SceneObjectList *self, ParameterBlock *pb, ZoneInfo *zone,
                                   SceneCreation *creation)
{
    char type[0x104];
    char section[0x104];
    BasicCollisionObject *o;
    s32 kind, i;

    self->count = zone->objectCount;
    if (zone->objectCount == 0)
        return 0;
    self->items = (void **)Mem_Alloc(self->count << 2, kFile, 0x5c0);
    for (i = 0; i < self->count; i++) {
        if (zone->flags & ZONEF_OBJECT_NAMES) {
            if (BIT_OF(zone->flags, 0, 2))
                snprintf(section, 0x104, "Object%d", i + 1);
            else
                snprintf(section, 0x104, "%s-Object%d", zone->name, i + 1);
        } else if (BIT_OF(zone->flags, 0, 2)) {
            snprintf(section, 0x104, "Model%d", i + 1);
        } else {
            snprintf(section, 0x104, "%s-Model%d", zone->name, i + 1);
        }
        if (ParameterBlock_SelectSection(pb, section) == 0)
            continue;
        ParameterBlock_GetString(pb, "StaticType", "Standard", type, -1);
        kind = VCALL(creation, vptr, CREATION_SLOT_TYPE_OF, s32 (*)(SceneCreation *, const char *))(
            creation, type);
        VCALL(creation, vptr, CREATION_SLOT_MAKE, void (*)(SceneCreation *, s32 *, void **))(
            creation, &kind, &self->items[i]);
        o = (BasicCollisionObject *)self->items[i];
        VCALL(o, vptr, COLLOBJ_SLOT_READ, void (*)(BasicCollisionObject *, ParameterBlock *))(o, pb);
    }
    return 1;
}

/* 0x0020b6e0 (116 B) creation slot 0: a QuadzillaCollisionObject of
   kind */
void QuadzillaCollisionObjectsCreation_Make(SceneCreation *self, s32 *kind,
                                            BasicCollisionObject **out)
{
    BasicCollisionObject *o;

    if ((o = (BasicCollisionObject *)Mem_New(0x10, kFile, 0x5ea)) != NULL) {
        BasicCollisionObject_ctor(o);
        o->vptr = QUADZILLA_COLLOBJ_VTABLE;
    }
    *out = o;
    (*out)->type = *kind;
}

/* 0x0020b760 (128 B) vtable slot 28: each object made. 1 */
int QuadzillaCollisionObjects_Create(SceneObjectList *self, BasicScene *scene)
{
    BasicCollisionObject *o;
    s32 i;

    for (i = 0; i < self->count; i++) {
        o = (BasicCollisionObject *)self->items[i];
        VCALL(o, vptr, COLLOBJ_SLOT_CREATE, int (*)(BasicCollisionObject *, BasicScene *))(o,
                                                                                          scene);
    }
    return 1;
}

/* 0x0020b7e0 (188 B) vtable slot 1: made as the base; one named
   "<track>MUD..." joins the mud group */
int QuadzillaCollisionObject_Create(BasicCollisionObject *self, BasicScene *scene)
{
    char name[0x110];
    int other;

    strcpy(name, SETTINGS_TRACK);
    strcat(name, "MUD");
    other = strncasecmp(self->data->base.name, name, strlen(name)) == 0;
    if (BasicCollisionObject_Create(self, scene) != 0) {
        if (self->object != NULL && other != 0)
            self->object->field_80 |= g_mudGroup;
        return 1;
    }
    return 0;
}

/* 0x0020b8a0 (188 B) the shadows' light: the scene's sun (else from
   (1000, 1000, 1000) along (-0.3, -0.3, -0.3)), shadows out to far. 1 */
int QuadzillaScene_SetShadowLight(QuadzillaScene *self, float far)
{
    LightEmitter *sun = LightManager_FindByType(g_lightManager, 2);

    if (sun != NULL)
        {
        self->shadowLightDir.x = *(float *)((u8 *)sun + 0x78);
        self->shadowLightDir.y = *(float *)((u8 *)sun + 0x7c);
        self->shadowLightDir.z = *(float *)((u8 *)sun + 0x80);
        self->shadowLightPos.x = *(float *)((u8 *)sun + 0x6c);
        self->shadowLightPos.y = *(float *)((u8 *)sun + 0x70);
        self->shadowLightPos.z = *(float *)((u8 *)sun + 0x74);
    }
    else
        {
        {
            Vec4 t;

            t.x = 1000.0f;
            t.y = 1000.0f;
            t.z = 1000.0f;
            t.w = 1.0f;
            self->shadowLightPos = t;
        }
        {
            Vec4 t;

            t.x = -0.3f;
            t.y = -0.3f;
            t.z = -0.3f;
            t.w = 1.0f;
            self->shadowLightDir = t;
        }
    }
    self->shadowDistance = far;
    return 1;
}

/* 0x0020b960 (384 B) the racers' shadows: the first n cast by their quads
   (with the riders at lod a3), the next m too (riders at a5), then the
   same count again for the riders alone */
int QuadzillaScene_CreateRacerShadows(QuadzillaScene *self, s32 n, s32 lod, s32 m, s32 lod2)
{
    u8 **racers = (u8 **)EVENT_RACERS()->items;
    s32 i;

    self->racerShadows = n + m;
    self->shadowLod = lod;
    for (i = 0; i < n; i++) {
        QuadzillaScene_AddShadow(self, RACER_QUAD_MODEL(racers[i]), 2);
        if (lod != 0 && RACER_RIDER(racers[i]) != NULL)
            ProjectedShadow_AddCaster(self->base.shadowCasters[i],
                                      (RenderableObject *)RACER_RIDER_MODEL(racers[i]), lod);
    }
    for (; n < self->racerShadows; n++) {
        QuadzillaScene_AddShadow(self, RACER_QUAD_MODEL(racers[n]), 2);
        if (lod2 != 0 && RACER_RIDER(racers[n]) != NULL)
            ProjectedShadow_AddCaster(self->base.shadowCasters[n],
                                      (RenderableObject *)RACER_RIDER_MODEL(racers[n]), lod2);
    }
    for (i = 0; i < self->racerShadows; i++)
        QuadzillaScene_AddShadow(self, NULL, lod);
    return 1;
}

/* 0x0020bae0 (108 B) n shadows of nothing yet */
int QuadzillaScene_AddEmptyShadows(QuadzillaScene *self, s32 n, s32 a)
{
    s32 i;

    self->field_654 = a;
    for (i = 0; i < n; i++)
        QuadzillaScene_AddShadow(self, NULL, 2);
    return 1;
}

/* 0x0020bb50 (460 B) a shadow: its caster ("shadowCaster<n>"), receiver
   and terrain receiver, lit by the shadows' light, cast by target (at
   lod) when given. 0 when a part does not load */
int QuadzillaScene_AddShadow(QuadzillaScene *self, SoultreeNode *target, s32 lod)
{
    char name[0x80];
    ProjectedShadow *s;
    ObjectShadow *o;
    TerrainShadow *t;
    s32 i = self->base.shadowCount;

    s = (ProjectedShadow *)Mem_New(0x170, kFile, 0x66f);
    if (s != NULL)
        s = ProjectedShadow_ctor(s, 1);
    self->base.shadowCasters[i] = s;
    snprintf(name, 0x80, "shadowCaster%d", i + 1);
    self->base.shadowCasters[i] = ProjectedShadow_Load(self->base.shadowCasters[i], name);
    if (self->base.shadowCasters[i] != NULL) {
        snprintf(name, 0x80, "shadowReceiver%d", i + 1);
        o = (ObjectShadow *)Mem_New(0x378, kFile, 0x676);
        if (o != NULL)
            o = ObjectShadow_ctor(o, 1);
        if ((self->base.shadowReceivers[i] = ObjectShadow_Init(o, self->base.shadowCasters[i], name)) == NULL)
            return 0;
        if (self->base.terrain != NULL) {
            snprintf(name, 0x80, "terrainShadowReceiver%d", i + 1);
            t = (TerrainShadow *)Mem_New(0x260, kFile, 0x67d);
            if (t != NULL)
                t = TerrainShadow_ctor(t, 1);
            if ((self->base.terrainShadows[i] = TerrainShadow_Init(t, self->base.terrain,
                                                              self->base.shadowCasters[i], name)) == NULL)
                return 0;
        }
    } else {
        return 0;
    }
    ProjectedShadow_SetLight(self->base.shadowCasters[i], &self->shadowLightPos,
                             &self->shadowLightDir, 3);
    if (target != NULL)
        ProjectedShadow_AddCaster(self->base.shadowCasters[i], (RenderableObject *)target, lod);
    self->base.shadowCount++;
    return 1;
}

/* 0x0020bd20 (360 B) target given a shadow: a free one past the racers'
   (owner 0), else the one cast by owner; it leaves the others. 0 when
   none is found */
int QuadzillaScene_AssignShadow(QuadzillaScene *self, SoultreeNode *target, SoultreeNode *owner,
                                s32 lod)
{
    s32 found, i;

    found = -1;
    if (owner != NULL) {
        for (i = 0; i < self->base.shadowCount; i++) {
            if (self->base.shadowCasters[i]->casterCount != 0 &&
                (SoultreeNode *)self->base.shadowCasters[i]->casters[0]->model == owner) {
                found = i;
                break;
            }
        }
    } else {
        i = self->racerShadows * 2;
        if (self->base.shadowCount <= i)
            return 0;
        for (; i < self->base.shadowCount; i++) {
            if (self->base.shadowCasters[i]->casterCount == 0) {
                found = i;
                break;
            }
        }
    }
    if (found < 0)
        return 0;
    for (i = 0; i < self->base.shadowCount; i++)
        ProjectedShadow_RemoveCaster(self->base.shadowCasters[i], (RenderableObject *)target);
    ProjectedShadow_AddCaster(self->base.shadowCasters[found], (RenderableObject *)target, lod);
    return 1;
}

/* a racer's quad and rider moved into the shadows of view k when one
   casts either (inlined twice) */
static inline void Shadow_TakeRacer(QuadzillaScene *self, s32 k, s32 n, SoultreeNode *quad,
                            SoultreeNode *rider, int split)
{
    s32 j, lod;

    {
        for (j = 0; j < self->base.shadowCasters[k]->casterCount; j++) {
            SoultreeNode *c = (SoultreeNode *)self->base.shadowCasters[k]->casters[j]->model;

            if (c != quad && c != rider)
                continue;
            if (!split) {
                if (self->base.shadowCasters[k + n]->casterCount <= 0)
                    continue;
                lod = self->base.shadowCasters[k]->casters[j]->lod;
                ProjectedShadow_ClearCasters(self->base.shadowCasters[k + n]);
                ProjectedShadow_ClearCasters(self->base.shadowCasters[k]);
                ProjectedShadow_AddCaster(self->base.shadowCasters[k], (RenderableObject *)quad, lod);
                ProjectedShadow_AddCaster(self->base.shadowCasters[k], (RenderableObject *)rider, lod);
            } else {
                lod = self->base.shadowCasters[k]->casters[j]->lod;
                ProjectedShadow_ClearCasters(self->base.shadowCasters[k]);
                ProjectedShadow_AddCaster(self->base.shadowCasters[k], (RenderableObject *)quad, lod);
                ProjectedShadow_ClearCasters(self->base.shadowCasters[k + n]);
                ProjectedShadow_AddCaster(self->base.shadowCasters[k + n], (RenderableObject *)rider,
                                          lod);
            }
            return;
        }
    }
}

/* the lesser (inlined) */
static inline s32 Scene_Min(s32 a, s32 b)
{
    return (a < b) ? a : b;
}

/* 0x0020be90 (1520 B) vtable slot 14: the racers' shadows kept on them
   (one shadow for both while racing; the rider its own when wrecked), each
   shadow on only near enough, in view and for its view when split; then
   the scene's */
int QuadzillaScene_PrepareGeom(QuadzillaScene *self)
{
    static s32 s_prof = Profiler_Section("SCENE::PrepareGEO");     /* 0x004a7488, guarded */
    SoultreeNode *node;
    Vec4 center, half, d;
    u8 *r;
    float dist;
    s32 k, n;
    SoultreeNode *rider;
    SoultreeNode *quad;

    (void)s_prof;
    Vec4_Default(&center);
    Vec4_Default(&half);
    switch (SETTINGS()[SETTINGS_ATTRACT]) {
    default:
        n = 4;
        break;
    case 0:
        n = Scene_Min(QuadzillaSettings_RacerCount(GAME()->settings), self->base.shadowCount);
        break;
    }

    for (s32 i = 0; i < n; i++) {
        if (SETTINGS()[SETTINGS_ATTRACT] != 0) {
            switch (GAME()->settings->padUsed[i]) {
            case 0:
                continue;
                break;
            }
        }
        r = (u8 *)EVENT_RACERS()->items[i];
        rider = RACER_RIDER_MODEL(r);
        if (RACER_WRECKED(r) != 0) {
            quad = RACER_QUAD_MODEL(r);
            for (k = 0; k < n; k++)
                if (self->splitScreen == 0 || k == GAME()->base.base.curCamera)
                    Shadow_TakeRacer(self, k, n, quad, rider, 1);
        } else {
            quad = RACER_QUAD_MODEL(r);
            for (k = 0; k < n; k++)
                Shadow_TakeRacer(self, k, n, quad, rider, 0);
        }
    }
    for (s32 i = 0; i < self->base.shadowCount; i++) {
        if (!((self->field_64c == 0 && (self->splitScreen == 0 || i == GAME()->base.base.curCamera))
            || self->racerShadows <= i)) {
            self->base.shadowCasters[i]->field_150 = 1;
        } else {
            if (self->base.shadowCasters[i]->casterCount == 0) {
                continue;
            }
            ProjectedShadow_SetScale(self->base.shadowCasters[i], 0.5f);
            node = (SoultreeNode *)self->base.shadowCasters[i]->casters[0]->model;
            SoultreeObject_GetTreeBounds(node, &center, &half);
            center.x += node->world[3].x;
            center.y += node->world[3].y;
            center.z += node->world[3].z;
            VEC4_SET(&d, g_renderer->camera->pos.x - center.x, g_renderer->camera->pos.y - center.y, g_renderer->camera->pos.z - center.z, 1.0f);
            dist = SQRTF(d.x * d.x + d.y * d.y + d.z * d.z);
            if (dist > self->shadowDistance || (node->go.flags & GOFLAG_ACTIVE) == 0) {
                self->base.shadowCasters[i]->field_150 = 1;
            } else {
                self->base.shadowCasters[i]->field_150 = 0;
                ProjectedShadow_SetLight(self->base.shadowCasters[i], &self->shadowLightPos,
                                         &self->shadowLightDir, 3);
            }
        }
    }
    return BasicScene_PrepareGeom(&self->base);
}

/* ---- the racers' starts ---- */

/* 0x0020c480 (64 B) */
QuadzillaPlayerStart *QuadzillaPlayerStart_ctor(QuadzillaPlayerStart *self)
{
    PlayerStart_ctor(&self->base);
    self->base.vptr = QUADZILLA_START_VTABLE;
    self->positions = NULL;
    self->directions = NULL;
    self->count = 0;
    return self;
}

/* 0x0020c4c0 (168 B) (an objective event's starts are not freed) */
QuadzillaPlayerStart *QuadzillaPlayerStart_dtor(QuadzillaPlayerStart *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = QUADZILLA_START_VTABLE;
        if (self->count != 0 && SET_EVENT_TYPE() != EVENT_OBJECTIVE) {
            Mem_Free(self->positions, kFile, 0x761);
            Mem_Free(self->directions, kFile, 0x762);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020c570 (328 B) vtable slot 0: the default start, then the racers'
   ("NumStartPositions", "Start<n>", "Direction<n>"; the first is the
   default). 0 when the default does not read */
int QuadzillaPlayerStart_Read(QuadzillaPlayerStart *self, ParameterBlock *pb)
{
    char key[0x110];
    s32 i;

    if (PlayerStart_Read(&self->base, pb) == 0)
        return 0;
    ParameterBlock_GetInt(pb, "NumStartPositions", 0, &self->count);
    if (self->count != 0) {
        self->positions = (Vec4 *)Mem_Calloc(self->count, 0x10, kFile, 0x76e);
        self->directions = (Vec4 *)Mem_Calloc(self->count, 0x10, kFile, 0x76f);
        for (i = 0; i < self->count; i++) {
            snprintf(key, 0x104, "Start%d", i + 1);
            ParameterBlock_GetVector(pb, key, &s_origin.x, &self->positions[i].x);
            snprintf(key, 0x104, "Direction%d", i + 1);
            ParameterBlock_GetVector(pb, key, &s_axisZ.x, &self->directions[i].x);
        }
        self->base.pos = self->positions[0];
        self->base.dir = self->directions[0];
    }
    return 1;
}

/* 0x0020c6c0 (96 B) vtable slot 0 */
SceneObjectList *QuadzillaCollisionObjects_dtor(SceneObjectList *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = QUADZILLA_COLLOBJS_VTABLE;
        CollisionObjects_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *PlayerStart_typeinfo[2] = { "PlayerStart", 0 };         /* 0x0042aff8 */
static const void *QuadzillaPlayerStart_typeinfo_bases[] = { /* 0x0042b000 */
    (void *)PlayerStart_typeinfo, 0, 0, 0,
};
static const void *QuadzillaPlayerStart_typeinfo[2] = { "QuadzillaPlayerStart", QuadzillaPlayerStart_typeinfo_bases }; /* 0x0042b010 */
static const void *BasicCollisionObject_typeinfo[2] = { "BasicCollisionObject", 0 }; /* 0x0042b058 */
static const void *QuadzillaCollisionObject_typeinfo_bases[] = { /* 0x0042b060 */
    (void *)BasicCollisionObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCollisionObject_typeinfo[2] = { "QuadzillaCollisionObject", QuadzillaCollisionObject_typeinfo_bases }; /* 0x0042b070 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042b0b0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042b0c8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042b0d8 */
static const void *CollisionObjects_typeinfo_bases[] = {     /* 0x0042b100 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObjects_typeinfo[2] = { "CollisionObjects", CollisionObjects_typeinfo_bases };    /* 0x0042b118 */
static const void *QuadzillaCollisionObjects_typeinfo_bases[] = { /* 0x0042b120 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)CollisionObjects_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCollisionObjects_typeinfo[2] = { "QuadzillaCollisionObjects", QuadzillaCollisionObjects_typeinfo_bases }; /* 0x0042b140 */
static const void *CollisionObjectsCreation_typeinfo[2] = { "CollisionObjectsCreation", 0 }; /* 0x0042b1a0 */
static const void *QuadzillaCollisionObjectsCreation_typeinfo_bases[] = { /* 0x0042b1a8 */
    (void *)CollisionObjectsCreation_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCollisionObjectsCreation_typeinfo[2] = { "QuadzillaCollisionObjectsCreation", QuadzillaCollisionObjectsCreation_typeinfo_bases }; /* 0x0042b1b8 */
static const void *BasicScene_typeinfo_bases[] = {           /* 0x0042b1e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *BasicScene_typeinfo[2] = { "BasicScene", BasicScene_typeinfo_bases };          /* 0x0042b1f8 */
static const void *QuadzillaScene_typeinfo_bases[] = {       /* 0x0042b200 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)BasicScene_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScene_typeinfo[2] = { "QuadzillaScene", QuadzillaScene_typeinfo_bases };      /* 0x0042b220 */
static const void *WeatherParticleEmitter_typeinfo_bases[] = { /* 0x0042b250 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *WeatherParticleEmitter_typeinfo[2] = { "WeatherParticleEmitter", WeatherParticleEmitter_typeinfo_bases }; /* 0x0042b268 */
static const void *WeatherInfo_typeinfo[2] = { "WeatherInfo", 0 };         /* 0x0042b280 */
static const void *BasicTriggerAction_typeinfo[2] = { "BasicTriggerAction", 0 };  /* 0x0042b2c8 */
static const void *HockeyGoalTriggerAction_typeinfo_bases[] = { /* 0x0042b2d0 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *HockeyGoalTriggerAction_typeinfo[2] = { "HockeyGoalTriggerAction", HockeyGoalTriggerAction_typeinfo_bases }; /* 0x0042b2e0 */
static const void *TreasureTriggerAction_typeinfo_bases[] = { /* 0x0042b308 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *TreasureTriggerAction_typeinfo[2] = { "TreasureTriggerAction", TreasureTriggerAction_typeinfo_bases }; /* 0x0042b318 */
static const void *CherryPickTriggerAction_typeinfo_bases[] = { /* 0x0042b338 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *CherryPickTriggerAction_typeinfo[2] = { "CherryPickTriggerAction", CherryPickTriggerAction_typeinfo_bases }; /* 0x0042b348 */
static const void *HilltopTriggerAction_typeinfo_bases[] = { /* 0x0042b368 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *HilltopTriggerAction_typeinfo[2] = { "HilltopTriggerAction", HilltopTriggerAction_typeinfo_bases }; /* 0x0042b378 */
static const void *AlphaTestDecTriggerAction_typeinfo_bases[] = { /* 0x0042b3a0 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *AlphaTestDecTriggerAction_typeinfo[2] = { "AlphaTestDecTriggerAction", AlphaTestDecTriggerAction_typeinfo_bases }; /* 0x0042b3b0 */
static const void *BasicTriggerActionCreation_typeinfo[2] = { "BasicTriggerActionCreation", 0 }; /* 0x0042b400 */
static const void *QuadzillaTriggerActionCreation_typeinfo_bases[] = { /* 0x0042b408 */
    (void *)BasicTriggerActionCreation_typeinfo, 0, 0, 0,
};
static const void *QuadzillaTriggerActionCreation_typeinfo[2] = { "QuadzillaTriggerActionCreation", QuadzillaTriggerActionCreation_typeinfo_bases }; /* 0x0042b418 */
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
void *QuadzillaPlayerStart_vtable[] = {       /* 0x00456fa0 */
    (void *)QuadzillaPlayerStart_typeinfo, 0, (void *)QuadzillaPlayerStart_Read,
};
void *QuadzillaCollisionObject_vtable[] = {   /* 0x00456fb0 */
    (void *)QuadzillaCollisionObject_typeinfo, 0, (void *)BasicCollisionObject_Read,
    (void *)QuadzillaCollisionObject_Create,
};
void *QuadzillaCollisionObjects_vtable[] = {  /* 0x00456fc0 */
    (void *)QuadzillaCollisionObjects_typeinfo, 0, (void *)QuadzillaCollisionObjects_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaCollisionObjects_Load,
    (void *)QuadzillaCollisionObjects_Create,
};
void *QuadzillaCollisionObjectsCreation_vtable[] = { /* 0x00457040 */
    (void *)QuadzillaCollisionObjectsCreation_typeinfo, 0, (void *)QuadzillaCollisionObjectsCreation_Make,
    (void *)CollisionObjectsCreation_TypeOf,
};
void *QuadzillaScene_vtable[] = {             /* 0x00457050 */
    (void *)QuadzillaScene_typeinfo, 0, (void *)QuadzillaScene_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)QuadzillaScene_Self,
    (void *)GameObject_TickInactive, (void *)BasicScene_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaScene_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)BasicScene_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaScene_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)BasicScene_Restart, (void *)QuadzillaScene_Clear,
    (void *)BasicScene_Open, (void *)QuadzillaScene_LoadInfo, (void *)BasicScene_LoadInstanceMasters,
    (void *)BasicScene_LoadZoneModels, (void *)QuadzillaScene_LoadZoneColliders,
    (void *)BasicScene_LoadTerrainZones, (void *)QuadzillaScene_LoadDynamicModels,
    (void *)BasicScene_CreatePhysicsModels, (void *)BasicScene_Close, (void *)BasicScene_OpenToy,
    (void *)QuadzillaScene_LoadToy, (void *)QuadzillaScene_LoadTriggers,
    (void *)BasicScene_LoadPhysicsObjects, (void *)BasicScene_LoadStaticModelParams,
    (void *)BasicScene_ReadTriggers, (void *)BasicScene_LoadCameras,
    (void *)BasicScene_LoadTerrainZoneCollision, (void *)BasicScene_LoadSunFlares,
    (void *)BasicScene_LoadParticleEmitters, (void *)BasicScene_LoadCords,
    (void *)BasicScene_LoadCameraFacing, (void *)BasicScene_LoadExtra, (void *)BasicScene_CreateTriggers,
    (void *)BasicScene_BindTriggers, (void *)BasicScene_IgnorePlayer, (void *)BasicScene_IgnoreAI,
    (void *)BasicScene_PairTrigger, (void *)BasicScene_CloseToy, (void *)BasicScene_OpenSounds,
    (void *)BasicScene_LoadSounds, (void *)BasicScene_LoadSoundLists, (void *)BasicScene_LoadSoundMaterials,
    (void *)BasicScene_LoadToyMaterials, (void *)BasicScene_CloseSounds, (void *)QuadzillaScene_LoadStart,
    (void *)BasicScene_CreateSpaces, (void *)BasicScene_CreateEnvironmentNode,
    (void *)BasicScene_CreateStaticSpaces, (void *)BasicScene_CreateDynamicSpaces,
    (void *)QuadzillaScene_CreateLights, (void *)BasicScene_CreateFog, (void *)BasicScene_CreateParticles,
    (void *)BasicScene_CreateInstanceMasters, (void *)QuadzillaScene_CreateZoneModels,
    (void *)QuadzillaScene_CreateAnimations, (void *)BasicScene_CreateParticleEmitters,
    (void *)BasicScene_CreateCords, (void *)QuadzillaScene_CreateColliders,
    (void *)QuadzillaScene_CreateTerrain, (void *)QuadzillaScene_CreateWater,
    (void *)QuadzillaScene_CreateWaterDisplacement, (void *)QuadzillaScene_CreateEcoSystem,
    (void *)BasicScene_CreateSkyCubes, (void *)BasicScene_CreateShadows,
    (void *)BasicScene_CreateCameraFacing, (void *)BasicScene_LinkTriggers,
    (void *)BasicScene_CreatePhysicsObjects, (void *)BasicScene_PlacePhysicsObjects,
    (void *)BasicScene_CreateAmbientSounds, (void *)BasicScene_CreateSoultreeSounds,
    (void *)BasicScene_CreateCollisionSounds, (void *)BasicScene_FreeCollisionSounds,
    (void *)BasicScene_CreateDriveOnSounds, (void *)BasicScene_FreeDriveOnSounds,
    (void *)QuadzillaScene_UseGlobalSounds, (void *)QuadzillaScene_UseTrackSounds,
    (void *)BasicScene_ReapplyMaterials, (void *)BasicScene_FindModel, (void *)BasicScene_FindToyModel,
};
void *WeatherParticleEmitter_vtable[] = {     /* 0x004571e0 */
    (void *)WeatherParticleEmitter_typeinfo, 0, (void *)WeatherParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)WeatherParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *WeatherInfo_vtable[] = {                /* 0x00457258 */
    (void *)WeatherInfo_typeinfo, 0, (void *)WeatherInfo_Read,
};
void *HockeyGoalTriggerAction_vtable[] = {    /* 0x00457270 */
    (void *)HockeyGoalTriggerAction_typeinfo, 0, (void *)HockeyGoalTriggerAction_Read,
    (void *)HockeyGoalTriggerAction_Setup,
};
void *TreasureTriggerAction_vtable[] = {      /* 0x00457280 */
    (void *)TreasureTriggerAction_typeinfo, 0, (void *)TreasureTriggerAction_Read,
    (void *)TreasureTriggerAction_Setup,
};
void *CherryPickTriggerAction_vtable[] = {    /* 0x00457290 */
    (void *)CherryPickTriggerAction_typeinfo, 0, (void *)CherryPickTriggerAction_Read,
    (void *)CherryPickTriggerAction_Setup,
};
void *HilltopTriggerAction_vtable[] = {       /* 0x004572a0 */
    (void *)HilltopTriggerAction_typeinfo, 0, (void *)HilltopTriggerAction_Read,
    (void *)HilltopTriggerAction_Setup,
};
void *AlphaTestDecTriggerAction_vtable[] = {  /* 0x004572b0 */
    (void *)AlphaTestDecTriggerAction_typeinfo, 0, (void *)AlphaTestDecTriggerAction_Read,
    (void *)AlphaTestDecTriggerAction_Setup,
};
void *QuadzillaTriggerActionCreation_vtable[] = { /* 0x004572c0 */
    (void *)QuadzillaTriggerActionCreation_typeinfo, 0, (void *)QuadzillaTriggerActionCreation_Make,
    (void *)QuadzillaTriggerActionCreation_TypeOf,
};

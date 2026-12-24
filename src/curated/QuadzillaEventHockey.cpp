/* QuadzillaEventHockey.cpp - curated reconstruction of TU
 * "QuadzillaEventHockey.cpp" (0x335230-0x337e5f, its name at 0x446480):
 * hockey (curated/quadzilla_event.h) - HockeyEvent, a QuadzillaEvent of
 * two teams and a puck (HockeyPuck, a PhysicsObject) on the clock: the
 * goals' triggers ("goal1", "goal2") call Hockey_GoalAction; a goal
 * flashes its lights, sounds the siren and stops the play, then a
 * face-off: the racers lined up on their halves, the puck dropped near the
 * centre 2 s later. Each racer's third goal is a hat trick (the scene's
 * hat trick emitters). A tie at the end plays on until the next goal.
 * SegmentedCord.cpp ends before it; QuadzillaCameraHockey.cpp follows.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers_ActivateAll, ... */
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController, QuadzillaCameraHockey_Init */
#include "curated/psx_audio.h"          /* PSXSoundGroup_DestroySound, SOUND_SLOT_*, PSXMusic */
#include "curated/jukebox.h"            /* Jukebox */
#include "curated/sound_emitters.h"     /* ResponseEmitter_* */
#include "curated/mesh.h"               /* PSXMesh, MESH_SLOT_* */
#include "curated/renderable_object.h"  /* RenderableObject_SetAnimCallback, ... */
#include "curated/ingame_menus.h"       /* MenuItem, MENUITEM_SLOT_REFRESH */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, stricmp, g_materialTable */
#include "curated/vec4_make.h"
#include "curated/vu0.h"
#include "curated/v4.h"                 /* V4: the vector class (the static vectors, built by __sinit) */

extern float sqrtf(float x);                                                    /* sqrt.s */
extern char *strlwr(char *s);                                                   /* 0x0036fcd0 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern s32   g_dat_004a97c0;                    /* 0x004a97c0 never set by the game */
extern int   Vec4_RotateAbout(const Vec4 *axis, const Vec4 *v, Vec4 *out, float angle); /* 0x0012b550 */
extern void  PhysicsRigidBody_SetMoveAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466e0 */
extern void  PhysicsRigidBody_SetSpinAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466f0 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0: local */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetTreeBox(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x001673e0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern int   PhysicsObject_Tick(PhysicsObject *self, float dt);                 /* 0x00170ca0 */
extern ContainerList *ContainerList_Sound_ctor(ContainerList *self);           /* 0x001519e0 */
extern int   ContainerList_Sound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x00151a10 */
extern int   ContainerList_Sound_Add(ContainerList *self, PSXSound *item);      /* 0x00151a90 */
extern PSXSound *ContainerList_Sound_Get(ContainerList *self, s32 i);           /* 0x00151b90 */

static const char kFile[] = "QuadzillaEventHockey.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RB_CALL(b, slot, T)     VIRTUAL_CALL((b), base.vptr, (slot), T)
#define MESH_CALL(m, slot, T)   VIRTUAL_CALL((m), base.base.vptr, (slot), T)
#define OVM(e)                  ((QuadzillaOverlayManager *)(e)->overlays)
#define INFO_TEXT()             ((GameObject *)OVM(EVENT())->infoText)
#define RAND01()                ((float)rand() * 4.656613e-10f)
static inline float RS_Rand01(void)
{
    return ((float)rand() * 4.656613e-10f);
}

#define HOCKEY_FACEOFF_RADIUS   30.0f   /* the racers' arc about the centre */
#define HOCKEY_HIT_SOUND        13.0f   /* the puck's impulse a hit is heard from */

/* the vector header (static initializer 0x00451270) */
/* the origin built by __sinit like the other three, but kept as one quadword (not a class object):
   with a class-typed s_origin the 20.0f / 100.0f loads of the ResponseEmitter_Setup call swap */
typedef unsigned int QhQ128 __attribute__((mode(TI)));
static QhQ128 s_origin = *(const QhQ128 *)&(const V4 &)V4(0.0f, 0.0f, 0.0f, 1.0f);    /* 0x004b8390 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b83a0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b83b0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b83c0 */

/* (0, 0, 0, 1) (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* v at length 1, its w kept (VU0 RSQRT; inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = !(d <= 0.0f) ? 1.0f / SQRTF_INTR(d) : 3.4028235e38f;

    r->x = k * v->x;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* |a - b| (0 for a == b; inlined) */
static inline float Vec4_Distance(const Vec4 *a, const Vec4 *b)
{
    Vec4 v;
    float d, r;

    VEC4_SET(&v, a->x - b->x, a->y - b->y, a->z - b->z, 1.0f);
    d = v.x * v.x + v.y * v.y + v.z * v.z;
    if (d == 0.0f)
        r = 0.0f;
    else
        r = 1.0f / RSQRTF(1.0f, d);
    return r;
}

/* x in -pi .. pi (inlined) */
static inline float WrapPi(float x)
{
    float r = x - (float)FTOI(x * 0.15915494f) * 6.2831855f;

    if (!(r <= 3.1415927f))
        return r - 6.2831855f;
    if (r < -3.1415927f)
        return 6.2831855f + r;
    return r;
}

/* -v (x, y, z; w 1), as a temporary */
struct Hockey_Neg : Vec4 {
    Hockey_Neg(const Vec4 &v) { VEC4_SET(this, -v.x, -v.y, -v.z, 1.0f); }
};

/* the midpoint of the two goals (inlined) */
static inline void Hockey_Centre(HockeyEvent *self, Vec4 *c)
{
    const Vec4 *a = &self->teams[0].goal->position;
    const Vec4 *b = &self->teams[1].goal->position;

    *c = Vec4Scaled(Vec4Sum(*a, *b), 0.5f);
}

/* 0x00335230 (84 B) a goal's trigger action (QuadzillaScene's
   HockeyGoalTriggerAction): the puck's collision object in it scores while
   the puck is in play */
void Hockey_GoalAction(CollisionObject *other, TriggerObject *trigger, void *data, int entering)
{
    HockeyEvent *ev = (HockeyEvent *)GAME()->event;

    if (ev->puck->base.detection->coll == other &&
        (ev->state == HOCKEY_PLAY || ev->state == HOCKEY_SUDDEN_DEATH))
        HockeyEvent_Goal(ev);
}

/* 0x00335290 (380 B) no puck, no teams yet */
HockeyEvent *HockeyEvent_ctor(HockeyEvent *volatile self, int active)
{
    s32 i;

    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = HOCKEYEVENT_VTABLE;
    self->base.iface.vptr = HOCKEYEVENT_VTABLE2;
    ContainerList_Sound_ctor(&self->puckSounds);
    self->puck = NULL;
    self->timeLeft = 0.0f;
    self->state = HOCKEY_IDLE;
    self->faceOffTime = 0.0f;
    self->stopTime = 0.0f;
    self->siren = NULL;
    self->gameOver = NULL;
    ContainerList_Sound_Init(&self->puckSounds, 1, 0x10);
    self->crowd = NULL;
    for (i = 0; i < 2; i++) {
        self->teams[i].count = 0;
        self->teams[i].score = 0;
        self->teams[i].goals[0] = 0;
        self->teams[i].vehicles[0] = NULL;
        self->teams[i].markers[0] = NULL;
        self->teams[i].goals[1] = 0;
        self->teams[i].vehicles[1] = NULL;
        self->teams[i].markers[1] = NULL;
        self->teams[i].goals[2] = 0;
        self->teams[i].vehicles[2] = NULL;
        self->teams[i].markers[2] = NULL;
        self->teams[i].lastTouch = NULL;
        self->teams[i].goal = NULL;
        self->teams[i].indicator = NULL;
    }
    self->emitterCount = 0;
    self->emitters = NULL;
    self->hatTrick = NULL;
    return self;
}

/* 0x00335410 (380 B) the emitters' list (unless SetupEmitters freed it),
   the hat trick's group, the sounds */
HockeyEvent *HockeyEvent_dtor(HockeyEvent *self, short flag)
{
    PSXSound *s;
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = HOCKEYEVENT_VTABLE;
        self->base.iface.vptr = HOCKEYEVENT_VTABLE2;
        if (self->emitters != NULL) {
            for (i = 0; i < self->emitterCount; i++) {
                if (self->emitters[i] != NULL)
                    Mem_Free(self->emitters[i], kFile, 90);
            }
            Mem_Free(self->emitters, kFile, 93);
        }
        if (self->hatTrick != NULL)
            GO_CALL(self->hatTrick, GO_SLOT_RELEASE, int (*)(GameObject *))(&self->hatTrick->base);
        if (self->siren != NULL)
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->siren);
        if (self->gameOver != NULL)
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->gameOver);
        while (self->puckSounds.count != 0) {
            s = ContainerList_Sound_Get(&self->puckSounds, 0);
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, s);
            ContainerList_Sound_RemoveAt(&self->puckSounds, 0);
        }
        if (&self->puckSounds != NULL)
            Mem_FreeUntagged(self->puckSounds.items);       /* ~ContainerList, inlined */
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00335590 (1764 B) vtable slot 10: the sounds (the siren, the game
   over, the puck's hits) and the crowd's; the event's; the goals' lights,
   the hat trick's emitters, the puck (with a shadow; a child); each
   player's marker ("HockPlyr<pad>", drawn under its quad by Render3D) and
   its place on its team; the goals' triggers, the face-off, the first
   view's hockey camera. NULL on a failure */
GameObject *HockeyEvent_Initialize(HockeyEvent *self)
{
    SoundEmitterParams params;                  /* (not set, as the original) */
    char name[0x40];
    QuadzillaScene *scene;
    HockeyTeam *team;
    void *sound;
    void *p;

    QuadzillaAudio_LoopSound(&self->siren, "siren02.vag", 1, GAME()->sfxGroup);
    QuadzillaAudio_LoopSound(&self->gameOver, "gameover.vag", 1, GAME()->sfxGroup);
    QuadzillaAudio_LoopSound(&sound, "puck1.vag", 1, GAME()->sfxGroup);
    if (sound != NULL)
        ContainerList_Sound_Add(&self->puckSounds, (PSXSound *)sound);
    QuadzillaAudio_LoopSound(&sound, "puck2.vag", 1, GAME()->sfxGroup);
    if (sound != NULL)
        ContainerList_Sound_Add(&self->puckSounds, (PSXSound *)sound);
    p = Mem_New(0x220, kFile, 122);
    if (p != NULL)
        p = (__typeof__(p))ResponseEmitter_ctor((ResponseEmitter *)p, GAME()->base.base.sound, GAME()->sfxGroup, 6, 1, 1);
    self->crowd = (__typeof__(self->crowd))p;
    { float lo = 20.0f; ResponseEmitter_Setup(self->crowd, &params, (const Vec4 *)&s_origin, (const Vec4 *)&s_origin, 2, 0, 1, lo, 100.0f); }
    ResponseEmitter_LoadFile(self->crowd, "Crowd\\hockey.aud", "Hockey", -1);
    GameObject_AddChild(&self->base.base, &self->crowd->base.base, GOEVENT_TICK);
    if (QuadzillaEvent_Initialize(&self->base) != NULL) {
        if (!(!GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(HockeyEvent *))(self))) {
            BasicTrigger *trigger;
            s32 pad;
            s32 k;
            PSXMesh *mesh;
            s32 zone;
            s32 i;

            HockeyEvent_SetupGoals(self);
            HockeyEvent_SetupEmitters(self);

            p = Mem_New(0x1a0, kFile, 150);
            if (p != NULL)
                p = (__typeof__(p))HockeyPuck_ctor((HockeyPuck *)p, 1);
            self->puck = (__typeof__(self->puck))p;
            zone = (self->base.scene)->base.zone;
            if (HockeyPuck_Create(self->puck, (*(Vec4 *)&s_origin), s_axisX, s_axisY, (self->base.scene)->base.terrain,
                                  (self->base.scene)->base.water, (self->base.scene)->base.visSpaces[zone],
                                  (self->base.scene)->base.collSpaces[zone]) != NULL) {
                QuadzillaScene_AssignShadow(self->base.scene, self->puck->base.body->model, NULL,
                                            self->base.scene->field_654);
                GameObject_AddChild(&self->base.base, &self->puck->base.base, GOEVENT_TICK);
                GO_CALL(self->base.iface.status, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(
                    (GameObject *)self->base.iface.status);
                self->timeLeft = SETTINGS()->timeLimit;

                /* the markers: a square each, named by the player's pad */
                s32 verts[1] = { 4 };                       /* (copied from its .rodata initializer) */
                pad = 0;
                for (i = 0; i < self->base.players; i++) {
                    s32 t = SETTINGS()->teams[i];

                    for (; pad < 4 && SETTINGS()->padUsed[pad] == 0; pad++)
                        ;
                    snprintf(name, sizeof(name), "HockPlyr%d", pad + 1);
                    p = Mem_New(0x70, kFile, 199);
                    mesh = (PSXMesh *)p;
                    if (mesh)
                        mesh = PSXMesh_ctor(mesh, 1);
                    MESH_CALL(mesh, MESH_SLOT_BUILD,
                              PSXMesh *(*)(PSXMesh *, const char *, u8, s32, const s32 *, s32))(
                        mesh, name, MESH_VF_POSITION | MESH_VF_NORMAL | MESH_VF_UV | MESH_VF_COLOR, 1, verts, 0);
                    GameObject_AddChild((GameObject *)self->base.scene, &mesh->base.base, GOEVENT_RENDER3D);
                    self->teams[t].markers[self->teams[t].count] = mesh;
                    MESH_CALL(mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
                        mesh, 0, 0, 0.0f, 0.0f);
                    MESH_CALL(mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
                        mesh, 0, 1, 0.0f, 1.0f);
                    MESH_CALL(mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
                        mesh, 0, 2, 1.0f, 0.0f);
                    MESH_CALL(mesh, MESH_SLOT_SET_UV, void (*)(PSXMesh *, s32, s32, float, float))(
                        mesh, 0, 3, 1.0f, 1.0f);
                    for (k = 0; k < 4; k++) {
                        MESH_CALL(mesh, MESH_SLOT_SET_COLOR, void (*)(PSXMesh *, s32, s32, u32))(
                            mesh, 0, k, 0x40ffffff);
                        MESH_CALL(mesh, MESH_SLOT_SET_NORMAL, void (*)(PSXMesh *, s32, s32, const float *))(
                            mesh, 0, k, &s_axisY.x);
                        MESH_CALL(mesh, MESH_SLOT_SET_POSITION, void (*)(PSXMesh *, s32, s32, const float *))(
                            mesh, 0, k, &(*(Vec4 *)&s_origin).x);
                    }
                    pad++;
                    self->teams[t].vehicles[self->teams[t].count++] = RACERS_VEHICLES(self->base.racers)[i];
                }
                /* every pad's marker made (never: the flag is never set) */
                if (g_dat_004a97c0 != 0) {
                    char name[0x40];

                    for (k = 0; k < 4; k++) {
                        snprintf(name, sizeof(name), "HockPlyr%d", k + 1);
                        p = Mem_New(0x70, kFile, 232);
                        mesh = (PSXMesh *)p;
                        if (mesh)
                            mesh = PSXMesh_ctor(mesh, 1);
                        MESH_CALL(mesh, MESH_SLOT_BUILD,
                                  PSXMesh *(*)(PSXMesh *, const char *, u8, s32, const s32 *, s32))(
                            mesh, name, MESH_VF_POSITION | MESH_VF_NORMAL | MESH_VF_UV | MESH_VF_COLOR, 1,
                            verts, 0);
                        GameObject_AddChild((GameObject *)self->base.scene, &mesh->base.base,
                                            GOEVENT_RENDER3D);
                    }
                }

                /* the goals: the first triggers named so */
                for (i = 0; i < self->base.scene->base.triggers->count; i++) {
                    if (strstr(strlwr(((BasicTrigger *)self->base.scene->base.triggers->items[i])->name), "goal1") != NULL) {
                        trigger = (BasicTrigger *)self->base.scene->base.triggers->items[i];
                        self->teams[0].goal = trigger->object;
                        break;
                    }
                }
                for (i = 0; i < self->base.scene->base.triggers->count; i++) {
                    if (strstr(strlwr(((BasicTrigger *)self->base.scene->base.triggers->items[i])->name), "goal2") != NULL) {
                        trigger = (BasicTrigger *)self->base.scene->base.triggers->items[i];
                        self->teams[1].goal = trigger->object;
                        break;
                    }
                }
                HockeyEvent_FaceOff(self);
                QuadzillaCameraHockey_Init(self->base.controllers[0]->hockey, self->puck->base.body, self,
                                           &self->teams[0].goal->position, &self->teams[1].goal->position);
                GO_CALL(self->hatTrick, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&self->hatTrick->base);
                RetrieveTweak_Run(NULL);
                return &self->base.base;
            }
        }
    }
    return NULL;
}

/* 0x00335c80 (164 B) the markers hidden (QuadzillaRacers_DeactivateAll) */
void HockeyEvent_DeactivateTeams(HockeyEvent *self)
{
    s32 t;
    s32 k;
    HockeyTeam *team;

    for (t = 0; t < 2; t++) {
        for (k = 0; k < self->teams[t].count; k++) {
            if (self->teams[t].markers[k] != NULL)
                GO_CALL(self->teams[t].markers[k], GO_SLOT_DEACTIVATE, void (*)(GameObject *))(
                    &self->teams[t].markers[k]->base.base);
        }
    }
}

/* 0x00335d30 (164 B) DeactivateTeams undone (QuadzillaRacers_ActivateAll) */
void HockeyEvent_ActivateTeams(HockeyEvent *self)
{
    s32 t;
    s32 k;
    HockeyTeam *team;

    for (t = 0; t < 2; t++) {
        for (k = 0; k < self->teams[t].count; k++) {
            if (self->teams[t].markers[k] != NULL)
                GO_CALL(self->teams[t].markers[k], GO_SLOT_ACTIVATE, void (*)(GameObject *))(
                    &self->teams[t].markers[k]->base.base);
        }
    }
}

/* 0x00335de0 (332 B) vtable slot 59: "HatTrickEmitters" ("NumberOfEmitters";
   each "HatTrickEmitter<n>"'s "EmitterNumber" past the scene's own groups
   and "InstanceNumber" - a missing one's entry left unset, as the
   original), then the event's */
int HockeyEvent_ReadEventInfo(HockeyEvent *self, ParameterBlock *pb)
{
    char name[0x40];
    HockeyEmitter *e;
    s32 i;

    if (ParameterBlock_SelectSection(pb, "HatTrickEmitters")) {
        ParameterBlock_GetInt(pb, "NumberOfEmitters", 0, &self->emitterCount);
        if (self->emitterCount > 0) {
            self->emitters = (HockeyEmitter **)Mem_AllocTemp(self->emitterCount << 2, kFile,
                                                             320);
            for (i = 0; i < self->emitterCount; i++) {
                snprintf(name, sizeof(name), "HatTrickEmitter%d", i + 1);
                if (ParameterBlock_SelectSection(pb, name)) {
                    e = (HockeyEmitter *)Mem_AllocTemp(8, kFile, 329);
                    self->emitters[i] = e;
                    ParameterBlock_GetInt(pb, "EmitterNumber", 0, &e->group);
                    ParameterBlock_GetInt(pb, "InstanceNumber", 0, &e->instance);
                    e->group += self->base.scene->base.particleEmitterBase;
                }
            }
        }
    }
    return QuadzillaEvent_ReadEventInfo(&self->base, pb);
}

/* 0x00335f30 (440 B) each team's goal lights: the zone's
   "hockeygoal<n>.slt" model, its "hockeygoal" material animated by an
   IndicatorEnabler (4 s; a child). 1 */
int HockeyEvent_SetupGoals(HockeyEvent *self)
{
    RenderableObject *model;   /* never cleared: carries over from the first goal, as in the original */
    s32 t;
    char name[0x80];
    char path[0x110];
    SceneObjectList *models;
    StandardStaticModel *m;
    s32 material;
    void *p;
    s32 k;

    for (t = 0; t < 2; t++) {
        snprintf(name, sizeof(name), "hockeygoal%d.slt", t + 1);
        models = self->base.scene->base.zoneModels[0];
        for (k = 0; k < models->count; k++) {
            m = (StandardStaticModel *)models->items[k];
            if (m != NULL && m->model != NULL && stricmp(m->model->node.name, name) == 0) {
                model = m->model;
                break;
            }
        }
        if (model != NULL) {
            p = Mem_New(0x38, kFile, 377);
            if (p != NULL)
                p = (__typeof__(p))IndicatorEnabler_ctor((IndicatorEnabler *)p, 0);
            self->teams[t].indicator = (__typeof__(self->teams[t].indicator))p;
            self->teams[t].indicator = IndicatorEnabler_SetPeriod(self->teams[t].indicator, 4.0f);
            if (self->teams[t].indicator != NULL)
                GameObject_AddChild(&self->base.base, &self->teams[t].indicator->base, GOEVENT_TICK);
            strcpy(path, g_texturePath);
            strcat(path, "hockeygoal");
            material = NamedTable_FindIndex(g_materialTable, path, 1);
            RenderableObject_RegisterAnimVariants(model, material);
            RenderableObject_SetAnimCallback(model, IndicatorEnabler_AnimCallback, self->teams[t].indicator,
                                             material);
        }
    }
    return 1;
}

/* 0x003360f0 (260 B) the hat trick's emitters grouped (with the scene's
   particles and any read); the read list freed. 1 */
int HockeyEvent_SetupEmitters(HockeyEvent *self)
{
    HockeyEmitter *e;
    void *p;
    s32 i;

    if (self->base.scene->base.particles != NULL && self->emitterCount != 0) {
        p = Mem_New(0x48, kFile, 404);
        if (p != NULL)
            p = (__typeof__(p))ParticleGroupController_ctor((ParticleGroupController *)p, 0);
        self->hatTrick = (__typeof__(self->hatTrick))p;
        self->hatTrick = ParticleGroupController_SetEmitters(
            self->hatTrick, self->base.scene->base.particleEmitters);
        if (self->hatTrick != NULL) {
            for (i = 0; i < self->emitterCount; i++) {
                e = self->emitters[i];
                ParticleGroupController_Add(self->hatTrick, e->group, e->instance);
                Mem_Free(self->emitters[i], kFile, 412);
            }
        }
        Mem_Free(self->emitters, kFile, 415);
        self->emitters = NULL;
    }
    return 1;
}

/* 0x00336200 (976 B) vtable slot 12: the event's; then by the state - a
   stop counted out (the face-off next, or the end with the clock out); a
   face-off's wait counted out to the drop; in play the clock run down
   (a tie goes to sudden death, else "Game over!") and the racers touching
   the puck noted (the last a team's), a hard hit heard. 1 */
int HockeyEvent_Tick(HockeyEvent *self, float dt)
{
    QuadzillaVehicle *v;
    GameObject *text;
    PSXSound *s;
    Vec4 *imp;
    s32 n;
    s32 t;
    s32 k;

    QuadzillaEvent_Tick(&self->base, dt);
    switch (self->state) {
    case HOCKEY_PLAY:
    case HOCKEY_SUDDEN_DEATH:
        self->timeLeft -= dt;
        if (self->timeLeft <= 0.0f) {
            self->timeLeft = 0.0f;
            if (self->teams[0].score != self->teams[1].score) {
                if ((text = INFO_TEXT()) != NULL)
                    QuadzillaInfoText_Show(text, 2.0f, "Game over!", 0, 1, -1.0f, -1);
                GO_CALL(self->gameOver, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->gameOver, 0);
                ResponseEmitter_Trigger(self->crowd, 4, 0, 0);
                self->state = HOCKEY_STOPPED;
                self->stopTime = 2.5f;
            } else {
                if (self->state != HOCKEY_SUDDEN_DEATH) {
                    self->state = HOCKEY_SUDDEN_DEATH;
                    if ((text = INFO_TEXT()) != NULL)
                        QuadzillaInfoText_Show(text, 5.0f, "Sudden Death!", 0, 1, -1.0f, -1);
                }
            }
        }
        n = self->puck->base.body->touchCount;
        if (n != 0) {
            while (n-- > 0) {
                for (t = 0; t < 2; t++) {
                    for (k = 0; k < self->teams[t].count; k++) {
                        if (self->puck->base.body->touching[n] == self->teams[t].vehicles[k]->base.base.body) {
                            RB_CALL(self->teams[t].vehicles[k]->base.base.body, RB_SLOT_CLEAR_TOUCHING,
                                    void (*)(PhysicsRigidBody *))(self->teams[t].vehicles[k]->base.base.body);
                            v = self->teams[t].vehicles[k];
                            self->teams[t].lastTouch = v;
                        }
                    }
                }
            }
            RB_CALL(self->puck->base.body, RB_SLOT_CLEAR_TOUCHING, void (*)(PhysicsRigidBody *))(self->puck->base.body);
            imp = &self->puck->base.impulse;
            if (SQRTF(imp->x * imp->x + imp->y * imp->y + imp->z * imp->z) >= HOCKEY_HIT_SOUND) {
                s = ContainerList_Sound_Random(&self->puckSounds);
                GO_CALL(s, SOUND_SLOT_PLAY, void (*)(void *, s32))(s, 0);
            }
        }
        break;
    case HOCKEY_FACEOFF:
        if (self->faceOffTime > 0.0f) {
            self->faceOffTime -= dt;
            if (self->faceOffTime <= 0.0f) {
                self->faceOffTime = 0.0f;
                HockeyEvent_DropPuck(self);
            }
        } else {
            HockeyEvent_FaceOff(self);
        }
        break;
    case HOCKEY_STOPPED:
        if (self->stopTime > 0.0f) {
            self->stopTime -= dt;
        } else {
            self->stopTime = 0.0f;
            GO_CALL(self->hatTrick, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(
                &self->hatTrick->base);
            if (self->timeLeft > 0.0f) {
                GO_CALL(self->siren, SOUND_SLOT_STOP, void (*)(void *, s32))(self->siren, 0);
                self->state = HOCKEY_FACEOFF;
            } else {
                HockeyEvent_End(self);
            }
        }
        break;
    case HOCKEY_IDLE:
        break;
    }
    return 1;
}

/* 0x003365d0 (748 B) vtable slot 16: each marker a 5 ft square under its
   quad, at the ice (90.11), each next one 0.01 higher; then the event's */
void HockeyEvent_Render3D(HockeyEvent *self)
{
    float layer;
    s32 t, k;
    Vec4 p;
    float y;

    layer = 0.0f;
    for (t = 0; t < 2; t++) {
        for (k = 0; k < self->teams[t].count; k++) {
            if (self->teams[t].markers[k] == NULL)
                continue;
            y = layer * 0.01f + 90.11f;
            Vec4_Default(&p);
            SoultreeObject_GetPositionIn(self->teams[t].vehicles[k]->base.base.model, NULL, &p);
            p.y = y;
            p.x -= 2.5f;
            p.z -= 2.5f;
            MESH_CALL(self->teams[t].markers[k], MESH_SLOT_SET_POSITION,
                      void (*)(PSXMesh *, s32, s32, const float *))(self->teams[t].markers[k], 0, 0, &p.x);
            SoultreeObject_GetPositionIn(self->teams[t].vehicles[k]->base.base.model, NULL, &p);
            p.y = y;
            p.x -= 2.5f;
            p.z += 2.5f;
            MESH_CALL(self->teams[t].markers[k], MESH_SLOT_SET_POSITION,
                      void (*)(PSXMesh *, s32, s32, const float *))(self->teams[t].markers[k], 0, 1, &p.x);
            SoultreeObject_GetPositionIn(self->teams[t].vehicles[k]->base.base.model, NULL, &p);
            p.y = y;
            p.x += 2.5f;
            p.z -= 2.5f;
            MESH_CALL(self->teams[t].markers[k], MESH_SLOT_SET_POSITION,
                      void (*)(PSXMesh *, s32, s32, const float *))(self->teams[t].markers[k], 0, 2, &p.x);
            SoultreeObject_GetPositionIn(self->teams[t].vehicles[k]->base.base.model, NULL, &p);
            p.y = y;
            p.x += 2.5f;
            p.z += 2.5f;
            MESH_CALL(self->teams[t].markers[k], MESH_SLOT_SET_POSITION,
                      void (*)(PSXMesh *, s32, s32, const float *))(self->teams[t].markers[k], 0, 3, &p.x);
            layer += 1.0f;
        }
    }
    QuadzillaEvent_Render3D(&self->base);
}

/* v's xyz length, 0 for a zero vector (inlined) */
static inline float Vec4_Len3(const Vec4 *v)
{
    float d, r;

    d = v->x * v->x + v->y * v->y + v->z * v->z;
    if (d == 0.0f)
        r = 0.0f;
    else
        r = 1.0f / RSQRTF(1.0f, d);
    return r;
}

/* 0x003368c0 (976 B) a goal (Hockey_GoalAction): the team whose goal the
   puck is nearer scores; its racer to touch the puck last scores too - a
   third goal is a hat trick ("Hat trick!", the crowd's cheer 3, the hat
   trick's emitters), else a cheer 1 or 2. The goal's lights on, the
   score's sign and text, the siren; the play stopped (4 s, 6 a hat
   trick) */
void HockeyEvent_Goal(HockeyEvent *self)
{
    GameObject *text;
    MenuItem *score;
    Vec4 p;
    Vec4 a, b;
    float d0;
    float d1;
    s32 k;
    s32 hat;
    s32 t;

    hat = 0;
    Vec4_Default(&p);
    SoultreeObject_GetPosition(self->puck->base.body->model, &p);
    VEC4_SET(&a, p.x - self->teams[0].goal->position.x, p.y - self->teams[0].goal->position.y,
             p.z - self->teams[0].goal->position.z, 1.0f);
    VEC4_SET(&b, p.x - self->teams[1].goal->position.x, p.y - self->teams[1].goal->position.y,
             p.z - self->teams[1].goal->position.z, 1.0f);
    d0 = Vec4_Len3(&a);
    d1 = Vec4_Len3(&b);
    t = (d0 < d1) ? 0 : 1;
    if ((&self->teams[t])->lastTouch != NULL) {
        for (k = 0; k < (&self->teams[t])->count; k++) {
            if ((&self->teams[t])->vehicles[k] == (&self->teams[t])->lastTouch) {
                (&self->teams[t])->goals[k]++;
                if ((&self->teams[t])->goals[k] % 3 == 0) {
                    hat = 1;
                    GO_CALL(self->hatTrick, GO_SLOT_ACTIVATE, void (*)(GameObject *))(
                        &self->hatTrick->base);
                }
            }
        }
    }
    if (hat) {
        if ((text = INFO_TEXT()) != NULL)
            QuadzillaInfoText_Show(text, 3.0f, "Hat trick!", 0, 1, -1.0f, -1);
        ResponseEmitter_Trigger(self->crowd, 3, 0, 0);
    } else {
        ResponseEmitter_Trigger(self->crowd, FTOI(RAND01() * 2.0f) + 1, 0, 0);
    }
    self->stopTime = hat ? 6.0f : 4.0f;
    IndicatorEnabler_Enable(self->teams[t].indicator, self->stopTime);
    self->teams[t].score++;
    for (k = 0; k < 2; k++)
        self->teams[k].lastTouch = NULL;
    if (OVM(&self->base)->signs[0] != NULL)
        QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)OVM(&self->base)->signs[0], t + 4, 4.0f);
    if (t == 0) {
        score = OVM(&self->base)->team1ScoreText;
        MENUITEM_CALL(score, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(score, 0);
    } else {
        score = OVM(&self->base)->team2ScoreText;
        MENUITEM_CALL(score, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(score, 0);
    }
    GO_CALL(self->siren, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->siren, 0);
    self->state = HOCKEY_STOPPED;
}

/* v / |v|, as a temporary (normalised into a local, copied) */
struct Hockey_Normalized : Vec4 {
    Hockey_Normalized(const Vec4 &v)
    {
        Vec4 r;

        Vec4_Default(&r);
        Vec4_Normalize(&r, &v);
        *(Vec4 *)this = r;
    }
};

/* v * k (x, y, z; w 1), as a temporary */
struct Hockey_Half : Vec4 {
    Hockey_Half(const Vec4 &v, float k) { float s = k; VEC4_SET(this, v.x * s, v.y * s, v.z * s, 1.0f); }
};

/* 0x00336c90 (1208 B) the face-off: the racers on (still), each team's on
   a 30 ft arc of its half about the centre (on the ground between the
   goals), facing it; the puck held 5 ft over the centre; the drop 2 s
   later */
void HockeyEvent_FaceOff(HockeyEvent *self)
{
    QuadzillaVehicle *v;
    Vec4 centre;
    Vec4 across;
    Vec4 a;
    Vec4 look;
    float angle;
    float step;
    float radius;
    s32 t;
    s32 k;

    centre = Hockey_Half(Vec4Sum(self->teams[0].goal->position, self->teams[1].goal->position), 0.5f);
    Terrain_GetGround(self->base.scene->base.terrain, &centre, NULL, 0, NULL);
    across = Vec4Diff(self->teams[0].goal->position, self->teams[1].goal->position);
    Vec4_RotateAbout(&s_axisY, &across, &across, -1.5707964f);
    GO_CALL(self, EVENT_SLOT_ACTIVATE_RACERS, void (*)(HockeyEvent *, s32))(self, 1);
    radius = HOCKEY_FACEOFF_RADIUS;
    Vec4_Default(&a);
    Vec4_Default(&look);
    for (t = 0; t < 2; t++) {
        step = 3.1415927f / (float)(self->teams[t].count + 1);
        for (k = 0; k < self->teams[t].count; k++) {
            angle = WrapPi((float)t * 3.1415927f - step * (float)(k + 1));
            Vec4_RotateAbout(&s_axisY, &across, &a, angle);
            Vec4_Normalize(&a, &a);
            a = Vec4Sum(centre, Vec4Scaled(a, radius));
            look = Hockey_Normalized(Vec4Diff(centre, a));
            v = self->teams[t].vehicles[k];
            QuadzillaVehicle_Reset(v, &a, &look, NULL, 0);
            PhysicsRigidBody_SetMoveAxes(self->teams[t].vehicles[k]->base.base.body, 0, 1, 0);
            PhysicsRigidBody_SetSpinAxes(self->teams[t].vehicles[k]->base.base.body, 1, 0, 1);
            REC_FLAGS(self->teams[t].vehicles[k]->base.base.driver) &= ~RECF_RACING;
        }
    }
    GO_CALL(self->puck, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->puck->base.base);
    self->puck->base.position = centre;
    self->puck->base.position.y += 5.0f;
    GO_CALL(self->puck, PO_SLOT_PLACE, void (*)(PhysicsObject *))(&self->puck->base);
    self->faceOffTime = 2.0f;
}

/* 0x00337150 (1688 B) the drop: the puck up to 10 ft from the centre
   (between the goals) on a random heading, 3 to 11 ft up, at a random
   tilt, thrown back across the centre at up to 6 ft/s with a random spin;
   the racers free; the play on */
void HockeyEvent_DropPuck(HockeyEvent *self)
{
    Vec4 centre;
    Vec4 d;
    float r;
    float s;
    float a;
    float b;
    float c;
    s32 t;
    s32 k;

    centre = Hockey_Half(Vec4Sum(self->teams[0].goal->position, self->teams[1].goal->position), 0.5f);
    Vec4_Default(&d);
    Vec4_RotateAbout(&s_axisY, &s_axisZ, &d, WrapPi(RAND01() * 6.2831855f));
    VU0_NORMALIZE(&d, &(const Vec4 &)Hockey_Neg(d));       /* towards the centre */
    r = RS_Rand01();
    self->puck->base.position = Vec4Sum(centre, Vec4Scaled(Vec4Scaled(Hockey_Neg(d), r), 10.0f));
    s = RAND01();
    self->puck->base.position.y += s * 8.0f + 3.0f;
    a = RAND01();
    b = RAND01();
    c = RAND01();
    self->puck->base.axisA = Hockey_Normalized(Vec4Make(c, b, a, 1.0f));
    a = RAND01() / 3.0f;
    b = RAND01();
    c = RAND01() / 3.0f;
    self->puck->base.axisB = Hockey_Normalized(Vec4Make(c, b, a, 1.0f));
    GO_CALL(self->puck, PO_SLOT_PLACE, void (*)(PhysicsObject *))(&self->puck->base);
    GO_CALL(self->puck, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->puck->base.base);
    RB_CALL(self->puck->base.body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->puck->base.body, 1);
    s = RAND01() * 6.0f;
    self->puck->base.body->velocity = Vec4Scaled(d, s);
    b = RAND01() * 2.0f;
    a = RAND01() * 2.0f;
    c = RAND01() * 2.0f;
    self->puck->base.body->spin = Vec4Make(c, a, b, 1.0f);
    for (t = 0; t < 2; t++) {
        for (k = 0; k < self->teams[t].count; k++) {
            PhysicsRigidBody_SetMoveAxes(self->teams[t].vehicles[k]->base.base.body, 1, 1, 1);
            PhysicsRigidBody_SetSpinAxes(self->teams[t].vehicles[k]->base.base.body, 1, 1, 1);
            REC_FLAGS(self->teams[t].vehicles[k]->base.base.driver) |= RECF_RACING;
        }
    }
    self->state = HOCKEY_PLAY;
}

/* 0x003377f0 (276 B) vtable slot 67: the event's; the hat trick's
   emitters off, the teams' scores and goals cleared, their lights off;
   the clock set; the messages and the scores' texts again; the
   face-off. 1 */
int HockeyEvent_Start(HockeyEvent *self)
{
    MenuItem *score;
    s32 t;

    QuadzillaEvent_Start(&self->base);
    GO_CALL(self->hatTrick, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&self->hatTrick->base);
    for (t = 0; t < 2; t++) {
        self->teams[t].score = 0;
        self->teams[t].goals[0] = 0;
        self->teams[t].goals[1] = 0;
        self->teams[t].goals[2] = 0;
        self->teams[t].lastTouch = NULL;
        GO_CALL(self->teams[t].indicator, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(
            &self->teams[t].indicator->base);
    }
    self->timeLeft = SETTINGS()->timeLimit;
    self->state = HOCKEY_IDLE;
    self->faceOffTime = 0.0f;
    self->stopTime = 0.0f;
    QuadzillaInfoText_Hide((GameObject *)OVM(&self->base)->infoText, 0);
    if ((score = OVM(&self->base)->team1ScoreText) != NULL)
        MENUITEM_CALL(score, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(score, 0);
    if (OVM(&self->base)->team1ScoreText != NULL) {   /* (as the original: not the second's) */
        score = OVM(&self->base)->team2ScoreText;
        MENUITEM_CALL(score, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(score, 0);
    }
    HockeyEvent_FaceOff(self);
    self->state = HOCKEY_FACEOFF;
    return 1;
}

/* 0x00337910 (132 B) vtable slot 68: the racers back on, the event's; the
   siren stopped, the jukebox's music started again if idle */
int HockeyEvent_Restart(HockeyEvent *self)
{
    PSXMusic *music;
    int r;

    QuadzillaRacers_ActivateAll(self->base.racers);
    r = QuadzillaEvent_Restart(&self->base);
    GO_CALL(self->siren, SOUND_SLOT_STOP, void (*)(void *, s32))(self->siren, 0);
    music = GAME()->jukebox->music;
    if (music->mode == MUSIC_IDLE)
        GO_CALL(music, MUSIC_SLOT_PLAY_RANDOM, s32 (*)(PSXMusic *, int))(music, 1);
    return r;
}

/* 0x003379a0 (72 B) the game over (Tick): the racers off, the results
   menu ("HockeyOver Menu") */
void HockeyEvent_End(HockeyEvent *self)
{
    GameObject *menu;

    QuadzillaRacers_DeactivateAll(self->base.racers);
    menu = (GameObject *)OVM(&self->base)->summary;
    GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, 0, -1);
    self->state = HOCKEY_IDLE;
}

/* 0x003379f0 (84 B) vtable slot 63: the event's; a shadow kept for the
   puck (4 with more than two players, else 2 lod). 1 */
int HockeyEvent_LoadShadows(HockeyEvent *self)
{
    QuadzillaEvent_LoadShadows(&self->base);
    QuadzillaScene_AddEmptyShadows(self->base.scene, 1, 2 < SETTINGS()->players ? 4 : 2);
    return 1;
}

/* a vector's x, y and z times k, w 1, as a temporary */
struct Vec4Times : Vec4 {
    Vec4Times(const Vec4 &v, float k) { float s = k; VEC4_SET(this, v.x * s, v.y * s, v.z * s, 1.0f); }
};
struct Vec4TimesM : Vec4 {
    Vec4TimesM(const Vec4 &v, float k) { x = v.x * k; y = v.y * k; z = v.z * k; w = 1.0f; }
};
static inline float Vec4_Len3(const Vec4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* 0x00337a50 (328 B) vtable slot 73: the rink's centre (on the ground
   between the goals) and, asked for, half the goals' distance. 1 */
int HockeyEvent_ArenaCenter(HockeyEvent *self, Vec4 *center, float *radius)
{
    *center = Vec4Times(Vec4Sum(self->teams[0].goal->position, self->teams[1].goal->position), 0.5f);
    Terrain_GetGround(self->base.scene->base.terrain, center, NULL, 0, NULL);
    if (radius != NULL) {
        *radius = Vec4_Len3(Vec4Diff(self->teams[0].goal->position, self->teams[1].goal->position)) / 2.0f;
    }
    return 1;
}

/* 0x00337ba0 (52 B) */
HockeyPuck *HockeyPuck_ctor(HockeyPuck *self, int active)
{
    PhysicsObject_ctor(&self->base, active);
    self->base.base.vptr = HOCKEYPUCK_VTABLE;
    return self;
}

/* 0x00337be0 (504 B) "hockeypuck.psg" at pos: 100 lb, a disc's inertia
   (its model's box: radius x, half thickness y) about its centre at the
   box's top; its springs push the bodies it hits, at their centres, and
   bounce off walls (0.7); its spin drag 10 across; it never sleeps
   off-screen. NULL when it fails */
HockeyPuck *HockeyPuck_Create(HockeyPuck *self, Vec4 pos, Vec4 axisA,
                              Vec4 axisB, void *detectArg, void *water,
                              void *renderSpace, void *collisionSpace)
{
    Vec4 centre;
    Vec4 half;
    Vec4 m[4];
    PhysicsRigidBody *body;
    /* unused here as in the original: MWCC drops them, but their number decides
       the order of the call's constant arguments (100 before 2) */
    s32 i, j, k, n, c, d;

    if (PhysicsObject_Create(&self->base, pos, axisA, axisB, detectArg, water, "hockeypuck.psg",
                             renderSpace, collisionSpace) == NULL)
        return NULL;
    GO_CALL(self, PO_SLOT_SET_PHYSICS,
            void (*)(HockeyPuck *, float, float, float, float, float, float, float, float, float,
                     float, float, float, float, float, float, float))(
        self, 100.0f, 1.0f, 2.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.02f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f);
    Vec4_Default(&centre);
    Vec4_Default(&half);
    SoultreeObject_GetTreeBox(self->base.model, &centre, &half);
    float two = 2.0f;
    VU0_MATZERO(m);
    body = self->base.body;
    m[0].x = two * (half.x * (0.25f * body->mass * half.x) + half.y * (0.333f * body->mass * half.y));
    m[1].y = two * (half.x * (0.5f * self->base.body->mass * half.x));
    m[2].z = m[0].x;
    m[3].w = 1.0f;
    RB_CALL(self->base.body, RB_SLOT_SET_INERTIA, void (*)(PhysicsRigidBody *, const Vec4 *))(
        self->base.body, m);
    self->base.body->centreOfMass.y = half.y;
    self->base.springs->bodyImpulses = 1;
    self->base.springs->bodyImpulseAtCentre = 1;
    self->base.springs->bounceWall = 0.7f;
    self->base.springs->pushLinear = 0.25f;
    self->base.spinDrag.x = 10.0f;
    self->base.spinDrag.z = 10.0f;
    self->base.sleepOffscreen = 0;
    return self;
}

/* 0x00337de0 (32 B) vtable slot 12: the physics. 1 */
int HockeyPuck_Tick(HockeyPuck *self, float dt)
{
    PhysicsObject_Tick(&self->base, dt);
    return 1;
}

/* 0x00337e00 (96 B) */
HockeyPuck *HockeyPuck_dtor(HockeyPuck *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = HOCKEYPUCK_VTABLE;
        PhysicsObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00446638 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00446650 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446668 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00446678 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x004466a0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x004466c0 */
static const void *PhysicsObject_typeinfo_bases[] = {        /* 0x004466e0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsObject_typeinfo[2] = { "PhysicsObject", PhysicsObject_typeinfo_bases };       /* 0x00446708 */
static const void *HockeyPuck_typeinfo_bases[] = {           /* 0x00446710 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, (void *)PhysicsObject_typeinfo, 0, 0, 0,
};
static const void *HockeyPuck_typeinfo[2] = { "HockeyPuck", HockeyPuck_typeinfo_bases };          /* 0x00446740 */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x00446780 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x004467a0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x004467c0 */
static const void *HockeyEvent_typeinfo_bases[] = {          /* 0x004467d0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *HockeyEvent_typeinfo[2] = { "HockeyEvent", HockeyEvent_typeinfo_bases };         /* 0x004467f8 */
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
void PhysicsObject_Activate(struct PhysicsObject *);
void PhysicsObject_Deactivate(struct PhysicsObject *);
void PhysicsObject_Place(struct PhysicsObject *);
int PhysicsObject_PrepareGeom(struct PhysicsObject *);
void PhysicsObject_SetPhysics(struct PhysicsObject *, float, float, float, float, float, float, float, float, float, float, float, float, float, float, float, float);
void PhysicsObject_Step(struct PhysicsObject *, float);
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnCountdownThunk(struct RaceStatusEventInterface *, float, float, float);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceOverThunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnRaceStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *HockeyPuck_vtable[] = {                 /* 0x004606f0 */
    (void *)HockeyPuck_typeinfo, 0, (void *)HockeyPuck_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)PhysicsObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)PhysicsObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)HockeyPuck_Tick, (void *)GameObject_Slot13,
    (void *)PhysicsObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PhysicsObject_SetPhysics, (void *)PhysicsObject_Step,
    (void *)PhysicsObject_Place,
};
void *HockeyEvent_vtable[] = {                /* 0x00460770 */
    (void *)HockeyEvent_typeinfo, 0, (void *)HockeyEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)HockeyEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)HockeyEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)HockeyEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *HockeyEvent_vtable_30[] = {             /* 0x004607e4 */
    (void *)HockeyEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaEvent_OnFinishThunk, (void *)QuadzillaEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)QuadzillaEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)QuadzillaEvent_OnRaceStartThunk, (void *)QuadzillaEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)HockeyEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers, (void *)QuadzillaEvent_BuildScene,
    (void *)QuadzillaEvent_BuildEffects, (void *)HockeyEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)HockeyEvent_Start,
    (void *)HockeyEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaEvent_Exit, (void *)HockeyEvent_ArenaCenter,
    (void *)QuadzillaEvent_CloseMenus, (void *)QuadzillaEvent_ShowPopup, (void *)QuadzillaEvent_Quit,
    (void *)QuadzillaEvent_Finish, (void *)QuadzillaEvent_End, (void *)QuadzillaEvent_Slot79,
    (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81, (void *)QuadzillaEvent_Scored,
    (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer, (void *)QuadzillaEvent_Iface2,
    (void *)QuadzillaEvent_OnFinish, (void *)QuadzillaEvent_OnRaceOver, (void *)QuadzillaEvent_Iface6,
    (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8, (void *)QuadzillaEvent_OnTrigger,
    (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10, (void *)QuadzillaEvent_Iface11,
    (void *)QuadzillaEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13, (void *)QuadzillaEvent_OnStunt,
    (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart, (void *)QuadzillaEvent_OnGhostStop,
    (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu, (void *)QuadzillaEvent_OnOutOfTime,
    (void *)QuadzillaEvent_OnCountdown, (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaEvent_OnAirTime,
};

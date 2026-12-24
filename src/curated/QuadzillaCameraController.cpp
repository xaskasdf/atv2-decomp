/* QuadzillaCameraController.cpp - curated reconstruction of TU
 * "QuadzillaCameraController.cpp" (0x1f2b00-0x1f55cf, asserts at
 * 0x428b00): QuadzillaCameraController (vtable 0x456560 :
 * CameraController; see curated/quadzilla_camera.h), a player's cameras:
 * the chase camera's presets (the player's choice cycled by a key, the
 * pad turning and zooming it, a look-back while a key is held), the
 * first-person view, the jump camera while a key is held, the wreck
 * camera while the rider is down; the pre-race, TV and hockey cameras for
 * the first player; in replays the TV cameras cutting to the chase
 * presets by their odds, or the presets cycled and jump shots taken.
 * QuadzillaRaceEvent.cpp ends before it; CarEngineModel.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show */
#include "curated/quadzilla_game.h"     /* the settings, the event */
#include "curated/wrecker.h"            /* Wrecker: the rider down */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/hires_meter.h"        /* Profiler_Section */
#include "curated/psx_render.h"         /* g_gameConfig, Mem_*, strcpy */
#include "curated/quadzilla_overlay_manager.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  QuadzillaEvent_UpdateLayout(struct QuadzillaEvent *self, s32 players); /* 0x00214400 */
extern int   Terrain_Intersect(struct Terrain *self, const Vec4 *from, const Vec4 *to,
                                Vec4 *hit, void *a4, void *a5, void *a6);       /* 0x00169b60 */
extern s32   ControlInterface_MapLookup(ControlInterface *self, s32 action, s32 kind, s32 player); /* 0x00123120 */
extern int   GameObject_Pause(GameObject *self, int paused);                    /* 0x00106620 */
extern int   GameObject_KeyUp(GameObject *self, s32 a, s32 b);                  /* 0x00106870 */
extern float FastAtan2(float y, float x);                                       /* 0x001ab880 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern float sqrtf(float x);                                                    /* sqrt.s, VU0 */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "QuadzillaCameraController.cpp";

#define QCC_VTABLE              (QuadzillaCameraController_vtable)
#define QFC_VTABLE              (QuadzillaFollowCamera_vtable)
#define CINEMATOGRAPHER_VTABLE  (CinematographerCam_vtable)
#define FLT_BIG                 3.4028235e38f
#define PI                      3.1415927f
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define CONTROL()               ((ControlInterface *)GAME()->base.base.control)
#define SETTINGS()              ((u8 *)GAME()->settings)
#define SET_EVENT_TYPE()        (*(s32 *)(SETTINGS() + 0x4))
#define SET_CAM_MODE(p)         (((s32 *)(SETTINGS() + 0x630))[p])    /* a player's mode */
#define SET_CAM_PRESET(p)       (GAME()->settings->cameraPresets[p])    /* chase preset */
#define SET_CAM_LOCKED(p)       (GAME()->settings->field_650[p])   /* u8: the pad does not move it */
#define SET_ATTRACT()           (SETTINGS()[0x7d8])
#define SET_REPLAY_SHOTS()      (*(s32 *)(SETTINGS() + 0x187c))
#define EVENT_U8(e)             ((u8 *)(e))
#define EVENT_SCENE(e)          (*(u8 **)(EVENT_U8(e) + 0x3c))
#define EVENT_INPUT(e)          (*(u8 **)(EVENT_U8(e) + 0x40))    /* the players' axes */
#define EVENT_CONTROLLER0(e)    (*(QuadzillaCameraController **)(EVENT_U8(e) + 0x54))
#define EVENT_RACE_TYPE(e)      (*(s32 *)(EVENT_U8(e) + 0x84))
#define EVENT_LAYOUT(e)         (*(s32 *)(EVENT_U8(e) + 0x88))
#define EVENT_REPLAY(e)         (*(s32 *)(EVENT_U8(e) + 0x124))
#define EVENT_SLOT_APPLY_LAYOUT 0xe8    /* (s32) */
#define EVENT_OVERLAYS()        (*(void **)((u8 *)GAME()->event + 0xc0))
#define OVERLAYS_MESSAGES(o)    (*(void **)&((QuadzillaOverlayManager *)((o)))->infoText)
#define AXIS_X(e, p)            (*(float *)((((u8 **)(EVENT_INPUT(e) + 0x64))[p]) + 0x24))
#define AXIS_Y(e, p)            (*(float *)((((u8 **)(EVENT_INPUT(e) + 0x74))[p]) + 0x24))
#define SCENE_START(s)          (*(Vec4 **)((s) + 0x348))
#define SCENE_TERRAIN(s)        (*(struct Terrain **)((s) + 0x400))
#define SCENE_WATER(s)          (*(struct Water **)((s) + 0x404))
#define SCENE_SPACE(s)          (**(void ***)((s) + 0x4cc))
#define RIDER_WRECK(v)          (*(Wrecker **)((u8 *)(v)->rider + 0x24c))
#define RIDER_SCENE_STATE(v)    (*(s32 *)((u8 *)(v)->rider + 0x408))
#define RIDER_SCENE_TIME(v)     (*(float *)((u8 *)(v)->rider + 0x3fc))
#define VEH_LOOK_BACK(v)        (*(s32 *)((u8 *)(v) + 0x860))   /* the rider looks back */
#define VEH_AIRBORNE_HIT(v)     (*(s32 *)((u8 *)(v) + 0x90c))
#define VEH_ARROW_GO(v)         ((GameObject *)((u8 *)(v)->arrow + 8))
#define VEH_RUNWAY_GO(v)        ((GameObject *)((u8 *)(v)->runway + 8))
#define DRIVER_LOOK_HELD(v)     ((v)->base.base.driver[1] & 0x40)
#define CTL_PRESSED(a, p)       (VIRTUAL_CALL(CONTROL(), vptr, 0x18, int (*)(ControlInterface *, u32, s32, u32, s32))(CONTROL(), (a), 2, 0x3f, (p)))
#define FOLLOW_PRESET(c)        (&(c)->follow->base.presets[(c)->follow->base.preset])

/* the actions the cameras answer to */
#define ACT_ZOOM                0x0f
#define ACT_WIDEN               0x10
#define ACT_LOOK_BACK           0x11
#define ACT_CHANGE_VIEW         0x12
#define ACT_THRILL              0x13

/* the vector header (static initializer 0x0044e1b0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a72c0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a72d0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a72e0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a72f0 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = 1.0f / SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* the overlays' message box, or NULL */
static inline void *Overlays_Messages(void)
{
    return OVERLAYS_MESSAGES(EVENT_OVERLAYS());
}

/* 0x001f2b00 (188 B) */
QuadzillaCameraController *QuadzillaCameraController_ctor(QuadzillaCameraController *self,
                                                          int active)
{
    CameraController_ctor(&self->base, active);
    self->base.base.vptr = QCC_VTABLE;
    Vec4_Default(&self->stickGain);
    Vec4_Default(&self->deadZone);
    self->event = NULL;
    self->vehicle = NULL;
    self->player = 0;
    self->preRace = NULL;
    self->follow = NULL;
    self->thrill = NULL;
    self->tv = NULL;
    self->cinematographer = NULL;
    self->wreck = NULL;
    self->firstPerson = NULL;
    self->hockey = NULL;
    self->mode = -1;
    self->prevMode = 0;
    self->prevPreset = 0;
    self->deadZone.x = 0.4f;
    self->deadZone.y = 0.4f;
    self->deadZone.z = 0.4f;
    self->stickGain.x = 0.5f;
    self->stickGain.y = 0.5f;
    self->stickGain.z = 0.5f;
    self->disabled = 0;
    self->thrillTime = 0.0f;
    self->thrillWait = 0.0f;
    self->followTime = 4.0f;
    self->autoPreset = 0;
    self->nextPreset = 0;
    return self;
}

/* 0x001f2bc0 (348 B) GameObject vtable slot 0: the cameras */
QuadzillaCameraController *QuadzillaCameraController_dtor(QuadzillaCameraController *self,
                                                          short flag)
{
    QuadzillaFollowCamera *f;
    CameraBehavior *c;

    if (self != NULL) {
        self->base.base.vptr = QCC_VTABLE;
        f = self->follow;
        if (f != NULL) {                                    /* ~QuadzillaFollowCamera (inlined) */
            if (f != NULL) {                                /* (its own test) */
                f->base.base.vptr = QFC_VTABLE;
                SimpleFollowCam_dtor(&f->base, 0);
                Mem_Delete(f);
            }
        }
        if (self->thrill != NULL)
            QuadzillaThrillCamera_dtor(self->thrill, 1);
        c = self->cinematographer;
        if (c != NULL) {                                    /* ~CinematographerCam (inlined) */
            if (c != NULL) {                                /* (its own test) */
                c->vptr = CINEMATOGRAPHER_VTABLE;
                CameraBehavior_dtor(c, 0);
                Mem_Delete(c);
            }
        }
        if (self->wreck != NULL)
            QuadzillaCameraWreck_dtor(self->wreck, 1);
        if (self->tv != NULL)
            QuadzillaCameraTV_dtor(self->tv, 1);
        if (self->preRace != NULL)                          /* its virtual dtor */
            if (self->preRace != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->preRace, base.base.vptr, 0x18, void (*)(QuadzillaCameraPreRace *, short))(
                    self->preRace, 1);
        if (self->firstPerson != NULL)
            QuadzillaCameraFirstPerson_dtor(self->firstPerson, 1);
        if (self->hockey != NULL)
            QuadzillaCameraHockey_dtor(self->hockey, 1);
        CameraController_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001f2d20 (1740 B) the controller on camera for the player's quad:
   the first player's pre-race camera (its intro when racing, not in the
   attract mode), the track's TV cameras ("tracks\") and hockey's camera;
   the chase camera with 7 default presets (its presets the first
   player's in a split screen), the jump camera, the first-person view
   and the wreck camera, all kept above the ground and water (and low
   indoors); the quad followed; the mode and preset given. NULL when a
   camera cannot be made (layout not used)
   The (void)0 stand for something the original had here, not known what: MWCC
   never sets the "has a call" byte of a constant's node, it keeps whatever the
   parser's memory held, and so how much was parsed before a call decides which
   of its constants are loaded first. */
QuadzillaCameraController *QuadzillaCameraController_Init(QuadzillaCameraController *self,
                                                          Camera *camera, s32 layout, void *scene,
                                                          void *event, s32 indoor, s32 player,
                                                          struct QuadzillaVehicle *vehicle,
                                                          s32 mode, s32 preset)
{
    (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0;
    (void)0; (void)0; (void)0; (void)0;
    FollowPreset presets[7];
    Vec4 start;
    WreckParams wp;
    QuadzillaCameraPreRace *pr;
    QuadzillaCameraHockey *hk;
    QuadzillaCameraTV *tv;
    QuadzillaFollowCamera *fc;
    QuadzillaThrillCamera *thrill;
    QuadzillaCameraFirstPerson *fp;
    QuadzillaCameraWreck *wreck;
    SimpleFollowCam *copyFollow;
    FirstPersonCamera *copyFp;
    s32 intro, i;

    (void)layout;
    if (!(CameraController_Init(&self->base, camera) != NULL))
        return NULL;
    self->event = event;
    self->player = player;
    if (self->player == 0) {
        if ((pr = (QuadzillaCameraPreRace *)Mem_New(0x200, kFile, 130)) != NULL)
            pr = QuadzillaCameraPreRace_ctor(pr);
        self->preRace = pr;
        intro = (!(SET_ATTRACT() != 0) && EVENT_RACE_TYPE(self->event) == 1);
        QuadzillaCameraPreRace_Init(self->preRace, self->event, self, (u8)intro,
                                    SET_EVENT_TYPE() == EVENT_OBJECTIVE, 0, 1); /* loop */
        tv = (QuadzillaCameraTV *)Mem_New(0xe0, kFile, 143);
        if (tv != NULL)
            tv = QuadzillaCameraTV_ctor(tv);
        self->tv = tv;
        if (self->tv != NULL && !QuadzillaCameraTV_Load(self->tv, "tracks\\")) {
            QuadzillaCameraTV_dtor(self->tv, 1);
            self->tv = NULL;
        }
        if (SET_EVENT_TYPE() == EVENT_HOCKEY) {
            hk = (QuadzillaCameraHockey *)Mem_New(0xb0, kFile, 156);
            if (hk != NULL)
                hk = QuadzillaCameraHockey_ctor(hk);
            self->hockey = hk;
        }
    }
    /* the presets' vectors constructed element by element (C++ array
       construction, unrolled) */
    Vec4_Default(&presets[0].lookFilters);
    Vec4_Default(&presets[0].posFilters);
    Vec4_Default(&presets[1].lookFilters);
    Vec4_Default(&presets[1].posFilters);
    Vec4_Default(&presets[2].lookFilters);
    Vec4_Default(&presets[2].posFilters);
    Vec4_Default(&presets[3].lookFilters);
    Vec4_Default(&presets[3].posFilters);
    Vec4_Default(&presets[4].lookFilters);
    Vec4_Default(&presets[4].posFilters);
    Vec4_Default(&presets[5].lookFilters);
    Vec4_Default(&presets[5].posFilters);
    Vec4_Default(&presets[6].lookFilters);
    Vec4_Default(&presets[6].posFilters);
    for (i = 0; i < 7; i++) {
        presets[i].id = i;
        strcpy(presets[i].name, "DEFAULT CAM");
        presets[i].angleY = 3.1415923f;
        presets[i].angleX = 1.0122908f;
        presets[i].followDist = 13.5f;
        presets[i].fov = 85.0f;
        presets[i].revAngleX = 0.0f;
        presets[i].revFollow = 10.0f;
        presets[i].revLookAhead = 10.0f;
        presets[i].switchSpeed = 0.35f;
        presets[i].cycle = 1;
        presets[i].filter = 1;
        presets[i].lookAhead = 15.0f;
        presets[i].lookBack = 0;
        presets[i].cameraSwing = 1.0f;
        presets[i].lookSwing = 1.0f;
        presets[i].minFollowDist = 10.0f;
        presets[i].maxFollowDist = 100.0f;
        presets[i].minFov = 40.0f;
        presets[i].maxFov = 110.0f;
        {
            float fl_ = 0.3f;

            presets[i].lookFilters = Vec4Make(fl_, 0.3f, 0.3f, 1.0f);
        }
        presets[i].posFilters = Vec4Make(0.225f, 0.225f, 0.225f, 1.0f);
    }
    fc = (QuadzillaFollowCamera *)Mem_New(0x110, kFile, 192);
    if (fc != NULL)
        fc = QuadzillaFollowCamera_ctor(fc);
    self->follow = fc;
    start = (SCENE_START(((u8 *)scene)) != NULL) ? *SCENE_START(((u8 *)scene)) : (Vec4 &)s_origin;
    copyFollow = (self->player == 0) ? NULL : &EVENT_CONTROLLER0(self->event)->follow->base;
    if (!QuadzillaFollowCamera_Init(self->follow, &start, SCENE_SPACE(((u8 *)scene)), 7, presets,
                                    SCENE_TERRAIN(((u8 *)scene)), SCENE_WATER(((u8 *)scene)), copyFollow, 0.55f,
                                    indoor ? 130.0f : FLT_BIG, 0.6f, 2.0f))
        return NULL;
    thrill = (QuadzillaThrillCamera *)Mem_New(0x80, kFile, 216);
    if (thrill)
        thrill = QuadzillaThrillCamera_ctor(thrill);
    self->thrill = thrill;
    if (!QuadzillaThrillCamera_Init(self->thrill, 70.0f, 10.0f, 200.0f, 20.0f, 5.0f,
                                    indoor ? 130.0f : FLT_BIG))
        return NULL;
    self->thrill->terrain = SCENE_TERRAIN(((u8 *)scene));
    self->thrill->water = SCENE_WATER(((u8 *)scene));
    fp = (QuadzillaCameraFirstPerson *)Mem_New(0x90, kFile, 233);
    if (fp != NULL)
        fp = QuadzillaCameraFirstPerson_ctor(fp);
    self->firstPerson = fp;
    copyFp = (self->player == 0) ? NULL : &EVENT_CONTROLLER0(self->event)->firstPerson->base;
    if (!QuadzillaCameraFirstPerson_Init(self->firstPerson, SCENE_TERRAIN(((u8 *)scene)), &s_origin, copyFp,
                                         100.0f, 0.2f))
        return NULL;
    self->firstPerson->water = SCENE_WATER(((u8 *)scene));
    wp.angleY = 1.5707961f;
    wp.angleX = 0.34906581f;
    wp.dist = 35.0f;
    wp.fov = 75.0f;
    wp.minDist = 30.0f;
    wp.maxDist = 90.0f;
    wp.minFov = 25.0f;
    wp.maxFov = 85.0f;
    wreck = (QuadzillaCameraWreck *)Mem_New(0x340, kFile, 278);
    if (wreck != NULL)
        wreck = QuadzillaCameraWreck_ctor(wreck);
    self->wreck = wreck;
    if (!QuadzillaCameraWreck_Init(self->wreck, &wp, 1, 0.4f, indoor ? 120.0f : FLT_BIG, 1.2f,
                                   1.2f, 5.0f, 80.0f))
        return NULL;
    self->wreck->terrain = SCENE_TERRAIN(((u8 *)scene));
    self->wreck->water = SCENE_WATER(((u8 *)scene));
    if (self->preRace != NULL)
        CameraController_AddBehavior(&self->base, &self->preRace->base.base);
    if (self->tv != NULL)
        CameraController_AddBehavior(&self->base, &self->tv->base.base);
    if (self->hockey != NULL)
        CameraController_AddBehavior(&self->base, &self->hockey->base);
    CameraController_AddBehavior(&self->base, &self->follow->base.base);
    CameraController_AddBehavior(&self->base, &self->firstPerson->base.base);
    CameraController_AddBehavior(&self->base, &self->wreck->base);
    CameraController_AddBehavior(&self->base, &self->thrill->base.base);
    QuadzillaCameraController_SetVehicle(self, vehicle);
    QuadzillaCameraController_SetMode(self, mode, preset, 0, 0, 1);
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    return self;
}

/* 0x001f33f0 (316 B) the cameras on vehicle (its body, its rider's for
   the wreck and TV cameras); its heading arrow and runway lights moved
   under the controller */
void QuadzillaCameraController_SetVehicle(QuadzillaCameraController *self,
                                          struct QuadzillaVehicle *vehicle)
{
    if (!(self->vehicle == vehicle)) {
        if (self->vehicle != NULL) {
            if (self->vehicle->arrow != NULL)
                GameObject_Unlink(VEH_ARROW_GO(self->vehicle));
            if (self->vehicle->runway != NULL)
                GameObject_Unlink(VEH_RUNWAY_GO(self->vehicle));
        }
        QuadzillaCameraFirstPerson_SetVehicle(self->firstPerson, vehicle);
        QuadzillaFollowCamera_SetVehicle(self->follow, vehicle);
        QuadzillaCameraWreck_ClearBodies(self->wreck);
        QuadzillaCameraWreck_AddBody(self->wreck, vehicle->base.base.body);
        QuadzillaCameraWreck_AddBody(self->wreck, RIDER_WRECK(vehicle)->body);
        SimpleThrillCamera_Set(&self->thrill->base, vehicle->base.base.body, 3.0f, 70.0f);
        self->thrill->vehicle = vehicle;
        if (self->tv != NULL) {
            float d = 3.0f;

            SimpleTVCamera_Set(&self->tv->base, RIDER_WRECK(vehicle)->body, d, 80.0f);
        }
        if (vehicle->arrow != NULL)
            GameObject_AddChild(&self->base.base, UPCAST(GameObject, 8, vehicle->arrow),
                                2);
        if (vehicle->runway != NULL)
            GameObject_AddChild(&self->base.base,
                                UPCAST(GameObject, 8, vehicle->runway), 2);
        self->vehicle = vehicle;
    }
}

/* 0x001f3530 (1652 B) GameObject vtable slot 12: a replay's cameras; else
   by mode - the chase camera turned and zoomed by the pad (the wreck
   camera when the rider goes down, the first-person view while its
   look key is held); the wreck camera's end; the first-person view
   turned by the pad or looking back (sometimes the wreck camera, the
   chase camera's look-back preset while its key is held); the rest the
   wreck camera when the rider goes down. Then the behaviour run */
void QuadzillaCameraController_Tick(QuadzillaCameraController *self, float dt)
{
    static s32 s_prof = Profiler_Section("JSCamCntrTick"); /* 0x004a7300, guarded */
    CameraInput in, look;
    float zero;

    (void)s_prof;
    if (EVENT_REPLAY(self->event) != 0) {
        QuadzillaCameraController_UpdateReplay(self, dt);
    } else {
    switch (self->mode) {
    case QCC_MODE_FOLLOW:
        if (RIDER_WRECK(self->vehicle)->state != 0) {
            QuadzillaCameraController_SetMode(self, QCC_MODE_WRECK, -1, 1, 1, 0);
            break;
        }
        if (self->follow->base.preset == 6) {
            if (!DRIVER_LOOK_HELD(self->vehicle))
                QuadzillaCameraController_SetMode(self, QCC_MODE_FIRST_PERSON, -1, 0, 0, 0);
            break;
        }
        if (SET_CAM_LOCKED(self->player) != 0 || self->follow->base.preset == 3)
            break;
        in.zoom = CTL_PRESSED(ACT_ZOOM, self->player);
        in.widen = CTL_PRESSED(ACT_WIDEN, self->player);
        in.field_08[0] = 0;
        in.field_08[1] = 0;
        in.field_08[2] = 0;
        in.field_08[4] = 0;
        in.field_08[5] = 0;
        in.x = self->stickGain.z * -AXIS_X(self->event, self->player);
        in.y = self->stickGain.z * -AXIS_Y(self->event, self->player);
        zero = 0.0f;
        if (FABSF(in.x) < self->deadZone.z)
            in.x = zero;
        if (FABSF(in.y) < self->deadZone.z)
            in.y = 0.0f;
        VIRTUAL_CALL(&(self->follow)->base.base, vptr, CAM_SLOT_IDLE, void (*)(CameraBehavior *, const CameraInput *))(
            &self->follow->base.base, &in);
        break;
    case QCC_MODE_FIRST_PERSON:
        if (RIDER_WRECK(self->vehicle)->state != 0 && self->firstPerson->riderDown == 0) {
            if (Random_Range(0, 3) == 0)
                QuadzillaCameraController_SetMode(self, QCC_MODE_WRECK, -1, 0, 1, 0);
            break;
        }
        if (DRIVER_LOOK_HELD(self->vehicle)) {
            QuadzillaCameraController_SetMode(self, QCC_MODE_FOLLOW, 6, 0, 0, 0);
            break;
        }
        if (CTL_PRESSED(ACT_LOOK_BACK, self->player)) {
            FirstPersonCamera_TurnTo(&self->firstPerson->base, 1, PI);
            VEH_LOOK_BACK(self->vehicle) = 1;
            break;
        }
        look.x = -AXIS_X(self->event, self->player);
        look.y = -AXIS_Y(self->event, self->player);
        if ((!(FABSF(look.x) <= 1.0f) || !(FABSF(look.y) <= 1.0f)) && SET_CAM_LOCKED(self->player) == 0)
            FirstPersonCamera_TurnTo(&self->firstPerson->base, 0, FastAtan2(look.x, look.y));
        else
            FirstPersonCamera_TurnTo(&self->firstPerson->base, 0, 0.0f);
        break;
    case QCC_MODE_WRECK:
        if (RIDER_WRECK(self->vehicle)->state == 0)
            QuadzillaCameraController_SetMode(self, -1, -1, SET_CAM_PRESET(self->player), 0, 0);
        break;
    case QCC_MODE_THRILL:
    case QCC_MODE_PRERACE:
    case QCC_MODE_HOCKEY:
        break;
    default:
        if (RIDER_WRECK(self->vehicle)->state != 0)
            QuadzillaCameraController_SetMode(self, QCC_MODE_WRECK, -1, 0, 1, 0);
        break;
    }
    }
    CameraController_Tick(&self->base, dt);
}

/* 0x001f3bb0 (2380 B) a replay's cameras (not while paused): with TV
   cameras, a cut picks by the new camera's odds a chase preset (else the
   TV camera stays), sometimes snapping; between cuts, now and then
   (every 4 s at most, a race's rider in the scene, not on a look-back
   preset) the pre-race camera's shot 6. Without, (not in training) jump
   shots while airborne (2.5 s, 5 s apart, cut when the ground hides the
   quad) and the chase presets cycled every 4 s on the ground */
void QuadzillaCameraController_UpdateReplay(QuadzillaCameraController *self, float dt)
{
    static u32 s_lastShot;          /* 0x004a7308 (function-local, set once to 0) */
    static s8  s_lastShotSet;       /* gp-0x7b1c */
    Vec4 out;
    s32 odds[8];
    Vec4 hit, from, to;
    s32 found, mode, preset, sum, r, i, thrill;
    u32 now;

    if (GAME()->base.base.paused != 0)
        return;
    if (self->tv != NULL) {
        Vec4_Default(&out);
        if (VIRTUAL_CALL(self->tv, base.base.vptr, TVC_SLOT_CHOOSE_SPOT, int (*)(QuadzillaCameraTV *, const Vec4 *, Vec4 *, float))(self->tv, &self->vehicle->pos, &out, dt)) {
            QuadzillaCameraTV_GetOdds(self->tv, odds);
            found = 0;
            mode = QCC_MODE_TV;
            preset = -1;
            sum = 0;
            r = Random_Range(0, 99);
            for (i = 0; i <= 5; i++) {
                sum += odds[i];
                if (r < sum) {
                    preset = i;
                    mode = QCC_MODE_FOLLOW;
                    found = 1;
                    break;
                }
            }
            if (!found) {
                sum += odds[6];
                if (r < sum) {
                    mode = QCC_MODE_FOLLOW;
                    preset = 4;
                    found = 1;
                }
            }
            if (!found)
                mode = QCC_MODE_TV;
            found = 0;
            QuadzillaCameraController_SetMode(self, mode, preset, Random_Range(0, 3) == 0, found, 0);
            return;
        }
        if (SET_REPLAY_SHOTS() != 0 && *(s32 *)(EVENT_SCENE(self->event) + 0x658) != 0 &&
            self->mode == QCC_MODE_FOLLOW && FOLLOW_PRESET(self)->lookBack == 0) {
            if (!s_lastShotSet) {
                s_lastShotSet = 1;
                s_lastShot = 0;
            }
            if (self->preRace != NULL && RIDER_SCENE_STATE(self->vehicle) == 4 &&
                !(RIDER_SCENE_TIME(self->vehicle) <= 0.9f) && RIDER_SCENE_TIME(self->vehicle) < 1.1f &&
                self->follow->base.presetCount > 1) {
                now = Timer_Ms();
                if (!((float)(now - s_lastShot) <= 4000.0f) && Random_Range(0, 1) != 0) {
                    s_lastShot = Timer_Ms();
                    QuadzillaCameraPreRace_Cue(self->preRace, PRC_SHOT_FREEZE, 1, 0, 0.0f);
                    QuadzillaCameraController_SetMode(self, QCC_MODE_PRERACE, -1, 0, 0, 0);
                    QuadzillaCameraPreRace_Freeze(self->preRace, self->base.camera, QCC_MODE_FOLLOW, 5,
                                                  dt, 1.5f);
                    if (self->tv != NULL)
                        self->tv->switchTimer = FMAX(self->tv->switchTimer, 2.0f);
                }
            }
        }
    } else {
        if (SET_EVENT_TYPE() == EVENT_TRAINING)
            return;
        thrill = 0;
        if (self->vehicle->onGround == 0) {
            if (VEH_AIRBORNE_HIT(self->vehicle) != 0)
                self->thrillTime = 0.0f;
            if (self->thrillTime <= 0.0f) {
                if (!(self->thrillWait <= 0.0f)) {
                    self->thrillWait = self->thrillWait - dt;
                } else {
                    self->thrillTime = 2.5f;
                    self->thrillWait = 5.0f;
                }
            }
            if (!(self->thrillTime <= 0.0f)) {
                self->thrillTime = self->thrillTime - dt;
                thrill = 1;
                self->followTime = FMAX(self->followTime, 1.0f);
                Vec4_Default(&hit);
                from = self->base.camera->pos;
                to = self->vehicle->pos;
                if (Terrain_Intersect(self->vehicle->base.base.terrain, &from, &to, &hit, NULL, NULL, NULL)) {
                    self->thrillTime = 0.0f;
                    thrill = 0;
                    self->nextPreset = 1;
                }
                if (self->thrillTime < 0.0f)
                    self->thrillTime = 0.0f;
            }
        } else if (!(self->followTime <= 0.0f)) {
            self->followTime = self->followTime - dt;
            if (self->followTime <= 0.0f) {
                self->nextPreset = 1;
                self->followTime = 4.0f;
                self->thrillWait = FMAX(self->thrillWait, 1.0f);
            }
        }
        if (thrill) {
            QuadzillaCameraController_SetMode(self, QCC_MODE_THRILL, -1, 0, 0, 0);
        } else if (self->nextPreset != 0) {
            self->nextPreset = 0;
            self->autoPreset = (self->autoPreset + 1) % self->follow->base.presetCount;
            QuadzillaCameraController_SetMode(self, QCC_MODE_FOLLOW, self->autoPreset, 0, 0, 0);
        }
    }
}

/* v / |v| as a temporary (inlined) */
struct Vec4NormT : Vec4 {
    Vec4NormT(const Vec4 &v) { Vec4_Default(this); Normalized(this, &v); }
};

/* a copy of a vector, as a temporary */
struct Vec4CopyT : Vec4 {
    Vec4CopyT(const Vec4 &v) { *(Vec4 *)this = v; }
};

/* 0x001f4500 (584 B) a mode's view at once (the player's mode and preset
   for -1): the chase camera's preset, jumping; the first-person view,
   its look-at 15 ahead. 0 for another mode */
int QuadzillaCameraController_GetView(QuadzillaCameraController *self, s32 mode, s32 preset,
                                      Vec4 *pos, Vec4 *lookAt, float *fov, float dt)
{
    Vec4 dir;
    s32 lookSet;

    if (mode == -1) {
        if (SET_EVENT_TYPE() == EVENT_HOCKEY)
            mode = QCC_MODE_HOCKEY;
        else
            mode = SET_CAM_MODE(self->player);
        preset = SET_CAM_PRESET(self->player);
    }
    switch (mode) {
    case QCC_MODE_FOLLOW:
        lookSet = 1;
        self->follow->base.snap = 1;
        if (preset != SimpleFollowCam_GetPresetId(&self->follow->base))
            VIRTUAL_CALL(&(self->follow)->base, base.vptr, SFC_SLOT_SELECT_PRESET, s32 (*)(SimpleFollowCam *, s32, s32, s32))(
                &self->follow->base, preset, 0, 0);
        VIRTUAL_CALL(&(self->follow)->base.base, vptr, CAM_SLOT_GET_VIEW, void (*)(CameraBehavior *, s32 *, float, Vec4 *, Vec4 *, float *, Vec4 *, Vec4 *,
                   float *))(
            &self->follow->base.base, &lookSet, dt, pos, lookAt, fov, NULL, NULL, NULL);
        break;
    case QCC_MODE_FIRST_PERSON:
        lookSet = 0;
        Vec4_Default(&dir);
        self->firstPerson->base.reset = 1;
        VIRTUAL_CALL(&(self->firstPerson)->base.base, vptr, CAM_SLOT_GET_VIEW, void (*)(CameraBehavior *, s32 *, float, Vec4 *, Vec4 *, float *, Vec4 *, Vec4 *,
                   float *))(
            &self->firstPerson->base.base, &lookSet, dt, pos, lookAt, fov, &dir, NULL, NULL);
        *lookAt = Vec4Sum(*pos, Vec4Scaled(Vec4CopyT(Vec4NormT(dir)), 15.0f));
        break;
    default:
        return 0;
    }
    return 1;
}

/* the chase preset's name shown (inlined twice) */
static inline void Controller_AnnouncePreset(QuadzillaCameraController *self)
{
    void *msgs = Overlays_Messages();

    if (msgs != NULL)
        QuadzillaInfoText_Show((GameObject *)msgs, 2.0f, self->follow->base.presets[self->follow->base.preset].name, self->player, 1, -1.0f, -1);
}

/* 0x001f4750 (1000 B) GameObject vtable slot 23, the player's keys (none
   while disabled): the view key (not while looking back, not in
   training) - the chase camera's offsets cleared, else its next preset
   (the first-person view after the last), the first-person view back to
   the chase camera, the hockey camera's next view; the look-back key -
   the chase camera's look-back preset; the thrill key - the jump camera
   (not with hockey's) */
int QuadzillaCameraController_KeyDown(QuadzillaCameraController *self, ControlEvent *ev, s32 a2)
{
    SimpleFollowCam *f;

    if (self->player != ev->device)
        return 0;
    if (self->disabled != 0)
        return 0;
    if (ev->code == ControlInterface_MapLookup(CONTROL(), ACT_CHANGE_VIEW, 2, ev->device) &&
        !CTL_PRESSED(ACT_LOOK_BACK, self->player) && SET_EVENT_TYPE() != EVENT_TRAINING) {
        switch (self->mode) {
        case QCC_MODE_FOLLOW:
            f = &self->follow->base;
            if (f->preset == 6)
                return 0;
            if (f->distOffset || f->pitchOffset || f->yawOffset || f->fovOffset) {
                SimpleFollowCam_ClearOffsets(f);
                Controller_AnnouncePreset(self);
                break;
            }
            if (f->presets[f->preset].lookBack == 0)
                self->prevPreset = f->preset;
            VIRTUAL_CALL(&self->follow->base, base.vptr, SFC_SLOT_NEXT_PRESET,
                         void (*)(SimpleFollowCam *))(&self->follow->base);
            SET_CAM_MODE(self->player) = self->mode;
            SET_CAM_PRESET(self->player) = self->follow->base.preset;
            if (self->follow->base.preset == 0)
                QuadzillaCameraController_SetMode(self, QCC_MODE_FIRST_PERSON, -1, 0, 1, 0);
            else
                Controller_AnnouncePreset(self);
            break;
        case QCC_MODE_FIRST_PERSON:
            if (RIDER_WRECK(self->vehicle)->state == 0)
                QuadzillaCameraController_SetMode(self, QCC_MODE_FOLLOW, 0, 0, 1, 0);
            break;
        case QCC_MODE_HOCKEY:
            QuadzillaCameraHockey_NextView(self->hockey);
            break;
        case QCC_MODE_THRILL:
            break;
        }
    } else if (ev->code == ControlInterface_MapLookup(CONTROL(), ACT_LOOK_BACK, 2, ev->device)) {
        VEH_LOOK_BACK(self->vehicle) = 1;
        if (self->mode == QCC_MODE_FOLLOW)
            QuadzillaCameraController_SetMode(self, QCC_MODE_FOLLOW, 5, 0, 0, 0);
    } else if (ev->code == ControlInterface_MapLookup(CONTROL(), ACT_THRILL, 2, ev->device)) {
        if (self->mode != QCC_MODE_HOCKEY)
            QuadzillaCameraController_SetMode(self, QCC_MODE_THRILL, -1, 0, 0, 0);
    }
    return GameObject_KeyDown(&self->base.base, (s32)ev, a2);
}

/* 0x001f4b40 (364 B) GameObject vtable slot 22, the player's keys up: the
   thrill key - the player's camera back (the rider up); the look-back
   key - from a look-back preset back, the first-person view's look
   ahead again */
int QuadzillaCameraController_KeyUp(QuadzillaCameraController *self, ControlEvent *ev, s32 a2)
{
    if (ev->device != self->player)
        return 0;
    if (ev->code == ControlInterface_MapLookup(CONTROL(), ACT_THRILL, 2, ev->device) &&
        self->mode == QCC_MODE_THRILL && RIDER_WRECK(self->vehicle)->state == 0) {
        QuadzillaCameraController_SetMode(self, -1, -1, 0, 0, 1);
    } else if (ev->code == ControlInterface_MapLookup(CONTROL(), ACT_LOOK_BACK, 2, ev->device)) {
        VEH_LOOK_BACK(self->vehicle) = 0;
        if (self->mode == QCC_MODE_FOLLOW) {
            if (FOLLOW_PRESET(self)->lookBack != 0)
                QuadzillaCameraController_SetMode(self, -1, -1, 0, 0, 1);
        } else if (self->mode == QCC_MODE_FIRST_PERSON) {
            FirstPersonCamera_TurnTo(&self->firstPerson->base, 1, 0.0f);
        }
    }
    return GameObject_KeyUp(&self->base.base, (s32)ev, a2);
}

/* 0x001f4cb0 (200 B) GameObject vtable slot 18: unpaused (not in a replay)
   the player's mode and preset again (the jump camera kept while its key
   is still held) */
int QuadzillaCameraController_Pause(QuadzillaCameraController *self, int paused)
{
    s32 mode;

    if (paused == 0 && EVENT_REPLAY(self->event) == 0) {
        if (self->mode == QCC_MODE_THRILL && !CTL_PRESSED(ACT_THRILL, self->player))
            mode = -1;
        else
            mode = self->mode;
        QuadzillaCameraController_SetMode(self, mode, SET_CAM_PRESET(self->player), 0, 0, 0);
    }
    return GameObject_Pause(&self->base.base, paused);
}

/* 0x001f4d80 (1676 B) mode (the player's, or hockey's camera, for -1)
   and its preset, unless already so (force: anyway); the keys held win
   (the jump camera, the look-back preset) outside the pre-race and
   replays. The behaviour run (arg: it takes over the camera's state);
   the old mode remembered (not the jump, wreck or pre-race ones, nor a
   look-back preset); the player's choice kept (a cycled preset, the
   first-person view); the layout redone around the pre-race and hockey
   cameras; the name shown when announce */
int QuadzillaCameraController_SetMode(QuadzillaCameraController *self, s32 mode, s32 preset,
                                      s32 arg, s32 announce, s32 force)
{
    char name[0x40];
    SimpleFollowCam *f;
    s32 remember, layout, store, same, old;

    if (mode == -1) {
        mode = (self->player == 0 && SET_EVENT_TYPE() == EVENT_HOCKEY) ? QCC_MODE_HOCKEY
                                                                       : SET_CAM_MODE(self->player);
        preset = SET_CAM_PRESET(self->player);
    }
    if (mode != QCC_MODE_PRERACE && EVENT_REPLAY(self->event) == 0 && self->disabled == 0) {
        if (CTL_PRESSED(ACT_THRILL, self->player))
            mode = QCC_MODE_THRILL;
        if (CTL_PRESSED(ACT_LOOK_BACK, self->player)) {
            preset = 5;
            announce = 0;
            VEH_LOOK_BACK(self->vehicle) = 1;
        } else {
            VEH_LOOK_BACK(self->vehicle) = 0;
        }
    }
    if (!force && mode == self->mode) {
        if (mode == QCC_MODE_FOLLOW)
            same = (preset == self->follow->base.preset);
        else
            same = 1;
        if (same)
            return 1;
    }
    name[0] = '\0';
    remember = 1;
    layout = 0;
    store = 0;
    switch (mode) {
    case QCC_MODE_PRERACE:
        if (!CameraController_SetBehavior(&self->base, &self->preRace->base.base, 0, NULL, NULL,
                                          NULL))
            return 0;
        layout = remember;
        break;
    case QCC_MODE_FOLLOW:
        if (!CameraController_SetBehavior(&self->base, &self->follow->base.base, arg, NULL, NULL, NULL))
            return 0;
        if (preset != -1) {
            f = &self->follow->base;
            old = f->preset;
            if (old != preset)
                VIRTUAL_CALL(f, base.vptr, SFC_SLOT_SELECT_PRESET, s32 (*)(SimpleFollowCam *, s32, s32, s32))(
                    f, preset, f->presets[preset].lookBack, f->presets[old].lookBack);
            if (self->follow->base.presets[old].lookBack != 0 ||
                self->follow->base.presets[preset].lookBack != 0)
                self->follow->base.snap = 1;
            if (self->follow->base.presets[preset].cycle != 0)
                store = 1;
        }
        VEH_LOOK_BACK(self->vehicle) =
            (FOLLOW_PRESET(self)->lookBack != 0 && !(EVENT_REPLAY(self->event) != 0));
        strcpy(name, FOLLOW_PRESET(self)->name);
        break;
    case QCC_MODE_THRILL:
        if (!CameraController_SetBehavior(&self->base, &self->thrill->base.base, 0, NULL, NULL,
                                          NULL))
            return 0;
        announce = 0;
        break;
    case QCC_MODE_WRECK:
        if (!CameraController_SetBehavior(&self->base, &self->wreck->base, arg, NULL, NULL, NULL))
            return 0;
        announce = 0;
        break;
    case QCC_MODE_TV:
        if (!CameraController_SetBehavior(&self->base, &self->tv->base.base, arg, NULL, NULL,
                                          NULL))
            return 0;
        strcpy(name, "TV Cam");
        break;
    case QCC_MODE_FIRST_PERSON:
        if (!CameraController_SetBehavior(&self->base, &self->firstPerson->base.base, arg, NULL,
                                          NULL, NULL))
            return 0;
        store = remember;
        strcpy(name, "First Person View");
        break;
    case QCC_MODE_HOCKEY:
        if (!CameraController_SetBehavior(&self->base, &self->hockey->base, arg, NULL, NULL,
                                          NULL))
            return 0;
        layout = remember;
        announce = 0;
        break;
    }
    old = self->mode;
    switch (old) {
    case QCC_MODE_PRERACE:
        layout = 1;
        remember = 0;
        break;
    case QCC_MODE_HOCKEY:
        layout = 1;
        break;
    case QCC_MODE_THRILL:
    case QCC_MODE_WRECK:
    case QCC_MODE_NONE:
        remember = 0;
        break;
    }
    if (remember && old > -1) {
        if (old == QCC_MODE_FOLLOW) {
            if (FOLLOW_PRESET(self)->lookBack == 0) {
                self->prevMode = *(s32 *)((u8 *)self + 0x6c);
                self->prevPreset = SET_CAM_PRESET(self->player);
            }
        } else {
            self->prevMode = *(s32 *)((u8 *)self + 0x6c);
        }
    }
    self->mode = mode;
    if (store && EVENT_REPLAY(self->event) == 0) {
        SET_CAM_MODE(self->player) = self->mode;
        if (self->mode == QCC_MODE_FOLLOW && preset != -1)
            SET_CAM_PRESET(self->player) = preset;
    }
    if (layout && self->player == 0) {
        QuadzillaEvent_UpdateLayout((struct QuadzillaEvent *)self->event, -1);
        VIRTUAL_CALL_AT(8, EVENT_SLOT_APPLY_LAYOUT, void (*)(void *, s32))(self->event, 0);
    }
    if (announce && name[0] != '\0' && Overlays_Messages() != NULL)
        QuadzillaInfoText_Show((GameObject *)Overlays_Messages(), 2.0f, name, self->player, 1, -1.0f, -1);
    return 1;
}

/* 0x001f5410 (160 B) the chase and first-person cameras' presets for the
   event's screen layout (the first player's copied by the others) */
void QuadzillaCameraController_SetLayout(QuadzillaCameraController *self, s32 layout, s32 force)
{
    (void)layout;
    if (self->follow != NULL)
        QuadzillaFollowCamera_SetLayout(
            self->follow, EVENT_LAYOUT(self->event),
            (self->player == 0) ? NULL : &EVENT_CONTROLLER0(self->event)->follow->base, force);
    if (self->firstPerson != NULL)
        QuadzillaCameraFirstPerson_SetLayout(
            self->firstPerson, EVENT_LAYOUT(self->event),
            (self->player == 0) ? NULL : &EVENT_CONTROLLER0(self->event)->firstPerson->base,
            force);
}

/* 0x001f54b0 (252 B) the player's camera again (taking over the state
   only when its view is within 15 of the camera); the TV cameras from
   the start */
void QuadzillaCameraController_ResetView(QuadzillaCameraController *self)
{
    Vec4 pos, look, d;
    float fov;

    Vec4_Default(&pos);
    Vec4_Default(&look);
    QuadzillaCameraController_GetView(self, -1, -1, &pos, &look, &fov, FLT_BIG);
    {
        Vec4 *c = &self->base.camera->pos;

        VEC4_SET(&d, pos.x - c->x, pos.y - c->y, pos.z - c->z, 1.0f);
    }
    QuadzillaCameraController_SetMode(self, -1, -1,
                                      SQRTF(d.x * d.x + d.y * d.y + d.z * d.z) < 15.0f, 0, 1);
    if (self->tv != NULL)
        QuadzillaCameraTV_Reset(self->tv);
}

/* 0x001f55b0 (32 B) the player's camera again */
void QuadzillaCameraController_Reset(QuadzillaCameraController *self)
{
    QuadzillaCameraController_SetMode(self, -1, -1, 0, 0, 1);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00428bd8 */
static const void *CinematographerCam_typeinfo_bases[] = {   /* 0x00428be0 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *CinematographerCam_typeinfo[2] = { "CinematographerCam", CinematographerCam_typeinfo_bases };  /* 0x00428bf0 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428c30 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00428c48 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00428c58 */
static const void *CameraController_typeinfo_bases[] = {     /* 0x00428c80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CameraController_typeinfo[2] = { "CameraController", CameraController_typeinfo_bases };    /* 0x00428c98 */
static const void *QuadzillaCameraController_typeinfo_bases[] = { /* 0x00428ca0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)CameraController_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCameraController_typeinfo[2] = { "QuadzillaCameraController", QuadzillaCameraController_typeinfo_bases }; /* 0x00428cc0 */
s64 BaseObject_RefCount(struct BaseObject *);
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *CinematographerCam_vtable[] = {         /* 0x00456540 */
    (void *)CinematographerCam_typeinfo, 0, 0, (void *)CameraBehavior_Leave, (void *)CameraBehavior_Update,
};
void *QuadzillaCameraController_vtable[] = {  /* 0x00456560 */
    (void *)QuadzillaCameraController_typeinfo, 0, (void *)QuadzillaCameraController_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaCameraController_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)QuadzillaCameraController_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)QuadzillaCameraController_KeyUp, (void *)QuadzillaCameraController_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

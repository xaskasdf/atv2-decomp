/* QuadzillaVehicle.cpp - curated reconstruction of TU "QuadzillaVehicle.cpp"
 * (0x1e1ab0-0x1ebb2f, asserts at 0x427bd0): QuadzillaVehicle
 * (curated/quadzilla_vehicle.h), the game's quad - an AnimatedQuadVehicle
 * with the rider's model ("quad\ATVnn.mcf"), its physics settings
 * ("ATVnnSmm.phy"), the body's and the two arms' collision shapes, the
 * near sphere, the engine and collision sounds, the tire tracks, the
 * heading arrow and the runway or marker lights. TireCollisionModel.cpp
 * follows at 0x1ebbb0.
 *
 * The quad's two interfaces (VehicleAIInterface at +0x30, the race
 * status's at +0x40) are its methods through this-adjusting thunks, last.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show, the speedometer */
#include "curated/quadzilla_racers.h"  /* QuadzillaRacers_NearestAhead */
#include "curated/vehicle_ai.h"        /* VehicleAI (the AI interface) */
#include "curated/quadzilla_audio.h"   /* the engine, crowd, rider and collision emitters */
#include "curated/race_status.h"        /* RaceStatus_Find, RaceStatus_TagPassed */
#include "curated/tire_track.h"
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController_Reset */
#include "curated/bounding_box_tree.h"  /* RayCollisionObject_* */
#include "curated/quadzilla_game.h"     /* QuadzillaGame (g_gameConfig) */
#include "curated/soultree.h"
#include "curated/character.h"          /* Character_ctor, Character_Load */
#include "curated/sound_emitters.h"     /* AuralScape, AuralScape_AddEmitter */
#include "curated/search_node.h"        /* SearchPlacement, Search_Insert */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, strcat, g_materialTable */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/data_access.h"        /* File_Exists */
#include "curated/psx_control.h"        /* PSXInputDevice, ControlAxis_Poll */
#include "curated/eco_system.h"         /* EcoInstance, g_ecoSystem */
#include "curated/wrecker.h"            /* Wrecker (the rider thrown off) */
#include "curated/quadzilla_network.h" /* QuadzillaNetwork_* */
#include "curated/v4.h"                 /* V4: the vector class */
#include "curated/vec4_make.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_scene.h"     /* QuadzillaScene (its surfaces' rows) */
#include "curated/v4.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}


extern "C" u32   strlen(const char *s);                                             /* 0x0036fb98 */
extern "C" char *strrchr(const char *s, int c);                                     /* (inlined) */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern void  Character_ResetPose(Character *self);                              /* 0x0013e960 */
extern void  SoultreeObject_SetPositionIn(SoultreeNode *self, SoultreeNode *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode,
                                             s32 keep, s32 exact);              /* 0x00164f60 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0: local */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_GetTreeBounds(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x00167a00 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern SpringCollisionDetectionModel *SpringCollisionDetectionModel_ctor(
    SpringCollisionDetectionModel *self, int active);                           /* FUN_00193720 */
extern void  SpringCollisionDetectionModel_Init(SpringCollisionDetectionModel *self,
                                                SpringCollisionModel *springs,
                                                struct Terrain *terrain, s32 dynamic, s32 fixed,
                                                const Vec4 *origin, void *space); /* 0x00193830 */
extern void  SpringCollisionModel_SetSprings(SpringCollisionModel *self, float maxDepth,
                                             float stiffness, float damping, float stiffness2,
                                             float damping2, float d0, float d4, float d8); /* 0x001942c0 */
extern void  SpringCollisionModel_AddPoint(SpringCollisionModel *self, const Vec4 *p, s32 flag,
                                           SoultreeNode *node, float radius);   /* 0x001943d0 */
extern void  SpringCollisionModel_AddCollisionPoints(SpringCollisionModel *self,
                                                     CollisionObject *coll, s32 flag,
                                                     SoultreeNode *node);       /* 0x00194650 */
extern SearchPlacement *SearchPlacement_ctor(SearchPlacement *self);            /* 0x001a4eb0 */
extern SearchPlacement *SearchPlacement_dtor(SearchPlacement *self, short flag); /* 0x001a4f50 */
extern s32   RenderableObject_ReplaceMaterial(RenderableObject *self, s32 oldId, s32 newId); /* 0x001b3d20 */
extern float RenderableObject_ExchangeW190(RenderableObject *self, float w);    /* 0x001b42e0 */
extern void *Mem_Alloc(u32 size, const char *file, int line);                   /* 0x00103ee0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* 0x00103f20 */
extern int   GameObject_Unlink(GameObject *self);                               /* 0x00106050 */
extern void  SoultreeObject_GetMatrixIn(SoultreeNode *self, SoultreeNode *space, Vec4 *m); /* 0x00165cd0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400 */
extern void  SoultreeObject_SetPosition(SoultreeNode *self, const Vec4 *p);     /* 0x00165800 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_UpdateSearch(SoultreeNode *self);                   /* 0x00168120 */
extern void  SoultreeObject_SetMatrix(SoultreeNode *self, SoultreeNode *space, Vec4 *m); /* 0x00164c00 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* 0x0036cb20 */
extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern void  PhysicsRigidBody_SetMoveAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466e0 */
extern void  PhysicsRigidBody_SetSpinAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466f0 */
extern void  SpringCollisionDetectionModel_OnContact(CollisionObject *self,
                                                     CollisionObject *other);   /* 0x00193060 */
extern void  AnimatedQuadVehicle_DeactivateTree(AnimatedQuadVehicle *self);     /* 0x001d8140 */
extern void  AnimatedQuadVehicle_ActivateTree(AnimatedQuadVehicle *self);       /* 0x001d8190 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern float fabsf(float x);                                                    /* abs.s */
extern int   AnimatedQuadVehicle_Tick(AnimatedQuadVehicle *self, float dt);     /* 0x001d65b0 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern void  SpringCollisionModel_SetFriction(SpringCollisionModel *self, s32 surface,
                                              float friction);                  /* 0x001943b0 */
extern void  QuadVehicle_Place(QuadVehicle *self, const Vec4 *pos, const Vec4 *dir,
                               const Vec4 *up);                                 /* 0x001dd440 */

/* the game layer's (not curated yet) */
extern void  TireModel_SetSuspension(TireModel *self, float compression, float decompression,
                                     float spring, float shock);                /* 0x001ec720 */
extern void  TireModel_SetBrake(TireModel *self, float friction);               /* 0x001ec7c0 */
extern void  TireModel_SetBearing(TireModel *self, float friction);             /* 0x001ec810 */
extern void  TrainingRaceEvent_NextLesson(struct TrainingRaceEvent *self);      /* 0x00226f30 */
extern int   QuadzillaRider_Seated(void *rider);                                /* 0x002d8a20 */
extern void  QuadzillaRider_Tick(struct QuadzillaRider *rider, float dt);                        /* 0x002d8ba0 */
extern void  QuadzillaRider_UpdatePose(void *rider, float dt);                   /* 0x002d8e50 */
extern void  QuadzillaRider_Wince(void *rider, s32 kind);                       /* 0x002daa50 */
extern void  QuadzillaRider_LetGo(void *rider);                                 /* 0x002daa90 */
extern void  QuadzillaRider_ShowTrick(void *rider, u64 *driver);                /* 0x002d9490 */
extern int   QuadzillaRider_StartTrick(struct QuadzillaRider *rider, s32 trick); /* 0x002da6c0 */
extern int   QuadzillaScene_IsOffTerrain(struct QuadzillaScene *self, float margin,
                                         const Vec4 *p);                       /* 0x0020aec0 */
extern int   QuadzillaRider_Mount(struct QuadzillaRider *rider, QuadzillaVehicle *quad, const Vec4 *seat,
                                  const Vec4 *m);                               /* 0x002dab60 */
extern void  QuadzillaRider_EnableColor(void *rider);                           /* 0x002d7ae0 */

extern char  g_quadDir[];                       /* 0x004056a0 "quad\" */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern s32   g_resPackMounted;                  /* 0x004a97c8 a .res pack streams */
extern u32   g_mudGroup;                        /* 0x004a71a0 "MUD" (TireCollisionModel.cpp) */

static const char kFile[] = "QuadzillaVehicle.cpp";

/* the square roots one inline level deeper than abs/min/max (the original's helpers) */
static inline float QV_SqrtF(float x)
{
    return SQRTF(x);
}
static inline float QV_RSqrtF(float a, float b)
{
    return RSQRTF(a, b);
}
/* FTOI_STORE with the value evaluated before the destination address (the rumble) */
#define FTOI_STORE_VF(dst, f) \
    __asm__ __volatile__("cvt.w.s $f8, %0\n" "mfc1 $9, $f8\n" "nop\n" "sw $9, 0(%1)\n" \
                         : : "f"(f), "r"(&(dst)) : "memory")

static inline float QV_FMax(float a, float b)
{
    return FMAX(a, b);
}
static inline float QV_SqrtF2(float x)
{
    return QV_SqrtF(x);
}
static inline float QV_RSqrtF2(float a, float b)
{
    return QV_RSqrtF(a, b);
}

#define QV_VTABLE               (QuadzillaVehicle_vtable)
#define QV_RACE_VTABLE          (QuadzillaVehicle_vtable_30)
#define QV_AI_VTABLE            (QuadzillaVehicle_vtable_40)

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define QS_S32(off)             (*(s32 *)((u8 *)GAME()->settings + (off)))
#define QS_U8(off)              (*(u8 *)((u8 *)GAME()->settings + (off)))
#define QS_MODE                 0x000   /* 2: split screen */
#define QS_EVENT_TYPE           0x004   /* EVENT_* */
#define QS_PLAYERS              0x010   /* the local players */
#define QS_VEGETATION           0x674   /* 0: the quads ignore the vegetation */
#define QS_NET_PLAYER           0x78c   /* the local player's racer */
#define QS_TWEAK_TIRES          0x7dc   /* float a player: the tweak levels */
#define QS_TWEAK_ENGINE         0x7f0
#define QS_TWEAK_SUSPENSION     0x804
#define QS_NETWORK              0x7d8
#define QS_WRECKS               0x614   /* the quads can wreck */
#define QS_PAD_USED             0x554   /* u8 a pad slot */
#define QS_VIBRATION            0x654   /* u8 a pad slot */
#define QS_TWEAK(off, p)        (((float *)((u8 *)GAME()->settings + (off)))[p])

/* the event's fields used here */
#define EVENT_CAMERAS(e)        ((void **)((u8 *)(e) + 0x54))    /* a player's camera */
#define EVENT_OVERLAYS(e)       (*(void **)((u8 *)(e) + 0xc0))
#define EV_PTR(e, off)          (*(void **)((u8 *)(e) + (off)))
#define EV_RACER_COUNT(e)       (*(s32 *)((u8 *)(e) + 0x84))
#define OVERLAY_PTR(o, off, i)  (((void **)((u8 *)(o) + (off)))[i])

/* the driver's (QuadVehicle.driver) */
#define DRIVER_PLAYER(d)        (*(s32 *)(d))
#define DRIVER_SCORE            0x104   /* float */
#define DRIVERF_ON_GROUND       0x400
#define DRIVERF_TARGET          0x1000  /* the arrow's target set (+0x1a0) */
#define AI_FLAGS(q)             ((q)->base.base.ai->flags)

/* the overlays' objects with their vptr at +0x2c (slot 0) */
#define OVL_CALL0(o, a)         VIRTUAL_CALL_AT(0x2c, ((2) * 4), void (*)(void *, s32))(o, a)
/* the guide lights' (HeadingArrow, RunwayLights: vptr at +0x168) */
#define GUIDE_SLOT_SHOW         0x9c
#define GUIDE_SLOT_HIDE         0xa0
#define GUIDE_CALL(o, slot)     VIRTUAL_CALL_AT(0x168, (slot), void (*)(void *))(o)

/* a pointer list (count, capacity, data) */
typedef struct PtrList {
    s32         count;              /* +0x0 */
    s32         capacity;           /* +0x4 */
    void      **data;               /* +0x8 */
} PtrList;

/* the event's slots used here */
#define EVENT_SLOT_ARENA_CENTER 0x12c   /* 73 (Vec4 *center, float *radius): the crowd's */
#define EVENT_SLOT_SCORED       0x150   /* 82 (driver) */

/* the pad's actions (ControlMap) and the control's slots */
#define ACTION_GAS              8
#define ACTION_BRAKE            9
#define ACTION_RESET1           10
#define ACTION_RESET2           11
#define ACTION_UP               12
#define ACTION_RIGHT            13
#define ACTION_DOWN             14
#define ACTION_LEFT             15
#define GAME_CTRL()             (&GAME()->base.base.control->base)
#define CTRL_HELD(c, code, p)   VIRTUAL_CALL((c), vptr, 0x14, int (*)(ControlInterface *, s32, s32, s32, s32))( \
                                    c, code, 2, 0x3f, p)
#define CTRL_PRESSED(c, code, p) VIRTUAL_CALL((c), vptr, 0x18, int (*)(ControlInterface *, u32, s32, u32, s32))( \
                                    c, code, 2, 0x3f, p)
#define MENU_UP(o)              ((((GameObject *)(o))->flags & GOFLAG_ACTIVE) || \
                                 *(s32 *)((u8 *)(o) + 0x104) != 0)
#define AIR_CONTROL(a, steer, ground, stunt, lean, rate) AirControl_ControlR(rate, lean, stunt, ground, steer, a)
#define WRECK_LIMIT(q)          ((q)->base.base.wreckLimit)
#define HARD_LANDING(q)         ((q)->base.base.hardLanding)

/* the rider's (QuadzillaRider) fields used here */
#define RIDER_WRECKER           0x24c   /* its Wrecker (the rider thrown off) */
#define RIDER_WRECK(r)          (*(Wrecker **)((u8 *)(r) + RIDER_WRECKER))
#define RIDER_MALE              0x268   /* QuadzillaRider.male */
#define RIDER_OFFSET            0x280   /* the seat offset (Vec4) */
#define RIDER_COLL(r)           (RIDER_WRECK(r)->detection->coll)
#define RIDER_PTR(r, off)       (*(void **)((u8 *)(r) + (off)))
#define RIDER_MODEL(r)          (*(RenderableObject **)((u8 *)(r) + 4))
#define RIDER_ARM_RIGHT         0x4dc   /* the first person arms' models (or NULL) */
#define RIDER_ARM_LEFT          0x4e0
#define RIDER_CROUCH(r)         (*(float *)((u8 *)(r) + 0x3cc))
#define RIDER_BODY(r)           (RIDER_WRECK(r)->body)
#define RIDER_NODE(r)           (*(SoultreeNode **)((u8 *)(r) + 4))
#define RIDER_FLOAT(r, off)     (*(float *)((u8 *)(r) + (off)))
#define RIDER_VOICE             0x5c0
#define RIDER_SOUND(r, off)     (*(SoundEmitter **)((u8 *)(r) + (off)))
#define SE_STOP(e)              VIRTUAL_CALL((e), base.vptr, SE_SLOT_STOP, int (*)(SoundEmitter *))(e)

/* the engine's settings */
#define ENG_RAMP_UP             0x54
#define ENG_RAMP_DOWN           0x58
#define ENG_RAMP_DOWN_SPEED     0x5c    /* ft/s */
#define ENG_TOP_SPEED           0x60    /* ft/s */
#define ENG_HP_ADJUST           0x9c
#define ENG_TOP_SPEED_ADJUST    0xa0
#define RB_CALL(b, slot, T)     VIRTUAL_CALL((b), base.vptr, (slot), T)

/* the scene's fields used here */
#define SCENE_PTR(s, off)       (*(void **)((u8 *)(s) + (off)))
#define SCENE_TERRAIN           0x400   /* (the marker lights keep it) */
#define SCENE_WATER             0x404
#define SCENE_PARTICLES         0x4a4
#define SCENE_RENDER_SPACE      0x4c8   /* a pointer to the soultree space */
#define SCENE_COLL_SPACE        0x4cc   /* ... the collision space */
#define SCENE_COLL_SOUNDS       0x4e0
#define SCENE_LOD_W             0x514   /* float */
#define SCENE_TRACK_TEXTURE     0x674   /* the tire tracks' texture, "NONE" for none */
#define SCENE_GHOST_W           0x510   /* float: a ghost's LOD w */
#define SCENE_DIRT_TIME(s, i)   ((*(QuadzillaScene **)&(s))->zoneTracks[i].dirtAnimChangeTime)  /* a surface's */
#define SCENE_DIRT_ADD(s, i)    ((*(QuadzillaScene **)&(s))->zoneTracks[i].dirtAnimChangeAmount)
/* a surface marks: the scene read as a typed pointer, so that the row's offset rides on the scene's
   register and the index is added to it (addu d, index, scene; through the bytes the sum is scene + index) */
#define SCENE_TRACKS(s, i)      ((*(QuadzillaScene **)&(s))->zoneTracks[i].generateTireTrack)
#define SCENE_SPACE(s, off)     (*(void **)SCENE_PTR(s, off))

/* the setup's fields used here */
#define SETUP_PTR(s, off)       (*(void **)((u8 *)(s) + (off)))
#define SETUP_CAMERA(s, p)      (((struct Camera **)((u8 *)(s) + 0x44))[p]) /* a player's (the
                                                                       arrow before it) */
#define SETUP_ENGINE_SOUNDS     0xac    /* 0xd0 B a player */
#define SETUP_COLL_SOUNDS       0xb0

#define GO_SLOT_RELEASE         0x10    /* BaseObject's Release */
#define COLL_RELEASE(c)         VIRTUAL_CALL(&((c))->node, vptr, GO_SLOT_RELEASE, int (*)(GameObject *))(&(c)->node)
#define GO_RELEASE(o)           VIRTUAL_CALL(((GameObject *)(o)), vptr, GO_SLOT_RELEASE, int (*)(GameObject *))( \
                                    (GameObject *)(o))
#define NODE_RELEASE(o)         VIRTUAL_CALL(((GameObject *)((u8 *)(o) + 8)), vptr, (\
                                    GO_SLOT_RELEASE), int (*)(GameObject *))((GameObject *)((u8 *)(o) + 8))
#define INDEV_SLOT_START_MOTOR  0x44    /* 15 (motor, strength, seconds) */
#define T0_COUNT                (*(volatile u32 *)0x10000000)

/* the vector header (static initializer 0x0044ebe0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7090 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a70a0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a70b0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a70c0 */

static int PtrList_Remove(PtrList *list, void *item);
void  QuadzillaVehicle_CreateTireTracks(QuadzillaVehicle *self, const char *texture, void *scene);
void  QuadzillaVehicle_CreateSounds(QuadzillaVehicle *self, void *setup, void *scene, u32 flags,
                                    s32 player);

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined; as
   Game.cpp's) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* a zero matrix (VSUB vf0 - vf0) (inlined) */
static inline void Mat_Zero(Vec4 *m)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        {
            Vec4 t_;
            VEC4_SET(&t_, 0.0f, 0.0f, 0.0f, 0.0f);
            m[i] = t_;
        }
    }
}

/* a Vec4 member's default, (0, 0, 0, 1) from vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x001e1ab0 (92 B) the body's materials' shader callback: the quad's
   colour into bits 4-11 of the packet's register at +0xe0. 0 */
static int QuadzillaVehicle_DirtCallback(void *arg, ShaderAnim *anim)
{
    QuadzillaVehicle *self = (QuadzillaVehicle *)arg;
    PSXPixelAnimationData *pix = anim->pixelAnim;

    if (pix != NULL) {
        static u64 s_mask = 0xff0;      /* 0x004a70d0, guarded */
        u64 *reg = (u64 *)((u8 *)pix->packet + 0xe0);

        *reg = (*reg & ~s_mask) | ((u64)self->dirt << 4);
    }
    return 0;
}

/* 0x001e1b10 (1016 B) */
QuadzillaVehicle *QuadzillaVehicle_ctor(QuadzillaVehicle *self, int active)
{
    Vec4 v;
    s32 i;

    (void)s_axisX;
    AnimatedQuadVehicle_ctor(&self->base, active);
    self->base.base.base.vptr = QV_VTABLE;
    self->base.base.raceVptr = QV_RACE_VTABLE;
    self->base.base.aiVptr = QV_AI_VTABLE;
    Vec4_Default(&self->field_6c0);
    Vec4_Default(&self->startPos);
    Vec4_Default(&self->startDir);
    Vec4_Default(&self->startUp);
    Vec4_Default(&self->field_700);
    Vec4_Default(&self->field_710);
    Vec4_Default(&self->pos);
    Vec4_Default(&self->lastPos);
    Vec4_Default(&self->dir);
    Vec4_Default(&self->field_750);
    Vec4_Default(&self->up);
    Vec4_Default(&self->velocity);
    Vec4_Default(&self->takeoffVelocity);
    Vec4_Default(&self->takeoffPos);
    VU0_SET_DEFAULT_ARRAY(&self->field_7b0[0], &self->field_7b0[4]);
    Vec4_Default(&self->malePosition);
    Vec4_Default(&self->femalePosition);
    Vec4_Default(&self->rightShoulder);
    Vec4_Default(&self->leftShoulder);
    Vec4_Default(&self->cameraOffset);
    Vec4_Default(&self->groundNormal);
    self->wheelieGrace = 0.5f;
    self->wreckTime = 0.0f;
    self->dirtTime = 0.0f;
    self->ghostTime = 0.0f;
    self->field_810 = 0.0f;
    self->respawnTime = 5.0f;
    self->dirt = 0;
    self->wreckState = 0;
    self->ghostFades = 1;
    self->ahead = NULL;
    self->aheadDistance = 3.4028235e+38f;
    self->steer = 0.0f;
    self->lean = 0.0f;
    self->leanRate = 0.0f;
    self->gas = 0.0f;
    self->brake = 0.0f;
    self->field_860 = 0;
    self->pushTime = 0.0f;
    self->pushStart = 0.0f;
    self->steerAxis = NULL;
    self->leanAxis = NULL;
    self->gasAxis = 0;
    self->useGasAxis = 0;
    self->stickX = 0.0f;
    self->stickY = 0.0f;
    self->rider = NULL;
    self->inWheelie = 0;
    self->wheelieTime = 0.0f;
    self->wheelieScore = 1.0f;
    self->wheelieScored = 0;
    self->wheelieThisFrame = 0;
    self->field_944 = 2;
    self->launched = 0;
    self->launchTime = 0.0f;
    self->speed = 0.0f;
    self->field_950 = 0;
    self->startPos = s_origin;
    self->startDir = s_origin;
    self->startUp = s_origin;
    self->malePosition = s_origin;
    self->femalePosition = s_origin;
    {
        Vec4 t;

        t.x = -1.0808f;
        t.y = 3.4931f;
        t.z = -0.667f;
        t.w = 1.0f;
        self->leftShoulder = t;
    }
    {
        Vec4 t;

        t.x = 1.0808f;
        t.y = 3.3264f;
        t.z = -1.3643f;
        t.w = 1.0f;
        self->rightShoulder = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 4.8f;
        t.z = -1.5f;
        t.w = 1.0f;
        self->cameraOffset = t;
    }
    for (i = 0; i < 4; i++)
        *(Vec4 *)((i << 4) + (u8 *)self->field_7b0) = s_origin;   /* the offset first, as the original */
    self->base.base.steer = 0.0f;
    self->allOnGround = 0;
    self->onGround = 0;
    self->wasOnGround = 0;
    self->field_910 = 0;
    self->field_970 = 0;
    self->field_974 = 0;
    self->rollInertiaScale = 1.0f;
    self->pitchInertiaScale = 1.0f;
    self->yawInertiaScale = 1.0f;
    self->crouch = 0.2f;
    self->lastVerticalSpeed = 0.0f;
    self->engineSound = NULL;
    self->collisionSound = NULL;
    self->field_9d8 = 0;
    self->engineCCs = 400;
    self->airborne = 0;
    self->waterLevel = -256.0f;
    self->groundHeight = 0.0f;
    self->bodySpeed = 0.0f;
    self->groundSpeed = 0.0f;
    self->pos = s_origin;
    self->lastPos = s_origin;
    self->dir = s_origin;
    self->field_750 = s_origin;
    self->up = s_origin;
    self->velocity = s_origin;
    self->takeoffVelocity = s_origin;
    self->takeoffPos = s_origin;
    self->field_700 = s_origin;
    self->field_710 = s_origin;
    self->field_960 = 0;
    self->arrow = NULL;
    self->runway = NULL;
    self->markers = NULL;
    self->leftOn = 0;
    self->rightOn = 0;
    self->field_994 = 0;
    self->field_99c = 0;
    self->field_9a0 = 0.0f;
    self->field_9a4 = 0.0f;
    self->tracks[0] = NULL;
    self->tracks[1] = NULL;
    self->trackWidth[0] = 0.0f;
    self->trackLeft[0] = 0.0f;
    self->trackFade[0] = 3.0f;
    self->trackFadeLeft[0] = 3.0f;
    self->trackWidth[1] = 0.0f;
    self->trackLeft[1] = 0.0f;
    self->trackFade[1] = 3.0f;
    self->trackFadeLeft[1] = 3.0f;
    self->inputBlocked = 0;
    self->inputLocked = 0;
    self->field_a00 = 0.0f;
    self->wreckDuration = 1.8f;
    self->field_924 = 0.0f;
    return self;
}

/* 0x001e1f10 (180 B) vtable slot 0 */
QuadzillaVehicle *QuadzillaVehicle_dtor(QuadzillaVehicle *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = QV_VTABLE;
        self->base.base.raceVptr = QV_RACE_VTABLE;
        self->base.base.aiVptr = QV_AI_VTABLE;
        if (self->searchRay != NULL) {
            COLL_RELEASE(self->searchRay);
            self->searchRay = NULL;
        }
        if (self->placement != NULL) {
            SearchPlacement_dtor(self->placement, 1);
            self->placement = NULL;
        }
        AnimatedQuadVehicle_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001e1fd0 (4820 B) the quad quad (skin skin) in the scene at pos,
   heading dir, up up: the rider's model ("quad\ATVnn.mcf"), the base's
   Init with the physics settings ("quad\ATVnnSmm.phy"), the skin's
   materials, the body's and the two arms' collision shapes (from the
   model's "ATVnnf.col", "ar.col" and "ao.col"), the near sphere, the
   physics settings (LoadPhysics), the four-point stopping springs under
   the wheels, the sounds, the vegetation ignored when the settings say,
   the heading arrow and the runway or marker lights, the tire tracks,
   the draw distance, the search ray and its placement. Flags VEHF_* */
QuadzillaVehicle *QuadzillaVehicle_Init(QuadzillaVehicle *self, void *scene, s32 quad, s32 skin,
                                        const Vec4 *posArg, const Vec4 *dirArg,
                                        const Vec4 *upArg, struct Terrain *terrain,
                                        InputAxisBinding *steerAxis,
                                        InputAxisBinding *leanAxis, void *setup,
                                        s32 player, u32 flags)
{
    void *su = setup;
    s32 pl = player;
    u32 fl = flags;
    Vec4 pos, dir, up;
    VEC4_COPY_CTOR3(&pos, posArg, &dir, dirArg, &up, upArg);
    char mcf[0x110];
    char phy[0x110];
    char name[0x110];
    Character *character;
    SoultreeNode *model;
    CollisionObject *coll;
    void *obj;
    s32 i, a, b, n, eventType;
    s32 j;
    float radius, rest;

    GAME()->base.base.stage = GAMESTAGE_INIT;
    snprintf(mcf, 0x104, "%sATV%02d.mcf", g_quadDir, quad);
    snprintf(phy, 0x104, "%sATV%02dS%02d.phy", g_quadDir, quad, skin);
    self->scene = scene;
    self->base.base.terrain = terrain;
    self->steerAxis = steerAxis;
    self->leanAxis = leanAxis;
    self->dir = dir;
    self->up = up;
    V4 unused0, unused1, unused2, unused3;      /* (constructed, never used) */
    char arCol[0x100], aoCol[0x100], fCol[0x100];

    character = (Character *)Mem_New(0x270, kFile, 305);
    if (character != NULL)
        character = Character_ctor(character, 1, 1);
    self->character = character;
    Character_Load(self->character, mcf, NULL, 1, 1, 1);
    {
        void *c = self->character;

        if (c != NULL)
            c = ((Character *)c)->vbase;
        GameObject_AddChild(&self->base.base.base, (GameObject *)c, 2);
    }
    SoultreeObject_SetPositionIn(self->character->model, NULL, &pos);
    self->pos = pos;
    self->lastPos = pos;
    if (fl & VEHF_10)
        RenderableObject_ExchangeW190((RenderableObject *)self->character->model,
                                      *(float *)((u8 *)scene + SCENE_LOD_W));
    Character_ResetPose(self->character);
    SoultreeObject_SetOrientationIn(self->character->model, NULL, &s_axisZ, &s_axisY, 0, 1, 0);
    self->startPos = pos;
    self->startDir = dir;
    self->startUp = up;
    AnimatedQuadVehicle_Init(&self->base, phy, &pos, &dir, &s_origin, &s_origin, terrain,
                             (struct Water *)SCENE_PTR(scene, SCENE_WATER),
                             self->character->model,
                             (QS_S32(QS_MODE) == 2) ? NULL : (QuadzillaParticleManager *)SCENE_PTR(
                                                        scene, SCENE_PARTICLES),
                             (const char *)SCENE_PTR(scene, 0x3a4) + 0x41c,
                             QS_S32(QS_MODE) == 2 ? pl : -1);
    SoultreeObject_GetPositionIn(self->base.base.body->model, NULL, &self->field_6c0);
    self->field_6c0 = Vec4Make(0.0f, 2.01f, -0.2f, 1.0f);

    /* the skin's materials in place of the first's */
    if (skin > 1) {
        for (i = 1; i <= 4; i++) {
            snprintf(name, 0x104, "%sq%02ds01m%01d", g_texturePath, quad, i);
            a = NamedTable_FindIndex(g_materialTable, name, 0);
            snprintf(name, 0x104, "%sq%02ds%02dm%01d", g_texturePath, quad, skin, i);
            {
                s32 idx = NamedTable_FindIndex(g_materialTable, name, 0);
                if (a != -1 && idx != -1)
                    RenderableObject_ReplaceMaterial((RenderableObject *)self->character->model, a, idx);
            }
        }
    }

    /* the collision files: "ATVnn" + "ar.col", "ao.col", "f.col" */
    model = self->character->model;
    n = strlen(phy);
    n = (s32)n;
    strcpy(arCol, phy);
    strcpy(aoCol, phy);
    strcpy(fCol, phy);
    aoCol[n - 7] = arCol[n - 7] = '\0';
    fCol[n - 7] = '\0';
    strcpy(arCol, strrchr(arCol, '\\') + 1);    /* (inlined) */
    strcpy(aoCol, strrchr(aoCol, '\\') + 1);
    strcpy(fCol, strrchr(fCol, '\\') + 1);
    strcat(arCol, "ar.col");
    strcat(aoCol, "ao.col");
    strcat(fCol, "f.col");

    coll = (CollisionObject *)Mem_New(0x200, kFile, 385);
    if (coll != NULL)
        coll = SoultreeCollisionObject_ctor(coll, 1);
    self->bodyColl = coll;
    SoultreeCollisionObject_SetFlags(self->bodyColl, 5);
    self->bodyColl->field_80 = g_collPhysicsBody | g_collVehicle;
    SoultreeCollisionObject_Load(self->bodyColl, model, fCol);
    SoultreeCollisionObject_00330270(self->bodyColl);
    CollisionObject_Place(self->bodyColl, SCENE_SPACE(scene, SCENE_COLL_SPACE), 2);
    self->bodyColl->field_70 = 1;
    self->bodyColl->field_74 = (s32)self;
    self->bodyColl->owner = self->base.base.body;
    self->bodyColl->field_7c = self->base.base.body;
    {
        u8 *c = (u8 *)self->bodyColl;

        if (c != NULL)
            c += 8;
        GameObject_AddChild(&self->base.base.base, (GameObject *)c, 2);
    }
    if (fl & VEHF_10)
        GO_VCALL0(&self->bodyColl->node, GO_SLOT_DEACTIVATE);

    coll = (CollisionObject *)Mem_New(0x130, kFile, 405);
    if (coll != NULL)
        coll = RayCollisionObject_ctor(coll, 1);
    self->arRay = coll;
    RayCollisionObject_SetFlags(self->arRay, 2);
    self->arRay->field_80 = g_collPhysicsBody | g_collVehicle;
    RayCollisionObject_Load(self->arRay, model, arCol, 0);
    {
        u8 *c = (u8 *)self->arRay;

        if (c != NULL)
            c += 8;
        GameObject_AddChild(&self->base.base.base, (GameObject *)c, 2);
    }
    self->base.base.detection->coll = self->arRay;
    self->arRay->owner = self->base.base.springs;
    self->arRay->field_7c = self->base.base.springs->body;
    self->arRay->field_70 = 1;
    self->arRay->field_74 = (s32)self;
    self->arRay->onContact = QuadzillaVehicle_RayContact;

    coll = (CollisionObject *)Mem_New(0x130, kFile, 422);
    if (coll != NULL)
        coll = RayCollisionObject_ctor(coll, 1);
    self->aoRay = coll;
    RayCollisionObject_SetFlags(self->aoRay, 2);
    self->aoRay->field_80 = g_collPhysicsBody | g_collVehicle;
    RayCollisionObject_Load(self->aoRay, model, aoCol, 0);
    {
        u8 *c = (u8 *)self->aoRay;

        if (c != NULL)
            c += 8;
        GameObject_AddChild(&self->base.base.base, (GameObject *)c, 2);
    }
    GO_VCALL0(&self->aoRay->node, GO_SLOT_DEACTIVATE);
    self->aoRay->owner = self->base.base.springs;
    self->aoRay->field_7c = self->base.base.springs->body;
    self->aoRay->field_70 = 1;
    self->aoRay->field_74 = (s32)self;
    self->aoRay->onContact = QuadzillaVehicle_RayContact;
    self->base.base.ray->field_70 = 1;
    self->base.base.ray->field_74 = (s32)self;
    self->base.base.ray->onContact = QuadzillaVehicle_RayContact;
    SpringCollisionModel_AddCollisionPoints(self->base.base.springs, self->aoRay, 1,
                                            self->base.base.body->model);

    /* the near spheres: the model's, and one 20 ft past it */
    V4 center, half;

    SoultreeObject_GetTreeBounds(self->base.base.model, &center, &half);
    radius = SQRTF((half.x * half.x + half.y * half.y) + half.z * half.z);
    SphereCollisionObject_Set(self->base.base.sphere, radius, &center, 0);
    CollisionObject_Place(self->base.base.sphere, SCENE_SPACE(scene, SCENE_COLL_SPACE), 2);
    coll = (CollisionObject *)Mem_New(0x140, kFile, 459);
    if (coll != NULL)
        coll = SphereCollisionObject_ctor(coll, 1);
    self->nearSphere = coll;
    SphereCollisionObject_SetFlags(self->nearSphere, 3);
    self->nearSphere->field_80 = g_collTrigger;
    SphereCollisionObject_Set(self->nearSphere, 20.0f + half.x, &center, 0);
    CollisionObject_Place(self->nearSphere, SCENE_SPACE(scene, SCENE_COLL_SPACE), 2);
    {
        u8 *c = (u8 *)self->nearSphere;

        if (c != NULL)
            c += 8;
        GameObject_AddChild(&self->base.base.base, (GameObject *)c, 2);
    }
    SoultreeObject_InsertInSpace(self->character->model, SCENE_SPACE(scene, SCENE_RENDER_SPACE), 2);

    self->base.base.tires[0]->scene = scene;
    self->base.base.tires[1]->scene = scene;
    self->base.base.tires[2]->scene = scene;
    self->base.base.tires[3]->scene = scene;
    self->base.base.arcade->settings = scene;
    QuadzillaVehicle_LoadPhysics(self, fl, pl);
    if (!(fl & VEHF_04))
        self->base.base.yRate = 2.0f;
    VIRTUAL_CALL(self->base.base.tireColls[0], base.shapeVptr, TIRECOLL_SLOT_SET_OFFSET, void (*)(TireCollisionModel *, const Vec4 *))(self->base.base.tireColls[0], &s_origin);
    VIRTUAL_CALL(self->base.base.tireColls[1], base.shapeVptr, TIRECOLL_SLOT_SET_OFFSET, void (*)(TireCollisionModel *, const Vec4 *))(self->base.base.tireColls[1], &s_origin);
    VIRTUAL_CALL(self->base.base.tireColls[2], base.shapeVptr, TIRECOLL_SLOT_SET_OFFSET, void (*)(TireCollisionModel *, const Vec4 *))(self->base.base.tireColls[2], &s_origin);
    VIRTUAL_CALL(self->base.base.tireColls[3], base.shapeVptr, TIRECOLL_SLOT_SET_OFFSET, void (*)(TireCollisionModel *, const Vec4 *))(self->base.base.tireColls[3], &s_origin);

    /* the stopping springs: a point under each wheel, at its rest */
    V4 body;

    SoultreeObject_GetPosition(SoultreeObject_FindByName(self->base.base.model, "Body"), &body);
    V4 p;

    (V4 &)p = (V4 &)self->base.base.tires[0]->offset +
              (const V4 &)s_axisY * (self->base.base.tires[0]->travel - self->base.base.tires[0]->radius) +
              (V4 &)body;
    SpringCollisionModel_AddPoint(self->base.base.springs2, &p, 0, self->base.base.body->model, 0.0f);
    (V4 &)p = (V4 &)self->base.base.tires[1]->offset +
              (const V4 &)s_axisY * (self->base.base.tires[1]->travel - self->base.base.tires[1]->radius) +
              (V4 &)body;
    SpringCollisionModel_AddPoint(self->base.base.springs2, &p, 0, self->base.base.body->model, 0.0f);
    (V4 &)p = (V4 &)self->base.base.tires[2]->offset +
              (const V4 &)s_axisY * (self->base.base.tires[2]->travel - self->base.base.tires[2]->radius) +
              (V4 &)body;
    SpringCollisionModel_AddPoint(self->base.base.springs2, &p, 0, self->base.base.body->model, 0.0f);
    (V4 &)p = (V4 &)self->base.base.tires[3]->offset +
              (const V4 &)s_axisY * (self->base.base.tires[3]->travel - self->base.base.tires[3]->radius) +
              (V4 &)body;
    SpringCollisionModel_AddPoint(self->base.base.springs2, &p, 0, self->base.base.body->model, 0.0f);
    {
        float z = 0.0f;

        SpringCollisionModel_SetSprings(self->base.base.springs2, 1.0f, 3.0f, 0.0f, 0.0f, 0.0f, z, 0.0f, 0.0f);
    }
    obj = Mem_New(0x80, kFile, 516);
    if (obj != NULL)
        obj = SpringCollisionDetectionModel_ctor((SpringCollisionDetectionModel *)obj, 1);
    self->base.base.detection2 = (SpringCollisionDetectionModel *)obj;
    SpringCollisionDetectionModel_Init(self->base.base.detection2, self->base.base.springs2,
                                       self->base.base.terrain, 0, 0, &(const Vec4 &)V4(0.0f, 2.5f, 0.0f, 1.0f), NULL);
    GameObject_AddChild(&self->base.base.base, (GameObject *)self->base.base.detection2,
                        GOEVENT_ALL);
    {
        SpringCollisionDetectionModel *d2 = self->base.base.detection2;

        d2->candidateCount = &self->base.base.nearCount;
        d2->candidates = self->base.base.near;
    }
    self->base.base.detection2->field_64 = 1;
    QuadzillaVehicle_CreateSounds(self, su, scene, fl, pl);

    if (QS_S32(QS_VEGETATION) == 0) {
        BIT_OF(self->aoRay->collFlags, 0, 0) = 1;
        BIT_OF(self->arRay->collFlags, 0, 0) = 1;
        BIT_OF(self->base.base.ray->collFlags, 0, 0) = 1;
        BIT_OF(self->bodyColl->collFlags, 0, 0) = 1;
        for (i = 0; i < 4; i++) {
            CollisionObject *tc = &self->base.base.tireColls[i]->base;

            BIT_OF(tc->collFlags, 0, 0) = 1;
        }
    }
    self->field_968 = 0;
    self->field_96c = 0;
    pl = QS_U8(QS_NETWORK) ? 0 : pl;

    /* the heading arrow, and the runway lights or the marker lights */
    if (g_resPackMounted != 0 ||
        ((fl & VEHF_04) && !(fl & VEHF_10) && SETUP_CAMERA(su, pl) != NULL &&
         QS_S32(QS_EVENT_TYPE) != EVENT_HOCKEY)) {
        obj = Mem_New(0x210, kFile, 561);
        if (obj != NULL)
            obj = HeadingArrow_ctor((HeadingArrow *)obj, 0);
        self->arrow = obj;
        {
            struct Camera *cam = SETUP_CAMERA(su, pl);

            HeadingArrow_Init((HeadingArrow *)self->arrow, "arrow.slt", cam,
                          HAF_PITCH, pl,
                          0.45f, -0.1745f);
        }
        eventType = QS_S32(QS_EVENT_TYPE);
        if (eventType == EVENT_NATIONAL || eventType == EVENT_SUPERCROSS ||
            eventType == EVENT_STADIUM || g_resPackMounted != 0) {
            obj = Mem_New(0x210, kFile, 568);
            if (obj != NULL)
                obj = RunwayLights_ctor((RunwayLights *)obj, 0);
            self->runway = obj;
            if (!RunwayLights_Init((RunwayLights *)self->runway, "runwayarrow.slt",
                                   self->base.base.terrain,
                                   pl)) {
                NODE_RELEASE(self->runway);
                self->runway = NULL;
            } else {
                SoultreeObject_InsertInSpace((SoultreeNode *)self->runway,
                                             SCENE_SPACE(scene, SCENE_RENDER_SPACE), 2);
            }
        } else if (eventType == EVENT_LONG_ENDURO || eventType == EVENT_SHORT_ENDURO ||
                   g_resPackMounted != 0) {
            obj = Mem_New(0x230, kFile, 584);
            if (obj != NULL)
                obj = MarkerLights_ctor((MarkerLights *)obj, 1);
            self->markers = obj;
            float hgt = 4.0f;

            if (!MarkerLights_Init((MarkerLights *)self->markers, "arrow.slt",
                                   (struct Terrain *)SCENE_PTR(self->scene, SCENE_TERRAIN),
                                   pl, hgt)) {
                NODE_RELEASE(self->markers);
                self->markers = NULL;
            } else {
                {
                    u8 *c = (u8 *)self->markers;

                    if (c != NULL)
                        c += 8;
                    GameObject_AddChild(&self->base.base.base, (GameObject *)c, 2);
                }
                SoultreeObject_InsertInSpace((SoultreeNode *)self->markers,
                                             SCENE_SPACE(self->scene, SCENE_RENDER_SPACE), 2);
            }
        }
    }
    self->wreckDuration = (fl & VEHF_08) ? 3.0f : 1.8f;
    if ((fl & VEHF_04) &&
        strcmp((const char *)SCENE_PTR(scene, SCENE_TRACK_TEXTURE), "NONE") != 0)
        QuadzillaVehicle_CreateTireTracks(self, (const char *)SCENE_PTR(scene, SCENE_TRACK_TEXTURE),
                                          scene);
    if (QS_S32(QS_PLAYERS) > 1 && QS_S32(QS_EVENT_TYPE) != EVENT_HOCKEY)
        ((void (*)(float))PSXRenderableObject_SetNearDistance)(0.0f);
    else {
        void (*fn)(float) = (void (*)(float))PSXRenderableObject_SetNearDistance;

        fn(130.0f);
    }

    /* the search ray, placed with a 10 ft box */
    V4 searchHalf;

    coll = (CollisionObject *)Mem_New(0x120, kFile, 617);
    if (coll != NULL)
        coll = DynamicRayCollisionObject_ctor(coll, 1);
    self->searchRay = coll;
    DynamicRayCollisionObject_SetFlags(self->searchRay, 2);
    DynamicRayCollisionObject_SetRays(self->searchRay, 0x15, NULL, NULL);
    searchHalf.x = 10.0f;
    searchHalf.y = 10.0f;
    searchHalf.z = 10.0f;
    obj = Mem_New(0x30, kFile, 627);
    if (obj != NULL)
        obj = SearchPlacement_ctor((SearchPlacement *)obj);
    self->placement = (SearchPlacement *)obj;
    if (self->placement != NULL)
        Search_Insert(self->placement, (struct SearchableObject *)self->searchRay,
                      SCENE_SPACE(self->scene, SCENE_COLL_SPACE), 2, &self->pos, &searchHalf,
                      0.0f);
    self->base.base.body->maxSpeed2 = 18225.0f;
    if ((fl & VEHF_04) && QS_S32(QS_MODE) == 2) {
        self->ghostFades = 0;
        QuadzillaVehicle_StartGhost(self);
    }
    return self;
}

/* 0x001e32b0 (264 B) the two tire tracks (texture, 16 segments, grey,
   0.02 ft) under the scene, the pack suspended meanwhile */
void QuadzillaVehicle_CreateTireTracks(QuadzillaVehicle *self, const char *texture, void *scene)
{
    TireTrack *track;

    ResourcePack_Suspend(1, 0);
    track = (TireTrack *)Mem_New(0xc0, kFile, 652);
    if (track != NULL)
        track = TireTrack_ctor(track, 1);
    self->tracks[0] = track;
    TireTrack_Init(self->tracks[0], texture, 16, 0x808080, 0.02f);
    GameObject_AddChild((GameObject *)scene, &self->tracks[0]->base, 8);
    track = (TireTrack *)Mem_New(0xc0, kFile, 656);
    if (track != NULL)
        track = TireTrack_ctor(track, 1);
    self->tracks[1] = track;
    TireTrack_Init(self->tracks[1], texture, 16, 0x808080, 0.02f);
    GameObject_AddChild((GameObject *)scene, &self->tracks[1]->base, 8);
    ResourcePack_Resume(1, 0);
}

/* 0x001e33c0 (428 B) the engine's sound (the player's settings in the
   setup) in the sound world, and the collision sounds under the quad;
   each dropped when it does not set up */
void QuadzillaVehicle_CreateSounds(QuadzillaVehicle *self, void *setup, void *scene, u32 flags,
                                   s32 player)
{
    void *obj;

    obj = Mem_New(0x310, kFile, 669);
    if (obj != NULL)
        obj = QuadzillaEngineSoundEmitter_ctor((QuadzillaEngineSoundEmitter *)obj,
                                               GAME()->base.base.sound, GAME()->sfxGroup, 3, 1);
    self->engineSound = (GameObject *)obj;
    if (self->engineSound != NULL) {
        if (QuadzillaEngineSoundEmitter_Init(
                (QuadzillaEngineSoundEmitter *)self->engineSound, self,
                (EngineSoundSet *)((u8 *)SETUP_PTR(setup, SETUP_ENGINE_SOUNDS) + player * 0xd0),
                flags)) {
            AuralScape_AddEmitter(GAME()->base.base.sound, (SoundEmitter *)self->engineSound, 1);
        } else if (self->engineSound != NULL) {
            if (GO_RELEASE(self->engineSound) == 0)
                self->engineSound = NULL;
        }
    }
    obj = Mem_New(0x98, kFile, 683);
    if (obj != NULL)
        obj = QuadzillaCollisionSoundEmitter_ctor((QuadzillaCollisionSoundEmitter *)obj,
                                                  GAME()->base.base.sound,
                                                  SCENE_PTR(scene, SCENE_COLL_SOUNDS), 1);
    self->collisionSound = (GameObject *)obj;
    if (self->collisionSound != NULL) {
        if (QuadzillaCollisionSoundEmitter_Init(
                (QuadzillaCollisionSoundEmitter *)self->collisionSound, self, scene,
                (ImpactSounds *)SETUP_PTR(setup, SETUP_COLL_SOUNDS))) {
            GameObject_AddChild(&self->base.base.base, self->collisionSound, GOEVENT_ALL);
        } else if (self->collisionSound != NULL) {
            if (GO_RELEASE(self->collisionSound) == 0)
                self->collisionSound = NULL;
        }
    }
}

/* 0x001e3570 (96 B) the model's materials animated per quad, through the
   colour callback; the rider's too */
void QuadzillaVehicle_EnableColor(QuadzillaVehicle *self)
{
    RenderableObject_RegisterAnimVariants((RenderableObject *)self->character->model, -1);
    RenderableObject_SetAnimCallback((RenderableObject *)self->character->model,
                                     QuadzillaVehicle_DirtCallback, self, -1);
    if (self->rider != NULL)
        QuadzillaRider_EnableColor(self->rider);
}

/* a racer in the race's list: its position (+0x60) and the next one (+0x1e0) */
typedef struct RacerView {
    u8                pad[0x60];
    Vec4              pos;
    u8                pad70[0x1e0 - 0x70];
    struct RacerView *next;
} RacerView;

/* 0x001e35d0 (1444 B) the quad put back at pos, heading dir, up up (each
   by default its start's): with RESETF_CLEAR moved sideways off the
   other racers within 5 ft (until none is), with RESETF_SEARCH the
   nearest clear spot searched for (rings of 5 ft, as far as 1000 ft);
   the body stopped, the driver's state and the player's camera and
   overlays reset, the sounds stopped */
void QuadzillaVehicle_Reset(QuadzillaVehicle *self, Vec4 *pos, Vec4 *dir, Vec4 *up, u32 flags)
{
    GameObject *event = GAME()->event;
    Vec4 push, start;
    RacerView *racer;
    u8 *driver;
    void *overlays;
    s32 done = 0, player;
    float ring, t, s, cross;

    Vec4_Default(&push);
    Vec4_Default(&start);
    if ((flags & RESETF_CLEAR) && pos != NULL && dir != NULL) {
        while (!done) {
            done = 1;
            for (racer = *(RacerView **)((u8 *)self->base.base.racers + 0x34); racer != NULL;
                 racer = racer->next) {
                if (racer == (RacerView *)self->base.base.driver)
                    continue;
                push.x = pos->x - racer->pos.x;
                push.z = pos->z - racer->pos.z;
                if (!(push.x * push.x + push.z * push.z < 25.0f))
                    continue;
                done = 0;
                cross = push.x * dir->z - push.z * dir->x;
                if (!(cross <= 0.0f)) {
                    push.x = 5.0f * dir->z;
                    push.z = 5.0f * -dir->x;
                } else {
                    push.x = 5.0f * -dir->z;
                    push.z = 5.0f * dir->x;
                }
                pos->x += push.x;
                pos->y += push.y;
                pos->z += push.z;
            }
        }
    }
    if (flags & RESETF_SEARCH) {
        ring = 1.0f;
        t = -1.0f;
        s = 0.0f;
        start = *pos;
        while (!QuadzillaVehicle_SpotClear(self, pos, dir, 1) && ring <= 1000.0f) {
            pos->x = start.x + ring * t;
            pos->z = start.z + ring * s;
            t += 0.1f;
            if (!(t <= 1.0f)) {
                t = -1.0f;
                ring += 5.0f;
            }
            s = SQRTF(1.0f - t);        /* (as the original: not 1 - t * t) */
        }
    }
    if (self->base.base.driver != NULL)
        ((s64 *)self->base.base.driver)[1] &= ~DRIVERF_80000;
    up = (up != NULL) ? up : &self->startUp;
    dir = (dir != NULL) ? dir : &self->startDir;
    pos = (pos != NULL) ? pos : &self->startPos;
    QuadVehicle_Place(&self->base.base, pos, dir, up);
    self->base.base.body->speed = 0.0f;
    VEC4_SET(&self->base.base.body->worldSpin, 0.0f, 0.0f, 0.0f, 1.0f);
    VEC4_SET(&self->base.base.body->velocity, 0.0f, 0.0f, 0.0f, 1.0f);
    self->groundSpeed = 0.0f;
    self->wreckState = 0;
    self->launched = 0;
    if (self->base.base.driver != NULL) {
        self->base.base.driver[1] |= DRIVERF_80000;
        self->base.base.driver[1] |= DRIVERF_800;
        driver = (u8 *)self->base.base.driver;
        if (*(s32 *)(driver + 0xd0) != 0) {
            *(s32 *)(driver + 0xc4) = *(s32 *)(driver + 0xd0);
            *(s32 *)(driver + 0xc8) = *(s32 *)(driver + 0xd4);
            *(float *)(driver + 0xcc) = *(float *)(driver + 0xd8);
            driver = (u8 *)self->base.base.driver;
            *(s32 *)(driver + 0xb8) = *(s32 *)(driver + 0xd0);
            *(s32 *)(driver + 0xbc) = *(s32 *)(driver + 0xd4);
            *(float *)(driver + 0xc0) = *(float *)(driver + 0xd8);
        }
    }
    self->launchTime = 0.0f;
    self->bodySpeed = 0.0f;
    self->onGround = 1;
    self->airborne = 0;
    self->field_810 = 2.0f;
    self->respawnTime = 5.0f;
    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
    if (event != NULL && DRIVER_PLAYER(self->base.base.driver) < 4 &&
        EVENT_CAMERAS(event)[player] != NULL &&
        (!QS_U8(QS_NETWORK) ||
         (QS_U8(QS_NETWORK) && DRIVER_PLAYER(self->base.base.driver) == QS_S32(QS_NET_PLAYER))))
        QuadzillaCameraController_Reset(
            (QuadzillaCameraController *)EVENT_CAMERAS(event)[player]);
    if (self->base.base.driver[1] & DRIVERF_HUMAN) {
        overlays = EVENT_OVERLAYS(event);
        if (((void **)((u8 *)overlays + 0x260))[DRIVER_PLAYER(self->base.base.driver)] != NULL &&
            ((void **)((u8 *)overlays + 0x88))[player] != NULL)
            QuadzillaSignageOverlay_HideMessage(((void **)((u8 *)overlays + 0x88))[player], 0);
        overlays = EVENT_OVERLAYS(event);
        if (((void **)((u8 *)overlays + 0x50))[player] != NULL) {
            QuadzillaStuntText_ClearTrick(((void **)((u8 *)overlays + 0x50))[player]);
            GO_VCALL0((GameObject *)((void **)((u8 *)EVENT_OVERLAYS(event) + 0x50))[player], GO_SLOT_DEACTIVATE);
        }
        overlays = EVENT_OVERLAYS(event);
        if (((void **)((u8 *)overlays + 0x98))[DRIVER_PLAYER(self->base.base.driver)] != NULL)
            QuadzillaSpeedometerOverlay_HidePreload((QuadzillaSpeedometerOverlay *)
                ((void **)((u8 *)overlays + 0x98))[DRIVER_PLAYER(self->base.base.driver)]);
    }
    if (self->runway != NULL)
        VIRTUAL_CALL_AT(0x168, 0xa0, void (*)(void *))(self->runway);
    if (QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING)
        self->field_9d8 |= 1;
    if (self->collisionSound != NULL)
        QuadzillaCollisionSoundEmitter_StopAll((QuadzillaCollisionSoundEmitter *)self->collisionSound);
    if (RIDER_SOUND(self->rider, 0x5c4) != NULL)
        SE_STOP(RIDER_SOUND(self->rider, 0x5c4));
    if (RIDER_SOUND(self->rider, 0x5c0) != NULL)
        SE_STOP(RIDER_SOUND(self->rider, 0x5c0));
}

/* the original's 4x4 matrix class: copied as one 64-byte struct (lq/sq),
   assigned to a plain matrix through VU0 (lqc2/sqc2) */
struct QVMat { VU0Qword q[4]; };

/* a zero matrix by value (inlined) */
static inline QVMat QV_MatZero(void)
{
    QVMat r;

    VU0_MATZERO(&r);
    return r;
}

/* a matrix assigned through VU0 (inlined) */
static inline void QV_MatSet(Vec4 *dst, const QVMat &src)
{
    VU0_MATCOPY(dst, &src);
}

/* a new parameter block (inlined) */
static inline ParameterBlock *QV_NewParams(void)
{
    ParameterBlock *p = (ParameterBlock *)Mem_New(0x440, kFile, 861);

    if (p != NULL)
        p = ParameterBlock_ctor(p);
    return p;
}

/* 0x001e3b80 (4368 B) the physics settings (the name the base's Init
   kept, "quad\ATVnnSmm.phy"): the weight, the centre of mass and the
   inertia (the model's box, scaled per axis), the rider's and the first
   person view's offsets; the aerodynamics and wheelie control; the
   suspension; the collision springs and frictions; the engine's power
   curve and gears; the tires' friction, brakes and stiction; the
   steering; the wreck limits; the stick's rates. The player's tweaks
   (settings) adjust some; flag VEHF_08 keeps the tire friction 1.2 at
   least */
void QuadzillaVehicle_LoadPhysics(QuadzillaVehicle *self, u32 flags, s32 player)
{
    Vec4 center, half, inertia[4];
    char key[0x10], hpKey[0x10], gearKey[0x10];
    s32 i;
    ParameterBlock *pb;
    float *rpm, *hp, *gears;
    float weight, maxWheelie, topWheelie, tweak, compression, decompression, spring, shock;
    float tweakSpring, tweakShock, reflection, maxCompression, collSpring, collDamping;
    s32 rpmCount, gearCount;
    float finalRatio, loss, tweakHP, tweakTop, friction, tweakFriction, powerslide, brake;
    float bearing, latStiction, longStiction, stictionSpeed, brakeConfig, tweakV, tweakH;
    float pitchUp, pitchDown, roll, airPitchUp, airPitchDown, airRoll, k;
    u8 *model;
    u8 *engine;

    File_Exists(g_fileReader, self->base.base.name);
    pb = QV_NewParams();
    ParameterBlock_Open(pb, self->base.base.name, 0);

    ParameterBlock_SelectSection(pb, "Physical Properties");
    ParameterBlock_ReadFloat(pb, "Weight", &weight);
    ParameterBlock_ReadFloat(pb, "AirborneGravity", &self->base.base.airWeight);
    ParameterBlock_ReadFloat(pb, "RollInertiaScale", &self->rollInertiaScale);
    ParameterBlock_ReadFloat(pb, "PitchInertiaScale", &self->pitchInertiaScale);
    ParameterBlock_ReadFloat(pb, "YawInertiaScale", &self->yawInertiaScale);
    ParameterBlock_ReadFloat(pb, "CofGX", &self->base.base.cofG.x);
    ParameterBlock_ReadFloat(pb, "CofGY", &self->base.base.cofG.y);
    ParameterBlock_ReadFloat(pb, "CofGZ", &self->base.base.cofG.z);
    ParameterBlock_ReadFloat(pb, "WreckCofGX", &self->base.base.wreckCofG.x);
    ParameterBlock_ReadFloat(pb, "WreckCofGY", &self->base.base.wreckCofG.y);
    ParameterBlock_ReadFloat(pb, "WreckCofGZ", &self->base.base.wreckCofG.z);
    ParameterBlock_ReadFloat(pb, "CofGRangeX", &self->base.base.cofGRange.x);
    ParameterBlock_ReadFloat(pb, "CofGRangeY", &self->base.base.cofGRange.y);
    ParameterBlock_ReadFloat(pb, "CofGRangeZ", &self->base.base.cofGRange.z);
    self->base.base.body->centreOfMass = self->base.base.cofG;
    ParameterBlock_GetVector(pb, "MalePositionOffset", &s_origin.x, &self->malePosition.x);
    ParameterBlock_GetVector(pb, "FemalePositionOffset", &s_origin.x, &self->femalePosition.x);
    ParameterBlock_GetVector(pb, "Left1stPerShoulderOffset", &self->leftShoulder.x,
                             &self->leftShoulder.x);
    ParameterBlock_GetVector(pb, "Right1stPerShoulderOffset", &self->rightShoulder.x,
                             &self->rightShoulder.x);
    ParameterBlock_GetVector(pb, "1PCameraOffset", &self->cameraOffset.x, &self->cameraOffset.x);

    /* the model's box (its own, then its parts'), the inertia of a box of
       the weight */
    Vec4_Default(&center);
    Vec4_Default(&half);
    BIT_OF(((u8 *)self->base.base.model)[0x150], 0, 4) = 0;
    SoultreeObject_GetTreeBounds(self->base.base.model, &center, &self->base.base.halfSize);
    BIT_OF(((u8 *)self->base.base.model)[0x150], 0, 4) = 1;
    BIT_OF(((u8 *)self->base.base.model)[0x150], 0, 6) = 0;
    *(QVMat *)inertia = QV_MatZero();
    SoultreeObject_GetTreeBounds(self->base.base.model, &center, &half);
    RB_CALL(self->base.base.body, RB_SLOT_SET_MASS, void (*)(PhysicsRigidBody *, float))(
        self->base.base.body, weight / 32.2f);
    QV_MatSet(inertia, QV_MatZero());
    k = self->base.base.body->mass / 12.0f;
    inertia[0].x = self->pitchInertiaScale * k * (half.y * half.y + half.z * half.z);
    inertia[1].y = self->yawInertiaScale * (self->base.base.body->mass / 12.0f) *
                   (half.x * half.x + half.z * half.z);
    inertia[2].z = self->rollInertiaScale * (self->base.base.body->mass / 12.0f) *
                   (half.x * half.x + half.y * half.y);
    inertia[3].w = 1.0f;
    RB_CALL(self->base.base.body, RB_SLOT_SET_INERTIA, void (*)(PhysicsRigidBody *, const Vec4 *))(
        self->base.base.body, inertia);

    ParameterBlock_SelectSection(pb, "Aerodynamics");
    ParameterBlock_ReadFloat(pb, "AeroForce", &self->base.base.airControl->aeroForce);
    ParameterBlock_ReadFloat(pb, "AeroMoment", &self->base.base.airControl->aeroMoment);
    ParameterBlock_ReadFloat(pb, "AeroDamping", &self->base.base.airControl->aeroDamping);
    ParameterBlock_ReadFloat(pb, "AeroMomentScaleX", &self->base.base.airControl->momentScale.x);
    ParameterBlock_ReadFloat(pb, "AeroMomentScaleY", &self->base.base.airControl->momentScale.y);
    ParameterBlock_ReadFloat(pb, "AeroMomentScaleZ", &self->base.base.airControl->momentScale.z);
    ParameterBlock_ReadFloat(pb, "UnrollGain", &self->base.base.airControl->unrollGain);
    ParameterBlock_ReadFloat(pb, "MaxWheelieAngle", &maxWheelie);
    ParameterBlock_ReadFloat(pb, "WheelieGain", &self->base.base.airControl->wheelieGain);
    ParameterBlock_ReadFloat(pb, "MaxPreload", &self->base.base.airControl->maxPreload);
    ParameterBlock_ReadFloat(pb, "PreloadMinAxisRate", &self->base.base.airControl->preloadMinRate);
    ParameterBlock_ReadFloat(pb, "PreloadMaxAxisRate", &self->base.base.airControl->preloadMaxRate);
    ParameterBlock_ReadFloat(pb, "TopWheelieSpeed", &topWheelie);
    self->base.base.airControl->invTopWheelie = 1.0f / topWheelie;
    self->base.base.airControl->maxWheelie = 0.01745329f * maxWheelie;
    ParameterBlock_GetFloat(pb, "TweakPreload", 0.0f, &tweak);
    self->base.base.airControl->maxPreload -= tweak * QS_TWEAK(QS_TWEAK_SUSPENSION, player);

    ParameterBlock_SelectSection(pb, "Suspension");
    ParameterBlock_ReadFloat(pb, "Compression", &compression);
    ParameterBlock_ReadFloat(pb, "Spring", &spring);
    ParameterBlock_ReadFloat(pb, "Shock", &shock);
    ParameterBlock_ReadFloat(pb, "DecompressionRate", &decompression);
    ParameterBlock_GetFloat(pb, "TweakSpring", 0.0f, &tweakSpring);
    ParameterBlock_GetFloat(pb, "TweakShock", 0.0f, &tweakShock);
    spring -= tweakSpring * QS_TWEAK(QS_TWEAK_SUSPENSION, player);
    shock -= tweakShock * QS_TWEAK(QS_TWEAK_SUSPENSION, player);
    TireModel_SetSuspension(self->base.base.tires[0], compression, decompression, spring, shock);
    TireModel_SetSuspension(self->base.base.tires[1], compression, decompression, spring, shock);
    TireModel_SetSuspension(self->base.base.tires[2], compression, decompression, spring, shock);
    TireModel_SetSuspension(self->base.base.tires[3], compression, decompression, spring, shock);

    ParameterBlock_SelectSection(pb, "Collisions");
    ParameterBlock_ReadFloat(pb, "ObstacleReflection", &reflection);
    ParameterBlock_ReadFloat(pb, "CollisionMaxCompression", &maxCompression);
    ParameterBlock_ReadFloat(pb, "CollisionSpring", &collSpring);
    ParameterBlock_ReadFloat(pb, "CollisionDamping", &collDamping);
    SpringCollisionModel_SetSprings(self->base.base.springs, maxCompression, collSpring,
                                    collDamping, 0.5f, 0.4f, reflection, reflection, reflection);
    ParameterBlock_ReadFloat(pb, "WreckFriction", &self->wreckFriction);
    ParameterBlock_ReadFloat(pb, "WreckFrictionTorqueScale", &self->wreckFrictionTorqueScale);
    ParameterBlock_ReadFloat(pb, "WreckAngularImpulseScale", &self->wreckAngularImpulseScale);
    ParameterBlock_ReadFloat(pb, "DefaultFriction", &self->defaultFriction);
    ParameterBlock_ReadFloat(pb, "DefaultFrictionTorqueScale", &self->defaultFrictionTorqueScale);
    ParameterBlock_ReadFloat(pb, "DefaultAngularImpulseScale", &self->defaultAngularImpulseScale);
    for (i = 0; i < 8; i++) {
        float g = QUAD_SURFACES(self->scene)[i].grip;

        SpringCollisionModel_SetFriction(self->base.base.springs, i, g * self->defaultFriction);
    }
    *(float *)((u8 *)self->base.base.springs + 0xdc) = self->defaultFrictionTorqueScale;
    *(float *)((u8 *)self->base.base.springs + 0xc8) = self->defaultAngularImpulseScale;
    if (QS_S32(QS_EVENT_TYPE) == EVENT_HOCKEY)
        *(float *)((u8 *)self->base.base.springs + 0xe4) = 1.0f;

    ParameterBlock_SelectSection(pb, "Engine");
    ParameterBlock_GetInt(pb, "EngineCCs", 250, &self->engineCCs);
    ParameterBlock_ReadInt(pb, "NumberOfRPMPoints", &rpmCount);
    rpm = (float *)Mem_Alloc(rpmCount * 4, kFile, 1028);
    hp = (float *)Mem_Alloc(rpmCount * 4, kFile, 1029);
    for (i = 0; i < rpmCount; i++) {
        snprintf(key, 0x10, "RPM%d", i + 1);
        snprintf(hpKey, 0x10, "HP%d", i + 1);
        ParameterBlock_ReadFloat(pb, key, &rpm[i]);
        ParameterBlock_ReadFloat(pb, hpKey, &hp[i]);
    }
    ParameterBlock_ReadInt(pb, "NumberOfGears", &gearCount);
    gears = (float *)Mem_Alloc(gearCount * 4, kFile, 1049);
    for (i = 0; i < gearCount; i++) {
        snprintf(gearKey, 0x10, "GearRatio%d", i + 1);
        ParameterBlock_ReadFloat(pb, gearKey, &gears[i]);
    }
    ParameterBlock_ReadFloat(pb, "FinalGearRatio", &finalRatio);
    ParameterBlock_ReadFloat(pb, "TransmissionLoss", &loss);
    CarEngineModel_SetPowerCurve(self->base.base.engine, rpmCount, hp, rpm);
    CarEngineModel_SetGears(self->base.base.engine, finalRatio, gearCount, loss, gears);
    ParameterBlock_ReadFloat(pb, "RampUpFilter", (float *)(((u8 *)self->base.base.engine) + ENG_RAMP_UP));
    ParameterBlock_ReadFloat(pb, "RampDownFilter", (float *)(((u8 *)self->base.base.engine) + ENG_RAMP_DOWN));
    ParameterBlock_ReadFloat(pb, "TopSpeed", (float *)(((u8 *)self->base.base.engine) + ENG_TOP_SPEED));
    ParameterBlock_ReadFloat(pb, "RampDownSpeed", (float *)(((u8 *)self->base.base.engine) + ENG_RAMP_DOWN_SPEED));
    *(float *)(((u8 *)self->base.base.engine) + ENG_TOP_SPEED) *= 1.46666f;                   /* mph to ft/s */
    *(float *)(((u8 *)self->base.base.engine) + ENG_RAMP_DOWN_SPEED) *= 1.46666f;
    ParameterBlock_GetFloat(pb, "TweakHPAdjust", 0.0f, &tweakHP);
    ParameterBlock_GetFloat(pb, "TweakTopSpeedAdjust", 0.0f, &tweakTop);
    *(float *)(((u8 *)self->base.base.engine) + ENG_HP_ADJUST) += tweakHP * QS_TWEAK(QS_TWEAK_ENGINE, player);
    *(float *)(((u8 *)self->base.base.engine) + ENG_TOP_SPEED_ADJUST) -=
        1.46666f * (tweakTop * QS_TWEAK(QS_TWEAK_ENGINE, player));
    Mem_FreeUntagged(rpm);
    Mem_FreeUntagged(hp);
    Mem_FreeUntagged(gears);

    ParameterBlock_SelectSection(pb, "Tires");
    ParameterBlock_ReadFloat(pb, "TireFriction", &friction);
    ParameterBlock_ReadFloat(pb, "TweakTireFriction", &tweakFriction);
    ParameterBlock_ReadFloat(pb, "PowerslideFriction", &powerslide);
    ParameterBlock_ReadFloat(pb, "BrakeFriction", &brake);
    ParameterBlock_ReadFloat(pb, "BearingFriction", &bearing);
    ParameterBlock_ReadFloat(pb, "LateralStiction", &latStiction);
    ParameterBlock_ReadFloat(pb, "LongitudinalStiction", &longStiction);
    ParameterBlock_ReadFloat(pb, "StictionSpeed", &stictionSpeed);
    ParameterBlock_ReadFloat(pb, "BrakeConfiguration", &brakeConfig);
    friction += tweakFriction * QS_TWEAK(QS_TWEAK_TIRES, player);
    if ((flags & VEHF_08) && friction < 1.2f)
        friction = 1.2f;
    if (brakeConfig == 1.0f) {                  /* the front brakes */
        TireModel_SetBrake(self->base.base.tires[0], brake);
        TireModel_SetBrake(self->base.base.tires[1], brake);
        TireModel_SetBrake(self->base.base.tires[2], 0.0f);
        TireModel_SetBrake(self->base.base.tires[3], 0.0f);
    } else if (brakeConfig == 2.0f) {           /* the rear */
        TireModel_SetBrake(self->base.base.tires[0], 0.0f);
        TireModel_SetBrake(self->base.base.tires[1], 0.0f);
        TireModel_SetBrake(self->base.base.tires[2], brake);
        TireModel_SetBrake(self->base.base.tires[3], brake);
    } else {
        TireModel_SetBrake(self->base.base.tires[0], brake);
        TireModel_SetBrake(self->base.base.tires[1], brake);
        TireModel_SetBrake(self->base.base.tires[2], brake);
        TireModel_SetBrake(self->base.base.tires[3], brake);
    }
    TireModel_SetBearing(self->base.base.tires[0], bearing);
    TireModel_SetBearing(self->base.base.tires[1], bearing);
    TireModel_SetBearing(self->base.base.tires[2], bearing);
    TireModel_SetBearing(self->base.base.tires[3], bearing);
    ArcadeTireModel_SetGrip(self->base.base.arcade, friction, powerslide);
    ArcadeTireModel_SetHoldSpeed(self->base.base.arcade, latStiction, longStiction, stictionSpeed);

    ParameterBlock_SelectSection(pb, "Steering");
    ParameterBlock_ReadFloat(pb, "SteerSpeed1", &self->base.base.steerSpeed1);
    ParameterBlock_ReadFloat(pb, "SteerScale1", &self->base.base.steerScale1);
    ParameterBlock_ReadFloat(pb, "SteerSpeed2", &self->base.base.steerSpeed2);
    ParameterBlock_ReadFloat(pb, "SteerScale2", &self->base.base.steerScale2);
    ParameterBlock_ReadFloat(pb, "SteeringReduction", &self->base.base.arcade->frontScale);

    ParameterBlock_SelectSection(pb, "Wrecks");
    ParameterBlock_ReadFloat(pb, "VerticalFpsLimit", &self->base.base.wreckLimit.y);
    ParameterBlock_ReadFloat(pb, "VerticalHardLandingFps", &self->base.base.hardLanding.y);
    ParameterBlock_GetFloat(pb, "TweakVerticalFPSLimit", 0.0f, &tweakV);
    ParameterBlock_GetFloat(pb, "TweakVerticalHardLandingFPSLimit", 0.0f, &tweakH);
    self->base.base.wreckLimit.y += tweakV * QS_TWEAK(QS_TWEAK_SUSPENSION, player);
    self->base.base.hardLanding.y += tweakH * QS_TWEAK(QS_TWEAK_SUSPENSION, player);
    ParameterBlock_ReadFloat(pb, "LateralFpsLimit", &self->base.base.wreckLimit.x);
    ParameterBlock_ReadFloat(pb, "LateralHardLandingFps", &self->base.base.hardLanding.x);
    ParameterBlock_ReadFloat(pb, "LongitudinalFpsLimit", &self->base.base.wreckLimit.z);
    ParameterBlock_ReadFloat(pb, "LongitudinalHardLandingFps", &self->base.base.hardLanding.z);
    ParameterBlock_ReadFloat(pb, "PitchUpLimit", &pitchUp);
    ParameterBlock_ReadFloat(pb, "PitchDownLimit", &pitchDown);
    ParameterBlock_ReadFloat(pb, "RollLimit", &roll);
    self->base.base.pitchUpLimit = 0.01745329f * pitchUp;
    self->base.base.pitchDownLimit = 0.01745329f * pitchDown;
    self->base.base.rollLimit = 0.01745329f * roll;
    ParameterBlock_ReadFloat(pb, "AirPitchUpLimit", &airPitchUp);
    ParameterBlock_ReadFloat(pb, "AirPitchDownLimit", &airPitchDown);
    ParameterBlock_ReadFloat(pb, "AirRollLimit", &airRoll);
    self->base.base.airPitchUpLimit = 0.01745329f * airPitchUp;
    self->base.base.airPitchDownLimit = 0.01745329f * airPitchDown;
    self->base.base.airRollLimit = 0.01745329f * airRoll;

    ParameterBlock_SelectSection(pb, "Joystick");
    ParameterBlock_ReadFloat(pb, "XAxisRateLimit", &self->base.base.xRate);
    ParameterBlock_ReadFloat(pb, "YAxisRateLimit", &self->base.base.yRate);
    ParameterBlock_ReadFloat(pb, "StuntXAxisRateLimit", &self->base.base.stuntXRate);
    ParameterBlock_ReadFloat(pb, "StuntYAxisRateLimit", &self->base.base.stuntYRate);
    ParameterBlock_ReadFloat(pb, "XAxisDeadZone", &self->base.base.xDeadZone);
    ParameterBlock_dtor(pb, 1);
}

/* 0x001e4c90 (1444 B) the rider seated (the last one taken off): at its
   sex's offset, on the body's frame; for a player's quad the rider's
   controls taken, every collision shape of the quad and the rider paired
   with the others (they never collide with each other), the tires kept
   off the mud and the near objects, the rider's shape off the vegetation
   when the quad's is. 1 */
int QuadzillaVehicle_SetRider(QuadzillaVehicle *self, void *rider)
{
    Vec4 seat, m[4], t_, off;
    CollisionObject *tc;
    s32 i;

    Vec4_Default(&seat);
    if (self->rider != NULL)
        GameObject_Unlink(*(GameObject **)self->rider);
    self->rider = rider;
    *(Vec4 *)((u8 *)rider + RIDER_OFFSET) =
        (*(s32 *)((u8 *)rider + RIDER_MALE) != 0) ? self->malePosition : self->femalePosition;
    SoultreeObject_GetMatrixIn(self->base.base.body->model, NULL, m);
    SoultreeObject_GetPositionIn(self->base.base.body->model, NULL, &seat);
    SoultreeObject_DirToWorld(&off, self->base.base.body->model, &self->field_6c0);
    VEC4_SET(&t_, seat.x - off.x, seat.y - off.y, seat.z - off.z, 1.0f);
    seat = t_;
    QuadzillaRider_Mount((QuadzillaRider *)self->rider, self, &seat, m);
    if (self->base.base.driver[1] & DRIVERF_10) {
        RenderableObject_ExchangeW190(*(RenderableObject **)((u8 *)self->rider + 4),
                                      *(float *)((u8 *)self->scene + SCENE_LOD_W));
        return 1;
    }
    self->steerAxis = *(InputAxisBinding **)((u8 *)self->rider + 0x250);
    self->leanAxis = *(InputAxisBinding **)((u8 *)self->rider + 0x254);
    CollisionObject_AddGroup(self->nearSphere, g_collPhysicsBody);
    CollisionObject_SetPaired(self->arRay, 1);
    CollisionObject_SetPaired(self->aoRay, 1);
    CollisionObject_SetPaired(self->base.base.ray, 1);
    CollisionObject_SetPaired(self->base.base.sphere, 1);
    CollisionObject_SetPaired(self->searchRay, 1);
    for (i = 0; i < 4; i++) {
        CollisionObject_SetPaired(&self->base.base.tireColls[i]->base, 1);
        tc = &self->base.base.tireColls[i]->base;
        CollisionObject_AddPair(tc, RIDER_COLL(self->rider));
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base, self->aoRay);
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base, self->arRay);
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base, self->bodyColl);
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base, self->base.base.sphere);
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base, self->nearSphere);
        CollisionObject_AddGroup(&self->base.base.tireColls[i]->base,
                                 g_collTrigger | (g_collVehicle | g_collRider));
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base,
                                &self->base.base.tireColls[(i + 1) % 4]->base);
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base,
                                &self->base.base.tireColls[(i + 2) % 4]->base);
        CollisionObject_AddPair(&self->base.base.tireColls[i]->base,
                                &self->base.base.tireColls[(i + 3) % 4]->base);
        CollisionObject_AddPair(self->arRay, &self->base.base.tireColls[i]->base);
        CollisionObject_AddPair(self->aoRay, &self->base.base.tireColls[i]->base);
        CollisionObject_AddPair(self->base.base.ray, &self->base.base.tireColls[i]->base);
        CollisionObject_AddPair(self->base.base.sphere, &self->base.base.tireColls[i]->base);
        CollisionObject_AddPair(self->nearSphere, &self->base.base.tireColls[i]->base);
    }
    CollisionObject_AddPair(self->arRay, RIDER_COLL(self->rider));
    CollisionObject_AddPair(self->arRay, self->bodyColl);
    CollisionObject_AddPair(self->arRay, self->aoRay);
    CollisionObject_AddPair(self->arRay, self->base.base.ray);
    CollisionObject_AddPair(self->arRay, self->base.base.sphere);
    CollisionObject_AddPair(self->arRay, self->nearSphere);
    CollisionObject_AddPair(self->aoRay, RIDER_COLL(self->rider));
    CollisionObject_AddPair(self->aoRay, self->bodyColl);
    CollisionObject_AddPair(self->aoRay, self->arRay);
    CollisionObject_AddPair(self->aoRay, self->base.base.ray);
    CollisionObject_AddPair(self->aoRay, self->base.base.sphere);
    CollisionObject_AddPair(self->aoRay, self->nearSphere);
    CollisionObject_AddPair(self->base.base.ray, RIDER_COLL(self->rider));
    CollisionObject_AddPair(self->base.base.ray, self->bodyColl);
    CollisionObject_AddPair(self->base.base.ray, self->aoRay);
    CollisionObject_AddPair(self->base.base.ray, self->arRay);
    CollisionObject_AddPair(self->base.base.ray, self->base.base.sphere);
    CollisionObject_AddPair(self->base.base.ray, self->nearSphere);
    CollisionObject_AddPair(self->base.base.sphere, self->aoRay);
    CollisionObject_AddPair(self->base.base.sphere, self->arRay);
    CollisionObject_AddPair(self->base.base.sphere, self->bodyColl);
    CollisionObject_AddPair(self->base.base.sphere, RIDER_COLL(self->rider));
    CollisionObject_AddPair(self->base.base.sphere, self->nearSphere);
    CollisionObject_AddPair(self->searchRay, self->aoRay);
    CollisionObject_AddPair(self->searchRay, self->arRay);
    CollisionObject_AddPair(self->searchRay, self->bodyColl);
    CollisionObject_AddPair(self->searchRay, RIDER_COLL(self->rider));
    CollisionObject_AddPair(self->searchRay, self->base.base.sphere);
    CollisionObject_AddGroup(RIDER_COLL(self->rider), g_mudGroup);
    BIT_OF(RIDER_COLL(self->rider)->collFlags, 0, 0) = (QS_S32(QS_VEGETATION) != 0) ^ 1;
    Wrecker_SetCandidates(RIDER_WRECK(self->rider), self->base.base.candidates);
    QuadzillaVehicle_EndGhost(self);
    if ((self->base.base.driver[1] & DRIVERF_HUMAN) && QS_S32(QS_MODE) == 2)
        QuadzillaVehicle_StartGhost(self);
    return 1;
}

/* 0x001e5240 (20 B) the quad model's LOD scale */
void QuadzillaVehicle_SetLodScale(QuadzillaVehicle *self, float scale)
{
    RenderableObjectData *data = *(RenderableObjectData **)((u8 *)self->character->model + 0x174);

    data->scale = scale;
}

/* the ghost's fade back in over its last 0.75 s (the models' LOD w from
   the scene's to 1), the groups restored when it ends (inlined, twice) */
#define QuadzillaVehicle_GhostFade(self, dt) \
    if (1) { \
    float k, w; \
 \
    (self)->ghostTime -= (dt); \
    if ((self)->ghostTime <= 0.75f) { \
        k = 1.0f - (self)->ghostTime / 0.75f; \
        w = *(float *)((u8 *)(self)->scene + SCENE_GHOST_W) + (1.0f - *(float *)((u8 *)(self)->scene + SCENE_GHOST_W)) * k; \
        RenderableObject_ExchangeW190((RenderableObject *)(self)->character->model, w); \
        RenderableObject_ExchangeW190(RIDER_MODEL((self)->rider), w); \
        if (RIDER_PTR((self)->rider, RIDER_ARM_RIGHT) != NULL) { \
            RenderableObject_ExchangeW190(RIDER_MODEL(RIDER_PTR((self)->rider, RIDER_ARM_LEFT)), w); \
            RenderableObject_ExchangeW190(RIDER_MODEL(RIDER_PTR((self)->rider, RIDER_ARM_RIGHT)), w); \
        } \
    } \
    if ((self)->ghostTime <= 0.0f) \
        QuadzillaVehicle_EndGhost((self)); \
    } else (void)0

/* v / |v| (xyz; VU0 RSQRT), w kept (inlined) */
static inline void Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float k = 1.0f / SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    v->x *= k;
    v->y *= k;
    v->z *= k;
#endif
}

/* x, y and z equal (inlined) */
static inline int Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a direction in a node's frame, as a temporary (inlined) */
struct QV_DirToLocal : Vec4 {
    QV_DirToLocal(SoultreeNode *n, const Vec4 *v) { SoultreeObject_DirToLocal(this, n, v); }
};

/* a + (b - a) * t: (1 - t) a + t b, as a temporary (inlined) */
static inline void QV_Blend(Vec4 *out, const Vec4 &a, const Vec4 &b, float t)
{
    *out = Vec4Sum(Vec4Scaled(a, 1.0f - t), Vec4Scaled(b, t));
}

/* a vector copied by quadword */
typedef struct Vec4Q : Vec4 {
} __attribute__((aligned(16))) Vec4Q;

/* v through the transpose of m's rotation, w 1 (VU0; inlined) */
static inline void QV_ToFrame(Vec4 *out, const Vec4 *m, const Vec4 *v)
{
    Vec4Q vv = *(const Vec4Q *)v;
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_TOLOCALDIR(&r, &vv, m);
    *out = r;
}

/* x^2 + y^2 + z^2 (inlined) */
static inline float QV_LenSq(const Vec4 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

/* d.xyz -= s.xyz (inlined) */
static inline void QV_SubFrom(Vec4 *d, const Vec4 *s)
{
    d->x -= s->x;
    d->y -= s->y;
    d->z -= s->z;
}

/* 0x001e5260 (7796 B) vtable slot 12: a frame of the quad. A remote quad
   (network) or one with its physics off only follows its pose (and fades
   back from a ghost); else the respawn when its countdown ran out, the
   ghost's fade, the player's input or the AI's idle, the controls, the
   base's Tick, the track position, the out-of-bounds launch back to the
   middle, the water (washing the dirt off, the drowning countdown and its
   warning), the dirt picked up, the wreck and the landing checks, the
   sounds and the tracks. 1; 0 with no driver */
int QuadzillaVehicle_Tick(QuadzillaVehicle *self, float dt)
{
    static s32 s_unused0 = -1;          /* 0x004a70d8, guarded */
    u64 *driver;
    Vec4 d;
    void *overlays;
    void *o;
    s32 i, n, player, rumble;
    float fade, r, t, T, h, k;
    __typeof__(driver[1]) driverFlags;

    (void)s_unused0;
    driver = self->base.base.driver;
    if (driver == NULL)
        return 0;
    if (((driverFlags = driver[1]) & DRIVERF_08) && (*(u32 *)((u8 *)self->base.base.racers + 0x5c) & 1) &&
        *(float *)((u8 *)driver + 0xe4) < self->field_a00)
        self->gas = 0.0f;
    if (GAME()->base.base.paused)
        return 1;
    (void)Timer_Ms();
    self->wheelieThisFrame = 0;
    fade = 0.0f;
    self->lastPos = self->pos;
    self->field_750 = self->dir;
    rumble = 0;

    /* a remote quad, or one with its physics off */
    if ((self->base.base.driver[1] & DRIVERF_10) || (self->base.base.driver[1] & DRIVERF_REMOTE)) {
        if (!Vec4_Equal3(&self->pos, &s_origin) || (self->base.base.driver[1] & DRIVERF_REMOTE)) {
            if (self->base.base.driver[1] & DRIVERF_REMOTE) {
                if (QS_U8(QS_NETWORK) &&
                    QuadzillaNetwork_ReadQuad((QuadzillaNetwork *)GAME()->network, self, DRIVER_PLAYER(self->base.base.driver),
                                              dt)) {
                    Normalize3(&self->dir);
                    Normalize3(&self->up);
                    SoultreeObject_SetPositionIn(self->base.base.model, NULL, &self->pos);
                    SoultreeObject_SetOrientationIn(self->base.base.model, NULL, &self->dir, &self->up,
                                                    0, 1, 0);
                    FTOI_STORE(self->base.field_658, self->base.base.engine->throttle);
                    self->base.time = FABSF(self->speed);
                    if (self->base.base.engine->field_4c == 0.0f)
                        self->base.field_658 = 0;
                    for (i = 0; i < 4; i++) {
                        TireCollisionModel *tc = self->base.base.tireColls[i];

                        VIRTUAL_CALL(tc, base.shapeVptr, TIRECOLL_SLOT_STEP, void (*)(TireCollisionModel *, float))(
                            tc, dt);
                        if (self->base.base.tires[i]->onGround)
                            self->onGround = 1;
                    }
                    SoultreeObject_GetPosition(self->base.wheels[0], &self->field_7b0[0]);
                    SoultreeObject_GetPosition(self->base.wheels[1], &self->field_7b0[1]);
                    SoultreeObject_GetPosition(self->base.wheels[2], &self->field_7b0[2]);
                    SoultreeObject_GetPosition(self->base.wheels[3], &self->field_7b0[3]);
                    CollisionObject_Update(self->bodyColl);
                    if (self->wreckState == 2) {
                        QuadzillaVehicle_StartGhost(self);
                    } else if (self->ghostTime > 0.0f && !(self->base.base.driver[1] & DRIVERF_GHOST) &&
                               !QuadzillaNetwork_PeerFlag((QuadzillaNetwork *)GAME()->network,
                                                          DRIVER_PLAYER(self->base.base.driver), 0x40, 1)) {
                        QuadzillaVehicle_GhostFade(self, dt);
                    } else if (self->base.base.driver[1] & DRIVERF_GHOST) {
                        QuadzillaVehicle_StartGhost(self);
                    }
                }
            } else {
                Normalize3(&self->dir);
                Normalize3(&self->up);
                SoultreeObject_SetPositionIn(self->base.base.model, NULL, &self->pos);
                SoultreeObject_SetOrientationIn(self->base.base.model, NULL, &self->dir, &self->up, 0,
                                                1, 0);
                for (i = 0; i < 4; i++) {
                    TireCollisionModel *tc;

                    SoultreeObject_SetPosition(self->base.base.tires[i]->node,
                                               &self->field_7b0[i]);
                    tc = self->base.base.tireColls[i];
                    VIRTUAL_CALL(tc, base.shapeVptr, TIRECOLL_SLOT_STEP, void (*)(TireCollisionModel *, float))(
                        tc, dt);
                }
            }
            AnimatedQuadVehicle_AnimateQuad(&self->base);
            AnimatedQuadVehicle_Tick(&self->base, dt);
            AnimatedQuadVehicle_UpdateEffects(&self->base);
            QuadzillaVehicle_UpdateRider(self);
        }
        return 1;
    }

    if (self->respawnTime <= fade)
        QuadzillaVehicle_Reset(self, &self->startPos, &self->startDir, &self->startUp,
                               RESETF_CLEAR | RESETF_SEARCH);
    if (self->onGround != 0 && self->wreckState == 0)
        *(s32 *)((u8 *)self->base.base.springs + 0x7c) = 1;
    else
        *(s32 *)((u8 *)self->base.base.springs + 0x7c) = 0;
    if (self->ghostTime > 0.0f && !(self->base.base.driver[1] & DRIVERF_GHOST) &&
        QS_S32(QS_MODE) != 2) {
        QuadzillaVehicle_GhostFade(self, dt);
    } else if ((self->base.base.driver[1] & DRIVERF_HUMAN) &&
               (self->base.base.driver[1] & DRIVERF_GHOST) &&
               (EV_RACER_COUNT(GAME()->event) > 1 || QS_U8(QS_NETWORK))) {
        QuadzillaVehicle_StartGhost(self);
    }
    self->field_958 += dt;
    self->field_95c += dt;
    if (!(self->field_810 <= 0.0f))
        self->field_810 -= dt;
    if (self->base.base.driver[1] & DRIVERF_HUMAN) {
        static s32 s_unused1 = -1;      /* 0x004a70e0, guarded */

        (void)s_unused1;
        QuadzillaVehicle_PlayerInput(self, dt);
    } else if (self->wreckState != 0 || (!(self->base.base.driver[1] & DRIVERF_02) &&
               *(s32 *)((u8 *)self->base.base.racers + 0x60) != 3)) {
        self->steer = 0.0f;
        self->lean = 0.0f;
        self->brake = 0.0f;
        self->gas = 1.0f;
    }
    {
        static s32 s_unused2 = -1;      /* 0x004a70e8, guarded */

        (void)s_unused2;
        QuadzillaVehicle_Drive(self, dt);
    }
    {
        static s32 s_unused3 = -1;      /* 0x004a70f0, guarded */

        (void)s_unused3;
        AnimatedQuadVehicle_Tick(&self->base, dt);
    }
    SoultreeObject_GetPositionIn(self->base.base.model, NULL, &self->pos);
    SoultreeObject_GetAxesIn(self->base.base.model, NULL, &self->dir, &self->up);
    if (self->field_9d8 != 0) {
        if ((self->field_9d8 & 1) && self->engineSound != NULL) {
            QuadzillaEngineSoundEmitter_SetMotion((QuadzillaEngineSoundEmitter *)self->engineSound);
            QuadzillaEngineSoundEmitter_Restart((QuadzillaEngineSoundEmitter *)self->engineSound);
        }
        self->field_9d8 = 0;
    }
    QuadzillaRacers_NearestAhead((QuadzillaRacers *)EV_PTR(GAME()->event, 0x40), self,
                                 &self->ahead, &self->aheadDistance, &self->dir);
    CollisionObject_Update(self->bodyColl);

    /* out of bounds: launched back toward the middle of the level */
    {
        static s32 s_unused4 = -1;      /* 0x004a70f8, guarded */

        (void)s_unused4;
    }
    if (self->launched != 0) {
        self->launchTime += dt;
        if (!(self->launchTime <= 1.0f) && QS_S32(QS_VEGETATION) != 0) {
            BIT_OF(self->aoRay->collFlags, 0, 0) = 0;
            BIT_OF(RIDER_COLL(self->rider)->collFlags, 0, 0) = 0;
        }
    } else if (self->wreckState == 0) {
        k = (*(s32 *)((u8 *)self->scene + 0x658) != 0 || QS_S32(QS_EVENT_TYPE) == EVENT_TRAINING)
                ? -1000.0f : 110.0f;
        if (QuadzillaScene_IsOffTerrain((struct QuadzillaScene *)self->scene, k, &self->pos)) {
            u8 *level = (u8 *)SCENE_PTR(self->scene, 0x3a4);
            float cx = 128.0f * *(float *)(level + 0x520) * *(float *)(level + 0x528);
            float cz = 128.0f * *(float *)(level + 0x524) * *(float *)(level + 0x52c);

            d = Vec4Diff(Vec4Make(cx, self->pos.y, cz, 1.0f),
                         self->pos);
            {
                float len2 = d.x * d.x + d.y * d.y + d.z * d.z;
                if (len2 == 0.0f) {
                    d = s_origin;
                } else {
                    float inv = QV_RSqrtF(1.0f, len2);
                    d.x *= inv;
                    d.y *= inv;
                    d.z *= inv;
                }
            }
            /* up 125 ft and 950 ft across: twice the rise's time */
            t = QV_SqrtF(7.763975f);
            T = 2.0f * t;
            h = 950.0f / T;
            self->base.base.body->velocity = Vec4Sum(Vec4Scaled(d, h),
                                                     Vec4Make(0.0f, 125.0f / T + 16.1f * T, 0.0f, 1.0f));
            self->base.base.body->maxSpeed2 = 125000.0f;
            RIDER_BODY(self->rider)->maxSpeed2 = 125000.0f;
            r = 0.4f * (4.656613e-10f * (float)rand());
            self->base.base.body->spin = Vec4Make(0.5f * (4.656613e-10f * (float)rand()), r, 0.02f, 1.0f);
            BIT_OF(self->aoRay->collFlags, 0, 0) = 1;
            BIT_OF(RIDER_COLL(self->rider)->collFlags, 0, 0) = 1;
            self->launchTime = 0.0f;
            SoultreeObject_SetPosition(self->base.base.body->model, &self->pos);
            self->launched = 1;
            if (self->base.base.driver != NULL)
                ((s64 *)self->base.base.driver)[1] &= ~DRIVERF_80000;
            QuadzillaVehicle_Wreck(self, 5);
            rumble = 200;
        }
    }

    /* the water: the dirt washed off, the drowning countdown and its
       warning; out of it the dirt picked up from the surface */
    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
    if (self->pos.y < self->waterLevel - 3.0f) {
        self->dirtTime = 0.0f;
        self->dirt = (self->dirt - 2) > 0 ? (self->dirt - 2) : 0;
        if (self->wreckState == 0) {
            overlays = EVENT_OVERLAYS(GAME()->event);
            self->respawnTime -= dt;
            if ((!QS_U8(QS_NETWORK) || !(self->base.base.driver[1] & 1)) &&
                (!QS_U8(QS_NETWORK) || *(s32 *)((u8 *)GAME()->network + 0x7f08) == 0) &&
                (self->base.base.driver[1] & DRIVERF_HUMAN) &&
                OVERLAY_PTR(overlays, 0x88, player) != NULL &&
                (o = OVERLAY_PTR(overlays, 0x260, DRIVER_PLAYER(self->base.base.driver))) != NULL) {
                VIRTUAL_CALL_AT(0x2c, ((2) * 4), void (*)(void *, s32))(o, 0);
                {
                    float t_ = -1.0f;

                    QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)OVERLAY_PTR(overlays, 0x88, player), 0, t_);
                }
            }
        }
    } else {
        if (!(self->speed <= 10.0f)) {
            if (self->base.base.tires[2]->surface >= 0 && self->base.base.tires[2]->surface < 8) {
                self->dirtTime += dt;
                if (!(self->dirtTime <= SCENE_DIRT_TIME(self->scene, self->base.base.tires[2]->surface))) {
                    s32 v = self->dirt + SCENE_DIRT_ADD(self->scene, self->base.base.tires[2]->surface);

                    v = v < 0xff ? v : 0xff;
                    self->dirt = v > 0 ? v : 0;
                    self->dirtTime = 0.0f;
                }
            }
        }
        self->respawnTime = 5.0f;
        {
            void *ov = EVENT_OVERLAYS(GAME()->event);

            if (self->base.base.driver[1] & DRIVERF_HUMAN) {
                if (OVERLAY_PTR(ov, 0x88, player) != NULL)
                    QuadzillaSignageOverlay_HideMessage(OVERLAY_PTR(ov, 0x88, player), 0);
            }
        }
    }

    /* the tires on the ground: all, any, and all with +0x274 */
    {
        static s32 s_unused5 = -1;      /* 0x004a7100, guarded */

        (void)s_unused5;
    }
    self->wasOnGround = self->onGround;
    self->allOnGround = 1;
    self->onGround = 0;
    self->field_910 = 1;
    for (i = 0; i < 4; i++) {
        if (self->base.base.tires[i]->onGround)
            self->onGround = 1;
        else
            self->allOnGround = 0;
        if (self->base.base.tires[i]->onTerrain == 0)
            self->field_910 = 0;
    }

    /* the g force felt (the peak acceleration / 32.2, plus 1 g up, in the
       body's frame; smoothed), the peak force in the body's frame */
    {
        static s32 s_unused6 = -1;      /* 0x004a7108, guarded */

        (void)s_unused6;
    }
    {
        Vec4 a, g;

        a = Vec4Scaled(self->base.base.peakAccel, 0.031f);
        a.y += 1.0f;
        g = QV_DirToLocal(self->base.base.body->model, &a);
        {
            float kk = 0.9f;

            self->field_700 = Vec4Sum(Vec4Scaled(self->field_700, 1.0f - kk), Vec4Scaled(g, kk));
        }
        g = QV_DirToLocal(self->base.base.body->model, &a);
        self->field_710 = QV_DirToLocal(self->base.base.body->model, &self->base.base.peakForce);
        fade = QV_SqrtF2(self->field_710.x * self->field_710.x + self->field_710.y * self->field_710.y +
                     self->field_710.z * self->field_710.z);
    }
    QuadzillaVehicle_CheckWreck(self, dt);

    /* the wheelie: the front up and the rear down at more than 25 degrees
       for a second */
    if (self->base.base.tires[0]->onGround || self->base.base.tires[1]->onGround) {
        if (self->wheelieScored != 0) {
            if (self->wheelieGrace <= 0.0f)
                QuadzillaVehicle_EndWheelie(self);
            else
                self->wheelieGrace -= dt;
        } else {
            self->inWheelie = 0;
        }
    } else if (self->wheelieGrace == 0.5f && self->base.base.tires[2]->onGround &&
               self->base.base.tires[3]->onGround &&
               !(self->base.base.body->angles.x <= 0.43633226f) &&
               *(s32 *)((u8 *)GAME()->event + 0x13c) == 0) {
        if (self->inWheelie == 0) {
            self->wheelieScore = 1.0f;
            self->inWheelie = 1;
        }
        if (!(self->wheelieTime <= 1.0f) && *(s32 *)((u8 *)GAME()->settings + 0x1878) != 0) {
            self->wheelieScored = 1;
            self->wheelieScore += 50.0f * dt;
            self->wheelieThisFrame = 1;
            o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x50,
                            QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver));
            if (o != NULL)
                QuadzillaStuntText_ShowTrick((QuadzillaStuntText *)o, "Wheelie");
        }
        self->wheelieTime += dt;
    }
    self->speed = self->base.base.tires[0]->spinRate * self->base.base.tires[0]->radius;

    /* the object both tires of a side are on */
    if (BIT_OF(self->base.base.tireColls[0]->base.collFlags, 0, 5) &&
        BIT_OF(self->base.base.tireColls[2]->base.collFlags, 0, 5) &&
        self->base.base.tireColls[0]->hitObject == self->base.base.tireColls[2]->hitObject) {
        self->leftOn = self->base.base.tireColls[0]->hitObject;
        self->field_9a0 = 0.25f;
    } else if (!(self->field_9a0 <= 0.0f)) {
        self->field_9a0 -= dt;
    } else {
        self->field_9a0 = 0.0f;
        self->leftOn = 0;
    }
    if (self->base.base.tires[0]->onGround)
        if (self->pos.y < self->waterLevel - 0.5f)
            self->field_994 = 8;
        else
            self->field_994 = self->base.base.tires[0]->surface;
    else
        self->field_994 = -1;
    if (BIT_OF(self->base.base.tireColls[1]->base.collFlags, 0, 5) &&
        BIT_OF(self->base.base.tireColls[3]->base.collFlags, 0, 5) &&
        self->base.base.tireColls[1]->hitObject == self->base.base.tireColls[3]->hitObject) {
        self->rightOn = self->base.base.tireColls[1]->hitObject;
        self->field_9a4 = 0.25f;
    } else if (!(self->field_9a4 <= 0.0f)) {
        self->field_9a4 -= dt;
    } else {
        self->field_9a4 = 0.0f;
        self->rightOn = 0;
    }
    if (self->base.base.tires[1]->onGround)
        if (self->pos.y < self->waterLevel - 0.5f)
            self->field_99c = 8;
        else
            self->field_99c = self->base.base.tires[1]->surface;
    else
        self->field_99c = -1;
    for (i = 0; i < 4; i++)
        SoultreeObject_GetPosition(self->base.base.tires[i]->node,
                                   &self->field_7b0[i]);

    /* the wreck: wrecking, then wrecked (the rider at rest a while) */
    if (self->wreckState != 0) {
        if (self->wreckState == 1) {
            self->wreckTime += dt;
            if (!(self->wreckTime <= self->wreckDuration - 1.0f)) {
                self->wreckState = 2;
                self->wreckTime = 0.0f;
            }
        } else {
            if (self->wreckTime != 0.0f)
                self->wreckTime += dt;
            else if (RIDER_WRECK(self->rider)->touching != 0)
                self->wreckTime += dt;
            if (!(self->wreckTime <= self->wreckDuration))
                QuadzillaVehicle_EndWreck(self, 1, 1);
        }
    }
    if (QS_U8(QS_NETWORK))
        QuadzillaNetwork_SendQuad((QuadzillaNetwork *)GAME()->network, self, dt);
    FTOI_STORE(self->base.field_658, self->base.base.engine->throttle);
    self->base.time = FABSF(self->speed);
    if (self->base.base.engine->field_4c == 0.0f)
        self->base.field_658 = 0;
    {
        float inv = dt > 0.0f ? 1.0f / dt : 0.0f;

        (void)inv;                      /* (not used) */
    }
    self->velocity = self->base.base.body->velocity;
    self->bodySpeed = self->base.base.body->speed;

    /* the water's level and the ground under the quad */
    {
        Vec4 p;

        p = self->pos;
        if (SCENE_PTR(self->scene, SCENE_WATER) != NULL) {
            Water_GetHeight((struct Water *)SCENE_PTR(self->scene, SCENE_WATER), &p, NULL, 0);
            self->waterLevel = p.y;
        }
        Terrain_GetGround(self->base.base.terrain, &p, &self->groundNormal, 0, NULL);
        self->groundHeight = p.y;
        if (self->pos.y - p.y > 2.0f)
            self->airborne = 1;
        else
            self->airborne = 0;
    }
    if (self->onGround == 0 && self->wasOnGround != 0) {
        self->takeoffVelocity = self->velocity;
        self->takeoffPos = self->pos;
    }

    /* the speed along the ground, signed by the model's heading */
    {
        Vec4 lv;
        VU0_SET_DEFAULT(&lv);
        const Vec4 *m = (const Vec4 *)((u8 *)self->base.base.model + 0xc0);
        float sign, n;

        QV_ToFrame(&lv, m, &self->velocity);
        if (self->airborne == 0) {
            if (lv.z < 0.0f)
                sign = -1.0f;
            else
                sign = 1.0f;
            n = QV_LenSq(*(const V4 *)&self->velocity - *(const V4 *)&self->groundNormal * VU0_DOT3(&self->velocity, &self->groundNormal));
            self->groundSpeed = sign * (n == 0.0f ? 0.0f : 1.0f / (QV_RSqrtF2(1.0f, n)));
        } else {
            self->groundSpeed = 0.0f;
        }
    }
    AnimatedQuadVehicle_AnimateQuad(&self->base);

    /* the rider's crouch: field_830 rises with the body's upward kicks and
       settles back to 0.2; the rider follows (clamped to 1) at 6 a second */
    {
        Vec4 lv;
        float dv;

        {
            self->crouch += FMIN(FMAX(0.5f * (0.2f - RIDER_CROUCH(self->rider)), -2.25f * dt), 2.25f * dt);
        }
        lv = QV_DirToLocal(self->base.base.body->model, &self->base.base.body->localVelocity);
        dv = lv.y - self->lastVerticalSpeed;
        self->lastVerticalSpeed = dv;
        if (!(dv <= 0.0f)) {
            float dk = dv / 38.0f;

            self->crouch = self->crouch + dk;
            self->crouch = FMIN(self->crouch, 1.5f);
        } else if (self->crouch <= 0.25f) {
            self->crouch += 0.15f * dv;
            self->crouch = FMAX(self->crouch, 0.0f);
        }
        RIDER_CROUCH(self->rider) += FMIN(FMAX(0.5f * (FMIN(self->crouch, 1.0f) - RIDER_CROUCH(self->rider)), -6.0f * dt),
                                          6.0f * dt);
        self->lastVerticalSpeed = lv.y;
    }

    /* the marker lights over the next gate */
    if (self->markers != NULL && *(void **)((u8 *)self->base.base.driver + 0xb0) != NULL) {
        Vec4 down, p;

        down = Vec4Make(-s_axisY.x, -s_axisY.y, -s_axisY.z, 1.0f);
        p = *(Vec4 *)((u8 *)*(void **)((u8 *)self->base.base.driver + 0xb0) + 0x40);
        p.y += 42.0f;
        MarkerLights_SetTarget(self->markers, &p, &down);
        SoultreeObject_UpdateSearch((SoultreeNode *)self->markers);
    }
    QuadzillaVehicle_UpdateTrack(self, 0, 2);
    QuadzillaVehicle_UpdateTrack(self, 1, 3);
    AnimatedQuadVehicle_UpdateEffects(&self->base);
    QuadzillaVehicle_UpdateRider(self);

    /* the arrow: at "it" in tag, else at the driver's next gate */
    if (self->arrow != NULL && !BIT_OF(*(u8 *)self->arrow, 3, 2) &&
        self->base.base.driver != NULL) {
        if (QS_S32(QS_EVENT_TYPE) == EVENT_TAG) {
            SoultreeObject_GetPosition(*(SoultreeNode **)((u8 *)*(void **)((u8 *)*(void **)(
                                           (u8 *)GAME()->event + 0x1c0) + 0xe0) + 0x264),
                                       &((HeadingArrow *)self->arrow)->dir);
            QV_SubFrom(&((HeadingArrow *)self->arrow)->dir, &self->pos);
        } else {
            ((HeadingArrow *)self->arrow)->dir = *(Vec4 *)((u8 *)self->base.base.driver + 0x1a0);
        }
    }

    /* the player's pad rumbles with a hard landing or a hit */
    if (rumble <= 0) {
        float delta = *(float *)((u8 *)self->base.base.tires[0] + 0x23c) - self->field_924;

        if (!(delta <= 0.2f) || !(fade <= 0.1f)) {
            float m = QV_FMax(fade / 60.0f, 0.0f);
            float kk = QV_FMax(m, delta / *(float *)((u8 *)self->base.base.tires[0] + 0x1bc));

            FTOI_STORE_VF(rumble, 255.0f * kk);
            rumble = rumble > 125 ? rumble : 125;   /* (at least 125) */
        } else {
            rumble = 0;
        }
    }
    if (rumble > 0 && (self->base.base.driver[1] & DRIVERF_HUMAN)) {
        PSXInputDevice *pad;

        if (QS_U8(QS_NETWORK)) {
            if (QS_U8(QS_VIBRATION)) {
                pad = GAME()->base.base.control->base.devices[0];
                VIRTUAL_CALL(pad, vptr, INDEV_SLOT_START_MOTOR, void (*)(PSXInputDevice *, s32, s32, float))(
                    pad, 0, rumble, 0.2f);
            }
        } else {
            n = DRIVER_PLAYER(self->base.base.driver);
            for (i = 0; i < 4 && n != 0; i++) {
                if (GAME()->settings->padUsed[i])
                    n--;
            }
            if (GAME()->settings->vibration[i]) {
                pad = GAME()->base.base.control->base.devices[DRIVER_PLAYER(self->base.base.driver)];
                VIRTUAL_CALL(pad, vptr, INDEV_SLOT_START_MOTOR, void (*)(PSXInputDevice *, s32, s32, float))(
                    pad, 0, rumble, 0.2f);
            }
        }
    }
    self->field_924 = self->base.base.tires[0]->compression;
    return 1;
}

/* 0x001e70e0 (252 B) the wheelie ended: once it scored, its points to the
   driver (the event told), the player's "Wheelie" overlay closed */
void QuadzillaVehicle_EndWheelie(QuadzillaVehicle *self)
{
    GameObject *event;
    void *o;
    s32 player;

    if (self->inWheelie != 0 && self->wheelieScored != 0) {
        *(float *)((u8 *)self->base.base.driver + DRIVER_SCORE) += self->wheelieScore;
        event = GAME()->event;
        VIRTUAL_CALL(event, vptr, EVENT_SLOT_SCORED, void (*)(GameObject *, u64 *))(
            event, self->base.base.driver);
        player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
        if (self->base.base.driver[1] & DRIVERF_HUMAN) {
            o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x50, player);
            if (o != NULL) {
                if (((GameObject *)o)->flags & GOFLAG_ACTIVE)
                    QuadzillaStuntText_EndTrick(o, 1, 1);
                else
                    QuadzillaStuntText_ClearTrick(o);
            }
        }
    }
    self->inWheelie = 0;
    self->wheelieTime = 0.0f;
    self->wheelieScored = 0;
    self->wheelieGrace = 0.5f;
}

/* sqrt (inlined) */
static inline float QVT_Sqrt(float x)
{
    return SQRTF(x);
}

/* |v| (x, y, z) (inlined) */
static inline float QVT_Length(const Vec4 &v)
{
    return QVT_Sqrt((v.x * v.x + v.y * v.y) + v.z * v.z);
}

/* 0x001e71e0 (764 B) the tire tracks of tire on track: on a surface that
   marks, as wide as the speed says (2.5 .. 10), faded in over its first
   3 ft; off it, faded out over the width; broken in the air */
void QuadzillaVehicle_UpdateTrack(QuadzillaVehicle *self, s32 track, s32 tire)
{
    Vec4 at, normal;
    Vec4 d1, d2;
    float alpha, w;
    float dist, unused1, unused2, unused3;      /* four locals nothing reads: the count of objects
                                                   decides which of the call's two constants is
                                                   loaded first (1.0 in a0, then 0.75 in v0) */
    s32 marks;

    if (self->tracks[track] != NULL) {
        if (self->base.base.tires[tire]->onGround && *(s32 *)((u8 *)self->base.base.tires[tire] + 0x274) != 0) {
            alpha = 1.0f;
            marks = 0;
            if (SCENE_TRACKS(self->scene, self->base.base.tires[tire]->surface) != 0) {
                marks = 1;
                w = self->base.time / 10.0f;
                w = FMIN(w, 10.0f);
                self->trackWidth[track] = FMAX(2.5f, w);
                self->trackLeft[track] = self->trackWidth[track];
                if (!(self->trackFadeLeft[track] <= 0.0f)) {
                    alpha = (self->trackFade[track] - self->trackFadeLeft[track]) / self->trackFade[track];
                    VEC4_SET(&d1, self->pos.x - self->lastPos.x, self->pos.y - self->lastPos.y, self->pos.z - self->lastPos.z, 1.0f);
                    self->trackFadeLeft[track] = FMAX(self->trackFadeLeft[track] - QVT_Length(d1), 0.0f);
                }
            } else {
                VEC4_SET(&d2, self->pos.x - self->lastPos.x, self->pos.y - self->lastPos.y, self->pos.z - self->lastPos.z, alpha);
                self->trackLeft[track] = FMAX(self->trackLeft[track] - QVT_Length(d2), 0.0f);
                alpha = self->trackLeft[track] / self->trackWidth[track];
            }
            if (marks || !(self->trackLeft[track] <= 0.0f)) {
                Vec4_Default(&at);
                Vec4_Default(&normal);
                {
                    TireModel *tm = self->base.base.tires[tire];

                    const Vec4 &c = tm->contact;        /* (through a reference: the copy is stored
                                                           straight into the frame) */

                    at = c;
                    normal = self->base.base.tires[tire]->groundNormal;
                    at.y += 0.01f;
                    TireTrack_AddPoint(self->tracks[track], &at, &normal, tm, 0.75f, 1.0f, alpha);
                }
            } else {
                TireTrack_Break(self->tracks[track]);
                self->trackFade[track] = 3.0f;
                self->trackFadeLeft[track] = 3.0f;
            }
        } else {
            TireTrack_Break(self->tracks[track]);
            self->trackFade[track] = 3.0f;
            self->trackFadeLeft[track] = 3.0f;
        }
    }
}

/* 0x001e74e0 (276 B) the rider's frame (QuadzillaRacers calls it): with
   the physics off or remote, the wreck pose or the riding one; else the
   ragdoll and the rider ticked (not for a networked player's pending
   quad) */
void QuadzillaVehicle_TickRider(QuadzillaVehicle *self, float dt)
{
    Wrecker *wrecker;
    s32 saved;

    if ((self->base.base.driver[1] & DRIVERF_10) || (self->base.base.driver[1] & DRIVERF_REMOTE)) {
        if (self->wreckState != 0) {
            wrecker = RIDER_WRECK(self->rider);
            if (wrecker->state == WRECKER_OFF) {
                saved = wrecker->motion;
                Wrecker_Separate(wrecker, 5, 0);
                RIDER_WRECK(self->rider)->motion = saved;
                QuadzillaRider_LetGo(self->rider);
            }
            Wrecker_Tick(RIDER_WRECK(self->rider), dt);
            return;
        } else {
            Wrecker_Stop(RIDER_WRECK(self->rider));
            QuadzillaRider_UpdatePose(self->rider, dt);
        }
        return;
    }
    if (QS_U8(QS_NETWORK) && (self->base.base.driver[1] & DRIVERF_HUMAN) &&
        *(s32 *)((u8 *)GAME()->network + 0x7f08) != 0)
        return;
    Wrecker_Tick(RIDER_WRECK(self->rider), dt);
    QuadzillaRider_Tick((struct QuadzillaRider *)self->rider, dt);
}

/* 0x001e7600 (236 B) the rider's model onto the quad's body (unless the
   rider is down): its frame, then its offset in it */
void QuadzillaVehicle_UpdateRider(QuadzillaVehicle *self)
{
    Vec4 m[4], off;
    Vec4 *pos;

    SoultreeObject_UpdateSearch(self->base.base.model);
    if (self->wreckState == 0 ||
        RIDER_WRECK(self->rider)->state == 1) {
        SoultreeObject_GetMatrixIn(self->base.base.body->model, NULL, m);
        SoultreeObject_SetMatrix(RIDER_NODE(self->rider), NULL, m);
        pos = (Vec4 *)((u8 *)self->rider + 0x290);
        SoultreeObject_GetPositionIn(RIDER_NODE(self->rider), NULL, pos);
        SoultreeObject_DirToWorld(&off, RIDER_NODE(self->rider),
                                  (Vec4 *)((u8 *)self->rider + RIDER_OFFSET));
        pos = (Vec4 *)((u8 *)self->rider + 0x290);
        pos->x += off.x;
        pos->y += off.y;
        pos->z += off.z;
        SoultreeObject_SetPosition(RIDER_NODE(self->rider), (Vec4 *)((u8 *)self->rider + 0x290));
    }
    SoultreeObject_UpdateSearch(RIDER_NODE(self->rider));
}

/* 0x001e76f0 (584 B) a player's controls (unless locked): the steering
   axis or the pad's left and right, the lean from up and down, the gas
   and the brake buttons; online, nothing while a menu is up */
void QuadzillaVehicle_PlayerInput(QuadzillaVehicle *self, float dt)
{
    s32 player;

    if (self->inputLocked == 0) {
        if (QS_U8(QS_NETWORK)) {
            if (MENU_UP(OVERLAY_PTR((EVENT_OVERLAYS(GAME()->event)), 0xe8, 0)) || MENU_UP(OVERLAY_PTR((EVENT_OVERLAYS(GAME()->event)), 0xf8, 0)) ||
                MENU_UP(OVERLAY_PTR((EVENT_OVERLAYS(GAME()->event)), 0xfc, 0))) {
                self->brake = 0.0f;
                self->gas = 0.0f;
                self->lean = 0.0f;
                self->steer = 0.0f;
                self->inputBlocked = 1;
                return;
            }
        }
        self->steer = self->steerAxis->value;
        player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
        if (CTRL_HELD(GAME_CTRL(), ACTION_LEFT, player))
            self->steer = -1.0f;
        else if (CTRL_HELD(GAME_CTRL(), ACTION_RIGHT, player))
            self->steer = 1.0f;
        if (CTRL_HELD(GAME_CTRL(), ACTION_UP, player))
            self->lean = -1.0f;
        else if (CTRL_HELD(GAME_CTRL(), ACTION_DOWN, player))
            self->lean = 1.0f;
        self->gas = (float)CTRL_PRESSED(GAME_CTRL(), ACTION_GAS, player);
        self->brake = (float)CTRL_PRESSED(GAME_CTRL(), ACTION_BRAKE, player);
    }
}

/* all four tires' brakes (as fabs of it) (inlined) */
/* the airborne control's virtual call; the parameters are in reverse so
   that the arguments load first to last (inlined) */
static inline void AirControl_ControlR(float rate, float lean, s32 stunt, s32 ground, float steer,
                                       AirborneControlModel *a)
{
    VIRTUAL_CALL(a, base.vptr, (
        AIR_SLOT_CONTROL), void (*)(AirborneControlModel *, float, s32, s32, float, float))(
        a, steer, ground, stunt, lean, rate);
}

/* the same with the model first: the call before the start loads the model
   after its constants (inlined) */
static inline void AirControl_ControlM(AirborneControlModel *a, float rate, float lean, s32 stunt,
                                       s32 ground, float steer)
{
    VIRTUAL_CALL(a, base.vptr, (
        AIR_SLOT_CONTROL), void (*)(AirborneControlModel *, float, s32, s32, float, float))(
        a, steer, ground, stunt, lean, rate);
}

/* a tire's brake (as fabs of it) (inlined) */
static inline void TireModel_Brake(TireModel *tire, float brake)
{
    tire->brake = FABSF(brake);
}

static inline void QuadzillaVehicle_SetBrakes(QuadzillaVehicle *self, float brake)
{
    TireModel_Brake(self->base.base.tires[0], brake);
    TireModel_Brake(self->base.base.tires[1], brake);
    TireModel_Brake(self->base.base.tires[2], brake);
    TireModel_Brake(self->base.base.tires[3], brake);
}

/* the steering's scale at the body's forward speed: from SteerScale1 at
   SteerSpeed1 to SteerScale2 at SteerSpeed2, held between them (inlined,
   twice) */
/* a value ramped from a at t0 to b at t1, held between them; 0 when
   t1 == t0 (inlined) */
static inline float Ramp(float t, float t0, float t1, float a, float b)
{
    float v;

    if (!(t1 == t0)) {
        v = a + ((t - t0) * (b - a)) / (t1 - t0);
        if (!(b <= a)) {
            if (!(v <= b))
                v = b;
            else if (v < a)
                v = a;
        } else {
            if (v < b)
                v = b;
            else if (!(v <= a))
                v = a;
        }
        return v;
    }
    return 0.0f;
}

#define QuadzillaVehicle_SteerScale(self) \
    Ramp(FABSF((self)->base.base.body->localVelocity.z), (self)->base.base.steerSpeed1, \
         (self)->base.base.steerSpeed2, (self)->base.base.steerScale1, (self)->base.base.steerScale2)

/* the centre of mass shifted by the stick: sideways at speed, back and
   forth always (inlined, twice) */
static inline void QuadzillaVehicle_ShiftCofG(QuadzillaVehicle *self)
{
    PhysicsRigidBody *body = self->base.base.body;

    if (!(self->base.base.body->localVelocity.z <= RIDER_FLOAT(self->rider, 0x3d0)))
        body->centreOfMass.x = self->base.base.cofG.x + self->stickX * self->base.base.cofGRange.x;
    else
        body->centreOfMass.x = 0.0f;
    self->base.base.body->centreOfMass.y = self->base.base.cofG.y;
    self->base.base.body->centreOfMass.z =
        self->base.base.cofG.z + -self->stickY * self->base.base.cofGRange.z;
}

/* 0x001e7940 (3028 B) the controls to the quad: the steering's dead zone
   (wider with the lean), the stick's rates (the stunt rates in the air in
   a stunt); before the start the engine revved against the brakes; wrecked
   or the rider's hands off, no drive and the steering back to straight;
   riding, the gas (both pedals at a crawl: reverse), the brakes, the air
   control, the steering scaled by the speed, the centre of mass shifted */
void QuadzillaVehicle_Drive(QuadzillaVehicle *self, float dt)
{
    s32 stunt;
    float xRate, yRate, dz, d, angle;

    stunt = *(s32 *)((u8 *)self->rider + 0x404) == 4;
    if (self->onGround != 0 || !stunt) {
        xRate = self->base.base.xRate * dt;
        yRate = self->base.base.yRate * dt;
    } else {
        xRate = self->base.base.stuntXRate * dt;
        yRate = self->base.base.stuntYRate * dt;
    }
    dz = FABSF(self->base.base.xDeadZone * self->lean);
    if (!(dz <= 0.0f)) {
        if (FABSF(self->steer) >= dz)
            self->steer = (float)(self->steer < 0.0f ? -1 : 1) * (FABSF(self->steer) - dz) /
                          (1.0f - dz);
        else
            self->steer = 0.0f;
    }
    self->stickX += FMIN(FMAX(self->steer - self->stickX, -xRate), xRate);
    self->stickY += FMIN(FMAX(self->lean - self->stickY, -yRate), yRate);

    if (!(self->base.base.driver[1] & DRIVERF_02) &&
        !(*(s32 *)((u8 *)self->base.base.racers + 0x60) == 3 &&
          (*(u32 *)((u8 *)self->base.base.racers + 0x5c) & 1))) {
        /* before the start */
        self->base.base.engine->field_4c = 0.0f;
        *(s32 *)((u8 *)self->rider + 0x4d8) = 1;
        if (self->useGasAxis != 0 && self->gasAxis != NULL) {
            float g = self->gasAxis->value;

            if (g > 0.2f)
                self->base.base.engine->throttle = g;
            else
                self->base.base.engine->throttle = 0.0f;
        } else if (self->gas) {
            self->base.base.engine->throttle = 1.0f;
        } else {
            self->base.base.engine->throttle = 0.0f;
        }
        QuadzillaVehicle_SetBrakes(self, 1.0f);
        angle = QuadzillaVehicle_SteerScale(self);
        self->base.base.steerAngle = 0.01745329f * (30.0f * self->stickX);
        self->base.base.steer = self->base.base.steerAngle * angle;
        QuadzillaVehicle_ShiftCofG(self);
        AirControl_ControlM(self->base.base.airControl, 0.0f, 0.0f, 0, 1, 0.0f);
    } else if (self->wreckState != 0) {
        /* wrecked: no drive, the steering back to straight */
        self->base.base.engine->field_4c = 1.0f;
        self->base.base.engine->throttle = 0.0f;
        QuadzillaVehicle_SetBrakes(self, 0.0f);
        AIR_CONTROL(self->base.base.airControl, 0.0f, 1, 0, 0.0f, 0.0f);
        self->base.base.body->centreOfMass.z = 0.0f;
        self->base.base.body->centreOfMass.x = 0.0f;
        self->base.base.steer += FMAX(FMIN(-self->base.base.steer, xRate), -xRate);
        self->base.base.steerAngle += FMAX(FMIN(-self->base.base.steerAngle, xRate), -xRate);
    } else if (*(s32 *)((u8 *)self->rider + 0x40c) != 0xff) {
        /* the rider's hands off the bars */
        self->base.base.engine->field_4c = 1.0f;
        self->base.base.engine->throttle = 0.0f;
        if (self->brake)
            QuadzillaVehicle_SetBrakes(self, 1.0f);
        else
            QuadzillaVehicle_SetBrakes(self, 0.0f);
        AIR_CONTROL(self->base.base.airControl, 0.0f, 1, 0, 0.0f, 0.0f);
        self->base.base.body->centreOfMass.z = 0.0f;
        self->base.base.body->centreOfMass.x = 0.0f;
        self->base.base.steer += FMAX(FMIN(-self->base.base.steer, xRate), -xRate);
    } else {
        /* riding */
        self->base.base.engine->field_4c = 1.0f;
        if (!(!self->gas || (self->inputBlocked != 0 && self->onGround != 0)))
            self->base.base.engine->throttle = 1.0f;
        else
            self->base.base.engine->throttle = 0.0f;
        if (self->brake && self->gas && self->base.base.engine->field_4c != 0.0f &&
            self->base.base.arcade->rearVelocity.z < RIDER_FLOAT(self->rider, 0x3d0)) {
            self->base.base.engine->field_4c = -1.0f;           /* reverse */
            self->base.base.engine->throttle = 1.0f;
            QuadzillaVehicle_SetBrakes(self, 0.0f);
        } else if (self->brake) {
            QuadzillaVehicle_SetBrakes(self, 1.0f);
        } else {
            QuadzillaVehicle_SetBrakes(self, 0.0f);
        }
        if (self->inputBlocked != 0 && self->onGround != 0)
            QuadzillaVehicle_SetBrakes(self, 1.0f);
        AIR_CONTROL(self->base.base.airControl, self->steer, self->onGround, stunt, self->lean,
                    self->leanRate);
        self->leanRate = 0.0f;
        if (stunt)
            self->base.base.steerAngle *= 0.8f;
        else
            self->base.base.steerAngle = 0.01745329f * (30.0f * self->stickX);
        angle = QuadzillaVehicle_SteerScale(self);
        self->base.base.steer = 0.01745329f * (30.0f * self->stickX) * angle;
        QuadzillaVehicle_ShiftCofG(self);
    }
    if (*(float *)((u8 *)self->base.base.engine + 0x50) != self->base.base.engine->field_4c)
        *(s32 *)((u8 *)self->rider + 0x4d4) = 1;
}

/* 0x001e8520 (368 B) vtable slot 23: a player's pad event - in a single
   player race underway, both reset buttons pressed together respawn the
   quad (not in training); otherwise the base's */
int QuadzillaVehicle_KeyDown(QuadzillaVehicle *self, ControlEvent *ev, s32 b)
{
    s32 player;

    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
    if (self->base.base.driver[1] & (DRIVERF_REMOTE | DRIVERF_10 | DRIVERF_08))
        return GameObject_KeyDown(&self->base.base.base, (s32)ev, b);
    if (ev->device == player && QS_S32(QS_MODE) == 1 &&
        CTRL_PRESSED(GAME_CTRL(), ACTION_RESET1, player) &&
        CTRL_PRESSED(GAME_CTRL(), ACTION_RESET2, player) &&
        (*(u32 *)((u8 *)EV_PTR(GAME()->event, 0x30) + 0x5c) & 1) && self->launched == 0 &&
        GAME()->base.base.paused == 0 && QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING) {
        QuadzillaVehicle_Respawn(self, RESETF_CLEAR | RESETF_SEARCH);
        return 1;
    }
    return GameObject_KeyDown(&self->base.base.base, (s32)ev, b);
}

/* 0x001e8690 (912 B) the wreck checks of a riding quad: the peak force in
   the body's frame past the .phy's limits (the vertical one 1.25 times in
   the enduros and objectives) wrecks it that way, past the hard landing
   ones the rider winces; a high spring contact out of a ghost wrecks it
   by the heading; on the ground a bad landing of a stunt throws the
   rider; then the pitch and roll limits, on the ground or in the air */
void QuadzillaVehicle_CheckWreck(QuadzillaVehicle *self, float dt)
{
    static float s_unused = 4.0f;       /* 0x004a7110, guarded */
    float scale, fz, fx, fy;
    s32 t;

    (void)s_unused;
    scale = 1.0f;
    t = QS_S32(QS_EVENT_TYPE);
    if (!(t != EVENT_SHORT_ENDURO) || t == EVENT_LONG_ENDURO || t == EVENT_OBJECTIVE)
        scale = 1.25f;
    if (self->wreckState != 0)
        return;
    fz = self->field_710.z;
    if (!(fz <= WRECK_LIMIT(self).z)) {
        QuadzillaVehicle_Wreck(self, WRECK_BACK);
    } else if (fz < -WRECK_LIMIT(self).z) {
        QuadzillaVehicle_Wreck(self, WRECK_FRONT);
    } else if (!((fx = self->field_710.x) <= WRECK_LIMIT(self).x)) {
        QuadzillaVehicle_Wreck(self, WRECK_ROLL_POS);
    } else if (fx < -WRECK_LIMIT(self).x) {
        QuadzillaVehicle_Wreck(self, WRECK_ROLL_NEG);
    } else if (!((fy = self->field_710.y) <= WRECK_LIMIT(self).y * scale)) {
        QuadzillaVehicle_Wreck(self, WRECK_THROWN);
    } else if (fz < -HARD_LANDING(self).z) {
        QuadzillaRider_Wince(self->rider, 0);
    } else if (!(fy <= HARD_LANDING(self).y)) {
        QuadzillaRider_Wince(self->rider, 1);
    } else if (self->base.base.highContact != 0 && self->ghostTime <= 0.0f) {
        if (!(self->base.base.body->localVelocity.z <= 0.0f))
        QuadzillaVehicle_Wreck(self, WRECK_BACK);
    else
        QuadzillaVehicle_Wreck(self, WRECK_FRONT);
    }
    if (self->onGround != 0 &&
        (*(s32 *)((u8 *)self->rider + 0x4f0) != 0 || !QuadzillaRider_Seated(self->rider))) {
        QuadzillaVehicle_Wreck(self, WRECK_THROWN);
        return;
    }
    if (self->onGround != 0 || *(s32 *)((u8 *)self->base.base.body + 0x1cc) > 0) {
        if (!(self->base.base.body->angles.x <= self->base.base.pitchUpLimit))
            QuadzillaVehicle_Wreck(self, WRECK_BACK);
        else if (self->base.base.body->angles.x < -self->base.base.pitchDownLimit)
            QuadzillaVehicle_Wreck(self, WRECK_FRONT);
        else if (!(self->base.base.body->angles.z <= self->base.base.rollLimit))
            QuadzillaVehicle_Wreck(self, WRECK_ROLL_POS);
        else if (self->base.base.body->angles.z < -self->base.base.rollLimit)
            QuadzillaVehicle_Wreck(self, WRECK_ROLL_NEG);
    } else if (self->onGround == 0) {
        if (!(self->base.base.body->angles.x <= self->base.base.airPitchUpLimit))
            QuadzillaVehicle_Wreck(self, WRECK_BACK);
        else if (self->base.base.body->angles.x < -self->base.base.airPitchDownLimit)
            QuadzillaVehicle_Wreck(self, WRECK_FRONT);
        else if (!(self->base.base.body->angles.z <= self->base.base.airRollLimit))
            QuadzillaVehicle_Wreck(self, WRECK_ROLL_POS);
        else if (self->base.base.body->angles.z < -self->base.base.airRollLimit)
            QuadzillaVehicle_Wreck(self, WRECK_ROLL_NEG);
    }
}

/* 0x001e8a20 (740 B) the quad wrecked that way (when the settings let
   wrecks happen, or it was launched): the rider let go and thrown, a
   shout (a fall from 30 ft or more, else the impact's), the arm ray in
   place of the rear one, the wreck frictions and centre of mass, the
   player's overlays and the announcer told, the wheelie forgotten */
void QuadzillaVehicle_Wreck(QuadzillaVehicle *self, s32 kind)
{
    Vec4 p;
    void *o;
    s32 i, player;
    float m;

    if (!(*(s32 *)((u8 *)GAME()->settings + QS_WRECKS) == 0 && self->launched == 0)) {
        QuadzillaRider_LetGo(self->rider);
        self->wreckState = 1;
        self->wreckTime = 0.0f;
        Wrecker_Separate(RIDER_WRECK(self->rider), kind, 0);
        p = self->pos;
        Terrain_GetGround(self->base.base.terrain, &p, NULL, 0, NULL);
        if (!(self->pos.y - p.y < 30.0f) || self->launched != 0) {
            QuadzillaRiderSoundEmitter_Say((QuadzillaRiderSoundEmitter *)RIDER_PTR(self->rider, RIDER_VOICE), 4, 0.0f);
        } else {
            m = SQRTF((self->base.base.peakForce.x * self->base.base.peakForce.x +
                       self->base.base.peakForce.y * self->base.base.peakForce.y) +
                      self->base.base.peakForce.z * self->base.base.peakForce.z);
            if (!(m <= 0.0f))
                QuadzillaRiderSoundEmitter_Say((QuadzillaRiderSoundEmitter *)RIDER_PTR(self->rider, RIDER_VOICE), 3,
                                           SQRTF((self->field_710.x * self->field_710.x + self->field_710.y * self->field_710.y) +
                                                 self->field_710.z * self->field_710.z));
        }
        self->base.base.detection->coll = self->aoRay;
        GO_VCALL0(&self->arRay->node, GO_SLOT_DEACTIVATE);
        GO_VCALL0(&self->aoRay->node, GO_SLOT_ACTIVATE);
        for (i = 0; i < 8; i++) {
            float g = QUAD_SURFACES(self->scene)[i].grip;

            SpringCollisionModel_SetFriction(self->base.base.springs, i, g * self->wreckFriction);
        }
        *(float *)((u8 *)self->base.base.springs + 0xdc) = self->wreckFrictionTorqueScale;
        *(float *)((u8 *)self->base.base.springs + 0xc8) = self->wreckAngularImpulseScale;
        self->base.base.body->centreOfMass = self->base.base.wreckCofG;
        if (self->base.base.driver[1] & DRIVERF_HUMAN) {
            player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
            o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x88, player);
            if (o != NULL)
                QuadzillaSignageOverlay_HideMessages(o);
            if (self->wheelieScored != 0) {
                o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x50, player);
                if (o != NULL)
                    QuadzillaStuntText_EndTrick(o, 0, 1);
            }
            o = EV_PTR(GAME()->event, 0xb4);
            if (o != NULL && *(s32 *)((u8 *)self->base.base.driver + 0x28) == 1)
                QuadzillaCrowdReactionSoundEmitter_Boo((QuadzillaCrowdReactionSoundEmitter *)o);
        }
        self->inWheelie = 0;
        self->wheelieTime = 0.0f;
        self->wheelieScored = 0;
        self->wheelieGrace = 0.5f;
    }
}

/* 0x001e8d10 (636 B) the wreck over: the ragdoll reset, the rear ray back,
   the default frictions and centre of mass; the quad put back - in
   hockey where it is, facing the event's spot; in training by the event;
   else at its start (flags RESETF_*) - its speed limit back, ghosted
   (unless training) when ghost */
void QuadzillaVehicle_EndWreck(QuadzillaVehicle *self, s32 ghost, u32 flags)
{
    GameObject *event;
    s32 i;
    s32 t;

    if (RIDER_WRECK(self->rider) != NULL) {
        Wrecker_Stop(RIDER_WRECK(self->rider));
        self->base.base.detection->coll = self->arRay;
        GO_VCALL0(&self->aoRay->node, GO_SLOT_DEACTIVATE);
        GO_VCALL0(&self->arRay->node, GO_SLOT_ACTIVATE);
        for (i = 0; i < 8; i++) {
            float grip = QUAD_SURFACES(self->scene)[i].grip;

            SpringCollisionModel_SetFriction(self->base.base.springs, i, grip * self->defaultFriction);
        }
        *(float *)((u8 *)self->base.base.springs + 0xdc) = self->defaultFrictionTorqueScale;
        *(float *)((u8 *)self->base.base.springs + 0xc8) = self->defaultAngularImpulseScale;
        self->wreckState = 0;
        self->base.base.body->centreOfMass = self->base.base.cofG;
        self->launched = 0;
        if (self->base.base.driver != NULL) {
            self->base.base.driver[1] |= 0x80000;
            self->base.base.driver[1] |= DRIVERF_800;
        }
        self->launchTime = 0.0f;
        t = QS_S32(QS_EVENT_TYPE);
        switch (t) {
        case EVENT_TRAINING:
            TrainingRaceEvent_NextLesson((struct TrainingRaceEvent *)GAME()->event);
            break;
        case EVENT_HOCKEY: {
            V4 spot;
            event = GAME()->event;
            VIRTUAL_CALL(event, vptr, EVENT_SLOT_ARENA_CENTER, void (*)(GameObject *, Vec4 *, s32))(event, &spot,
                                                                                            0);
            spot = V4_Normalized(spot - *(V4 *)&self->pos);
            QuadzillaVehicle_Reset(self, &self->pos, &spot, &s_axisY, RESETF_CLEAR);
            break;
        }
        default:
            QuadzillaVehicle_Reset(self, &self->startPos, &self->startDir, &self->startUp, flags);
            break;
        }
        self->base.base.body->maxSpeed2 = 18225.0f;
        RIDER_BODY(self->rider)->maxSpeed2 = 18225.0f;
        if (ghost && QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING)
            QuadzillaVehicle_StartGhost(self);
    }
}

/* 0x001e8f90 (188 B) the quad respawned (flags RESETF_*): a wrecked one
   through EndWreck; else the rider let go and the quad put back at its
   start (a remote one through the network); ghosted */
void QuadzillaVehicle_Respawn(QuadzillaVehicle *self, u32 flags)
{
    if (RIDER_WRECK(self->rider)->state != 0) {
        QuadzillaVehicle_EndWreck(self, 1, flags);
    } else {
        QuadzillaRider_LetGo(self->rider);
        if (QS_U8(QS_NETWORK) && (self->base.base.driver[1] & DRIVERF_REMOTE))
            QuadzillaNetwork_ResetPlayer((QuadzillaNetwork *)GAME()->network, DRIVER_PLAYER(self->base.base.driver));
        else
            QuadzillaVehicle_Reset(self, &self->startPos, &self->startDir, &self->startUp, flags);
    }
    QuadzillaVehicle_StartGhost(self);
}

/* the ms clock as a float (inlined; the float not made a u32 first) */
static inline float Timer_MsF(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (float)(n * 57600 + c) * 0.0017361111f;
}

/* the tires' groups: in hockey the quads' and the ghosts', else the near
   objects', the ghosts' and the others' (inlined, twice) */
static inline void QuadzillaVehicle_TireGroups(QuadzillaVehicle *self)
{
    if (QS_S32(QS_EVENT_TYPE) == EVENT_HOCKEY) {
        CollisionObject_AddGroup(&self->base.base.tireColls[0]->base, g_collPhysicsBody | g_collVehicle);
        CollisionObject_AddGroup(&self->base.base.tireColls[1]->base, g_collPhysicsBody | g_collVehicle);
        CollisionObject_AddGroup(&self->base.base.tireColls[2]->base, g_collPhysicsBody | g_collVehicle);
        CollisionObject_AddGroup(&self->base.base.tireColls[3]->base, g_collPhysicsBody | g_collVehicle);
    } else {
        CollisionObject_AddGroup(&self->base.base.tireColls[0]->base, g_collTrigger | (g_collVehicle | g_collRider));
        CollisionObject_AddGroup(&self->base.base.tireColls[1]->base, g_collTrigger | (g_collVehicle | g_collRider));
        CollisionObject_AddGroup(&self->base.base.tireColls[2]->base, g_collTrigger | (g_collVehicle | g_collRider));
        CollisionObject_AddGroup(&self->base.base.tireColls[3]->base, g_collTrigger | (g_collVehicle | g_collRider));
    }
}

/* the rider's ragdoll's shape, when there is one, put to sleep (inlined,
   twice) */
static inline void QuadzillaVehicle_SleepRagdoll(QuadzillaVehicle *self)
{
    Wrecker *wrecker;
    CollisionObject *c;

    if (self->rider != NULL && (wrecker = RIDER_WRECK(self->rider)) != NULL &&
        (c = wrecker->bodyColl) != NULL)
        GO_VCALL0(&c->node, GO_SLOT_DEACTIVATE);
}

/* 0x001e9050 (616 B) the quad made a ghost for 2 s: its shapes pass the
   others (the ghosts' groups), the models faded to the scene's ghost w */
void QuadzillaVehicle_StartGhost(QuadzillaVehicle *self)
{
    float w;

    self->ghostTime = 2.0f;
    CollisionObject_AddGroup(self->arRay, g_collVehicle | g_collRider);
    CollisionObject_AddGroup(self->aoRay, g_collVehicle | g_collRider);
    CollisionObject_AddGroup(self->base.base.ray, g_collVehicle | g_collRider);
    CollisionObject_AddGroup(self->bodyColl, g_collVehicle | g_collRider);
    QuadzillaVehicle_SleepRagdoll(self);
    QuadzillaVehicle_TireGroups(self);
    if (self->ghostFades != 0) {
        w = *(float *)((u8 *)self->scene + SCENE_GHOST_W);
        RenderableObject_ExchangeW190((RenderableObject *)self->character->model, w);
        RenderableObject_ExchangeW190(RIDER_MODEL(self->rider),
                                      *(float *)((u8 *)self->scene + SCENE_GHOST_W));
        if (RIDER_PTR(self->rider, RIDER_ARM_RIGHT) != NULL) {
            RenderableObject_ExchangeW190(RIDER_MODEL(RIDER_PTR(self->rider, RIDER_ARM_RIGHT)),
                                          *(float *)((u8 *)self->scene + SCENE_GHOST_W));
            RenderableObject_ExchangeW190(RIDER_MODEL(RIDER_PTR(self->rider, RIDER_ARM_LEFT)),
                                          *(float *)((u8 *)self->scene + SCENE_GHOST_W));
        }
    }
}

/* the same where the rider is known to be there (inlined in EndGhost) */
static inline void QuadzillaVehicle_SleepRagdollOf(QuadzillaVehicle *self)
{
    Wrecker *wrecker;
    CollisionObject *c;

    if ((wrecker = RIDER_WRECK(self->rider)) != NULL && (c = wrecker->bodyColl) != NULL)
        GO_VCALL0(&c->node, GO_SLOT_DEACTIVATE);
}

/* 0x001e92c0 (912 B) the ghost over: the groups back, the models solid,
   the arms' rays tested once against everything; still in something, a
   ghost again, else done */
void QuadzillaVehicle_EndGhost(QuadzillaVehicle *self)
{
    s32 i;

    CollisionObject_ClearGroups(self->arRay);
    CollisionObject_ClearGroups(self->aoRay);
    CollisionObject_ClearGroups(self->base.base.ray);
    CollisionObject_ClearGroups(self->bodyColl);
    CollisionObject_ClearGroups(&self->base.base.tireColls[0]->base);
    CollisionObject_ClearGroups(&self->base.base.tireColls[1]->base);
    CollisionObject_ClearGroups(&self->base.base.tireColls[2]->base);
    CollisionObject_ClearGroups(&self->base.base.tireColls[3]->base);
    QuadzillaVehicle_SleepRagdollOf(self);
    QuadzillaVehicle_TireGroups(self);
    RenderableObject_ExchangeW190((RenderableObject *)self->character->model, 1.0f);
    RenderableObject_ExchangeW190(RIDER_MODEL(self->rider), 1.0f);
    if (RIDER_PTR(self->rider, RIDER_ARM_RIGHT) != NULL) {
        RenderableObject_ExchangeW190(RIDER_MODEL(RIDER_PTR(self->rider, RIDER_ARM_RIGHT)), 1.0f);
        RenderableObject_ExchangeW190(RIDER_MODEL(RIDER_PTR(self->rider, RIDER_ARM_LEFT)), 1.0f);
    }
    CollisionObject_AddGroup(self->arRay, g_collSoftFoliage);
    CollisionObject_AddGroup(self->arRay, g_collSolidFoliage);
    CollisionObject_AddGroup(self->arRay, g_collStaticObject);
    CollisionObject_AddGroup(self->arRay, g_collTrigger);
    BIT_OF(self->arRay->collFlags, 0, 0) = 1;
    CollisionObject_AddGroup(self->aoRay, g_collSoftFoliage);
    CollisionObject_AddGroup(self->aoRay, g_collSolidFoliage);
    CollisionObject_AddGroup(self->aoRay, g_collStaticObject);
    CollisionObject_AddGroup(self->aoRay, g_collTrigger);
    BIT_OF(self->aoRay->collFlags, 0, 0) = 1;
    CollisionObject_Collide(self->base.base.detection->coll, 0);
    CollisionObject_ClearGroups(self->arRay);
    CollisionObject_ClearGroups(self->aoRay);
    CollisionObject_AddGroup(self->arRay, g_mudGroup);
    CollisionObject_AddGroup(self->aoRay, g_mudGroup);
    if (QS_S32(QS_VEGETATION) != 0) {
        BIT_OF(self->arRay->collFlags, 0, 0) = 0;
        BIT_OF(self->aoRay->collFlags, 0, 0) = 0;
    }
    if (BIT_OF(self->base.base.detection->coll->collFlags, 0, 5))
        QuadzillaVehicle_StartGhost(self);
    else
        self->ghostTime = 0.0f;
}

/* 0x001e9650 (280 B) race interface slot 7: one of the rider's 24 parts
   at most max (their +0x38) in *part, at random. 0: none, or no rider */
int QuadzillaVehicle_RandomRiderPart(QuadzillaVehicle *self, s32 *part, float max)
{
    s32 list[24];
    s32 i, n;
    void **parts;

    n = 0;
    if (part == NULL)
        return 0;
    if (self->rider != NULL) {
        parts = (void **)((u8 *)self->rider + 0x2fc);
        for (i = 0; i < 24; i++, parts++) {
            if (*(float *)((u8 *)*(void **)((u8 *)*parts + 4) + 0x38) <= max)
                list[n++] = i;
        }
        if (n == 0)
            return 0;
        FTOI_STORE_S(i, ((float)n * (4.656613e-10f * (float)rand())));
        *part = list[i];
    } else {
        return 0;
    }
    return 1;
}

/* 0x001e9770 (44 B) race interface slot 3: the rider's trick started */
int QuadzillaVehicle_RiderRace3(QuadzillaVehicle *self, s32 trick)
{
    if (self->rider != NULL)
        QuadzillaRider_StartTrick((struct QuadzillaRider *)self->rider, trick);
    return 1;
}

/* 0x001e97a0 (104 B) vtable slot 5: off the race - the rider's tree and
   the engine's sound too */
void QuadzillaVehicle_DeactivateTree(QuadzillaVehicle *self)
{
    ((s64 *)self->base.base.driver)[1] &= ~DRIVERF_02;
    GO_VCALL0(*(GameObject **)self->rider, GO_SLOT_DEACTIVATE_TREE);
    VIRTUAL_CALL(self->engineSound, vptr, SE_SLOT_DISABLE, void (*)(GameObject *))(self->engineSound);
    AnimatedQuadVehicle_DeactivateTree(&self->base);
}

/* 0x001e9810 (116 B) vtable slot 7: back in (racing again when the race
   runs) */
void QuadzillaVehicle_ActivateTree(QuadzillaVehicle *self)
{
    if (*(u32 *)((u8 *)self->base.base.racers + 0x5c) & 1)
        self->base.base.driver[1] |= DRIVERF_02;
    GO_VCALL0(*(GameObject **)self->rider, GO_SLOT_ACTIVATE_TREE);
    VIRTUAL_CALL(self->engineSound, vptr, SE_SLOT_ENABLE, void (*)(GameObject *))(self->engineSound);
    AnimatedQuadVehicle_ActivateTree(&self->base);
}

/* 0x001e9890 (364 B) AI interface slot 0: the driver's view of the quad -
   its position and heading, velocity and speed, its height over the
   ground, the tires on it; online the absent players' marked; wrecked
   not racing. 0 without a driver */
int QuadzillaVehicle_GetState(QuadzillaVehicle *self, u64 *d)
{
    Vec4 p;
    u8 *m;

    Vec4_Default(&p);
    if (d == NULL)
        return 0;
    m = (u8 *)self->base.base.body->model;
    *(float *)((u8 *)d + 0x60) = *(float *)(m + 0xf0);
    *(float *)((u8 *)d + 0x64) = *(float *)((u8 *)self->base.base.body->model + 0xf4);
    *(float *)((u8 *)d + 0x68) = *(float *)((u8 *)self->base.base.body->model + 0xf8);
    *(Vec4 *)((u8 *)d + 0x140) = self->base.base.body->velocity;
    *(float *)((u8 *)d + 0x130) = self->bodySpeed;
    *(float *)((u8 *)d + 0x150) = *(float *)((u8 *)self->base.base.body->model + 0xe0);
    *(float *)((u8 *)d + 0x154) = *(float *)((u8 *)self->base.base.body->model + 0xe4);
    *(float *)((u8 *)d + 0x158) = *(float *)((u8 *)self->base.base.body->model + 0xe8);
    p = self->pos;
    Terrain_GetGround(self->base.base.terrain, &p, NULL, 0, NULL);
    *(float *)((u8 *)d + 0x12c) = self->pos.y - p.y;
    if (self->onGround != 0)
        d[1] |= DRIVERF_ON_GROUND;
    else
        ((s64 *)d)[1] &= ~DRIVERF_ON_GROUND;
    if (QS_U8(QS_NETWORK) && !GAME()->settings->padUsed[DRIVER_PLAYER(d)])
        d[1] |= 0x400000;
    if (self->wreckState != 0)
        ((s64 *)d)[1] &= ~0x100000;
    return 1;
}

/* a race time as "m:ss.cc" (minutes in two digits; "-" first when
   negative) (inlined) */
static inline void FormatRaceTime(char *p, float t)
{
    s32 n;

    FTOI_STORE_F(n, 0.5f + 100.0f * t);
    if (n < 0) {
        *p++ = '-';
        n = (n < 0) ? -n : n;
    }
    p[0] = '0' + n / 60000;
    p[1] = '0' + (n / 6000) % 10;
    p[2] = ':';
    p[3] = '0' + ((n / 100) % 60) / 10;
    p[4] = '0' + (n / 100) % 10;
    p[5] = '.';
    p[6] = '0' + (n % 100) / 10;
    p[7] = '0' + n % 10;
    p[8] = '\0';
}

/* 0x001e9a00 (1208 B) AI interface slot 1: a player's lap done - "Start
   Racing" the first time in split screen, "Lap Time m:ss.cc", the lap
   overlays reset, the last lap announced */
int QuadzillaVehicle_LapDone(QuadzillaVehicle *self, void *a1, u64 *d)
{
    char msg[0x28];
    char time[0x18];
    void *o;
    s32 player;
    float t;

    if (!(!(d[1] & DRIVERF_HUMAN))) {
        if (QS_S32(QS_MODE) == 2 && self->field_944 == 0) {
            self->field_944 = 1;
            o = EV_PTR(EVENT_OVERLAYS(GAME()->event), 0x4c);
            if (o != NULL)
                QuadzillaInfoText_Show((GameObject *)o, 1.5f, "Start Racing", DRIVER_PLAYER(d), 0, -1.0f, -1);
        }
        player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(d);
        t = *(float *)((u8 *)d + 0x44);
        {
            char *p = time;                         /* (the formatter's: strcpy called) */

            if (t == 0.0f)
                strcpy(p, "--:--.--");
            else if (!(t <= 5999.99f))
                strcpy(p, "99:99.99");
            else if (t < -5999.99f)
                strcpy(p, "-99:99.99");
            else
                FormatRaceTime(p, t);
        }
        snprintf(msg, 0x28, "Lap Time %s", time);
        o = EV_PTR(EVENT_OVERLAYS(GAME()->event), 0x4c);
        if (o != NULL)
            QuadzillaInfoText_Show((GameObject *)o, 2.0f, msg, player, 0, -1.0f, -1);
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x164, DRIVER_PLAYER(self->base.base.driver));
        if (o != NULL)
            OVL_CALL0(o, 0);
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x230, DRIVER_PLAYER(self->base.base.driver));
        if (o != NULL)
            OVL_CALL0(o, 0);
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x70, DRIVER_PLAYER(self->base.base.driver));
        if (o != NULL)
            QuadzillaLapTimeHistoryOverlay_Show((QuadzillaLapTimeHistoryOverlay *)o);
        if (QS_S32(QS_MODE) == 0 &&
            *(s32 *)((u8 *)d + 0x2c) + 1 == *(s32 *)((u8 *)GAME()->settings + 0x578)) {
            o = EV_PTR(GAME()->event, 0xb4);
            if (o != NULL && *(s32 *)((u8 *)d + 0x28) == 2)
                QuadzillaCrowdReactionSoundEmitter_Stomp((QuadzillaCrowdReactionSoundEmitter *)o);
            o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x88, player);
            if (o != NULL)
                QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)o, 11, 3.0f);
        }
    }
    return 1;
}

/* 0x001e9ec0 (8 B) AI interface slot 2 */
int QuadzillaVehicle_AI2(QuadzillaVehicle *self)
{
    return 1;
}

/* 0x001e9ed0 (100 B) AI interface slot 3 */
int QuadzillaVehicle_AI3(QuadzillaVehicle *self)
{
    void *o;

    if (self->base.base.driver[1] & DRIVERF_HUMAN) {
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x2b0, DRIVER_PLAYER(self->base.base.driver));
        if (o != NULL)
            OVL_CALL0(o, 0);
    }
    return 1;
}

/* 0x001e9f40 (244 B) AI interface slot 4: a player's time up - the
   message of how it ended, or "Time Expired" in an objective or free
   ride */
int QuadzillaVehicle_TimeUp(QuadzillaVehicle *self, void *how, u64 *d)
{
    void *o;
    s32 player, k;

    if (!(!(d[1] & DRIVERF_HUMAN))) {
        player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(d);
        k = *(s32 *)((u8 *)how + 0x64);
        if (k == 2 || k == 1) {
            o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x88, player);
            if (o != NULL && *(s32 *)((u8 *)d + 0x28) < 4)
                QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)o, *(s32 *)((u8 *)d + 0x28) + 11, 3.0f);
        } else if (QS_S32(QS_EVENT_TYPE) == EVENT_OBJECTIVE || QS_S32(QS_EVENT_TYPE) == EVENT_FREE_RIDE) {
            o = EV_PTR(EVENT_OVERLAYS(GAME()->event), 0x4c);
            if (o != NULL)
                QuadzillaInfoText_Show((GameObject *)o, 2.0f, "Time Expired", player, 1, -1.0f, -1);
        }
    }
    return 1;
}

/* 0x001ea040 (8 B) AI interface slot 5 */
int QuadzillaVehicle_AI5(QuadzillaVehicle *self)
{
    return 1;
}

/* 0x001ea050 (1148 B) the search ray's rays (from rays->+0x100) against
   the objects gathered near: the collision objects awake (not the ghosts,
   but the quads) hit by them raise *top to the hit's height, and block
   when any ray but the first hits; vegetation within 20 ft blocks; in a
   race with markers, one within 10 ft (and its radius) blocks */
int QuadzillaVehicle_RaysBlocked(QuadzillaVehicle *self, NodeSearch *search, const Vec4 *box,
                                 SearchPlacement *placement, CollisionObject *rays, float *top)
{
    Vec4 a, b, c, d;
    CollisionHit *hit;
    CollisionObject *obj;
    u8 *marker;
    u32 ghosts;
    s32 blocked;
    EcoInstance *eco;
    s32 k, j, i, count, n, skip;
    float scale;

    blocked = 0;
    Vec4_Default(&a);
    Vec4_Default(&b);
    Vec4_Default(&c);
    ghosts = g_collVehicle | g_collRider;
    static u32 s_collisionType = 0xff;  /* 0x004a7118, guarded */
    static u32 s_vegetationType = 0xff; /* 0x004a7120, guarded */
    n = *(s32 *)((u8 *)rays + 0xd0);
    hit = (CollisionHit *)rays->hit;
    Vec4_Default(&d);
    memset(*(void **)((u8 *)hit + 0x90), 0, n * 4);
    memset(*(void **)((u8 *)hit + 0x80), 0, n * 16);
    memset(*(void **)((u8 *)hit + 0x7c), 0, n * 16);
    if (s_collisionType == 0xff)
        s_collisionType = TypeRegistry_GetId(g_typeRegistry, "CollisionObject");
    if (s_vegetationType == 0xff)
        s_vegetationType = TypeRegistry_GetId(g_typeRegistry, "Vegetation");
    self->searchRay->center = *(Vec4 *)((u8 *)self->searchRay + 0x100);
    self->searchRay->radius = *(float *)((u8 *)self->searchRay + 0x110);
    CollisionList_Gather(self->base.base.candidates, self->searchRay, 3);
    count = self->base.base.candidates->count;
    for (i = 0; i < count; i++) {

        if (!(self->base.base.candidates->entries[i].dist < *(float *)((u8 *)self->searchRay + 0x110)))
            continue;
        obj = self->base.base.candidates->entries[i].obj;
        if (*((u8 *)obj + 2) == s_collisionType) {
            skip = 0;
            if (!(obj->node.flags & GOFLAG_ACTIVE))
                skip = 1;
            if (!skip && (obj->field_80 & ghosts) && !(obj->field_80 & g_collPhysicsBody))
                skip = 1;
            if (skip)
                continue;
            if (CollisionObject_RaysHit(rays, obj, (CollisionHit *)rays->hit)) {
                Vec4 *pts = *(Vec4 **)((u8 *)hit + 0x80);

                if (!(pts[0].y <= *top))
                    *top = pts[0].y;
                s32 r;
                s32 *p = *(s32 **)((u8 *)hit + 0x8c) + 1;

                for (r = 1; r < n; p++, r++) {
                    if (*p != 0)
                        blocked = 1;
                }
            }
        } else if (*((u8 *)obj + 2) == s_vegetationType) {
            eco = (EcoInstance *)obj;

            k = EcoInstance_ShapeCount(eco);
            for (j = 0; j < k; j++) {
                EcoInstance_PlaceCollider(eco, j);
                d.x = (float)eco->pos[0] * g_ecoSystem->posScale - *(float *)((u8 *)rays + 0x100);
                d.z = (float)eco->pos[2] * g_ecoSystem->posScale - *(float *)((u8 *)rays + 0x108);
                if (d.x * d.x + d.z * d.z <= 400.0f)
                    blocked = 1;
            }
        }
    }
    if (*(s32 *)((u8 *)self->base.base.racers + 0x64) == 1) {
        marker = *(u8 **)((u8 *)self->base.base.racers + 0x6c);
        while (marker != NULL) {
            d.x = *(float *)(marker + 0x40) - *(float *)((u8 *)rays + 0x100);
            d.z = *(float *)(marker + 0x48) - *(float *)((u8 *)rays + 0x108);
            if (d.x * d.x + d.z * d.z <= 100.0f + 0.25f * *(float *)(marker + 0x70) * *(float *)(marker + 0x70)) {
                blocked = 1;
                marker = NULL;
            } else {
                marker = *(u8 **)(marker + 0x88);
            }
        }
    }
    return blocked;
}

/* SpotClear's ray box: a vector built by its constructor at first use (guarded) */
struct SpotBox : Vec4 {
    SpotBox(float x, float y, float z, float w) { this->w = w; this->z = z; this->y = y; this->x = x; }
};

/* 0x001ea4d0 (912 B) pos a clear spot for the quad heading dir (pos's
   height raised onto what is there): over the water and, unless forced,
   with the quad level on its wheels and riding (always in a free race,
   or launched); nothing blocks nine rays from it (one down; in a free
   race only that) */
int QuadzillaVehicle_SpotClear(QuadzillaVehicle *self, Vec4 *pos, const Vec4 *dir, s32 force)
{
    static SpotBox s_box(20.0f, 20.0f, 20.0f, 1.0f);       /* 0x004a7130, guarded */
    Vec4 ground, b, d;
    NodeSearch search;
    Vec4 *rpos;
    Vec4 *starts, *dirs;
    float c, s;
    s32 i;

    Vec4_Default(&ground);
    Vec4_Default(&b);
    Vec4_Default(&d);
    NodeSearch_Init(&search);
    ground = *pos;
    Terrain_GetGround(self->base.base.terrain, &ground, NULL, 0, NULL);
    if (self->launched != 0)
        pos->y = ground.y;
    if (self->launched == 0 && *(s32 *)((u8 *)self->base.base.racers + 0x64) != 2 && !force) {
        if (self->allOnGround == 0 || self->wreckState != 0)
            goto fail;
        if (*(float *)((u8 *)self->base.base.body->model + 0xd4) < 0.8f)
            goto fail;
    }
    if (ground.y <= self->waterLevel)
        goto fail;
    rpos = (Vec4 *)((u8 *)self->searchRay + 0x100);
    *(float *)((u8 *)self->searchRay + 0x110) = 20.0f;
    *rpos = *pos;
    if (*(s32 *)((u8 *)self->base.base.racers + 0x64) != 2)
        *(s32 *)((u8 *)self->searchRay + 0xd0) = 9;
    else
        *(s32 *)((u8 *)self->searchRay + 0xd0) = 1;
    d = *dir;
    d.y = 0.0f;
    Normalize3(&d);
    starts = *(Vec4 **)((u8 *)self->searchRay + 0xe8);
    dirs = *(Vec4 **)((u8 *)self->searchRay + 0xec);
    starts[0].x = pos->x;
    starts[0].y = 10.0f + pos->y;
    starts[0].z = pos->z;
    (*(float **)((u8 *)self->searchRay + 0xe4))[0] = 15.0f;
    dirs[0].x = 0.0f;
    dirs[0].y = -1.0f;
    dirs[0].z = 0.0f;
    if (*(s32 *)((u8 *)self->base.base.racers + 0x64) != 2) {
        for (i = 1; i < 9; i++) {
            starts = *(Vec4 **)((u8 *)self->searchRay + 0xe8) + i;
            dirs = *(Vec4 **)((u8 *)self->searchRay + 0xec) + i;
            PolySinCos(6.2831855f * ((float)i - 1.0f) / 8.0f, &s, &c);
            starts->x = pos->x;
            starts->y = 3.0f + pos->y;
            starts->z = pos->z;
            (*(float **)((u8 *)self->searchRay + 0xe4))[i] = 20.0f;
            dirs->x = d.x * c + d.z * s;
            dirs->y = 0.0f;
            dirs->z = d.z * c - d.x * s;
        }
    }
    Search_Update(self->placement, (struct SearchableObject *)self->searchRay,
                  rpos, &s_box, 20.0f);
    return !QuadzillaVehicle_RaysBlocked(self, &search, &s_box, self->placement, self->searchRay,
                                         &pos->y);
fail:
    return 0;
}

/* 0x001ea860 (168 B) AI interface slot 6: the start moved to pos heading
   dir (level) when the spot is clear (always in a free race). 1 */
int QuadzillaVehicle_SetStart(QuadzillaVehicle *self, Vec4 *pos, const Vec4 *dir)
{
    if (*(s32 *)((u8 *)self->base.base.racers + 0x64) == 2 ||
        QuadzillaVehicle_SpotClear(self, pos, dir, 0)) {
        self->startPos = *pos;
        self->startDir = *dir;
        self->startDir.y = 0.0f;
        Normalize3(&self->startDir);
        self->startUp = s_axisY;
    }
    return 1;
}

/* 0x001ea910 (8 B) AI interface slot 8 */
int QuadzillaVehicle_AI8(QuadzillaVehicle *self)
{
    return 1;
}

/* 0x001ea920 (8 B) AI interface slot 7 */
int QuadzillaVehicle_AI7(QuadzillaVehicle *self)
{
    return 1;
}

/* 0x001ea930 (304 B) AI interface slot 11: a player's overlay reset; the
   announcer told of the leader's lead (or of the first place taken) */
int QuadzillaVehicle_AI11(QuadzillaVehicle *self, void *a1, u64 *d)
{
    void *o;
    u64 *leader;

    if (!(!((d[1] & 0x4)))) {
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x174, DRIVER_PLAYER(d));
        if (o != NULL)
            OVL_CALL0(o, 0);
        if (*(s32 *)((u8 *)d + 0x28) == 1 && !(*(float *)((u8 *)d + 0xe4) < 5.0f) &&
            (o = EV_PTR(GAME()->event, 0xb4)) != NULL) {
            QuadzillaCrowdReactionSoundEmitter_Cheer((QuadzillaCrowdReactionSoundEmitter *)o);
        } else {
            o = EV_PTR(GAME()->event, 0xb4);
            if (o != NULL && VIRTUAL_CALL(((GameObject *)o), vptr, SE_SLOT_IS_PLAYING, int (*)(GameObject *))(
                                 (GameObject *)o) &&
                (leader = (u64 *)RaceStatus_Find((RaceStatus *)EV_PTR(GAME()->event, 0x30), 1, 2)) !=
                    NULL &&
                !(leader[1] & DRIVERF_HUMAN))
                QuadzillaCrowdReactionSoundEmitter_StopStomp(
                    (QuadzillaCrowdReactionSoundEmitter *)EV_PTR(GAME()->event, 0xb4));
        }
    }
    return 1;
}

/* 0x001eaa60 (8 B) AI interface slot 12 */
int QuadzillaVehicle_AI12(QuadzillaVehicle *self)
{
    return 1;
}

/* 0x001eaa70 (84 B) AI interface slot 13: the rider's trick pose from
   the driver. 0 */
int QuadzillaVehicle_AI13(QuadzillaVehicle *self, void *a1, u64 *d)
{
    QuadzillaRider_ShowTrick(self->rider, d);
    *(float *)((u8 *)self->rider + 0x5b4) = *(float *)((u8 *)d + 0x108);
    *(s32 *)((u8 *)self->rider + 0x5b8) = *(s32 *)((u8 *)d + 0xfc);
    return 0;
}

/* 0x001eaad0 (572 B) AI interface slot 14: a trick started (on) or ended:
   the rider's 24 pose values saved or restored, the announcer and the
   player's trick overlay told. 0 */
int QuadzillaVehicle_Trick(QuadzillaVehicle *self, u64 *d, s32 on)
{
    void *o;
    s32 i, player;

    if (on) {
        for (i = 0; i < 24; i++)
            *(float *)((u8 *)self->rider + 0x554 + i * 4) = *(float *)((u8 *)self->rider + 0x4f4 + i * 4);
        if ((d[1] & DRIVERF_HUMAN) && (o = EV_PTR(GAME()->event, 0xb4)) != NULL)
            QuadzillaCrowdReactionSoundEmitter_Cheer((QuadzillaCrowdReactionSoundEmitter *)o);
    } else {
        for (i = 0; i < 24; i++)
            *(float *)((u8 *)self->rider + 0x4f4 + i * 4) = *(float *)((u8 *)self->rider + 0x554 + i * 4);
        if ((d[1] & DRIVERF_HUMAN) && (o = EV_PTR(GAME()->event, 0xb4)) != NULL)
            QuadzillaCrowdReactionSoundEmitter_Oh((QuadzillaCrowdReactionSoundEmitter *)o);
    }
    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(d);
    if (d[1] & DRIVERF_HUMAN) {
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x50, player);
        if (o != NULL)
            QuadzillaStuntText_EndTrick(o, on, *(s32 *)((u8 *)self->rider + 0x5b8));
    }
    return 0;
}

/* 0x001ead10 (8 B) AI interface slot 15 */
int QuadzillaVehicle_AI15(QuadzillaVehicle *self)
{
    return 0;
}

/* 0x001ead20 (696 B) AI interface slot 16: the guides - wrecked, or the
   event over: the "wrong way" message and the arrow and lights hidden;
   with a target the arrow at it and the runway lights at the start, shown;
   without, hidden (online, out of the overlays' list); the player's
   pointer and message by the target */
int QuadzillaVehicle_UpdateGuides(QuadzillaVehicle *self, void *race, u64 *d)
{
    void *o;
    s32 player;
    u64 f;

    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(d);
    if (self->wreckState != 0 || *(s32 *)((u8 *)GAME()->event + 0x13c) != 0) {
        if (d[1] & DRIVERF_HUMAN) {
            o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x88, player);
            if (o != NULL)
                QuadzillaSignageOverlay_HideMessage(o, 1);
        }
        if (self->arrow != NULL)
            GUIDE_CALL(self->arrow, GUIDE_SLOT_HIDE);
        if (self->runway != NULL)
            GUIDE_CALL(self->runway, GUIDE_SLOT_HIDE);
        return 1;
    }
    if (d[1] & DRIVERF_TARGET) {
        if (self->arrow != NULL) {
            ((HeadingArrow *)self->arrow)->dir = *(Vec4 *)((u8 *)d + 0x1a0);
            SoultreeObject_UpdateSearch((SoultreeNode *)self->arrow);
            GUIDE_CALL(self->arrow, GUIDE_SLOT_SHOW);
        }
        if (self->runway != NULL) {
            RunwayLights_Place((RunwayLights *)self->runway, &self->startPos, &self->startDir);
            SoultreeObject_UpdateSearch((SoultreeNode *)self->runway);
            GUIDE_CALL(self->runway, GUIDE_SLOT_SHOW);
        }
    } else {
        if (self->arrow != NULL)
            GUIDE_CALL(self->arrow, GUIDE_SLOT_HIDE);
        if (self->runway != NULL)
            GUIDE_CALL(self->runway, GUIDE_SLOT_HIDE);
        if (QS_U8(QS_NETWORK)) {
            PtrList_Remove((PtrList *)((u8 *)EVENT_OVERLAYS(GAME()->event) + 0x38),
                           (u8 *)UPCASTV(8, self->arrow));
            PtrList_Remove((PtrList *)((u8 *)EVENT_OVERLAYS(GAME()->event) + 0x38),
                           (u8 *)UPCASTV(8, self->runway));
        }
    }
    f = d[1];
    if ((f & DRIVERF_HUMAN) && (*(u32 *)((u8 *)race + 0x5c) & 0x100)) {
        o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x240, DRIVER_PLAYER(d));
        if (o != NULL) {
            if (f & DRIVERF_TARGET) {
                OVL_CALL0(o, 0);
                o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x88, player);
                if (o != NULL)
                    QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)o, 1, -1.0f);
            } else {
                o = OVERLAY_PTR(EVENT_OVERLAYS(GAME()->event), 0x88, player);
                if (o != NULL)
                    QuadzillaSignageOverlay_HideMessage(o, 1);
            }
        }
    }
    return 1;
}

/* 0x001eafe0 (180 B) AI interface slot 17: a player's message 2 shown
   while the driver's flag 0x2000 is up and the quad riding, else hidden */
int QuadzillaVehicle_AI17(QuadzillaVehicle *self, void *a1, u64 *d)
{
    void *ov, *o;
    s32 player;
    u64 f;

    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(d);
    if ((EVENT_OVERLAYS(GAME()->event)) != NULL) {
        f = d[1];
        if (f & DRIVERF_HUMAN && !(f & DRIVERF_10)) {
            o = OVERLAY_PTR((EVENT_OVERLAYS(GAME()->event)), 0x88, player);
            if (o != NULL) {
                if ((f & 0x2000) && self->wreckState == 0)
                    QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)o, 2, -1.0f);
                else
                    QuadzillaSignageOverlay_HideMessage(o, 2);
            }
        }
    }
    return 1;
}

/* 0x001eb0a0 (48 B) AI interface slot 18: respawned (unless its physics
   are off) */
int QuadzillaVehicle_AIRespawn(QuadzillaVehicle *self, void *a1, u64 *d)
{
    if (!(d[1] & DRIVERF_10))
        QuadzillaVehicle_Respawn(self, RESETF_CLEAR | RESETF_SEARCH);
    return 1;
}

/* 0x001eb0d0 (688 B) the lean from the stick (polled first on reset) or
   the pad's up and down; a push past 0.8 timed, and its pull back past
   -0.7 makes the lean rate (QuadzillaGame's Stage calls it) */
void QuadzillaVehicle_PollLean(QuadzillaVehicle *self, int reset)
{
    s32 player;
    float t;

    player = QS_U8(QS_NETWORK) ? 0 : DRIVER_PLAYER(self->base.base.driver);
    if (reset)
        ControlAxis_Poll(self->leanAxis);
    self->lean = self->leanAxis->value;
    if (CTRL_HELD(GAME_CTRL(), ACTION_UP, player))
        self->lean = -1.0f;
    else if (CTRL_HELD(GAME_CTRL(), ACTION_DOWN, player))
        self->lean = 1.0f;
    static float s_unused = 0.0f;       /* 0x004a7140, guarded */
    static float s_pushHigh = 0.8f;     /* 0x004a7148, guarded */
    static float s_pushLow = -0.7f;     /* 0x004a7150, guarded */

    (void)s_unused;
    if (!(self->lean <= s_pushHigh)) {
        self->pushTime = Timer_MsF();
        self->pushStart = self->lean;
    } else if (!(self->pushTime <= 0.0f) && self->lean < s_pushLow) {
        t = Timer_MsF() - self->pushTime;
        t = t * 0.001f;
        self->leanRate = (self->lean - self->pushStart) / t;
        self->pushTime = 0.0f;
    }
}

/* 0x001eb380 (676 B) race interface slot 0: the race record of the quad
   (QuadVehicle's field_40) - position, velocity, acceleration, spin,
   speed, heading and up, the ground height and the ground ahead, the
   flags: on the ground, in a stunt, the air control's states. 0 without
   one */
int QuadzillaVehicle_WriteRaceState(QuadzillaVehicle *self)
{
    Vec4 ahead;
    VehicleAI *ai;
    PhysicsRigidBody *body;
    float k, n;

    Vec4_Default(&ahead);
    ai = self->base.base.ai;
    if (ai == NULL)
        return 0;
    ai->pos = self->pos;
    self->base.base.ai->velocity = self->base.base.body->velocity;
    self->base.base.ai->accel = self->base.base.body->field_80;
    self->base.base.ai->spin = self->base.base.body->spin;
    body = self->base.base.body;
    {
        Vec4 *v = &body->velocity;

        n = v->x * v->x + v->y * v->y + v->z * v->z;
    }
    if (n == 0.0f)
        k = 0.0f;
    else
        k = 1.0f / (RSQRTF(1.0f, n));
    self->base.base.ai->speed = k;
    self->base.base.ai->heading.x = *(float *)((u8 *)self->base.base.model + 0xe0);
    self->base.base.ai->heading.y = *(float *)((u8 *)self->base.base.model + 0xe4);
    self->base.base.ai->heading.z = *(float *)((u8 *)self->base.base.model + 0xe8);
    self->base.base.ai->up.x = *(float *)((u8 *)self->base.base.model + 0xd0);
    self->base.base.ai->up.y = *(float *)((u8 *)self->base.base.model + 0xd4);
    self->base.base.ai->up.z = *(float *)((u8 *)self->base.base.model + 0xd8);
    self->base.base.ai->groundHeight = self->groundHeight;
    ahead.x = self->base.base.ai->pos.x + self->base.base.ai->velocity.x * self->base.base.ai->groundLook;
    ahead.y = self->base.base.ai->pos.y;
    ahead.z = self->base.base.ai->pos.z + self->base.base.ai->velocity.z * self->base.base.ai->groundLook;
    Terrain_GetGround(self->base.base.terrain, &ahead, &self->base.base.ai->groundNormal, 0, NULL);
    if (self->onGround == 0)
        AI_FLAGS(self) &= ~0x20;
    else
        AI_FLAGS(self) |= 0x20;
    if (*(s32 *)((u8 *)self->rider + 0x404) == 4 || *(s32 *)((u8 *)self->rider + 0x404) == 5)
        AI_FLAGS(self) |= 0x10;
    else
        AI_FLAGS(self) &= ~0x10;
    if (self->base.base.airControl != NULL) {
        if (*(s32 *)((u8 *)self->base.base.airControl + 0x50) != 0)
            AI_FLAGS(self) |= 0x20000;
        else
            AI_FLAGS(self) &= ~0x20000;
        if (*(s32 *)((u8 *)self->base.base.airControl + 0x48) != 0)
            AI_FLAGS(self) |= 0x10000;
        else
            AI_FLAGS(self) &= ~0x10000;
    }
    return 1;
}

/* 0x001eb630 (184 B) race interface slot 1: an AI's controls from its
   race record; before a jump it marks, the preload (the lean back and the
   rate from the air control's range). 0 without a record */
int QuadzillaVehicle_ReadAIControls(QuadzillaVehicle *self)
{
    VehicleAI *ai = self->base.base.ai;
    AirborneControlModel *air;
    TrackNode *jump;

    if (ai == NULL)
        return 0;
    self->steer = ai->controls.x;
    self->lean = self->base.base.ai->controls.y;
    self->gas = self->base.base.ai->gas;
    self->brake = self->base.base.ai->brake;
    ai = self->base.base.ai;
    if ((ai->flags & VAIF_AIR_LEAN) && (jump = ai->lookPos.node) != NULL &&
        (jump->field_4 & TNODE_RAMP)) {
        air = self->base.base.airControl;
        if (air != NULL) {
            self->leanRate = self->base.base.field_4c *
                             -(air->preloadMaxRate - air->preloadMinRate) -
                             air->preloadMinRate;
            self->lean = -0.3f;
        }
    }
    return 1;
}

/* 0x001eb6f0 (276 B) the quad's rays' contact callback: with another
   quad's shape, a grunt and the collision's sound by the force, and in
   tag the tag passed; then the ground ray's or the springs' handling */
void QuadzillaVehicle_RayContact(CollisionObject *self, CollisionObject *other)
{
    void *race = EV_PTR(GAME()->event, 0x30);
    QuadzillaVehicle *q = (QuadzillaVehicle *)self->field_74;
    float m;

    if (other->field_70 == 1) {
        m = SQRTF((q->field_710.x * q->field_710.x + q->field_710.y * q->field_710.y) +
                  q->field_710.z * q->field_710.z);
        if (!(m <= 1.0f)) {
            QuadzillaRiderSoundEmitter_Say((QuadzillaRiderSoundEmitter *)RIDER_PTR(q->rider, RIDER_VOICE), 1, 0.0f);
            QuadzillaCollisionSoundEmitter_QuadImpact((QuadzillaCollisionSoundEmitter *)q->collisionSound, m);
        }
        if (*(s32 *)((u8 *)race + 0x60) == 6)
            RaceStatus_TagPassed(
                (RaceStatus *)race, (RaceRecord *)q->base.base.driver,
                (RaceRecord *)((QuadzillaVehicle *)other->field_74)->base.base.driver);
    }
    if (self == q->base.base.ray)
        QuadVehicle_RayContact(self, other);
    else
        SpringCollisionDetectionModel_OnContact(self, other);
}

/* 0x001eb810 (84 B) AI interface slot 20: the body free on every axis
   again, the rider told */
int QuadzillaVehicle_FreeAxes(QuadzillaVehicle *self)
{
    PhysicsRigidBody_SetMoveAxes(self->base.base.body, 1, 1, 1);
    PhysicsRigidBody_SetSpinAxes(self->base.base.body, 1, 1, 1);
    *(s32 *)((u8 *)self->rider + 0x270) = 1;
    return 1;
}

/* 0x001eb870 (44 B) AI interface slot 22 */
int QuadzillaVehicle_AI22(QuadzillaVehicle *self)
{
    if (self->base.base.ai != NULL)
        VehicleAI_Refind(self->base.base.ai);
    return 1;
}

/* 0x001eb8a0 (144 B) race interface slot 4: the AI's help - the yaw spin
   halfway to its wish, and on the ground the velocity nudged toward its
   (0.5%) */
int QuadzillaVehicle_AIAssist(QuadzillaVehicle *self)
{
    VehicleAI *ai = self->base.base.ai;
    PhysicsRigidBody *body = self->base.base.body;

    body->worldSpin.y = 0.5f * ai->angles.y + 0.5f * body->worldSpin.y;
    if (self->onGround != 0) {
        body = self->base.base.body;
        body->velocity.x = 0.005f * self->base.base.ai->wantVelocity.x + 0.995f * body->velocity.x;
        self->base.base.body->velocity.z = 0.995f * self->base.base.body->velocity.z + 0.005f * self->base.base.ai->wantVelocity.z;
    }
    return 1;
}

/* 0x001eb930 (128 B) item taken out of a pointer list, the last moved
   into its place (the template's, emitted here). 1 when found */
static int PtrList_Remove(PtrList *list, void *item)
{
    s32 i;

    if (list->count <= 0)
        return 0;
    for (i = 0; i < list->count; i++) {
        if (list->data[i] == item) {
            list->data[i] = list->data[list->count - 1];
            list->count--;
            return 1;
        }
    }
    return 0;
}

/* ============================================================ thunks */

/* the interfaces' entries: this - 0x30 (VehicleAIInterface) or - 0x40
   (RaceStatusVehicleInterface) */
#define AI_SELF(i)              ((QuadzillaVehicle *)((u8 *)(i) - 0x30))
#define RACE_SELF(i)            ((QuadzillaVehicle *)((u8 *)(i) - 0x40))

/* 0x001eb9b0 (8 B) */
int QuadzillaVehicle_AI22Thunk(void *i) { return QuadzillaVehicle_AI22(AI_SELF(i)); }
/* 0x001eb9c0 (8 B) */
int QuadzillaVehicle_FreeAxesThunk(void *i) { return QuadzillaVehicle_FreeAxes(AI_SELF(i)); }
/* 0x001eb9d0 (8 B) */
int QuadzillaVehicle_AIRespawnThunk(void *i, void *a1, u64 *d)
{
    return QuadzillaVehicle_AIRespawn(AI_SELF(i), a1, d);
}
/* 0x001eb9e0 (8 B) */
int QuadzillaVehicle_AI17Thunk(void *i, void *a1, u64 *d)
{
    return QuadzillaVehicle_AI17(AI_SELF(i), a1, d);
}
/* 0x001eb9f0 (8 B) */
int QuadzillaVehicle_UpdateGuidesThunk(void *i, void *race, u64 *d)
{
    return QuadzillaVehicle_UpdateGuides(AI_SELF(i), race, d);
}
/* 0x001eba00 (8 B) */
int QuadzillaVehicle_AI15Thunk(void *i) { return QuadzillaVehicle_AI15(AI_SELF(i)); }
/* 0x001eba10 (8 B) */
int QuadzillaVehicle_TrickThunk(void *i, u64 *d, s32 on)
{
    return QuadzillaVehicle_Trick(AI_SELF(i), d, on);
}
/* 0x001eba20 (8 B) */
int QuadzillaVehicle_AI13Thunk(void *i, void *a1, u64 *d)
{
    return QuadzillaVehicle_AI13(AI_SELF(i), a1, d);
}
/* 0x001eba30 (8 B) */
int QuadzillaVehicle_AI12Thunk(void *i) { return QuadzillaVehicle_AI12(AI_SELF(i)); }
/* 0x001eba40 (8 B) */
int QuadzillaVehicle_AI11Thunk(void *i, void *a1, u64 *d)
{
    return QuadzillaVehicle_AI11(AI_SELF(i), a1, d);
}
/* 0x001eba50 (8 B) */
int QuadzillaVehicle_AI8Thunk(void *i) { return QuadzillaVehicle_AI8(AI_SELF(i)); }
/* 0x001eba60 (8 B) */
int QuadzillaVehicle_AI7Thunk(void *i) { return QuadzillaVehicle_AI7(AI_SELF(i)); }
/* 0x001eba70 (8 B) */
int QuadzillaVehicle_SetStartThunk(void *i, Vec4 *pos, const Vec4 *dir)
{
    return QuadzillaVehicle_SetStart(AI_SELF(i), pos, dir);
}
/* 0x001eba80 (8 B) */
int QuadzillaVehicle_AI5Thunk(void *i) { return QuadzillaVehicle_AI5(AI_SELF(i)); }
/* 0x001eba90 (8 B) */
int QuadzillaVehicle_TimeUpThunk(void *i, void *how, u64 *d)
{
    return QuadzillaVehicle_TimeUp(AI_SELF(i), how, d);
}
/* 0x001ebaa0 (8 B) */
int QuadzillaVehicle_AI3Thunk(void *i) { return QuadzillaVehicle_AI3(AI_SELF(i)); }
/* 0x001ebab0 (8 B) */
int QuadzillaVehicle_AI2Thunk(void *i) { return QuadzillaVehicle_AI2(AI_SELF(i)); }
/* 0x001ebac0 (8 B) */
int QuadzillaVehicle_LapDoneThunk(void *i, void *a1, u64 *d)
{
    return QuadzillaVehicle_LapDone(AI_SELF(i), a1, d);
}
/* 0x001ebad0 (8 B) */
int QuadzillaVehicle_GetStateThunk(void *i, u64 *d) { return QuadzillaVehicle_GetState(AI_SELF(i), d); }
/* 0x001ebae0 (8 B) */
int QuadzillaVehicle_RandomRiderPartThunk(void *i, s32 *part, float max)
{
    return QuadzillaVehicle_RandomRiderPart(RACE_SELF(i), part, max);
}
/* 0x001ebaf0 (8 B) */
int QuadzillaVehicle_AIAssistThunk(void *i) { return QuadzillaVehicle_AIAssist(RACE_SELF(i)); }
/* 0x001ebb00 (8 B) */
int QuadzillaVehicle_RiderRace3Thunk(void *i, s32 trick) { return QuadzillaVehicle_RiderRace3(RACE_SELF(i), trick); }
/* 0x001ebb10 (8 B) */
int QuadzillaVehicle_ReadAIControlsThunk(void *i)
{
    return QuadzillaVehicle_ReadAIControls(RACE_SELF(i));
}
/* 0x001ebb20 (8 B) */
int QuadzillaVehicle_WriteRaceStateThunk(void *i)
{
    return QuadzillaVehicle_WriteRaceState(RACE_SELF(i));
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *VehicleAIInterface_typeinfo[2] = { "VehicleAIInterface", 0 };  /* 0x004285c8 */
static const void *RaceStatusVehicleInterface_typeinfo[2] = { "RaceStatusVehicleInterface", 0 }; /* 0x004285f0 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428608 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00428620 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00428630 */
static const void *QuadVehicle_typeinfo_bases[] = {          /* 0x00428650 */
    (void *)VehicleAIInterface_typeinfo, (void *)64, (void *)RaceStatusVehicleInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadVehicle_typeinfo[2] = { "QuadVehicle", QuadVehicle_typeinfo_bases };         /* 0x00428678 */
static const void *AnimatedQuadVehicle_typeinfo_bases[] = {  /* 0x004286a0 */
    (void *)VehicleAIInterface_typeinfo, (void *)64, (void *)RaceStatusVehicleInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadVehicle_typeinfo, 0, 0, 0,
};
static const void *AnimatedQuadVehicle_typeinfo[2] = { "AnimatedQuadVehicle", AnimatedQuadVehicle_typeinfo_bases }; /* 0x004286d0 */
static const void *QuadzillaVehicle_typeinfo_bases[] = {     /* 0x004286e0 */
    (void *)VehicleAIInterface_typeinfo, (void *)64, (void *)RaceStatusVehicleInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadVehicle_typeinfo, 0, (void *)AnimatedQuadVehicle_typeinfo, 0, 0, 0,
};
static const void *QuadzillaVehicle_typeinfo[2] = { "QuadzillaVehicle", QuadzillaVehicle_typeinfo_bases };    /* 0x00428718 */
int AnimatedQuadVehicle_Render3D(struct AnimatedQuadVehicle *);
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
int RaceStatusVehicleInterface_10(void *);
int RaceStatusVehicleInterface_19(void *);
int RaceStatusVehicleInterface_21(void *);
int RaceStatusVehicleInterface_23(void *);
int RaceStatusVehicleInterface_24(void *);
int RaceStatusVehicleInterface_25(void *);
int RaceStatusVehicleInterface_9(void *);
int VehicleAIInterface_2(void *);
int VehicleAIInterface_5(void *);
int VehicleAIInterface_6(void *);
void *QuadzillaVehicle_vtable[] = {           /* 0x00455fe0 */
    (void *)QuadzillaVehicle_typeinfo, 0, (void *)QuadzillaVehicle_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)QuadzillaVehicle_DeactivateTree, (void *)GameObject_Activate,
    (void *)QuadzillaVehicle_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaVehicle_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)AnimatedQuadVehicle_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)QuadzillaVehicle_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaVehicle_vtable_30[] = {        /* 0x00456054 */
    (void *)QuadzillaVehicle_typeinfo, (void *)-48, (void *)QuadzillaVehicle_GetStateThunk,
    (void *)QuadzillaVehicle_LapDoneThunk, (void *)QuadzillaVehicle_AI2Thunk,
    (void *)QuadzillaVehicle_AI3Thunk, (void *)QuadzillaVehicle_TimeUpThunk,
    (void *)QuadzillaVehicle_AI5Thunk, (void *)QuadzillaVehicle_SetStartThunk,
    (void *)QuadzillaVehicle_AI7Thunk, (void *)QuadzillaVehicle_AI8Thunk,
    (void *)RaceStatusVehicleInterface_9, (void *)RaceStatusVehicleInterface_10,
    (void *)QuadzillaVehicle_AI11Thunk, (void *)QuadzillaVehicle_AI12Thunk,
    (void *)QuadzillaVehicle_AI13Thunk, (void *)QuadzillaVehicle_TrickThunk,
    (void *)QuadzillaVehicle_AI15Thunk, (void *)QuadzillaVehicle_UpdateGuidesThunk,
    (void *)QuadzillaVehicle_AI17Thunk, (void *)QuadzillaVehicle_AIRespawnThunk,
    (void *)RaceStatusVehicleInterface_19, (void *)QuadzillaVehicle_FreeAxesThunk,
    (void *)RaceStatusVehicleInterface_21, (void *)QuadzillaVehicle_AI22Thunk,
    (void *)RaceStatusVehicleInterface_23, (void *)RaceStatusVehicleInterface_24,
    (void *)RaceStatusVehicleInterface_25,
};
void *QuadzillaVehicle_vtable_40[] = {        /* 0x004560c4 */
    (void *)QuadzillaVehicle_typeinfo, (void *)-64, (void *)QuadzillaVehicle_WriteRaceStateThunk,
    (void *)QuadzillaVehicle_ReadAIControlsThunk, (void *)VehicleAIInterface_2,
    (void *)QuadzillaVehicle_RiderRace3Thunk, (void *)QuadzillaVehicle_AIAssistThunk,
    (void *)VehicleAIInterface_5, (void *)VehicleAIInterface_6, (void *)QuadzillaVehicle_RandomRiderPartThunk,
    (void *)VehicleAIInterface_Preload, (void *)QuadzillaVehicle_GetState, (void *)QuadzillaVehicle_LapDone,
    (void *)QuadzillaVehicle_AI2, (void *)QuadzillaVehicle_AI3, (void *)QuadzillaVehicle_TimeUp,
    (void *)QuadzillaVehicle_AI5, (void *)QuadzillaVehicle_SetStart, (void *)QuadzillaVehicle_AI8,
    (void *)QuadzillaVehicle_AI7, (void *)QuadzillaVehicle_AI11, (void *)QuadzillaVehicle_AI12,
    (void *)QuadzillaVehicle_AI13, (void *)QuadzillaVehicle_Trick, (void *)QuadzillaVehicle_AI15,
    (void *)QuadzillaVehicle_UpdateGuides, (void *)QuadzillaVehicle_AI17, (void *)QuadzillaVehicle_AIRespawn,
    (void *)QuadzillaVehicle_WriteRaceState, (void *)QuadzillaVehicle_ReadAIControls,
    (void *)QuadzillaVehicle_FreeAxes, (void *)QuadzillaVehicle_AI22,
    (void *)QuadzillaVehicle_RandomRiderPart, (void *)QuadzillaVehicle_RiderRace3,
    (void *)QuadzillaVehicle_AIAssist,
};

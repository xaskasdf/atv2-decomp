/* QuadzillaRacers.cpp - curated reconstruction of TU "QuadzillaRacers.cpp"
 * (0x1f6120-0x1fa13f, its name at 0x428d60): QuadzillaRacers (vtable
 * 0x456660 : GameObject; curated/quadzilla_racers.h), the event's racers -
 * each one's rider (with a local player's stick axes) and quad (with the
 * computer's VehicleAI), their materials (the rider's colours, the quad's
 * number), the grid they start on, the channels the replays record of
 * them, and the riders' poses each frame. In the settings' mode 2 each
 * local player also gets a ghost quad and rider the replay drives.
 * CarEngineModel.cpp ends before it; ProjectedShadow.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_racers.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/vehicle_ai.h"          /* VehicleAI */
#include "curated/wrecker.h"            /* Wrecker, Character */
#include "curated/simple_vcr.h"         /* SimpleVCR_* */
#include "curated/v4.h"                 /* V4: the vector class */
#include "curated/renderable_object.h"  /* RenderableObject */
#include "curated/terrain.h"            /* Terrain */
#include "curated/psx_control.h"        /* ControlInterface, ControlAxis_* */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_materialTable */
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern s32   ControlInterface_NextId(ControlInterface *self);                   /* 0x00122910 */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern void  PhysicsRigidBody_SetMoveAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466e0 */
extern void  PhysicsRigidBody_SetSpinAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466f0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_GetPosition(SoultreeObject *self, Vec4 *p);         /* 0x00165ad0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern s32   RenderableObject_ReplaceMaterial(RenderableObject *self, s32 oldId, s32 newId); /* 0x001b3d20 */
extern float RenderableObject_ExchangeW190(RenderableObject *self, float w);   /* 0x001b42e0 */
/* QuadzillaRider.cpp's (not yet curated) */
extern void *QuadzillaRider_ctor(void *self, s32 vbase, int active);            /* 0x002d5dd0 */
extern int   QuadzillaRider_Init(struct QuadzillaRider *self, s32 a1, QuadzillaEvent *event, QuadzillaScene *scene,
                                 InputAxisBinding *steer, InputAxisBinding *lean, s32 index,
                                 s32 male);                                     /* 0x002d6380 */

extern char  g_riderDir[];                      /* 0x004059d0 "rider\" */
extern char  g_quadDir[];                       /* 0x004056a0 "quad\" */
extern char  g_bikesADir[];                     /* 0x004057b0 "quad\BikesA\" */
extern char  g_bikesBDir[];                     /* 0x004058c0 "quad\BikesB\" */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern s32   g_texSwizzle8;                     /* 0x00404868 */

static const char kFile[] = "QuadzillaRacers.cpp";

#define RACERS_VTABLE           (QuadzillaRacers_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define ST_CALL(n, slot)        VIRTUAL_CALL(((SoultreeNode *)(n)), vptr, (slot), void (*)(SoultreeNode *))( \
                                    (SoultreeNode *)(n))
#define TEX_RELEASE(t)          VIRTUAL_CALL((t), vtbl, 0x10, void (*)(TextureMap *))(t)
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define FIRST_QUADS_B           0xe     /* quads from it are BikesB's */
#define AI_FEMALE               0x16    /* the computer's riders from it are women */

/* the record's flags set here (QuadVehicle.driver[1]) */
#define RECF_REPLAY             0x200000        /* a replay's lap read back */

/* the rider's (QuadzillaRider, a Character) fields used here */
#define RIDER_MODEL(r)          (((Character *)(r))->model)
#define RIDER_VBASE(r)          (((Character *)(r))->vbase)
#define RIDER_WRECKER(r)        (*(Wrecker **)((u8 *)(r) + 0x24c))
#define RIDER_MALE(r)           (*(s32 *)((u8 *)(r) + 0x268))   /* Init's */
#define RIDER_FIELD_270(r)      (*(s32 *)((u8 *)(r) + 0x270))
#define RIDER_FLOAT(r, off)     (*(float *)((u8 *)(r) + (off)))
#define RIDER_BYTE(r, off)      ((u8 *)(r) + (off))
#define RIDER_ARM_RIGHT(r)      (*(Character **)((u8 *)(r) + 0x4dc))    /* the first person
                                                                           arms (or NULL) */
#define RIDER_ARM_LEFT(r)       (*(Character **)((u8 *)(r) + 0x4e0))
#define RIDER_WEIGHTS_A(r)      ((float *)((u8 *)(r) + 0x4f4))  /* [0x18] */
#define RIDER_WEIGHTS_B(r)      ((float *)((u8 *)(r) + 0x554))  /* [0x18] */

/* the overlay manager's (QuadzillaOverlayManager) per-player overlays at +0x230 */
#define OVERLAYS_230(o, i)      ((GameObject *)((QuadzillaOverlayManager *)(o))->bestLapTexts[i])

/* the vector header (static initializer 0x0044f010) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7350 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7360 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7370 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7380 */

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

/* v at length 1, its w kept (VU0 RSQRT; inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = !(d <= 0.0f) ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* 0x001f6120 (180 B) one racer, nothing loaded */
QuadzillaRacers *QuadzillaRacers_ctor(QuadzillaRacers *self)
{
    s32 i;

    GameObject_ctor(&self->base, 1);
    self->base.vptr = RACERS_VTABLE;
    self->field_b0 = 0;
    self->vehicles = NULL;
    self->ghosts = NULL;
    self->riders = NULL;
    self->ghostRiders = NULL;
    for (i = 0; i < 4; i++) {
        self->steer[i] = NULL;
        self->lean[i] = NULL;
        self->turn[i] = NULL;
        self->tilt[i] = NULL;
    }
    self->field_84 = 1;
    self->count = 1;
    self->field_8c = 0;
    self->field_90 = 0;
    self->field_94 = 0;
    self->dt = 0.0f;
    self->grid = NULL;
    self->plateMaterial = -1;
    return self;
}

/* 0x001f61e0 (368 B) the axes and the lists freed (the quads and riders
   are children) */
QuadzillaRacers *QuadzillaRacers_dtor(QuadzillaRacers *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = RACERS_VTABLE;
        for (i = 0; i < 4; i++) {
            if (self->steer[i] != NULL)
                ControlAxis_dtor(self->steer[i], 1);
            if (self->lean[i] != NULL)
                ControlAxis_dtor(self->lean[i], 1);
            if (self->turn[i] != NULL)
                ControlAxis_dtor(self->turn[i], 1);
            if (self->tilt[i] != NULL)
                ControlAxis_dtor(self->tilt[i], 1);
        }
        if (self->vehicles != NULL)
            Mem_Free(self->vehicles, kFile, 67);
        if (self->ghosts != NULL)
            Mem_Free(self->ghosts, kFile, 68);
        if (self->riders != NULL)
            Mem_Free(self->riders, kFile, 69);
        if (self->ghostRiders != NULL)
            Mem_Free(self->ghostRiders, kFile, 70);
        if (self->grid != NULL)
            Mem_Free(self->grid, kFile, 71);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001f6350 (572 B) count racers for the event: the lists, the grid (in
   order online, else each place swapped at random with the ones after
   it), then everything loaded. NULL when that fails */
QuadzillaRacers *QuadzillaRacers_Init(QuadzillaRacers *self, QuadzillaEvent *event,
                                      QuadzillaScene *scene, struct Terrain *terrain, s32 count)
{
    s32 k;
    s32 *grid;
    s32 j;
    s32 *b;
    s32 n;
    s32 *a;
    s32 i;
    s32 t;

    self->event = event;
    self->count = count;
    self->riders = (void **)Mem_Calloc(self->count, 4, kFile, 88);
    self->vehicles = (QuadzillaVehicle **)Mem_Calloc(self->count, 4, kFile, 89);
    for (i = 0; i < self->count; i++) {
        self->riders[i] = NULL;
        self->vehicles[i] = NULL;
    }
    self->grid = (s32 *)Mem_Calloc(self->count, 4, kFile, 94);
    if (SETTINGS()->mode == 2) {
        self->ghostRiders = (void **)Mem_Calloc(self->count, 4, kFile, 98);
        self->ghosts = (QuadzillaVehicle **)Mem_Calloc(self->count, 4, kFile, 99);
    }
    grid = self->grid;
    for (k = 0; k < self->count; k++)
        *grid++ = k + 1;
    if (!SETTINGS()->network) {
        a = self->grid;
        n = self->count - 1;
        for (i = 0; i < n; i++, a++) {
            for (b = a + 1, j = i + 1; j < self->count; b++, j++) {
                if ((float)rand() * 4.656613e-10f > 0.5f) {
                    t = *a;
                    *a = *b;
                    *b = t;
                }
            }
        }
    }
    self = (!(!QuadzillaRacers_Load(self, self->event, scene, terrain))) ? self : NULL;
    return self;
}

/* 0x001f6590 (168 B) the quads' (and ghosts') colour on */
void QuadzillaRacers_EnableColor(QuadzillaRacers *self)
{
    s32 i;

    for (i = 0; i < self->count; i++)
        QuadzillaVehicle_EnableColor(self->vehicles[i]);
    if (self->ghosts != NULL) {
        for (i = 0; i < self->count; i++)
            QuadzillaVehicle_EnableColor(self->ghosts[i]);
    }
}

/* 0x001f6640 (1560 B) racer i's recorder told what to record of src and
   play back into dst: the quad's place, heading and up, its body's
   velocity and yaw spin, the steering, the wheels, the rider's pose and
   fall, the engine */
void QuadzillaRacers_AddToReplay(QuadzillaRacers *self, QuadzillaVehicle *src,
                                 QuadzillaVehicle *dst, s32 i)
{
    (void)0; (void)0; (void)0; (void)0; 
    SimpleVCR *vcr = self->event->replays[i];
    s32 k;

    if (vcr == NULL)
        return;
    SimpleVCR_AddFloat(1000.0f, 0.0f, 0.0f, vcr, &src->pos.x, &dst->pos.x, 0, 1);
    SimpleVCR_AddFloat(1000.0f, 0.0f, 0.0f, vcr, &src->pos.y, &dst->pos.y, 0, 1);
    SimpleVCR_AddFloat(1000.0f, 0.0f, 0.0f, vcr, &src->pos.z, &dst->pos.z, 0, 1);
    SimpleVCR_AddFloat(500.0f, 0.0f, 0.0f, vcr, &src->dir.x, &dst->dir.x, 0, 1);
    SimpleVCR_AddFloat(500.0f, 0.0f, 0.0f, vcr, &src->dir.y, &dst->dir.y, 0, 1);
    SimpleVCR_AddFloat(500.0f, 0.0f, 0.0f, vcr, &src->dir.z, &dst->dir.z, 0, 1);
    SimpleVCR_AddFloat(500.0f, 0.0f, 0.0f, vcr, &src->up.x, &dst->up.x, 0, 1);
    SimpleVCR_AddFloat(500.0f, 0.0f, 0.0f, vcr, &src->up.y, &dst->up.y, 0, 1);
    SimpleVCR_AddFloat(500.0f, 0.0f, 0.0f, vcr, &src->up.z, &dst->up.z, 0, 1);
    SimpleVCR_AddFloat(10.0f, 0.0f, 0.0f, vcr, &src->base.base.body->velocity.x, &dst->base.base.body->velocity.x, 0, 1);
    SimpleVCR_AddFloat(10.0f, 0.0f, 0.0f, vcr, &src->base.base.body->velocity.y, &dst->base.base.body->velocity.y, 0, 1);
    SimpleVCR_AddFloat(10.0f, 0.0f, 0.0f, vcr, &src->base.base.body->velocity.z, &dst->base.base.body->velocity.z, 0, 1);
    SimpleVCR_AddFloat(10.0f, 0.0f, 0.0f, vcr, &src->base.base.body->spin.y, &dst->base.base.body->spin.y, 0, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->base.base.steerAngle, &dst->base.base.steerAngle, 0, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->base.base.steer, &dst->base.base.steer, 0, 1);
    for (k = 0; k < 4; k++) {
        SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->field_7b0[k].x, &dst->field_7b0[k].x, 0, 1);
        SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->field_7b0[k].y, &dst->field_7b0[k].y, 0, 1);
        SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->field_7b0[k].z, &dst->field_7b0[k].z, 0, 1);
        SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->base.base.tires[k]->spin, &dst->base.base.tires[k]->spin, 0, 1);
    }
    SimpleVCR_AddByte(vcr, RIDER_BYTE(src->rider, 0x408), RIDER_BYTE(dst->rider, 0x408), 1);
    SimpleVCR_AddByte(vcr, RIDER_BYTE(src->rider, 0x4e4), RIDER_BYTE(dst->rider, 0x4e4), 1);
    SimpleVCR_AddByte(vcr, RIDER_BYTE(src->rider, 0x40c), RIDER_BYTE(dst->rider, 0x40c), 1);
    SimpleVCR_AddByte(vcr, RIDER_BYTE(src->rider, 0x410), RIDER_BYTE(dst->rider, 0x410), 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &RIDER_FLOAT(src->rider, 0x3fc), &RIDER_FLOAT(dst->rider, 0x3fc), 0, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &RIDER_FLOAT(src->rider, 0x400), &RIDER_FLOAT(dst->rider, 0x400), 0, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &RIDER_FLOAT(src->rider, 0x3c4), &RIDER_FLOAT(dst->rider, 0x3c4), 0, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &RIDER_FLOAT(src->rider, 0x3c8), &RIDER_FLOAT(dst->rider, 0x3c8), 0, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &RIDER_FLOAT(src->rider, 0x3cc), &RIDER_FLOAT(dst->rider, 0x3cc), 0, 1);
    SimpleVCR_AddByte(vcr, (u8 *)&src->wreckState, (u8 *)&dst->wreckState, 1);
    SimpleVCR_AddFloat(1.0f, 0.0f, 0.0f, vcr, &RIDER_WRECKER(src->rider)->motionSet, &RIDER_WRECKER(dst->rider)->motionSet, 0, 1);
    SimpleVCR_AddInt(vcr, &RIDER_WRECKER(src->rider)->motion, &RIDER_WRECKER(dst->rider)->motion,
                     0, 1.0f, 0, 0, 1);
    SimpleVCR_AddFloat(1.0f, 0.0f, 0.0f, vcr, &src->base.base.engine->field_4c, &dst->base.base.engine->field_4c, 0, 1);
    SimpleVCR_AddByte(vcr, (u8 *)&src->onGround, (u8 *)&dst->onGround, 1);
    SimpleVCR_AddFloat(100.0f, 0.0f, 0.0f, vcr, &src->base.base.engine->throttle, &dst->base.base.engine->throttle, 0, 1);
}

/* the vehicle seen as its race-status interface (a second base at +0x30) */
struct QRV_Pad30 { u8 pad_[0x30]; };
struct QRV_Iface : QRV_Pad30, RaceStatusVehicleInterface {};

/* a rider seen as its game object: a virtual base (the pointer at +0) */
struct QRV_GoBase { u8 pad_[4]; };
struct QRV_Rider : virtual QRV_GoBase {};
#define RIDER_GO(r) ((GameObject *)(QRV_GoBase *)(QRV_Rider *)(r))

/* 0x001f6c60 (3696 B) the riders (from "rider\textures\": the man's and
   the woman's packs, the players' colours, the computer riders'
   materials), then the quads (each one's pack, placed on its start; the
   computer's drivers), their numbers, the ghosts linked to their
   players' records; all made children, recorded for the replays. The
   game's load timings kept. 1 */
int QuadzillaRacers_Load(QuadzillaRacers *self, QuadzillaEvent *event, QuadzillaScene *scene,
                         struct Terrain *terrain)
{
    s32 zero;
    QuadzillaSettings *settings;
    QuadzillaVehicle *v;
    Vec4 pos;
    Vec4 dir;
    char pack[0x40];
    char maleRider[0x40];
    char femaleRider[0x40];
    char savedPath[0x110];
    TextureMap *tex[9];
    char tread[0x40];
    char name[0x80];
    char plates[0x40];
    const char *bikes;
    s32 i;
    s32 ghost;
    s32 swizzle;
    s32 type;
    s32 quad;
    s32 n;

    VU0_SET_DEFAULT(&pos);
    VU0_SET_DEFAULT(&dir);
    ghost = SETTINGS()->mode == 2;
    QuadzillaGame_LoadRiderMotions(GAME());
    GAME()->ridersLoadStart = (float)Timer_Ms();
    strcpy(savedPath, g_texturePath);
    strcpy(g_texturePath, "rider\\textures\\");
    ResourcePack_Mark(0x40, event);
    zero = 0;
    self->field_b0 = zero;
    snprintf(maleRider, 0x40, "%smrider", g_riderDir);
    snprintf(femaleRider, 0x40, "%sfrider", g_riderDir);
    ResourcePack_Open(maleRider, 0, 0, 0, 1, 0, 0);
    ResourcePack_Open(femaleRider, 0, 0, 0, 1, 0, 0);
    for (i = 0; i < self->count; i++)
        self->riders[i] = QuadzillaRacers_CreateRider(self, scene, event, i);
    if (ghost)
        QuadzillaRacers_CreateGhostRiders(self);
    ResourcePack_Close(femaleRider, 0, 0, 0);
    ResourcePack_Close(maleRider, 0, 0, 0);

    /* the players' colours (the textures held while their materials are
       made) */
    snprintf(pack, 0x40, "%srider_mt", g_riderDir);
    ResourcePack_Open(pack, 0, 0, 0, 0, 0, 0);
    tex[0] = PSXTexMap_Load("rider\\textures\\dirtboot", TEXFMT_8888, 0);
    tex[1] = PSXTexMap_Load("rider\\textures\\dirtpant", TEXFMT_8888, 0);
    tex[2] = PSXTexMap_Load("rider\\textures\\dirtshirt", TEXFMT_8888, 0);
    tex[3] = PSXTexMap_Load("rider\\textures\\dirtsleeve", TEXFMT_8888, 0);
    tex[4] = PSXTexMap_Load("rider\\textures\\dirt250rm1", TEXFMT_8888, 0);
    tex[5] = PSXTexMap_Load("rider\\textures\\dirt250rm2", TEXFMT_8888, 0);
    tex[6] = PSXTexMap_Load("rider\\textures\\dirtgoggle", TEXFMT_8888, 0);
    tex[7] = PSXTexMap_Load("rider\\textures\\dirtboot02", TEXFMT_8888, 0);
    tex[8] = PSXTexMap_Load("rider\\textures\\helmetspecular01", TEXFMT_8888, 0);
    n = SETTINGS()->network ? self->count : self->event->players;
    for (i = 0; i < n; i++)
        QuadzillaRacers_SetRiderMaterials(self, i);
    swizzle = g_texSwizzle8;
    g_texSwizzle8 = 0;
    RetrieveTweak_Run(NULL);
    g_texSwizzle8 = swizzle;
    ResourcePack_Close(pack, 0, 0, 0);
    if (!SETTINGS()->network) {
        for (i = n; i < self->count; i++) {
            QuadzillaRacers_SetRiderMaterials(self, i);
            snprintf(pack, 0x40, "%s%smt_AI%02d", g_riderDir,
                     SETTINGS()->aiRiders[i] < AI_FEMALE ? "ai_mat_m\\" : "ai_mat_f\\",
                     SETTINGS()->aiRiders[i]);
            ResourcePack_Open(pack, 0, 0, 0, 0, 0, 0);
            RetrieveTweak_Run(NULL);
            ResourcePack_Close(pack, 0, 0, 0);
        }
    }
    strcpy(g_texturePath, savedPath);
    for (i = 0; i < 9; i++)
        TEX_RELEASE(tex[i]);
    GAME()->ridersLoadEnd = (float)Timer_Ms();

    /* the quads */
    GAME()->quadsLoadStart = (float)Timer_Ms();
    snprintf(tread, 0x40, "%sTread", g_quadDir);
    ResourcePack_Open(tread, 0, 0, 0, 1, 0, 0);
    ResourcePack_Mark(0x80, event);
    zero = 0;
    self->field_b0 = zero;
    snprintf(name, 0x80, "%squadnumberplate", g_texturePath);
    self->plateMaterial = NamedTable_FindIndex(g_materialTable, name, 1);
    for (i = 0; i < self->count; i++) {
        type = SETTINGS()->eventType;
        if (type == EVENT_LONG_ENDURO || type == EVENT_SHORT_ENDURO) {
            VEC4_SET(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
            dir = s_axisZ;
        } else {
            QuadzillaRacers_StartPosition(self, &pos, &dir, event, i + 1, terrain);
        }
        settings = SETTINGS();
        if (settings->eventType == EVENT_HOCKEY) {
            quad = settings->teams[i] == 0 ? settings->field_49c : settings->field_4a0;
            if (quad != SETTINGS()->quads[i])
                SETTINGS()->quads[i] = quad;
        }
        bikes = SETTINGS()->quads[i] < FIRST_QUADS_B ? g_bikesADir : g_bikesBDir;
        snprintf(pack, 0x40, "%satv%02d", bikes, SETTINGS()->quads[i]);
        ResourcePack_Open(pack, 0, 0, 0, 1, 0, 0);
        self->vehicles[i] = QuadzillaRacers_CreateVehicle(self, scene, terrain, &pos, &dir, event,
                                                          SETTINGS()->quads[i], i);
        if (ghost && i < self->event->players)
            self->ghosts[i] = QuadzillaRacers_CreateGhost(self, i);
        ResourcePack_Close(pack, 0, 0, 0);
        bikes = SETTINGS()->quads[i] < FIRST_QUADS_B ? g_bikesADir : g_bikesBDir;
        snprintf(pack, 0x40, "%satv%02d_mt", bikes, SETTINGS()->quads[i]);
        ResourcePack_Open(pack, 0, 0, 0, 1, 0, 0);
        RetrieveTweak_Run(NULL);
        ResourcePack_Close(pack, 0, 0, 0);
    }
    ResourcePack_Close(tread, 0, 0, 0);
    if (SETTINGS()->network)
        RaceStatus_NumberPositions(event->iface.status);
    snprintf(plates, 0x40, "%sPlates", g_quadDir);
    ResourcePack_Open(plates, 0, 0, 0, 1, 0, 0);
    QuadzillaRacers_SetNumbers(self, -1);
    RetrieveTweak_Run(NULL);
    ResourcePack_Close(plates, 0, 0, 0);
    GAME()->quadsLoadEnd = (float)Timer_Ms();

    if (ghost) {
        for (i = 0; i < self->event->players; i++) {
            v = self->ghosts[i];
            self->ghosts[i]->base.base.driver = (u64 *)RaceStatus_AddLinked(
                self->event->iface.status, (RaceRecord *)self->vehicles[i]->base.base.driver,
                (RaceStatusVehicleInterface *)(QRV_Iface *)v, RECF_OUT);
        }
    }
    for (i = 0; i < self->count; i++) {
        QuadzillaVehicle_SetRider(self->vehicles[i], self->riders[i]);
        GameObject_AddChild(&self->base, &self->vehicles[i]->base.base.base, 0xffffffff);
        GameObject_AddChild(&self->base,
                            RIDER_GO(self->riders[i]),
                            0xffffffff);
        if (self->vehicles[i]->base.effects != NULL)
            GameObject_AddChild(&self->base, self->vehicles[i]->base.effects, ~0x400u);
        if (ghost) {
            QuadzillaVehicle_SetRider(self->ghosts[i], self->ghostRiders[i]);
            GameObject_AddChild(&self->base, &self->ghosts[i]->base.base.base, 0xffffffff);
            GameObject_AddChild(&self->base,
                                RIDER_GO(self->ghostRiders[i]),
                                0xffffffff);
            GameObject_AddChild(&self->base, self->ghosts[i]->base.effects, ~0x400u);
            QuadzillaRacers_AddToReplay(self, self->vehicles[i], self->ghosts[i], i);
        } else {
            QuadzillaRacers_AddToReplay(self, self->vehicles[i], self->vehicles[i], i);
        }
        /* online only this console's racer is driven here */
        if (SETTINGS()->network && i != SETTINGS()->local.id) {
            GO_CALL(self->vehicles[i], GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
                &self->vehicles[i]->base.base.base);
            GO_CALL(RIDER_VBASE(self->riders[i]), GO_SLOT_DEACTIVATE_TREE,
                    void (*)(GameObject *))(RIDER_VBASE(self->riders[i]));
        }
    }
    return 1;
}

/* 0x001f7ad0 (264 B) racer i's quad (-1: each one's) and its ghost given
   its number ("quadnumber<n>" for "quadnumberplate") */
void QuadzillaRacers_SetNumbers(QuadzillaRacers *self, s32 i)
{
    QuadzillaVehicle *v;
    char name[0x80];
    s32 last;
    s32 id;

    last = i;
    if (i == -1) {
        i = 0;
        last = self->count - 1;
    }
    for (; i <= last; i++) {
        v = self->vehicles[i];
        snprintf(name, 0x80, "%squadnumber%d", g_texturePath, SETTINGS()->racerNumbers[i]);
        id = NamedTable_FindIndex(g_materialTable, name, 1);
        RenderableObject_ReplaceMaterial((RenderableObject *)v->character->model,
                                         self->plateMaterial, id);
        if (self->ghosts != NULL)
            RenderableObject_ReplaceMaterial((RenderableObject *)self->ghosts[i]->character->model,
                                             self->plateMaterial, id);
    }
}

/* 0x001f7be0 (172 B) racer i's rider (-1: each one's) and its ghost's
   given the racer's colours */
void QuadzillaRacers_SetRiderMaterials(QuadzillaRacers *self, s32 i)
{
    s32 last;

    last = i;
    if (i == -1) {
        i = 0;
        last = self->count - 1;
    }
    for (; i <= last; i++) {
        QuadzillaRacers_ApplyRiderMaterials(self, self->riders[i], i);
        if (self->ghostRiders != NULL)
            QuadzillaRacers_ApplyRiderMaterials(self, self->ghostRiders[i], i);
    }
}

/* a rider's first-person arms (the rider's fields at +0x4dc / +0x4e0) */
struct RiderArmsView {
    u8         pad0[0x4dc];
    Character *armRight;                /* +0x4dc */
    Character *armLeft;                 /* +0x4e0 */
};

/* 0x001f7c90 (544 B) the rider's seven default materials (the man's or the
   woman's) swapped for racer i's (hockey: its team's); the first person
   arms' sleeve and glove too (the racer's, even in hockey) */
void QuadzillaRacers_ApplyRiderMaterials(QuadzillaRacers *self, void *rider, s32 i)
{
    RiderArmsView *r = (RiderArmsView *)rider;
    s32 k;
    RenderableObject *model;
    s32 to;
    s32 from;

    if (r != NULL) {
        model = (RenderableObject *)RIDER_MODEL(r);
        for (k = 0; k < 7; k++) {
            if (SETTINGS()->eventType == EVENT_HOCKEY)
                to = SETTINGS()->teams[i] == 0 ? SETTINGS()->hockeyRed[k] : SETTINGS()->hockeyBlue[k];
            else
                to = SETTINGS()->riderMaterials[i][k];
            from = !(SETTINGS()->male[i] != 0) ? SETTINGS()->femaleDefault[k] : SETTINGS()->maleDefault[k];
            RenderableObject_ReplaceMaterial(model, from, to);
        }
        if (r->armLeft != NULL) {
            RenderableObject_ReplaceMaterial((RenderableObject *)r->armLeft->model,
                                             (SETTINGS()->male[i] != 0) ? SETTINGS()->maleDefault[2] : SETTINGS()->femaleDefault[2],
                                             SETTINGS()->riderMaterials[i][2]);
            RenderableObject_ReplaceMaterial((RenderableObject *)r->armLeft->model,
                                             (SETTINGS()->male[i] != 0) ? SETTINGS()->maleDefault[6] : SETTINGS()->femaleDefault[6],
                                             SETTINGS()->riderMaterials[i][6]);
        }
        if (r->armRight != NULL) {
            RenderableObject_ReplaceMaterial((RenderableObject *)r->armRight->model,
                                             (SETTINGS()->male[i] != 0) ? SETTINGS()->maleDefault[2] : SETTINGS()->femaleDefault[2],
                                             SETTINGS()->riderMaterials[i][2]);
            RenderableObject_ReplaceMaterial((RenderableObject *)r->armRight->model,
                                             (SETTINGS()->male[i] != 0) ? SETTINGS()->maleDefault[6] : SETTINGS()->femaleDefault[6],
                                             SETTINGS()->riderMaterials[i][6]);
        }
    }
}

/* 0x001f7eb0 (232 B) the quads, riders and arms fully opaque again */
void QuadzillaRacers_Unfade(QuadzillaRacers *self)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        RenderableObject_ExchangeW190((RenderableObject *)self->vehicles[i]->character->model, 1.0f);
        RenderableObject_ExchangeW190((RenderableObject *)RIDER_MODEL(self->vehicles[i]->rider), 1.0f);
        if (RIDER_ARM_RIGHT(self->vehicles[i]->rider) != NULL) {
            RenderableObject_ExchangeW190(
                (RenderableObject *)RIDER_ARM_RIGHT(self->vehicles[i]->rider)->model, 1.0f);
            RenderableObject_ExchangeW190(
                (RenderableObject *)RIDER_ARM_LEFT(self->vehicles[i]->rider)->model, 1.0f);
        }
    }
}

/* 0x001f7fa0 (16 B) vtable slot 12: the step kept for the riders */
int QuadzillaRacers_Tick(QuadzillaRacers *self, float dt)
{
    self->dt = dt;
    return GameObject_Tick(&self->base, dt);
}

/* 0x001f7fb0 (304 B) vtable slot 14: unpaused, with one camera (or the
   first), the riders posed on their quads (online the ones playing; the
   ghosts' too) */
int QuadzillaRacers_PrepareGeom(QuadzillaRacers *self)
{
    s32 i;

    if (GAME()->base.base.paused == 0 &&
        (GAME()->base.base.cameraCount == 1 || GAME()->base.base.curCamera == 1)) {
        for (i = 0; i < self->count; i++) {
            if (!SETTINGS()->network || SETTINGS()->padUsed[i]) {
                QuadzillaVehicle_TickRider(self->vehicles[i], self->dt);
                QuadzillaVehicle_UpdateRider(self->vehicles[i]);
            }
        }
        if (SETTINGS()->mode == 2) {
            for (i = 0; i < self->count; i++) {
                QuadzillaVehicle_TickRider(self->ghosts[i], self->dt);
                QuadzillaVehicle_UpdateRider(self->ghosts[i]);
            }
        }
    }
    return GameObject_PrepareGeom(&self->base);
}

/* 0x001f80e0 (808 B) each racer (online the ones playing) back on its
   start, respawned out of the ghosting, the rider's pose reset; hold:
   kept there (only falling, no turning). The computer's a random head
   start (0 .. 0.2 s), the heading arrow only in the enduros. 1 */
int QuadzillaRacers_ResetToStart(QuadzillaRacers *self, QuadzillaEvent *event, s32 hold)
{
    Vec4 pos;
    Vec4 dir;
    s32 type;
    s32 i;
    s32 k;

    VU0_SET_DEFAULT(&pos);
    VU0_SET_DEFAULT(&dir);
    for (i = 0; i < self->count; i++) {
        if (SETTINGS()->network && !SETTINGS()->padUsed[i])
            continue;
        QuadzillaRacers_StartPosition(self, &pos, &dir, event, i + 1,
                                      self->event->scene->base.terrain);
        self->vehicles[i]->startPos = pos;
        self->vehicles[i]->startDir = dir;
        self->vehicles[i]->startUp = s_axisY;
        self->vehicles[i]->takeoffPos = pos;
        QuadzillaVehicle_Respawn(self->vehicles[i], 0);
        QuadzillaVehicle_EndGhost(self->vehicles[i]);
        for (k = 0; k < 0x18; k++) {
            RIDER_WEIGHTS_A(self->vehicles[i]->rider)[k] = 1.0f;
            RIDER_WEIGHTS_B(self->vehicles[i]->rider)[k] = 1.0f;
            RIDER_FIELD_270(self->vehicles[i]->rider) = 0;
        }
        if (hold) {
            PhysicsRigidBody_SetMoveAxes(self->vehicles[i]->base.base.body, 0, 1, 0);
            PhysicsRigidBody_SetSpinAxes(self->vehicles[i]->base.base.body, 1, 0, 1);
        }
        if (self->vehicles[i]->base.base.driver[1] & RECF_AI)
            self->vehicles[i]->field_a00 = (float)rand() * 4.656613e-10f * 0.2f;
        type = SETTINGS()->eventType;
        if (type == EVENT_LONG_ENDURO || type == EVENT_SHORT_ENDURO) {
            if (self->vehicles[i]->arrow != NULL)
                ST_CALL(self->vehicles[i]->arrow, ST_SLOT_ACTIVATE);
        } else {
            if (self->vehicles[i]->arrow != NULL)
                ST_CALL(self->vehicles[i]->arrow, ST_SLOT_DEACTIVATE);
        }
        self->vehicles[i]->base.base.placing = 0;
        self->vehicles[i]->dirt = 0;
    }
    return 1;
}

/* a += b, a -= b over x, y and z (inlined) */
static inline V4 &operator+=(V4 &a, const V4 &b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}
static inline V4 &operator-=(V4 &a, const V4 &b)
{
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    return a;
}

/* the player start of the event's scene, read through it */
#define EVENT_START(event)      ((QuadzillaPlayerStart *)(event)->scene->base.start)

/* 0x001f8410 (2760 B) the start of the slot'th racer (its grid place g):
   the scene's start g when there is one (on the ground's level, y 0),
   else by the event:
   - the enduros: 4.66 ft behind the scene's start, g spaces across (or,
     with field_36c, behind the last gate; the terrain's middle; the
     origin), put on the ground;
   - objective and free ride: the same from the scene's start, on the
     ground first;
   - the others: 4.66 ft behind the track's start gate (the scene's
     start), the spaces across toward the side the track first turns
     away from */
void QuadzillaRacers_StartPosition(QuadzillaRacers *self, Vec4 *pos, Vec4 *dir,
                                   QuadzillaEvent *event, s32 slot, struct Terrain *terrain)
{
    Track *track = event->iface.track;
    __typeof__(event->iface.status) status = event->iface.status;
    QuadzillaPlayerStart *start = EVENT_START(event);
    GateClass *gate;
    TrackNode *nodes;
    V4 perp, base;
    float spacing;
    float side;
    float off;
    float g;
    s32 grid = self->grid[slot - 1];

    switch (SETTINGS()->eventType) {
    case EVENT_NATIONAL:
    case EVENT_STADIUM:
    case EVENT_SUPERCROSS:
    case EVENT_TRAINING:
    case EVENT_KING_OF_THE_HILL:
    case EVENT_TAG:
    case EVENT_HOCKEY:
    case EVENT_TREASURE_HUNT:
        if (track != NULL && track->gates[0] != NULL) {
            pos->x = track->gates[0]->pos.x;
            pos->z = track->gates[0]->pos.z;
            pos->y = 0.0f;
            dir->x = track->gates[0]->dir.x;
            dir->z = track->gates[0]->dir.z;
            dir->y = 0.0f;
        } else {
            if (grid < start->count) {
                *pos = start->positions[grid];
                Vec4_Normalize(dir, &start->directions[grid]);
                pos->y = 0.0f;
                return;
            }
            *pos = start->base.pos;
            Vec4_Normalize(dir, &start->base.dir);
            pos->y = 0.0f;
        }
        /* across to the side away from the track's first turn */
        if (track != NULL) {
            if (!(track->start->nodes == NULL || track->start->nodes->next == NULL || track->start->nodes->next->next == NULL)) {
                V4M a, b;

                Track_Direction(track, track->start->nodes, &a);
                Track_Direction(track, track->start->nodes->next, &b);
                V4M c;

                c.SetCross(a, b);
                side = (c.y > 0.0f) ? -1.0f : 1.0f;
            } else {
                side = -1.0f;
            }
        } else {
            side = -1.0f;
        }
        perp = V4(dir->z, 0.0f, -dir->x, 1.0f);
        off = (float)grid - (float)self->count * 0.5f;
        spacing = self->event->riderSpacing;
        (V4 &)*pos += -(V4 &)*dir * 4.66f + perp * spacing * off * side;
        break;
    case EVENT_OBJECTIVE:
    case EVENT_FREE_RIDE:
        *pos = EVENT_START(event)->base.pos;
        Terrain_GetGround(terrain, pos, NULL, 0, NULL);
        Vec4_Normalize(dir, &EVENT_START(event)->base.dir);
        if (grid < start->count) {
            *pos = start->positions[grid];
            Vec4_Normalize(dir, &start->directions[grid]);
            pos->y = 0.0f;
        } else {
            (V4 &)*pos -= (V4 &)*dir * 4.66f;
            perp = V4(dir->z, 0.0f, -dir->x, 1.0f);
            base = (V4 &)*pos - perp * self->event->riderSpacing;
            perp = V4(dir->z, 0.0f, -dir->x, 1.0f) * self->event->riderSpacing;
            (V4 &)*pos = base + perp * ((float)grid);
        }
        break;

    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        if (SETTINGS()->field_36c == 0) {
            g = (float)grid;
            *pos = EVENT_START(event)->base.pos;
            Vec4_Normalize(dir, &EVENT_START(event)->base.dir);
            if (grid < start->count) {
                *pos = start->positions[grid];
                Vec4_Normalize(dir, &start->directions[grid]);
                pos->y = 0.0f;
                return;
            }
            (V4 &)*pos -= (V4 &)*dir * 4.66f;
            perp.x = dir->z * self->event->riderSpacing;
            perp.y = 0.0f;
            perp.z = -dir->x * self->event->riderSpacing;
            base.x = pos->x - perp.x;
            base.y = pos->y;
            base.z = pos->z - perp.z;
            pos->x = base.x + perp.x * g;
            pos->y = base.y;
            pos->z = base.z + perp.z * g;
        } else if (!(status == NULL || (gate = (GateClass *)RS_PTR(status, 0x6c)) == NULL)) {
            if (grid < start->count) {
                *pos = start->positions[grid];
                Vec4_Normalize(dir, &start->directions[grid]);
                pos->y = 0.0f;
                return;
            }
            {
                float gateOff = self->event->riderSpacing * ((float)grid - (float)self->count * 0.5f);
                while (*(GateClass **)&gate->field_88 != NULL)
                    gate = *(GateClass **)&gate->field_88;
                pos->x = gate->pos.x + gate->dir.x * 10.0f + gate->dir.z * gateOff;
                pos->y = gate->pos.y;
                pos->z = (gate->pos.z + gate->dir.z * 10.0f) - gate->dir.x * gateOff;
                *dir = gate->dir;
            }
        } else {
            if (terrain != NULL) {
                if (grid < start->count) {
                    *pos = start->positions[grid];
                    Vec4_Normalize(dir, &start->directions[grid]);
                    pos->y = 0.0f;
                    return;
                }
                pos->x = terrain->boundsMin.x +
                         (terrain->boundsMax.x - terrain->boundsMin.x) * 0.5f +
                         self->event->riderSpacing * ((float)grid - (float)self->count * 0.5f);
                pos->y = 10000.0f;
                pos->z = terrain->boundsMin.z +
                         (terrain->boundsMax.z - terrain->boundsMin.z) * 0.5f;
                Terrain_GetGround(terrain, pos, NULL, 0, NULL);
                *dir = s_axisZ;
            } else {
                if (grid < start->count) {
                    *pos = start->positions[grid];
                    Vec4_Normalize(dir, &start->directions[grid]);
                    pos->y = 0.0f;
                    return;
                }
                pos->x = 0.0f;
                pos->y = 0.0f;
                pos->z = 0.0f;
                pos->w = 1.0f;
                *dir = s_axisZ;
            }
        }
        if (terrain != NULL)
            Terrain_GetGround(terrain, pos, NULL, 0, NULL);
        break;

    }
}

/* 0x001f8ee0 (428 B) the racers' mean position and forward (w 1) */
void QuadzillaRacers_AveragePose(QuadzillaRacers *self, Vec4 *pos, Vec4 *fwd)
{
    Vec4 p;
    Vec4 f;
    Vec4 up;
    s32 i;

    VU0_SET_DEFAULT(&p);
    VU0_SET_DEFAULT(&f);
    VU0_SET_DEFAULT(&up);
    *pos = *fwd = s_origin;
    for (i = 0; i < self->count; i++) {
        SoultreeObject_GetPosition(self->vehicles[i]->base.base.body->model, &p);
        SoultreeObject_GetAxesIn(self->vehicles[i]->base.base.body->model, NULL, &f, &up);
        pos->x += p.x;
        pos->y += p.y;
        pos->z += p.z;
        fwd->x += f.x;
        fwd->y += f.y;
        fwd->z += f.z;
    }
    *(V4 *)pos = *(const V4 *)pos / (float)self->count;
    *(V4 *)fwd = *(const V4 *)fwd / (float)self->count;
}

/* 0x001f9090 (224 B) mode 2: each local player's ghost rider (no axes;
   the player's rider's sex). 0 when one fails */
int QuadzillaRacers_CreateGhostRiders(QuadzillaRacers *self)
{
    void *p;
    s32 i;

    for (i = 0; i < SETTINGS()->players; i++) {
        p = Mem_New(0x600, kFile, 976);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaRider_ctor(p, 1, 1);
        self->ghostRiders[i] = (__typeof__(self->ghostRiders[i]))p;
        if (!QuadzillaRider_Init((struct QuadzillaRider *)self->ghostRiders[i], 0, self->event, self->event->scene, NULL,
                                 NULL, i, RIDER_MALE(self->riders[i])))
            return 0;
    }
    return 1;
}

/* 0x001f9170 (260 B) mode 2: player i's ghost quad (its quad, without a
   body shape), off, its model hidden. A failed Init releases the racers
   (as the original), NULL */
QuadzillaVehicle *QuadzillaRacers_CreateGhost(QuadzillaRacers *self, s32 i)
{
    QuadzillaVehicle *v;
    QuadzillaScene *scene;
    void *p;

    v = (QuadzillaVehicle *)Mem_New(0xa10, kFile, 1000);
    if (v != NULL)
        v = QuadzillaVehicle_ctor(v, 1);
    scene = self->event->scene;
    if (QuadzillaVehicle_Init(v, scene, SETTINGS()->quads[i], 1, &(Vec4 &)s_origin, &(Vec4 &)s_origin, &(Vec4 &)s_origin,
                              scene->base.terrain, NULL, NULL, self->event, i, VEHF_10) == NULL) {
        GO_CALL(self, GO_SLOT_RELEASE, void (*)(QuadzillaRacers *))(self);
        return NULL;
    }
    GO_CALL(v, GO_SLOT_DEACTIVATE, void (*)(QuadzillaVehicle *))(v);
    ST_CALL(v->base.base.body->model, ST_SLOT_DEACTIVATE);
    return v;
}

/* 0x001f9280 (1036 B) racer i's rider; a local player's (online this
   console's, in slot 0) driven by its pad's four axes, bound here
   The (void)0 stand for something the original had here, not known what: MWCC
   never sets the "has a call" byte of a constant's node, it keeps whatever the
   parser's memory held, and so how much was parsed before each axis decides
   which of its constants are loaded ahead of the NextId call. */
void *QuadzillaRacers_CreateRider(QuadzillaRacers *self, QuadzillaScene *scene,
                                  QuadzillaEvent *event, s32 i)
{
    s32 ic0 = 0x3c;
    QuadzillaSettings *s = SETTINGS();
    void *rider;
    void *p;
    s32 male = s->male[i];
    s32 remote = s->players <= i;
    s32 slot;

    if (s->network) {
        remote = (i == s->local.id) ? 0 : 1;
        slot = 0;
    } else {
        slot = i;
    }
    if (!remote && (&GAME()->base.base.control->base)->devices[i] != NULL) {
        (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0;
        (void)0; (void)0;
        {
            InputAxisBinding *p2 = (InputAxisBinding *)Mem_New(0x3c, kFile, 1044);
            if (p2 != NULL)
                p2 = ControlAxis_ctor(p2, -1.0f, 1.0f, 0.0f, (void *)ControlInterface_NextId(&GAME()->base.base.control->base), 0.2f, 0);
            self->steer[slot] = p2;
        }
        (void)0; (void)0;
        {
            InputAxisBinding *p2 = (InputAxisBinding *)Mem_New(0x3c, kFile, 1045);
            if (p2 != NULL)
                p2 = ControlAxis_ctor(p2, -1.0f, 1.0f, 0.0f, (void *)ControlInterface_NextId(&GAME()->base.base.control->base), 0.2f, 1);
            self->lean[slot] = p2;
        }
        (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0;
        (void)0; (void)0; (void)0; (void)0; (void)0;
        {
            InputAxisBinding *p2 = (InputAxisBinding *)Mem_New(0x3c, kFile, 1046);
            if (p2 != NULL)
                p2 = ControlAxis_ctor(p2, -2.0f, 2.0f, 0.0f, (void *)ControlInterface_NextId(&GAME()->base.base.control->base), 0.4f, 2);
            self->turn[slot] = p2;
        }
        (void)0;
        {
            InputAxisBinding *p2 = (InputAxisBinding *)Mem_New(0x3c, kFile, 1047);
            if (p2 != NULL)
                p2 = ControlAxis_ctor(p2, -2.0f, 2.0f, 0.0f, (void *)ControlInterface_NextId(&GAME()->base.base.control->base), 0.4f, 5);
            self->tilt[slot] = p2;
        }
        JoystickDevice_BindAxis((JoystickDevice *)GAME()->base.base.control->base.devices[slot], self->steer[slot], 0.01f, 0.01f);
        JoystickDevice_BindAxis((JoystickDevice *)GAME()->base.base.control->base.devices[slot], self->lean[slot], 0.01f, 0.01f);
        JoystickDevice_BindAxis((JoystickDevice *)GAME()->base.base.control->base.devices[slot], self->turn[slot], 0.01f, 0.01f);
        JoystickDevice_BindAxis((JoystickDevice *)GAME()->base.base.control->base.devices[slot], self->tilt[slot], 0.01f, 0.01f);
    }
    rider = (__typeof__(rider))Mem_New(0x600, kFile, 1055);
    if (rider != NULL)
        rider = (__typeof__(rider))QuadzillaRider_ctor(rider, 1, 1);
    if (!QuadzillaRider_Init((struct QuadzillaRider *)rider, 0, event, scene, remote ? NULL : self->steer[slot],
                             remote ? NULL : self->lean[slot], i, male))
        return NULL;
    return rider;
}

/* a new computer driver (inlined) */
static inline VehicleAI *QuadzillaRacers_NewAI(void)
{
    VehicleAI *p = (VehicleAI *)Mem_New(0x430, kFile, 1122);

    if (p != NULL)
        p = VehicleAI_ctor(p, 1);
    return p;
}

/* 0x001f9690 (1728 B) racer i's quad at pos, heading dir, recorded with
   the race status: a player's (online a peer's, flagged absent when no one
   plays it) or the computer's - weaker in an easier championship's
   amateur enduro, national or supercross - with its VehicleAI set up for
   the event */
QuadzillaVehicle *QuadzillaRacers_CreateVehicle(QuadzillaRacers *self, QuadzillaScene *scene,
                                                struct Terrain *terrain, const Vec4 *pos,
                                                const Vec4 *dir, QuadzillaEvent *event,
                                                s32 quad, s32 i)
{
    u32 flags;
    QuadzillaVehicle *v;
    CarEngineModel *eng;
    QuadzillaSettings *s;
    GameObject *obj;
    Vec4 p, d;

    VEC4_COPY_SQD2(&p, pos, &d, dir);
    void *p0;
    float *hp;
    s32 type;
    s32 k;

    flags = QuadzillaSettings_RacerFlags(SETTINGS(), i);
    v = (__typeof__(v))Mem_New(0xa10, kFile, 1085);
    if (v != NULL)
        v = (__typeof__(v))QuadzillaVehicle_ctor((QuadzillaVehicle *)v, 1);
    QuadzillaVehicle_Init(v, scene, quad, 1, &p, &d, &(Vec4 &)s_axisY, terrain, NULL, NULL, event, i,
                          flags);
    if (flags == RECF_AI) {

        /* the computer's */
        s = SETTINGS();
        if (s->keepResults && s->difficulty != 3 && !QuadzillaSettings_IsPro(s) &&
            ((type = SETTINGS()->eventType) == EVENT_SHORT_ENDURO || type == EVENT_NATIONAL ||
             type == EVENT_SUPERCROSS)) {
            eng = v->base.base.engine;
            hp = eng->horsepower;
            {
                s32 n = eng->curveCount;

                for (k = 0; k < n; k++)
                    *hp++ *= 0.925f;
            }
        }
        v->base.base.driver = (u64 *)RaceStatus_AddRacer(
            self->event->iface.status,
            (RaceStatusVehicleInterface *)Base_Of(v, 0x30), 0, -1);
        v->base.base.driver[1] |= RECF_AI;
        obj = VehicleAI_Init(QuadzillaRacers_NewAI(), UPCAST(VehicleAIInterface, 0x40, v), 0);
        v->base.base.ai = (VehicleAI *)DOWNCASTV(8, obj);
        switch (SETTINGS()->eventType) {
        case EVENT_NATIONAL:
        case EVENT_STADIUM:
        case EVENT_SUPERCROSS:
            v->base.base.ai->kind = VAI_KIND_RACE;
            v->base.base.ai->minSpeed = 60.0f;
            break;
        case EVENT_SHORT_ENDURO:
        case EVENT_LONG_ENDURO:
            v->base.base.ai->kind = VAI_KIND_ENDURO;
            v->base.base.ai->minSpeed = 45.0f;
            break;
                case EVENT_OBJECTIVE:
            v->base.base.ai->kind = VAI_KIND_OBJECTIVE;
            break;
}
        switch (SETTINGS()->mode) {
        case 0:
            v->base.base.ai->mode = 1;
            break;
        case 1:
            v->base.base.ai->mode = 2;
            break;
        }
        v->base.base.ai->level = 4;
        v->base.base.ai->track = self->event->iface.track;
        v->base.base.ai->record = (RaceRecord *)v->base.base.driver;
        v->base.base.ai->status = self->event->iface.status;
        if (self->event->iface.track != NULL) {
            v->base.base.ai->leadMax = self->event->iface.track->field_60;
            v->base.base.ai->leadSpeed = self->event->iface.track->field_64;
            v->base.base.ai->field_4c = self->event->iface.track->field_68;
            v->base.base.ai->leadSlow = self->event->iface.track->field_6c;
            v->base.base.ai->leadMin = 35.0f;
        }
        if (SETTINGS()->difficulty != 3)
            v->base.base.ai->flags |= VAIF_LIMIT_SPEED;
        v->base.base.ai->flags |= VAIF_AVOID;
        v->base.base.ai->flags |= VAIF_STAY_ON_TRACK;
        v->base.base.ai->flags |= VAIF_BLEND_SPEED;
        v->base.base.ai->flags |= VAIF_JUMPS;
        if (SETTINGS()->aggressiveAI)
            v->base.base.ai->flags |= VAIF_RAM_PLAYERS;
        if (SETTINGS()->allOutAI)
            v->base.base.ai->flags |= VAIF_ASSIST;
        v->base.base.ai->jumpChance = 10.0f;
        v->base.base.ai->jumpDelay = 10.0f;
        v->base.base.ai->yawGain = 5.0f;
        v->base.base.ai->gasBand = 1.0f;
        v->base.base.ai->brakeBand = 1.0f;
        if (self->event->iface.track != NULL)
            v->base.base.ai->laneMax = self->event->iface.track->field_70;
        else
            v->base.base.ai->laneMax = 3.0f;
        VehicleAI_SetScene(v->base.base.ai, scene);
        v->base.base.ai->lookMax = 60.0f;
        v->base.base.ai->lookMin = 25.0f;
        v->base.base.ai->lookPerDist = 4.0f;
        v->base.base.ai->racerPush = 0.65f;
        v->base.base.ai->preloadScale = 0.05f;
        v->base.base.ai->slopeDot = 0.0f;
        if (v->base.base.ai != NULL)
            GameObject_AddChild(&v->base.base.base, (GameObject *)Base_Of(v->base.base.ai, 8), 0xffffffff);
    } else {
        if (SETTINGS()->network) {
            v->base.base.driver = (u64 *)RaceStatus_AddRacer(
                self->event->iface.status,
                (RaceStatusVehicleInterface *)Base_Of(v, 0x30), 0, -1);
            if (SETTINGS()->local.id == i)
                v->base.base.driver[1] |= DRIVERF_80000 | DRIVERF_HUMAN;
            else
                v->base.base.driver[1] |= DRIVERF_80000 | DRIVERF_REMOTE;
            if (!(SETTINGS()->padUsed[i]))
                v->base.base.driver[1] |= RECF_ABSENT;
        } else {
            v->base.base.driver = (u64 *)RaceStatus_AddRacer(
                self->event->iface.status,
                (RaceStatusVehicleInterface *)Base_Of(v, 0x30), 0, -1);
            v->base.base.driver[1] |= DRIVERF_80000 | DRIVERF_HUMAN;
        }
    }
    return v;
}

/* 0x001f9d50 (312 B) the racer nearest quad ahead of it (along dir), and
   how far (NULL and sqrt(FLT_MAX) for none) */
void QuadzillaRacers_NearestAhead(QuadzillaRacers *self, QuadzillaVehicle *quad,
                                  QuadzillaVehicle **out, float *dist, const Vec4 *dir)
{
    QuadzillaVehicle *v;
    Vec4 d;
    float d2;
    s32 i;

    *out = NULL;
    *dist = 3.4028235e38f;
    VU0_SET_DEFAULT(&d);
    for (i = 0; i < self->count; i++) {
        v = self->vehicles[i];
        if (v == quad)
            continue;
        {
            Vec4 t;
            VEC4_SET(&t, v->pos.x - quad->pos.x, v->pos.y - quad->pos.y, v->pos.z - quad->pos.z, 1.0f);
            d = t;
        }
        d2 =VU0_DOT3(&d, &d);
        if (d2 < *dist && VU0_DOT3(dir, &d) > 0.0f) {
            *out = self->vehicles[i];
            *dist = d2;
        }
    }
    *dist = SQRTF(*dist);
}

/* 0x001f9e90 (196 B) the race held (a menu up) and the quads off; the
   scene's field_64c set; hockey's teams off */
void QuadzillaRacers_DeactivateAll(QuadzillaRacers *self)
{
    struct RaceStatus *rs = self->event->iface.status;
    s32 i;

    if (rs != NULL)
        RS_S32(rs, RS_FLAGS) |= RSF_MENU;
    for (i = 0; i < self->count; i++)
        GO_CALL(self->vehicles[i], GO_SLOT_DEACTIVATE_TREE, void (*)(QuadzillaVehicle *))(
            self->vehicles[i]);
    self->event->scene->field_64c = 1;
    if (SETTINGS()->eventType == EVENT_HOCKEY)
        HockeyEvent_DeactivateTeams((HockeyEvent *)self->event);
}

/* 0x001f9f60 (192 B) DeactivateAll undone */
void QuadzillaRacers_ActivateAll(QuadzillaRacers *self)
{
    struct RaceStatus *rs = self->event->iface.status;
    s32 i;

    if (rs != NULL)
        RS_S32(rs, RS_FLAGS) &= ~RSF_MENU;
    for (i = 0; i < self->count; i++)
        GO_CALL(self->vehicles[i], GO_SLOT_ACTIVATE_TREE, void (*)(QuadzillaVehicle *))(
            self->vehicles[i]);
    self->event->scene->field_64c = 0;
    if (SETTINGS()->eventType == EVENT_HOCKEY)
        HockeyEvent_ActivateTeams((HockeyEvent *)self->event);
}

/* 0x001fa020 (276 B) a lap's replay read back into each racer's
   recorder, its time the racers' (and ghosts') best; the overlays at
   +0x230 hidden */
void QuadzillaRacers_SetReplay(QuadzillaRacers *self, RacerReplay *replay)
{
    GameObject *o;
    s32 i;

    for (i = 0; i < self->count; i++) {
        SimpleVCR_SetData(((QuadzillaEvent *)GAME()->event)->replays[i], replay->data, replay->size);
        REC_LAP_TIME(self->ghosts[i]->base.base.driver) = replay->lapTime;
        self->ghosts[i]->base.base.driver[1] |= RECF_REPLAY;
        REC_LAP_TIME(self->vehicles[i]->base.base.driver) = replay->lapTime;
        self->vehicles[i]->base.base.driver[1] |= RECF_REPLAY;
        o = OVERLAYS_230(self->event->overlays, i);
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428ff0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00429008 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00429018 */
static const void *QuadzillaRacers_typeinfo_bases[] = {      /* 0x00429020 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRacers_typeinfo[2] = { "QuadzillaRacers", QuadzillaRacers_typeinfo_bases };     /* 0x00429038 */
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
void *QuadzillaRacers_vtable[] = {            /* 0x00456660 */
    (void *)QuadzillaRacers_typeinfo, 0, (void *)QuadzillaRacers_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaRacers_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaRacers_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

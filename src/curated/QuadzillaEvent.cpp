/* QuadzillaEvent.cpp - curated reconstruction of TU "QuadzillaEvent.cpp"
 * (0x20e7b0-0x21887f, asserts at 0x42b5a0): QuadzillaEvent (see
 * curated/quadzilla_event.h), the base of the game's events - the level,
 * the racers and their views, the replays, the sounds, the overlays, the
 * race status; the start, the network game's handshakes and exits - and
 * its helpers IndicatorEnabler, ParticleGroupController and
 * StadiumCameraFlashManager; the ContainerList templates it emitted and
 * its interface's thunks close it. The sun flare's TU is before it;
 * ScreenRain.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/psx_network.h"       /* PSXNetwork_PeerAddress */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_network.h" /* QuadzillaNetwork_* */
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController_* */
#include "curated/quadzilla_vehicle.h"
#include "curated/hall_of_fame.h"
#include "curated/ingame_menus.h"      /* Menu_* */
#include "curated/quadzilla_racers.h"
#include "curated/quadzilla_ui_text.h"  /* QuadzillaUI_RacerName */
#include "curated/ui_load_manager.h"    /* QuadzillaUILoadManager_SetState */
#include "curated/psx_camera.h"         /* PSXCamera_* */
#include "curated/psx_audio.h"          /* PSXSoundGroup_*, PSXSoundInterface */
#include "curated/jukebox.h"          /* Jukebox (its music) */
#include "curated/psx_control.h"        /* PSXInputDevice */
#include "curated/sound_emitters.h"     /* AuralScape_*, ResponseEmitter */
#include "curated/simple_vcr.h"         /* SimpleVCR_* */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/screen_text_font.h"   /* ScreenTextFontManager */
#include "curated/search_node.h"        /* SearchPlacement, Search_Insert */
#include "curated/bounding_box_tree.h"  /* DynamicRayCollisionObject_* */
#include "curated/particle_emitter.h"   /* ParticleEmitter */
#include "curated/memory_pool.h"        /* Mem_Check */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/hires_meter.h"        /* Profiler_Section */
#include "curated/track.h"              /* Track */
#include "curated/data_access.h"        /* File_Exists */
#include "curated/eco_system.h"         /* EcoInstance_* */
#include "curated/tire_track.h"         /* TireTrack */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_renderer, g_surfaceShaderList */
#include "curated/vu0.h"
#include "curated/v4.h"                 /* V4: the vector class (the static vectors, built by __sinit) */

/* the engine's, without a header yet */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern s32   g_dat_004a97c0;                    /* 0x004a97c0 the packs kept (never set) */
extern void  AnimatedMap_Update(AnimatedMap *self, s32 layer);                  /* 0x001bdb60 */
extern void  SoultreeObject_Hide(SoultreeObject *self);                         /* 0x00166950 */
extern void  SoultreeObject_Show(SoultreeObject *self);                         /* 0x00166970 */
extern PSXSurfaceShaderList *PSXSurfaceShaderList_ctor(PSXSurfaceShaderList *self); /* 0x001bab60 */
extern VideoFXManager *VideoFXManager_ctor(VideoFXManager *self, int active);   /* 0x001d3a40 */
extern VideoFXManager *VideoFXManager_Init(VideoFXManager *self, s32 viewports); /* 0x001d3b90 */
extern void  VideoFXManager_InitFades(VideoFXManager *self);                    /* 0x001d3d20 */
extern int   SignalSema(int sid);                                               /* 0x0035a1c0 */
extern int   WaitSema(int sid);                                                 /* 0x0035a1e0 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                     /* 0x0036fd20 */

/* QuadzillaSettings.cpp's (not yet curated) */

/* the front end's (not yet curated) */

/* the riders' (QuadzillaRider.cpp), the profiles' (not yet curated) */
extern void  QuadzillaRider_ShowArms(void *self, s32 on);                       /* 0x002d8970 */

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern "C" char *strcat(char *dst, const char *src);                                /* 0x0036f788 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern char  g_audioDir[];                      /* 0x00405590 "audio\" */

/* HallOfFame's (not yet curated) */

/* the network's (QuadzillaNetwork.cpp, not yet curated): the game's
   QuadzillaNetwork (GAME()->network), its mode at +0x60 (NETMODE_*) */
extern void  MGCLNetworkConnection_EndGame(GameObject *self);                 /* 0x003183b0 */
extern int   LanNetworkConnection_EndGame(GameObject *self);                  /* 0x00318e50 */
extern int   Net_GetTime(s32 *ms);                                              /* 0x00397410 */
extern int   Net_SetPlayerActive(s32 handle, s32 on);                           /* 0x0039b2e8 */

extern char  g_tracksDir[];                     /* 0x00406250 "tracks\" */
extern char  g_trackPath[];                     /* 0x00406360 "tracks\<track>\" (Initialize) */
extern char  g_tracksADir[];                    /* 0x00406470 "tracks\TracksA\" */
extern char  g_tracksBDir[];                    /* 0x00406580 "tracks\TracksB\" */
extern char  g_sceneTextureDir[260];               /* 0x00406be0 "textures\": the scene's (its track's) */
extern s32   g_texSwizzle8;                     /* 0x00404868 */
extern char  g_eventPackName[];                 /* 0x004a97d0 the event's pack */
extern s32   g_dat_004a2440;                    /* 0x004a2440 */

static const char kFile[] = "QuadzillaEvent.cpp";
static const char kListFile[] = "ContainerList.h";

/* the vector header (static initializer 0x44f320, not yet curated) */
/* the origin built by __sinit like the other three, but kept as one quadword (not a class object):
   with a class-typed s_origin the 20.0f / 100.0f loads of the ResponseEmitter_Setup call swap */
typedef unsigned int QeQ128 __attribute__((mode(TI)));
static QeQ128 s_origin = *(const QeQ128 *)&(const V4 &)V4(0.0f, 0.0f, 0.0f, 1.0f);    /* 0x004a7530 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7540 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7550 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7560 */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define AUDIO()                 (GAME()->base.base.sound->audio)
#define NET()                   (GAME()->network)
#define QNET()                  ((QuadzillaNetwork *)GAME()->network)
#define NET_S32(off)            (*(s32 *)((u8 *)NET() + (off)))
#define NET_MODE                0x60    /* NETMODE_* */
#define NET_ERROR               0x54    /* 1: the connection failed */
#define NET_PLAYER              0x7a84  /* the local player's racer */
#define NET_MENU                0x7f08  /* a menu up here */
#define NET_START_TIME          0x7f0c  /* the host's start (ms; 0 none) */
#define NET_ILINK_ERROR         0x7f18
#define NET_ONLINE()            (NET_S32(NET_MODE) == NETMODE_ONLINE || NET_S32(NET_MODE) == NETMODE_LAN)

/* QuadzillaSettings (QuadzillaSettings.cpp, not yet curated) */
#define QS_S32(off)             (*(s32 *)((u8 *)GAME()->settings + (off)))
#define QS_U8(off)              (*(u8 *)((u8 *)GAME()->settings + (off)))
#define QS_U8_AT(off, i)        (((u8 *)GAME()->settings + (off))[i])
#define QS_F32(off)             (*(float *)((u8 *)GAME()->settings + (off)))
#define QS_PTR(off)             (*(void **)((u8 *)GAME()->settings + (off)))
#define QS_MODE                 0x000   /* 0, 5: a race; 1 practice; 2 split screen */
#define QS_EVENT_TYPE           0x004   /* EVENT_* */
#define QS_PLAYERS              0x010   /* the local players */
#define QS_EDITING              0x014   /* the waypoint editor: no race */
#define QS_MALE                 0x528   /* s32[5] a racer's rider is a man */
#define QS_LAPS                 0x578
#define QS_TIME_LIMIT           0x57c
#define QS_PROFILE              0x544
#define QS_TRACK                0x584   /* char[] the track's name */
#define QS_PAD_USED             0x554   /* u8 a pad slot */
#define QS_SPEED_SCALE          0x564   /* float */
#define QS_WIDESCREEN           0x61c   /* the aspect ratio 16:9 */
#define QS_CAMERA_MODES         0x630   /* s32[4] a player's camera */
#define QS_CAMERA_PRESETS       0x640   /* s32[4] */
#define QS_WRECKS               0x614
#define QS_VEGETATION           0x674
#define QS_NET_HANDLE           0x784
#define QS_NET_PLAYER           0x78c   /* the local player's racer */
#define QS_NETWORK              0x7d8   /* u8 a network game */
#define QS_NET_HOST             0x7da   /* u8 */
#define QS_CATEGORY             0x008   /* CATEGORY_* */
#define QS_GHOST_SLOT           0x53c
#define QS_GHOSTS               0x540   /* s32[] */
#define QS_HALL_OF_FAME         0x560
#define QS_NET_HOSTING          0x79c   /* this console hosts */
#define QS_KEEP_RESULTS         0x36d   /* u8 a championship's results kept */
#define QS_QUADS                0x514   /* s32[5] a racer's quad */
#define QS_CLASS                0x1890  /* the championship's class */
#define QS_FIELD_1870           0x1870
#define QS_WHEELIE_POINTS       0x1878
#define QS_PAD_MALE             0x1924  /* s32[4] a pad slot's profile's rider is a man */

/* QuadzillaRider (QuadzillaRider.cpp, not yet curated): its model at +4 */
#define RIDER_MODEL(r)          (*(SoultreeObject **)((u8 *)(r) + 4))
#define RIDER_FIRST_PERSON(r)   (*(s32 *)((u8 *)(r) + 0x4d0))  /* its camera mode is the eyes' */
#define RIDER_ARMS_HIDDEN(r)    (*(s32 *)(*(u8 **)((u8 *)(r) + 0x24c) + 0xd0))


#define ST_CALL(o, slot, T)     VIRTUAL_CALL((o), vptr, (slot), T)
#define SND_CALL(a, slot, T)    VIRTUAL_CALL((a), base.vptr, (slot), T)
#define IFACE_SLOT_RELEASE_UI   0x40    /* 14 */
#define IFACE_SLOT_RELEASE_ALL  0x44    /* 15 */
#define GROUP_SLOT_STOP_ALL     0x78    /* 28 */
#define SOUND_SLOT_PLAY         0x1c    /* 5 (s32) a PSXSound's */

/* PSXInputDevice slots */
#define INDEV_CALL(d, slot, T)  VIRTUAL_CALL((d), vptr, (slot), T)
#define INDEV_SLOT_STOP_MOTOR   0x40    /* 14 (motor) */
#define INDEV_SLOT_PRESENT      0x48    /* 16 the pad plugged in */

/* ------------------------------------------------------------------ */

/* 0x0020e7b0 (240 B) the names listed in section ("NumSounds",
   "Sound_<n>") added to names, copied. Whether the section is there */
int QuadzillaEvent_LoadSoundNames(ParameterBlock *pb, const char *section, ContainerList *names)
{
    char key[0x110];
    char value[0x10c];
    s32 count;
    char *s;
    s32 i;

    if (ParameterBlock_SelectSection(pb, section)) {
        ParameterBlock_GetInt(pb, "NumSounds", 0, &count);
        for (i = 1; i <= count; i++) {
            snprintf(key, 0x104, "Sound_%d", i);
            if (ParameterBlock_GetText(pb, key, value, -1)) {
                s = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 107);
                strcpy(s, value);
                ContainerList_String_Add(names, s);
            }
        }
        return 1;
    }
    return 0;
}

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* ---- IndicatorEnabler ---- */

/* 0x0020e8a0 (160 B) a material's animation callback (arg the enabler):
   while the enabler is on its two layers' frames advance, else they stay
   at the first. 0 */
int IndicatorEnabler_AnimCallback(void *arg, struct ShaderAnim *anim)
{
    IndicatorEnabler *self = (IndicatorEnabler *)arg;
    AnimatedMap *map;
    s32 i;

    for (i = 0; i < 2; i++) {
        map = anim->layerFrame[i];
        if (map == NULL)
            continue;
        if (self->base.flags & GOFLAG_ACTIVE) {
            AnimatedMap_Update(map, i);
        } else {
            map->frame = 0;
            anim->layerFrame[i]->lastTimeMs = GAME()->base.base.now;
        }
    }
    return 0;
}

/* 0x0020e940 (64 B) */
IndicatorEnabler *IndicatorEnabler_ctor(IndicatorEnabler *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = IndicatorEnabler_vtable;
    self->period = 1.0f;
    self->elapsed = 0.0f;
    return self;
}

/* 0x0020e980 (96 B) vtable slot 0 */
IndicatorEnabler *IndicatorEnabler_dtor(IndicatorEnabler *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = IndicatorEnabler_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020e9e0 (8 B) */
IndicatorEnabler *IndicatorEnabler_SetPeriod(IndicatorEnabler *self, float period)
{
    self->period = period;
    return (IndicatorEnabler *)GameObject_Self(&self->base);
}

/* 0x0020e9f0 (40 B) on for period (the last one's when not positive) */
void IndicatorEnabler_Enable(IndicatorEnabler *self, float period)
{
    if (period > 0.0f) {
        self->period = period;
        self->elapsed = 0.0f;
    }
    GameObject_Activate(&self->base);
}

/* 0x0020ea20 (80 B) vtable slot 12: off once its period is over. 1 */
int IndicatorEnabler_Tick(IndicatorEnabler *self, float dt)
{
    self->elapsed += dt;
    if (self->period < self->elapsed) {
        self->elapsed = 0.0f;
        GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&self->base);
    }
    return 1;
}

/* ---- ParticleGroupController ---- */

/* 0x0020ea70 (84 B) */
ParticleGroupController *ParticleGroupController_ctor(ParticleGroupController *volatile self,
                                                      int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = ParticleGroupController_vtable;
    ContainerList_Particle_ctor(&self->members);
    ContainerList_Particle_Init(&self->members, 1, 8);
    return self;
}

/* 0x0020ead0 (116 B) vtable slot 0 */
ParticleGroupController *ParticleGroupController_dtor(ParticleGroupController *self,
                                                      short flag)
{
    if (self != NULL) {
        self->base.vptr = ParticleGroupController_vtable;
        if (&self->members != NULL)
            Mem_FreeUntagged(self->members.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020eb50 (8 B) */
ParticleGroupController *ParticleGroupController_SetEmitters(ParticleGroupController *self,
                                                             ToyList *emitters)
{
    self->emitters = emitters;
    return (ParticleGroupController *)GameObject_Self(&self->base);
}

/* 0x0020eb60 (44 B) the emitter group's instance (both from 1) added */
void ParticleGroupController_Add(ParticleGroupController *self, s32 group, s32 instance)
{
    ContainerList_Particle_Add(&self->members,
                              (*(ParticleEmitter ***)self->emitters->items[group - 1])[instance - 1]);
}

/* 0x0020eb90 (136 B) vtable slot 6: the emitters restarted */
void ParticleGroupController_Activate(ParticleGroupController *self)
{
    ParticleEmitter *e;
    s32 i;

    for (i = 0; i < self->members.count; i++) {
        e = ContainerList_Particle_Get(&self->members, i);
        GO_CALL(e, PE_SLOT_RESET, void (*)(ParticleEmitter *))(e);
        GO_CALL(e, PE_SLOT_START, void (*)(ParticleEmitter *))(e);
        GO_CALL(e, GO_SLOT_ACTIVATE, void (*)(ParticleEmitter *))(e);
    }
}

/* 0x0020ec20 (120 B) vtable slot 4: the emitters stopped */
void ParticleGroupController_Deactivate(ParticleGroupController *self)
{
    ParticleEmitter *e;
    s32 i;

    for (i = 0; i < self->members.count; i++) {
        e = ContainerList_Particle_Get(&self->members, i);
        GO_CALL(e, PE_SLOT_STOP, void (*)(ParticleEmitter *))(e);
        GO_CALL(e, GO_SLOT_DEACTIVATE, void (*)(ParticleEmitter *))(e);
    }
}

/* ---- StadiumCameraFlashManager ---- */

/* 0x0020eca0 (188 B) */
StadiumCameraFlashManager *StadiumCameraFlashManager_ctor(StadiumCameraFlashManager *volatile self,
                                                          int ready)
{
    GameObject_ctor(&self->base, ready);
    self->base.vptr = StadiumCameraFlashManager_vtable;
    ContainerList_Flash_ctor(&self->hidden);
    self->ready = ready;
    self->level = 0.2f;
    self->baseLevel = 0.2f;
    self->exciteTime = 0.0f;
    self->rampTime = 0.0f;
    self->rate = 0.0f;
    ContainerList_Flash_Init(&self->hidden, 100, 25);
    self->shown = NULL;
    self->shownCount = 0;
    self->shownFirst = -1;
    self->count = 0;
    return self;
}

/* 0x0020ed60 (148 B) vtable slot 0 */
StadiumCameraFlashManager *StadiumCameraFlashManager_dtor(StadiumCameraFlashManager *self,
                                                          short flag)
{
    if (self != NULL) {
        self->base.vptr = StadiumCameraFlashManager_vtable;
        if (self->shown != NULL)
            Mem_Free(self->shown, kFile, 265);
        if (&self->hidden != NULL)
            Mem_FreeUntagged(self->hidden.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020ee00 (12 B) */
StadiumCameraFlashManager *StadiumCameraFlashManager_SetLevel(float level,
                                                              StadiumCameraFlashManager *self)
{
    self->baseLevel = level;
    return self;
}

#define Clamp01(v)  FMIN(FMAX((v), 0.0f), 1.0f)

/* 0x0020ee10 (1192 B) vtable slot 12: the level rises the first half of
   an excitement and falls the second (else it is the base level); the
   flashes whose time is up hide again, and once one has, the level's
   share of the hidden ones show, the first of them for 0.09 s. 1 */
int StadiumCameraFlashManager_Tick(StadiumCameraFlashManager *self, float dt)
{
    CameraFlash *f;
    SoultreeObject *model;
    s32 i;
    s32 done;
    s32 n;
    s32 k;
    s32 first;
    s32 shownCount;
    s32 count;
    float t;
    float left;

    done = 0;
    t = self->exciteTime;
    if (t > self->rampTime) {
        self->exciteTime = FMAX(t - dt, 0.0f);
        self->level = Clamp01(self->level + self->rate * dt);
    } else if (t > 0.0f) {
        self->exciteTime = FMAX(t - dt, 0.0f);
        self->level = Clamp01(self->level - self->rate * dt);
    } else {
        self->level = self->baseLevel;
    }
    if (self->shown == NULL) {
        self->shown = (CameraFlash *)Mem_AllocTemp(self->count * 8, kFile, 303);
        self->shownFirst = 0;
    }

    left = dt;
    for (i = 0; i < self->shownCount; i++) {
        k = (i + self->shownFirst) % self->count;
        f = &self->shown[k];
        left -= f->time;
        if (!(left < 0.0f)) {
            self->ready = 1;
            done++;
        } else {
            f->time = left * -1.0f;
            break;
        }
    }

    if (self->ready != 0 && self->hidden.count > 0) {
        FTOI_STORE(n, self->level * (float)self->hidden.count);
        first = (self->shownFirst + self->shownCount) % self->count;
        for (i = 0; i < n; i++) {
            k = Random_Range(0, self->hidden.count - 1);
            model = ContainerList_Flash_Get(&self->hidden, k);
            SoultreeObject_Show(model);
            ContainerList_Flash_RemoveAt(&self->hidden, k);
            k = (self->shownFirst + self->shownCount) % self->count;
            self->shown[k].model = model;
            self->shown[k].time = 0.0f;
            self->shownCount++;
        }
        if (n > 0) {
            self->ready = 0;
            self->shown[first].time = 0.09f;
        }
    }

    for (i = 0; i < done; i++) {
        k = (self->shownFirst + i) % self->count;
        model = self->shown[k].model;
        SoultreeObject_Hide(model);
        ContainerList_Flash_Add(&self->hidden, model);
    }
    self->shownFirst = (self->shownFirst + done) % self->count;
    self->shownCount -= done;
    return GameObject_Tick(&self->base, dt);
}

/* 0x0020f2c0 (72 B) a flash model added (hidden) */
void StadiumCameraFlashManager_Add(StadiumCameraFlashManager *self, struct SoultreeNode *model)
{
    ContainerList_Flash_Add(&self->hidden, model);
    SoultreeObject_Hide(model);
    self->count++;
}

/* 0x0020f310 (88 B) excited for time (at least what is left) toward
   level, rising over its first half */
void StadiumCameraFlashManager_Excite(StadiumCameraFlashManager *self, float time, float level)
{
    self->exciteTime = FMAX(time, self->exciteTime);
    self->rampTime = 0.5f * self->exciteTime;
    self->rate = (level - self->level) / self->rampTime;
}

/* ---- QuadzillaEvent ---- */

/* 0x0020f370 (444 B) */
QuadzillaEvent *QuadzillaEvent_ctor(QuadzillaEvent *self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    self->iface.vptr = RaceStatusEventInterface_vtable;
    self->iface.status = NULL;
    self->iface.track = NULL;
    self->base.vptr = QUADZILLAEVENT_VTABLE;
    self->iface.vptr = QUADZILLAEVENT_VTABLE2;
    Vec4_Default(&self->radarRect);
    Vec4_Default(&self->searchExtent);
    self->scene = NULL;
    self->field_80 = 0;
    self->ended = 0;
    self->endTime = 0.0f;
    self->field_148 = 0;
    self->layout = 0;
    for (i = 0; i < 4; i++)
        self->records[i] = NULL;
    self->rainSound = NULL;
    self->riderSounds = NULL;
    self->engineSounds = NULL;
    self->impactSounds = NULL;
    self->crowd = NULL;
    self->music = NULL;
    self->iface.status = NULL;
    self->soundGroup = NULL;
    self->overlays = NULL;
    self->radarTexture[0] = '\0';
    for (i = 0; i < 4; i++) {
        self->cameras[i] = NULL;
        self->controllers[i] = NULL;
    }
    self->racers = NULL;
    self->fastest = -1;
    self->replay = 0;
    self->field_19c = 0;
    self->field_130 = 0;
    self->field_194 = 0;
    self->earned = 0;
    self->popup = NULL;
    self->resultsPage = 6;
    self->loadState = 4;
    self->players = 0;
    self->loading = 0;
    self->settle = 0;
    self->startRequest = 0;
    self->field_158 = 0;
    self->netStartSent = 0;
    self->netTimed = 0;
    self->field_164 = 0;
    self->lapRecord = 0;
    self->popupPending = 1;
    self->padLost = 0;
    self->field_144 = 0;
    self->outroState = 0;
    self->exitReason = 0;
    for (i = 0; i < 5; i++)
        self->replays[i] = NULL;
    self->lastLap = 0;
    self->replayHold = 0.0f;
    self->netStartTime = 0;
    self->netWaitEnd = 0;
    self->netDeadline = 0;
    self->fx = NULL;
    self->flashes = NULL;
    self->riderSpacing = 15.0f;
    self->searchRay = NULL;
    self->placement = NULL;
    self->menuDepth = 0;
    self->exitTime = 12.0f;
    self->recordSaved = 0;
    return self;
}

/* 0x0020f530 (584 B) vtable slot 0: the renderer's clear and the fonts
   reset, the crowd released, the emitters destroyed, the listeners
   removed, the sound groups silenced, the sound world off; the buffers
   freed, the shader list deleted, online the network left; the search
   ray's placement and the sound group released */
QuadzillaEvent *QuadzillaEvent_dtor(QuadzillaEvent *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = QUADZILLAEVENT_VTABLE;
        self->iface.vptr = QUADZILLAEVENT_VTABLE2;
        g_dat_004a2440 = 0;
        g_renderer->field_2c = 0;
        ScreenTextFontManager_Clear(GAME()->fonts);
        GAME()->track = NULL;
        if (self->crowd != NULL)
            GO_CALL(self->crowd, GO_SLOT_RELEASE, void (*)(GameObject *))(self->crowd);
        AuralScape_DestroyAllEmitters(GAME()->base.base.sound);
        QuadzillaEvent_RemoveListeners(self, self->players);
        GO_CALL(GAME()->sfxGroup, GROUP_SLOT_SET_PAUSED,
                void (*)(struct PSXSoundGroup *, s32, s32))(GAME()->sfxGroup, 0, 0);
        GO_CALL(GAME()->musicGroup, GROUP_SLOT_SET_PAUSED,
                void (*)(struct PSXSoundGroup *, s32, s32))(GAME()->musicGroup, 0, 0);
        GO_CALL(GAME()->soundGroup0, GROUP_SLOT_SET_PAUSED,
                void (*)(struct PSXSoundGroup *, s32, s32))(GAME()->soundGroup0, 0, 0);
        GO_CALL(GAME()->base.base.sound, GO_SLOT_DEACTIVATE,
                void (*)(struct AuralScape *))(GAME()->base.base.sound);
        for (i = 0; i < 4; i++) {
            if (self->records[i] != NULL)
                Mem_Free(self->records[i], kFile, 520);
        }
        if (g_surfaceShaderList != NULL) {
            if (g_surfaceShaderList != NULL)
                VIRTUAL_CALL(g_surfaceShaderList, vptr, 8, void (*)(PSXSurfaceShaderList *, short))(
                    g_surfaceShaderList, 1);
            g_surfaceShaderList = NULL;
        }
        if (QS_U8(QS_NETWORK)) {
            QuadzillaNetwork_Leave(QNET());
            QuadzillaNetwork_Close(QNET());
        }
        if (self->searchRay != NULL)
            GO_CALL(&self->searchRay->node, GO_SLOT_RELEASE, void (*)(GameObject *))(
                &self->searchRay->node);
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        if (self->soundGroup != NULL)
            GO_CALL(self->soundGroup, GO_SLOT_RELEASE, void (*)(struct PSXSoundGroup *))(
                self->soundGroup);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the racers' riders: the local players' profiles' (a network game: each
   pad slot's), the others at random */
static inline s32 *QS_MaleArray(void)
{
    return (s32 *)((u8 *)GAME()->settings + QS_MALE);
}

static inline s32 *QS_PadMaleArray(void)
{
    return (s32 *)((u8 *)GAME()->settings + QS_PAD_MALE);
}

static inline s32 CoinFlip(void)
{
    return (float)rand() * 4.656613e-10f > 0.5f;
}

/* a zone's static model as the flash search reads it: its object */
struct StaticModelView {
    s32             type;           /* +0x0 */
    void          **vptr;           /* +0x4 */
    SoultreeObject *object;         /* +0x8 */
};

/* 0x0020f780 (4600 B) vtable slot 10: the event built. A network game's
   rules (wrecks, the vegetation, no wheelie points) and the start
   handshake; the riders; the track's paths and pack; the scene (made
   here), the shader list, the fonts, the views' layout; the scene's,
   the track's and the extras' loads (slots 57, 61, 62); the racers picked
   and placed, the cameras made; the search ray; the race status (with
   the event kind's rules); the replay recorders (a race, not online); the
   sounds (slot 65), the racers (slot 60), the controllers, the shadows
   (slot 63); the fades, the sound group, the overlays; the crowd's
   flashes; the hall of fame's ghost; online, the network told. The event,
   NULL when a step failed */
GameObject *QuadzillaEvent_Initialize(QuadzillaEvent *self)
{
    Vec4 zero;
    char name[0x10];
    void *p;
    RaceStatusEventInterface *iface;
    const char *dir;
    s32 racing;
    s32 i;
    s32 n;
    s32 j;
    s32 found;
    SceneObjectList *models;
    SoultreeObject *model;
    StaticModelView *sm;

    GAME()->base.base.stage = GAMESTAGE_INIT;
    if (QS_U8(QS_NETWORK)) {
        QS_S32(QS_WRECKS) = 1;
        QS_S32(QS_VEGETATION) = 1;
        QS_S32(QS_WHEELIE_POINTS) = 0;
        if (NET_ONLINE())
            Net_SetPlayerActive(QS_S32(QS_NET_HANDLE), 0);
        if (NET_ONLINE() && QS_U8(QS_NET_HOST) == 0) {
            SignalSema(g_netStartSema);
            WaitSema(g_netDoneSema);
        }
    }

    self->players = QS_S32(QS_PLAYERS);
    if (QS_U8(QS_NETWORK)) {
        for (i = 0; i < 5; i++) {
            if ((&GAME()->settings->padUsed[0])[i] != 0)
                GAME()->settings->male[i] = GAME()->settings->padMale[i];
            else
                GAME()->settings->male[i] = CoinFlip();
        }
    } else {
        for (i = 0; i < self->players; i++) {
            n = i + 1;
            for (j = 0; j < 4 && n > 0; j++) {
                if ((&GAME()->settings->padUsed[0])[j])
                    n--;
            }
            GAME()->settings->male[i] = GAME()->settings->padMale[j - 1];
        }
        for (i = self->players; i < 5; i++)
            GAME()->settings->male[i] = CoinFlip();
    }
    Mem_Check();
    GameObject_Self(&self->base);

    snprintf(g_trackPath, 0x104, "%s%s\\", g_tracksDir, (char *)GAME()->settings + QS_TRACK);
    QuadzillaSettings_GetTrackName(GAME()->settings, name, 9);
    dir = (strncasecmp((char *)GAME()->settings + QS_TRACK, "sx", 2) == 0 ||
           strncasecmp((char *)GAME()->settings + QS_TRACK, "tr", 2) == 0) ? g_tracksBDir : g_tracksADir;
    snprintf(g_eventPackName, 0x104, "%s%s\\%s", dir, (char *)GAME()->settings + QS_TRACK, name);

    p = Mem_New(0x680, kFile, 626);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaScene_ctor((QuadzillaScene *)p, 1);
    self->scene = (__typeof__(self->scene))p;
    self->loading = 1;
    SND_CALL(AUDIO(), IFACE_SLOT_RELEASE_ALL, void (*)(PSXSoundInterface *))(AUDIO());
    GAME()->track = &self->scene->base.base;
    if (QS_PTR(QS_PROFILE) != NULL) {
        if (*((u8 *)QS_PTR(QS_PROFILE) + 0x6b0) != 0)
            QS_F32(QS_SPEED_SCALE) = 0.68182f;
        else
            QS_F32(QS_SPEED_SCALE) = 1.08f;
    }
    p = Mem_New(0x402c, kFile, 654);
    if (p != NULL)
        PSXSurfaceShaderList_ctor((PSXSurfaceShaderList *)p);
    if (!QuadzillaEvent_LoadFonts(self))
        return NULL;
    QuadzillaEvent_UpdateLayout(self, -1);
    RetrieveTweak_Run(NULL);
    ResourcePack_Close("StartEvt", 4, 0, 1);
    self->field_80 = 0;
    ResourcePack_Open(g_eventPackName, 0x10, 0, 0, 1, 1, 0);
    if (!GO_CALL(self, EVENT_SLOT_LOAD_SCENE, int (*)(QuadzillaEvent *))(self))
        return NULL;
    self->field_80 = 0;
    if (!GO_CALL(self, EVENT_SLOT_BUILD_SCENE, int (*)(QuadzillaEvent *))(self))
        return NULL;
    QuadzillaGame_LoadProgress(GAME(), 8);
    self->field_80 = 0;
    if (!GO_CALL(self, EVENT_SLOT_BUILD_EFFECTS, int (*)(QuadzillaEvent *))(self))
        return NULL;
    Mem_Check();
    self->field_80 = 0;
    if (!QS_U8(QS_NETWORK))
        QuadzillaEvent_PickRacers(self);
    QuadzillaSettings_LoadRiderTextures(GAME()->settings);
    if (!QS_U8(QS_NETWORK))
        QuadzillaSettings_PickOpponents(GAME()->settings);
    self->field_80 = 0;
    if (!QuadzillaEvent_CreateCameras(self, self->players))
        return NULL;
    self->field_80 = 0;

    /* the search ray: 40 rays, placed in the first zone's collision space */
    zero.z = 0.0f;
    zero.y = 0.0f;
    zero.x = 0.0f;
    zero.w = 1.0f;
    racing = 1;
    p = Mem_New(0x120, kFile, 734);
    if (p != NULL)
        p = (__typeof__(p))DynamicRayCollisionObject_ctor((CollisionObject *)p, 1);
    self->searchRay = (__typeof__(self->searchRay))p;
    DynamicRayCollisionObject_SetFlags(self->searchRay, 2);
    DynamicRayCollisionObject_SetRays(self->searchRay, 40, NULL, NULL);
    self->searchExtent.x = 10.0f;
    self->searchExtent.y = 1000.0f;
    self->searchExtent.z = 10.0f;
    p = Mem_New(0x30, kFile, 745);
    if (p != NULL)
        p = (__typeof__(p))SearchPlacement_ctor((SearchPlacement *)p);
    self->placement = (__typeof__(self->placement))p;
    if (self->placement != NULL)
        Search_Insert(self->placement, &self->searchRay->search,
                      self->scene->base.collSpaces[0], 2, &zero, &self->searchExtent, 0.0f);
    self->field_80 = 0;

    /* the race status, with the event kind's rules */
    iface = UPCAST(RaceStatusEventInterface, 0x30, self);
    p = Mem_New(0xe8, kFile, 756);
    if (p != NULL)
        p = RaceStatus_ctor((struct RaceStatus *)p, 1);
    self->iface.status = RaceStatus_Init((RaceStatus *)p, iface);
    if (self->iface.status == NULL)
        return NULL;
    if (QS_S32(QS_EDITING) == 0) {
        QuadzillaEvent_LoadRaceTrack(self);
        RS_PTR(self->iface.status, RS_TRACK) = self->iface.track;
    }
    GameObject_AddChild(&self->base, (GameObject *)self->iface.status, GOEVENT_ALL);
    RS_F32(self->iface.status, RS_FIELD_D0) = 1.0f;
    if (QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING)
        RS_F32(self->iface.status, RS_FIELD_B4) = 4.0f;
    else
        RS_F32(self->iface.status, RS_FIELD_B4) = 0.0f;
    RS_F32(self->iface.status, RS_FIELD_E4) = 0.5f;
    switch (QS_S32(QS_EVENT_TYPE)) {
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        racing = 1;
        RS_S32(self->iface.status, RS_KIND) = 1;
        RS_S32(self->iface.status, RS_LAPS) = QS_S32(QS_LAPS);
        RS_F32(self->iface.status, RS_FIELD_94) = 30.0f;
        RS_S32(self->iface.status, RS_FLAGS) |= RSF_SPLITS;
        RS_S32(self->iface.status, RS_FIELD_4C) = 10;
        break;
    case EVENT_FREE_RIDE:
        RS_S32(self->iface.status, RS_KIND) = 3;
        RS_F32(self->iface.status, RS_TIME_LIMIT) = QS_F32(QS_TIME_LIMIT);
        racing = 0;
        if (QS_S32(QS_MODE) == 1)
            RS_F32(self->iface.status, RS_FIELD_B4) = 0.0f;
        break;
    case EVENT_OBJECTIVE:
        racing = 0;
        RS_S32(self->iface.status, RS_KIND) = 3;
        RS_S32(self->iface.status, RS_FLAGS) &= ~RSF_RANKED;
        RS_F32(self->iface.status, RS_TIME_LIMIT) = QS_F32(QS_TIME_LIMIT);
        break;
    case EVENT_NATIONAL:
    case EVENT_STADIUM:
        RS_S32(self->iface.status, RS_KIND) = 2;
        RS_S32(self->iface.status, RS_LAPS) = QS_S32(QS_LAPS);
        RS_F32(self->iface.status, RS_FIELD_94) = 30.0f;
        RS_S32(self->iface.status, RS_FLAGS) |= RSF_RACE;
        RS_S32(self->iface.status, RS_FIELD_4C) = 10;
        break;
    case EVENT_SUPERCROSS:
        RS_S32(self->iface.status, RS_KIND) = 2;
        RS_S32(self->iface.status, RS_LAPS) = QS_S32(QS_LAPS);
        RS_F32(self->iface.status, RS_FIELD_94) = 30.0f;
        RS_S32(self->iface.status, RS_FLAGS) |= RSF_RACE;
        RS_S32(self->iface.status, RS_FIELD_4C) = 10;
        break;
    case EVENT_KING_OF_THE_HILL:
        racing = 0;
        RS_S32(self->iface.status, RS_KIND) = 3;
        RS_S32(self->iface.status, RS_FLAGS) &= ~RSF_RANKED;
        RS_F32(self->iface.status, RS_TIME_LIMIT) = QS_F32(QS_TIME_LIMIT);
        break;
    case EVENT_TAG:
        RS_S32(self->iface.status, RS_KIND) = 3;
        RS_S32(self->iface.status, RS_FLAGS) &= ~RSF_RANKED;
        RS_F32(self->iface.status, RS_TIME_LIMIT) = QS_F32(QS_TIME_LIMIT);
        break;
    case EVENT_HOCKEY:
        RS_F32(self->iface.status, RS_FIELD_B4) = 0.0f;
        break;
    case EVENT_TREASURE_HUNT:
        racing = 0;
        RS_S32(self->iface.status, RS_KIND) = 3;
        RS_S32(self->iface.status, RS_FLAGS) &= ~RSF_RANKED;
        RS_F32(self->iface.status, RS_TIME_LIMIT) = QS_F32(QS_TIME_LIMIT);
        break;
    }
    switch (QS_S32(QS_MODE)) {
    case 1:
        racing = 0;
        RS_S32(self->iface.status, RS_MODE) = 2;
        RS_S32(self->iface.status, RS_FLAGS) &= ~RSF_RESPAWN;
        RS_S32(self->iface.status, RS_TIME_LIMIT) = 0;
        break;
    case 0:
    case 5:
        RS_S32(self->iface.status, RS_MODE) = 1;
        break;
    case 2:
        racing = 1;
        RS_S32(self->iface.status, RS_MODE) = 3;
        break;
    }
    if (self->iface.track != NULL)
        self->iface.track->mode = 3;
    if (QS_S32(QS_EVENT_TYPE) == EVENT_TRAINING)
        racing = 1;
    Mem_Check();
    self->field_80 = 0;

    /* the replays: a recorder a racer, 640 KB shared (two buffers in split
       screen and training) */
    if (racing && !QS_U8(QS_NETWORK)) {
        s32 racers;
        s32 size;
        float bytes;
        s32 dual;

        GO_CALL(self, EVENT_SLOT_RESET_REPLAYS, void (*)(QuadzillaEvent *))(self);
        racers = QuadzillaSettings_RacerCount(GAME()->settings);
        size = 0xa0000 / racers;
        size = (size <= 0x4ffff) ? size : 0x50000;
        bytes = (float)size;
        if (QS_S32(QS_MODE) == 2 || QS_S32(QS_EVENT_TYPE) == EVENT_TRAINING) {
            dual = 1;
        } else {
            dual = 0;
            bytes *= 2.0f;
        }
        if (!QS_U8(QS_NETWORK)) {
            for (i = 0; i < racers; i++) {
                p = Mem_New(0xe0, kFile, 895);
                if (p != NULL)
                    p = SimpleVCR_ctor((SimpleVCR *)p);
                self->replays[i] = SimpleVCR_Init((SimpleVCR *)p,
                                                  0x5c, (u32)bytes, dual);
            }
        }
    }
    Mem_Check();
    self->field_80 = 0;
    GO_CALL(self, EVENT_SLOT_CREATE_SOUNDS, void (*)(QuadzillaEvent *))(self);
    RetrieveTweak_Run(NULL);
    ResourcePack_Suspend(1, 0);
    self->field_80 = 0;
    if (!GO_CALL(self, EVENT_SLOT_LOAD_RACERS, int (*)(QuadzillaEvent *))(self))
        return NULL;
    ResourcePack_Resume(1, 0);
    QuadzillaGame_LoadProgress(GAME(), 9);
    Mem_Check();
    self->field_80 = 0;
    if (!QuadzillaEvent_CreateControllers(self, self->players))
        return NULL;
    GO_CALL(self, EVENT_SLOT_SET_LAYOUT, void (*)(QuadzillaEvent *, s32))(self, 0);
    GAME()->base.base.paused = 0;
    self->field_80 = 0;
    ResourcePack_Suspend(1, 0);
    ResourcePack_Open("Shadows", 0, 0, 0, 1, 0, 0);
    if (!GO_CALL(self, EVENT_SLOT_LOAD_SHADOWS, int (*)(QuadzillaEvent *))(self))
        return NULL;
    RetrieveTweak_Run(NULL);
    ResourcePack_Close("Shadows", 0, 0, 1);
    ResourcePack_Resume(1, 0);
    ResourcePack_Resume(1, 0);
    self->field_80 = 0;

    p = Mem_New(0x90, kFile, 969);
    if (p != NULL)
        p = VideoFXManager_ctor((VideoFXManager *)p, 1);
    if ((self->fx = VideoFXManager_Init((VideoFXManager *)p, 2)) != NULL) {
        VideoFXManager_InitFades(self->fx);
        GameObject_AddChild(&self->base, (GameObject *)self->fx, GOEVENT_ALL);
        if (self->scene->base.sunFlares != NULL) {
            for (i = 0; i < self->scene->base.sunFlareCount; i++) {
                SunFlare_SetFX(self->scene->base.sunFlares[i], self->fx);
                SunFlare_UpdateDepth(self->scene->base.sunFlares[i]);
            }
        }
    }
    Mem_Check();
    p = Mem_New(0x60, kFile, 991);
    if (p != NULL)
        p = (__typeof__(p))PSXSoundGroup_ctor((PSXSoundGroup *)p, AUDIO(), 1);
    self->soundGroup = (__typeof__(self->soundGroup))p;
    self->soundGroup = PSXSoundGroup_AssignSlot(self->soundGroup, -1);
    GO_CALL(self->soundGroup, GROUP_SLOT_SET_VOLUME, void (*)(PSXSoundGroup *, s32))(
        self->soundGroup, ((SoundGroup *)GAME()->sfxGroup)->volume);
    GameObject_AddChild(GAME()->base.base.world, (GameObject *)self->soundGroup, 2);
    p = Mem_New(0x3c8, kFile, 996);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaOverlayManager_ctor((GameObject *)p, 1);
    self->overlays = (__typeof__(self->overlays))p;
    QuadzillaOverlayManager_Init((QuadzillaOverlayManager *)self->overlays, self);
    QuadzillaGame_LoadProgress(GAME(), 10);
    Mem_Check();
    self->field_80 = 0;
    g_renderer->field_2c = 1;
    RetrieveTweak_Run(NULL);
    QuadzillaRacers_EnableColor(self->racers);
    QuadzillaEvent_UnloadNameFonts(self);
    Mem_Check();

    /* the crowd's flashes: the first zone's "cameraflash.slt" models */
    if (self->scene->crowdPresent != 0) {
        p = Mem_New(0x70, kFile, 1051);
        if (p != NULL)
            p = (__typeof__(p))StadiumCameraFlashManager_ctor((StadiumCameraFlashManager *)p, 1);
        self->flashes = (__typeof__(self->flashes))p;
        if (StadiumCameraFlashManager_SetLevel(self->scene->constantFlash, self->flashes) == NULL) {
            GO_CALL(self->flashes, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->flashes->base);
            self->flashes = NULL;
        } else {
            found = 0;
            models = self->scene->base.zoneModels[0];
            for (s32 k = 0; k < models->count; k++) {
                sm = (StaticModelView *)models->items[k];
                if (sm != NULL && (model = sm->object) != NULL &&
                    stricmp((char *)model + 0x38, "cameraflash.slt") == 0) {
                    StadiumCameraFlashManager_Add(self->flashes, sm->object);
                    found = 1;
                }
            }
            if (!found) {
                GO_CALL(self->flashes, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->flashes->base);
                self->flashes = NULL;
            } else {
                GameObject_AddChild(&self->base, &self->flashes->base, 2);
            }
        }
    }
    RetrieveTweak_Run(NULL);
    GO_CALL(self, EVENT_SLOT_ACTIVATE_RACERS, void (*)(QuadzillaEvent *, s32))(self, 1);
    if (((s32 *)((u8 *)GAME()->settings + QS_GHOSTS))[QS_S32(QS_GHOST_SLOT)] != 0 &&
        QS_S32(QS_CATEGORY) != 15)
        HallOfFame_Prepare(GAME()->settings->hallOfFame, QS_S32(QS_CATEGORY), QS_S32(0x188c),
                           QS_S32(0x1890));

    /* online: the handshake's second half, the network's racers */
    if (QS_U8(QS_NETWORK)) {
        if (NET() != NULL) {
            if (NET_ONLINE() && QS_U8(QS_NET_HOST) == 1) {
                SignalSema(g_netReadySema);
                WaitSema(g_netDoneSema);
            }
            *((u8 *)QS_PTR(QS_PROFILE) + 0x6c5) = 0;
            QuadzillaNetwork_SetPlayer(QNET(), QS_S32(QS_NET_PLAYER));
            QuadzillaNetwork_SetVehicles(QNET(), RACERS_VEHICLES(self->racers));
            QuadzillaNetwork_SetSync(QNET(), 0);
            self->field_164 = 0;
            Net_GetTime(&self->netDeadline);
            self->netDeadline += 40000;
        }
        if (NET_ONLINE()) {
            PSXNetwork_PeerAddress((PSXNetwork *)NET(), QS_S32(QS_NET_HANDLE));
            Net_SetPlayerActive(QS_S32(QS_NET_HANDLE), 1);
        }
    }
    return &self->base;
}

/* 0x00210980 (212 B) vtable slot 66: the event begun (StartEvent's last
   step) unless over, paused or begun: online the network told; the
   intro (0x217bb0), the fade (out at once, in over half a second), the
   first view's camera to the start. Whether it began */
int QuadzillaEvent_Begin(QuadzillaEvent *self)
{
    u32 flags;

    flags = RS_S32(self->iface.status, RS_FLAGS);
    if ((flags & RSF_RUNNING) || (flags & RSF_COUNTDOWN) || self->startRequest != 0)
        return 0;
    if (QS_U8(QS_NETWORK))
        QuadzillaNetwork_EventBegun(QNET());
    QuadzillaEvent_StartIntro(self);
    VideoFXManager_FadeOut(self->fx, 500, 0);
    VideoFXManager_FadeIn(self->fx, 500, 1);
    QuadzillaCameraController_SetMode(self->controllers[0], QCC_MODE_PRERACE, -1, 0, 0, 1);
    GO_CALL(self->controllers[0], GO_SLOT_TICK, void (*)(struct QuadzillaCameraController *, float))(
        self->controllers[0], 0.0f);
    return 1;
}

/* 0x00210a60 (704 B) vtable slot 67: the race on. The status started; the
   ghost quads and their riders hidden; not online, the replay recorders
   stopped and set recording (but in split screen); the views' layout;
   without a grid, the start order the racers'; the status's grid sorted;
   the overlays' timers reset; the race restarted (status, flags), online
   the network told. 1 */
int QuadzillaEvent_Start(QuadzillaEvent *self)
{
    RecView *rec;
    QuadzillaVehicle *quad;
    GameObject *o;
    s32 i;

    RaceStatus_Start(self->iface.status);
    for (rec = (RecView *)RS_PTR(self->iface.status, RS_RECORDS); rec != NULL; rec = rec->next) {
        if (rec->link != NULL && rec->link->link2 != NULL && rec->link->link2->link3 != NULL) {
            quad = RECV_QUAD(rec);
            ST_CALL(quad->base.base.body->model, ST_SLOT_DEACTIVATE,
                    void (*)(SoultreeObject *))(quad->base.base.body->model);
            quad = RECV_QUAD(rec);
            GO_CALL(quad, GO_SLOT_DEACTIVATE, void (*)(QuadzillaVehicle *))(quad);
            quad = RECV_QUAD(rec);
            ST_CALL(RIDER_MODEL(quad->rider), ST_SLOT_DEACTIVATE, void (*)(SoultreeObject *))(
                RIDER_MODEL(quad->rider));
        }
    }
    if (!QS_U8(QS_NETWORK)) {
        for (i = 0; i < RACERS_COUNT(self->racers); i++) {
            if (self->replays[i] != NULL) {
                SimpleVCR_Stop(self->replays[i]);
                if (RS_S32(self->iface.status, RS_MODE) != 3)
                    self->replays[i]->recording = 1;
            }
        }
    }
    QuadzillaEvent_UpdateLayout(self, -1);
    GO_CALL(self, EVENT_SLOT_SET_LAYOUT, void (*)(QuadzillaEvent *, s32))(self, 0);
    if (!(RS_S32(self->iface.status, RS_FLAGS) & RSF_RANKED)) {
        for (i = 0; i < RACERS_COUNT(self->racers); i++)
            REC_POSITION(RACERS_VEHICLES(self->racers)[i]->base.base.driver) = i + 1;
    }
    RaceStatus_DropAbsent(self->iface.status);
    for (i = 0; i < 4; i++) {
        o = OVERLAY_TIMER(self->overlays, i);
        if (o != NULL)
            VIRTUAL_CALL_AT(0x2c, 8, void (*)(GameObject *, s32))(o, 0);
    }
    if (OVERLAYS_TREE(self->overlays) != NULL)
        QuadzillaPositionTree_Reset(OVERLAYS_TREE(self->overlays));
    RaceStatus_Begin(self->iface.status);
    self->field_158 = 0;
    self->startRequest = 0;
    self->netStartSent = 0;
    self->netTimed = 0;
    if (QS_U8(QS_NETWORK) && QS_S32(QS_NET_HOSTING) != 0)
        QuadzillaNetwork_SendState(QNET(), 2, 1, -1);
    QuadzillaOverlayManager_Reset(self->overlays);
    return 1;
}

/* 0x00210d20 (1896 B) the computer's quads picked (not online). The
   players' quads' groups ("quad\ATVGroups.pb": "ATVGroup<n>" lists
   "ATV<n>"; groups 5 and 6 count as 3) and the groups each of those
   names ("Group<n>"), or in a championship (the results kept, the scene's
   ChampQuadGroup, not the third class) that group's; their quads drawn at
   random for the other racers, each once until all were; a championship
   keeps its picks in the profile (the first race records them) */
void QuadzillaEvent_PickRacers(QuadzillaEvent *self)
{
    char key[0x20];
    char section[0x20];
    ContainerList all;
    ContainerList pool;
    ContainerList groups;
    s32 found;
    s32 g;
    s32 *playerGroups;
    ParameterBlock *pb;
    void *p;
    s32 groupCount;
    s32 atvCount;
    s32 count;
    s32 value;
    u32 record;
    s32 quad;
    s32 i;
    s32 k;

    playerGroups = (s32 *)Mem_Alloc(self->players << 2, kFile, 1252);
    ContainerList_Int_ctor(&all);
    ContainerList_Int_ctor(&pool);
    ContainerList_Int_ctor(&groups);
    atvCount = -1;
    for (i = 0; i < self->players; i++)
        playerGroups[i] = -1;
    pb = (__typeof__(pb))Mem_New(0x440, kFile, 1266);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    ParameterBlock_Open(pb, "quad\\ATVGroups.pb", 0);
    ParameterBlock_SelectSection(pb, "ATVGroups");
    ParameterBlock_GetInt(pb, "NumGroups", 0, &groupCount);
    if (QS_U8(QS_KEEP_RESULTS) && QS_PTR(QS_PROFILE) != NULL) {
        record = Profile_SetChampQuad((QuadzillaUIProfile *)QS_PTR(QS_PROFILE), QS_S32(QS_CATEGORY), QS_S32(QS_CLASS), 0,
                                      QS_S32(QS_QUADS)) != 0 ||
                 (self->scene->champQuadGroup > 0 && QS_S32(QS_CLASS) != 2);
    }
    ContainerList_Int_Init(&groups, 5, 1);
    if (QS_U8(QS_KEEP_RESULTS) && self->scene->champQuadGroup >= 1 && QS_S32(QS_CLASS) != 2) {
        snprintf(section, 0x20, "ATVGroup%d", self->scene->champQuadGroup);
        ParameterBlock_SelectSection(pb, section);
        ContainerList_Int_AddUnique(&groups, self->scene->champQuadGroup);
        ParameterBlock_GetInt(pb, "NumGroups", 0, &count);
        for (k = 1; k <= count; k++) {
            snprintf(key, 0x20, "Group%d", k);
            ParameterBlock_GetInt(pb, key, self->scene->champQuadGroup, &value);
            ContainerList_Int_AddUnique(&groups, value);
        }
    } else {
        for (i = 0; i < self->players; i++) {
            found = 0;
            quad = GAME()->settings->quads[i];
            for (g = 0; g < groupCount && !found; g++) {
                snprintf(section, 0x20, "ATVGroup%d", g + 1);
                ParameterBlock_SelectSection(pb, section);
                ParameterBlock_GetInt(pb, "NumATVs", 1, &atvCount);
                for (k = 0; k < atvCount && !found; k++) {
                    snprintf(key, 0x20, "ATV%d", k + 1);
                    ParameterBlock_GetInt(pb, key, 1, &value);
                    if (quad == value) {
                        playerGroups[i] = g + 1;
                        found = 1;
                        if (playerGroups[i] == 5 || playerGroups[i] == 6)
                            playerGroups[i] = 3;
                        ContainerList_Int_AddUnique(&groups, playerGroups[i]);
                        ParameterBlock_GetInt(pb, "NumGroups", 0, &count);
                        for (k = 1; k <= count; k++) {
                            snprintf(key, 0x20, "Group%d", k);
                            ParameterBlock_GetInt(pb, key, playerGroups[i], &value);
                            ContainerList_Int_AddUnique(&groups, value);
                        }
                    }
                }
            }
        }
    }
    ContainerList_Int_Init(&pool, 25, 1);
    ContainerList_Int_Init(&all, 25, 1);
    for (i = 0; i < groups.count; i++) {
        snprintf(section, 0x20, "ATVGroup%d", ContainerList_Int_Get(&groups, i));
        ParameterBlock_SelectSection(pb, section);
        ParameterBlock_GetInt(pb, "NumATVs", 0, &atvCount);
        for (k = 1; k <= atvCount; k++) {
            snprintf(key, 0x20, "ATV%d", k);
            ParameterBlock_GetInt(pb, key, 1, &value);
            ContainerList_Int_AddUnique(&pool, value);
            ContainerList_Int_AddUnique(&all, value);
        }
    }
    for (i = self->players + QS_S32(QS_FIELD_1870); i < 5; i++) {
        s32 atv;

        if (pool.count == 0) {
            for (k = 0; k < all.count; k++)
                ContainerList_Int_Add(&pool, ContainerList_Int_Get(&all, k));
        }
        k = Random_Range(0, pool.count - 1);
        atv = ContainerList_Int_Get(&pool, k);
        ContainerList_Int_RemoveAt(&pool, k);
        if (QS_U8(QS_KEEP_RESULTS) && QS_PTR(QS_PROFILE) != NULL) {
            if (record)
                Profile_SetChampQuad((QuadzillaUIProfile *)QS_PTR(QS_PROFILE), QS_S32(QS_CATEGORY), QS_S32(QS_CLASS), i,
                                     atv);
            else
                atv = Profile_GetChampQuad((QuadzillaUIProfile *)QS_PTR(QS_PROFILE), QS_S32(QS_CATEGORY), QS_S32(QS_CLASS),
                                            i) & 0xff;
        }
        GAME()->settings->quads[i] = atv;
    }
    if (playerGroups != NULL)
        Mem_FreeUntagged(playerGroups);
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
    Mem_FreeUntagged(groups.items);
    Mem_FreeUntagged(pool.items);
    Mem_FreeUntagged(all.items);
}

/* an in-game menu up (QuadzillaInGameMenus.cpp): active and not done */
#define Menu_Up(menu)   (((menu)->flags & GOFLAG_ACTIVE) && *(s32 *)((u8 *)(menu) + 0x104) == 0)

#define Menu_Shown(menu) ((menu) != NULL && ((menu)->flags & GOFLAG_ACTIVE))

/* the running event's info text (its overlays' +0x4c) */
#define INFO_TEXT()             OVERLAYS_FIELD(((QuadzillaEvent *)GAME()->event)->overlays, infoText)

/* the race given up on a network problem: the exit counted down, the
   camera reset, the overlays closed, the reason shown */
static inline void QuadzillaEvent_NetExit(QuadzillaEvent *self, float dt, s32 reason,
                                          const char *msg)
{
    GameObject *text;

    self->exitTime -= dt;
    QuadzillaCameraController_SetMode(self->controllers[0], -1, -1, 0, 0, 1);
    QuadzillaOverlayManager_Reset(self->overlays);
    self->exitReason = reason;
    if ((text = INFO_TEXT()) != NULL)
        QuadzillaInfoText_Show(text, 12.0f, msg, 0, 1, -1.0f, -1);
}

/* a recorder played from its start (inlined) */
static inline void SimpleVCR_PlayFromStart(SimpleVCR *v)
{
    v->playing = 1;
    SimpleVCR_Play(v, 1e-06f);
}

/* 0x00211490 (4876 B) vtable slot 12 (profiled "QRaceEvent::Tick"). A
   network game first: before the start, a client waits for the host's
   start (its time, or 0.9 s after it was told), the host sends the
   waiting state until every peer is ready and then the start time; the
   peers' quads started as they say; the host's quit, the network's and
   i.LINK's errors, the timeout and an unplugged pad end the event
   (counted down from 12 s, slot 72). Then: a start asked for begins
   (slot 67); the load settles (20 frames: the fog kept, the sound world
   back on); the listeners follow the views; a replay ended restarts the
   scene and the recorders; an unplugged pad pauses (slot 102); the
   weather follows the first camera; the recorders stop a while after the
   leader's finish; the children; the end after the race (slot 78) or,
   in a replay, the outro music. 1 */
int QuadzillaEvent_Tick(QuadzillaEvent *self, float dt)
{
    float noTime = -1.0f;                       /* pins the constants' order */
    static s32 s_prof = Profiler_Section("QRaceEvent::Tick");  /* 0x004a7570, guarded */
    GameObject *ov;
    GameObject *text;
    QuadzillaVehicle *quad;
    PSXSound *voice;
    u32 flags;
    s32 now;
    s32 started;
    s32 player;
    s32 i;
    float t;

    (void)s_prof;
    if (!QS_U8(QS_NETWORK) || self->field_144 != 0)
        goto common;

    if (self->startRequest == 0) {
        if (QS_S32(QS_NET_HOSTING) != 0) {
            if (self->netStartSent != 0) {
                /* the host: started at the time sent */
                QuadzillaNetwork_SendState(QNET(), 2, 1, self->netStartTime);
                if (NET_ONLINE()) {
                    if (self->netTimed == 0) {
                        self->netTimed = QuadzillaNetwork_AllFlag(QNET(), 2);
                    } else {
                        Net_GetTime(&now);
                        self->startRequest = self->netStartTime < now;
                    }
                } else {
                    self->startRequest = QuadzillaNetwork_AllFlag(QNET(), 2);
                }
                if (self->startRequest != 0) {
                    QuadzillaCameraController_ResetView(self->controllers[0]);
                    RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)]->inputBlocked = 0;
                    if (self->scene->base.animations != NULL)
                        AnimationManager_RestartAll(self->scene->base.animations, 0.0f);
                }
            } else {
                /* the host: waiting, then the start time sent */
                        if (!Menu_Up(OVERLAYS_FIELD(self->overlays, summary)) && !Menu_Up(OVERLAYS_FIELD(self->overlays, quitPrompt)) &&
                    !Menu_Up(OVERLAYS_FIELD(self->overlays, continueMenu)) && !Menu_Up(OVERLAYS_FIELD(self->overlays, pauseMenu)) &&
                    !(RS_S32(self->iface.status, RS_FLAGS) & RSF_COUNTDOWN)) {
                    if (self->field_164 != 0)
                        QuadzillaNetwork_SendState(QNET(), 8, 0, 0);
                    else
                        QuadzillaNetwork_SendState(QNET(), 1, 0, 0);
                }
                flags = RS_S32(self->iface.status, RS_FLAGS);
                if (!(flags & RSF_COUNTDOWN) && !(flags & RSF_RUNNING) && !(flags & RSF_OVER) &&
                    (QuadzillaNetwork_AllFlag(QNET(), 1) || QuadzillaNetwork_AllFlag(QNET(), 4) ||
                     QuadzillaNetwork_AllFlag(QNET(), 0x10))) {
                    if (NET_ONLINE()) {
                        Net_GetTime(&self->netStartTime);
                        self->netStartTime += 1000;
                    }
                    QuadzillaNetwork_SendState(QNET(), 2, 1, self->netStartTime);
                    self->netStartSent = 1;
                }
            }
        } else {
            /* a client: the host's start */
                if (!Menu_Up(OVERLAYS_FIELD(self->overlays, summary)) && !Menu_Up(OVERLAYS_FIELD(self->overlays, quitPrompt)) &&
                !Menu_Up(OVERLAYS_FIELD(self->overlays, continueMenu))) {
                if (self->field_158 == 0 &&
                    (self->exitTime != 12.0f || QuadzillaNetwork_PeerFlag(QNET(), 0, 8, 1) != 0) &&
                    (ov = OVERLAYS_FIELD(self->overlays, padMenu)) != NULL &&
                    !(ov->flags & GOFLAG_ACTIVE) && self->exitTime == 12.0f &&
                    (text = INFO_TEXT()) != NULL)
                    QuadzillaInfoText_Show(text, 12.0f, "Host quits the game, Exiting Event...", 0, 1, -1.0f, -1);
                flags = RS_S32(self->iface.status, RS_FLAGS);
                if (!(flags & RSF_COUNTDOWN) && !(flags & RSF_RUNNING)) {
                    if (NET_ONLINE()) {
                        Net_GetTime(&now);
                        if (self->netTimed == 0) {
                            self->netTimed = QuadzillaNetwork_PeerFlag(QNET(), 0, 2, 1);
                            self->netWaitEnd = now + 900;
                        } else {
                            QuadzillaNetwork_PeerFlag(QNET(), 0, 2, 0);
                            started = NET_S32(NET_START_TIME) != 0;
                            if (started)
                                started = NET_S32(NET_START_TIME) < now;
                            if (!started)
                                started = self->netWaitEnd < now;
                            self->startRequest = (u8)started;
                        }
                    } else {
                        self->startRequest = QuadzillaNetwork_PeerFlag(QNET(), 0, 2, 1);
                    }
                }
                if (self->startRequest != 0) {
                    QuadzillaCameraController_ResetView(self->controllers[0]);
                    RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)]->inputBlocked = 0;
                    NET_S32(NET_START_TIME) = 0;
                    if (self->scene->base.animations != NULL)
                        AnimationManager_RestartAll(self->scene->base.animations, 0.0f);
                }
            }
        }

        /* the peers' quads started as they say */
        ov = self->overlays;
        if (!Menu_Up(OVERLAYS_FIELD(ov, summary)) && !Menu_Up(OVERLAYS_FIELD(ov, quitPrompt)) &&
            !Menu_Up(OVERLAYS_FIELD(ov, continueMenu))) {
            for (i = 0; i < 4; i++) {
                if (QuadzillaNetwork_PeerFlag(QNET(), i, 0x40, 0) == 0 &&
                    QuadzillaNetwork_PeerFlag(QNET(), i, 1, 1) != 0)
                    GO_CALL(RACERS_VEHICLES(self->racers)[i], GO_SLOT_ACTIVATE_TREE,
                            void (*)(QuadzillaVehicle *))(RACERS_VEHICLES(self->racers)[i]);
            }
        }
    }

    if (NET_S32(NET_MODE) == NETMODE_NONE && QuadzillaNetwork_HostFlag(QNET(), 8) != 0) {
        GO_CALL(self, EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(self, 1);
        return 1;
    }

    /* the peers' quads out (the physics off) while their pads are gone */
    if (self->replay == 0 && self->ended == 0) {
        for (i = 0; i < RACERS_COUNT(self->racers); i++) {
            if ((*(u8 *)((u8 *)GAME()->settings + i + QS_PAD_USED))) {
                if (QuadzillaNetwork_PeerFlag(QNET(), i, 0x40, 0) != 0) {
                    if (!(REC_FLAGS(RACERS_VEHICLES(self->racers)[i]->base.base.driver) & RECF_OUT)) {
                        REC_FLAGS(RACERS_VEHICLES(self->racers)[i]->base.base.driver) |= RECF_OUT;
                        QuadzillaVehicle_StartGhost(RACERS_VEHICLES(self->racers)[i]);
                    }
                } else {
                    if (REC_FLAGS(RACERS_VEHICLES(self->racers)[i]->base.base.driver) & RECF_OUT)
                        REC_FLAGS(RACERS_VEHICLES(self->racers)[i]->base.base.driver) &= ~RECF_OUT;
                }
            } else {
                quad = RACERS_VEHICLES(self->racers)[i];
                if (quad != NULL)
                    GO_CALL(quad, GO_SLOT_DEACTIVATE_TREE, void (*)(QuadzillaVehicle *))(quad);
            }
        }
    }

    /* the exits */
    ov = self->overlays;
    if (!Menu_Up(OVERLAYS_FIELD(ov, summary)) && !Menu_Up(OVERLAYS_FIELD(ov, quitPrompt)) &&
        !Menu_Up(OVERLAYS_FIELD(ov, continueMenu)) && !Menu_Up(OVERLAYS_FIELD(ov, pauseMenu)) &&
        !Menu_Shown(OVERLAYS_FIELD(ov, padMenu)) && !QS_U8(QS_PAD_USED)) {
        self->exitTime -= dt;
        QuadzillaCameraController_SetMode(self->controllers[0], -1, -1, 0, 0, 1);
        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->overlays, 3);
        self->exitReason = 3;
        if ((text = INFO_TEXT()) != NULL)
            QuadzillaInfoText_Show(text, 12.0f, "Host left the game, Exiting Event...", 0, 1, noTime, -1);
    }
    if (NET_ONLINE()) {
        if (NET_S32(NET_ERROR) == 1)
            QuadzillaEvent_NetExit(self, dt, 2, "Network error, Exiting Event...");
        if (NET_S32(NET_MODE) == NETMODE_ONLINE &&
            (*(s32 *)((u8 *)g_mediusConnection + 0x104) != 0 ||
             *(s32 *)((u8 *)g_mgclConnection + 0x104) != 0))
            QuadzillaEvent_NetExit(self, dt, 2, "Network error, Exiting Event...");
    } else if (NET_S32(NET_ILINK_ERROR) != 0) {
        flags = RS_S32(self->iface.status, RS_FLAGS);
        if (!(flags & RSF_COUNTDOWN) && !(flags & RSF_RUNNING) && !(flags & RSF_OVER))
            QuadzillaEvent_NetExit(self, dt, 2, "i.LINK error, Exiting Event...");
    }
    flags = RS_S32(self->iface.status, RS_FLAGS);
    if (!(flags & RSF_COUNTDOWN) && !(flags & RSF_RUNNING) && !(flags & RSF_OVER)) {
        Net_GetTime(&now);
        if (self->netDeadline < now) {
            self->exitTime -= dt;
            QuadzillaCameraController_SetMode(self->controllers[0], -1, -1, 0, 0, 1);
            QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->overlays, 3);
            self->exitReason = 1;
            if ((text = INFO_TEXT()) != NULL)
                QuadzillaInfoText_Show(text, 12.0f, "Network timeout, Exiting Event...", 0, 1, noTime, -1);
        }
    }
    if (self->padLost != 0 && !Menu_Shown(OVERLAYS_FIELD(self->overlays, padMenu))) {
        if (INDEV_CALL(GAME()->base.base.control->base.devices[0], INDEV_SLOT_PRESENT,
                       int (*)(PSXInputDevice *))(GAME()->base.base.control->base.devices[0])) {
            self->padLost = 0;
        } else {
            QuadzillaCameraController_SetMode(self->controllers[0], -1, -1, 0, 0, 1);
            QuadzillaOverlayManager_Reset(self->overlays);
            self->exitTime -= dt;
            self->exitReason = 1;
            if ((text = INFO_TEXT()) != NULL)
                QuadzillaInfoText_Show(text, 12.0f, "Controller is unplugged, Exiting Event...", 0, 1, -1.0f, -1);
        }
    }
    if (self->exitTime < 12.0f && !Menu_Shown(OVERLAYS_FIELD(self->overlays, padMenu))) {
        if ((self->exitTime -= dt) < 0.0f) {
            GO_CALL(self, EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(self, 1);
            return 1;
        }
    }

common:
    if (self->startRequest != 0)
        GO_CALL(self, EVENT_SLOT_START, int (*)(QuadzillaEvent *))(self);
    if (self->settle != 0) {
        if (self->scene->base.particles != NULL)
            Particles_KeepFog(self->scene->base.particles);
        self->settle--;
        if (self->settle < 1) {
            self->settle = 0;
            self->loading = 0;
        } else if (self->settle == 1) {
            GO_CALL(GAME()->base.base.sound, GO_SLOT_ACTIVATE, void (*)(struct AuralScape *))(
                GAME()->base.base.sound);
        }
    }
    if (self->loading != 0 && self->settle == 0)
        self->settle = 20;
    QuadzillaEvent_UpdateListeners(self);

    /* a replay ended: the scene and the recorders from the start */
    if (RS_S32(self->iface.status, RS_MODE) != 3 && self->replays[0] != NULL &&
        self->replays[0]->ended) {
        GO_CALL(self->scene, SCENE_SLOT_RESTART, void (*)(QuadzillaScene *))(self->scene);
        VideoFXManager_FadeOut(self->fx, 100, 0);
        VideoFXManager_FadeIn(self->fx, 250, 1);
        if (!QS_U8(QS_NETWORK)) {
            for (i = 0; i < RACERS_COUNT(self->racers); i++) {
                if (self->replays[i] != NULL) {
                    SimpleVCR_Reset(self->replays[i]);
                    SimpleVCR_PlayFromStart(self->replays[i]);
                }
            }
        }
    }

    /* a pad unplugged: the pause menu */
    if (!VideoFXManager_IsFaded(self->fx) && QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING &&
        (!QS_U8(QS_NETWORK) || self->ended == 0 || self->endTime != 0.0f) &&
        (!QS_U8(QS_NETWORK) || !(RS_S32(self->iface.status, RS_FLAGS) & RSF_COUNTDOWN))) {
        for (i = 0; i < self->players; i++) {
            if (!INDEV_CALL(GAME()->base.base.control->base.devices[i], INDEV_SLOT_PRESENT,
                            int (*)(PSXInputDevice *))(GAME()->base.base.control->base.devices[i])) {
                self->padLost = 1;
                if (!QS_U8(QS_NETWORK) && (ov = OVERLAYS_FIELD(self->overlays, padMenu)) != NULL &&
                    !(ov->flags & GOFLAG_ACTIVE))
                    GO_CALL(self, EVENT_SLOT_MENU,
                            void (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(self, 1, i, ov,
                                                                                     0);
                break;
            }
        }
    }
    if (self->scene->weatherEmitter != NULL)
        WeatherParticleEmitter_SetCamera(self->scene->weatherEmitter, (struct Camera *)self->cameras[0]);

    /* the recorders stopped a while after the finish */
    if (self->replayHold > 0.0f) {
        t = self->replayHold - dt;
        self->replayHold = t;
        if (t <= 0.0f) {
            player = QS_U8(QS_NETWORK) ? NET_S32(NET_PLAYER) : 0;
            if (self->replays[player] != NULL && self->replays[player]->recording) {
                if (!QS_U8(QS_NETWORK)) {
                    for (i = 0; i < RACERS_COUNT(self->racers); i++) {
                        if (self->replays[i] != NULL)
                            self->replays[i]->recording = 0;
                    }
                }
                self->replayHold = 0.0f;
            }
        }
    }
    GameObject_Tick(&self->base, dt);

    if (self->ended != 0) {
        if (self->replay == 0) {
            if (self->endTime > 0.0f) {
                self->endTime -= dt;
                if (self->endTime <= 0.0f) {
                    GO_CALL(self, EVENT_SLOT_END, void (*)(QuadzillaEvent *))(self);
                    self->endTime = 0.0f;
                }
            }
        } else if (self->field_144 == 0 && self->music != NULL) {
            switch (self->outroState) {
            case 1:
                if (GO_CALL(self->music, SE_SLOT_IS_PLAYING, int (*)(struct ResponseEmitter *))(
                        self->music)) {
                    voice = ResponseEmitter_FindVoice(self->music, 8);
                    if (voice->duration - voice->playTime < 1.0f) {
                        if (ResponseEmitter_Trigger(self->music, 7, 0, 0))
                            self->outroState = 0;
                        else
                            self->outroState = 1;
                    }
                } else {
                    if (ResponseEmitter_Trigger(self->music, 7, 0, 0))
                        self->outroState = 0;
                    else
                        self->outroState = 1;
                }
                break;
            case 2:
                if (ResponseEmitter_Trigger(self->music, 8, 0, 0))
                    self->outroState = 1;
                else
                    self->outroState = 2;
                break;
            }
        }
    }
    return 1;
}

/* a quad seen from its rider's eyes: the quad's model hidden, far LOD,
   the arms drawn; else the quad shown, the arms not */
static inline void QuadzillaEvent_FirstPerson(QuadzillaVehicle *quad, s32 view)
{
    if (RIDER_FIRST_PERSON(quad->rider) != 0 && GAME()->base.base.curCamera == view) {
        QuadzillaVehicle_SetLodScale(quad, 999999.0f);
        BIT_OF(RIDER_MODEL(quad->rider)->flags151, 0, 0) = 0;
        QuadzillaRider_ShowArms(quad->rider, RIDER_ARMS_HIDDEN(quad->rider) == 0);
    } else {
        BIT_OF(RIDER_MODEL(quad->rider)->flags151, 0, 0) = 1;
        QuadzillaRider_ShowArms(quad->rider, 0);
        QuadzillaVehicle_SetLodScale(quad, 1.0f);
    }
}

/* 0x002127a0 (1228 B) vtable slot 16: the view's quads. Split screen with
   more cameras: each view draws its player's quad and ghost (the tire
   tracks marked) and not the others'; a player in first person sees the
   arms, not the quad (online, the local racer); the water's view
   rectangle (the first view); the children */
void QuadzillaEvent_Render3D(QuadzillaEvent *self)
{
    s32 rect[4];

    if (QS_U8(QS_NETWORK)) {
        QuadzillaEvent_FirstPerson(RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)], 0);
    } else {
        s32 k;
        s32 i;
        s32 off;

        if (QS_S32(QS_MODE) == 2 && GAME()->base.base.cameraCount > 1) {
            for (i = 0, off = 0; i < self->players; off += 4, i++) {
                QuadzillaVehicle *quad;

                quad = *(QuadzillaVehicle **)((u8 *)RACERS_VEHICLES(self->racers) + off);
                if (GAME()->base.base.curCamera == i) {
                    QuadzillaVehicle *ghost;

                    BIT_OF(quad->base.base.body->model->flags151, 0, 0) = 1;
                    ghost = (*(QuadzillaVehicle **)((u8 *)RACERS_GHOSTS(self->racers) + off));
                    if (ghost->base.base.base.flags & GOFLAG_ACTIVE) {
                        BIT_OF(ghost->base.base.body->model->flags151, 0, 0) = 1;
                        BIT_OF(RIDER_MODEL((*(QuadzillaVehicle **)((u8 *)RACERS_GHOSTS(self->racers) + off))->rider)->flags151, 0, 0) = 1;
                    }
                    if (quad->tracks[0] != NULL) {
                        quad->tracks[0]->base.events |= GOEVENT_RENDER3D;
                        quad->tracks[1]->base.events |= GOEVENT_RENDER3D;
                    }
                    if (RIDER_FIRST_PERSON(quad->rider) != 0) {
                        QuadzillaVehicle_SetLodScale(quad, 999999.0f);
                        BIT_OF(RIDER_MODEL(quad->rider)->flags151, 0, 0) = 0;
                        QuadzillaRider_ShowArms(quad->rider, RIDER_ARMS_HIDDEN(quad->rider) == 0);
                    } else {
                        BIT_OF(RIDER_MODEL(quad->rider)->flags151, 0, 0) = 1;
                        QuadzillaRider_ShowArms(quad->rider, 0);
                        QuadzillaVehicle_SetLodScale(quad, 1.0f);
                    }
                } else {
                    BIT_OF(quad->base.base.body->model->flags151, 0, 0) = 0;
                    BIT_OF(RIDER_MODEL(quad->rider)->flags151, 0, 0) = 0;
                    BIT_OF((*(QuadzillaVehicle **)((u8 *)RACERS_GHOSTS(self->racers) + off))->base.base.body->model->flags151, 0, 0) = 0;
                    BIT_OF(RIDER_MODEL((*(QuadzillaVehicle **)((u8 *)RACERS_GHOSTS(self->racers) + off))->rider)->flags151, 0, 0) = 0;
                    if (quad->tracks[0] != NULL) {
                        quad->tracks[0]->base.events &= ~GOEVENT_RENDER3D;
                        quad->tracks[1]->base.events &= ~GOEVENT_RENDER3D;
                    }
                    QuadzillaRider_ShowArms(quad->rider, 0);
                }
            }
        } else {
            for (i = 0, k = 0; i < self->players; k += 4, i++)
                QuadzillaEvent_FirstPerson(*(QuadzillaVehicle **)((u8 *)RACERS_VEHICLES(self->racers) + k), i);
        }
    }
    if (self->scene->base.water != NULL && GAME()->base.base.curCamera == 0) {
        rect[2] = 640;
        rect[0] = 0;
        rect[3] = 448;
        rect[1] = 0;
        VIRTUAL_CALL_AT(0x50, 0x30, void (*)(Renderer *, s32 *, s32))(g_renderer, rect, 2);
    }
    GameObject_Render3D(&self->base);
}

/* 0x00212c70 (88 B) vtable slot 6: the sound world back on (once
   loaded) */
void QuadzillaEvent_Activate(QuadzillaEvent *self)
{
    if (GAME()->base.base.sound != NULL && self->loading == 0)
        GO_CALL(GAME()->base.base.sound, GO_SLOT_ACTIVATE, void (*)(struct AuralScape *))(
            GAME()->base.base.sound);
    GameObject_Activate(&self->base);
}

/* 0x00212cd0 (100 B) vtable slot 4: the renderer's (slot 10 of its
   second vtable) and the sound world off */
void QuadzillaEvent_Deactivate(QuadzillaEvent *self)
{
    VIRTUAL_CALL_AT(0x50, 0x28, void (*)(Renderer *))(g_renderer);
    if (GAME()->base.base.sound != NULL)
        GO_CALL(GAME()->base.base.sound, GO_SLOT_DEACTIVATE, void (*)(struct AuralScape *))(
            GAME()->base.base.sound);
    GameObject_Deactivate(&self->base);
}

/* 0x00212d40 (876 B) vtable slot 23: a local player's key the children
   did not take. Before the start (not the attract mode; online, the
   network ready): the start - the views reset and the start asked for;
   online the host waits for every peer and sends the start time, a
   client asks for it. Start (9) during the race: the pads' motors
   stopped (racing) and the pause menu (slot 102). Whether it was taken */
int QuadzillaEvent_KeyDown(QuadzillaEvent *self, ControlEvent *ev, s32 a2)
{
    PSXInputDevice *pad;
    u32 flags;
    s32 i;
    s32 j;

    if (!(ev->device < self->players) || GameObject_KeyDown(&self->base, (s32)ev, a2))
        return 1;
    if (QS_U8(QS_NETWORK) && self->exitTime < 12.0f)
        return 0;
    flags = RS_S32(self->iface.status, RS_FLAGS);
    if (!(flags & RSF_RUNNING) && !(flags & RSF_COUNTDOWN) && ev->kind != 0 &&
        QS_S32(QS_EDITING) == 0 && (!QS_U8(QS_NETWORK) || QuadzillaNetwork_CanStart(QNET()))) {
        if (!QS_U8(QS_NETWORK)) {
            for (j = 0; j < self->players; j++)
                QuadzillaCameraController_ResetView(self->controllers[j]);
            self->startRequest = 1;
        } else {
            if (self->controllers[0]->mode == QCC_MODE_PRERACE)
                QuadzillaCameraController_SetMode(self->controllers[0], -1, -1, 0, 0, 1);
            if (QS_S32(QS_NET_HOSTING) != 0 && self->netStartSent == 0) {
                if (QuadzillaNetwork_AllFlag(QNET(), 1) || QuadzillaNetwork_AllFlag(QNET(), 4) ||
                    QuadzillaNetwork_AllFlag(QNET(), 0x10)) {
                    if (NET_ONLINE()) {
                        Net_GetTime(&self->netStartTime);
                        self->netStartTime += 1000;
                    }
                    QuadzillaNetwork_SendState(QNET(), 2, 1, self->netStartTime);
                    self->netStartSent = 1;
                }
            } else if (!(QS_U8(QS_PAD_USED))) {
                self->startRequest = 1;
            }
        }
    } else if (ev->code == 9 && !(RS_S32(self->iface.status, RS_FLAGS) & RSF_COUNTDOWN) &&
               !VideoFXManager_IsFaded(self->fx) &&
               (!QS_U8(QS_NETWORK) || self->ended == 0) && ev->device < self->players) {
        if (self->replay == 0 && self->ended == 0 && self->loading == 0) {
            for (i = 0; i < 4; i++) {
                pad = GAME()->base.base.control->base.devices[i];
                INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 0);
                pad = GAME()->base.base.control->base.devices[i];
                INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 1);
            }
        }
        return GO_CALL(self, EVENT_SLOT_MENU,
                       int (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
            self, 1, ev->device, OVERLAYS_FIELD(self->overlays, pauseMenu), 0);
    }
    return 0;
}

/* turn a recorded channel on or off (inlined) */
static inline void Event_EnableChannel(SimpleVCR *vcr, u32 ch, s32 on)
{
    if (ch < vcr->channelCount)
        vcr->enabled[ch] = on;
}

/* 0x002130b0 (268 B) a saved replay (path) played on the racer's
   recorder: every channel on, from the start; the replay runs, the quad
   out of the race */
void QuadzillaEvent_PlayReplay(QuadzillaEvent *self, const char *path, s32 racer)
{
    s32 i;

    if (!(((SimpleVCR **)self->replays)[racer] == NULL || !SimpleVCR_LoadBackup(((SimpleVCR **)self->replays)[racer], path))) {
        {
            SimpleVCR **slot = &self->replays[racer];

            i = 0;
            if (i < (s32)(*slot)->channelCount) {
                do {
                    Event_EnableChannel(*slot, i, 1);
                } while (++i < (s32)(*slot)->channelCount);
            }
        }
        SimpleVCR_Stop(((SimpleVCR **)self->replays)[racer]);
        {
            SimpleVCR *v = ((SimpleVCR **)self->replays)[racer];

            v->playing = 1;
            SimpleVCR_Play(v, 1e-06f);
        }
        self->replay = 1;
        REC_FLAGS(RACERS_VEHICLES(self->racers)[racer]->base.base.driver) |= RECF_OUT;
    }
}

/* 0x002131c0 (80 B) the recorders' next ticks sampled in full (not in a
   replay) */
void QuadzillaEvent_ForceSamples(QuadzillaEvent *self)
{
    s32 i;

    if (!(self->replay != 0)) {
        for (i = 0; i < RACERS_COUNT(self->racers); i++) {
        if (self->replays[i] != NULL)
            self->replays[i]->forceSample = 1;
    }
    }
}

/* 0x00213210 (2388 B) the sounds' names. "audio\Rider\rider.aud": the
   riders' voices (twelve sections) and the body impacts. "audio\
   vehicle.aud": each racer's engine set ("EngineSets": "Quad<n>" its set
   and kind), the sets made distinct within the budget (an "A" variant),
   their "<set> Params" and nine sections each; the quad impacts and the
   wrecks */
void QuadzillaEvent_LoadSounds(QuadzillaEvent *self)
{
    ParameterBlock pb;
    char section[0x110];
    char key[0x110];
    char value[0x108];
    float quad[2];
    char baseSet[0xc];
    char otherSet[0xc];
    char (*sets)[0x10];
    EngineSoundSet *e;
    void *p;
    s32 count;
    s32 n;
    s32 humans;
    s32 budget;
    char *s;
    s32 dup;
    s32 i;
    s32 k;

    strlen(g_audioDir);
    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, "audio\\Rider\\rider.aud", 0)) {
        ParameterBlock_dtor(&pb, -1);
        return;
    }
    p = Mem_New(0x104, kFile, 2553);
    if (p != NULL)
        p = (__typeof__(p))RiderSounds_ctor((RiderSounds *)p);
    self->riderSounds = (__typeof__(self->riderSounds))p;
    QuadzillaEvent_LoadSoundNames(&pb, "FemaleBang", &self->riderSounds->femaleBang);
    QuadzillaEvent_LoadSoundNames(&pb, "FemaleSmallWreck", &self->riderSounds->femaleSmallWreck);
    QuadzillaEvent_LoadSoundNames(&pb, "FemaleMedWreck", &self->riderSounds->femaleMedWreck);
    QuadzillaEvent_LoadSoundNames(&pb, "FemaleHardWreck", &self->riderSounds->femaleHardWreck);
    QuadzillaEvent_LoadSoundNames(&pb, "FemaleJostle", &self->riderSounds->femaleJostle);
    QuadzillaEvent_LoadSoundNames(&pb, "FemaleFall", &self->riderSounds->femaleFall);
    QuadzillaEvent_LoadSoundNames(&pb, "MaleBang", &self->riderSounds->maleBang);
    QuadzillaEvent_LoadSoundNames(&pb, "MaleSmallWreck", &self->riderSounds->maleSmallWreck);
    QuadzillaEvent_LoadSoundNames(&pb, "MaleMedWreck", &self->riderSounds->maleMedWreck);
    QuadzillaEvent_LoadSoundNames(&pb, "MaleHardWreck", &self->riderSounds->maleHardWreck);
    QuadzillaEvent_LoadSoundNames(&pb, "MaleJostle", &self->riderSounds->maleJostle);
    QuadzillaEvent_LoadSoundNames(&pb, "MaleFall", &self->riderSounds->maleFall);
    if (ParameterBlock_SelectSection(&pb, "BodyImpact")) {
        ParameterBlock_GetInt(&pb, "NumSounds", 0, &count);
        for (i = 1; i <= count; i++) {
            snprintf(key, 0x104, "Sound_%d", i);
            ParameterBlock_GetText(&pb, key, value, -1);
            s = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 2578);
            strcpy(s, value);
            ContainerList_String_Add(&self->riderSounds->bodyImpact, s);
        }
    }

    if (!QS_U8(QS_NETWORK))
        n = QuadzillaSettings_RacerCount(GAME()->settings);
    else
        n = 4;
    sets = (char (*)[0x10])Mem_Calloc(n, 0x10, kFile, 2589);
    if (!ParameterBlock_Open(&pb, "audio\\vehicle.aud", 0)) {
        ParameterBlock_dtor(&pb, -1);
        return;
    }
    ParameterBlock_SelectSection(&pb, "EngineSets");
    p = Mem_Alloc(n * 0xd0 + 0x10, kFile, 2600);
    self->engineSounds = (EngineSoundSet *)__construct_new_array(
        p, (void *)EngineSoundSet_ctor, (void *)EngineSoundSet_dtor, 0xd0, n);
    humans = QS_S32(QS_PLAYERS) + QS_S32(QS_FIELD_1870);
    otherSet[0] = '\0';
    baseSet[0] = '\0';
    budget = 12;
    for (i = 0; i < n; i++) {
        snprintf(key, 0x104, "Quad%d", GAME()->settings->quads[i]);
        ParameterBlock_GetFloats(&pb, key, quad, 2);
        snprintf(sets[i], 10, "%d", FTOI_N(quad[0]));
        *(s32 *)&sets[i][0xc] = FTOI_N(quad[1]);
    }
    budget -= 5;
    strcpy(baseSet, sets[0]);

    /* a set of another kind than the first racer's: a player's kept as is
       (a budget of 2), a computer's made its "A" variant (5) */
    for (i = 1; i < n; i++) {
        if (*(s32 *)&sets[0][0xc] != *(s32 *)&sets[i][0xc]) {
            if (i < humans) {
                budget -= 5;
                strcpy(otherSet, sets[i]);
            } else {
                budget -= 2;
                snprintf(otherSet, 10, "%sA", sets[i]);
                strcpy(sets[i], otherSet);
            }
            break;
        }
    }
    /* the rest share those sets once the budget is spent */
    for (i = 1; i < n; i++) {
        dup = 0;
        for (k = 0; k < i; k++) {
            if (strcmp(sets[i], sets[k]) == 0) {
                dup = 1;
                break;
            }
        }
        if (dup)
            continue;
        if (!(budget < 2)) {
            if (i < humans) {
                if (strcmp(otherSet, sets[i]) != 0) {
                    if (!(budget < 5)) {
                        budget -= 5;
                    } else {
                        if (*(s32 *)&sets[0][0xc] == *(s32 *)&sets[i][0xc])
                            strcpy(sets[i], baseSet);
                        else
                            strcpy(sets[i], otherSet);
                    }
                }
            } else if (strcmp(otherSet, sets[i]) != 0) {
                budget -= 2;
                strcat(sets[i], "A");
            }
        } else {
            if (*(s32 *)&sets[0][0xc] == *(s32 *)&sets[i][0xc])
                strcpy(sets[i], baseSet);
            else
                strcpy(sets[i], otherSet);
        }
    }

    for (i = 0; i < n; i++) {
        snprintf(section, 0x104, "%s Params", sets[i]);
        if (ParameterBlock_SelectSection(&pb, section)) {
            ParameterBlock_ReadFloat(&pb, "LowTorqueSpeed", &self->engineSounds[i].lowTorqueSpeed);
            ParameterBlock_ReadFloat(&pb, "MidTorqueSpeed", &self->engineSounds[i].midTorqueSpeed);
            ParameterBlock_ReadFloat(&pb, "AirborneTimeToDecel", &self->engineSounds[i].airborneTimeToDecel);
            ParameterBlock_ReadFloat(&pb, "MinAttenuationDistance", &self->engineSounds[i].minAttenuationDistance);
            ParameterBlock_ReadFloat(&pb, "MaxAttenuationDistance", &self->engineSounds[i].maxAttenuationDistance);
            ParameterBlock_ReadFloat(&pb, "DopplerFactor", &self->engineSounds[i].dopplerFactor);
            ParameterBlock_ReadFloat(&pb, "OverlapTime", &self->engineSounds[i].overlapTime);
        }
        snprintf(section, 0x104, "Idle-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].idle);
        snprintf(section, 0x104, "LowAccel-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].lowAccel);
        snprintf(section, 0x104, "MidAccel-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].midAccel);
        snprintf(section, 0x104, "HighAccel-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].highAccel);
        snprintf(section, 0x104, "Decel-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].decel);
        snprintf(section, 0x104, "Power-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].power);
        snprintf(section, 0x104, "Sputter-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].sputter);
        snprintf(section, 0x104, "Rev-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].rev);
        snprintf(section, 0x104, "Reset-%s", sets[i]);
        QuadzillaEvent_LoadSoundNames(&pb, section, &self->engineSounds[i].reset);
    }
    p = Mem_New(0x28, kFile, 2768);
    if (p != NULL)
        p = (__typeof__(p))ImpactSounds_ctor((ImpactSounds *)p);
    self->impactSounds = (__typeof__(self->impactSounds))p;
    QuadzillaEvent_LoadSoundNames(&pb, "QuadToQuadImpact", &self->impactSounds->quadToQuad);
    QuadzillaEvent_LoadSoundNames(&pb, "Wreck", &self->impactSounds->wreck);
    if (sets != NULL)
        Mem_Free(sets, kFile, 2773);
    ParameterBlock_dtor(&pb, -1);
}

/* 0x00213b70 (124 B) the sounds' names freed */
void QuadzillaEvent_UnloadSounds(QuadzillaEvent *self)
{
    if (self->riderSounds != NULL)
        RiderSounds_dtor(self->riderSounds, 1);
    if (!QS_U8(QS_NETWORK))
        QuadzillaSettings_RacerCount(GAME()->settings);
    __destroy_new_array(self->engineSounds, (void *)EngineSoundSet_dtor);
    self->engineSounds = NULL;
    if (self->impactSounds != NULL)
        ImpactSounds_dtor(self->impactSounds, 1);
}

/* 0x00213bf0 (440 B) vtable slot 65: the event's sounds. The rain's loop
   (in rain); the crowd's (with "CrowdPresent", not hockey; dropped when
   it does not initialize); the intro and outro music ("IntOut\
   intout.aud"; not in the attract mode) */
void QuadzillaEvent_CreateSounds(QuadzillaEvent *self)
{
    SoundEmitterParams params;                  /* not set (as the original) */
    void *p;

    if (self->scene->weatherType == WEATHER_RAIN)
        QuadzillaAudio_LoopSound(&self->rainSound, "rain.vag", 0x81, self->scene->base.soundGroup);
    if (self->scene->crowdPresent != 0 && QS_S32(QS_EVENT_TYPE) != EVENT_HOCKEY) {
        p = Mem_New(0x240, kFile, 2813);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaCrowdReactionSoundEmitter_ctor( (QuadzillaCrowdReactionSoundEmitter *)p, GAME()->base.base.sound, GAME()->sfxGroup, 10, 1);
        self->crowd = (__typeof__(self->crowd))p;
        if (self->crowd != NULL &&
            !GO_CALL(self->crowd, GO_SLOT_SELF, GameObject *(*)(GameObject *))(self->crowd)) {
            if (self->crowd != NULL &&
                !GO_CALL(self->crowd, GO_SLOT_RELEASE, int (*)(GameObject *))(self->crowd))
                self->crowd = NULL;
        }
    }
    if (!(QS_S32(QS_EDITING))) {
        p = Mem_New(0x220, kFile, 2823);
        if (p != NULL)
            p = (__typeof__(p))ResponseEmitter_ctor((ResponseEmitter *)p, GAME()->base.base.sound, GAME()->musicGroup, 6, 1, 1);
        self->music = (__typeof__(self->music))p;
        ResponseEmitter_Setup(self->music, &params, (const Vec4 *)&s_origin, (const Vec4 *)&s_origin, 2, 0, 1, 20.0f, 100.0f);
        ResponseEmitter_LoadFile(self->music, "IntOut\\intout.aud", "IntOut", -1);
        GameObject_AddChild(&self->base, &self->music->base.base, 2);
    }
}

#define CAM(i)                  (&self->cameras[i]->base)

/* 0x00213db0 (1616 B) vtable slot 56: the views laid out. The renderer's
   viewports reset; every camera and controller off, the cameras' screens
   (4:3, or 16:9 widescreen); by the layout: four quarters, three (the
   fourth quarter empty), two side by side, two above each other, or one
   (view's) full screen - those cameras and controllers on and the game's
   cameras set; the scene's per-event setup; each controller's layout (a
   pre-race or hockey camera keeps one view) */
#define CAMP(i) (&cams[i]->base)
void QuadzillaEvent_SetLayout(QuadzillaEvent *self, s32 view)
{
    QuadzillaCameraController *c;
    s32 i;

    VIRTUAL_CALL_AT(0x50, 0x24, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, 0x28, void (*)(Renderer *))(g_renderer);
    {
    __typeof__(self->cameras[0]) *cams = self->cameras;
    __typeof__(self->controllers[0]) *ctls = self->controllers;

    for (i = 0; i < 4; i++) {
        if (cams[i] != NULL) {
            GO_CALL(cams[i], GO_SLOT_DEACTIVATE, void (*)(struct PSXCamera *))(
                cams[i]);
            if (QS_S32(QS_WIDESCREEN) != 0)
                Camera_SetScreen(CAMP(i), 1.7777778f, 640, 448);
            else
                Camera_SetScreen(CAMP(i), 1.3333334f, 640, 448);
        }
        if (ctls[i] != NULL)
            GO_CALL(ctls[i], GO_SLOT_DEACTIVATE,
                    void (*)(struct QuadzillaCameraController *))(ctls[i]);
    }
    switch (self->layout) {
    case 0:
        GO_CALL(cams[view], GO_SLOT_ACTIVATE, void (*)(struct PSXCamera *))(
            cams[view]);
        GO_CALL(ctls[view], GO_SLOT_ACTIVATE,
                void (*)(struct QuadzillaCameraController *))(ctls[view]);
        VIRTUAL_CALL(GAME(), base.base.vptr, GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *, Camera *))(GAME(), CAMP(view), NULL, NULL,
                                                                NULL);
        Camera_SetViewportClamped(CAMP(view), 0, 0, CAMP(view)->width, CAMP(view)->height);
        break;
    case 1:
        for (i = 0; i < 2; i++) {
            GO_CALL(cams[i], GO_SLOT_ACTIVATE, void (*)(struct PSXCamera *))(
                cams[i]);
            GO_CALL(ctls[i], GO_SLOT_ACTIVATE,
                    void (*)(struct QuadzillaCameraController *))(ctls[i]);
        }
        VIRTUAL_CALL(GAME(), base.base.vptr, GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *, Camera *))(GAME(), CAMP(0), CAMP(1), NULL,
                                                                NULL);
        Camera_SetViewportClamped(CAMP(0), 0, 0, CAMP(0)->width, CAMP(0)->height / 2);
        Camera_SetViewportClamped(CAMP(1), 0, CAMP(1)->height / 2, CAMP(1)->width,
                                  CAMP(1)->height / 2);
        break;
    case 2:
        for (i = 0; i < 2; i++) {
            GO_CALL(cams[i], GO_SLOT_ACTIVATE, void (*)(struct PSXCamera *))(
                cams[i]);
            GO_CALL(ctls[i], GO_SLOT_ACTIVATE,
                    void (*)(struct QuadzillaCameraController *))(ctls[i]);
        }
        VIRTUAL_CALL(GAME(), base.base.vptr, GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *, Camera *))(GAME(), CAMP(0), CAMP(1), NULL,
                                                                NULL);
        Camera_SetViewportClamped(CAMP(0), 0, 0, CAMP(0)->width / 2, CAMP(0)->height);
        Camera_SetViewportClamped(CAMP(1), CAMP(1)->width / 2, 0, CAMP(1)->width / 2,
                                  CAMP(1)->height);
        break;
    case 3:
        for (i = 0; i < 3; i++) {
            GO_CALL(cams[i], GO_SLOT_ACTIVATE, void (*)(struct PSXCamera *))(
                cams[i]);
            GO_CALL(ctls[i], GO_SLOT_ACTIVATE,
                    void (*)(struct QuadzillaCameraController *))(ctls[i]);
        }
        VIRTUAL_CALL(GAME(), base.base.vptr, GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *, Camera *))(GAME(), CAMP(0), CAMP(1), CAMP(2),
                                                                NULL);
        Camera_SetViewportClamped(CAMP(0), 0, 0, CAMP(0)->width / 2, CAMP(0)->height / 2);
        Camera_SetViewportClamped(CAMP(1), CAMP(1)->width / 2, 0, CAMP(1)->width / 2,
                                  CAMP(1)->height / 2);
        Camera_SetViewportClamped(CAMP(2), 0, CAMP(2)->height / 2, CAMP(2)->width / 2,
                                  CAMP(2)->height / 2);
        break;
    case 4:
        for (i = 0; i < 4; i++) {
            GO_CALL(cams[i], GO_SLOT_ACTIVATE, void (*)(struct PSXCamera *))(
                cams[i]);
            GO_CALL(ctls[i], GO_SLOT_ACTIVATE,
                    void (*)(struct QuadzillaCameraController *))(ctls[i]);
        }
        VIRTUAL_CALL(GAME(), base.base.vptr, GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *, Camera *))(GAME(), CAMP(0), CAMP(1), CAMP(2),
                                                                CAMP(3));
        Camera_SetViewportClamped(CAMP(0), 0, 0, CAMP(0)->width / 2, CAMP(0)->height / 2);
        Camera_SetViewportClamped(CAMP(1), CAMP(1)->width / 2, 0, CAMP(1)->width / 2,
                                  CAMP(1)->height / 2);
        Camera_SetViewportClamped(CAMP(2), 0, CAMP(2)->height / 2, CAMP(2)->width / 2,
                                  CAMP(2)->height / 2);
        Camera_SetViewportClamped(CAMP(3), CAMP(3)->width / 2, CAMP(3)->height / 2,
                                  CAMP(3)->width / 2, CAMP(3)->height / 2);
        break;
    }
    }
    if (self->scene != NULL)
        QuadzillaScene_SetupForEvent(self->scene);
    if (self->controllers[0] != NULL) {
        for (i = 0; i < self->players; i++) {
            c = self->controllers[i];
            if (c != NULL)
                QuadzillaCameraController_SetLayout(
                    c, (c->mode == QCC_MODE_PRERACE || c->mode == QCC_MODE_HOCKEY) ? 0 : self->layout, 0);
        }
    }
}
#undef CAMP


/* 0x00214400 (220 B) the layout for players (-1: the event's): 4 and 3
   theirs, 2 side by side (above each other with the profile's choice), 1
   one view; one view while the first camera is at the start, on TV or
   hockey's */
void QuadzillaEvent_UpdateLayout(QuadzillaEvent *self, s32 players)
{
    u8 *profile;

    if (players < 0)
        players = self->players;
    switch (players) {
    case 1:
        self->layout = 0;
        break;
    case 2: {
        s32 v;

        profile = (u8 *)QS_PTR(QS_PROFILE);
        if (profile != NULL && profile[0x6a2] == 0)
            v = 2;
        else
            v = 1;
        self->layout = v;
        break;
    }
    case 3:
        self->layout = 3;
        break;
    case 4:
        self->layout = 4;
        break;
    default:
        self->layout = 0;
        break;
    }
    if (self->controllers[0] != NULL && (self->controllers[0]->mode == QCC_MODE_PRERACE || self->controllers[0]->mode == QCC_MODE_TV || self->controllers[0]->mode == QCC_MODE_HOCKEY)) {
        self->layout = 0;
        return;
    }
}

/* 0x002144e0 (192 B) count cameras, 640 x 448 at 4:3. Whether all were
   made */
int QuadzillaEvent_CreateCameras(QuadzillaEvent *self, s32 count)
{
    void *p;
    s32 i;

    for (i = 0; i < count; i++) {
        p = Mem_New(0x350, kFile, 3015);
        if (p != NULL)
            p = (__typeof__(p))PSXCamera_ctor((PSXCamera *)p, 1);
        if (((PSXCameraM *)(self->cameras[i] = (__typeof__(self->cameras[i]))p))
                ->Init(640, 448, 1.3333334f) == NULL)
            return 0;
    }
    return 1;
}

/* 0x002145a0 (396 B) count controllers (online one, the local racer's):
   each on its camera and racer, the settings' camera mode and preset
   (hockey's camera for the first view), its camera placed in the first
   zone's space. Whether all were made */
int QuadzillaEvent_CreateControllers(QuadzillaEvent *self, s32 count)
{
    void *p;
    s32 mode;
    s32 racer;
    s32 i;

    if (QS_U8(QS_NETWORK))
        count = 1;
    for (i = 0; i < count; i++) {
        p = Mem_New(0xc0, kFile, 3045);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaCameraController_ctor((QuadzillaCameraController *)p, 1);
        self->controllers[i] = (__typeof__(self->controllers[i]))p;
        mode = (i == 0 && QS_S32(QS_EVENT_TYPE) == EVENT_HOCKEY) ? QCC_MODE_HOCKEY : GAME()->settings->cameraModes[i];
        racer = QS_U8(QS_NETWORK) ? QS_S32(QS_NET_PLAYER) : i;
        if (QuadzillaCameraController_Init(self->controllers[i], CAM(i), self->layout, self->scene,
                                           self, 0, i, RACERS_VEHICLES(self->racers)[racer], mode,
                                           GAME()->settings->cameraPresets[i]) ==
            NULL)
            return 0;
        Camera_Place(CAM(i), self->scene->base.visSpaces[0], 2);
    }
    return 1;
}

/* 0x00214730 (8 B) vtable slot 58: the track's toy file read (the event's
   own; nothing here). 1 */
int QuadzillaEvent_ReadTrackInfo(QuadzillaEvent *self, ParameterBlock *pb)
{
    return 1;
}

/* 0x00214740 (260 B) vtable slot 59: the event's toy file: "Radar"'s
   texture and rectangle, "SceneInfo"'s rider spacing. 1 */
int QuadzillaEvent_ReadEventInfo(QuadzillaEvent *self, ParameterBlock *pb)
{
    if (ParameterBlock_SelectSection(pb, "Radar")) {
        ParameterBlock_GetText(pb, "Texture", self->radarTexture, 0x40);
        ParameterBlock_GetFloat(pb, "Left", -1.0f, &self->radarRect.x);
        ParameterBlock_GetFloat(pb, "Top", -1.0f, &self->radarRect.y);
        ParameterBlock_GetFloat(pb, "Right", 10.0f, &self->radarRect.z);
        ParameterBlock_GetFloat(pb, "Bottom", 10.0f, &self->radarRect.w);
    }
    if (ParameterBlock_SelectSection(pb, "SceneInfo"))
        ParameterBlock_GetFloat(pb, "RiderSpacing", 15.0f, &self->riderSpacing);
    return 1;
}

/* the racers' name fonts */
/* 0x00214850 (100 B) the name fonts loaded (their textures not swizzled).
   1 */
int QuadzillaEvent_LoadFonts(QuadzillaEvent *self)
{
    const char *names[4] = { "wname", "wnumber", "bname", "bnumber" };
    s32 saved;

    saved = g_texSwizzle8;
    g_texSwizzle8 = 0;
    ScreenTextFontManager_LoadFonts(GAME()->fonts, 4, names, 0);
    g_texSwizzle8 = saved;
    return 1;
}

/* 0x002148c0 (116 B) the name fonts unloaded (the overlays drew the names
   by then) */
void QuadzillaEvent_UnloadNameFonts(QuadzillaEvent *self)
{
    ScreenTextFontManager_UnloadFont(GAME()->fonts, "wname");
    ScreenTextFontManager_UnloadFont(GAME()->fonts, "wnumber");
    ScreenTextFontManager_UnloadFont(GAME()->fonts, "bname");
    ScreenTextFontManager_UnloadFont(GAME()->fonts, "bnumber");
}

/* 0x00214940 (572 B) vtable slot 57: the scene read. The track's textures
   from its directory; the .scn (the event's variant "<track><code>",
   treasure hunt's "<track>endl"; else the track's), its info; the sounds;
   the track's toy file (slot 58) and the variant's (slot 59). Whether the
   info loaded */
int QuadzillaEvent_LoadScene(QuadzillaEvent *self)
{
    char track[0x110];
    char code[0x10];
    char name[0x110];
    char variant[0x110];
    QuadzillaScene *scene;

    strcpy(track, (char *)GAME()->settings + QS_TRACK);
    strcpy(g_sceneTextureDir, g_trackPath);
    QuadzillaSettings_GetEventCode(GAME()->settings, code, -1);
    strcpy(variant, track);
    strcat(variant, code);
    if (QS_S32(QS_EVENT_TYPE) == EVENT_TREASURE_HUNT)
        snprintf(name, 0x104, "%sendl", track);
    else
        strcpy(name, variant);
    scene = self->scene;
    GO_CALL(scene, GO_SLOT_SELF, GameObject *(*)(QuadzillaScene *))(scene);
    if (!GO_CALL(self->scene, SCENE_SLOT_OPEN, int (*)(QuadzillaScene *, const char *))(self->scene,
                                                                                       name))
        GO_CALL(self->scene, SCENE_SLOT_OPEN, int (*)(QuadzillaScene *, const char *))(self->scene,
                                                                                      track);
    if (!GO_CALL(self->scene, SCENE_SLOT_LOAD_INFO, int (*)(QuadzillaScene *))(self->scene))
        return 0;
    GO_CALL(self->scene, SCENE_SLOT_CLOSE, void (*)(QuadzillaScene *))(self->scene);
    if (GO_CALL(self->scene, SCENE_SLOT_OPEN_SOUNDS, int (*)(QuadzillaScene *, const char *))(
            self->scene, track)) {
        GO_CALL(self->scene, SCENE_SLOT_LOAD_SOUNDS, void (*)(QuadzillaScene *))(self->scene);
        GO_CALL(self->scene, SCENE_SLOT_CLOSE_SOUNDS, void (*)(QuadzillaScene *))(self->scene);
    }
    if (GO_CALL(self->scene, SCENE_SLOT_OPEN_TOY, int (*)(QuadzillaScene *, const char *))(
            self->scene, track)) {
        GO_CALL(self->scene, SCENE_SLOT_LOAD_TOY, void (*)(QuadzillaScene *))(self->scene);
        GO_CALL(self, EVENT_SLOT_READ_TRACK_INFO, int (*)(QuadzillaEvent *, ParameterBlock *))(
            self, self->scene->base.scn);
        GO_CALL(self->scene, SCENE_SLOT_CLOSE_TOY, void (*)(QuadzillaScene *))(self->scene);
    }
    if (GO_CALL(self->scene, SCENE_SLOT_OPEN_TOY, int (*)(QuadzillaScene *, const char *))(
            self->scene, variant)) {
        GO_CALL(self->scene, SCENE_SLOT_LOAD_TOY, void (*)(QuadzillaScene *))(self->scene);
        GO_CALL(self, EVENT_SLOT_READ_EVENT_INFO, int (*)(QuadzillaEvent *, ParameterBlock *))(
            self, self->scene->base.scn);
        GO_CALL(self->scene, SCENE_SLOT_CLOSE_TOY, void (*)(QuadzillaScene *))(self->scene);
    }
    return 1;
}

/* 0x00214b80 (404 B) vtable slot 61: the scene built - its spaces, lights,
   fog (the defaults), zone models, colliders, sky cubes, terrain, eco
   system, water and its displacement (for the layout and players), the
   ambient and model sounds; a listener a player. 1 */
int QuadzillaEvent_BuildScene(QuadzillaEvent *self)
{
    s32 i;

    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_SPACES, void (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_LIGHTS, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_FOG, void (*)(float, float, QuadzillaScene *))(
        -1.0f, -1.0f, self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_ZONE_MODELS, int (*)(QuadzillaScene *))(self->scene);
    GO_CALL(self->scene, SCENE_SLOT_CREATE_COLLIDERS, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    QuadzillaScene_CreateSkyCubes(self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_TERRAIN, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_ECO_SYSTEM, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_WATER, int (*)(QuadzillaScene *, s32, s32, s32))(
        self->scene, self->layout, self->players, 1);
    GO_CALL(self->scene, SCENE_SLOT_CREATE_WATER_DISPLACEMENT, int (*)(QuadzillaScene *, s32, s32))(
        self->scene, self->layout, self->players);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_AMBIENT_SOUNDS, int (*)(QuadzillaScene *))(self->scene);
    GO_CALL(self->scene, SCENE_SLOT_CREATE_SOULTREE_SOUNDS, int (*)(QuadzillaScene *))(self->scene);
    for (i = 0; !(i >= self->players); i++)
        AuralScape_AddListener(GAME()->base.base.sound, i, 2.5f, 1.0f);
    self->field_80 = 0;
    RetrieveTweak_Run(NULL);
    return 1;
}

/* 0x00214d20 (176 B) vtable slot 62: the scene's animations, particles,
   emitters, triggers' links; no weather chance with more players; the
   weather. 1 */
int QuadzillaEvent_BuildEffects(QuadzillaEvent *self)
{
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_CREATE_ANIMATIONS, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    QuadzillaScene_CreateParticles(self->scene);
    GO_CALL(self->scene, SCENE_SLOT_CREATE_EMITTERS, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    GO_CALL(self->scene, SCENE_SLOT_LINK_TRIGGERS, int (*)(QuadzillaScene *))(self->scene);
    self->field_80 = 0;
    if (1 < QS_S32(QS_PLAYERS) && self->scene->weather != NULL)
        self->scene->weather->chance = 0.0f;
    QuadzillaScene_CreateWeather(self->scene);
    return 1;
}

/* 0x00214dd0 (228 B) vtable slot 60: the racers (four online): the sounds'
   names read from "AudioTbl", the racers made on the scene's terrain, the
   names freed. 1 */
int QuadzillaEvent_LoadRacers(QuadzillaEvent *self)
{
    void *p;
    s32 n;

    n = QS_U8(QS_NETWORK) ? 4 : QuadzillaSettings_RacerCount(GAME()->settings);
    ResourcePack_Open("AudioTbl", 0x100, 0, 0, 1, 0, 0);
    QuadzillaEvent_LoadSounds(self);
    ResourcePack_Close("AudioTbl", 0x100, 0, 1);
    p = Mem_New(0xc0, kFile, 3307);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaRacers_ctor((struct QuadzillaRacers *)p);
    self->racers = (__typeof__(self->racers))p;
    QuadzillaRacers_Init(self->racers, self, self->scene, self->scene->base.terrain, n);
    QuadzillaEvent_UnloadSounds(self);
    return 1;
}

/* 0x00214ec0 (220 B) vtable slot 63: the shadows - the light at 150; one
   view: a racer's (the first) at LOD 3 and the others'; more: the players'
   and the computer's at LOD 5 (online, four players') - and none for the
   rest. 1 */
int QuadzillaEvent_LoadShadows(QuadzillaEvent *self)
{
    s32 others;
    s32 size;
    s32 lod;
    s32 players;
    s32 n;

    if (QS_U8(QS_NETWORK)) {
        players = 4;
        size = 2;
        others = 0;
        lod = 5;
    } else {
        n = QuadzillaSettings_RacerCount(GAME()->settings);
        players = self->players;
        if (players > 1) {
            others = n - players;
            size = 2;
            lod = 5;
        } else {
            others = n - 1;
            players = 1;
            size = 2;
            lod = 3;
        }
    }
    QuadzillaScene_SetShadowLight(self->scene, 150.0f);
    QuadzillaScene_CreateRacerShadows(self->scene, players, size, others, lod);
    QuadzillaScene_AddEmptyShadows(self->scene, 0, size);
    return 1;
}

/* 0x00214fa0 (8 B) vtable slot 64: the tree with the overlays */
int QuadzillaEvent_AttachTree(QuadzillaEvent *self)
{
    return QuadzillaEvent_AttachTreeEx(self, 1);
}

/* 0x00214fb0 (316 B) the event's children: the scene's render list (with
   the cameras), the racers, the recorders (not online), the controllers;
   with withOverlays the overlays. Whether the first two were added */
int QuadzillaEvent_AttachTreeEx(QuadzillaEvent *self, s32 withOverlays)
{
    s32 i;

    if (self->scene != NULL &&
        !GameObject_AddChild(&self->base,
                             (GameObject *)QuadzillaScene_MakeRenderList(
                                 self->scene, (GameObject **)self->cameras, self->players),
                             GOEVENT_ALL))
        return 0;
    if (self->racers != NULL &&
        !GameObject_AddChild(&self->base, (GameObject *)self->racers, GOEVENT_ALL))
        return 0;
    if (!QS_U8(QS_NETWORK)) {
        for (i = 0; i < RACERS_COUNT(self->racers); i++)
            GameObject_AddChild(&self->base, (GameObject *)self->replays[i], 2);
    }
    for (i = 0; i < 4; i++) {
        if (self->controllers[i] != NULL)
            GameObject_AddChild(&self->base, (GameObject *)self->controllers[i], 0x22);
    }
    if (withOverlays != 0 && self->overlays != NULL)
        GameObject_AddChild(&self->base, self->overlays, GOEVENT_ALL);
    return 1;
}

/* 0x002150f0 (8 B) vtable slot 78 */
void QuadzillaEvent_End(QuadzillaEvent *self)
{
}

/* 0x00215100 (740 B) vtable slot 72: the event left (once). The results
   page (online, the network's; a race's results go to the ranking's
   page by kind; an objective's to its own in a championship; training
   back to its menu); the settings told; online the session ended; the
   loading screen's state; the sounds and music stopped, the UI's sounds
   released, the pads' motors off, a fade out */
void QuadzillaEvent_Exit(QuadzillaEvent *self, s32 how)
{
    PSXInputDevice *pad;
    void *music;
    s32 i;

    if (self->field_144 != 0)
        return;
    if (QS_U8(QS_NETWORK))
        self->resultsPage = QuadzillaEvent_NetResultsPage(self, NET_S32(NET_MODE));
    if (self->resultsPage == 6) {
        switch (QS_S32(QS_EVENT_TYPE)) {
        case EVENT_SHORT_ENDURO:
        case EVENT_LONG_ENDURO:
        case EVENT_NATIONAL:
        case EVENT_STADIUM:
        case EVENT_SUPERCROSS:
            QS_RANKING(GAME()->settings) = 1;
            break;
        case EVENT_OBJECTIVE:
            if (!(!QS_U8(QS_KEEP_RESULTS)))
        self->resultsPage = 5;
    else
        QS_RANKING(GAME()->settings) = 2;
            break;
        case EVENT_FREE_RIDE:
            if ((QS_S32(QS_CATEGORY) == 2 || QS_S32(QS_CATEGORY) == 3))
        QS_RANKING(GAME()->settings) = 2;
    else
        QS_RANKING(GAME()->settings) = 1;
            break;
        case EVENT_TRAINING:
            self->resultsPage = 1;
            break;
        case EVENT_KING_OF_THE_HILL:
        case EVENT_TAG:
        case EVENT_HOCKEY:
        case EVENT_TREASURE_HUNT:
            QS_RANKING(GAME()->settings) = 3;
            break;
        }
    }
    if (self->loadState == 4)
        QuadzillaSettings_SetResultsPage(GAME()->settings, self->resultsPage);
    if (QS_U8(QS_NETWORK)) {
        if (NET_S32(NET_MODE) == NETMODE_ONLINE && QS_S32(QS_NET_HOSTING) != 0) {
            MGCLNetworkConnection_EndGame(g_mgclConnection);
            self->field_164 = 1;
        } else if (NET_S32(NET_MODE) == NETMODE_LAN) {
            LanNetworkConnection_EndGame(g_lanConnection);
        }
    }
    QuadzillaUILoadManager_SetState((QuadzillaUILoadManager *)GAME()->loadManager,
                                    self->loadState);
    if (self->crowd != NULL)
        GO_CALL(self->crowd, SE_SLOT_STOP, void (*)(GameObject *))(self->crowd);
    GO_CALL(self->scene->base.soundGroup, GROUP_SLOT_STOP_ALL, void (*)(PSXSoundGroup *))(
        self->scene->base.soundGroup);
    GO_CALL(GAME()->sfxGroup, GROUP_SLOT_STOP_ALL, void (*)(PSXSoundGroup *))(GAME()->sfxGroup);
    music = GAME()->jukebox->music;
    GO_CALL(music, MUSIC_SLOT_STOP, void (*)(void *, float))(music, 0.0f);
    if (self->music != NULL)
        GO_CALL(self->music, SE_SLOT_STOP, void (*)(ResponseEmitter *))(self->music);
    SND_CALL(AUDIO(), IFACE_SLOT_RELEASE_UI, void (*)(PSXSoundInterface *))(AUDIO());
    g_renderer->field_2c = 1;
    for (i = 0; i < 4; i++) {
        pad = GAME()->base.base.control->base.devices[i];
        INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 0);
        pad = GAME()->base.base.control->base.devices[i];
        INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 1);
    }
    VideoFXManager_FadeOut(self->fx, 250, 0);
    self->field_144 = 1;
}

/* 0x002153f0 (8 B) vtable slot 73: the arena's centre (the crowd's camera
   flashes'), and its radius */
int QuadzillaEvent_ArenaCenter(QuadzillaEvent *self, Vec4 *center, float *radius)
{
    return QuadzillaScene_CrowdCenter(self->scene, center, radius);
}

/* 0x00215400 (92 B) the players' listeners removed */
void QuadzillaEvent_RemoveListeners(QuadzillaEvent *self, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++)
        AuralScape_RemoveListener(GAME()->base.base.sound, i);
}

/* a recorder's channel switched (those it has) */
static inline void SimpleVCR_EnableChannel(SimpleVCR *vcr, u32 ch, s32 on)
{
    if (ch < vcr->channelCount)
        vcr->enabled[ch] = on;
}

/* 0x00215460 (1080 B) vtable slot 68: the race restarted. Loading again;
   a replay stopped (the recorders' channels off, the quads back in, the
   draw distance, the marker lights); the ghosts' throttles closed; the
   sounds stopped, a fade; the racers on (but in training); the status
   restarted; supercross's scene restarted, else its animations; the
   controllers reset (online on the local racer); the overlays; the music
   stopped; unpaused; the start asked for (online: the host told, the
   handshake again) */
int QuadzillaEvent_Restart(QuadzillaEvent *self)
{
    SimpleVCR *vcr;
    void *music;
    s32 i;
    s32 r;
    QuadzillaVehicle *quad;

    self->loading = 1;
    self->earned = 0;
    self->lastLap = 0;
    self->recordSaved = 0;
    if (self->replay != 0) {
        self->replay = 0;
        for (r = 0; r < RACERS_COUNT(self->racers); r++) {
            if (QS_U8(QS_NETWORK))
                continue;
            quad = RACERS_VEHICLES(self->racers)[r];
            vcr = self->replays[r];
            if (vcr != NULL) {
                for (i = 0; i < (s32)vcr->channelCount; i++)
                    SimpleVCR_EnableChannel(vcr, i, 0);
                REC_FLAGS(quad->base.base.driver) &= ~RECF_OUT;
                vcr->playing = 0;
            }
            if (QS_S32(QS_PLAYERS) > 1 && QS_S32(QS_EVENT_TYPE) != EVENT_HOCKEY)
                PSXRenderableObject_SetNearDistance(0.0f);
            else
                PSXRenderableObject_SetNearDistance(130.0f);
            if (quad->markers != NULL)
                ST_CALL((SoultreeObject *)quad->markers, ST_SLOT_ACTIVATE, void (*)(SoultreeObject *))(
                    (SoultreeObject *)quad->markers);
        }
    }
    if (RACERS_GHOSTS(self->racers) != NULL) {
        for (r = 0; r < RACERS_COUNT(self->racers); r++)
            RACERS_GHOSTS(self->racers)[r]->base.base.engine->throttle = 0.0f;
    }
    if (GAME()->base.base.sound != NULL)
        AuralScape_StopAll(GAME()->base.base.sound);
    GO_CALL(GAME()->sfxGroup, GROUP_SLOT_STOP_ALL, void (*)(PSXSoundGroup *))(GAME()->sfxGroup);
    if (self->scene->base.soundGroup != NULL)
        GO_CALL(self->scene->base.soundGroup, GROUP_SLOT_STOP_ALL, void (*)(PSXSoundGroup *))(
            self->scene->base.soundGroup);
    if (self->fx != NULL) {
        VideoFXManager_FadeOut(self->fx, 100, 0);
        VideoFXManager_FadeIn(self->fx, 250, 1);
    }
    if (QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING)
        GO_CALL(self, EVENT_SLOT_ACTIVATE_RACERS, void (*)(QuadzillaEvent *, s32))(self, 1);
    RaceStatus_Start(self->iface.status);
    self->ended = 0;
    if (QS_S32(QS_EVENT_TYPE) != EVENT_SUPERCROSS) {
        if (self->scene->base.animations != NULL)
            AnimationManager_RestartAll(self->scene->base.animations, 0.0f);
    } else {
        GO_CALL(self->scene, SCENE_SLOT_RESTART, void (*)(QuadzillaScene *))(self->scene);
    }
    for (r = 0; r < self->players; r++)
        QuadzillaCameraController_Reset(self->controllers[r]);
    if (QS_U8(QS_NETWORK))
        QuadzillaCameraController_SetVehicle(self->controllers[0],
                                             RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)]);
    QuadzillaOverlayManager_Restart((QuadzillaOverlayManager *)self->overlays);
    music = GAME()->jukebox->music;
    GO_CALL(music, MUSIC_SLOT_STOP, void (*)(void *, float))(music, 0.0f);
    if (self->music != NULL)
        GO_CALL(self->music, SE_SLOT_STOP, void (*)(ResponseEmitter *))(self->music);
    GAME()->base.base.paused = 0;
    if (QS_U8(QS_NETWORK)) {
        if (QS_S32(QS_NET_HOSTING) != 0)
            QuadzillaNetwork_SendState(QNET(), 4, 1, 0);
        QuadzillaCameraController_SetMode(self->controllers[0], -1, -1, 0, 0, 1);
        self->field_158 = 1;
        self->netStartSent = 0;
        self->netTimed = 0;
        self->netStartTime = 0;
        QuadzillaNetwork_SetSync(QNET(), 0);
    } else {
        self->startRequest = 1;
    }
    self->lapRecord = 0;
    return 1;
}

/* 0x002158a0 (84 B) vtable slot 69: the racers on or off; online the
   network told. 1 */
int QuadzillaEvent_ActivateRacers(QuadzillaEvent *self, s32 on)
{
    if (self->racers != NULL) {
        QuadzillaRacers_ResetToStart(self->racers, self, on);
        if (QS_U8(QS_NETWORK))
            QuadzillaNetwork_EventBegun(QNET());
    }
    return 1;
}

/* a gate placed where its model is: the model's position, its x axis
   scaled by its size the gate's size, its z axis the gate's facing; the
   gate found on the track */
#define QuadzillaEvent_PlaceGate(track, gate, model) \
    do { \
    float scale; \
 \
    (gate)->pos.x = (model)->world[3].x; \
    (gate)->pos.y = (model)->world[3].y; \
    (gate)->pos.z = (model)->world[3].z; \
    scale = (model)->half.x; \
    (gate)->field_70 = scale; \
    (gate)->field_74 = (model)->half.y; \
    (gate)->size.x = (model)->world[0].x * scale; \
    (gate)->size.y = (model)->world[0].y * scale; \
    (gate)->size.z = (model)->world[0].z * scale; \
    (gate)->dir.x = (model)->world[2].x; \
    (gate)->dir.y = (model)->world[2].y; \
    (gate)->dir.z = (model)->world[2].z; \
    Track_FindNearest((track), &(gate)->pos, (gate)->trackPos, NULL, 1); \
    } while (0)

/* s's last c (NULL: none): the end found, then back to the start (inlined) */
static inline char *Str_FindLast(char *s, char c)
{
    char *start = s;

    while (*s++ != '\0')
        ;
    do {
        s--;
    } while (s != start && *s != c);
    return (*s == c) ? s : NULL;
}

/* 0x00215900 (1140 B) the race's track (the settings' path, its ".tdf";
   none: 0): its heights set, a child; the gates on the ground, then at
   their models (the first zone's "natsgate" the start, the stadium's
   "stfgate" or "natfgate" the finish). Whether there is one */
int QuadzillaEvent_LoadRaceTrack(QuadzillaEvent *self)
{
    char path[0x110];
    char finish[0x100];
    char *dot;
    void *p;
    SceneObjectList *models;
    s32 i;
    s32 **it;
    SoultreeObject *model;
    s32 *m;

    QuadzillaSettings_GetTrackPath(GAME()->settings, path, 0x104, -1, -1);
    dot = Str_FindLast(path, '.');
    if (dot != NULL)
        strcpy(dot, ".tdf");
    else
        strcat(path, ".tdf");
    if (File_Exists(g_fileReader, path)) {
        p = Mem_New(0xb0, kFile, 3801);
        if (p != NULL)
            p = Track_ctor((Track *)p, 1);
        self->iface.track = Track_Load((Track *)p, path, 3);
        if (self->iface.track == NULL)
            return 0;
        QuadzillaEvent_SetTrackHeights(self);
        GameObject_AddChild(&self->base, &self->iface.track->base, GOEVENT_ALL);
        self->iface.track->field_34 = 125.0f;
        self->iface.track->field_38 = 75.0f;
        if (self->iface.track->gates[1] != NULL)
            Terrain_GetGround(self->scene->base.terrain, &self->iface.track->gates[1]->pos, NULL, 0,
                              NULL);
        if (self->iface.track->gates[0] != NULL)
            Terrain_GetGround(self->scene->base.terrain, &self->iface.track->gates[0]->pos, NULL, 0,
                              NULL);
        if (QS_S32(QS_EVENT_TYPE) == EVENT_STADIUM)
            strcpy(finish, "stfgate");
        else
            strcpy(finish, "natfgate");
        models = self->scene->base.zoneModels[0];
        it = (s32 **)models->items;
        for (i = 0; i < models->count; it++, i++) {
            m = *it;
            if (m[0] != 1 || (model = (SoultreeObject *)m[2]) == NULL)
                continue;
            if (strstr(model->name, "natsgate") != NULL) {
                if (self->iface.track->gates[0] != NULL) {
                    QuadzillaEvent_PlaceGate(self->iface.track, self->iface.track->gates[0], model);
                }
            } else {
                if (strstr(((SoultreeObject *)(*it)[2])->name, finish) != NULL &&
                    self->iface.track->gates[1] != NULL)
                    QuadzillaEvent_PlaceGate(self->iface.track, self->iface.track->gates[1], model);
            }
        }
    } else {
        return 0;
    }
    return 1;
}

/* 0x00215d80 (8 B) vtable slot 71: the recorders' reset (a race's) */
void QuadzillaEvent_ResetReplays(QuadzillaEvent *self)
{
}

/* 0x00215d90 (8 B) vtable slot 80: a place's championship points */
s32 QuadzillaEvent_PositionPoints(QuadzillaEvent *self, s32 position)
{
    return 0;
}

/* 0x00215da0 (8 B) vtable slot 79 */
void QuadzillaEvent_Slot79(QuadzillaEvent *self)
{
}

/* 0x00215db0 (32 B) vtable slot 77: the end in 3 s (once) */
void QuadzillaEvent_Finish(QuadzillaEvent *self)
{
    if (self->ended == 0) {
        self->ended = 1;
        self->endTime = 3.0f;
    }
}

/* 0x00215dd0 (8 B) vtable slot 81 */
void QuadzillaEvent_Slot81(QuadzillaEvent *self)
{
}

/* 0x00215de0 (76 B) vtable slot 82: a player's score shown - its score
   overlay put away */
void QuadzillaEvent_Scored(QuadzillaEvent *self, void *rec)
{
    GameObject *o;
    s32 i = REC_INDEX(rec);

    if (REC_FLAGS(rec) & RECF_PLAYER) {
        o = ((GameObject **)((u8 *)self->overlays + 0x184))[i];
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
}

/* 0x00215e30 (204 B) the listeners on the views' cameras: their
   positions, facings and velocities (a second's) */
void QuadzillaEvent_UpdateListeners(QuadzillaEvent *self)
{
    Vec4 vel;
    Camera *cam;
    float rate;
    s32 i;

    if (GAME()->base.base.sound == NULL)
        return;
    Vec4_Default(&vel);
    for (i = 0; i < self->players; i++) {
        if (self->cameras[i] == NULL)
            continue;
        cam = CAM(i);
        rate = GAME()->base.base.frameRate;
        {
            Vec4 t_;
            VEC4_SET(&t_, rate * cam->velocity.x, rate * cam->velocity.y, rate * cam->velocity.z, 1.0f);
            vel = t_;
        }
        AuralScape_SetListener(GAME()->base.base.sound, i, &CAM(i)->pos, &CAM(i)->dir, &CAM(i)->up, &vel);
    }
}

/* ---- what the race status tells the event (the interface's slots, also
   the event's own from slot 83; the thunks are at the TU's end) ---- */

/* 0x00215f00 (548 B) interface slot 0: a racer's lap. A player's lap time
   to its quad (not in training); racing (not a replay or split screen),
   the leader's new lap below the last stops the recorders (they rewind
   there); split screen: a racer out of the race restarts its ghost's
   recorder. 1 */
int QuadzillaEvent_OnLap(QuadzillaEvent *self, struct RaceStatus *status, RaceRecord *rec)
{
    u64 player;
    s32 i;
    s32 count;
    QuadzillaVehicle **ghosts;
    SimpleVCR **vcr;
    QuadzillaVehicle *ghost;
    QuadzillaVehicle *quad;

    if (rec->flags & RECF_OUT)
        return 1;
    player = rec->flags & RECF_PLAYER;
    if (player != 0 && QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING) {
        quad = (QuadzillaVehicle *)rec->link;
        if (quad != NULL)
            quad = (QuadzillaVehicle *)((u8 *)quad - 0x30);
        quad->field_954 = rec->lastLap;
        quad->field_958 = 0.0f;
    }
    if (self->replay == 0 && RS_S32(status, RS_MODE) != 3 && player != 0 &&
        rec->lap < QS_S32(QS_LAPS) && self->lastLap < rec->lap) {
        if (!QS_U8(QS_NETWORK)) {
            for (i = 0; i < RACERS_COUNT(self->racers); i++) {
                if (self->replays[i] != NULL) {
                    SimpleVCR_Stop(self->replays[i]);
                    self->replays[i]->recording = 1;
                }
            }
        }
        self->lastLap = rec->lap;
    } else if (RS_S32(status, RS_MODE) == 3) {
        ghost = (QuadzillaVehicle *)REC_LINK3(rec);
        if (ghost != NULL)
            ghost = (QuadzillaVehicle *)((u8 *)ghost - 0x30);
        i = 0;
        count = RACERS_COUNT(self->racers);
        ghosts = RACERS_GHOSTS(self->racers);
        vcr = self->replays;
        while (i < count) {
            if (*ghosts == ghost) {
                if (vcr != NULL) {
                    (*vcr)->recording = 0;
                    SimpleVCR_Reset(*vcr);
                    (*vcr)->recording = 1;
                }
                i = count;
            } else {
                vcr++;
                ghosts++;
                i++;
            }
        }
    }
    return 1;
}

/* 0x00216130 (80 B) interface slot 1: a player's quad's timer reset (not
   in training). 0 */
int QuadzillaEvent_OnResetTimer(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    s32 i = REC_INDEX(rec);

    if ((REC_FLAGS(rec) & RECF_PLAYER) && QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING)
        RACERS_VEHICLES(self->racers)[i]->field_95c = 0.0f;
    return 0;
}

/* 0x00216180 (8 B) interface slot 2 */
int QuadzillaEvent_Iface2(QuadzillaEvent *self)
{
    return 0;
}

/* 0x00216190 (204 B) interface slot 3: a racer finished. On the podium the
   crowd's flashes burst (more for a player's win, the crowd cheers); a
   player's finish holds the recorders 3 s more. 1 */
int QuadzillaEvent_OnFinish(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    if (self->flashes != NULL && REC_POSITION(rec) < 4) {
        if (!(!(REC_FLAGS(rec) & RECF_PLAYER) || REC_POSITION(rec) != 1))
        {
            StadiumCameraFlashManager_Excite(self->flashes, self->scene->burstDuration, self->scene->playerWinBurst);
            if (self->crowd != NULL)
                QuadzillaCrowdReactionSoundEmitter_Win(
                    (QuadzillaCrowdReactionSoundEmitter *)self->crowd);
        }
    else
        {
            StadiumCameraFlashManager_Excite(self->flashes, self->scene->burstDuration, self->scene->aiFinishBurst);
        }
    }
    if ((REC_FLAGS(rec) & RECF_PLAYER) && self->replayHold <= 0.0f)
        self->replayHold = 3.0f;
    return 1;
}

/* 0x00216260 (228 B) interface slot 4: the race over. The end in 3 s
   (slot 77); the jukebox faded out; the outro: the win's music when the
   winner is a player, else the other. 0 */
int QuadzillaEvent_OnRaceOver(QuadzillaEvent *self)
{
    s32 ic0 = 1;
    void *winner;
    void *music;

    GO_CALL(self, EVENT_SLOT_FINISH, void (*)(QuadzillaEvent *))(self);
    winner = RaceStatus_Find(self->iface.status, ic0, 1);
    music = GAME()->jukebox->music;
    GO_CALL(music, MUSIC_SLOT_STOP, void (*)(void *, float))(music, 1.5f);
    if (self->music != NULL) {
        if (winner != NULL && REC_FLAGS(winner) & RECF_PLAYER) {
            if (ResponseEmitter_Trigger(self->music, 8, 0, 0)) {
                self->outroState = 1;
            } else {
                self->outroState = 2;
            }
        } else {
            if (!ResponseEmitter_Trigger(self->music, 7, 0, 0))
                self->outroState = 1;
        }
    }
    return 0;
}

/* 0x00216350 (8 B) interface slot 6 */
int QuadzillaEvent_Iface6(QuadzillaEvent *self)
{
    return 0;
}

/* 0x00216360 (8 B) interface slot 5 */
int QuadzillaEvent_Iface5(QuadzillaEvent *self)
{
    return 0;
}

/* 0x00216370 (8 B) interface slot 8 */
int QuadzillaEvent_Iface8(QuadzillaEvent *self)
{
    return 0;
}

/* 0x00216380 (8 B) interface slot 7 */
int QuadzillaEvent_OnTrigger(QuadzillaEvent *self, struct RaceStatus *status, void *rec,
                             void *trigger)
{
    return 0;
}

/* 0x00216390 (212 B) interface slot 9: the positions changed - the
   position overlays put away, the racer's on the minimap, the timers
   put away. 0 */
int QuadzillaEvent_OnPositions(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    GameObject *o;
    GameObject *ov;
    s32 i;

    for (i = 0; ov = self->overlays, i < OVERLAYS_POSITIONS(ov)->count; i++) {
        o = ContainerList_Overlay_Get(OVERLAYS_POSITIONS(ov), i);
        OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
    if (OVERLAYS_TREE(ov) != NULL)
        QuadzillaPositionTree_SetRacer(OVERLAYS_TREE(ov), REC_INDEX(rec), REC_POSITION(rec), 1);
    for (i = 0; i < 4; i++) {
        o = OVERLAY_TIMER(self->overlays, i);
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
    return 0;
}

/* 0x00216470 (8 B) interface slot 10 */
int QuadzillaEvent_Iface10(QuadzillaEvent *self)
{
    return 0;
}

/* 0x00216480 (8 B) interface slot 11 */
int QuadzillaEvent_Iface11(QuadzillaEvent *self)
{
    return 0;
}

/* 0x00216490 (8 B) interface slot 12: a racer's stunts over (landed or
   not; their points x multiplier) */
int QuadzillaEvent_OnStuntsEnd(QuadzillaEvent *self, void *rec, s32 landed, float multiplier)
{
    return 0;
}

/* 0x002164a0 (8 B) interface slot 13 */
int QuadzillaEvent_Iface13(QuadzillaEvent *self)
{
    return 0;
}

/* 0x002164b0 (100 B) vtable slot 97: a racer's stunt - the flashes burst
   (more for a player's). 1 */
int QuadzillaEvent_OnStunt(QuadzillaEvent *self, void *rec)
{
    if (self->flashes != NULL) {
        if (!(!(REC_FLAGS(rec) & RECF_PLAYER)))
        StadiumCameraFlashManager_Excite(self->flashes, self->scene->burstDuration, self->scene->playerStuntBurst);
    else
        StadiumCameraFlashManager_Excite(self->flashes, self->scene->burstDuration, self->scene->aiStuntWinBurst);
    }
    return 1;
}

/* 0x00216520 (8 B) interface slot 14 */
int QuadzillaEvent_Iface14(QuadzillaEvent *self)
{
    return 0;
}

/* the ghost whose record this is: its index, or the racers' count */
static inline s32 QuadzillaEvent_FindGhost(QuadzillaEvent *self, void *rec)
{
    QuadzillaVehicle *g;
    s32 i;

    for (i = 0; i < RACERS_COUNT(self->racers); i++) {
        g = RACERS_GHOSTS(self->racers)[i];
        if ((u8 *)UPCASTV(0x30, g) == REC_LINK(rec))
            break;
    }
    return i;
}

/* 0x00216530 (400 B) interface slot 15: a ghost started - it and its
   rider shown, playing the fastest lap's recording from the start. 1 */
int QuadzillaEvent_OnGhostStart(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    QuadzillaVehicle *ghost;
    s32 i;
    SimpleVCR **vcr;
    u8 **r = (u8 **)rec;

    for (i = 0; i < RACERS_COUNT(self->racers); i++) {
        if ((u8 *)UPCASTV(0x30, RACERS_GHOSTS(self->racers)[i]) == r[1]) {
            vcr = &((SimpleVCR **)((u8 *)self + 0x64))[i];
        if (*vcr != NULL) {
            ghost = (QuadzillaVehicle *)DOWNCASTV(0x30, r[1]);
            GO_CALL(ghost, GO_SLOT_ACTIVATE, void (*)(QuadzillaVehicle *))(ghost);
            ghost = (QuadzillaVehicle *)DOWNCASTV(0x30, r[1]);
            ST_CALL(ghost->base.base.body->model, ST_SLOT_ACTIVATE, void (*)(SoultreeObject *))(
                ghost->base.base.body->model);
            ghost = (QuadzillaVehicle *)DOWNCASTV(0x30, r[1]);
            ST_CALL(RIDER_MODEL(ghost->rider), ST_SLOT_ACTIVATE, void (*)(SoultreeObject *))(
                RIDER_MODEL(ghost->rider));
            if (self->fastest >= 0 && self->fastest != i)
                SimpleVCR_CopyTo(self->replays[self->fastest], *vcr);
            SimpleVCR_Reset(*vcr);
            SimpleVCR_SetSpeed(*vcr, 1.0f);
            {
                SimpleVCR *v = *vcr;

                v->playing = 1;
                SimpleVCR_Play(v, 1e-06f);
            }
        }
            break;
        }
    }
    return 1;
}

/* 0x002166c0 (144 B) interface slot 16: a ghost stopped - its recording
   no longer played. 0 */
int QuadzillaEvent_OnGhostStop(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    SimpleVCR *vcr;
    s32 i;

    for (i = 0; i < RACERS_COUNT(self->racers); i++) {
        if ((u8 *)UPCASTV(0x30, RACERS_GHOSTS(self->racers)[i]) == REC_LINK(rec)) {
            vcr = self->replays[i];
            if (vcr != NULL)
                vcr->playing = 0;
            break;
        }
    }
    return 0;
}

/* 0x00216750 (316 B) interface slot 17: a racer's best lap - its recording
   kept; the fastest racer (lap time 0: none) the ghosts'; a player's new
   lap record shown. 1 */
int QuadzillaEvent_OnLapRecord(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    GameObject *text;
    float a;
    float b;
    s32 racer;
    s32 i;
    s32 best;

    racer = REC_INDEX(rec);
    if (self->replays[racer] != NULL) {
        SimpleVCR_SaveBackup(self->replays[racer]);
        best = 0;
        for (i = 1; i < RACERS_COUNT(self->racers); i++) {
            a = REC_LAP_TIME(RACERS_VEHICLES(self->racers)[i]->base.base.driver);
            b = REC_LAP_TIME(RACERS_VEHICLES(self->racers)[best]->base.base.driver);
            if (a == 0.0f)
                a = 3.4028235e+38f;
            if (b == 0.0f)
                b = 3.4028235e+38f;
            if (!(a >= b))
                best = i;
        }
        self->fastest = best;
        self->lapRecord = 1;
        if (best == racer && (text = INFO_TEXT()) != NULL)
            QuadzillaInfoText_Show(text, 1.5f, "New Lap Attack Lap Set!", racer, 0, -1.0f, -1);
    }
    return 1;
}

/* 0x00216890 (772 B) the rays' hits in the search (from from, within
   half): collision objects (kinds bit 0; active, not the vehicles' and
   riders' but physics bodies, not skip) raise top to the hit; vegetation
   (bit 1) its colliders. Whether any hit */
int QuadzillaEvent_RaysHit(QuadzillaEvent *self, u32 kinds, NodeSearch *search, const Vec4 *half,
                           SearchPlacement *from, RaysCollision *rays, float *top, void *skip)
{
    Vec4 unused;
    Vec4 min;
    Vec4 max;
    Vec4 unused2;
    s32 any;
    EcoInstance *eco;
    CollisionObject *obj;
    u32 mask;
    s32 skipIt;
    s32 n;
    s32 i;

    any = 0;
    Vec4_Default(&unused);
    Vec4_Default(&min);
    Vec4_Default(&max);
    mask = g_collVehicle | g_collRider;
    Vec4_Default(&unused2);
    static s32 s_collisionType = 0xff;       /* 0x004a7578, guarded */
    static s32 s_vegetationType = 0xff;      /* 0x004a7580, guarded */
    memset(((CollisionHit *)rays->base.hit)->dists, 0, 4);
    memset(((CollisionHit *)rays->base.hit)->points, 0, 0x10);
    memset(((CollisionHit *)rays->base.hit)->normals, 0, 0x10);
    if (s_collisionType == 0xff)
        s_collisionType = (u8)TypeRegistry_GetId(g_typeRegistry, "CollisionObject");
    if (s_vegetationType == 0xff)
        s_vegetationType = (u8)TypeRegistry_GetId(g_typeRegistry, "Vegetation");
    if (from != NULL) {
        NodeSearch_Begin(search, from, 1, &rays->center, half, &min, &max, 0);
        while ((obj = (CollisionObject *)NodeSearch_Next(search)) != NULL) {
            if (obj->search.field_2 == s_collisionType && (kinds & 1)) {
                skipIt = 0;
                if (!(obj->node.flags & GOFLAG_ACTIVE) || (void *)obj == skip)
                    skipIt = 1;
                if (!skipIt && (obj->field_80 & mask) && !(obj->field_80 & g_collPhysicsBody))
                    skipIt = 1;
                if (!skipIt && CollisionObject_RaysHit(&rays->base, obj,
                                                       (CollisionHit *)rays->base.hit)) {
                    if (((CollisionHit *)rays->base.hit)->points->y > *top)
                        *top = ((CollisionHit *)rays->base.hit)->points->y;
                    any = 1;
                }
            } else if (obj->search.field_2 == s_vegetationType && (kinds & 2)) {
                eco = (EcoInstance *)obj;
                for (n = EcoInstance_ShapeCount(eco), i = 0; i < n; i++) {
                    obj = (CollisionObject *)EcoInstance_PlaceCollider(eco, i);
                    if (CollisionObject_RaysHit(&rays->base, obj, (CollisionHit *)rays->base.hit))
                        any = 1;
                }
            }
        }
        NodeSearch_End(search);
    }
    return any;
}

/* a track point raised onto the collision objects under it (a ray from
   900 above, 1000 long) */
static inline void QuadzillaEvent_RaisePoint(QuadzillaEvent *self, NodeSearch *search, Vec4 *p)
{
#define RAY ((RaysCollision *)self->searchRay)
    RAY->center = *p;
    RAY->origins[0].x = p->x;
    RAY->origins[0].y = p->y + 900.0f;
    RAY->origins[0].z = p->z;
    RAY->lengths[0] = 1000.0f;
    Search_Update(self->placement, &self->searchRay->search, &RAY->center, &self->searchExtent,
                  10.0f);
    QuadzillaEvent_RaysHit(self, 1, search, &self->searchExtent, self->placement, RAY, &p->y, NULL);
#undef RAY
}

/* 0x00216ba0 (1036 B) the track's points on the ground: each node's
   center and edges at the water's or the terrain's height (the higher),
   a node flagged 0x80 onto the collision objects too. Whether there is a
   track */
int QuadzillaEvent_SetTrackHeights(QuadzillaEvent *self)
{
    Vec4 a;
    Vec4 b;
    NodeSearch search;
    TrackSegment **seg;
    TrackNode *node;
    struct Terrain *terrain;
    struct PSXWater *water;
    float hc;
    float h0;                                   /* set only with water (as the original) */
    float h1;
    s32 i;

    terrain = self->scene->base.terrain;
    water = self->scene->base.water;
    Vec4_Default(&a);
    Vec4_Default(&b);
    NodeSearch_Init(&search);
    if (self->iface.track == NULL)
        return 0;
    self->searchExtent.x = 10.0f;
    self->searchExtent.y = 1000.0f;
    self->searchExtent.z = 10.0f;
    ((RaysCollision *)self->searchRay)->radius = 1000.0f;
    ((RaysCollision *)self->searchRay)->count = 1;
    ((RaysCollision *)self->searchRay)->lengths[0] = 1000.0f;
    ((RaysCollision *)self->searchRay)->dirs[0].x = 0.0f;
    ((RaysCollision *)self->searchRay)->dirs[0].y = -1.0f;
    ((RaysCollision *)self->searchRay)->dirs[0].z = 0.0f;
    seg = self->iface.track->segments;
    for (i = 0; i < self->iface.track->segmentCount; seg++, i++) {
        for (node = (*seg)->nodes; node != NULL; node = node->next) {
            node->center.y = 0.0f;
            node->edge[0].y = 0.0f;
            hc = 0.0f;
            node->edge[1].y = 0.0f;
            if (water != NULL) {
                Water_GetHeight((struct Water *)water, &node->center, NULL, 0);
                hc = node->center.y;
                Water_GetHeight((struct Water *)water, &node->edge[0], NULL, 0);
                h0 = node->edge[0].y;
                Water_GetHeight((struct Water *)water, &node->edge[1], NULL, 0);
                h1 = node->edge[1].y;
            }
            if (terrain != NULL) {
                Terrain_GetGround(terrain, &node->center, NULL, 0, NULL);
                if (hc > node->center.y)
                    node->center.y = hc;
                Terrain_GetGround(terrain, &node->edge[0], NULL, 0, NULL);
                if (h0 > node->edge[0].y)
                    node->edge[0].y = h0;
                Terrain_GetGround(terrain, &node->edge[1], NULL, 0, NULL);
                if (h1 > node->edge[1].y)
                    node->edge[1].y = h1;
            }
            if (node->field_4 & 0x80) {
                QuadzillaEvent_RaisePoint(self, &search, &node->center);
                QuadzillaEvent_RaisePoint(self, &search, &node->edge[0]);
                QuadzillaEvent_RaisePoint(self, &search, &node->edge[1]);
            }
        }
    }
    return 1;
}

/* 0x00216fb0 (564 B) the front end's page after a network game (mode the
   network's): a network failure (2, 4) the network's menu (3) and the
   network stopped; else (0, 1, 3) the lobby's (0x3a online, 0xb LAN,
   0x38 i.LINK) and the others told. A client waits for the host first */
s32 QuadzillaEvent_NetResultsPage(QuadzillaEvent *self, s32 mode)
{
    s32 page;                                   /* unset for another mode (as the original) */

    switch (self->exitReason) {
    case 0:
    case 1:
    case 3:
        switch (mode) {
        case 0:
            page = 0x38;
            break;
                case 1:
            page = 0xb;
            if (NET_ONLINE() && QS_U8(QS_NET_HOST) == 0) {
                SignalSema(g_netStartSema);
                WaitSema(g_netDoneSema);
            }
            break;
        case 2:
            page = 0x3a;
            if (NET_ONLINE() && QS_U8(QS_NET_HOST) == 0) {
                SignalSema(g_netStartSema);
                WaitSema(g_netDoneSema);
            }
            break;
}
        QuadzillaNetwork_SendState(QNET(), 8, 1, 0);
        break;
    case 2:
    case 4:
        switch (mode) {
        case 0:
            page = 3;
            break;
                case 1:
            page = 3;
            if (NET_ONLINE() && QS_U8(QS_NET_HOST) == 0) {
                SignalSema(g_netStartSema);
                WaitSema(g_netDoneSema);
            }
            break;
        case 2:
            page = 3;
            if (NET_ONLINE() && QS_U8(QS_NET_HOST) == 0) {
                SignalSema(g_netStartSema);
                WaitSema(g_netDoneSema);
            }
            break;
}
        QuadzillaGame_StopNetwork(GAME());
        break;
    default:
        QuadzillaNetwork_SendState(QNET(), 8, 1, 0);
        break;
    }
    return page;
}

/* 0x002171f0 (748 B) vtable slot 102: a menu shown (show) or closed for a
   player. Shown: the pads' motors off, the depth up; the game paused (the
   event's slot 18), online the others told, the local controller, AI and
   quad paused and its record held; the menu shown (arg, player). Closed,
   the last: unpaused (online the others told). 1 */
int QuadzillaEvent_ShowMenu(QuadzillaEvent *self, s32 show, s32 player, GameObject *menu, s32 arg)
{
    PSXInputDevice *pad;
    QuadzillaVehicle *quad;
    GameObject *ai;
    s32 i;

    if (show != 0) {
        for (i = 0; i < 4; i++) {
            pad = GAME()->base.base.control->base.devices[i];
            INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 0);
            pad = GAME()->base.base.control->base.devices[i];
            INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 1);
        }
        self->menuDepth++;
        if (QS_U8(QS_NETWORK)) {
            QuadzillaNetwork_SendState(QNET(), 0x40, 0, 0);
            NET_S32(NET_MENU) = 1;
            quad = RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)];
            GO_CALL(self->controllers[0], GO_SLOT_PAUSE,
                    void (*)(struct QuadzillaCameraController *, s32))(self->controllers[0], 1);
            ai = *RACERS_AI(self->racers)[QS_S32(QS_NET_PLAYER)];
            GO_CALL(ai, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(ai, 1);
            GO_CALL(quad, GO_SLOT_PAUSE, void (*)(QuadzillaVehicle *, s32))(quad, 1);
            RaceStatus_EndTrick(self->iface.status, 1.0f, (RaceRecord *)quad->base.base.driver, 1);
        } else {
            GAME()->base.base.paused = 1;
            GO_CALL(self, GO_SLOT_PAUSE, void (*)(QuadzillaEvent *, s32))(self, 1);
        }
        if (menu != NULL)
            GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, arg, player);
    } else {
        self->menuDepth--;
        if (self->menuDepth < 1) {
            self->menuDepth = 0;
            if (QS_U8(QS_NETWORK)) {
                QuadzillaNetwork_ClearState(QNET(), 0x40);
                NET_S32(NET_MENU) = 0;
                GO_CALL(self->controllers[0], GO_SLOT_PAUSE,
                        void (*)(struct QuadzillaCameraController *, s32))(self->controllers[0], 0);
                quad = RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)];
                GO_CALL(quad, GO_SLOT_PAUSE, void (*)(QuadzillaVehicle *, s32))(quad, 0);
                ai = *RACERS_AI(self->racers)[QS_S32(QS_NET_PLAYER)];
                GO_CALL(ai, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(ai, 0);
            } else {
                RS_S32(self->iface.status, RS_FLAGS) &= ~0x8;
                GAME()->base.base.paused = 0;
                GO_CALL(self, GO_SLOT_PAUSE, void (*)(QuadzillaEvent *, s32))(self, 0);
            }
        }
    }
    return 1;
}

/* 0x002174e0 (8 B) vtable slot 70. 1 */
int QuadzillaEvent_Slot70(QuadzillaEvent *self)
{
    return 1;
}

/* 0x002174f0 (148 B) interface slot 22: a player out of time - shown 5 s.
   1 */
int QuadzillaEvent_OnOutOfTime(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    char msg[0x80];
    GameObject *text;
    float d = -1.0f;

    text = OVERLAYS_FIELD(self->overlays, infoText);
    if (text != NULL && REC_INDEX(rec) < *(s32 *)((u8 *)text + 0x60)) {
        snprintf(msg, 0x80, "Player %d Out Of Time!", REC_INDEX(rec) + 1);
        if ((text = INFO_TEXT()) != NULL)
            QuadzillaInfoText_Show(text, 5.0f, msg, REC_INDEX(rec), 0, d, -1);
    }
    return 1;
}

/* 0x00217590 (680 B) interface slot 18: the countdown (elapsed of total):
   its overlay on, the light by the seconds left; at the end the intro's
   music stopped, the jukebox's song on (once queued), split screen each
   player told to start racing (or to take a practice lap). 1 */
int QuadzillaEvent_OnCountdown(QuadzillaEvent *self, float total, float elapsed, float arg3)
{
    GameObject *c;
    u64 flags;
    QuadzillaVehicle *quad;
    GameObject *text;
    void *music;
    s32 i;

    c = OVERLAYS_FIELD(self->overlays, countdown);
    if (c != NULL) {
        if (!(BIT_OF(c->flags, 0, 0)))
            GO_CALL(c, GO_SLOT_ACTIVATE, void (*)(GameObject *))(c);
        if (elapsed >= total) {
            QuadzillaCountdownOverlay_SetLight(OVERLAYS_FIELD(self->overlays, countdown), 4);
            if (self->music != NULL) {
                self->outroState = 0;
                GO_CALL(self->music, SE_SLOT_STOP, void (*)(ResponseEmitter *))(self->music);
            }
            music = GAME()->jukebox->music;
            if (((PSXMusic *)music)->mode == MUSIC_IDLE)
                GO_CALL(music, MUSIC_SLOT_PLAY_RANDOM, void (*)(void *, s32))(music, 1);
            if (QS_S32(QS_MODE) == 2) {
                for (i = 0; i < RACERS_COUNT(self->racers); i++) {
                    quad = RACERS_VEHICLES(self->racers)[i];
                    flags = REC_FLAGS(quad->base.base.driver);
                    if (!(flags & RECF_PLAYER))
                        continue;
                    if (flags & RECF_PRACTICE) {
                        quad->field_944 = 0;
                        if ((text = INFO_TEXT()) != NULL)
                            QuadzillaInfoText_Show(text, 1.5f, "Take a practice lap", i, 0, -1.0f, -1);
                    } else {
                        quad->field_944 = 1;
                        if ((text = INFO_TEXT()) != NULL)
                            QuadzillaInfoText_Show(text, 1.5f, "Start Racing", i, 0, -1.0f, -1);
                    }
                }
            }
        } else if (elapsed >= total - 1.0f) {
            QuadzillaCountdownOverlay_SetLight(OVERLAYS_FIELD(self->overlays, countdown), 3);
        } else if (elapsed >= total - 2.0f) {
            QuadzillaCountdownOverlay_SetLight(OVERLAYS_FIELD(self->overlays, countdown), 2);
        } else if (elapsed >= total - 3.0f) {
            QuadzillaCountdownOverlay_SetLight(OVERLAYS_FIELD(self->overlays, countdown), 1);
        } else {
            QuadzillaCountdownOverlay_SetLight(OVERLAYS_FIELD(self->overlays, countdown), 0);
        }
    }
    return 1;
}

/* 0x00217840 (560 B) interface slot 23: the race started - the views
   reset, the heading arrows on (the enduros, tag; online the local
   racer's); split screen the out racers' ghost recorders restarted. 1 */
int QuadzillaEvent_OnRaceStart(QuadzillaEvent *self, struct RaceStatus *status)
{
    void *arrow;
    s32 count;
    QuadzillaVehicle **ghosts;
    SimpleVCR **vcr;
    void *rec;
    QuadzillaVehicle *ghost;
    s32 type;
    s32 i;

    if (QS_U8(QS_NETWORK)) {
        arrow = RACERS_VEHICLES(self->racers)[QS_S32(QS_NET_PLAYER)]->arrow;
        if (arrow != NULL && ((type = QS_S32(QS_EVENT_TYPE)) == EVENT_SHORT_ENDURO ||
                              type == EVENT_LONG_ENDURO || type == EVENT_TAG))
            ST_CALL((SoultreeObject *)arrow, ST_SLOT_ACTIVATE, void (*)(SoultreeObject *))(
                (SoultreeObject *)arrow);
    } else {
        for (i = 0; i < self->players; i++) {
            QuadzillaCameraController_ResetView(self->controllers[i]);
            arrow = RACERS_VEHICLES(self->racers)[i]->arrow;
            if (arrow != NULL && ((type = QS_S32(QS_EVENT_TYPE)) == EVENT_SHORT_ENDURO ||
                                  type == EVENT_LONG_ENDURO || type == EVENT_TAG))
                ST_CALL((SoultreeObject *)arrow, ST_SLOT_ACTIVATE, void (*)(SoultreeObject *))(
                    (SoultreeObject *)arrow);
        }
    }
    if (RS_S32(self->iface.status, RS_MODE) == 3) {
        for (rec = RS_PTR(self->iface.status, RS_RECORDS); rec != NULL; rec = REC_NEXT(rec)) {
            if (!(REC_FLAGS(rec) & RECF_OUT))
                continue;
            ghost = (QuadzillaVehicle *)DOWNCASTV(0x30, REC_LINK(rec));
            i = 0;
            count = RACERS_COUNT(self->racers);
            ghosts = RACERS_GHOSTS(self->racers);
            vcr = self->replays;
            while (i < count) {
                if (*ghosts == ghost) {
                    if (vcr != NULL) {
                        (*vcr)->recording = 0;
                        SimpleVCR_Reset(*vcr);
                        (*vcr)->recording = 1;
                    }
                    i = count;
                } else {
                    vcr++;
                    ghosts++;
                    i++;
                }
            }
        }
    }
    return 1;
}

/* 0x00217a70 (8 B) interface slot 24 */
int QuadzillaEvent_OnAirTime(QuadzillaEvent *self, struct RaceStatus *status, void *rec)
{
    return 0;
}

/* 0x00217a80 (292 B) vtable slot 74: the menus closed - a player's quads
   (quad 1, 21) clear field_12c; online the pause menus sent their keys
   (2, then 9: the start) and the network's sync off */
void QuadzillaEvent_CloseMenus(QuadzillaEvent *self)
{
    ControlEvent ev;
    struct {
        s32     a;
        float   b;
        s32     pad[6];
    } extra __attribute__((aligned(16)));
    GameObject *m;
    s32 quad;

    quad = QS_S32(QS_QUADS);
    if (quad == 0x15 || quad == 1)
        self->earned = 0;
    if (!QS_U8(QS_NETWORK))
        return;
    m = OVERLAYS_FIELD(self->overlays, pauseMenu);
    if ((m->flags & GOFLAG_ACTIVE) || *(s32 *)((u8 *)m + 0x104) != 0) {
        ev.code = 2;
        ev.kind = 2;
        ev.device = 0;
        ev.state = 1;
        ev.modifiers = 0;
        extra.a = 1;
        extra.b = 1.0f;
        m = OVERLAYS_FIELD(self->overlays, overlayMenu);
        if (m->flags & GOFLAG_ACTIVE)
            GO_CALL(m, GO_SLOT_KEYDOWN, void (*)(GameObject *, ControlEvent *, void *))(m, &ev,
                                                                                       &extra);
        ev.code = 9;
        m = OVERLAYS_FIELD(self->overlays, pauseMenu);
        GO_CALL(m, GO_SLOT_KEYDOWN, void (*)(GameObject *, ControlEvent *, void *))(m, &ev, &extra);
    }
    *((u8 *)QS_PTR(QS_PROFILE) + 0x6c5) = 0;
    QuadzillaNetwork_SetSync(QNET(), 0);
}

/* 0x00217bb0 (500 B) the intro (unless the packs are kept): the scene's
   sounds at the profile's volume, the jukebox's history cleared, the
   rain's loop on; no countdown: the jukebox plays (not training); else
   the intro music - one of the four at random, a championship's
   objective too, supercross's (5) or the others' (6) */
void QuadzillaEvent_StartIntro(QuadzillaEvent *self)
{
    void *profile;
    void *music;
    s32 volume;

    if (g_dat_004a97c0 == 0) {
        profile = QS_PTR(QS_PROFILE);
        volume = 100;
        if (profile != NULL)
            volume = *(s32 *)((u8 *)profile + 0x6a8);
        GO_CALL(self->scene->base.soundGroup, GROUP_SLOT_SET_VOLUME, void (*)(PSXSoundGroup *, s32))(
            self->scene->base.soundGroup, volume);
        PSXMusic_ClearHistory(GAME()->jukebox->music);
        if (self->rainSound != NULL)
            GO_CALL(self->rainSound, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->rainSound, 0);
        if (RS_F32(self->iface.status, RS_FIELD_B4) != 0.0f) {
            if (self->music != NULL) {
                if (QS_U8(QS_KEEP_RESULTS)) {
                    switch (QS_S32(QS_EVENT_TYPE)) {
                    case EVENT_SUPERCROSS:
                        ResponseEmitter_Trigger(self->music, 5, 0, 0);
                        break;
                    case EVENT_OBJECTIVE:
                        ResponseEmitter_Trigger(self->music, FTOI((float)rand() * 4.656613e-10f * 4.0f) + 1, 0, 0);
                        break;
                    default:
                        ResponseEmitter_Trigger(self->music, 6, 0, 0);
                        break;
                    }
                } else {
                    ResponseEmitter_Trigger(self->music, FTOI((float)rand() * 4.656613e-10f * 4.0f) + 1, 0, 0);
                }
            }
        } else {
            if (QS_S32(QS_EVENT_TYPE) != EVENT_TRAINING) {
                music = GAME()->jukebox->music;
                GO_CALL(music, MUSIC_SLOT_PLAY_RANDOM, void (*)(void *, s32))(music, 1);
            }
        }
    }
}

/* 0x00217db0 (104 B) vtable slot 75: the popup (field_a0) shown with the
   menu. Whether there is one */
int QuadzillaEvent_ShowPopup(QuadzillaEvent *self)
{
    if (self->popup != NULL) {
        GO_CALL(self, EVENT_SLOT_MENU, int (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
            self, 1, 0, NULL, 0);
        GO_CALL(self->popup, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(self->popup,
                                                                                   0, 0);
        return 1;
    }
    return 0;
}

/* 0x00217e20 (32 B) vtable slot 76: the event quit */
void QuadzillaEvent_Quit(QuadzillaEvent *self)
{
    GO_CALL(self, EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(self, 0);
}

/* 0x00217e40 (484 B) the hall of fame's page (not online): the first of
   the four places this event set a record in shown with the racer's name
   and the record's lines. Whether one was */
int QuadzillaEvent_ShowHallOfFame(QuadzillaEvent *self)
{
#define FAME_PROMPT ((PromptMenu *)OVERLAYS_FIELD(self->overlays, famePrompt))
    ContainerList lines;
    s32 kind;
    ScreenText *t;

    if (QS_U8(QS_NETWORK))
        return 0;
    ContainerList_String_ctor(&lines);
    kind = HallOfFame_Kind();
    if (kind != HOF_KIND_NONE) {
        s32 place;

        for (place = 0; place < 4; place++) {
            s32 i;
            MenuNameEntry *name;

            if (!HallOfFame_IsRecord(GAME()->settings->hallOfFame, kind, place))
                continue;
            /* the record's prompt: its name entry at this place, the pad
               answering it, the racer's name shown */
            name = (MenuNameEntry *)FAME_PROMPT->nameItem;
            name->racer = place;
            if (QS_U8(QS_NETWORK) && place == NET_S32(NET_PLAYER))
                FAME_PROMPT->base.player = 0;
            else
                FAME_PROMPT->base.player = place;
            MenuItem_NameEntry_SetName((MenuItem *)name, QuadzillaUI_RacerName(&place));
            FAME_PROMPT->racerItem->valuePtr = &name->racer;
            ContainerList_String_Init(&lines, 5, 16);
            Menu_ClearStats(&FAME_PROMPT->base);
            HallOfFame_GetLines(GAME()->settings->hallOfFame, kind, place, &lines);
            for (i = 0; i < lines.count; i++) {
                STEXT_CALL(FAME_PROMPT->base.stats[i]->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
                    FAME_PROMPT->base.stats[i]->text, ContainerList_String_Get(&lines, i));
            }
            Mem_FreeUntagged(lines.items);
            return 1;
        }
    }
    Mem_FreeUntagged(lines.items);
    return 0;
}
#undef FAME_PROMPT

/* ---- RaceStatusEventInterface's own slots (vtable 0x4575a0; slots 19-21,
   25, 26 are QuadzillaRaceEvent.cpp's): nothing to tell, 0 ---- */
/* 0x00218030 (8 B) interface slot 0 */
int RaceStatusEventInterface_Slot0(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218040 (8 B) interface slot 1 */
int RaceStatusEventInterface_Slot1(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218050 (8 B) interface slot 2 */
int RaceStatusEventInterface_Slot2(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218060 (8 B) interface slot 3 */
int RaceStatusEventInterface_Slot3(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218070 (8 B) interface slot 4 */
int RaceStatusEventInterface_Slot4(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218080 (8 B) interface slot 5 */
int RaceStatusEventInterface_Slot5(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218090 (8 B) interface slot 6 */
int RaceStatusEventInterface_Slot6(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x002180a0 (8 B) interface slot 7 */
int RaceStatusEventInterface_Slot7(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x002180b0 (8 B) interface slot 8 */
int RaceStatusEventInterface_Slot8(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x002180c0 (8 B) interface slot 9 */
int RaceStatusEventInterface_Slot9(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x002180d0 (8 B) interface slot 10 */
int RaceStatusEventInterface_Slot10(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x002180e0 (8 B) interface slot 11 */
int RaceStatusEventInterface_Slot11(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x002180f0 (8 B) interface slot 12 */
int RaceStatusEventInterface_Slot12(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218100 (8 B) interface slot 13 */
int RaceStatusEventInterface_Slot13(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218110 (8 B) interface slot 14 */
int RaceStatusEventInterface_Slot14(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218120 (8 B) interface slot 15 */
int RaceStatusEventInterface_Slot15(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218130 (8 B) interface slot 16 */
int RaceStatusEventInterface_Slot16(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218140 (8 B) interface slot 17 */
int RaceStatusEventInterface_Slot17(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218150 (8 B) interface slot 18 */
int RaceStatusEventInterface_Slot18(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218160 (8 B) interface slot 22 */
int RaceStatusEventInterface_Slot22(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218170 (8 B) interface slot 23 */
int RaceStatusEventInterface_Slot23(RaceStatusEventInterface *self)
{
    return 0;
}
/* 0x00218180 (8 B) interface slot 24 */
int RaceStatusEventInterface_Slot24(RaceStatusEventInterface *self)
{
    return 0;
}

/* ---- the ContainerList templates (ContainerList.h) ---- */
/* 0x00218190 (48 B) */
ContainerList *ContainerList_Flash_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002181c0 (124 B) room for capacity, growing by growBy */
int ContainerList_Flash_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00218240 (124 B) item added (grown first when full) */
int ContainerList_Flash_Add(ContainerList *self, SoultreeObject * item)
{
    if (self->count >= self->capacity
        && ContainerList_Flash_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = item;
    self->count++;
    return 1;
}

/* 0x002182c0 (92 B) the last item moved into i */
int ContainerList_Flash_RemoveAt(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    self->items[i] = self->items[self->count - 1];
        self->count--;
        return 1;
}

/* 0x00218320 (20 B) */
SoultreeObject * ContainerList_Flash_Get(ContainerList *self, s32 i)
{
    return (SoultreeObject *)self->items[i];
}
/* 0x00218340 (48 B) */
ContainerList *ContainerList_Particle_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00218370 (124 B) room for capacity, growing by growBy */
int ContainerList_Particle_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002183f0 (124 B) item added (grown first when full) */
int ContainerList_Particle_Add(ContainerList *self, ParticleEmitter * item)
{
    if (self->count >= self->capacity
        && ContainerList_Particle_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = item;
    self->count++;
    return 1;
}

/* 0x00218470 (20 B) */
ParticleEmitter * ContainerList_Particle_Get(ContainerList *self, s32 i)
{
    return (ParticleEmitter *)self->items[i];
}

/* 0x00218490 (20 B) */
GameObject *ContainerList_Overlay_Get(ContainerList *self, s32 i)
{
    return (GameObject *)self->items[i];
}
/* 0x002184b0 (48 B) */
ContainerList *ContainerList_String_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002184e0 (124 B) room for capacity, growing by growBy */
int ContainerList_String_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00218560 (124 B) item added (grown first when full) */
int ContainerList_String_Add(ContainerList *self, char * item)
{
    if (self->count >= self->capacity
        && ContainerList_String_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = item;
    self->count++;
    return 1;
}

/* 0x002185e0 (20 B) */
char * ContainerList_String_Get(ContainerList *self, s32 i)
{
    return (char *)self->items[i];
}

/* 0x00218600 (92 B) the last item moved into i */
int ContainerList_Int_RemoveAt(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    self->items[i] = self->items[self->count - 1];
        self->count--;
        return 1;
}

/* 0x00218660 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_Flash_Grow(ContainerList *self, s32 n)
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

/* 0x00218700 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_Particle_Grow(ContainerList *self, s32 n)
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

/* 0x002187a0 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_String_Grow(ContainerList *self, s32 n)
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

/* ---- the interface's thunks (vtable 0x457454): this - 0x30 ---- */

/* 0x00218840 (8 B) interface slot 24 */
int QuadzillaEvent_OnAirTimeThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                  void *rec)
{
    return QuadzillaEvent_OnAirTime((QuadzillaEvent *)((u8 *)iface - 0x30), status, rec);
}

/* 0x00218850 (8 B) interface slot 12 */
int QuadzillaEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                    void *rec, s32 landed)
{
    return QuadzillaEvent_OnStuntsEnd((QuadzillaEvent *)((u8 *)iface - 0x30), rec, landed,
                                      multiplier);
}

/* 0x00218860 (8 B) interface slot 3 */
int QuadzillaEvent_OnFinishThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                 void *rec)
{
    return QuadzillaEvent_OnFinish((QuadzillaEvent *)((u8 *)iface - 0x30), status, rec);
}

/* 0x00218870 (8 B) interface slot 0 */
int QuadzillaEvent_OnLapThunk(RaceStatusEventInterface *iface, struct RaceStatus *status, void *rec)
{
    return QuadzillaEvent_OnLap((QuadzillaEvent *)((u8 *)iface - 0x30), status, (RaceRecord *)rec);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0042bc30 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042bc48 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042bc60 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042bc70 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0042bc80 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0042bca0 */
static const void *StadiumCameraFlashManager_typeinfo_bases[] = { /* 0x0042bcd0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *StadiumCameraFlashManager_typeinfo[2] = { "StadiumCameraFlashManager", StadiumCameraFlashManager_typeinfo_bases }; /* 0x0042bce8 */
static const void *ParticleGroupController_typeinfo_bases[] = { /* 0x0042bd10 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleGroupController_typeinfo[2] = { "ParticleGroupController", ParticleGroupController_typeinfo_bases }; /* 0x0042bd28 */
static const void *IndicatorEnabler_typeinfo_bases[] = {     /* 0x0042bd50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *IndicatorEnabler_typeinfo[2] = { "IndicatorEnabler", IndicatorEnabler_typeinfo_bases };    /* 0x0042bd68 */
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
void *QuadzillaEvent_vtable[] = {             /* 0x004573e0 */
    (void *)QuadzillaEvent_typeinfo, 0, (void *)QuadzillaEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)QuadzillaEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)QuadzillaEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaEvent_vtable_30[] = {          /* 0x00457454 */
    (void *)QuadzillaEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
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
    (void *)QuadzillaEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers,
    (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)QuadzillaEvent_Start,
    (void *)QuadzillaEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaEvent_Exit, (void *)QuadzillaEvent_ArenaCenter,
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
void *RaceStatusEventInterface_vtable[] = {   /* 0x004575a0 */
    (void *)RaceStatusEventInterface_typeinfo, 0, (void *)RaceStatusEventInterface_Slot0,
    (void *)RaceStatusEventInterface_Slot1, (void *)RaceStatusEventInterface_Slot2,
    (void *)RaceStatusEventInterface_Slot3, (void *)RaceStatusEventInterface_Slot4,
    (void *)RaceStatusEventInterface_Slot5, (void *)RaceStatusEventInterface_Slot6,
    (void *)RaceStatusEventInterface_Slot7, (void *)RaceStatusEventInterface_Slot8,
    (void *)RaceStatusEventInterface_Slot9, (void *)RaceStatusEventInterface_Slot10,
    (void *)RaceStatusEventInterface_Slot11, (void *)RaceStatusEventInterface_Slot12,
    (void *)RaceStatusEventInterface_Slot13, (void *)RaceStatusEventInterface_Slot14,
    (void *)RaceStatusEventInterface_Slot15, (void *)RaceStatusEventInterface_Slot16,
    (void *)RaceStatusEventInterface_Slot17, (void *)RaceStatusEventInterface_Slot18,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)RaceStatusEventInterface_Slot22,
    (void *)RaceStatusEventInterface_Slot23, (void *)RaceStatusEventInterface_Slot24,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
};
void *StadiumCameraFlashManager_vtable[] = {  /* 0x00457620 */
    (void *)StadiumCameraFlashManager_typeinfo, 0, (void *)StadiumCameraFlashManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)StadiumCameraFlashManager_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *ParticleGroupController_vtable[] = {    /* 0x004576a0 */
    (void *)ParticleGroupController_typeinfo, 0, (void *)ParticleGroupController_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)ParticleGroupController_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)ParticleGroupController_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *IndicatorEnabler_vtable[] = {           /* 0x00457720 */
    (void *)IndicatorEnabler_typeinfo, 0, (void *)IndicatorEnabler_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)IndicatorEnabler_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

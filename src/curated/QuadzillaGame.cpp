/* QuadzillaGame.cpp - curated reconstruction of TU "QuadzillaGame.cpp"
 * (0x1def10-0x1e1aaf, asserts at 0x426f00), the first of the game layer:
 * QuadzillaGame (curated/quadzilla_game.h), ATV Offroad Fury 2's game -
 * a PSXGame with the settings, the event running, the front end's
 * managers, the fonts, the sound groups and the jukebox, the network
 * connections and the loading screen. Startup makes the input (four pads,
 * their button maps) and the start-up shaders; InitGame the settings, the
 * sound groups, the jukebox, the fonts and the load manager; StartEvent
 * builds the event chosen (its pack, loading screen and UI path picked by
 * the track), EndEvent takes it down; StartUI and EndUI the same for the
 * front end. The legacy stub file of this name (32 entries, the first
 * fourteen in QuadzillaParticleManager.cpp and QuadVehicle.cpp now) is
 * replaced. QuadzillaVehicle.cpp follows at 0x1e1ab0.
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/quadzilla_network.h" /* PSXNetwork_*, QuadzillaNetwork_* */
#include "curated/quadzilla_game.h"
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_renderer, g_videoCard,
                                           g_fileReader, g_materialTable, g_textureTable */
#include "curated/psx_video_card.h"     /* PSXVideoCard */
#include "curated/psx_control.h"        /* PSXControl_*, ControlMap_Set */
#include "curated/sound_emitters.h"     /* AuralScape, AuralScape_Enable */
#include "curated/psx_audio.h"          /* PSXSoundInterface, PSXSoundGroup */
#include "curated/data_access.h"        /* DataAccess */
#include "curated/texture_cache.h"      /* PSXTextureMapManager, g_textureCache */
#include "curated/screen_text_font.h"   /* ScreenTextFontManager_* */
#include "curated/motion.h"             /* MotionLibrary_*, g_motionLibrary */
#include "curated/quadzilla_vehicle.h"  /* QuadzillaVehicle_PollLean */
#include "curated/psx_file_io.h"       /* fopen, fclose */
#include "curated/loading_icon.h"       /* PSXLoadingIcon */
#include "curated/renderable_object.h"  /* PSXRenderableObject_SetNearDistance */
#include "curated/ui_load_manager.h"    /* QuadzillaUILoadManager */
#include "curated/quadzilla_ui_info.h"  /* QuadzillaUIInfo, QuadInfo, RideInfo */
#include "curated/jukebox.h"          /* Jukebox, UISoundList */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7050 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7060 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7070 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7080 (not used) */

typedef struct Localization Localization;
typedef struct VideoFXManager VideoFXManager;

extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern "C" int   atoi(const char *s);                                               /* 0x00369570 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */

/* the engine's */
extern int   Game_Shutdown(Game *self);                                         /* 0x00105860 */
extern int   DataAccess_Init(DataAccess *self, s32 archiveCount, s32 handleCount,
                             s32 cacheSize, s32 bufferCount);                   /* 0x0017ea40 */
extern int   DataAccess_Clear(DataAccess *self);                                /* 0x00181ee0 */
extern int   DataAccess_SetChunkCount(DataAccess *self, s32 count);             /* 0x00183a50 */
extern void  PSXTextureMapManager_CreatePool(PSXTextureMapManager *self, s32 vramBytes); /* 0x00177060 */
extern void  PSXTextureMapManager_DestroyPool(PSXTextureMapManager *self);      /* 0x001770e0 */
extern int   PSXShaderParams_Load(PSXShaderParams *p, const char *name);        /* 0x001b98f0 */
extern void  MaterialTable_RebuildShaders(NamedTable *self);                    /* 0x001d29c0 */
extern void  MaterialTable_Walk(NamedTable *self, const char *label);           /* 0x001d2aa0 */
extern void  TextureTable_Query(NamedTable *self, int all, const char *label);  /* 0x001d2eb0 */
extern void  TextureTable_Trim(NamedTable *self);                               /* 0x001d3030 */
extern Localization *Localization_dtor(Localization *self, short flag);         /* 0x001d2580 */
extern int   VideoFXManager_FadeOut(VideoFXManager *self, s32 ms, int smooth);  /* 0x001d3e20 */
extern int   VideoFXManager_FadeIn(VideoFXManager *self, s32 ms, int smooth);   /* 0x001d3eb0 */
extern ScreenTextFontManager *ScreenTextFontManager_Get(ScreenTextFontManager *self); /* 0x001cdc90 */
extern ScreenTextFontManager *ScreenTextFontManager_Delete(ScreenTextFontManager *self,
                                                           short flag);         /* 0x001cdca0 */

/* the game layer's (not curated yet) */
extern int   RetrieveTweak_Run(struct RetrieveTweak *self);                    /* 0x0020e780 */
extern struct QuadzillaSettings *QuadzillaSettings_ctor(struct QuadzillaSettings *self); /* 0x0021add0 */
extern void  QuadzillaSettings_Init(struct QuadzillaSettings *self);            /* 0x0021c040 */
extern void  QuadzillaSettings_GetTrackName(struct QuadzillaSettings *self, char *out,
                                            s32 size);                          /* 0x0021cbf0 */
extern s32   QuadzillaSettings_RacerCount(struct QuadzillaSettings *self);      /* 0x0021d9f0 */
extern void  QuadzillaSettings_ResetNetwork(struct QuadzillaSettings *self);    /* 0x0021e960 */
extern int   QuadzillaSettings_NetworkReady(struct QuadzillaSettings *self);    /* 0x0021eb40 */
extern struct KingOfTheHillEvent *KingOfTheHillEvent_ctor(struct KingOfTheHillEvent *self,
                                                          int active);       /* 0x00220220 */
extern struct NationalRaceEvent *NationalRaceEvent_ctor(struct NationalRaceEvent *self,
                                                        int active);         /* 0x00221cb0 */
extern struct TrainingRaceEvent *TrainingRaceEvent_ctor(struct TrainingRaceEvent *self,
                                                        int active);         /* 0x00224450 */
extern struct EnduroRaceEvent *EnduroRaceEvent_ctor(struct EnduroRaceEvent *self,
                                                    int active);             /* 0x00227ba0 */
extern struct TagEvent *TagEvent_ctor(struct TagEvent *self, int active);       /* 0x00244ac0 */
struct QuadzillaUIGlobalManager;
extern struct QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_ctor(
    struct QuadzillaUIGlobalManager *self, int active);                         /* 0x00254a50 */
extern int   QuadzillaUIGlobalManager_SetPage(struct QuadzillaUIGlobalManager *self, s32 kind,
                                              s32 page);                        /* 0x002550d0 */
extern void  QuadzillaUIGlobalManager_ReleaseInfo(struct QuadzillaUIGlobalManager *self); /* 0x00255800 */
extern void  QuadzillaUIGlobalManager_RestoreInfo(struct QuadzillaUIGlobalManager *self); /* 0x00255880 */
extern int   QuadzillaUIGlobalManager_LoadConfig(struct QuadzillaUIGlobalManager *self); /* 0x002558f0 */
extern void  QuadzillaUIGlobalManager_CreateProfiles(struct QuadzillaUIGlobalManager *self); /* 0x00255a40 */
extern int   QuadzillaUIGlobalManager_LoadSounds(struct QuadzillaUIGlobalManager *self); /* 0x00255b50 */
#define QUIGM(o)                ((struct QuadzillaUIGlobalManager *)(o))
#define QULM(o)                 ((QuadzillaUILoadManager *)(o))
struct LobbyChat;
extern void  LobbyChat_Build(struct LobbyChat *self);                          /* 0x002a3410 the
                                                                                   lobby's chat */
struct TreasureEvent;
extern struct TreasureEvent *TreasureEvent_ctor(struct TreasureEvent *self,
                                                int active);                    /* 0x002d0310 */
struct QuadzillaObjectiveEvent;
extern struct QuadzillaObjectiveEvent *QuadzillaObjectiveEvent_ctor(
    struct QuadzillaObjectiveEvent *self, int active);                          /* 0x002fc6c0 */
extern int   QuadzillaUINetworkManager_Start(GameObject *self, s32 mode);       /* 0x003142b0 */
extern GameObject *MediusNetworkConnection_ctor(GameObject *self);              /* 0x003158b0 */
extern void  MediusNetworkConnection_Disconnect(GameObject *self);              /* 0x00315b20 */
extern GameObject *MGCLNetworkConnection_ctor(GameObject *self);                /* 0x003173d0 */
extern void  MGCLNetworkConnection_Disconnect(GameObject *self);                /* 0x00317610 */
extern GameObject *LanNetworkConnection_ctor(GameObject *self);                 /* 0x00318930 */
struct HallOfFame;
extern void  QuadzillaUIHallOfFame_Load(struct HallOfFame *self);             /* 0x003316c0 */
struct HockeyEvent;
extern struct HockeyEvent *HockeyEvent_ctor(struct HockeyEvent *self, int active); /* 0x00335290 */
struct FreeRideEvent;
extern struct FreeRideEvent *FreeRideEvent_ctor(struct FreeRideEvent *self,
                                                int active);                    /* 0x0033d2b0 */

/* the game's data paths (char[0x110] each, from 0x405150) */
extern char  g_startAppDir[];                   /* 0x00405150 "StartApp\" */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */
extern char  g_audioDir[];                      /* 0x00405590 "audio\" */
extern char  g_rootDir[];                       /* 0x00406030 "" */
extern char  g_geometryDir[];                   /* 0x004067a0 "geometry\" */
extern char  g_geometryPath[];                  /* 0x004068b0 "geometry\" */
extern char  g_textureDir[];                    /* 0x004069c0 "textures\" */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern char  g_uiTextureDir[260];                  /* 0x00406cf0 "ui\frontend\textures\" */
extern char  g_uiGeometryDir[];                 /* 0x00406e00 "ui\frontend\geometry\" */
extern char  g_uiDir[];                         /* 0x00407680 "ui\frontend\" */
extern char  g_loadIconDir[];                   /* 0x00407790 "ui\loadicon\" */
extern char  g_loadIconEnvADir[];               /* 0x004078a0 "ui\loadicon\EnvA\" */
extern char  g_loadIconEnvBDir[];               /* 0x004079b0 "ui\loadicon\EnvB\" */
extern char  g_loadIconEnvCDir[];               /* 0x00407ac0 "ui\loadicon\EnvC\" */
extern char  g_loadIconFreeDir[];               /* 0x00407bd0 "ui\loadicon\Free\" */
extern char  g_loadIconGameDir[];               /* 0x00407ce0 "ui\loadicon\Game\" */
extern char  g_loadIconNatDir[];                /* 0x00407df0 "ui\loadicon\Nat\" */
extern char  g_loadIconSXDir[];                 /* 0x00407f00 "ui\loadicon\SX\" */
extern char  g_loadIconTrnDir[];                /* 0x00408010 "ui\loadicon\Trn\" */

extern u32   g_dat_00408360;                    /* the "DefaultMT" shader params */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368, "ScreenMT" */
extern s32   g_texSwizzle8;                     /* 0x00404868 */
extern s32   g_dat_004a97c0;                    /* 0x004a97c0 never set by the game: keeps
                                                   the archives as they are after an event */
extern s32   g_resPackMounted;                  /* 0x004a97c8 a .res pack streams */
extern char  g_eventPackName[];                 /* 0x004a97d0 the event's pack (QuadzillaEvent) */
extern GameObject *g_networkUI;                 /* 0x004b7e60 the QuadzillaUINetworkManager */

static const char kFile[] = "QuadzillaGame.cpp";

#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define SND_CALL(a, slot, T)    VIRTUAL_CALL((a), base.vptr, (slot), T)
#define NT_CALL(t, slot, T)     VIRTUAL_CALL((t), vtbl, (slot), T)

/* the slots used here */
#define GO_SLOT_DTOR            0x08    /* 0 (short flag) */
#define GO_SLOT_RELEASE         0x10    /* 2 BaseObject's Release */
#define GO_SLOT_INITIALIZE      GO_SLOT_SELF /* 10: the game's objects set up there */
#define EVENT_SLOT_BEGIN        0x110   /* 66: the fade in, the race camera */
#define UIMGR_SLOT_INIT         0x74    /* 27 (page, arg, -1) */
#define UIMGR_SLOT_SHOW         0x78    /* 28 (page, arg) */
#define UIMGR_SLOT_CLOSE        0x7c    /* 29 */
#define SOUND_GROUP_VOLUME      0x80    /* 30 (0 .. 100) */
#define MUSIC_STOP              0x8c    /* 33 (float fade) */
#define IFACE_SLOT_LOAD_SCRIPT  0x20    /* 6 the event's "audio\audio" pack's sounds */
#define IFACE_SLOT_LOAD_STREAMS 0x24    /* 7 (file) the stream names */
#define IFACE_SLOT_LOAD_JUKEBOX 0x28    /* 8 (file) the jukebox's streams */
#define IFACE_SLOT_RELEASE_UI   0x40    /* 14 */
#define IFACE_SLOT_RELEASE_ALL  0x44    /* 15 */
#define INDEV_SLOT_STOP_MOTOR   0x40    /* 14 (motor) */

/* the settings' fields used here */
#define QS_S32(s, off)          (*(s32 *)((u8 *)(s) + (off)))
#define QS_U8(s, off)           (*(u8 *)((u8 *)(s) + (off)))
#define QS_PTR(s, off)          (*(void **)((u8 *)(s) + (off)))
#define QS_EVENT_TYPE           0x004   /* EVENT_* */
#define QS_OBJECTIVE            0x00c   /* -1 none chosen */
#define QS_KEEP_RESULTS         0x36d   /* the results buffers kept past an event */
#define QS_HALL_OF_FAME         0x560
#define QS_RESULTS0             0x604   /* the event's results buffers */
#define QS_RESULTS1             0x608
#define QS_RESULTS2             0x60c
#define QS_NET_PLAYER           0x78c   /* the local player's racer */
#define QS_NET_STARTED          0x798
#define QS_NETWORK              0x7d8   /* a network game */

/* an event's fields used here */
#define EV_PTR(e, off)          (*(void **)((u8 *)(e) + (off)))
#define EV_RACERS(e)            (*(void ***)((u8 *)EV_PTR(e, 0x40) + 0x34))
#define EV_RACER_COUNT(e)       (*(s32 *)((u8 *)(e) + 0x84))
#define EV_MUSIC(e)             EV_PTR(e, 0xb8)

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define AUDIO(g)                ((g)->base.base.sound->audio)

void *g_gameConfig = &g_quadzillaGame;          /* 0x00404818 (the original's sits with
                                                   the engine's data) */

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

/* 0x001def10 (144 B) */
QuadzillaGame *QuadzillaGame_ctor(QuadzillaGame *self)
{
    PSXGame_ctor(&self->base);
    self->base.base.vptr = QUADZILLAGAME_VTABLE;
    self->event = NULL;
    self->track = NULL;
    self->startTrack[0] = '\0';
    self->startEvent[0] = '\0';
    self->startRacers[0] = '\0';
    self->startMode[0] = '\0';
    self->startExtra[0] = '\0';
    self->fonts = NULL;
    self->localization = NULL;
    self->uiManager = NULL;
    self->loadManager = NULL;
    self->field_2b4 = 0;
    self->soundGroup0 = NULL;
    self->musicGroup = NULL;
    self->sfxGroup = NULL;
    self->jukebox = NULL;
    self->network = NULL;
    self->riderAnimsLoaded = 0;
    self->uiMaterialsLoaded = 0;
    self->training = 0;
    self->uiInfo = NULL;
    self->quadInfo = NULL;
    self->rideInfo = NULL;
    return self;
}

/* 0x001defa0 (212 B) vtable slot 0 */
QuadzillaGame *QuadzillaGame_dtor(QuadzillaGame *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QUADZILLAGAME_VTABLE;
        if (self->fonts != NULL)
            ScreenTextFontManager_Delete(self->fonts, 1);
        if (self->localization != NULL)
            Localization_dtor(self->localization, 1);
        if (self->loadManager != NULL)
            if (self->loadManager != NULL)                 /* delete: its own test */
                GO_CALL(self->loadManager, GO_SLOT_DTOR, void (*)(GameObject *, short))(self->loadManager, 1);
        if (self->track != NULL)
            if (self->track != NULL)                 /* delete: its own test */
                GO_CALL(self->track, GO_SLOT_DTOR, void (*)(GameObject *, short))(self->track, 1);
        PSXGame_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001df080 (552 B) vtable slot 2: the input (four pads, a multitap on
   the first port) and its button maps, the start-up shaders. 1 */
int QuadzillaGame_Startup(QuadzillaGame *self)
{
    char path[0x110];
    PSXControl *control;
    s32 i;

    control = (PSXControl *)Mem_New(0xd3c, kFile, 143);
    if (control != NULL)
        control = PSXControl_ctor(control);
    self->base.base.control = control;
    PSXControl_Init(self->base.base.control, 4, 1, 0);
    DataAccess_SetChunkCount((DataAccess *)g_fileReader, 1);
    ResourcePack_Open("StartApp", 1, 0, 0, 0, 0, 0);
    snprintf(path, 0x104, "%sDefaultMT", g_startAppDir);
    PSXShaderParams_Load((PSXShaderParams *)g_dat_00408360, path);
    snprintf(path, 0x104, "%sScreenMT", g_startAppDir);
    PSXShaderParams_Load(g_defaultShaderParams, path);
    for (i = 0; i < 4; i++)
        ControlMap_Set(self->base.base.control->base.maps, 2, i,
                       15, 13, 12, 14, 2, 0, 9, 8, 2, 3, 4, 5, 1, 0, 4, 4, 5, 6, 8, 7, 10, 7,
                       1, 3, 4, 5, 6, 7, 2, 0, 10, 0, 3, 0, 1, 15, 13, 12, 14, 3, 1, 0, 2, 4,
                       6, 11, 5, 7, 10, 8, 9, -1);
    return 1;
}

/* 0x001df2b0 (8 B) vtable slot 15: the platform's (a tail call) */
int QuadzillaGame_KeyDown(QuadzillaGame *self, s32 key, s32 b)
{
    return PSXGame_KeyDown(&self->base, key, b);
}

/* 0x001df2c0 (1096 B) vtable slot 5: the settings, the audio's stream
   tables, three sound groups, the hall of fame, the jukebox, the fonts and
   the load manager (in state 12, or 5 with the network set up when field
   2b4 asks); "StartApp" closed. 1 */
int QuadzillaGame_InitGame(QuadzillaGame *self)
{
    char path[0x110];
    struct QuadzillaSettings *settings;
    PSXSoundGroup *group;
    GameObject *obj;
    struct ScreenTextFontManager *fonts;

    BIT_OF(self->base.base.flags, 0, 5) = 1;
    settings = (struct QuadzillaSettings *)Mem_New(0x1de8, kFile, 290);
    if (settings != NULL)
        settings = QuadzillaSettings_ctor(settings);
    self->settings = settings;
    QuadzillaSettings_Init(self->settings);
    g_videoCard->base.field_4 = 1;
    snprintf(path, 0x104, "%sAudioStr.txt", g_startAppDir);
    SND_CALL(AUDIO(self), IFACE_SLOT_LOAD_STREAMS, void (*)(PSXSoundInterface *, const char *))(
        AUDIO(self), path);
    snprintf(path, 0x104, "%s%s", g_audioDir, "streams.juk");
    SND_CALL(AUDIO(self), IFACE_SLOT_LOAD_JUKEBOX, s32 (*)(PSXSoundInterface *, const char *))(
        AUDIO(self), path);

    group = (PSXSoundGroup *)Mem_New(0x60, kFile, 312);
    if (group != NULL)
        group = PSXSoundGroup_ctor(group, AUDIO(self), 1);
    self->soundGroup0 = group;
    self->soundGroup0 = PSXSoundGroup_AssignSlot(self->soundGroup0, -1);
    GO_CALL(self->soundGroup0, SOUND_GROUP_VOLUME, void (*)(PSXSoundGroup *, s32))(self->soundGroup0, 90);
    GameObject_AddChild(self->base.base.world, (GameObject *)self->soundGroup0, 2);
    group = (PSXSoundGroup *)Mem_New(0x60, kFile, 318);
    if (group != NULL)
        group = PSXSoundGroup_ctor(group, AUDIO(self), 1);
    self->musicGroup = group;
    self->musicGroup = PSXSoundGroup_AssignSlot(self->musicGroup, -1);
    GO_CALL(self->musicGroup, SOUND_GROUP_VOLUME, void (*)(PSXSoundGroup *, s32))(self->musicGroup, 70);
    GameObject_AddChild(self->base.base.world, (GameObject *)self->musicGroup, 2);
    group = (PSXSoundGroup *)Mem_New(0x60, kFile, 324);
    if (group != NULL)
        group = PSXSoundGroup_ctor(group, AUDIO(self), 1);
    self->sfxGroup = group;
    self->sfxGroup = PSXSoundGroup_AssignSlot(self->sfxGroup, -1);
    GO_CALL(self->sfxGroup, SOUND_GROUP_VOLUME, void (*)(PSXSoundGroup *, s32))(self->sfxGroup, 90);
    GameObject_AddChild(self->base.base.world, (GameObject *)self->sfxGroup, 2);

    QuadzillaUIHallOfFame_Load((struct HallOfFame *)QS_PTR(self->settings, QS_HALL_OF_FAME));
    obj = (GameObject *)Mem_New(0x80, kFile, 332);
    if (obj != NULL)
        obj = &Jukebox_ctor((Jukebox *)obj, 1)->base;
    self->jukebox = (Jukebox *)obj;
    if (Jukebox_SetGroup(self->jukebox, self->musicGroup) != NULL) {
        Jukebox_Load(self->jukebox, "audio\\music.pb");
        GameObject_AddChild(self->base.base.world, &self->jukebox->base, GOEVENT_ALL);
    } else if (self->jukebox != NULL) {
        GO_CALL(self->jukebox, GO_SLOT_DTOR, void (*)(Jukebox *, short))(self->jukebox, 1);
    }

    if ((fonts = (struct ScreenTextFontManager *)Mem_New(8, kFile, 348)) != NULL)
        ScreenTextFontManager_ctor(fonts);
    self->fonts = fonts;
    self->fonts = ScreenTextFontManager_Get(self->fonts);
    obj = (GameObject *)Mem_New(0xd0, kFile, 352);
    if (obj != NULL)
        obj = &QuadzillaUILoadManager_ctor(QULM(obj), 1)->base;
    self->loadManager = obj;
    GO_CALL(self->loadManager, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->loadManager);
    if (self->field_2b4 != 0) {
        if (QS_U8(GAME()->settings, QS_NETWORK)) {
            obj = (GameObject *)Mem_New(0x7f40, kFile, 361);
            if (obj != NULL)
                obj = (GameObject *)QuadzillaNetwork_ctor((QuadzillaNetwork *)obj, 1);
            if ((self->network = obj) != NULL) {
                GO_CALL(self->network, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->network);
                GameObject_AddChild(self->base.base.world, self->network, GOEVENT_ALL);
            }
            QuadzillaNetwork_AllocPlayers((QuadzillaNetwork *)self->network, 1);
            QuadzillaSettings_NetworkReady(GAME()->settings);
            PSXNetwork_SetMode((PSXNetwork *)self->network, 1);
            PSXNetwork_Open((PSXNetwork *)self->network, 0x282c, 4);
            QuadzillaNetwork_InitBuffers((QuadzillaNetwork *)self->network);
        }
        QuadzillaUILoadManager_SetState(QULM(self->loadManager), LM_STATE_LOAD_EVENT);
    } else {
        QuadzillaUILoadManager_SetState(QULM(self->loadManager), LM_STATE_CLOSE);
        g_renderer->field_2c = 1;
    }
    ResourcePack_Close("StartApp", 1, 0, 0);
    ResourcePack_Mark(0x80000, self);
    ResourcePack_Mark(0x200000, self->uiManager);
    QuadzillaUIGlobalManager_SetPage(QUIGM(self->uiManager), QULM(self->loadManager)->uiKind,
                                     QULM(self->loadManager)->uiPage);
    return 1;
}

/* 0x001df710 (476 B) the connections for network mode (-1: the current
   one's) made or woken (online: Medius and MGCL; LAN), the network made
   when there is none, the network UI started in it. 1 */
int QuadzillaGame_StartNetwork(QuadzillaGame *self, s32 mode)
{
    GameObject *obj;

    if (mode == -1 && self->network != NULL)
        mode = *(s32 *)((u8 *)self->network + 0x60);
    if (mode == NETMODE_ONLINE) {
        if (g_mediusConnection == NULL) {
            obj = (GameObject *)Mem_New(0x480, kFile, 410);
            if (obj != NULL)
                obj = MediusNetworkConnection_ctor(obj);
            g_mediusConnection = obj;
            GameObject_AddChild(self->base.base.world, obj, GOEVENT_ALL);
        } else {
            GO_VCALL0(g_mediusConnection, GO_SLOT_ACTIVATE);
        }
        if (g_mgclConnection == NULL) {
            obj = (GameObject *)Mem_New(0x350, kFile, 418);
            if (obj != NULL)
                obj = MGCLNetworkConnection_ctor(obj);
            g_mgclConnection = obj;
            GameObject_AddChild(self->base.base.world, obj, GOEVENT_ALL);
        } else {
            GO_VCALL0(g_mgclConnection, GO_SLOT_ACTIVATE);
        }
    } else if (mode == NETMODE_LAN) {
        if (g_lanConnection == NULL) {
            obj = (GameObject *)Mem_New(0x80, kFile, 427);
            if (obj != NULL)
                obj = LanNetworkConnection_ctor(obj);
            g_lanConnection = obj;
        } else {
            GO_VCALL0(g_lanConnection, GO_SLOT_ACTIVATE);
        }
    }
    if (self->network == NULL) {
        obj = (GameObject *)Mem_New(0x7f40, kFile, 436);
        if (obj != NULL)
            obj = (GameObject *)QuadzillaNetwork_ctor((QuadzillaNetwork *)obj, 1);
        if ((self->network = obj) != NULL) {
            GO_CALL(self->network, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->network);
            GameObject_AddChild(self->base.base.world, self->network, GOEVENT_ALL);
        }
    }
    QuadzillaUINetworkManager_Start(g_networkUI, mode);
    return 1;
}

/* 0x001df8f0 (236 B) the mode's connections dropped and put to sleep, the
   network closed and its players freed; the settings' network state
   reset. 1 */
int QuadzillaGame_StopNetwork(QuadzillaGame *self)
{
    if (self->network != NULL) {
        switch (*(s32 *)((u8 *)self->network + 0x60)) {
        case NETMODE_ONLINE:
            MediusNetworkConnection_Disconnect(g_mediusConnection);
            GO_VCALL0(g_mediusConnection, GO_SLOT_DEACTIVATE);
            MGCLNetworkConnection_Disconnect(g_mgclConnection);
            GO_VCALL0(g_mgclConnection, GO_SLOT_DEACTIVATE);
            PSXNetwork_Close((PSXNetwork *)self->network);
            PSXNetwork_Disconnect((PSXNetwork *)self->network);
            break;
        case NETMODE_LAN:
            GO_VCALL0(g_lanConnection, GO_SLOT_DEACTIVATE);
            PSXNetwork_Close((PSXNetwork *)self->network);
            PSXNetwork_Disconnect((PSXNetwork *)self->network);
            break;
        case 0:
            break;
        }
        QuadzillaNetwork_FreePlayers((QuadzillaNetwork *)self->network);
    }
    QuadzillaSettings_ResetNetwork(self->settings);
    return 1;
}

/* 0x001df9e0 (16 B) 3 MB of video memory for the event's textures */
void QuadzillaGame_CreateTexturePool(QuadzillaGame *self)
{
    PSXTextureMapManager_CreatePool(g_textureCache, 0x300000);
}

/* 0x001df9f0 (12 B) */
void QuadzillaGame_DestroyTexturePool(QuadzillaGame *self)
{
    PSXTextureMapManager_DestroyPool(g_textureCache);
}

/* 0x001dfa00 (52 B) vtable slot 18: the front end and the event taken
   down, then the base's */
int QuadzillaGame_Shutdown(QuadzillaGame *self)
{
    QuadzillaGame_EndUI(self);
    QuadzillaGame_EndEvent(self);
    return Game_Shutdown(&self->base.base);
}

/* 0x001dfa40 (184 B) vtable slot 19: name in the directory (when set),
   given in out when that file opens; else out empty and 0 */
int QuadzillaGame_MakePath(QuadzillaGame *self, const char *name, char *out)
{
    char path[0x110];
    void *file;

    strcpy(out, "");
    if (self->base.base.dir[0] != '\0')
        snprintf(path, 0x104, "%s%s", self->base.base.dir, name);
    else
        strcpy(path, name);
    file = fopen(path, "r");
    if (file == NULL)
        return 0;
    strcpy(out, path);
    fclose(file);
    return 1;
}

/* 0x001dfb00 (1652 B) the event chosen built: the loading screen of its
   track's kind ("_fr" tracks loaded as "_nat" or "_ob"; the training track
   once when asked), the event made by type and set up under the world,
   the tables' pending entries loaded, the "audio\audio" pack's sounds, the
   archives back to their in-game set; the event begins. 1 */
int QuadzillaGame_StartEvent(QuadzillaGame *self)
{
    char name[0x20];
    char saved[0x110];
    char *p;
    s32 n;
    GameObject *event;

    self->base.base.stage = GAMESTAGE_INIT;
    DataAccess_SetChunkCount((DataAccess *)g_fileReader, 8);
    QuadzillaSettings_GetTrackName(GAME()->settings, name, 9);
    p = strstr(name, "_fr");
    if (p != NULL)
        strcpy(p, (name[0] == 'n' || name[0] == 's') ? "_nat" : "_ob");
    strcpy(saved, g_uiDir);
    switch (name[0]) {
    case 'e':
        n = atoi(&name[1]);
        strcpy(g_uiDir, (n < 4) ? g_loadIconEnvADir : (n < 7) ? g_loadIconEnvBDir : g_loadIconEnvCDir);
        break;
    case 'f':
        strcpy(g_uiDir, g_loadIconFreeDir);
        break;
    case 'g':
        strcpy(g_uiDir, g_loadIconGameDir);
        break;
    case 'n':
        strcpy(g_uiDir, g_loadIconNatDir);
        break;
    case 's':
        strcpy(g_uiDir, g_loadIconSXDir);
        break;
    case 't':
        strcpy(g_uiDir, g_loadIconTrnDir);
        break;
    default:
        strcpy(g_uiDir, g_loadIconDir);
        break;
    }
    if (self->training != 0) {
        strcpy(g_uiDir, g_loadIconTrnDir);
        strcpy(name, "t00_tr");
        self->training = 0;
    }
    QuadzillaGame_ShowLoadIcon(self, name, 7);
    strcpy(g_uiDir, saved);
    PSXRenderableObject_SetNearDistance(130.0f);

    switch (QS_S32(GAME()->settings, QS_EVENT_TYPE)) {
    case EVENT_NATIONAL:
    case EVENT_STADIUM:
    case EVENT_SUPERCROSS:
        event = (GameObject *)Mem_New(0x230, kFile, 611);
        if (event != NULL)
            event = (GameObject *)NationalRaceEvent_ctor((struct NationalRaceEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        event = (GameObject *)Mem_New(0x2b0, kFile, 617);
        if (event != NULL)
            event = (GameObject *)EnduroRaceEvent_ctor((struct EnduroRaceEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_FREE_RIDE:
        event = (GameObject *)Mem_New(0x1c0, kFile, 622);
        if (event != NULL)
            event = (GameObject *)FreeRideEvent_ctor((struct FreeRideEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_OBJECTIVE:
        if (QS_S32(GAME()->settings, QS_OBJECTIVE) == -1)
            QS_S32(GAME()->settings, QS_OBJECTIVE) = 1;
        event = (GameObject *)Mem_New(0x200, kFile, 632);
        if (event != NULL)
            event = (GameObject *)QuadzillaObjectiveEvent_ctor((struct QuadzillaObjectiveEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_TRAINING:
        event = (GameObject *)Mem_New(0x440, kFile, 637);
        if (event != NULL)
            event = (GameObject *)TrainingRaceEvent_ctor((struct TrainingRaceEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_KING_OF_THE_HILL:
        event = (GameObject *)Mem_New(0x250, kFile, 642);
        if (event != NULL)
            event = (GameObject *)KingOfTheHillEvent_ctor((struct KingOfTheHillEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_HOCKEY:
        event = (GameObject *)Mem_New(0x270, kFile, 647);
        if (event != NULL)
            event = (GameObject *)HockeyEvent_ctor((struct HockeyEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_TAG:
        event = (GameObject *)Mem_New(0x240, kFile, 652);
        if (event != NULL)
            event = (GameObject *)TagEvent_ctor((struct TagEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    case EVENT_TREASURE_HUNT:
        event = (GameObject *)Mem_New(0x230, kFile, 657);
        if (event != NULL)
            event = (GameObject *)TreasureEvent_ctor((struct TreasureEvent *)event, 1);
        self->event = event;
        GO_CALL(self->event, GO_SLOT_INITIALIZE, void (*)(GameObject *))(self->event);
        GameObject_AddChild(self->base.base.world, self->event, GOEVENT_ALL);
        break;
    }

    RetrieveTweak_Run(NULL);
    ResourcePack_Close(g_eventPackName, 0x10, 0, 0);
    ResourcePack_Open("audio\\audio", 0, 0, 0, 0, 0, 0);
    SND_CALL(AUDIO(self), IFACE_SLOT_LOAD_SCRIPT, void (*)(PSXSoundInterface *))(AUDIO(self));
    ResourcePack_Close("audio\\audio", 0, 0, 0);
    QuadzillaGame_HideLoadIcon(self);
    QuadzillaUILoadManager_DestroyFader(QULM(self->loadManager));
    if (g_dat_004a97c0 == 0 && g_resPackMounted == 0) {
        DataAccess_Init((DataAccess *)g_fileReader, 1, 1, 0x2000, 1);
        MaterialTable_RebuildShaders(g_materialTable);
        QuadzillaGame_CreateTexturePool(self);
    }
    GO_CALL(self->event, EVENT_SLOT_BEGIN, void (*)(GameObject *))(self->event);
    return 1;
}

/* 0x001e0180 (516 B) the event taken down: the music stopped, the event
   released, the sound world back on, the pads' motors stopped, the
   texture pool gone, the archives back to the front end's set, the event's
   results freed (unless kept), the tables and the audio emptied. 1 */
int QuadzillaGame_EndEvent(QuadzillaGame *self)
{
    void *music;
    s32 i;

    music = self->jukebox->music;
    GO_CALL(music, MUSIC_STOP, void (*)(void *, float))(music, 0.0f);
    if ((music = EV_MUSIC(self->event)) != NULL)   /* (no fade set: $f12 left from the first) */
        GO_CALL(music, MUSIC_STOP, void (*)(void *))(music);
    GO_CALL(self->event, GO_SLOT_RELEASE, void (*)(GameObject *))(self->event);
    self->event = NULL;
    AuralScape_Enable(GAME()->base.base.sound);
    for (i = 0; i < 4; i++) {
        PSXInputDevice *pad = self->base.base.control->base.devices[i];

        VIRTUAL_CALL(pad, vptr, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 0);
        pad = self->base.base.control->base.devices[i];
        VIRTUAL_CALL(pad, vptr, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 1);
    }
    QuadzillaGame_DestroyTexturePool(self);
    DataAccess_Init((DataAccess *)g_fileReader, 1, 10, 0x100000, 8);
    if (!QS_U8(GAME()->settings, QS_KEEP_RESULTS)) {
        if (QS_PTR(GAME()->settings, QS_RESULTS2) != NULL)
            Mem_Delete(QS_PTR(GAME()->settings, QS_RESULTS2));
        QS_PTR(GAME()->settings, QS_RESULTS2) = NULL;
        if (QS_PTR(GAME()->settings, QS_RESULTS0) != NULL)
            Mem_Delete(QS_PTR(GAME()->settings, QS_RESULTS0));
        QS_PTR(GAME()->settings, QS_RESULTS0) = NULL;
        if (QS_PTR(GAME()->settings, QS_RESULTS1) != NULL)
            Mem_Delete(QS_PTR(GAME()->settings, QS_RESULTS1));
        QS_PTR(GAME()->settings, QS_RESULTS1) = NULL;
    }
    MaterialTable_Walk(g_materialTable, "END OF EVENT (should be empty!)");
    TextureTable_Query(g_textureTable, 0, "END OF EVENT (should be empty!)");
    SND_CALL(AUDIO(self), IFACE_SLOT_RELEASE_ALL, void (*)(PSXSoundInterface *))(AUDIO(self));
    DataAccess_Clear((DataAccess *)g_fileReader);
    TextureTable_Trim(g_textureTable);
    return 1;
}

/* 0x001e0390 (224 B) vtable slot 32: the racers' lean sampled (reset
   unless stage is 1) - in a network game the local player's alone, once
   started. 1 */
int QuadzillaGame_Stage(QuadzillaGame *self, s32 stage)
{
    struct QuadzillaSettings *settings;
    s32 i;

    if (self->event != NULL) {
        settings = GAME()->settings;
        if (QS_U8(settings, QS_NETWORK)) {
            if (QS_S32(settings, QS_NET_STARTED) != 0)
                QuadzillaVehicle_PollLean(
                    (QuadzillaVehicle *)EV_RACERS(self->event)[QS_S32(settings, QS_NET_PLAYER)], stage != 1);
        } else {
            for (i = 0; i < EV_RACER_COUNT(self->event); i++)
                QuadzillaVehicle_PollLean((QuadzillaVehicle *)EV_RACERS(self->event)[i], stage != 1);
        }
    }
    return 1;
}

/* 0x001e0470 (924 B) the front end built for page (with arg): the first
   time with the "ld_ui" loading screen; the fonts, the UI's paths, its
   pack ("StrtUI2" the first time, "StrtUI1a" and "StrtUI1b" coming back
   from an event or the UI), the materials list once, the UI manager made
   once and loaded, the info built, the page shown; online, the network
   page opened. Whether the game was running already */
int QuadzillaGame_StartUI(QuadzillaGame *self, s32 page, s32 arg)
{
    char path[0x110];
    s32 again;
    s32 i;
    GameObject *obj;

    self->base.base.stage = GAMESTAGE_INIT;
    QS_U8(self->settings, QS_KEEP_RESULTS) = 0;
    GAME()->base.base.paused = 0;
    again = self->event != NULL || self->uiManager != NULL;
    for (i = 0; i < 4; i++)
        PSXControl_Swap(self->base.base.control, i, i);
    strcpy(path, g_uiDir);
    strcpy(g_uiDir, g_loadIconDir);
    if (!again)
        QuadzillaGame_ShowLoadIcon(self, "ld_ui", 4);
    strcpy(g_uiDir, path);
    QuadzillaGame_LoadFonts(self);
    snprintf(g_texturePath, 0x104, "%s", g_uiTextureDir);
    snprintf(g_geometryPath, 0x104, "%s", g_uiGeometryDir);
    DataAccess_SetChunkCount((DataAccess *)g_fileReader, 1);
    ResourcePack_Open(again ? "StrtUI1a" : "StrtUI2", 2, 0, 0, 0, 1, 0);
    if (self->uiMaterialsLoaded == 0) {
        QuadzillaUILoadManager_DestroyFader(QULM(self->loadManager));
        snprintf(path, 0x104, "%s%s", g_uiDir, "uimatstr.txt");
        NT_CALL(g_materialTable, NT_SLOT_LOAD_WORDS, void (*)(NamedTable *, const char *))(
            g_materialTable, path);
        self->uiMaterialsLoaded = 1;
        QuadzillaUILoadManager_CreateFader(QULM(self->loadManager));
    }
    PSXRenderableObject_SetNearDistance(500.0f);
    if (self->uiManager == NULL) {
        obj = (GameObject *)Mem_New(0x198, kFile, 842);
        if (obj != NULL)
            obj = (GameObject *)QuadzillaUIGlobalManager_ctor(QUIGM(obj), 1);
        self->uiManager = obj;
        GO_CALL(self->uiManager, UIMGR_SLOT_INIT, void (*)(GameObject *, s32, s32, s32))(
            self->uiManager, page, arg, -1);
        GameObject_AddChild(self->base.base.world, self->uiManager, GOEVENT_ALL);
    }
    QuadzillaUIGlobalManager_LoadConfig(QUIGM(self->uiManager));
    RetrieveTweak_Run(NULL);
    QuadzillaUIGlobalManager_LoadSounds(QUIGM(self->uiManager));
    ResourcePack_Close(again ? "StrtUI1a" : "StrtUI2", 2, 0, 0);
    QuadzillaGame_LoadProgress(GAME(), again ? 2 : 5);
    QuadzillaGame_LoadInfo(self, self->uiInfo ? 0 : 1, self->rideInfo ? 0 : 1,
                           self->quadInfo ? 0 : 1);
    if (again)
        ResourcePack_Open("StrtUI1b", 2, 0, 0, 0, 0, 0);
    QuadzillaUIGlobalManager_CreateProfiles(QUIGM(self->uiManager));
    QuadzillaUIGlobalManager_RestoreInfo(QUIGM(self->uiManager));
    if (*(s32 *)((u8 *)self->uiManager + 0x30) == 0)
        GO_CALL(self->uiManager, UIMGR_SLOT_SHOW, void (*)(GameObject *, s32, s32))(
            self->uiManager, page, arg);
    QuadzillaGame_LoadProgress(GAME(), again ? 3 : 6);
    if (again) {
        ResourcePack_Close("StrtUI1b", 2, 0, 0);
    } else {
        if (QS_U8(GAME()->settings, QS_NETWORK) && g_mediusConnection != NULL)
            LobbyChat_Build((struct LobbyChat *)EV_PTR(EV_PTR(g_mediusConnection, 0x478), 0x70));
    }
    return again;
}

/* 0x001e0810 (156 B) the UI's music restarted unheard and page (with arg) set; the
   loading screen faded out and in, or (quick) only in. 1 */
int QuadzillaGame_ShowPage(QuadzillaGame *self, s32 page, s32 arg, int quick)
{
    UISoundList_StartAll((UISoundList *)EV_PTR(self->uiManager, 0x160));
    QuadzillaUIGlobalManager_SetPage(QUIGM(self->uiManager), page, arg);
    if (!quick) {
        QuadzillaGame_HideLoadIcon(self);
        VideoFXManager_FadeOut(QULM(self->loadManager)->fader, 500, 0);
    }
    VideoFXManager_FadeIn(QULM(self->loadManager)->fader, 500, 0);
    return 1;
}

/* 0x001e08b0 (372 B) the front end taken down: the UI manager closed and
   released, the fonts and the UI's sounds dropped, the info freed; the
   paths back to the game's, the tables and the audio emptied */
void QuadzillaGame_EndUI(QuadzillaGame *self)
{
    if (self->uiManager != NULL) {
        QuadzillaUIGlobalManager_ReleaseInfo(QUIGM(self->uiManager));
        GO_VCALL0(self->uiManager, UIMGR_SLOT_CLOSE);
        ScreenTextFontManager_Clear(self->fonts);
        SND_CALL(AUDIO(self), IFACE_SLOT_RELEASE_UI, void (*)(PSXSoundInterface *))(AUDIO(self));
        GO_CALL(self->uiManager, GO_SLOT_RELEASE, void (*)(GameObject *))(self->uiManager);
        self->uiManager = NULL;
        if (self->uiInfo != NULL) {
            QuadzillaUIInfo_dtor(self->uiInfo, 1);
            self->uiInfo = NULL;
        }
        if (self->quadInfo != NULL) {
            QuadInfo_dtor(self->quadInfo, 1);
            self->quadInfo = NULL;
        }
        if (self->rideInfo != NULL) {
            RideInfo_dtor(self->rideInfo, 1);
            self->rideInfo = NULL;
        }
    }
    snprintf(g_texturePath, 0x104, "%s%s", g_rootDir, g_textureDir);
    snprintf(g_geometryPath, 0x104, "%s%s", g_rootDir, g_geometryDir);
    MaterialTable_Walk(g_materialTable, "END OF UI (should be empty!)");
    TextureTable_Query(g_textureTable, 0, "END OF UI (should be empty!)");
    SND_CALL(AUDIO(self), IFACE_SLOT_RELEASE_ALL, void (*)(PSXSoundInterface *))(AUDIO(self));
    DataAccess_Clear((DataAccess *)g_fileReader);
    TextureTable_Trim(g_textureTable);
}

/* 0x001e0a30 (8 B) vtable slot 3 */
int QuadzillaGame_InitLogic(QuadzillaGame *self)
{
    return 1;
}

/* 0x001e0a40 (392 B) the loading screen's icon name shown (the pack
   suspended meanwhile), the time noted, progress step's estimate set */
void QuadzillaGame_ShowLoadIcon(QuadzillaGame *self, const char *name, s32 step)
{
    PSXLoadingIcon *icon;

    ResourcePack_Suspend(1, 0);
    icon = (PSXLoadingIcon *)Mem_New(0x20, kFile, 976);
    if (icon != NULL)
        icon = PSXLoadingIcon_ctor(icon);
    self->loadIcon = icon;
    PSXLoadingIcon_Load(self->loadIcon, name, 1, 1);
    ResourcePack_Resume(1, 0);
    self->loadShown = (float)Timer_Ms();
    QuadzillaGame_LoadProgress(GAME(), step);
}

/* 0x001e0bd0 (320 B) the icon stopped and deleted, the time noted */
void QuadzillaGame_HideLoadIcon(QuadzillaGame *self)
{
    PSXLoadingIcon *icon = self->loadIcon;

    if (icon != NULL) {
        VIRTUAL_CALL(icon, base.vptr, LICON_SLOT_STOP, void (*)(PSXLoadingIcon *))(icon);
        PSXLoadingIcon_dtor(self->loadIcon, 1);
        self->loadIcon = NULL;
    }
    self->loadHidden = (float)Timer_Ms();
}

/* 0x001e0d10 (664 B) the icon's remaining-time estimate for progress step
   (1 .. 10): a set time for the first of a phase (6 s, 15 s, 20 s and
   1.75 s a racer), else the time so far scaled by the fraction done */
void QuadzillaGame_LoadProgress(QuadzillaGame *self, s32 step)
{
    float done;
    float remaining;

    if (self->loadIcon == NULL)
        return;
    done = -1.0f;
    switch (step) {
    case 1:
        remaining = 6.0f;
        done = 0.0f;
        break;
    case 2:
        done = 0.6f;
        break;
    case 3:
        done = 0.85f;
        break;
    case 4:
        remaining = 15.0f;
        done = 0.0f;
        break;
    case 5:
        done = 0.36f;
        break;
    case 6:
        done = 0.95f;
        break;
    case 7:
        remaining = 20.0f + 1.75f * (float)QuadzillaSettings_RacerCount(GAME()->settings);
        done = 0.0f;
        break;
    case 8:
        done = 0.25f;
        break;
    case 9:
        done = 0.68f;
        break;
    case 10:
        done = 0.96f;
        break;
    }
    if (done < 0.0f)
        return;
    if (!(done <= 0.0f))
        remaining = (1.0f - done) * (((float)Timer_Ms() - self->loadShown) / 1000.0f / done);
    PSXLoadingIcon_SetTiming(self->loadIcon, 0, 0.0f, remaining, remaining, 0.0f);
}

/* 0x001e0fb0 (100 B) the motion prefix + name held by one more
   reference (so it outlives the files that load it). 1 */
int QuadzillaGame_KeepMotion(QuadzillaGame *self, const char *name, const char *prefix)
{
    char full[0x110];
    Motion *m;

    strcpy(full, prefix);
    strcat(full, name);
    m = MotionLibrary_Find(g_motionLibrary, full, 1);
    if (m != NULL)
        m->refCount++;
    return 1;
}

/* 0x001e1020 (440 B) the riders' motions loaded once (from "AnimsRdr"):
   the male and female riders' sets and the arms'. 1 */
int QuadzillaGame_LoadRiderMotions(QuadzillaGame *self)
{
    char path[0x110];

    if (self->riderAnimsLoaded == 0) {
        ResourcePack_Open("AnimsRdr", 8, 0, 0, 0, 0, 0);
        snprintf(path, 0x104, "%sRider\\mrider.mcf", g_animPath);
        MotionLibrary_Load(g_motionLibrary, path);
        QuadzillaGame_KeepRiderMotions(self, "M_");
        snprintf(path, 0x104, "%sRider\\frider.mcf", g_animPath);
        MotionLibrary_Load(g_motionLibrary, path);
        QuadzillaGame_KeepRiderMotions(self, "F_");
        snprintf(path, 0x104, "%sRider\\riderarmleft.mcf", g_animPath);
        MotionLibrary_Load(g_motionLibrary, path);
        QuadzillaGame_KeepMotion(self, "ClutchL", "");
        QuadzillaGame_KeepMotion(self, "TurnL", "");
        snprintf(path, 0x104, "%sRider\\riderarmright.mcf", g_animPath);
        MotionLibrary_Load(g_motionLibrary, path);
        QuadzillaGame_KeepMotion(self, "BrakeR", "");
        QuadzillaGame_KeepMotion(self, "ThrottleR", "");
        QuadzillaGame_KeepMotion(self, "TurnR", "");
        self->riderAnimsLoaded = 1;
        ResourcePack_Close("AnimsRdr", 8, 0, 0);
    }
    return 1;
}

/* 0x001e11e0 (1604 B) a rider's motions (prefix "M_" or "F_") kept: the
   riding poses, the stunts (circle, triangle, with L1; up, down, left,
   right), the holds, the landings, the bounces, the airs, the separations
   and the swim. 1 */
int QuadzillaGame_KeepRiderMotions(QuadzillaGame *self, const char *prefix)
{
    QuadzillaGame_KeepMotion(self, "TurnFwd", prefix);
    QuadzillaGame_KeepMotion(self, "TurnMid", prefix);
    QuadzillaGame_KeepMotion(self, "TurnBck", prefix);
    QuadzillaGame_KeepMotion(self, "LeanFwd", prefix);
    QuadzillaGame_KeepMotion(self, "LeanMid", prefix);
    QuadzillaGame_KeepMotion(self, "LeanBck", prefix);
    QuadzillaGame_KeepMotion(self, "LeanFwdD", prefix);
    QuadzillaGame_KeepMotion(self, "LeanMidD", prefix);
    QuadzillaGame_KeepMotion(self, "LeanBckD", prefix);
    QuadzillaGame_KeepMotion(self, "CrosFwd", prefix);
    QuadzillaGame_KeepMotion(self, "CrosMid", prefix);
    QuadzillaGame_KeepMotion(self, "CrosBck", prefix);
    QuadzillaGame_KeepMotion(self, "Reverse", prefix);
    QuadzillaGame_KeepMotion(self, "Look_LR", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirUp", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirDown", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirLeft", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirRight", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriUp", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriDown", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriLeft", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriRight", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriUp", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriDown", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriLeft", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriRight", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirL1Up", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirL1Down", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirL1Left", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirL1Right", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriL1Up", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriL1Down", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriL1Left", prefix);
    QuadzillaGame_KeepMotion(self, "StuntTriL1Right", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriL1Up", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriL1Down", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriL1Left", prefix);
    QuadzillaGame_KeepMotion(self, "StuntCirTriL1Right", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirUp", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirDown", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirLeft", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirRight", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriUp", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriDown", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriLeft", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriRight", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriUp", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriDown", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriLeft", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriRight", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirL1Up", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirL1Down", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirL1Left", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirL1Right", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriL1Up", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriL1Down", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriL1Left", prefix);
    QuadzillaGame_KeepMotion(self, "HoldTriL1Right", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriL1Up", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriL1Down", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriL1Left", prefix);
    QuadzillaGame_KeepMotion(self, "HoldCirTriL1Right", prefix);
    QuadzillaGame_KeepMotion(self, "LandHardF", prefix);
    QuadzillaGame_KeepMotion(self, "LandHard", prefix);
    QuadzillaGame_KeepMotion(self, "BounceLeft01", prefix);
    QuadzillaGame_KeepMotion(self, "BounceLeft02", prefix);
    QuadzillaGame_KeepMotion(self, "BounceRight01", prefix);
    QuadzillaGame_KeepMotion(self, "BounceRight02", prefix);
    QuadzillaGame_KeepMotion(self, "Air01", prefix);
    QuadzillaGame_KeepMotion(self, "Air02", prefix);
    QuadzillaGame_KeepMotion(self, "Air03", prefix);
    QuadzillaGame_KeepMotion(self, "Air04", prefix);
    QuadzillaGame_KeepMotion(self, "SepFront", prefix);
    QuadzillaGame_KeepMotion(self, "SepLeft", prefix);
    QuadzillaGame_KeepMotion(self, "SepRear", prefix);
    QuadzillaGame_KeepMotion(self, "SepRight", prefix);
    QuadzillaGame_KeepMotion(self, "SepUp", prefix);
    QuadzillaGame_KeepMotion(self, "Swim", prefix);
    return 1;
}

/* 0x001e1830 (392 B) the info the front end shows, each made once when
   asked: the UI info (from the settings), the quads' ("ui\Resource\
   quadinfo") and the rides' ("ui\Resource\rideinfo") with their
   textures */
void QuadzillaGame_LoadInfo(QuadzillaGame *self, int ui, int ride, int quad)
{
    void *info;

    if (ui && self->uiInfo == NULL) {
        info = Mem_New(0x4e04, kFile, 1201);
        if (info != NULL)
            info = QuadzillaUIInfo_ctor((QuadzillaUIInfo *)info);
        self->uiInfo = (QuadzillaUIInfo *)info;
        QuadzillaUIInfo_Build(self->uiInfo, self->settings);
    }
    if (quad && self->quadInfo == NULL) {
        ResourcePack_Open("ui\\Resource\\quadinfo", 0x20000, 0, 0, 0, 0, 0);
        info = Mem_New(0x1c, kFile, 1208);
        if (info != NULL)
            info = QuadInfo_ctor((QuadInfo *)info);
        self->quadInfo = (QuadInfo *)info;
        QuadInfo_Load(self->quadInfo, self->settings);
        QuadInfo_LoadTextures(self->quadInfo);
        ResourcePack_Close("ui\\Resource\\quadinfo", 0x20000, 0, 0);
    }
    if (ride && self->rideInfo == NULL) {
        ResourcePack_Open("ui\\Resource\\rideinfo", 0x40000, 0, 0, 0, 0, 0);
        info = Mem_New(0x214, kFile, 1219);
        if (info != NULL)
            info = RideInfo_ctor((RideInfo *)info);
        self->rideInfo = (RideInfo *)info;
        RideInfo_Load(self->rideInfo, self->settings);
        RideInfo_LoadTextures(self->rideInfo);
        ResourcePack_Close("ui\\Resource\\rideinfo", 0x40000, 0, 0);
    }
}

/* 0x001e19c0 (232 B) the front end's fonts (from "ui\Resource\uifonts"):
   the name and number fonts with their 8-bit textures unswizzled, then
   the rest */
void QuadzillaGame_LoadFonts(QuadzillaGame *self)
{
    s32 swizzle;

    ResourcePack_Open("ui\\Resource\\uifonts", 0, 0, 0, 0, 0, 0);
    const char *numberFonts[4] = {          /* 0x004083c0 */
        "wname", "wnumber", "bname", "bnumber",
    };
    swizzle = g_texSwizzle8;
    g_texSwizzle8 = 0;
    ScreenTextFontManager_LoadFonts(self->fonts, 4, numberFonts, 0);
    g_texSwizzle8 = swizzle;
    const char *fonts[29] = {               /* 0x004083d0 */
        "name_machine_36s_UI",
        "namenumber_entry",
        "tradegothic_bc_19soff",
        "tradegothic_bci_neg1fs_32ds",
        "tradegothic_boldcondensed_19",
        "tradegothic_boldcondensed_19ds",
        "tradegothic_boldcondensed_19s",
        "tradegothic_boldcondensed_-1fs_32",
        "tradegothic_boldcondensed_-1fs_32ds",
        "tradegothic_boldcondensed_-1fs_32s",
        "tradegothic_boldcondensed_22",
        "tradegothic_boldcondensed_22s",
        "tradegothic_boldcondensed_22soff",
        "tradegothic_boldcondensed_32",
        "tradegothic_boldcondensed_32ds",
        "tradegothic_boldcondensed_32s",
        "tradegothic_boldcondenseditalic_19",
        "tradegothic_boldcondenseditalic_19ds",
        "tradegothic_boldcondenseditalic_19s",
        "tradegothic_boldcondenseditalic_-1fs_32",
        "tradegothic_boldcondenseditalic_-1fs_32ds",
        "tradegothic_boldcondenseditalic_-1fs_32s",
        "tradegothic_boldcondenseditalic_22",
        "tradegothic_boldcondenseditalic_22s",
        "tradegothic_boldcondenseditalic_22soff",
        "tradegothic_boldcondenseditalic_32",
        "tradegothic_boldcondenseditalic_32ds",
        "tradegothic_boldcondenseditalic_32s",
        "univers_14s",
    };
    ScreenTextFontManager_LoadFonts(self->fonts, 29, fonts, 0);
    ResourcePack_Close("ui\\Resource\\uifonts", 0, 0, 0);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *Game_typeinfo[2] = { "Game", 0 };                /* 0x00427b50 */
static const void *PSXGame_typeinfo_bases[] = {              /* 0x00427b60 */
    (void *)Game_typeinfo, 0, 0, 0,
};
static const void *PSXGame_typeinfo[2] = { "PSXGame", PSXGame_typeinfo_bases };             /* 0x00427b70 */
static const void *QuadzillaGame_typeinfo_bases[] = {        /* 0x00427b80 */
    (void *)Game_typeinfo, 0, (void *)PSXGame_typeinfo, 0, 0, 0,
};
static const void *QuadzillaGame_typeinfo[2] = { "QuadzillaGame", QuadzillaGame_typeinfo_bases };       /* 0x00427b98 */
int PSXGame_ChooseMode(struct PSXGame *, int);
s32 PSXGame_GetBool(struct PSXGame *, char const *, int);
float PSXGame_GetFloat(struct PSXGame *, char const *, float);
s32 PSXGame_GetInt(struct PSXGame *, char const *, int);
int PSXGame_GetString(struct PSXGame *, char const *, char const *, char *);
int PSXGame_InitVideo(struct PSXGame *);
int PSXGame_NewRenderTarget(struct PSXGame *);
int PSXGame_Slot25(struct PSXGame *);
int PSXGame_Slot26(struct PSXGame *);
int PSXGame_Slot27(struct PSXGame *);
int PSXGame_Slot28(struct PSXGame *);
int PSXGame_Slot29(struct PSXGame *);
int PSXGame_Slot30(struct PSXGame *);
int PSXGame_Slot8(struct PSXGame *);
int PSXGame_Slot9(struct PSXGame *);
void *QuadzillaGame_vtable[] = {              /* 0x00455f40 */
    (void *)QuadzillaGame_typeinfo, 0, (void *)QuadzillaGame_dtor, (void *)Game_Slot1,
    (void *)QuadzillaGame_Startup, (void *)QuadzillaGame_InitLogic, (void *)Game_ReadSettings,
    (void *)QuadzillaGame_InitGame, (void *)Game_Slot6, (void *)Game_Slot7, (void *)PSXGame_Slot8,
    (void *)PSXGame_Slot9, (void *)Game_Flush, (void *)Game_Tick, (void *)Game_Slot12,
    (void *)Game_HandleEvent, (void *)Game_KeyUp, (void *)QuadzillaGame_KeyDown, (void *)Game_SetCameras,
    (void *)Game_GetCameras, (void *)QuadzillaGame_Shutdown, (void *)QuadzillaGame_MakePath,
    (void *)PSXGame_SetVideoMode, (void *)PSXGame_GetInt, (void *)PSXGame_GetFloat, (void *)PSXGame_GetBool,
    (void *)PSXGame_GetString, (void *)PSXGame_Slot25, (void *)PSXGame_Slot26, (void *)PSXGame_Slot27,
    (void *)PSXGame_Slot28, (void *)PSXGame_Slot29, (void *)PSXGame_Slot30, (void *)Game_GetString,
    (void *)QuadzillaGame_Stage, (void *)PSXGame_NewRenderTarget, (void *)PSXGame_InitVideo,
    (void *)Game_CreateRenderTarget, (void *)PSXGame_ChooseMode,
};

/* quadzilla_event.h - the game's events (TU QuadzillaEvent.cpp,
 * 0x20e7b0-0x21887f), for the curated TUs: QuadzillaEvent, the base of
 * every event (the races, king of the hill, tag, hockey, treasure, the
 * objectives, free ride): it loads the level (a QuadzillaScene), the
 * racers, their cameras and views, the replays, the sounds, the overlays
 * and the race status, runs the start, the network game's handshakes and
 * the exits; RaceStatusEventInterface, what the RaceStatus asks of it; and
 * three helpers its events use: IndicatorEnabler (a material animated a
 * while), ParticleGroupController (emitters started and stopped together)
 * and StadiumCameraFlashManager (the crowd's camera flashes).
 */
#ifndef CURATED_QUADZILLA_EVENT_H
#define CURATED_QUADZILLA_EVENT_H

#include "curated/quadzilla_scene.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"
#include "curated/parameter_block.h"    /* ParameterBlock */
#include "curated/track.h"              /* Track */
#include "curated/physics_object.h"     /* PhysicsObject (TagBall) */
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show, ... */
#include "curated/quadzilla_overlay_manager.h" /* QuadzillaOverlayManager_* */
#include "curated/race_status.h"        /* RaceStatus, RaceRecord, RSF_*, RECF_* */
#include "curated/quadzilla_audio.h"    /* RiderSounds, EngineSoundSet, ImpactSounds, the emitters */

struct RaceStatus;
struct RaceRecord;
struct QuadzillaRacers;
struct QuadzillaCameraController;
struct PSXCamera;
struct SimpleVCR;
struct ResponseEmitter;
struct PSXSoundGroup;
struct VideoFXManager;
struct CollisionObject;
struct SearchPlacement;
struct ShaderAnim;

/* ---- the helpers ---- */

/* IndicatorEnabler (vtable 0x457720 : GameObject, 0x38 B): active a while
   (Enable), then off; while on, the materials it is the callback of
   animate (the national's lap indicators) */
typedef struct IndicatorEnabler {
    GameObject  base;               /* +0x00 */
    float       period;             /* +0x30 how long it stays on (1) */
    float       elapsed;            /* +0x34 */
} IndicatorEnabler;

/* ParticleGroupController (vtable 0x4576a0 : GameObject, 0x48 B): a
   scene's particle emitters started and stopped as one */
typedef struct ParticleGroupController {
    GameObject  base;               /* +0x00 */
    ToyList    *emitters;           /* +0x30 the scene's ParticleEmitters (in groups) */
    ContainerList members;          /* +0x34 ParticleEmitter * */
} ParticleGroupController;

/* a camera flash shown (8 B) */
typedef struct CameraFlash {
    float       time;               /* +0x0 left, then the next one's wait */
    struct SoultreeNode *model;     /* +0x4 */
} CameraFlash;

/* StadiumCameraFlashManager (vtable 0x457620 : GameObject, 0x70 B): the
   crowd's flashes ("cameraflash.slt" models), shown at random a moment
   each, more of them when excited */
typedef struct StadiumCameraFlashManager {
    GameObject  base;               /* +0x00 */
    ContainerList hidden;           /* +0x30 the models not shown (SoultreeNode *) */
    CameraFlash *shown;             /* +0x44 [count]: a ring of the ones shown */
    s32         shownCount;         /* +0x48 */
    s32         shownFirst;         /* +0x4c (-1 before the first Tick) */
    s32         count;              /* +0x50 the models */
    s32         ready;              /* +0x54 a flash ended: new ones may show (the ctor's) */
    float       level;              /* +0x58 0 .. 1: the share of hidden ones to show (0.2) */
    float       baseLevel;          /* +0x5c the level without excitement (0.2) */
    float       exciteTime;         /* +0x60 left */
    float       rate;               /* +0x64 the level's change a second */
    float       rampTime;           /* +0x68 the rise's end: half the excitement */
    u8          pad6c[4];
} StadiumCameraFlashManager;

IndicatorEnabler *IndicatorEnabler_ctor(IndicatorEnabler *self, int active);   /* 0x0020e940 */
IndicatorEnabler *IndicatorEnabler_dtor(IndicatorEnabler *self, short flag);   /* 0x0020e980 */
IndicatorEnabler *IndicatorEnabler_SetPeriod(IndicatorEnabler *self, float period); /* 0x0020e9e0 */
void  IndicatorEnabler_Enable(IndicatorEnabler *self, float period);           /* 0x0020e9f0 */
int   IndicatorEnabler_Tick(IndicatorEnabler *self, float dt);                 /* 0x0020ea20 */
int   IndicatorEnabler_AnimCallback(void *arg, struct ShaderAnim *anim);       /* 0x0020e8a0 */
ParticleGroupController *ParticleGroupController_ctor(ParticleGroupController *self,
                                                      int active);             /* 0x0020ea70 */
ParticleGroupController *ParticleGroupController_dtor(ParticleGroupController *self,
                                                      short flag);             /* 0x0020ead0 */
ParticleGroupController *ParticleGroupController_SetEmitters(ParticleGroupController *self,
                                                             ToyList *emitters); /* 0x0020eb50 */
void  ParticleGroupController_Add(ParticleGroupController *self, s32 group, s32 instance); /* 0x0020eb60 */
void  ParticleGroupController_Activate(ParticleGroupController *self);         /* 0x0020eb90 */
void  ParticleGroupController_Deactivate(ParticleGroupController *self);       /* 0x0020ec20 */
StadiumCameraFlashManager *StadiumCameraFlashManager_ctor(StadiumCameraFlashManager *self,
                                                          int ready);          /* 0x0020eca0 */
StadiumCameraFlashManager *StadiumCameraFlashManager_dtor(StadiumCameraFlashManager *self,
                                                          short flag);         /* 0x0020ed60 */
StadiumCameraFlashManager *StadiumCameraFlashManager_SetLevel(float level,
                                                              StadiumCameraFlashManager *self); /* 0x0020ee00 */
int   StadiumCameraFlashManager_Tick(StadiumCameraFlashManager *self, float dt); /* 0x0020ee10 */
void  StadiumCameraFlashManager_Add(StadiumCameraFlashManager *self, struct SoultreeNode *model); /* 0x0020f2c0 */
void  StadiumCameraFlashManager_Excite(StadiumCameraFlashManager *self, float time, float level); /* 0x0020f310 */


/* ---- the event ---- */

/* RaceStatusEventInterface (vtable 0x4575a0, 0xc B; its slots return 0):
   what the race status tells the event (a lap, a finish, a wreck, ...) */
typedef struct RaceStatusEventInterface {
    struct RaceStatus *status;      /* +0x0 */
    struct Track *track;            /* +0x4 the race's (".tdf"; RaceStatus's too) */
    void      **vptr;               /* +0x8 */
} RaceStatusEventInterface;

/* QuadzillaEvent (vtable 0x4573e0 : GameObject, RaceStatusEventInterface at
   +0x30 (0x457454); 0x1c0 B) */
typedef struct QuadzillaEvent {
    GameObject  base;               /* +0x000 */
    RaceStatusEventInterface iface; /* +0x030 */
    QuadzillaScene *scene;          /* +0x03c the level */
    struct QuadzillaRacers *racers; /* +0x040 */
    struct PSXCamera *cameras[4];   /* +0x044 the views' */
    struct QuadzillaCameraController *controllers[4]; /* +0x054 the views' */
    struct SimpleVCR *replays[5];   /* +0x064 a racer's recorder (the replays) */
    s32         lastLap;            /* +0x078 the leader's lap the recorders were cut at */
    float       replayHold;         /* +0x07c 3 s after a finish before the recorders stop */
    s32         field_80;           /* +0x080 0 after each load step */
    s32         players;            /* +0x084 the local players (the settings') */
    s32         layout;             /* +0x088 the views: 0 one, 1 two, 2 four (slot 56) */
    s32        *records[4];         /* +0x08c a pad's profile record of the track (0x94 B;
                                       QuadzillaRaceEvent's) */
    s32         recordSaved;        /* +0x09c the finish saved the record */
    GameObject *popup;              /* +0x0a0 the popup menus' chain ShowPopup shows */
    void       *rainSound;          /* +0x0a4 */
    RiderSounds *riderSounds;       /* +0x0a8 "audio\Rider\rider.aud" */
    EngineSoundSet *engineSounds;   /* +0x0ac new[racers] "audio\vehicle.aud" */
    ImpactSounds *impactSounds;     /* +0x0b0 */
    GameObject *crowd;              /* +0x0b4 the crowd's sounds (with "CrowdPresent") */
    struct ResponseEmitter *music;  /* +0x0b8 "IntOut\intout.aud": the intro and outro */
    struct PSXSoundGroup *soundGroup; /* +0x0bc */
    GameObject *overlays;           /* +0x0c0 the QuadzillaOverlayManager */
    s32         menuDepth;          /* +0x0c4 the menus up (slot 102) */
    char        radarTexture[0x40]; /* +0x0c8 "Radar"'s "Texture" */
    u8          pad108[8];
    Vec4        radarRect;          /* +0x110 its "Left", "Top", "Right", "Bottom"
                                       (-1, -1, 10, 10) */
    struct VideoFXManager *fx;      /* +0x120 the fades */
    s32         replay;             /* +0x124 the replay runs */
    s32         fastest;            /* +0x128 the racer of the fastest lap (-1) */
    s32         earned;             /* +0x12c the profile points this event earned */
    s32         field_130;          /* +0x130 */
    u8          pad134[4];
    float       endTime;            /* +0x138 left before the end (slot 78) */
    s32         ended;              /* +0x13c */
    u8          pad140[4];
    s32         field_144;          /* +0x144 */
    s32         field_148;          /* +0x148 */
    s32         loading;            /* +0x14c the load not finished (Init sets it) */
    s32         settle;             /* +0x150 frames before the load's end */
    s32         startRequest;       /* +0x154 the start asked for (a key, the network):
                                       the next Tick starts the race (slot 67) */
    s32         field_158;          /* +0x158 */
    s32         netStartSent;       /* +0x15c the start sent (online) */
    s32         netTimed;           /* +0x160 */
    s32         field_164;          /* +0x164 */
    s32         lapRecord;          /* +0x168 */
    s32         popupPending;       /* +0x16c (1) a plain exit shows the popup first */
    s32         padLost;            /* +0x170 a pad unplugged */
    s32         exitReason;         /* +0x174 1 timeout or pad, 2 network, 3 host */
    s32         outroState;         /* +0x178 the outro music: 0, 1 playing, 2 the win's */
    s32         resultsPage;        /* +0x17c the front end's page after (6: the results) */
    s32         loadState;          /* +0x180 the loading screen's state at the exit (4) */
    s32         netStartTime;       /* +0x184 ms (the network clock) */
    s32         netWaitEnd;         /* +0x188 ms */
    s32         netDeadline;        /* +0x18c ms */
    float       exitTime;           /* +0x190 12 s: counted down once an exit is shown */
    s32         field_194;          /* +0x194 */
    StadiumCameraFlashManager *flashes; /* +0x198 (with "CrowdPresent") */
    s32         field_19c;          /* +0x19c */
    float       riderSpacing;       /* +0x1a0 "SceneInfo"'s "RiderSpacing" (15) */
    struct CollisionObject *searchRay; /* +0x1a4 a DynamicRayCollisionObject (RaysCollision) */
    struct SearchPlacement *placement; /* +0x1a8 its */
    u8          pad1ac[4];
    Vec4        searchExtent;       /* +0x1b0 (10, 1000, 10) */
} QuadzillaEvent;

/* QuadzillaEvent's own vtable slots (byte offsets from vptr at +0x08; they
   follow GameObject's 27 and the interface's 27) */
#define EVENT_SLOT_SET_LAYOUT   0xe8    /* 56 (s32 layout) */
#define EVENT_SLOT_LOAD_SCENE   0xec    /* 57 */
#define EVENT_SLOT_READ_TRACK_INFO 0xf0 /* 58 (ParameterBlock *): the track's toy file */
#define EVENT_SLOT_READ_EVENT_INFO 0xf4 /* 59 (ParameterBlock *): the event variant's */
#define EVENT_SLOT_LOAD_RACERS  0xf8    /* 60 */
#define EVENT_SLOT_BUILD_SCENE  0xfc    /* 61 */
#define EVENT_SLOT_BUILD_EFFECTS 0x100  /* 62 */
#define EVENT_SLOT_LOAD_SHADOWS 0x104   /* 63 */
#define EVENT_SLOT_ATTACH_TREE  0x108   /* 64 */
#define EVENT_SLOT_CREATE_SOUNDS 0x10c  /* 65 */
#define EVENT_SLOT_BEGIN        0x110   /* 66 the fade in, the start */
#define EVENT_SLOT_START        0x114   /* 67 the countdown over: the race on */
#define EVENT_SLOT_RESTART      0x118   /* 68 */
#define EVENT_SLOT_ACTIVATE_RACERS 0x11c /* 69 (s32 on) */
#define EVENT_SLOT_70           0x120   /* 70: 1 */
#define EVENT_SLOT_RESET_REPLAYS 0x124  /* 71 */
#define EVENT_SLOT_EXIT         0x128   /* 72 (s32) */
#define EVENT_SLOT_ARENA_CENTER 0x12c   /* 73 (Vec4 *center, float *radius) */
#define EVENT_SLOT_CLOSE_MENUS  0x130   /* 74 */
#define EVENT_SLOT_SHOW_POPUP   0x134   /* 75 */
#define EVENT_SLOT_QUIT         0x138   /* 76 */
#define EVENT_SLOT_FINISH       0x13c   /* 77 the end in 3 s */
#define EVENT_SLOT_END          0x140   /* 78 */
#define EVENT_SLOT_POSITION_POINTS 0x148 /* 80 (s32 place): a championship's points */
#define EVENT_SLOT_SCORED       0x150   /* 82 (record) */
/* 83 .. 106: the interface's slots (OnLap 83 ...), with OnStunt (97) and
   ShowMenu (102) */
#define EVENT_SLOT_ON_STUNT     0x18c   /* 97 (record) */
#define EVENT_SLOT_MENU         0x1a0   /* 102 (int show, s32 player, GameObject *menu, s32 arg) */

#define QUADZILLAEVENT_VTABLE   (QuadzillaEvent_vtable)
#define QUADZILLAEVENT_VTABLE2  (QuadzillaEvent_vtable_30)    /* the interface's */

/* ---- the views of the classes the events share (not yet curated) ---- */

/* RaceStatus (curated/race_status.h; the fields as offsets for the untyped
   pointers) */
#define RS_S32(rs, off)         (*(s32 *)((u8 *)(rs) + (off)))
#define RS_F32(rs, off)         (*(float *)((u8 *)(rs) + (off)))
#define RS_PTR(rs, off)         (*(void **)((u8 *)(rs) + (off)))
#define RS_RECORDS              0x34    /* the first record (next at +0x1e0) */
#define RS_FIELD_4C             0x4c
#define RS_FLAGS                0x5c    /* RSF_* */
#define RS_MODE                 0x60    /* 1 race, 2 practice, 3 split screen */
#define RS_KIND                 0x64    /* 1 enduro, 2 race, 3 the game kinds */
#define RS_TRACK                0x68
#define RS_LAPS                 0x8c
#define RS_FIELD_94             0x94
#define RS_TIME_LIMIT           0x98
#define RS_FIELD_B4             0xb4
#define RS_FIELD_D0             0xd0
#define RS_FIELD_E4             0xe4

/* QuadzillaRacers (curated/quadzilla_racers.h; the fields as offsets for the
   untyped event pointers) */
#define RACERS_VEHICLES(r)      (*(struct QuadzillaVehicle ***)((u8 *)(r) + 0x34))
#define RACERS_GHOSTS(r)        (*(struct QuadzillaVehicle ***)((u8 *)(r) + 0x38))
#define RACERS_AI(r)            (*(GameObject ****)((u8 *)(r) + 0x3c))
#define RACERS_COUNT(r)         ((r)->count)

/* a racer's RaceStatus record (RaceRecord): a quad's +0x30 points at
   it; its +4 at the quad's +0x30 (a link whose +8's +4 does too) */
#define REC_INDEX(r)            (*(s32 *)(r))
#define REC_FLAGS(r)            (*(s64 *)((u8 *)(r) + 8))
#define REC_LINK(r)             (*(u8 **)((u8 *)(r) + 4))
#define REC_LINK2(r)            (*(u8 **)(REC_LINK(r) + 8))
#define REC_LINK3(r)            (*(u8 **)(REC_LINK2(r) + 4))
#define REC_POSITION(r)         (*(s32 *)((u8 *)(r) + 0x28))
#define REC_LAP(r)              (*(s32 *)((u8 *)(r) + 0x2c))
#define REC_LAST_LAP(r)         (*(float *)((u8 *)(r) + 0x44))  /* the lap just run */
#define REC_LAP_TIME(r)         (*(float *)((u8 *)(r) + 0x4c))  /* the best (0 none) */
#define REC_RACE_TIME(r)        (*(float *)((u8 *)(r) + 0xe4))
#define REC_COMBO(r)            (*(s32 *)((u8 *)(r) + 0xfc))    /* the stunts linked */
#define REC_STUNTS(r)           (*(u8 **)((u8 *)(r) + 0xf8))    /* the jump's */
#define REC_POINTS(r)           (*(float *)((u8 *)(r) + 0x104)) /* the stunts' */
#define REC_STUNT_POINTS(r)     (*(float *)((u8 *)(r) + 0x108)) /* the jump's */
#define REC_AIR(r)              (*(float *)((u8 *)(r) + 0x118)) /* the jump's air */
#define REC_NEXT_GATE(r)        (*(void **)((u8 *)(r) + 0xb0))  /* the gate to cross next */
#define REC_NEXT(r)             (*(void **)((u8 *)(r) + 0x1e0))
/* a RaceStatus trigger (RaceStatus_AddTrigger): crossing it calls the
   interface's OnTrigger while armed */
#define TRIGGER_FLAGS(t)        (*(u32 *)((u8 *)(t) + 0x30))
#define TRIGGERF_ARMED          0x01
#define TRIGGER_POS(t)          (*(Vec4 *)((u8 *)(t) + 0x40))
#define TRIGGER_DIR(t)          (*(Vec4 *)((u8 *)(t) + 0x50))
/* a stunt of a jump's list */
#define STUNT_POINTS(s)         (*(float *)((u8 *)(s) + 8))
#define STUNT_NEXT(s)           (*(u8 **)((u8 *)(s) + 0x24))

/* a record's way to its quad as typed links (the cast macros above keep
   the record's +4 address in a register): the interface (+4), its vehicle
   slot (+8), the vehicle part (+4); the quad is that part's object, 0x30
   bytes back, the way C++ converts a base to its derived class (NULL stays
   NULL) */
struct RecLink2 { u8 pad0[4]; u8 *link3; };
struct RecLink1 { u8 pad0[8]; RecLink2 *link2; };
struct RecView { u8 pad0[4]; RecLink1 *link; u8 pad8[0x1d8]; RecView *next; };
#define RECV_QUAD(rec)          ((struct QuadzillaVehicle *)DOWNCASTV(0x30, (rec)->link->link2->link3))

/* QuadzillaOverlayManager's (curated/quadzilla_overlay_manager.h; the
   event keeps it as a GameObject): a slot by offset (its menus), the
   position tree, the players' position texts, the place texts */
#define OVERLAYS_PTR(o, off)    (*(GameObject **)((u8 *)(o) + (off)))
#define OVERLAYS_FIELD(o, f)   (*(GameObject **)&((QuadzillaOverlayManager *)(o))->f)
#define OVERLAYS_TREE(o)        ((GameObject *)((QuadzillaOverlayManager *)(o))->positionTree)
#define OVERLAYS_TIMERS(o)      ((GameObject **)((QuadzillaOverlayManager *)(o))->positionTexts)
#define OVERLAYS_TIMERS_AT(o, i)      ((GameObject *)((QuadzillaOverlayManager *)(o))->positionTexts[i])
#define OVERLAY_TIMER(o, i)     ((GameObject *)((QuadzillaOverlayManager *)(o))->positionTexts[i])
#define OVERLAYS_POSITIONS(o)   (&((QuadzillaOverlayManager *)(o))->places)
/* an overlay's vptr at +0x2c */
#define OVERLAY_CALL(o, slot, T) VIRTUAL_CALL_AT(0x2c, (slot), T)
#define OVERLAY_SLOT_SHOW       0x08    /* (int on) */
/* an in-game menu's, a UI widget's */
#define MENU_SLOT_SHOW          0x78    /* (s32 arg, s32 player) */
#define UIWIDGET_SLOT_SET_TEXT  0x1c    /* (char *) */

QuadzillaEvent *QuadzillaEvent_ctor(QuadzillaEvent *self, int active);         /* 0x0020f370 */
QuadzillaEvent *QuadzillaEvent_dtor(QuadzillaEvent *self, short flag);         /* 0x0020f530 */
GameObject *QuadzillaEvent_Initialize(QuadzillaEvent *self);                   /* 0x0020f780 */
int   QuadzillaEvent_Begin(QuadzillaEvent *self);                              /* 0x00210980 */
int   QuadzillaEvent_Start(QuadzillaEvent *self);                              /* 0x00210a60 */
int   QuadzillaEvent_Tick(QuadzillaEvent *self, float dt);                     /* 0x00211490 */
void  QuadzillaEvent_Render3D(QuadzillaEvent *self);                           /* 0x002127a0 */
void  QuadzillaEvent_Activate(QuadzillaEvent *self);                           /* 0x00212c70 */
void  QuadzillaEvent_Deactivate(QuadzillaEvent *self);                         /* 0x00212cd0 */
int   QuadzillaEvent_KeyDown(QuadzillaEvent *self, struct ControlEvent *ev, s32 a2); /* 0x00212d40 */
void  QuadzillaEvent_PlayReplay(QuadzillaEvent *self, const char *path, s32 racer); /* 0x002130b0 */
void  QuadzillaEvent_ForceSamples(QuadzillaEvent *self);                       /* 0x002131c0 */
void  QuadzillaEvent_LoadSounds(QuadzillaEvent *self);                         /* 0x00213210 */
void  QuadzillaEvent_UnloadSounds(QuadzillaEvent *self);                       /* 0x00213b70 */
void  QuadzillaEvent_CreateSounds(QuadzillaEvent *self);                       /* 0x00213bf0 */
void  QuadzillaEvent_SetLayout(QuadzillaEvent *self, s32 view);                /* 0x00213db0 */
int   QuadzillaEvent_LoadSoundNames(ParameterBlock *pb, const char *section,
                                    ContainerList *names);                     /* 0x0020e7b0 */
void  QuadzillaEvent_PickRacers(QuadzillaEvent *self);                         /* 0x00210d20 */
void  QuadzillaEvent_UpdateLayout(QuadzillaEvent *self, s32 players);          /* 0x00214400 */
int   QuadzillaEvent_CreateCameras(QuadzillaEvent *self, s32 count);           /* 0x002144e0 */
int   QuadzillaEvent_CreateControllers(QuadzillaEvent *self, s32 count);       /* 0x002145a0 */
int   QuadzillaEvent_LoadFonts(QuadzillaEvent *self);                          /* 0x00214850 */
int   QuadzillaEvent_ReadTrackInfo(QuadzillaEvent *self, ParameterBlock *pb);  /* 0x00214730 */
int   QuadzillaEvent_ReadEventInfo(QuadzillaEvent *self, ParameterBlock *pb);  /* 0x00214740 */
void  QuadzillaEvent_UnloadNameFonts(QuadzillaEvent *self);                    /* 0x002148c0 */
int   QuadzillaEvent_LoadScene(QuadzillaEvent *self);                          /* 0x00214940 */
int   QuadzillaEvent_BuildScene(QuadzillaEvent *self);                         /* 0x00214b80 */
int   QuadzillaEvent_BuildEffects(QuadzillaEvent *self);                       /* 0x00214d20 */
int   QuadzillaEvent_LoadRacers(QuadzillaEvent *self);                         /* 0x00214dd0 */
int   QuadzillaEvent_LoadShadows(QuadzillaEvent *self);                        /* 0x00214ec0 */
int   QuadzillaEvent_AttachTree(QuadzillaEvent *self);                         /* 0x00214fa0 */
int   QuadzillaEvent_AttachTreeEx(QuadzillaEvent *self, s32 withOverlays);     /* 0x00214fb0 */
void  QuadzillaEvent_End(QuadzillaEvent *self);                                /* 0x002150f0 */
void  QuadzillaEvent_Exit(QuadzillaEvent *self, s32 how);                      /* 0x00215100 */
int   QuadzillaEvent_ArenaCenter(QuadzillaEvent *self, Vec4 *center, float *radius); /* 0x002153f0 */
void  QuadzillaEvent_RemoveListeners(QuadzillaEvent *self, s32 count);         /* 0x00215400 */
int   QuadzillaEvent_Restart(QuadzillaEvent *self);                            /* 0x00215460 */
int   QuadzillaEvent_ActivateRacers(QuadzillaEvent *self, s32 on);             /* 0x002158a0 */
int   QuadzillaEvent_LoadRaceTrack(QuadzillaEvent *self);                      /* 0x00215900 */
void  QuadzillaEvent_ResetReplays(QuadzillaEvent *self);                       /* 0x00215d80 */
s32   QuadzillaEvent_PositionPoints(QuadzillaEvent *self, s32 position);       /* 0x00215d90 */
void  QuadzillaEvent_Slot79(QuadzillaEvent *self);                             /* 0x00215da0 */
void  QuadzillaEvent_Finish(QuadzillaEvent *self);                             /* 0x00215db0 */
void  QuadzillaEvent_Slot81(QuadzillaEvent *self);                             /* 0x00215dd0 */
void  QuadzillaEvent_Scored(QuadzillaEvent *self, void *rec);                  /* 0x00215de0 */
void  QuadzillaEvent_UpdateListeners(QuadzillaEvent *self);                    /* 0x00215e30 */
int   QuadzillaEvent_OnLap(QuadzillaEvent *self, struct RaceStatus *status, struct RaceRecord *rec); /* 0x00215f00 */
int   QuadzillaEvent_OnResetTimer(QuadzillaEvent *self, struct RaceStatus *status,
                                  void *rec);                                   /* 0x00216130 */
int   QuadzillaEvent_Iface2(QuadzillaEvent *self);                             /* 0x00216180 */
int   QuadzillaEvent_OnFinish(QuadzillaEvent *self, struct RaceStatus *status, void *rec); /* 0x00216190 */
int   QuadzillaEvent_OnRaceOver(QuadzillaEvent *self);                         /* 0x00216260 */
int   QuadzillaEvent_Iface6(QuadzillaEvent *self);                             /* 0x00216350 */
int   QuadzillaEvent_Iface5(QuadzillaEvent *self);                             /* 0x00216360 */
int   QuadzillaEvent_Iface8(QuadzillaEvent *self);                             /* 0x00216370 */
int   QuadzillaEvent_OnTrigger(QuadzillaEvent *self, struct RaceStatus *status, void *rec,
                               void *trigger);                                /* 0x00216380 */
int   QuadzillaEvent_OnPositions(QuadzillaEvent *self, struct RaceStatus *status,
                                 void *rec);                                    /* 0x00216390 */
int   QuadzillaEvent_Iface10(QuadzillaEvent *self);                            /* 0x00216470 */
int   QuadzillaEvent_Iface11(QuadzillaEvent *self);                            /* 0x00216480 */
int   QuadzillaEvent_OnStuntsEnd(QuadzillaEvent *self, void *rec, s32 landed,
                                 float multiplier);                                 /* 0x00216490 */
int   QuadzillaEvent_Iface13(QuadzillaEvent *self);                            /* 0x002164a0 */
int   QuadzillaEvent_OnStunt(QuadzillaEvent *self, void *rec);                 /* 0x002164b0 */
int   QuadzillaEvent_Iface14(QuadzillaEvent *self);                            /* 0x00216520 */
int   QuadzillaEvent_OnGhostStart(QuadzillaEvent *self, struct RaceStatus *status,
                                  void *rec);                                   /* 0x00216530 */
int   QuadzillaEvent_OnGhostStop(QuadzillaEvent *self, struct RaceStatus *status,
                                 void *rec);                                    /* 0x002166c0 */
int   QuadzillaEvent_OnLapRecord(QuadzillaEvent *self, struct RaceStatus *status,
                                 void *rec);                                    /* 0x00216750 */
int   QuadzillaEvent_RaysHit(QuadzillaEvent *self, u32 kinds, struct NodeSearch *search,
                             const Vec4 *half, struct SearchPlacement *from,
                             struct RaysCollision *rays, float *top, void *skip); /* 0x00216890 */
int   QuadzillaEvent_SetTrackHeights(QuadzillaEvent *self);                    /* 0x00216ba0 */
s32   QuadzillaEvent_NetResultsPage(QuadzillaEvent *self, s32 mode);           /* 0x00216fb0 */
int   QuadzillaEvent_ShowMenu(QuadzillaEvent *self, s32 show, s32 player, GameObject *menu,
                              s32 arg);                                         /* 0x002171f0 */
int   QuadzillaEvent_Slot70(QuadzillaEvent *self);                             /* 0x002174e0 */
int   QuadzillaEvent_OnOutOfTime(QuadzillaEvent *self, struct RaceStatus *status,
                                 void *rec);                                    /* 0x002174f0 */
int   QuadzillaEvent_OnCountdown(QuadzillaEvent *self, float total, float elapsed, float arg3); /* 0x00217590 */
int   QuadzillaEvent_OnRaceStart(QuadzillaEvent *self, struct RaceStatus *status);                     /* 0x00217840 */
int   QuadzillaEvent_OnAirTime(QuadzillaEvent *self, struct RaceStatus *status, void *rec); /* 0x00217a70 */
void  QuadzillaEvent_CloseMenus(QuadzillaEvent *self);                         /* 0x00217a80 */
void  QuadzillaEvent_StartIntro(QuadzillaEvent *self);                         /* 0x00217bb0 */
int   QuadzillaEvent_ShowPopup(QuadzillaEvent *self);                          /* 0x00217db0 */
void  QuadzillaEvent_Quit(QuadzillaEvent *self);                               /* 0x00217e20 */
int   QuadzillaEvent_ShowHallOfFame(QuadzillaEvent *self);                     /* 0x00217e40 */
int   QuadzillaEvent_OnAirTimeThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                    void *rec);                               /* 0x00218840 */
int   QuadzillaEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                      void *rec, s32 landed);                 /* 0x00218850 */
int   QuadzillaEvent_OnFinishThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                   void *rec);                                  /* 0x00218860 */
int   QuadzillaEvent_OnLapThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                void *rec);                                     /* 0x00218870 */

/* the ContainerList templates the TU emitted (ContainerList.h) */
ContainerList *ContainerList_Flash_ctor(ContainerList *self);                   /* 0x00218190 */
int   ContainerList_Flash_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002181c0 */
int   ContainerList_Flash_Add(ContainerList *self, struct SoultreeNode *item); /* 0x00218240 */
int   ContainerList_Flash_RemoveAt(ContainerList *self, s32 i);                /* 0x002182c0 */
struct SoultreeNode *ContainerList_Flash_Get(ContainerList *self, s32 i);      /* 0x00218320 */
ContainerList *ContainerList_Particle_ctor(ContainerList *self);                 /* 0x00218340 */
int   ContainerList_Particle_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x00218370 */
int   ContainerList_Particle_Add(ContainerList *self, struct ParticleEmitter *item); /* 0x002183f0 */
struct ParticleEmitter *ContainerList_Particle_Get(ContainerList *self, s32 i);  /* 0x00218470 */
GameObject *ContainerList_Overlay_Get(ContainerList *self, s32 i);              /* 0x00218490 */
ContainerList *ContainerList_String_ctor(ContainerList *self);                  /* 0x002184b0 */
int   ContainerList_String_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002184e0 */
int   ContainerList_String_Add(ContainerList *self, char *item);               /* 0x00218560 */
char *ContainerList_String_Get(ContainerList *self, s32 i);                    /* 0x002185e0 */
int   ContainerList_Int_RemoveAt(ContainerList *self, s32 i);                  /* 0x00218600 */
int   ContainerList_Flash_Grow(ContainerList *self, s32 capacity);             /* 0x00218660 */
int   ContainerList_Particle_Grow(ContainerList *self, s32 capacity);           /* 0x00218700 */
int   ContainerList_String_Grow(ContainerList *self, s32 capacity);            /* 0x002187a0 */

extern char  g_eventPackName[];                 /* 0x004a97d0 the event's pack */

/* the uncurated callees the events share */
extern int   VideoFXManager_FadeOut(struct VideoFXManager *self, s32 ms, int smooth);  /* 0x001d3e20 */
extern int   VideoFXManager_FadeIn(struct VideoFXManager *self, s32 ms, int smooth);   /* 0x001d3eb0 */
extern int   VideoFXManager_IsFaded(struct VideoFXManager *self);                      /* 0x001d3f30 */





/* ---- the event kinds ---- */

/* QuadzillaRaceEvent (QuadzillaRaceEvent.cpp; vtables 0x456380, 0x4563f4;
   0x1d0 B): the races' (nationals, enduros) - the local players' profile
   records and the hall of fame checked, a championship's points */
typedef struct QuadzillaRaceEvent {
    QuadzillaEvent base;            /* +0x000 */
    s32        *points;             /* +0x1c0 [5] a racer's championship points (by place) */
    s32         field_1c4;          /* +0x1c4 */
    s32         field_1c8;          /* +0x1c8 */
    u8          pad1cc[4];
} QuadzillaRaceEvent;

#define QUADZILLARACEEVENT_VTABLE  (QuadzillaRaceEvent_vtable)
#define QUADZILLARACEEVENT_VTABLE2 (QuadzillaRaceEvent_vtable_30)

QuadzillaRaceEvent *QuadzillaRaceEvent_ctor(QuadzillaRaceEvent *self, int active); /* 0x001f12d0 */
QuadzillaRaceEvent *QuadzillaRaceEvent_dtor(QuadzillaRaceEvent *self, short flag); /* 0x001f1390 */
GameObject *QuadzillaRaceEvent_Initialize(QuadzillaRaceEvent *self);            /* 0x001f1420 */
int   QuadzillaRaceEvent_Tick(QuadzillaRaceEvent *self, float dt);              /* 0x001f1540 */
void  QuadzillaRaceEvent_Activate(QuadzillaRaceEvent *self);                    /* 0x001f1560 */
void  QuadzillaRaceEvent_Deactivate(QuadzillaRaceEvent *self);                  /* 0x001f15c0 */
void  QuadzillaRaceEvent_SavePoints(QuadzillaRaceEvent *self);                  /* 0x001f1630 */
void  QuadzillaRaceEvent_Exit(QuadzillaRaceEvent *self, s32 how);               /* 0x001f16c0 */
int   QuadzillaRaceEvent_ShowPopup(QuadzillaRaceEvent *self);                   /* 0x001f1740 */
void  QuadzillaRaceEvent_Quit(QuadzillaRaceEvent *self);                        /* 0x001f1980 */
void  QuadzillaRaceEvent_End(QuadzillaRaceEvent *self);                         /* 0x001f1990 */
s32   QuadzillaRaceEvent_PositionPoints(QuadzillaRaceEvent *self, s32 position); /* 0x001f1db0 */
int   QuadzillaRaceEvent_Restart(QuadzillaRaceEvent *self);                     /* 0x001f1e00 */
int   QuadzillaRaceEvent_OnFinish(QuadzillaRaceEvent *self, struct RaceStatus *status,
                                  void *rec);                                   /* 0x001f1e30 */
int   QuadzillaRaceEvent_OnStuntsEnd(QuadzillaRaceEvent *self, float multiplier, void *rec,
                                     s32 landed);                               /* 0x001f22a0 */
int   QuadzillaRaceEvent_OnLap(QuadzillaRaceEvent *self, struct RaceStatus *status,
                               void *rec);                                      /* 0x001f24b0 */
int   QuadzillaRaceEvent_OnAirTime(QuadzillaRaceEvent *self, struct RaceStatus *status,
                                   void *rec);                                  /* 0x001f2610 */
void  QuadzillaRaceEvent_LoadRecords(QuadzillaRaceEvent *self);                 /* 0x001f2760 */
void  QuadzillaRaceEvent_CloseMenus(QuadzillaRaceEvent *self);                  /* 0x001f2870 */

/* ---- the nationals (QuadzillaEventNational.cpp) ---- */

/* a funnel block's section ("FunnelBlockUp", "FunnelBlockDown"; 0xf0 B) */
typedef struct FunnelBlockInfo {
    Vec4        triggerPos;         /* +0x00 "TriggerPosition" */
    Vec4        triggerLook;        /* +0x10 "TriggerLook" (z) */
    float       triggerWidth;       /* +0x20 "TriggerWidth" (10) */
    float       triggerHeight;      /* +0x24 "TriggerHeight" (10) */
    u8          pad28[8];
    Vec4        moveDir;            /* +0x30 "MoveDirection" (y) */
    Vec4        objectPos;          /* +0x40 "MoveObjectPosition" */
    Vec4        objectLook;         /* +0x50 "MoveObjectLook" (z) */
    float       moveDistance;       /* +0x60 "MoveDistance" (5) */
    float       moveRate;           /* +0x64 "MoveRate" (5) */
    char        object[0x80];       /* +0x68 "MoveObject" ("NONE") */
    s32         soundMaterial;      /* +0xe8 "SoundMaterialID" */
    u8          padec[4];
} FunnelBlockInfo;

/* "TripleLightZone<n>" (0xb0 B) */
typedef struct TripleLightZoneInfo {
    Vec4        center;             /* +0x00 "BoxCenter" */
    Vec4        look;               /* +0x10 "LookVector" */
    float       length;             /* +0x20 "Length" (200) */
    float       width;              /* +0x24 "Width" (100) */
    char        slt[0x80];          /* +0x28 "SLTName": the lights' model */
    u8          pada8[8];
} TripleLightZoneInfo;

/* "IndicatorTrigger<n>" (0xb0 B) */
typedef struct LeaderIndicatorInfo {
    Vec4        pos;                /* +0x00 "TriggerPosition" */
    Vec4        look;               /* +0x10 "TriggerLook" (z) */
    float       width;              /* +0x20 "TriggerWidth" (10) */
    float       height;             /* +0x24 "TriggerHeight" (10) */
    char        slt[0x80];          /* +0x28 "SLTName": the indicator's model */
    u8          pada8[8];
} LeaderIndicatorInfo;

/* "FireworkTrigger<t>Emitter<n>" (0xc B) */
typedef struct FireworkEmitter {
    s32         group;              /* +0x0 "GroupNumber" */
    s32         emitter;            /* +0x4 "EmitterNumber" (past the scene's, from 1) */
    s32         instance;           /* +0x8 "InstanceNumber" (from 1) */
} FireworkEmitter;

/* "FireworkTrigger<n>" (0x50 B) */
typedef struct FireworkTriggerInfo {
    Vec4        pos;                /* +0x00 "TriggerPosition" */
    Vec4        look;               /* +0x10 "TriggerLook" (z) */
    float       width;              /* +0x20 "TriggerWidth" (10) */
    float       height;             /* +0x24 "TriggerHeight" (10) */
    float       groupDelay;         /* +0x28 "TimeBetweenGroups" (0.5) */
    s32         emitterCount;       /* +0x2c "NumberOfEmitters" */
    s32         groups;             /* +0x30 "TotalGroups" */
    s32         onLap;              /* +0x34 "TriggerOnLap" (at most the last) */
    s32         everyLap;           /* +0x38 "TriggerEveryLap" */
    s32         orderMatters;       /* +0x3c "RaceOrderMatters": all only for the leader */
    s32         noAI;               /* +0x40 "DontTriggerForAI" */
    FireworkEmitter *emitters;      /* +0x44 [emitterCount] */
    u8          pad48[8];
} FireworkTriggerInfo;

/* "PreRaceFireworkEmitter<n>" (8 B) */
typedef struct PreRaceFirework {
    s32         emitter;            /* +0x0 "EmitterNumber" (past the scene's) */
    s32         instance;           /* +0x4 "InstanceNumber" */
} PreRaceFirework;

/* "DropGate" (0xd0 B) */
typedef struct DropGateInfo {
    Vec4        pos;                /* +0x00 "Position" */
    Vec4        look;               /* +0x10 "LookVector" (z) */
    Vec4        up;                 /* +0x20 "UpVector" (y) */
    Vec4        axis;               /* +0x30 "RotationAxisLocal" (x) */
    float       angle;              /* +0x40 "RotationAngleDegrees" (45) */
    float       duration;           /* +0x44 "RotationRateInSeconds" (1) */
    char        slt[0x80];          /* +0x48 "SLTName" */
    u8          padc8[8];
} DropGateInfo;

/* DropGateAction (vtable 0x457db0 : GameObject, 0x60 B): the start's gate
   turned down */
typedef struct DropGateAction {
    GameObject  base;               /* +0x00 */
    struct SoultreeNode *model;     /* +0x30 */
    u8          pad34[0xc];
    Vec4        axis;               /* +0x40 (x) */
    float       angle;              /* +0x50 radians (pi/4) */
    float       duration;           /* +0x54 seconds (2) */
    s32         field_58;           /* +0x58 */
    float       turned;             /* +0x5c so far */
} DropGateAction;

/* TripleZoneLightController (vtable 0x457d30 : GameObject, 0x80 B): a
   zone's lights lit while a player's quad is in its box */
typedef struct TripleZoneLightController {
    GameObject  base;               /* +0x00 */
    struct QuadzillaRacers *racers; /* +0x30 */
    u8          pad34[0xc];
    Vec4        center;             /* +0x40 */
    Vec4        dir;                /* +0x50 the look, normalized */
    Vec4        side;               /* +0x60 up x dir */
    float       halfLength;         /* +0x70 */
    float       halfWidth;          /* +0x74 */
    s32         occupied;           /* +0x78 */
    u8          pad7c[4];
} TripleZoneLightController;

/* FireworkController (vtable 0x457cb0 : GameObject, 0x48 B): a firework
   trigger's emitter groups fired one after the other */
typedef struct FireworkController {
    GameObject  base;               /* +0x00 */
    ToyList    *emitters;           /* +0x30 the scene's ParticleEmitters */
    FireworkTriggerInfo *info;      /* +0x34 */
    float       timer;              /* +0x38 to the next group */
    s32         first;              /* +0x3c */
    s32         group;              /* +0x40 the next (-1: idle) */
    s32         last;               /* +0x44 */
} FireworkController;

/* NationalRaceObjectMover (vtable 0x457c30 : GameObject, 0x70 B): a model
   and its collision moved along a direction (the funnel blocks raised) */
typedef struct NationalRaceObjectMover {
    GameObject  base;               /* +0x00 */
    struct SoultreeNode *model;     /* +0x30 */
    CollisionObject *coll;          /* +0x34 */
    u8          pad38[8];
    Vec4        dir;                /* +0x40 (y) */
    Vec4        start;              /* +0x50 */
    float       moved;              /* +0x60 */
    float       distance;           /* +0x64 (5) */
    float       rate;               /* +0x68 a second (1) */
    u8          pad6c[4];
} NationalRaceObjectMover;

/* NationalRaceEvent (vtables 0x457a70, 0x457ae4; 0x230 B) */
typedef struct NationalRaceEvent {
    QuadzillaRaceEvent base;        /* +0x000 */
    FunnelBlockInfo *funnelUp;      /* +0x1d0 until built */
    FunnelBlockInfo *funnelDown;    /* +0x1d4 */
    NationalRaceObjectMover *upMover; /* +0x1d8 */
    NationalRaceObjectMover *downMover; /* +0x1dc */
    s32         indicatorCount;     /* +0x1e0 "NumberOfIndicators" */
    LeaderIndicatorInfo **indicatorInfos; /* +0x1e4 until built */
    IndicatorEnabler **indicators;  /* +0x1e8 */
    s32         fireworkCount;      /* +0x1ec "NumberOfTriggers" */
    FireworkTriggerInfo **fireworkInfos; /* +0x1f0 */
    FireworkController **fireworks; /* +0x1f4 */
    s32         preRaceCount;       /* +0x1f8 "NumberOfEmitters" */
    PreRaceFirework **preRaceInfos; /* +0x1fc until built */
    ParticleGroupController *preRaceFireworks; /* +0x200 on until the countdown */
    void       *upTrigger;          /* +0x204 RaceStatus triggers */
    void       *downTrigger;        /* +0x208 */
    void      **indicatorTriggers;  /* +0x20c */
    void      **fireworkTriggers;   /* +0x210 */
    s32         zoneCount;          /* +0x214 "NumberOfTripleLightZones" */
    TripleLightZoneInfo **zoneInfos; /* +0x218 until built */
    DropGateInfo *gateInfo;         /* +0x21c until built */
    DropGateAction *gate;           /* +0x220 */
    void       *gateSound;          /* +0x224 "gate.vag" */
    u8          pad228[8];
} NationalRaceEvent;

#define NATIONALRACEEVENT_VTABLE   (NationalRaceEvent_vtable)
#define NATIONALRACEEVENT_VTABLE2  (NationalRaceEvent_vtable_30)

int   TripleZoneLight_AnimCallback(void *arg, struct ShaderAnim *anim);       /* 0x00221190 */
DropGateAction *DropGateAction_ctor(DropGateAction *self, int active);          /* 0x00221200 */
DropGateAction *DropGateAction_dtor(DropGateAction *self, short flag);          /* 0x00221270 */
DropGateAction *DropGateAction_Init(DropGateAction *self, float angle, float duration,
                                    struct SoultreeNode *model, const Vec4 *axis); /* 0x002212d0 */
int   DropGateAction_Tick(DropGateAction *self, float dt);                      /* 0x002212f0 */
void  DropGateAction_Reset(DropGateAction *self);                               /* 0x00221370 */
TripleZoneLightController *TripleZoneLightController_ctor(TripleZoneLightController *self,
                                                          int active);          /* 0x002213b0 */
TripleZoneLightController *TripleZoneLightController_dtor(TripleZoneLightController *self,
                                                          short flag);          /* 0x00221410 */
TripleZoneLightController *TripleZoneLightController_Init(float width, float length,
                                                          TripleZoneLightController *self,
                                                          struct QuadzillaRacers *racers,
                                                          const Vec4 *center,
                                                          const Vec4 *look);    /* 0x00221470 */
int   TripleZoneLightController_Tick(TripleZoneLightController *self, float dt); /* 0x002214f0 */
FireworkController *FireworkController_ctor(FireworkController *self, int active); /* 0x00221670 */
FireworkController *FireworkController_dtor(FireworkController *self, short flag); /* 0x002216c0 */
FireworkController *FireworkController_Init(FireworkController *self, FireworkTriggerInfo *info,
                                            ToyList *emitters);                 /* 0x00221720 */
int   FireworkController_Tick(FireworkController *self, float dt);              /* 0x00221730 */
void  FireworkController_Fire(FireworkController *self, s32 first, s32 last);   /* 0x002217f0 */
void  FireworkController_StartGroup(FireworkController *self, s32 group);       /* 0x00221840 */
void  FireworkController_StopGroup(FireworkController *self, s32 group);        /* 0x00221930 */
NationalRaceObjectMover *NationalRaceObjectMover_ctor(NationalRaceObjectMover *self,
                                                      int active);              /* 0x00221a10 */
NationalRaceObjectMover *NationalRaceObjectMover_dtor(NationalRaceObjectMover *self,
                                                      short flag);              /* 0x00221a90 */
NationalRaceObjectMover *NationalRaceObjectMover_Init(float distance, float rate,
                                                      NationalRaceObjectMover *self,
                                                      struct SoultreeNode *model,
                                                      CollisionObject *coll,
                                                      const Vec4 *dir);         /* 0x00221af0 */
int   NationalRaceObjectMover_Tick(NationalRaceObjectMover *self, float dt);    /* 0x00221b40 */
void  NationalRaceObjectMover_Reset(NationalRaceObjectMover *self);             /* 0x00221c60 */
NationalRaceEvent *NationalRaceEvent_ctor(NationalRaceEvent *self, int active); /* 0x00221cb0 */
NationalRaceEvent *NationalRaceEvent_dtor(NationalRaceEvent *self, short flag); /* 0x00221d50 */
GameObject *NationalRaceEvent_Initialize(NationalRaceEvent *self);              /* 0x00222050 */
int   NationalRaceEvent_ReadTrackInfo(NationalRaceEvent *self, ParameterBlock *pb); /* 0x002220f0 */
int   NationalRaceEvent_ReadEventInfo(NationalRaceEvent *self, ParameterBlock *pb); /* 0x00222130 */
int   NationalRaceEvent_ReadInfo(NationalRaceEvent *self, ParameterBlock *pb);  /* 0x00222170 */
int   NationalRaceEvent_Build(NationalRaceEvent *self);                         /* 0x00222cd0 */
int   NationalRaceEvent_Restart(NationalRaceEvent *self);                       /* 0x00223a60 */
int   NationalRaceEvent_Tick(NationalRaceEvent *self, float dt);                /* 0x00223b70 */
int   NationalRaceEvent_OnCountdown(NationalRaceEvent *self, float total, float elapsed, float arg3); /* 0x00223b80 */
int   NationalRaceEvent_OnRaceStart(NationalRaceEvent *self, struct RaceStatus *status);                /* 0x00223bf0 */
int   NationalRaceEvent_OnTrigger(NationalRaceEvent *self, struct RaceStatus *status, void *rec,
                                  void *trigger);                               /* 0x00223c60 */
int   NationalRaceEvent_OnStunt(NationalRaceEvent *self, void *rec);            /* 0x00223ec0 */
int   NationalRaceEvent_OnFinish(NationalRaceEvent *self, struct RaceStatus *status,
                                 void *rec);                                    /* 0x00223ed0 */

/* ---- the training (QuadzillaEventTraining.cpp) ---- */

#define TRAIN_PHASE_INTRO       0       /* the instructor's welcome, the flyover */
#define TRAIN_PHASE_LESSONS     1
#define TRAIN_PHASE_ENDING      2
#define TRAIN_PHASE_DONE        3       /* the end menu up */
#define TRAIN_LESSON_BRIEF      0       /* told and shown on the jumbotron */
#define TRAIN_LESSON_RUN        1       /* the player's try */
#define TRAIN_LESSON_PASSED     2
#define TRAIN_LESSON_FAILED     3
#define TRAIN_TALK_IDLE         0       /* the instructor's lines to start */
#define TRAIN_TALKING           1
#define TRAIN_TALK_DONE         2

/* TrainingRaceEvent (vtables 0x457e30, 0x457ea4; 0x440 B) */
typedef struct TrainingRaceEvent {
    QuadzillaEvent base;            /* +0x000 */
    s32         steps[4];           /* +0x1c0 a lesson's progress (the steering's marker) */
    s32         lessonState;        /* +0x1d0 TRAIN_LESSON_* */
    s32         lesson;             /* +0x1d4 0 .. 5 */
    s32         phase;              /* +0x1d8 TRAIN_PHASE_* */
    struct QuadzillaVehicle *quad;  /* +0x1dc the player's */
    float       resultWait;         /* +0x1e0 after a result (1 s) */
    s32         lessonFlag;         /* +0x1e4 the jump's nose down / the preload used */
    s32         airborne;           /* +0x1e8 the quad left the ground once */
    s32         started;            /* +0x1ec the lesson's start marker reached */
    s32         jumboMain;          /* +0x1f0 the jumbotron's camera is the main view */
    s32         demo;               /* +0x1f4 the demonstration: 0 none, 1 playing, 2 over */
    s32         talk;               /* +0x1f8 TRAIN_TALK* */
    float       nagTime;            /* +0x1fc to the next "too long" (24 s) */
    s32         fading;             /* +0x200 no keys */
    s32         prize;              /* +0x204 the first ending's prize won */
    float       demoTime;           /* +0x208 */
    s32         flyoverDone;        /* +0x20c */
    float       camPitch;           /* +0x210 the chase camera's, kept */
    float       camYaw;             /* +0x214 */
    void       *preloadA;           /* +0x218 "Training\preloada.vag" */
    void       *preloadB;           /* +0x21c "Training\preloadb.vag" */
    float       reverseTime;        /* +0x220 the wrong way */
    s32         grounded;           /* +0x224 (1) */
    s32         field_228;          /* +0x228 */
    s32         stuntLanded;        /* +0x22c */
    s32         stuntCrashed;       /* +0x230 */
    u8          pad234[0xc];
    Vec4        takeoff;            /* +0x240 where the quad left the ground */
    struct ProjectedScreen *jumbotron; /* +0x250 its four panes */
    struct PSXCamera *jumboCamera;  /* +0x254 256 x 192 */
    u8          pad258[8];
    Vec4        jumboTarget;        /* +0x260 the course */
    void       *arrows[2];          /* +0x270 MarkerLights ("arrow.slt") */
    ContainerList briefing[6];      /* +0x278 a lesson's "Jumbo<n>" lines */
    ContainerList chase[6];         /* +0x2f0 its "Chase<n>" */
    ContainerList special[6];       /* +0x368 its "Special<n>": its failures */
    ContainerList success;          /* +0x3e0 "Success<n>" */
    ContainerList tooLong;          /* +0x3f4 "TooLong<n>" */
    ContainerList wreck;            /* +0x408 "Wreck<n>" */
    s32         introLine;          /* +0x41c "Intro" */
    s32         introPrizeLine;     /* +0x420 "IntroPrize" */
    s32         firstEnding;        /* +0x424 "FirstEnding" */
    s32         restEnding;         /* +0x428 "RestEnding" */
    s32         finalSuccess;       /* +0x42c "FinalSuccess" */
    struct PSXDialogue *dialogue;   /* +0x430 the instructor */
    s32         savedVolume;        /* +0x434 the profile's sound volume */
    u8          pad438[8];
} TrainingRaceEvent;

#define TRAININGRACEEVENT_VTABLE   (TrainingRaceEvent_vtable)
#define TRAININGRACEEVENT_VTABLE2  (TrainingRaceEvent_vtable_30)

void  TrainingRaceEvent_OnDialogueCue(s32 line, s32 cue);                       /* 0x00223f80 */
TrainingRaceEvent *TrainingRaceEvent_ctor(TrainingRaceEvent *self, int active); /* 0x00224450 */
TrainingRaceEvent *TrainingRaceEvent_dtor(TrainingRaceEvent *self, short flag); /* 0x00224700 */
void  TrainingRaceEvent_ResetLesson(TrainingRaceEvent *self);                   /* 0x00224860 */
GameObject *TrainingRaceEvent_Initialize(TrainingRaceEvent *self);              /* 0x00224a80 */
void *MarkerLights_dtor(void *self, short flag);                                /* 0x002250e0 */
void  TrainingRaceEvent_Exit(TrainingRaceEvent *self, s32 how);                 /* 0x00225150 */
int   TrainingRaceEvent_KeyDown(TrainingRaceEvent *self, struct ControlEvent *ev, s32 a2); /* 0x00225200 */
void  TrainingRaceEvent_SetLayout(TrainingRaceEvent *self, s32 view);           /* 0x002253a0 */
int   TrainingRaceEvent_RenderPre3D(TrainingRaceEvent *self);                   /* 0x002253f0 */
void  TrainingRaceEvent_ShowJumbotron(TrainingRaceEvent *self);                 /* 0x002255c0 */
void  TrainingRaceEvent_HideJumbotron(TrainingRaceEvent *self);                 /* 0x00225720 */
int   TrainingRaceEvent_Start(TrainingRaceEvent *self);                         /* 0x00225860 */
int   TrainingRaceEvent_Tick(TrainingRaceEvent *self, float dt);                /* 0x00225980 */
int   TrainingRaceEvent_Restart(TrainingRaceEvent *self);                       /* 0x00226d60 */
void  TrainingRaceEvent_NextLesson(TrainingRaceEvent *self);                    /* 0x00226f30 */
int   TrainingRaceEvent_AtMarker(TrainingRaceEvent *self, s32 m);               /* 0x00227140 */
int   TrainingRaceEvent_AtGoal(TrainingRaceEvent *self);                        /* 0x00227250 */
void  TrainingRaceEvent_EndLesson(TrainingRaceEvent *self, int passed);         /* 0x002273a0 */
void  TrainingRaceEvent_SetCameraInput(TrainingRaceEvent *self, s32 disabled, s32 reset); /* 0x00227480 */
int   TrainingRaceEvent_OnStuntsEnd(TrainingRaceEvent *self, float multiplier, void *rec,
                                    s32 landed);                                /* 0x00227520 */
s32   TrainingRaceEvent_ArrowMarker(TrainingRaceEvent *self, u32 lesson);       /* 0x00227540 */
void  TrainingRaceEvent_LoadDialogue(TrainingRaceEvent *self);                  /* 0x002275a0 */
int   TrainingRaceEvent_OnAirTime(TrainingRaceEvent *self, struct RaceStatus *status, void *rec); /* 0x00227ae0 */
int   TrainingRaceEvent_ShowPopup(TrainingRaceEvent *self);                     /* 0x00227af0 */

/* ---- the user's enduros (QuadzillaEventEnduro.cpp) ---- */

/* a course's gate (0x18 B) */
typedef struct Waypoint {
    void       *trigger;            /* +0x00 its RaceStatus gate (TRIGGER_POS, TRIGGER_DIR) */
    RenderableObject *model;        /* +0x04 "<track>endwgate.slt" (the last "endfgate") */
    CollisionObject *coll;          /* +0x08 */
    float       turn;               /* +0x0c to the next gate, in its own terms (radians) */
    struct Waypoint *prev;          /* +0x10 the one added before */
    struct Waypoint *next;          /* +0x14 along the course */
} Waypoint;

/* EnduroRaceEvent (vtables 0x457ff0, 0x458064; 0x2b0 B) */
typedef struct EnduroRaceEvent {
    QuadzillaRaceEvent base;        /* +0x000 */
    u8          pad1d0[4];
    s32         waypointCount;      /* +0x1d4 */
    Waypoint   *waypoints;          /* +0x1d8 the course */
    Waypoint   *lastAdded;          /* +0x1dc (prev links them) */
    Waypoint  **tail;               /* +0x1e0 the last's next */
    RenderableObject **gateModels;  /* +0x1e4 [49] the editor's pool */
    CollisionObject **gateColls;    /* +0x1e8 [49] */
    ContainerList freeGates;        /* +0x1ec the pool's free (int) */
    s32         field_200;          /* +0x200 */
    s32         saved;              /* +0x204 the course saved (no card) */
    char        name[0x20];         /* +0x208 a model's file */
    s32         hudSwap;            /* +0x228 (1) the editor's help shown */
    s32         field_22c;          /* +0x22c */
    struct PSXCamera *editCamera;   /* +0x230 the editor's, from above */
    u8          pad234[0xc];
    Vec4        editPos;            /* +0x240 the cursor */
    s32         field_250;          /* +0x250 the fog's end */
    RenderableObject *cursor;       /* +0x254 "wp_arrow.slt" */
    RenderableObject *startGate;    /* +0x258 the arrows' parts found on it */
    RenderableObject *finishGate;   /* +0x25c "<track>endfgate.slt" */
    CollisionObject *finishColl;    /* +0x260 */
    s32         editing;            /* +0x264 the waypoint editor (the settings') */
    s32         frontPart;          /* +0x268 the gate's "frontarrow" part (-1) */
    s32         backPart;           /* +0x26c "backarrow" (-1) */
    u32         frontData;          /* +0x270 their materials' data */
    u32         backData;           /* +0x274 */
    s32         frontArrow;         /* +0x278 their materials */
    s32         backArrow;          /* +0x27c */
    s32         arrows[9];          /* +0x280 "arrow1" .. "arrow4", "arrow5r", "arrow5l",
                                       "arrow6" .. "arrow8" */
    s32         editState;          /* +0x2a4 the editor's */
    void       *music;              /* +0x2a8 "Music\waytune1.vag" */
    s32         field_2ac;          /* +0x2ac */
} EnduroRaceEvent;

#define ENDURORACEEVENT_VTABLE     (EnduroRaceEvent_vtable)
#define ENDURORACEEVENT_VTABLE2    (EnduroRaceEvent_vtable_30)

EnduroRaceEvent *EnduroRaceEvent_ctor(EnduroRaceEvent *self, int active);       /* 0x00227ba0 */
EnduroRaceEvent *EnduroRaceEvent_dtor(EnduroRaceEvent *self, short flag);       /* 0x00227cc0 */
GameObject *EnduroRaceEvent_Initialize(EnduroRaceEvent *self);                  /* 0x00228250 */
int   EnduroRaceEvent_PrepareGeom(EnduroRaceEvent *self);                       /* 0x00228ea0 */
int   EnduroRaceEvent_Begin(EnduroRaceEvent *self);                             /* 0x00228f90 */
void  EnduroRaceEvent_EnterEditor(EnduroRaceEvent *self);                       /* 0x00228fc0 */
void  EnduroRaceEvent_LeaveEditor(EnduroRaceEvent *self);                       /* 0x00229140 */
int   EnduroRaceEvent_NearWaypoint(EnduroRaceEvent *self, const float *pos,
                                   RenderableObject *skip);                     /* 0x00229290 */
int   EnduroRaceEvent_GateRays(EnduroRaceEvent *self, float unused, float height,
                               const Vec4 *pos, const Vec4 *look, const Vec4 *side,
                               void *skip);                                     /* 0x00229310 */
int   EnduroRaceEvent_Tick(EnduroRaceEvent *self, float dt);                    /* 0x002295e0 */
s32   EnduroRaceEvent_FindPart(EnduroRaceEvent *self, RenderableObject *model, s32 id); /* 0x00229620 */
int   EnduroRaceEvent_SetArrows(EnduroRaceEvent *self, Waypoint *w);            /* 0x00229670 */
int   EnduroRaceEvent_FindArrowParts(EnduroRaceEvent *self, RenderableObject *model); /* 0x00229cb0 */
int   EnduroRaceEvent_UpdateArrows(EnduroRaceEvent *self);                      /* 0x00229e90 */
int   EnduroRaceEvent_SetFinish(EnduroRaceEvent *self);                         /* 0x00229f80 */
s32   EnduroRaceEvent_SaveCourse(EnduroRaceEvent *self, s32 cardPort, s32 arg);   /* 0x0022a240 (the last two unused) */
int   EnduroRaceEvent_BuildCourse(EnduroRaceEvent *self);                       /* 0x0022a340 */
int   EnduroRaceEvent_KeyDown(EnduroRaceEvent *self, struct ControlEvent *ev, s32 a2); /* 0x0022a8e0 */
int   EnduroRaceEvent_Restart(EnduroRaceEvent *self);                           /* 0x0022a9b0 */
int   EnduroRaceEvent_EditorTick(EnduroRaceEvent *self, float dt);              /* 0x0022a9c0 */
int   EnduroRaceEvent_ShowMenu(EnduroRaceEvent *self, s32 show, s32 player, GameObject *menu,
                               s32 arg);                                        /* 0x0022e850 */
void  EnduroRaceEvent_Exit(EnduroRaceEvent *self, s32 how);                     /* 0x0022e910 */
void  EnduroRaceEvent_UpdateSaveItem(EnduroRaceEvent *self);                    /* 0x0022e980 */

/* a king of the hill's hill (0x20 B) */
typedef struct KingHill {
    s32         owner;              /* +0x00 the racer holding it (-1) */
    float       points;             /* +0x04 the best stunt jumped off it */
    SoultreeNode *model;            /* +0x08 its flag, in the holder's color */
    u8          padc[4];
    Vec4        pos;                /* +0x10 12 above its trigger's ground: the marker's */
} KingHill;

/* KingOfTheHillEvent (QuadzillaEventHillKing.cpp; vtables 0x4578b0,
   0x457924; 0x250 B): the racers hold the hills ("Hill..." triggers) with
   the best stunt jumped off them; a racer scores the hills it holds */
typedef struct KingOfTheHillEvent {
    QuadzillaEvent base;            /* +0x000 */
    s32         hillCount;          /* +0x1c0 "KingOfTheHill"'s "NumberOfHills" */
    s32         scoresChanged;      /* +0x1c4 the score overlays and radars to refresh */
    s32         hillsChanged;       /* +0x1c8 the markers to recolor */
    KingHill   *hills;              /* +0x1cc [hillCount] */
    s32         scores[4];          /* +0x1d0 the hills a racer holds */
    s32        *order;              /* +0x1e0 [players] the racers by score */
    s32         launchHill[4];      /* +0x1e4 the hill a racer jumped off (from 1; -1
                                       standing on one, -2 none) */
    SoultreeNode *launchModel[4];   /* +0x1f4 that hill's flag */
    u8          pad204[0xc];
    Vec4        colors[4];          /* +0x210 a racer's: red, blue, green, yellow */
} KingOfTheHillEvent;

#define KINGOFTHEHILL_VTABLE    (KingOfTheHillEvent_vtable)
#define KINGOFTHEHILL_VTABLE2   (KingOfTheHillEvent_vtable_30)

void  HillKing_HillAction(CollisionObject *other, TriggerObject *trigger, void *data,
                          int entering);                                        /* 0x00220150 */
KingOfTheHillEvent *KingOfTheHillEvent_ctor(KingOfTheHillEvent *self, int active); /* 0x00220220 */
KingOfTheHillEvent *KingOfTheHillEvent_dtor(KingOfTheHillEvent *self, short flag); /* 0x00220330 */
GameObject *KingOfTheHillEvent_Initialize(KingOfTheHillEvent *self);            /* 0x002203d0 */
int   KingOfTheHillEvent_ReadEventInfo(KingOfTheHillEvent *self, ParameterBlock *pb); /* 0x00220640 */
int   KingOfTheHillEvent_Tick(KingOfTheHillEvent *self, float dt);              /* 0x00220750 */
int   KingOfTheHillEvent_PrepareGeom(KingOfTheHillEvent *self);                 /* 0x002207e0 */
int   KingOfTheHillEvent_RenderPre3D(KingOfTheHillEvent *self);                 /* 0x00220a10 */
void  KingOfTheHillEvent_Claim(KingOfTheHillEvent *self, float points, s32 racer); /* 0x00220b50 */
int   KingOfTheHillEvent_Restart(KingOfTheHillEvent *self);                     /* 0x00220d10 */
void  KingOfTheHillEvent_Rank(KingOfTheHillEvent *self);                        /* 0x00220e70 */
int   KingOfTheHillEvent_OnStuntsEnd(KingOfTheHillEvent *self, float multiplier, void *rec,
                                     s32 landed);                               /* 0x00221020 */
int   KingOfTheHillEvent_OnRaceOver(KingOfTheHillEvent *self);                  /* 0x002210e0 */
void  KingOfTheHillEvent_Scored(KingOfTheHillEvent *self, void *rec);           /* 0x00221130 */
int   KingOfTheHillEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                          void *rec, s32 landed);               /* 0x00221170 */
int   KingOfTheHillEvent_OnRaceOverThunk(RaceStatusEventInterface *iface);      /* 0x00221180 */

/* ---- tag (QuadzillaEventTag.cpp) ---- */

/* TagBall (vtable 0x459280 : PhysicsObject, 0x1b0 B): the ball
   ("tagball.psg") */
typedef struct TagBall {
    PhysicsObject base;             /* +0x000 */
    s32         held;               /* +0x1a0 on the carrier's rack (else loose) */
    float       wetTime;            /* +0x1a4 in the water: 2.5 s loses it (held), 5 s puts
                                       it back on land */
    u8          pad1a8[8];
} TagBall;

/* a racer's time with the ball (0x10 B) */
typedef struct TagStats {
    float       hold;               /* +0x0 this hold's */
    float       total;              /* +0x4 */
    float       best;               /* +0x8 the longest hold */
    float       scored;             /* +0xc the points given for it (250 a whole second) */
} TagStats;

/* TagEvent (vtables 0x459300, 0x459374; 0x240 B): the racers chase a
   ball; the one with it ("it") scores 250 points a second; touching the
   carrier (or the ball) takes it, the carrier safe for 2 s and its last
   holder for 0.5 s after a drop */
typedef struct TagEvent {
    QuadzillaEvent base;            /* +0x000 */
    TagBall    *ball;               /* +0x1c0 */
    struct QuadzillaVehicle *carrier; /* +0x1c4 the racer with the ball (NULL: loose) */
    s32         it;                 /* +0x1c8 its index (kept after a drop) */
    TagStats    stats[4];           /* +0x1cc */
    float       ballBack;           /* +0x20c the ball on the carrier: along its heading
                                       (-0.5; -0.7 once picked up) */
    float       ballUp;             /* +0x210 up (2.5) */
    u32         lastChange;         /* +0x214 ms, the ball last dropped */
    s32        *order;              /* +0x218 [players] the racers by points */
    u8          pad21c[4];
    Vec4        ballStart;          /* +0x220 the racers' mean place at the start (where a
                                       lost ball comes back) */
    void       *beep;               /* +0x230 "tagBeep.vag" (a pick-up) */
    u8          pad234[0xc];
} TagEvent;

#define TAGEVENT_VTABLE         (TagEvent_vtable)
#define TAGEVENT_VTABLE2        (TagEvent_vtable_30)
#define TAGBALL_VTABLE          (TagBall_vtable)

TagEvent *TagEvent_ctor(TagEvent *self, int active);                            /* 0x00244ac0 */
TagEvent *TagEvent_dtor(TagEvent *self, short flag);                            /* 0x00244c70 */
GameObject *TagEvent_Initialize(TagEvent *self);                                /* 0x00244d20 */
int   TagEvent_Tick(TagEvent *self, float dt);                                  /* 0x00244ef0 */
int   TagEvent_PrepareGeom(TagEvent *self);                                     /* 0x00245970 */
int   TagEvent_Start(TagEvent *self);                                           /* 0x00245a10 */
void  TagEvent_PlaceBall(TagEvent *self, const Vec4 *ball);                     /* 0x00245e10 */
void  TagEvent_DropBall(TagEvent *self, s32 announce, const char *message);     /* 0x00246000 */
void  TagEvent_GiveBall(TagEvent *self, struct QuadzillaVehicle *quad, s32 i);  /* 0x00246310 */
void  TagEvent_RespawnBall(TagEvent *self);                                     /* 0x00246500 */
int   TagEvent_LoadShadows(TagEvent *self);                                     /* 0x00246bf0 */
TagBall *TagBall_ctor(TagBall *self, int active);                               /* 0x00246c50 */
TagBall *TagBall_Create(TagBall *self, Vec4 pos, Vec4 axisA, Vec4 axisB,
                        void *detectArg, void *water, void *renderSpace,
                        void *collisionSpace);                                  /* 0x00246c90 */
int   TagBall_Tick(TagBall *self, float dt);                                    /* 0x00246da0 */
void  TagBall_ThrowBack(TagBall *self, QuadzillaScene *scene);                  /* 0x00246ec0 */
int   TagEvent_OnRaceOver(TagEvent *self);                                      /* 0x002470d0 */
int   TagEvent_Restart(TagEvent *self);                                         /* 0x00247130 */
void  TagEvent_Rank(TagEvent *self);                                            /* 0x00247160 */
int   TagEvent_Iface11(TagEvent *self, struct RaceStatus *status, void *rec);   /* 0x00247340 */
int   TagEvent_OnStuntsEnd(TagEvent *self, float multiplier, void *rec, s32 landed); /* 0x00247370 */
void  TagEvent_Scored(TagEvent *self, void *rec);                               /* 0x002474a0 */
TagBall *TagBall_dtor(TagBall *self, short flag);                               /* 0x002474e0 */
int   TagEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier, void *rec,
                                s32 landed);                                    /* 0x00247540 */
int   TagEvent_Iface11Thunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                            void *rec);                                         /* 0x00247550 */
int   TagEvent_OnRaceOverThunk(RaceStatusEventInterface *iface);                /* 0x00247560 */

/* ---- treasure hunt (TU QuadzillaEventTreasure.cpp) ---- */

/* a treasure (0xc B): a trigger of the scene and the toy shown on it */
typedef struct TreasureTarget {
    struct BasicTrigger *trigger;   /* +0x0 the "Trigger<n>" named */
    struct KeyFramedModel *toy;     /* +0x4 the keyframed toy its first action (a
                                       HideAnimation) names */
    s32         group;              /* +0x8 its "TreasureGroup<n>", from 0 */
} TreasureTarget;

/* TreasureEvent (vtables 0x45e4e0, 0x45e554; 0x230 B): the treasures are
   shown a group at a time; a racer driving through one finds it (a point);
   a group cleared, another not shown yet comes 6 s later, picked at
   random; the hunt ends when the treasures to find are found */
typedef struct TreasureEvent {
    QuadzillaEvent base;            /* +0x000 */
    s32         found[4];           /* +0x1c0 the treasures a racer found */
    s32         targetCount;        /* +0x1d0 "NumberOfTargets": to find */
    s32         remaining;          /* +0x1d4 not found yet */
    s32         groupLeft;          /* +0x1d8 the group's not found yet */
    s32         group;              /* +0x1dc the group shown */
    ContainerList groupsUsed;       /* +0x1e0 ContainerList<int>: the groups shown */
    s32         done;               /* +0x1f4 "All Treasures Collected" shown */
    s32        *order;              /* +0x1f8 [players] the racers by treasures found */
    s32         groupCount;         /* +0x1fc "NumberOfGroups" (1) */
    ContainerList *groups;          /* +0x200 new[groupCount] ContainerList<TreasureTarget *>:
                                       the group's not found yet */
    ContainerList targets;          /* +0x204 ContainerList<TreasureTarget *>: all (owned) */
    s32         state;              /* +0x218 TREASURE_* */
    void       *sound;              /* +0x21c "iconhit.vag": a find */
    float       nextGroup;          /* +0x220 s before the next group (6), a group cleared */
    u8          pad224[0xc];
} TreasureEvent;

#define TREASURE_WAITING        0       /* the race not started */
#define TREASURE_HUNTING        1
#define TREASURE_OVER           2

#define TREASUREEVENT_VTABLE    (TreasureEvent_vtable)
#define TREASUREEVENT_VTABLE2   (TreasureEvent_vtable_30)

int   Treasure_CompareFound(const void *a, const void *b);                     /* 0x002d01c0 */
void  Treasure_Action(struct CollisionObject *other, struct TriggerObject *trigger, void *data,
                      int entering);                                            /* 0x002d0210 */
TreasureTarget *TreasureTarget_ctor(TreasureTarget *self);                      /* 0x002d02a0 */
TreasureTarget *TreasureTarget_dtor(TreasureTarget *self, short flag);          /* 0x002d02c0 */
TreasureEvent *TreasureEvent_ctor(TreasureEvent *self, int active);             /* 0x002d0310 */
ContainerList *ContainerList_Target_dtor(ContainerList *self, short flag);      /* 0x002d0410 */
TreasureEvent *TreasureEvent_dtor(TreasureEvent *self, short flag);             /* 0x002d0470 */
GameObject *TreasureEvent_Initialize(TreasureEvent *self);                      /* 0x002d0590 */
void  TreasureEvent_MakeGroups(TreasureEvent *self);                            /* 0x002d06a0 */
int   TreasureEvent_ReadEventInfo(TreasureEvent *self, ParameterBlock *pb);     /* 0x002d0750 */
int   TreasureEvent_Tick(TreasureEvent *self, float dt);                        /* 0x002d0a20 */
void  TreasureEvent_Found(TreasureEvent *self, s32 racer, struct TriggerObject *trigger); /* 0x002d0d70 */
void  TreasureEvent_Rank(TreasureEvent *self);                                  /* 0x002d0f20 */
void  TreasureEvent_End(TreasureEvent *self);                                   /* 0x002d10d0 */
void  TreasureEvent_HideAll(TreasureEvent *self);                               /* 0x002d11e0 */
void  TreasureEvent_ShowGroup(TreasureEvent *self, s32 group);                  /* 0x002d1280 */
void  TreasureEvent_Regroup(TreasureEvent *self);                               /* 0x002d13a0 */
int   TreasureEvent_Restart(TreasureEvent *self);                               /* 0x002d1450 */
int   TreasureEvent_Reset(TreasureEvent *self);                                 /* 0x002d1550 */
int   TreasureEvent_OnRaceStart(TreasureEvent *self, struct RaceStatus *status);                        /* 0x002d15c0 */
int   TreasureEvent_OnRaceOver(TreasureEvent *self);                            /* 0x002d15d0 */
void  TreasureEvent_Scored(TreasureEvent *self, void *rec);                     /* 0x002d15f0 */
ContainerList *ContainerList_Target_ctor(ContainerList *self);                  /* 0x002d1630 */
int   ContainerList_Target_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002d1660 */
int   ContainerList_Target_Add(ContainerList *self, TreasureTarget *t);         /* 0x002d16e0 */
int   ContainerList_Target_Remove(ContainerList *self, s32 i);                  /* 0x002d1760 */
TreasureTarget *ContainerList_Target_Get(ContainerList *self, s32 i);           /* 0x002d17c0 (the
                                                                                   radar's too) */
void  ContainerList_Target_Clear(ContainerList *self);                          /* 0x002d17e0 */
int   ContainerList_Target_Grow(ContainerList *self, s32 capacity);             /* 0x002d1820 */
int   TreasureEvent_OnRaceStartThunk(RaceStatusEventInterface *iface, struct RaceStatus *status);        /* 0x002d18c0 */
int   TreasureEvent_OnRaceOverThunk(RaceStatusEventInterface *iface);           /* 0x002d18d0 */

/* ---- the objectives (QuadzillaEventObjective.cpp) ---- */

struct QuadzillaObjective;

/* QuadzillaObjectiveEvent (vtables 0x45f690, 0x45f704; 0x200 B): the
   track's .obj objectives ("Objectives": "NumObjectives", "Objective<n>"),
   one at a time */
typedef struct QuadzillaObjectiveEvent {
    QuadzillaEvent base;            /* +0x000 */
    s32         count;              /* +0x1c0 "NumObjectives" */
    s32         currentIndex;       /* +0x1c4 */
    struct QuadzillaObjective **objectives; /* +0x1c8 [count] */
    struct QuadzillaObjective *current; /* +0x1cc */
    s32         holdStart;          /* +0x1d0 (1) the first Tick stops the racers and shows
                                       the objectives menu */
    s32         firstCherry;        /* +0x1d4 the first CherryPick objective (-1) */
    s32         finished;           /* +0x1d8 the results shown */
    void       *hitSound;           /* +0x1dc "iconhit.vag" */
    s32         order[4];           /* +0x1e0 the racers by score */
    s32         field_1f0;          /* +0x1f0 8 */
    u8          pad1f4[0xc];
} QuadzillaObjectiveEvent;

#define OBJECTIVEEVENT_VTABLE   (QuadzillaObjectiveEvent_vtable)
#define OBJECTIVEEVENT_VTABLE2  (QuadzillaObjectiveEvent_vtable_30)

QuadzillaObjectiveEvent *QuadzillaObjectiveEvent_ctor(QuadzillaObjectiveEvent *self,
                                                      int active);              /* 0x002fc6c0 */
QuadzillaObjectiveEvent *QuadzillaObjectiveEvent_dtor(QuadzillaObjectiveEvent *self,
                                                      short flag);              /* 0x002fc790 */
GameObject *QuadzillaObjectiveEvent_Initialize(QuadzillaObjectiveEvent *self);  /* 0x002fc840 */
int   QuadzillaObjectiveEvent_ReadObjectives(QuadzillaObjectiveEvent *self, const char *path); /* 0x002fca60 */
int   QuadzillaObjectiveEvent_BuildScene(QuadzillaObjectiveEvent *self);        /* 0x002fcd90 */
int   QuadzillaObjectiveEvent_BuildEffects(QuadzillaObjectiveEvent *self);      /* 0x002fcda0 */
int   QuadzillaObjectiveEvent_Tick(QuadzillaObjectiveEvent *self, float dt);    /* 0x002fce00 */
s32   QuadzillaObjectiveEvent_Select(QuadzillaObjectiveEvent *self, s32 index); /* 0x002fd200 */
int   QuadzillaObjectiveEvent_OnStuntsEnd(QuadzillaObjectiveEvent *self, float multiplier,
                                          RaceRecord *rec, s32 landed);         /* 0x002fd350 */
int   QuadzillaObjectiveEvent_OnFinish(QuadzillaObjectiveEvent *self, struct RaceStatus *status,
                                       RaceRecord *rec);                        /* 0x002fd590 */
int   QuadzillaObjectiveEvent_OnAirTime(QuadzillaObjectiveEvent *self, struct RaceStatus *status,
                                        RaceRecord *rec);                       /* 0x002fd7c0 */
void  QuadzillaObjectiveEvent_Scored(QuadzillaObjectiveEvent *self, RaceRecord *rec); /* 0x002fd910 */
void  QuadzillaObjectiveEvent_AddTimeBonus(QuadzillaObjectiveEvent *self);      /* 0x002fd980 */
void  QuadzillaObjectiveEvent_TargetHit(QuadzillaObjectiveEvent *self, s32 racer, s32 tricking,
                                        struct TriggerObject *target);          /* 0x002fda20 */
void  QuadzillaObjectiveEvent_End(QuadzillaObjectiveEvent *self);               /* 0x002fda80 */
void  QuadzillaObjectiveEvent_Exit(QuadzillaObjectiveEvent *self, s32 reason);  /* 0x002fdb80 */
int   QuadzillaObjectiveEvent_ShowPopup(QuadzillaObjectiveEvent *self);         /* 0x002fdc00 */
void  QuadzillaObjectiveEvent_Quit(QuadzillaObjectiveEvent *self);             /* 0x002fdd40 */
int   QuadzillaObjectiveEvent_Restart(QuadzillaObjectiveEvent *self);           /* 0x002fdd50 */
int   QuadzillaObjectiveEvent_KeyDown(QuadzillaObjectiveEvent *self, struct ControlEvent *ev,
                                      s32 a2);                                  /* 0x002fddc0 */
void  QuadzillaObjectiveEvent_LoadRecords(QuadzillaObjectiveEvent *self);       /* 0x002fddf0 */
void  QuadzillaObjectiveEvent_CloseMenus(QuadzillaObjectiveEvent *self);        /* 0x002fdee0 */
int   QuadzillaObjectiveEvent_OnAirTimeThunk(RaceStatusEventInterface *iface,
                                             struct RaceStatus *status, RaceRecord *rec); /* 0x002fdf30 */
int   QuadzillaObjectiveEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                               RaceRecord *rec, s32 landed);    /* 0x002fdf40 */
int   QuadzillaObjectiveEvent_OnFinishThunk(RaceStatusEventInterface *iface,
                                            struct RaceStatus *status, RaceRecord *rec); /* 0x002fdf50 */

/* ---- hockey (TU QuadzillaEventHockey.cpp) ---- */

struct PSXMesh;

/* HockeyPuck (vtable 0x4606f0 : PhysicsObject, 0x1a0 B; its RTTI's name
   is shifted): the puck ("hockeypuck.psg") */
typedef struct HockeyPuck {
    PhysicsObject base;             /* +0x000 */
} HockeyPuck;

/* a hat trick's emitter (8 B): "HatTrickEmitters"' "HatTrickEmitter<n>" */
typedef struct HockeyEmitter {
    s32         group;              /* +0x0 "EmitterNumber", past the scene's own groups */
    s32         instance;           /* +0x4 "InstanceNumber" */
} HockeyEmitter;

/* a team (0x38 B): the players the settings put on it */
typedef struct HockeyTeam {
    s32         count;              /* +0x00 its racers */
    s32         score;              /* +0x04 */
    s32         goals[3];           /* +0x08 a racer's: every third a hat trick */
    struct QuadzillaVehicle *lastTouch; /* +0x14 its racer to touch the puck last (NULL) */
    struct QuadzillaVehicle *vehicles[3]; /* +0x18 */
    struct PSXMesh *markers[3];     /* +0x24 "HockPlyr<pad>": the square under each */
    TriggerObject *goal;            /* +0x30 the goal it scores in ("goal1", "goal2") */
    IndicatorEnabler *indicator;    /* +0x34 that goal's lights ("hockeygoal<n>.slt"), on 4 s
                                       after a goal (6 a hat trick) */
} HockeyTeam;

/* HockeyEvent (vtables 0x460770, 0x4607e4; 0x270 B): two teams and a
   puck on the clock (the settings' time limit); a goal stops the play,
   then a face-off: the racers lined up on their halves, the puck dropped
   2 s later at random near the centre. A tie at the end plays on (sudden
   death) */
typedef struct HockeyEvent {
    QuadzillaEvent base;            /* +0x000 */
    HockeyPuck *puck;               /* +0x1c0 */
    HockeyTeam  teams[2];           /* +0x1c4 */
    float       timeLeft;           /* +0x234 the clock */
    s32         state;              /* +0x238 HOCKEY_* */
    float       faceOffTime;        /* +0x23c s before the drop (2) */
    float       stopTime;           /* +0x240 s the play stays stopped (4 a goal, 6 a hat
                                       trick, 2.5 the end) */
    s32         emitterCount;       /* +0x244 "HatTrickEmitters"' "NumberOfEmitters" */
    HockeyEmitter **emitters;       /* +0x248 [emitterCount], until SetupEmitters */
    ParticleGroupController *hatTrick; /* +0x24c the emitters (with any and the scene's
                                       particles) */
    void       *siren;              /* +0x250 "siren02.vag": a goal */
    void       *gameOver;           /* +0x254 "gameover.vag" */
    ContainerList puckSounds;       /* +0x258 PSXSound *: "puck1.vag", "puck2.vag" (a hit) */
    struct ResponseEmitter *crowd;  /* +0x26c "Crowd\hockey.aud" */
} HockeyEvent;

#define HOCKEY_IDLE             0       /* not started, or over */
#define HOCKEY_FACEOFF          1       /* the racers lined up: faceOffTime, then the drop */
#define HOCKEY_STOPPED          2       /* a goal, the end: stopTime */
#define HOCKEY_PLAY             3
#define HOCKEY_SUDDEN_DEATH     4       /* a tie at the end: the next goal wins */

#define HOCKEYEVENT_VTABLE      (HockeyEvent_vtable)
#define HOCKEYEVENT_VTABLE2     (HockeyEvent_vtable_30)
#define HOCKEYPUCK_VTABLE       (HockeyPuck_vtable)

void  Hockey_GoalAction(CollisionObject *other, TriggerObject *trigger, void *data,
                        int entering);                                          /* 0x00335230 */
HockeyEvent *HockeyEvent_ctor(HockeyEvent *self, int active);                   /* 0x00335290 */
HockeyEvent *HockeyEvent_dtor(HockeyEvent *self, short flag);                   /* 0x00335410 */
GameObject *HockeyEvent_Initialize(HockeyEvent *self);                          /* 0x00335590 */
void  HockeyEvent_DeactivateTeams(HockeyEvent *self);                           /* 0x00335c80 */
void  HockeyEvent_ActivateTeams(HockeyEvent *self);                             /* 0x00335d30 */
int   HockeyEvent_ReadEventInfo(HockeyEvent *self, ParameterBlock *pb);         /* 0x00335de0 */
int   HockeyEvent_SetupGoals(HockeyEvent *self);                                /* 0x00335f30 */
int   HockeyEvent_SetupEmitters(HockeyEvent *self);                             /* 0x003360f0 */
int   HockeyEvent_Tick(HockeyEvent *self, float dt);                            /* 0x00336200 */
void  HockeyEvent_Render3D(HockeyEvent *self);                                  /* 0x003365d0 */
void  HockeyEvent_Goal(HockeyEvent *self);                                      /* 0x003368c0 */
void  HockeyEvent_FaceOff(HockeyEvent *self);                                   /* 0x00336c90 */
void  HockeyEvent_DropPuck(HockeyEvent *self);                                  /* 0x00337150 */
int   HockeyEvent_Start(HockeyEvent *self);                                     /* 0x003377f0 */
int   HockeyEvent_Restart(HockeyEvent *self);                                   /* 0x00337910 */
void  HockeyEvent_End(HockeyEvent *self);                                       /* 0x003379a0 */
int   HockeyEvent_LoadShadows(HockeyEvent *self);                               /* 0x003379f0 */
int   HockeyEvent_ArenaCenter(HockeyEvent *self, Vec4 *center, float *radius);  /* 0x00337a50 */
HockeyPuck *HockeyPuck_ctor(HockeyPuck *self, int active);                      /* 0x00337ba0 */
HockeyPuck *HockeyPuck_Create(HockeyPuck *self, Vec4 pos, Vec4 axisA,
                              Vec4 axisB, void *detectArg, void *water,
                              void *renderSpace, void *collisionSpace);         /* 0x00337be0 */
int   HockeyPuck_Tick(HockeyPuck *self, float dt);                              /* 0x00337de0 */
HockeyPuck *HockeyPuck_dtor(HockeyPuck *self, short flag);                      /* 0x00337e00 */

/* ---- the free ride (no assert: QuadzillaEventFreeRide.cpp here,
   0x33d2b0-0x33d95f) ---- */

/* FreeRideEvent (vtables 0x460ad0, 0x460b44; 0x1c0 B): no race - the
   compasses on, the music shuffled again in practice; a lone player's
   combos and stunt points go to the profile at the finish; online the
   others' results copied at the end */
typedef struct FreeRideEvent {
    QuadzillaEvent base;            /* +0x000 */
} FreeRideEvent;

#define FREERIDEEVENT_VTABLE    (FreeRideEvent_vtable)
#define FREERIDEEVENT_VTABLE2   (FreeRideEvent_vtable_30)

FreeRideEvent *FreeRideEvent_ctor(FreeRideEvent *self, int active);             /* 0x0033d2b0 */
FreeRideEvent *FreeRideEvent_dtor(FreeRideEvent *self, short flag);             /* 0x0033d2f0 */
GameObject *FreeRideEvent_Initialize(FreeRideEvent *self);                      /* 0x0033d360 */
int   FreeRideEvent_ReadEventInfo(FreeRideEvent *self, ParameterBlock *pb);     /* 0x0033d3e0 */
int   FreeRideEvent_Tick(FreeRideEvent *self, float dt);                        /* 0x0033d3f0 */
int   FreeRideEvent_Restart(FreeRideEvent *self);                               /* 0x0033d550 */
int   FreeRideEvent_OnStuntsEnd(FreeRideEvent *self, float multiplier, void *rec,
                                s32 landed);                                    /* 0x0033d5d0 */
int   FreeRideEvent_OnRaceOver(FreeRideEvent *self);                            /* 0x0033d650 */
int   FreeRideEvent_OnFinish(FreeRideEvent *self, struct RaceStatus *status, void *rec); /* 0x0033d760 */
int   FreeRideEvent_ShowPopup(FreeRideEvent *self);                             /* 0x0033d810 */
void  FreeRideEvent_Exit(FreeRideEvent *self, s32 how);                         /* 0x0033d8b0 */
int   FreeRideEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier, void *rec,
                                     s32 landed);                               /* 0x0033d930 */
int   FreeRideEvent_OnRaceOverThunk(RaceStatusEventInterface *iface);           /* 0x0033d940 */
int   FreeRideEvent_OnFinishThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                  void *rec);                                   /* 0x0033d950 */

#endif /* CURATED_QUADZILLA_EVENT_H */

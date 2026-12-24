/* quadzilla_camera.h - the game's camera behaviours, for the curated TUs:
 * QuadzillaFollowCamera (TU QuadzillaFollowCamera.cpp, 0x319b10-0x31ac1f)
 * and QuadzillaThrillCamera (TU QuadzillaThrillCamera.cpp,
 * 0x31ac20-0x31b3cf; both our names), the engine's chase and jump cameras
 * (simple_follow_cam.h, camera_behavior.h) made to know the ground, the
 * water and the quad they follow; QuadzillaCameraTV (TU
 * QuadzillaCameraTV.cpp, 0x31b3d0-0x31c58f), the track's TV cameras;
 * QuadzillaCameraWreck (TU QuadzillaCameraWreck.cpp, 0x31c590-0x31f19f),
 * the camera on a wreck; QuadzillaCameraFirstPerson (TU
 * QuadzillaCameraFirstPerson.cpp, 0x31f1a0-0x31fc7f), the rider's view;
 * QuadzillaCameraPreRace (TU QuadzillaCameraPreRace.cpp, 0x30b040-
 * 0x30fccf), the cameras before the start and the replays' freeze shots;
 * QuadzillaCameraHockey (TU QuadzillaCameraHockey.cpp, 0x337e60-
 * 0x338f5f), hockey's camera from either end of the rink;
 * and the player's QuadzillaCameraController (TU
 * QuadzillaCameraController.cpp, 0x1f2b00-0x1f55cf) running them.
 */
#ifndef CURATED_QUADZILLA_CAMERA_H
#define CURATED_QUADZILLA_CAMERA_H

#include "curated/simple_follow_cam.h"  /* SimpleFollowCam, SimpleThrillCamera,
                                           CameraController */
#include "curated/psx_control.h"        /* ControlEvent */

struct QuadzillaVehicle;
struct Terrain;
struct Water;

/* QuadzillaFollowCamera (vtable 0x45ff70 : SimpleFollowCam, 0x110 B): the
   chase camera kept above the ground and water, its look-at raised over
   the rises ahead and pulled in less while the quad is airborne, its
   presets from "FollowCamPresets.pb" (or another camera's) */
typedef struct QuadzillaFollowCamera {
    SimpleFollowCam base;           /* +0x000 */
    struct QuadzillaVehicle *vehicle; /* +0x0f0 SetVehicle's */
    struct Terrain *terrain;        /* +0x0f4 */
    struct Water *water;            /* +0x0f8 the level's, or NULL */
    float       groundOffset;       /* +0x0fc the ground's rise ahead of the quad, decaying */
    float       minHeight;          /* +0x100 above the ground and water (3) */
    float       maxHeight;          /* +0x104 at most (FLT_MAX) */
    u8          pad108[8];
} QuadzillaFollowCamera;

/* QuadzillaThrillCamera (vtable 0x45ffb0 : SimpleThrillCamera, 0x80 B):
   the jump camera placed beside the landing of the quad's jump (from its
   takeoff while airborne), above the ground and water */
typedef struct QuadzillaThrillCamera {
    SimpleThrillCamera base;        /* +0x00 */
    struct Terrain *terrain;        /* +0x60 */
    struct Water *water;            /* +0x64 */
    s32         field_68;           /* +0x68 */
    float       minHeight;          /* +0x6c (3) */
    float       maxHeight;          /* +0x70 (FLT_MAX) */
    struct QuadzillaVehicle *vehicle; /* +0x74 */
    u8          pad78[8];
} QuadzillaThrillCamera;

/* a TV camera's cuts: the cameras it may cut to (8 B; "NumNextCameras",
   "NextCamera<n>", from 1 in the file) */
typedef struct TVLinks {
    s32         count;              /* +0x0 */
    s32        *next;               /* +0x4 Mem_Alloc'd */
} TVLinks;

/* the odds, in percent, of the chase cameras taking over from a TV camera
   (0x20 B): "Chase1", "Chase2", "Slot1", "Slot2", "Classic", "LookBack",
   "FirstPerson", "Blur" */
typedef struct TVModeOdds {
    s32         odds[8];            /* +0x00 */
} TVModeOdds;

/* QuadzillaCameraTV (vtable 0x45ffe0 : SimpleTVCamera, 0xe0 B): the track's
   TV cameras ("<dir><track><event>.tv"): it cuts from a camera to the
   nearest of those listed after it (to the nearest of all when its time
   is up), staying minWait at least; it shakes when a racer roars past
   near it; while it runs only the first listener is heard */
typedef struct QuadzillaCameraTV {
    SimpleTVCamera base;            /* +0x00 */
    Vec4        spotPos;            /* +0x90 the camera's position (ChooseSpot's) */
    Vec4        shake;              /* +0xa0 this frame's offset (x 0: shaken next frame) */
    float       shakeTime;          /* +0xb0 the shake's length */
    float       shakeElapsed;       /* +0xb4 */
    float       shakeMag;           /* +0xb8 */
    s32         shaking;            /* +0xbc */
    s32         shakeRacer;         /* +0xc0 the racer that shook it (-1) */
    s32         snapFov;            /* +0xc4 the field of view's filter jumps next frame */
    float       switchTimer;        /* +0xc8 seconds counted down from maxWait on a camera (-1) */
    TVModeOdds *odds;               /* +0xcc a camera's */
    TVLinks    *links;              /* +0xd0 a camera's */
    float       minWait;            /* +0xd4 "CameraSwitchMinWaitTimer" (2) */
    float       maxWait;            /* +0xd8 "CameraSwitchMaxWaitTimer" (8) */
    CamFilter  *fovFilter;          /* +0xdc over 0.4 */
} QuadzillaCameraTV;

/* the wreck camera's framing (0x20 B, Init's) */
typedef struct WreckParams {
    float       angleY;             /* +0x00 around: eased to */
    float       angleX;             /* +0x04 above */
    float       dist;               /* +0x08 the zoom's distance */
    float       fov;                /* +0x0c the zoom's field of view */
    float       minDist;            /* +0x10 */
    float       maxDist;            /* +0x14 */
    float       minFov;             /* +0x18 */
    float       maxFov;             /* +0x1c */
} WreckParams;

#define WRECK_MAX_TRACKED       10

/* QuadzillaCameraWreck (vtable 0x460010 : CameraBehavior, 0x340 B): the
   camera on a wreck. It frames the bodies it tracks (the quad's and the
   rider's): their center (the farther ones less, none past spread),
   their mean velocity, the framing's angles eased in, zooming to fit
   them, the camera kept above the ground and water and out of the
   static objects */
typedef struct QuadzillaCameraWreck {
    CameraBehavior base;            /* +0x000 */
    float       dist;               /* +0x004 */
    float       angleY;             /* +0x008 */
    float       angleX;             /* +0x00c */
    float       fov;                /* +0x010 (80) */
    s32         useBodies;          /* +0x014 the bodies are tracked (1), else the nodes */
    u8          pad18[8];
    Vec4        lastLook;           /* +0x020 the look-at at the last frame */
    PhysicsRigidBody **bodies;      /* +0x030 AddBody's (Mem_Realloc'd) */
    SoultreeNode **nodes;           /* +0x034 (never set here) */
    struct Terrain *terrain;        /* +0x038 */
    struct Water *water;            /* +0x03c */
    CollisionObject *ray;           /* +0x040 a DynamicRayCollisionObject (Init's) */
    CamFilter  *lookF[3];           /* +0x044 the look-at's x, y, z */
    CamFilter  *posF[3];            /* +0x050 the position's */
    CamFilter  *fovFilter;          /* +0x05c */
    float       spread;             /* +0x060 the farthest from the first a body is framed */
    float       dists[WRECK_MAX_TRACKED][WRECK_MAX_TRACKED]; /* +0x064 between the tracked */
    float       distOffset;         /* +0x1f4 the zoom's */
    float       fovOffset;          /* +0x1f8 */
    float       zoomTime;           /* +0x1fc 2 from Enter, run down while zooming */
    Vec4        positions[WRECK_MAX_TRACKED]; /* +0x200 */
    Vec4      **prevPos;            /* +0x2a0 a node's last position (never allocated here) */
    u8          pad2a4[0xc];
    Vec4        dir;                /* +0x2b0 the camera's direction from the center, eased */
    Vec4        lastVel;            /* +0x2c0 the tracked's last moving velocity */
    WreckParams params;             /* +0x2d0 */
    s32         count;              /* +0x2f0 tracked */
    s32         active;             /* +0x2f4 framed this frame */
    s32         snap;               /* +0x2f8 the filters jump next frame */
    s32         zooming;            /* +0x2fc Enter's arg */
    s32         alone;              /* +0x300 none past the first framed */
    s32         ignored[WRECK_MAX_TRACKED]; /* +0x304 */
    float       minHeight;          /* +0x32c above the ground and water */
    float       maxHeight;          /* +0x330 (FLT_MAX) */
    s32         blocked;            /* +0x334 the line to the camera hit something */
    u8          pad338[8];
} QuadzillaCameraWreck;

#define WRECK_SLOT_START        0x18    /* 4 (const CameraState *from) */
#define WRECK_SLOT_CHECK_POS    0x1c    /* 5 (Vec4 *pos, s32 adjust) */

/* the first-person camera's modes */
#define QFP_MODE_QUAD           1       /* from the quad's model, at the camera offset */
#define QFP_MODE_HEAD           2       /* from the rider's head (the rider down) */

/* QuadzillaCameraFirstPerson (vtable 0x460030 : FirstPersonCamera, 0x90 B):
   the rider's view from the quad (its presets "FirstPersonCamPresets.pb"),
   turned into the steering, rolled against it; from the rider's head
   while the rider is down; kept above the ground and water */
typedef struct QuadzillaCameraFirstPerson {
    FirstPersonCamera base;         /* +0x00 */
    s32         mode;               /* +0x60 QFP_MODE_* (1) */
    s32         riderDown;          /* +0x64 */
    CamFilter  *rollFilter;         /* +0x68 over 0.3 */
    struct QuadzillaVehicle *vehicle; /* +0x6c SetVehicle's */
    SoultreeNode *head;             /* +0x70 the rider's "Head" */
    SoultreeNode *quadModel;        /* +0x74 the quad's body's model */
    struct Terrain *terrain;        /* +0x78 */
    struct Water *water;            /* +0x7c */
    Vec4        offset;             /* +0x80 the quad's camera offset and the preset's */
} QuadzillaCameraFirstPerson;

/* the pre-race camera's shots */
#define PRC_SHOT_TRACK          0   /* the track's flyover (its .vub segments) */
#define PRC_SHOT_PLAY           1   /* the track from its start, nothing placed */
#define PRC_SHOT_PAN            2   /* from corner to corner around the racers */
#define PRC_SHOT_ORBIT          4   /* around the racers (or the crowd's flashes) */
#define PRC_SHOT_TO_PLAYER      5   /* a swing round to the player's camera */
#define PRC_SHOT_FREEZE         6   /* a replay frozen while the camera swings round */

/* QuadzillaCameraPreRace (vtable 0x45fa90 : SimpleCutSceneCamera, 0x200 B;
   our name, its RTTI's QuadzillaPreRaceCamera): the first player's camera
   before the start - the track's flyover (up to 4 segments, "<track><event
   code><n>.vub"), else pans between four corners around the racers
   farthest apart and orbits, then a swing round to the player's camera;
   in a replay a frozen moment swung around. The position, look-at and
   field of view eased by filters. */
typedef struct QuadzillaCameraPreRace {
    SimpleCutSceneCamera base;      /* +0x000 its fov the field of view shown */
    void       *event;              /* +0x060 the QuadzillaEvent */
    struct Terrain *terrain;        /* +0x064 the scene's */
    struct QuadzillaCameraController *controller; /* +0x068 */
    CamFilter  *filters[7];         /* +0x06c PRC_FILTER_*: x, y, z, the look-at's, the fov */
    s32         filtered;           /* +0x088 (1) the filters ease the view */
    u8          pad8c[4];
    Vec4        spanA;              /* +0x090 the racers farthest apart */
    Vec4        spanB;              /* +0x0a0 */
    s32         handOff;            /* +0x0b0 (1) the flyover ends on the player's camera
                                       (else other shots follow) */
    s32         shot;               /* +0x0b4 PRC_SHOT_* */
    u8          padb8[8];
    Vec4        pos;                /* +0x0c0 the camera */
    Vec4        corners[4];         /* +0x0d0 around the racers, above the ground */
    s32         corner;             /* +0x110 the pan's next */
    u8          pad114[0xc];
    Vec4        from;               /* +0x120 */
    Vec4        to;                 /* +0x130 */
    Vec4        dir;                /* +0x140 unit, from to to */
    s32         primed;             /* +0x150 the filters hold the view */
    s32         segCount;           /* +0x154 (1) the flyover's */
    s32         firstSeg;           /* +0x158 a loop's */
    s32         seg;                /* +0x15c the one playing */
    s32         segStart[4];        /* +0x160 first frames */
    float       speed;              /* +0x170 (6) the pan's */
    s32         step;               /* +0x174 (1) the pan's way round, +-1 */
    u8          pad178[8];
    Vec4        lookAt;             /* +0x180 */
    float       period;             /* +0x190 (8) the orbit's */
    u8          pad194[0xc];
    Vec4        center;             /* +0x1a0 swung or orbited around */
    Vec4        axis;               /* +0x1b0 the swing's */
    float       duration;           /* +0x1c0 (1) the swing's */
    float       timeLeft;           /* +0x1c4 */
    float       angle;              /* +0x1c8 the swing's (pi) */
    u8          pad1cc[4];
    Vec4        lookFrom;           /* +0x1d0 the swing's first look-at */
    float       fovFrom;            /* +0x1e0 (85) */
    float       fovTo;              /* +0x1e4 (85) */
    s32         field_1e8;          /* +0x1e8 (0) */
    s32         mode;               /* +0x1ec a freeze's: the controller's mode after */
    s32         preset;             /* +0x1f0 */
    u8          pad1f4[0xc];
} QuadzillaCameraPreRace;

#define PRC_FILTER_X            0
#define PRC_FILTER_Y            1
#define PRC_FILTER_Z            2
#define PRC_FILTER_LOOK_X       3
#define PRC_FILTER_LOOK_Y       4
#define PRC_FILTER_LOOK_Z       5
#define PRC_FILTER_FOV          6

/* a hockey camera's spot (0x20 B) */
typedef struct HockeyView {
    Vec4        pos;                /* +0x00 where it stands */
    float       dist;               /* +0x10 moved along toward the play (back when < 0) */
    float       fovMin;             /* +0x14 widened from, a degree at a time, to frame all */
    float       fovMax;             /* +0x18 */
    u8          pad1c[4];
} HockeyView;

/* QuadzillaCameraHockey (vtable 0x460930 : CameraBehavior, 0xb0 B; our
   name, its RTTI's QuadzillaHockeyCamera): hockey's first player's camera,
   from one of two spots at the rink's ends, looking at the mean of the
   puck and the quads, its field of view wide enough for all of them, all
   eased by filters */
typedef struct QuadzillaCameraHockey {
    CameraBehavior base;            /* +0x00 */
    struct PhysicsRigidBody *puck;  /* +0x04 */
    void       *event;              /* +0x08 the hockey event */
    struct QuadzillaVehicle **vehicles; /* +0x0c the racers' */
    HockeyView  views[2];           /* +0x10 */
    s32         view;               /* +0x50 the one used (the view key's) */
    u8          pad54[0xc];
    Vec4        rinkMin;            /* +0x60 Init's (not used) */
    Vec4        rinkMax;            /* +0x70 */
    Vec4        center;             /* +0x80 the play, looked at */
    float       fov;                /* +0x90 (70) */
    s32         primed;             /* +0x94 (1) the filters ease (0: they jump to the view) */
    CamFilter3 *posFilters;         /* +0x98 */
    CamFilter3 *lookFilters;        /* +0x9c */
    CamFilter  *fovFilter;          /* +0xa0 */
    u8          pada4[0xc];
} QuadzillaCameraHockey;

/* the controller's modes (the settings keep each player's) */
#define QCC_MODE_FOLLOW         0
#define QCC_MODE_WRECK          1
#define QCC_MODE_NONE           2
#define QCC_MODE_THRILL         3
#define QCC_MODE_TV             4
#define QCC_MODE_PRERACE        5
#define QCC_MODE_FIRST_PERSON   6
#define QCC_MODE_HOCKEY         7

/* QuadzillaCameraController (vtable 0x456560 : CameraController, 0xc0 B;
   an event's per player): its cameras - the chase camera's presets (the
   player's choice, the pad turning and zooming it), the first-person
   view, the jump camera while a button is held, the wreck camera while
   the rider is down; the pre-race and the TV cameras and the hockey
   camera for the first player; replays cut between the TV cameras and
   the chase presets by the cameras' odds */
typedef struct QuadzillaCameraController {
    CameraController base;          /* +0x00 */
    QuadzillaFollowCamera *follow;  /* +0x40 */
    QuadzillaThrillCamera *thrill;  /* +0x44 */
    QuadzillaCameraWreck *wreck;    /* +0x48 */
    QuadzillaCameraFirstPerson *firstPerson; /* +0x4c */
    CameraBehavior *cinematographer; /* +0x50 a CinematographerCam (never made here) */
    QuadzillaCameraPreRace *preRace; /* +0x54 the first player's */
    QuadzillaCameraTV *tv;          /* +0x58 (the first player's, when the track has some) */
    QuadzillaCameraHockey *hockey;  /* +0x5c hockey's first player's */
    void       *event;              /* +0x60 the QuadzillaEvent */
    struct QuadzillaVehicle *vehicle; /* +0x64 */
    s32         player;             /* +0x68 */
    s32         mode;               /* +0x6c QCC_MODE_* (-1) */
    s32         prevMode;           /* +0x70 the last remembered */
    s32         prevPreset;         /* +0x74 */
    u8          pad78[8];
    Vec4        stickGain;          /* +0x80 (0.5): z the pad's */
    Vec4        deadZone;           /* +0x90 (0.4): z the pad's */
    s32         disabled;           /* +0xa0 no keys, no player choice */
    float       thrillTime;         /* +0xa4 a replay's jump shot left */
    float       thrillWait;         /* +0xa8 till the next */
    float       followTime;         /* +0xac (4): a replay's preset held */
    s32         autoPreset;         /* +0xb0 a replay's preset */
    s32         nextPreset;         /* +0xb4 a replay's next preset due */
    u8          padb8[8];
} QuadzillaCameraController;

QuadzillaFollowCamera *QuadzillaFollowCamera_ctor(QuadzillaFollowCamera *self); /* 0x00319b10 */
int   QuadzillaFollowCamera_Init(QuadzillaFollowCamera *self, const Vec4 *pos, void *space,
                                 s32 count, const FollowPreset *presets,
                                 struct Terrain *terrain, struct Water *water,
                                 SimpleFollowCam *copyFrom, float fovTime, float maxHeight,
                                 float rollTime, float minHeight);              /* 0x00319b70 */
void  QuadzillaFollowCamera_SetVehicle(QuadzillaFollowCamera *self,
                                       struct QuadzillaVehicle *vehicle);       /* 0x00319c10 */
int   QuadzillaFollowCamera_CheckPos(QuadzillaFollowCamera *self, Vec4 *pos, s32 adjust,
                                     s32 track);                                /* 0x00319c30 */
float QuadzillaFollowCamera_GroundOffset(QuadzillaFollowCamera *self, const Vec4 *p); /* 0x00319d50 */
void  QuadzillaFollowCamera_GetView(QuadzillaFollowCamera *self, s32 *lookSet, float dt,
                                    Vec4 *pos, Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                                    float *roll);                               /* 0x00319e10 */
void  QuadzillaFollowCamera_UpdateAngles(QuadzillaFollowCamera *self, s32 reversing,
                                         float swing, float speed);             /* 0x0031a440 */
void  QuadzillaFollowCamera_GetLookAt(Vec4 *ret, QuadzillaFollowCamera *self, const Vec4 *tpos,
                                      const Vec4 *tdir, const Vec4 *vel, s32 reversing,
                                      float speed, float fovRatio, float swing); /* 0x0031a5e0 */
Vec4 *QuadzillaFollowCamera_GetPosition(Vec4 *ret, QuadzillaFollowCamera *self,
                                        const Vec4 *offset, const Vec4 *tpos,
                                        s32 reversing);                         /* 0x0031aa70 */
void  QuadzillaFollowCamera_SetLayout(QuadzillaFollowCamera *self, s32 layout,
                                      SimpleFollowCam *copyFrom, s32 force);    /* 0x0031aba0 */

QuadzillaThrillCamera *QuadzillaThrillCamera_ctor(QuadzillaThrillCamera *self); /* 0x0031ac20 */
QuadzillaThrillCamera *QuadzillaThrillCamera_dtor(QuadzillaThrillCamera *self, short flag); /* 0x0031ac80 */
int   QuadzillaThrillCamera_Init(QuadzillaThrillCamera *self, float nearFov, float farFov,
                                 float farDist, float nearDist, float minHeight,
                                 float maxHeight);                              /* 0x0031ace0 */
int   QuadzillaThrillCamera_FitPoint(QuadzillaThrillCamera *self, Vec4 *p, s32 adjust,
                                     Vec4 *ground);                             /* 0x0031ad00 */
void  QuadzillaThrillCamera_GetPosition(Vec4 *ret, QuadzillaThrillCamera *self,
                                        const Vec4 *target, const Vec4 *velocity); /* 0x0031ae30 */

QuadzillaCameraTV *QuadzillaCameraTV_ctor(QuadzillaCameraTV *self);             /* 0x0031b3d0 */
QuadzillaCameraTV *QuadzillaCameraTV_dtor(QuadzillaCameraTV *self, short flag);  /* 0x0031b460 */
int   QuadzillaCameraTV_Load(QuadzillaCameraTV *self, const char *dir);         /* 0x0031b550 */
void  QuadzillaCameraTV_Reset(QuadzillaCameraTV *self);                         /* 0x0031bb30 */
int   QuadzillaCameraTV_ChooseSpot(QuadzillaCameraTV *self, const Vec4 *target, Vec4 *out,
                                   float dt);                                   /* 0x0031bb50 */
void  QuadzillaCameraTV_GetView(QuadzillaCameraTV *self, s32 *lookSet, float dt, Vec4 *pos,
                                Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                                float *roll);                                   /* 0x0031bf40 */
void  QuadzillaCameraTV_GetOdds(QuadzillaCameraTV *self, s32 *out);             /* 0x0031c1d0 */
Vec4  QuadzillaCameraTV_GetPosition(QuadzillaCameraTV *self, const Vec4 *target,
                                    const Vec4 *velocity, float dt);            /* 0x0031c2a0 */
void  QuadzillaCameraTV_CheckShake(QuadzillaCameraTV *self);                    /* 0x0031c2d0 */
void  QuadzillaCameraTV_Enter(QuadzillaCameraTV *self, const CameraState *from, s32 arg); /* 0x0031c4b0 */
void  QuadzillaCameraTV_Leave(QuadzillaCameraTV *self, CameraState *state);     /* 0x0031c500 */

QuadzillaCameraWreck *QuadzillaCameraWreck_ctor(QuadzillaCameraWreck *self);    /* 0x0031c590 */
QuadzillaCameraWreck *QuadzillaCameraWreck_dtor(QuadzillaCameraWreck *self, short flag); /* 0x0031c6b0 */
int   QuadzillaCameraWreck_Init(QuadzillaCameraWreck *self, const WreckParams *params, s32 ray,
                                float fovTime, float maxHeight, float lookTime, float posTime,
                                float minHeight, float spread);                 /* 0x0031c880 */
void  QuadzillaCameraWreck_AddBody(QuadzillaCameraWreck *self, PhysicsRigidBody *body); /* 0x0031cb90 */
int   QuadzillaCameraWreck_ClearBodies(QuadzillaCameraWreck *self);             /* 0x0031cc30 */
void  QuadzillaCameraWreck_GetView(QuadzillaCameraWreck *self, s32 *lookSet, float dt, Vec4 *pos,
                                   Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                                   float *roll);                                /* 0x0031cc90 */
void  QuadzillaCameraWreck_CheckLine(QuadzillaCameraWreck *self, const Vec4 *from, const Vec4 *to,
                                     float length);                             /* 0x0031d190 */
void  QuadzillaCameraWreck_Enter(QuadzillaCameraWreck *self, const CameraState *from, s32 arg); /* 0x0031d2f0 */
void  QuadzillaCameraWreck_Leave(QuadzillaCameraWreck *self, CameraState *state); /* 0x0031d400 */
int   QuadzillaCameraWreck_TakeState(QuadzillaCameraWreck *self, const CameraState *from); /* 0x0031d490 */
void  QuadzillaCameraWreck_Start(QuadzillaCameraWreck *self, const CameraState *from); /* 0x0031d640 */
void  QuadzillaCameraWreck_Track(QuadzillaCameraWreck *self, float dt, Vec4 *center, Vec4 *vel); /* 0x0031d7f0 */
void  QuadzillaCameraWreck_UpdateDistances(QuadzillaCameraWreck *self);         /* 0x0031dcc0 */
void  QuadzillaCameraWreck_UpdateZoom(QuadzillaCameraWreck *self);              /* 0x0031deb0 */
void  QuadzillaCameraWreck_SetLookFilters(QuadzillaCameraWreck *self, const float *values,
                                          const float *times);                  /* 0x0031e2a0 */
void  QuadzillaCameraWreck_SetPosFilters(QuadzillaCameraWreck *self, const float *values,
                                         const float *times);                   /* 0x0031e440 */
int   QuadzillaCameraWreck_CheckPos(QuadzillaCameraWreck *self, Vec4 *pos, s32 adjust); /* 0x0031e5e0 */
float QuadzillaCameraWreck_GetFov(QuadzillaCameraWreck *self);                  /* 0x0031e700 */
void  QuadzillaCameraWreck_UpdateAngles(QuadzillaCameraWreck *self);            /* 0x0031e760 */
void  QuadzillaCameraWreck_GetLookAt(Vec4 *ret, QuadzillaCameraWreck *self, const Vec4 *center,
                                     const Vec4 *vel, s32 moving, float fovRatio); /* 0x0031e7a0 */
void  QuadzillaCameraWreck_GetPosition(Vec4 *ret, QuadzillaCameraWreck *self, const Vec4 *offset,
                                       const Vec4 *center, const Vec4 *vel,
                                       const Vec4 *look);                       /* 0x0031ec90 */
void  QuadzillaCameraWreck_Filter(QuadzillaCameraWreck *self, Vec4 *pos, Vec4 *look, float *fov,
                                  float dt);                                    /* 0x0031eeb0 */

QuadzillaCameraFirstPerson *QuadzillaCameraFirstPerson_ctor(QuadzillaCameraFirstPerson *self); /* 0x0031f1a0 */
QuadzillaCameraFirstPerson *QuadzillaCameraFirstPerson_dtor(QuadzillaCameraFirstPerson *self,
                                                            short flag);        /* 0x0031f200 */
int   QuadzillaCameraFirstPerson_Init(QuadzillaCameraFirstPerson *self, struct Terrain *terrain,
                                      const Vec4 *offset, FirstPersonCamera *copyFrom, float fov,
                                      float filterTime);                        /* 0x0031f280 */
void  QuadzillaCameraFirstPerson_SetVehicle(QuadzillaCameraFirstPerson *self,
                                            struct QuadzillaVehicle *vehicle);  /* 0x0031f340 */
void  QuadzillaCameraFirstPerson_SetMode(QuadzillaCameraFirstPerson *self, s32 mode); /* 0x0031f3f0 */
void  QuadzillaCameraFirstPerson_GetView(QuadzillaCameraFirstPerson *self, s32 *lookSet, float dt,
                                         Vec4 *pos, Vec4 *lookAt, float *fov, Vec4 *dir,
                                         Vec4 *up, float *roll);                /* 0x0031f430 */
void  QuadzillaCameraFirstPerson_Enter(QuadzillaCameraFirstPerson *self, const CameraState *from,
                                       s32 arg);                                /* 0x0031fa90 */
void  QuadzillaCameraFirstPerson_Leave(QuadzillaCameraFirstPerson *self, CameraState *state); /* 0x0031fac0 */
void  QuadzillaCameraFirstPerson_KeepAbove(QuadzillaCameraFirstPerson *self, Vec4 *pos); /* 0x0031fb00 */
void  QuadzillaCameraFirstPerson_SetLayout(QuadzillaCameraFirstPerson *self, s32 layout,
                                           FirstPersonCamera *copyFrom, s32 force); /* 0x0031fbc0 */

QuadzillaCameraPreRace *QuadzillaCameraPreRace_ctor(QuadzillaCameraPreRace *self); /* 0x0030b040 */
QuadzillaCameraPreRace *QuadzillaCameraPreRace_dtor(QuadzillaCameraPreRace *self,
                                                    short flag);                /* 0x0030b190 */
int   QuadzillaCameraPreRace_Init(QuadzillaCameraPreRace *self, void *event,
                                  struct QuadzillaCameraController *controller, s32 handOff,
                                  s32 loop, s32 a5, s32 a6);                    /* 0x0030b280 */
int   QuadzillaCameraPreRace_LoadSegments(QuadzillaCameraPreRace *self, const char *base,
                                          const Vec4 *offset);                  /* 0x0030b570 */
void  QuadzillaCameraPreRace_GetView(QuadzillaCameraPreRace *self, s32 *lookSet, float dt,
                                     Vec4 *pos, Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                                     float *roll);                              /* 0x0030bac0 */
void  QuadzillaCameraPreRace_Next(QuadzillaCameraPreRace *self, float dt);      /* 0x0030cea0 */
void  QuadzillaCameraPreRace_Restart(QuadzillaCameraPreRace *self);             /* 0x0030d110 */
void  QuadzillaCameraPreRace_Prime(QuadzillaCameraPreRace *self);               /* 0x0030d140 */
void  QuadzillaCameraPreRace_PlaceCorners(QuadzillaCameraPreRace *self);        /* 0x0030d170 */
void  QuadzillaCameraPreRace_SetPath(QuadzillaCameraPreRace *self, const Vec4 *from,
                                     const Vec4 *to, s32 next);                 /* 0x0030de10 */
int   QuadzillaCameraPreRace_Cue(QuadzillaCameraPreRace *self, s32 shot, s32 restart,
                                 s32 nearest, float dt);                        /* 0x0030df00 */
void  QuadzillaCameraPreRace_PlaySegment(QuadzillaCameraPreRace *self, s32 seg,
                                         const Vec4 *offset);                   /* 0x0030f5b0 */
void  QuadzillaCameraPreRace_Freeze(QuadzillaCameraPreRace *self, Camera *camera, s32 mode,
                                    s32 preset, float dt, float duration);      /* 0x0030f680 */
void  QuadzillaCameraPreRace_Enter(QuadzillaCameraPreRace *self, const CameraState *from,
                                   s32 arg);                                    /* 0x0030f980 */
void  QuadzillaCameraPreRace_Leave(QuadzillaCameraPreRace *self, CameraState *state); /* 0x0030fc00 */

QuadzillaCameraHockey *QuadzillaCameraHockey_ctor(QuadzillaCameraHockey *self);  /* 0x00337e60 */
QuadzillaCameraHockey *QuadzillaCameraHockey_dtor(QuadzillaCameraHockey *self,
                                                  short flag);                  /* 0x00337f80 */
int   QuadzillaCameraHockey_Init(QuadzillaCameraHockey *self, struct PhysicsRigidBody *puck,
                                 void *event, const Vec4 *rinkMin,
                                 const Vec4 *rinkMax);                          /* 0x00338070 */
void  QuadzillaCameraHockey_GetView(QuadzillaCameraHockey *self, s32 *lookSet, float dt,
                                    Vec4 *pos, Vec4 *lookAt, float *fov);       /* 0x003383a0 */
void  QuadzillaCameraHockey_NextView(QuadzillaCameraHockey *self);              /* 0x00338d20 */
void  QuadzillaCameraHockey_Enter(QuadzillaCameraHockey *self, const CameraState *from,
                                  s32 arg);                                     /* 0x00338d50 */

QuadzillaCameraController *QuadzillaCameraController_ctor(QuadzillaCameraController *self,
                                                          int active);          /* 0x001f2b00 */
QuadzillaCameraController *QuadzillaCameraController_dtor(QuadzillaCameraController *self,
                                                          short flag);          /* 0x001f2bc0 */
QuadzillaCameraController *QuadzillaCameraController_Init(QuadzillaCameraController *self,
                                                          Camera *camera, s32 layout, void *scene,
                                                          void *event, s32 indoor, s32 player,
                                                          struct QuadzillaVehicle *vehicle,
                                                          s32 mode, s32 preset); /* 0x001f2d20 */
void  QuadzillaCameraController_SetVehicle(QuadzillaCameraController *self,
                                           struct QuadzillaVehicle *vehicle);   /* 0x001f33f0 */
void  QuadzillaCameraController_Tick(QuadzillaCameraController *self, float dt); /* 0x001f3530 */
void  QuadzillaCameraController_UpdateReplay(QuadzillaCameraController *self, float dt); /* 0x001f3bb0 */
int   QuadzillaCameraController_GetView(QuadzillaCameraController *self, s32 mode, s32 preset,
                                        Vec4 *pos, Vec4 *lookAt, float *fov, float dt); /* 0x001f4500 */
int   QuadzillaCameraController_KeyDown(QuadzillaCameraController *self, ControlEvent *ev,
                                        s32 a2);                                /* 0x001f4750 */
int   QuadzillaCameraController_KeyUp(QuadzillaCameraController *self, ControlEvent *ev,
                                      s32 a2);                                  /* 0x001f4b40 */
int   QuadzillaCameraController_Pause(QuadzillaCameraController *self, int paused); /* 0x001f4cb0 */
int   QuadzillaCameraController_SetMode(QuadzillaCameraController *self, s32 mode, s32 preset,
                                        s32 arg, s32 announce, s32 force);      /* 0x001f4d80 */
void  QuadzillaCameraController_SetLayout(QuadzillaCameraController *self, s32 layout,
                                          s32 force);                           /* 0x001f5410 */
void  QuadzillaCameraController_ResetView(QuadzillaCameraController *self);     /* 0x001f54b0 */
void  QuadzillaCameraController_Reset(QuadzillaCameraController *self);         /* 0x001f55b0 */

#endif /* CURATED_QUADZILLA_CAMERA_H */

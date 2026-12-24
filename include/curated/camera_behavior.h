/* camera_behavior.h - CameraBehavior (TU of its own, 0x1a8e50-0x1a8edf)
 * and the behaviours built on it, for the curated TUs.
 *
 * A camera behaviour places the camera for a target. A CameraController
 * runs one at a time: the one left hands on the camera's state, the one
 * entered gets it; each frame GetView gives the camera's position, the
 * point it looks at (or a direction and up of its own) and its field of
 * view. The vtable's slots sit from +0x08 (slot 0) on.
 */
#ifndef CURATED_CAMERA_BEHAVIOR_H
#define CURATED_CAMERA_BEHAVIOR_H

#include "curated/physics_object.h"     /* PhysicsRigidBody, SoultreeNode, Vec4 */
#include "curated/psx_render.h"         /* Mem_Delete, memset */

/* the camera's state handed between behaviours (0x60 B) */
typedef struct CameraState {
    Vec4        pos;                /* +0x00 */
    Vec4        dir;                /* +0x10 */
    Vec4        up;                 /* +0x20 */
    float       roll;               /* +0x30 */
    float       fov;                /* +0x34 */
    float       angleX;             /* +0x38 a follow camera's angles (the pad's in) */
    float       angleY;             /* +0x3c */
    u8          pad40[0xc];
    float      *lookX;              /* +0x4c a follow camera's look-at, eased (its filters'
                                       values) */
    float      *lookY;              /* +0x50 */
    float      *lookZ;              /* +0x54 */
    u8          pad58[8];
} CameraState;

/* the pad's camera controls (0x28 B), slot 2's */
typedef struct CameraInput {
    s32         zoom;               /* +0x00 held: the stick's y zooms */
    s32         widen;              /* +0x04 held: it widens the field of view */
    s32         field_08[6];        /* +0x08 (cleared but [3]) */
    float       x;                  /* +0x20 the stick, -1 .. 1: around */
    float       y;                  /* +0x24 above */
} CameraInput;

/* CameraBehavior (vtable 0x4542e0, 4 B): no BaseObject, its vptr at +0 */
typedef struct CameraBehavior {
    void      **vptr;               /* +0x0 */
} CameraBehavior;

/* vtable offsets (from the vptr); the base has slots 0-3 (0 and 3 pure),
   the later ones are each behaviour's own */
#define CAM_SLOT_ENTER          0x08    /* slot 0 (const CameraState *from, s32 arg): made the
                                           running one */
#define CAM_SLOT_LEAVE          0x0c    /* slot 1 (CameraState *): no longer running (the
                                           base clears the state) */
#define CAM_SLOT_IDLE           0x10    /* slot 2 (const CameraInput *): the pad */
#define CAM_SLOT_GET_VIEW       0x14    /* slot 3 (lookSet, dt, pos, lookAt, fov, dir, up,
                                           roll): position, look-at (*lookSet 1) or a
                                           direction and up of its own (0), field of view */

/* SimpleThrillCamera (vtable 0x4543b0 : CameraBehavior, 0x60 B; TU of its
   own, 0x1aa3f0-0x1aab4f): the jump camera. It is placed once, beside
   the target's jump three quarters of the way along, and then only turns
   to follow it, the field of view narrowing as it goes away. */
typedef struct SimpleThrillCamera {
    CameraBehavior base;            /* +0x00 */
    PhysicsRigidBody *target;       /* +0x04 followed (its model), else node */
    SoultreeNode *node;             /* +0x08 (its velocity from its moves) */
    float       field_0c;           /* +0x0c 80 */
    float       nearFov;            /* +0x10 at nearDist and nearer */
    float       farFov;             /* +0x14 at farDist and farther */
    float       farDist;            /* +0x18 */
    float       nearDist;           /* +0x1c */
    float       speed;              /* +0x20 ft/s (Set's mph) */
    float       height;             /* +0x24 3 */
    u8          pad28[0x8];
    Vec4        pos;                /* +0x30 where the camera is */
    Vec4        prevTarget;         /* +0x40 node's last position (the origin: none) */
    s32         placed;             /* +0x50 pos is set */
    u8          pad54[0xc];
} SimpleThrillCamera;

/* SimpleThrillCamera's own slots */
#define STC_SLOT_FIT_POINT      0x18    /* slot 4: a point kept clear of the ground */
#define STC_SLOT_GET_FOV        0x1c    /* slot 5 */
#define STC_SLOT_GET_LOOK_AT    0x20    /* slot 6 */
#define STC_SLOT_GET_POSITION   0x24    /* slot 7 */

/* a SimpleTVCamera spot (0x50 B) */
typedef struct TVSpot {
    Vec4        pos;                /* +0x00 */
    Vec4        dir;                /* +0x10 a held shot's direction */
    Vec4        up;                 /* +0x20 and up */
    float       holdChance;         /* +0x30 percent of picks that hold the shot */
    float       nearFov;            /* +0x34 */
    float       farFov;             /* +0x38 (nearFov too: no zoom) */
    float       farDist;            /* +0x3c */
    float       nearDist;           /* +0x40 */
    s32         field_44;           /* +0x44 */
    u8          pad48[8];
} TVSpot;

/* SimpleTVCamera (vtable 0x454430 : CameraBehavior, 0x90 B; TU of its own,
   0x1ac0d0-0x1acaff): the TV camera. It watches from the nearest of its
   spots (with a clear line to the target when checkSight), staying at
   least minHold seconds on one, and zooms with the distance; on a change
   of spot it may hold that spot's own shot (its direction and up)
   instead. */
typedef struct SimpleTVCamera {
    CameraBehavior base;            /* +0x00 */
    float       fov;                /* +0x04 60 */
    float       speed;              /* +0x08 ft/s (Set's mph) */
    float       height;             /* +0x0c the look-at above the target */
    Vec4        pos;                /* +0x10 the spot's position */
    PhysicsRigidBody *target;       /* +0x20 followed (its model), else node */
    SoultreeNode *node;             /* +0x24 */
    u8          pad28[8];
    Vec4        prevTarget;         /* +0x30 node's last position (the origin: none) */
    s32         spot;               /* +0x40 -1: none yet */
    s32         lastSpot;           /* +0x44 */
    TVSpot     *spots;              /* +0x48 */
    s32         spotCapacity;       /* +0x4c */
    s32         spotCount;          /* +0x50 */
    u8          pad54[0xc];
    Vec4        targetPos;          /* +0x60 */
    Vec4        targetVel;          /* +0x70 */
    s32         holdShot;           /* +0x80 the spot's own shot (no look-at, no zoom) */
    s32         checkSight;         /* +0x84 spots must see the target */
    float       holdTime;           /* +0x88 on the spot */
    float       minHold;            /* +0x8c */
} SimpleTVCamera;

/* SimpleTVCamera's own slots */
#define TVC_SLOT_GET_LOOK_AT    0x18    /* slot 4 */
#define TVC_SLOT_GET_POSITION   0x1c    /* slot 5 */
#define TVC_SLOT_GET_FOV        0x20    /* slot 6 */
#define TVC_SLOT_CHOOSE_SPOT    0x24    /* slot 7 */

CameraBehavior *CameraBehavior_ctor(CameraBehavior *self);                     /* 0x001a8e50 */
CameraBehavior *CameraBehavior_dtor(CameraBehavior *self, short flag);         /* 0x001a8e70 */

SimpleThrillCamera *SimpleThrillCamera_ctor(SimpleThrillCamera *self);         /* 0x001aa3f0 */
SimpleThrillCamera *SimpleThrillCamera_dtor(SimpleThrillCamera *self, short flag); /* 0x001aa460 */
void  SimpleThrillCamera_Set(SimpleThrillCamera *self, PhysicsRigidBody *target, float height,
                             float mph);                                        /* 0x001aa4c0 */

SimpleTVCamera *SimpleTVCamera_ctor(SimpleTVCamera *self);                      /* 0x001ac0d0 */
SimpleTVCamera *SimpleTVCamera_dtor(SimpleTVCamera *self, short flag);          /* 0x001ac170 */
void  SimpleTVCamera_Set(SimpleTVCamera *self, PhysicsRigidBody *target, float height,
                         float mph);                                            /* 0x001ac1f0 */
int   SimpleTVCamera_AddSpot(SimpleTVCamera *self, const Vec4 *pos, float nearFov,
                             float farFov, float farDist, float nearDist, float holdChance,
                             s32 field_44, const Vec4 *dir, const Vec4 *up);    /* 0x001ac9d0 */
void  SimpleTVCamera_GetView(SimpleTVCamera *self, s32 *lookSet, float dt, Vec4 *pos,
                             Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                             float *roll);                                      /* 0x001ac230 */


#ifndef CURATED_VEC3_DEFINED
#define CURATED_VEC3_DEFINED
typedef struct Vec3 { float x, y, z; } Vec3;
#endif

/* SimpleCutSceneCamera (vtable 0x454710 : CameraBehavior, 0x60 B; TU
   SimpleCutSceneCamera.cpp, 0x1ae910-0x1afd6f): plays a recorded camera
   track (a position, direction, up and field of view per frame at fps),
   forwards or backwards, between two frames, looping or stopping, smooth
   (Catmull-Rom between the frames) or not. Slot 4 is its destructor. */
typedef struct SimpleCutSceneCamera {
    CameraBehavior base;            /* +0x00 */
    u8          pad04[0xc];
    Vec4        offset;             /* +0x10 added to the positions */
    Vec3       *dirs;               /* +0x20 new Vec3[frameCount] */
    Vec3       *ups;                /* +0x24 */
    Vec3       *positions;          /* +0x28 */
    float       fps;                /* +0x2c 30 */
    u64         frameCount;         /* +0x30 (unsigned: the time from it goes through _f_ulltof) */
    float       time;               /* +0x38 seconds into the track */
    float       fov;                /* +0x3c (80) a subclass's field of view (not used here) */
    s32         reverse;            /* +0x40 */
    s32         startFrame;         /* +0x44 */
    s32         endFrame;           /* +0x48 */
    s32         frame;              /* +0x4c */
    s32         playing;            /* +0x50 */
    float      *fovs;               /* +0x54 */
    s32         smooth;             /* +0x58 1 */
    s32         loop;               /* +0x5c */
} SimpleCutSceneCamera;

SimpleCutSceneCamera *SimpleCutSceneCamera_ctor(SimpleCutSceneCamera *self);   /* 0x001ae910 */
SimpleCutSceneCamera *SimpleCutSceneCamera_dtor(SimpleCutSceneCamera *self, short flag); /* 0x001ae9a0 */
void  SimpleCutSceneCamera_Play(SimpleCutSceneCamera *self, const char *file, s32 loop,
                                const Vec4 *offset);                            /* 0x001aea10 */
int   SimpleCutSceneCamera_Play2(SimpleCutSceneCamera *self, const char *file, s32 loop,
                                 const Vec4 *offset, s32 smooth);               /* 0x001aea40 */
void  SimpleCutSceneCamera_Start(SimpleCutSceneCamera *self, const Vec4 *offset); /* 0x001af3c0 */
void  SimpleCutSceneCamera_StartRange(SimpleCutSceneCamera *self, s32 from, s32 to,
                                      const Vec4 *offset);                      /* 0x001af450 */
int   SimpleCutSceneCamera_Load(SimpleCutSceneCamera *self, const char *file,
                                const Vec4 *offset);                            /* 0x001af4d0 */
Vec3 *Vec3_ctor(Vec3 *self);                                                    /* 0x001af900 */
void  SimpleCutSceneCamera_FreeTrack(SimpleCutSceneCamera *self);               /* 0x001af920 */
void  SimpleCutSceneCamera_ConvertVue(SimpleCutSceneCamera *self, const char *vuePath,
                                      const char *outPath);                     /* 0x001af9b0 */

/* a first-order filter of one direction component (0x14 B; each step
   moves value toward the input by min(dt, time) / time) */
typedef struct CamFilter {
    float       value;              /* +0x00 */
    float       time;               /* +0x04 seconds to catch up */
    float       k;                  /* +0x08 the last step's share */
    float       max;                /* +0x0c FLT_MAX (not used) */
    float       min;                /* +0x10 -FLT_MAX (not used) */
} CamFilter;

/* three filters, one per component of a point (0xc B; Filters.h's
   inline class) */
typedef struct CamFilter3 {
    CamFilter  *f[3];               /* +0x0 x, y, z */
} CamFilter3;

/* a FirstPersonCamera setting for a screen layout (0x40 B; sections
   "1Player", "2hPlayer", "2vPlayer", "3Player") */
typedef struct FPCamSetting {
    float       fov;                /* +0x00 "FOV" */
    u8          pad04[0xc];
    Vec4        offset;             /* +0x10 "OffsetFromBodyPoint" */
    Vec4        lookFilter;         /* +0x20 "LookFilter": x, y, z filter times (FLT_MAX: kept) */
    float       shakePercentage;    /* +0x30 "ShakePercentage" */
    float       shakeMagnitude;     /* +0x34 "ShakeMagnitude" */
    u8          pad38[8];
} FPCamSetting;

/* FirstPersonCamera (vtable 0x454730 : CameraBehavior; TU FirstPersonCam.cpp,
   0x1afd70-0x1b0e0f): the rider's view. It sits at an offset from the
   target's model and looks along its forward axis turned by yaw (from
   the target's motion while yaw is 0, else turned toward targetYaw at
   yawRate a frame), the direction smoothed per component, shaken. */
typedef struct FirstPersonCamera {
    CameraBehavior base;            /* +0x00 */
    float       fov;                /* +0x04 80 */
    u8          pad08[8];
    Vec4        offset;             /* +0x10 from the model, in its frame */
    PhysicsRigidBody *target;       /* +0x20 */
    SoultreeNode *node;             /* +0x24 followed instead, when set (no motion yaw) */
    float       shakePercentage;    /* +0x28 */
    float       shakeMagnitude;     /* +0x2c */
    CamFilter  *filters[3];         /* +0x30 x, y, z */
    s32         reset;              /* +0x3c the filters take the next direction as is */
    FPCamSetting *settings;         /* +0x40 new FPCamSetting[4] */
    s32         field_44;           /* +0x44 */
    float       targetYaw;          /* +0x48 */
    float       yaw;                /* +0x4c 0: from the target's motion */
    float       yawRate;            /* +0x50 radians a frame (pi/6), signed toward targetYaw */
    u8          pad54[0xc];
} FirstPersonCamera;

FirstPersonCamera *FirstPersonCamera_ctor(FirstPersonCamera *self);            /* 0x001afd70 */
FirstPersonCamera *FirstPersonCamera_dtor(FirstPersonCamera *self, short flag); /* 0x001afdf0 */
int   FirstPersonCamera_Init(FirstPersonCamera *self, const Vec4 *offset, s32 field_44,
                             const char *config, FirstPersonCamera *copyFrom, float fov,
                             float filterTime);                                 /* 0x001afeb0 */
void  FirstPersonCamera_SetTarget(FirstPersonCamera *self, PhysicsRigidBody *target); /* 0x001b0040 */
void  FirstPersonCamera_TurnTo(FirstPersonCamera *self, s32 snap, float angle); /* 0x001b06c0 */
void  FirstPersonCamera_SelectLayout(FirstPersonCamera *self, s32 players);    /* 0x001b0960 */
void  FirstPersonCamera_AddShake(FirstPersonCamera *self, Vec4 *pos);           /* 0x001b07e0 */
int   FirstPersonCamera_LoadConfig(FirstPersonCamera *self, const char *file);  /* 0x001b0a90 */
int   FirstPersonCamera_CopySettings(FirstPersonCamera *self, FirstPersonCamera *from); /* 0x001b0ce0 */

/* CameraController (vtable 0x454500 : GameObject, 0x40 B; TU
   CameraController.cpp, 0x1ace10-0x1ad28f): runs one of its behaviours
   on its camera each tick */
typedef struct CameraController {
    GameObject  base;               /* +0x00 */
    s32         behaviorCount;      /* +0x30 */
    s32         current;            /* +0x34 the running one */
    CameraBehavior **behaviors;     /* +0x38 */
    Camera     *camera;             /* +0x3c */
} CameraController;

CameraController *CameraController_ctor(CameraController *self, int active);   /* 0x001ace10 */
CameraController *CameraController_dtor(CameraController *self, short flag);   /* 0x001ace60 */
CameraController *CameraController_Init(CameraController *self, Camera *camera); /* 0x001acee0 */
void  CameraController_Tick(CameraController *self, float dt);                  /* 0x001acf50 */
int   CameraController_AddBehavior(CameraController *self, CameraBehavior *b);  /* 0x001ad080 */
int   CameraController_SetBehavior(CameraController *self, CameraBehavior *b, s32 arg,
                                   void *space, const Vec4 *pos,
                                   const Vec4 *placePos);                       /* 0x001ad110 */

#endif /* CURATED_CAMERA_BEHAVIOR_H */

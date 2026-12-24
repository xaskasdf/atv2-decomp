/* simple_follow_cam.h - SimpleFollowCam (TU SimpleFollowCam.cpp,
 * 0x2ffc00-0x302f6f), for the curated TUs.
 *
 * The chase camera behaviour. It follows its target (a rigid body's
 * model, else a node) from one of its presets - an angle around and one
 * above it, a distance, a field of view, how far ahead it looks - read
 * from a parameter file. Each frame the look-at runs ahead of the target
 * by its speed, swung by its turning; the camera sits behind along the
 * preset's angles, pulled back while the target reverses; both are eased
 * coordinate by coordinate (CamFilter) and a ray from the target keeps
 * the camera out of the static objects. The pad turns it around the
 * target, zooms and widens it.
 */
#ifndef CURATED_SIMPLE_FOLLOW_CAM_H
#define CURATED_SIMPLE_FOLLOW_CAM_H

#include "curated/camera_behavior.h"    /* CameraBehavior, CameraState, CameraInput,
                                           CamFilter */
#include "curated/collision_object.h"   /* CollisionObject */

/* a preset (0x90 B), a "Preset<n>" section of the parameter file */
typedef struct FollowPreset {
    s32         id;                 /* +0x00 "ID" */
    char        name[0x20];         /* +0x04 "Name" */
    float       angleY;             /* +0x24 "AngleY": around, radians (degrees in the file) */
    float       angleX;             /* +0x28 "AngleX": above */
    float       followDist;         /* +0x2c "FollowingDistance" */
    float       fov;                /* +0x30 "FOV" */
    float       revAngleX;          /* +0x34 "ReverseAngleXOffset" */
    float       revFollow;          /* +0x38 "ReverseFollowingOffset" */
    float       revLookAhead;       /* +0x3c "ReverseLookAheadOffset" */
    float       switchSpeed;        /* +0x40 "ForwardReverseSwitchSpeed" */
    s32         cycle;              /* +0x44 "CycleThruThisPreset" */
    s32         filter;             /* +0x48 "FilterThisPreset" */
    float       lookAhead;          /* +0x4c "LookAheadDistance" */
    s32         lookBack;           /* +0x50 "IsLookBackCam": it looks behind the target */
    float       cameraSwing;        /* +0x54 "CameraSwing" */
    float       lookSwing;          /* +0x58 "LookSwing" */
    float       minFollowDist;      /* +0x5c "MinFollowingDistance" */
    float       maxFollowDist;      /* +0x60 "MaxFollowingDistance" */
    float       minFov;             /* +0x64 "MinFOV" */
    float       maxFov;             /* +0x68 "MaxFOV" */
    u8          pad6c[4];
    Vec4        lookFilters;        /* +0x70 "LookFilters": the look-at's times */
    Vec4        posFilters;         /* +0x80 "PosFilters": the position's */
} FollowPreset;

/* SimpleFollowCam (vtable 0x45f8d0 : CameraBehavior, 0xf0 B) */
typedef struct SimpleFollowCam {
    CameraBehavior base;            /* +0x00 */
    float       dist;               /* +0x04 the following distance this frame */
    float       angleY;             /* +0x08 around the target (the preset's less the pad's,
                                       swung by the turning) */
    float       angleX;             /* +0x0c above it */
    float       fov;                /* +0x10 the preset's (80) */
    float       cameraSwing;        /* +0x14 (1) */
    float       lookSwing;          /* +0x18 (1) */
    PhysicsRigidBody *target;       /* +0x1c followed (its model), else node */
    SoultreeNode *node;             /* +0x20 (its velocity from its moves) */
    CollisionObject *ray;           /* +0x24 a DynamicRayCollisionObject from the target to
                                       the camera (Place's) */
    CamFilter  *look[3];            /* +0x28 the look-at's x, y, z */
    CamFilter  *pos[3];             /* +0x34 the position's */
    CamFilter  *field_40[3];        /* +0x40 (0.4 over 0.3; not used) */
    CamFilter  *fovFilter;          /* +0x4c */
    CamFilter  *rollFilter;         /* +0x50 */
    float       distOffset;         /* +0x54 the pad's: zoomed */
    float       yawOffset;          /* +0x58 turned around */
    float       pitchOffset;        /* +0x5c turned above */
    float       fovOffset;          /* +0x60 widened */
    float       saved[4];           /* +0x64 the pad's offsets kept by SaveOffsets */
    float       revAngle;           /* +0x74 the reverse offsets, eased in while the target
                                       reverses */
    float       revDist;            /* +0x78 */
    float       revLook;            /* +0x7c */
    float       reverseSpeed;       /* +0x80 Init's: reversing faster than this */
    float       speed;              /* +0x84 ft/s (Set's mph): the look-ahead's full speed */
    float       height;             /* +0x88 the look-at above the target (3) */
    u8          pad8c[4];
    Vec4        prevPos;            /* +0x90 node's last position (the origin: none) */
    Vec4        prevDir;            /* +0xa0 its last heading */
    Vec4        hitPoint;           /* +0xb0 where the ray hit */
    Vec4        hitNormal;          /* +0xc0 */
    s32         preset;             /* +0xd0 the current one */
    s32         presetCount;        /* +0xd4 */
    FollowPreset *presets;          /* +0xd8 */
    s32         snap;               /* +0xdc the filters jump to their targets next frame */
    s32         noPitchDown;        /* +0xe0 the pad cannot lower it */
    s32         hit;                /* +0xe4 the ray hit a static object */
    s32         presetKind;         /* +0xe8 the screen layout, the sections Load reads: 0 one
                                       player "Preset%d", 1 split "%dh", 2 "%dv", else
                                       four "%dq" */
    u8          padec[4];
} SimpleFollowCam;

/* SimpleFollowCam's own slots (byte offsets; CameraBehavior's to 0x14) */
#define SFC_SLOT_PLACE          0x18    /* 4 (const Vec4 *pos, void *space): the ray */
#define SFC_SLOT_SELECT_PRESET  0x1c    /* 5 (s32 id, s32 save, s32 restore): the old index */
#define SFC_SLOT_NEXT_PRESET    0x20    /* 6 */
#define SFC_SLOT_PREV_PRESET    0x24    /* 7 */
#define SFC_SLOT_CHECK_POS      0x28    /* 8 (Vec4 *pos, s32, s32): 1 */
#define SFC_SLOT_GROUND_OFFSET  0x2c    /* 9 (const Vec4 *p): float, 0 */
#define SFC_SLOT_UPDATE_ANGLES  0x30    /* 10 (float swing) */
#define SFC_SLOT_GET_LOOK_AT    0x34    /* 11 (Vec4 *ret, ...) */
#define SFC_SLOT_LOAD           0x38    /* 12 (const char *file): 0 on failure */

SimpleFollowCam *SimpleFollowCam_ctor(SimpleFollowCam *self);                   /* 0x002ffc50 */
SimpleFollowCam *SimpleFollowCam_dtor(SimpleFollowCam *self, short flag);       /* 0x002ffd80 */
int   SimpleFollowCam_Init(SimpleFollowCam *self, const Vec4 *pos, void *space, s32 count,
                           const FollowPreset *presets, const char *file, s32 place, s32 kind,
                           SimpleFollowCam *copyFrom, float fovTime, float rollTime,
                           float reverseSpeed);                                 /* 0x002fff00 */
void  SimpleFollowCam_Place(SimpleFollowCam *self, const Vec4 *pos, void *space); /* 0x00300410 */
s32   SimpleFollowCam_SelectPreset(SimpleFollowCam *self, s32 id, s32 save, s32 restore); /* 0x00300520 */
s32   SimpleFollowCam_GetPresetId(SimpleFollowCam *self);                       /* 0x003005f0 */
void  SimpleFollowCam_NextPreset(SimpleFollowCam *self);                        /* 0x00300610 */
void  SimpleFollowCam_PrevPreset(SimpleFollowCam *self);                        /* 0x003006c0 */
void  SimpleFollowCam_SaveOffsets(SimpleFollowCam *self);                       /* 0x00300730 */
void  SimpleFollowCam_RestoreOffsets(SimpleFollowCam *self);                    /* 0x00300760 */
void  SimpleFollowCam_ClearOffsets(SimpleFollowCam *self);                      /* 0x00300790 */
void  SimpleFollowCam_Set(SimpleFollowCam *self, PhysicsRigidBody *target, float height,
                          float mph);                                           /* 0x003007b0 */
void  SimpleFollowCam_Input(SimpleFollowCam *self, const CameraInput *in);      /* 0x003007e0 */
void  SimpleFollowCam_GetView(SimpleFollowCam *self, s32 *lookSet, float dt, Vec4 *pos,
                              Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                              float *roll);                                     /* 0x003009b0 */
void  SimpleFollowCam_Enter(SimpleFollowCam *self, const CameraState *from, s32 arg); /* 0x00301160 */
void  SimpleFollowCam_Leave(SimpleFollowCam *self, CameraState *state);         /* 0x003011a0 */
int   SimpleFollowCam_TakeState(SimpleFollowCam *self, const CameraState *from); /* 0x00301220 */
void  SimpleFollowCam_SetPreset(SimpleFollowCam *self, s32 i);                  /* 0x00301560 */
void  SimpleFollowCam_SetLookFilters(SimpleFollowCam *self, const float *values,
                                     const float *times);                       /* 0x00301680 */
void  SimpleFollowCam_SetPosFilters(SimpleFollowCam *self, const float *values,
                                    const float *times);                        /* 0x00301820 */
int   SimpleFollowCam_CheckPos(SimpleFollowCam *self, Vec4 *pos, s32 a, s32 b);  /* 0x003019c0 */
float SimpleFollowCam_GroundOffset(SimpleFollowCam *self, const Vec4 *p);       /* 0x003019d0 */
float SimpleFollowCam_GetFov(SimpleFollowCam *self);                            /* 0x003019e0 */
int   SimpleFollowCam_UpdateReverse(SimpleFollowCam *self, const Vec4 *dir, const Vec4 *vel,
                                    float speed);                               /* 0x00301a50 */
void  SimpleFollowCam_UpdateAngles(SimpleFollowCam *self, float swing);         /* 0x00301d60 */
void  SimpleFollowCam_GetLookAt(Vec4 *ret, SimpleFollowCam *self, const Vec4 *tpos,
                                const Vec4 *tdir, const Vec4 *vel, s32 reversing,
                                float speed, float fovRatio, float swing);      /* 0x00301ea0 */
struct V4 SimpleFollowCam_GetPosition(SimpleFollowCam *self, Vec4 offset, Vec4 tpos, Vec4 tdir,
                                      Vec4 look, Vec4 side, Vec4 vel);          /* 0x00302380 */
void  SimpleFollowCam_Filter(SimpleFollowCam *self, Vec4 *pos, Vec4 *look, float *fov,
                             float *roll, float dt);                            /* 0x00302600 */
int   SimpleFollowCam_Load(SimpleFollowCam *self, const char *file);            /* 0x003029a0 */
int   SimpleFollowCam_Copy(SimpleFollowCam *self, const SimpleFollowCam *from); /* 0x00302eb0 */

#endif /* CURATED_SIMPLE_FOLLOW_CAM_H */

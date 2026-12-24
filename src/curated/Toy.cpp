/* Toy.cpp - curated reconstruction of TU "Toy.cpp" (0x23bbe0-0x244abf,
 * asserts at 0x42ec60): the level's toys (see curated/toy.h): the dynamic
 * models, triggers and their actions, particle emitters, camera facing
 * objects and segmented cords a level's toy file adds to the scene.
 * UIWidgets.cpp ends before it; QuadzillaEventTag.cpp follows.
 *
 * In full: the dynamic models (0x23bbe0-0x23dd8f), the trigger actions
 * (0x23dd90-0x23fc8f), the triggers (0x23fc90-0x240daf), the particle
 * emitters, camera facing objects and segmented cords
 * (0x240dd0-0x2447ff) and DynamicArray.h's methods for ints
 * (0x244810-0x244abf).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/toy.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/motion.h"             /* g_motionLibrary, MotionLibrary_Find */
#include "curated/search_node.h"        /* SearchNode */
#include "curated/psx_render.h"         /* Mem_*, snprintf, stricmp */
#include "curated/psx_audio.h"          /* PSXAudio_CreateSound */
#include "curated/game.h"               /* Game: the sound world */
#include "curated/water.h"              /* WaterAction_Show/Hide */
#include "curated/tokenizer.h"
#include "curated/particle_emitter.h"   /* the emitter kinds, PE_SLOT_* */
#include "curated/particle_physics.h"   /* SegmentedCord */
#include "curated/psx_file_io.h"        /* SplitPath */
#include "curated/camera.h"             /* Camera */
#include "curated/fog.h"                /* Vec4_RotateAbout */
#include "curated/vec4_make.h"

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern u32   strcspn(const char *s, const char *reject);                        /* 0x0036fb18 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern char *strtok(char *s, const char *delims);                               /* 0x00371398 */
extern "C" int   atoi(const char *s);                                               /* 0x00369570 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern float sqrtf(float x);                                                    /* VU0 rsqrt */
extern float FastAcosPrecise(float x);                                          /* 0x001ab720 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0 */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, const Vec4 *p);  /* 0x001657c0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode,
                                             s32 keep, s32 exact);              /* 0x00164f60 */
extern void  SoultreeObject_Hide(SoultreeNode *self);                            /* 0x00166950 */
extern void  SoultreeObject_Show(SoultreeNode *self);                            /* 0x00166970 */
extern float RenderableObject_ExchangeW190(RenderableObject *self, float w);    /* 0x001b42e0 */
extern int   Orientation_ToVectors(Vec4 *fwd, Vec4 *up, float yaw, float pitch, float roll); /* 0x00141150 */
extern void  SoultreeObject_SetPosition(SoultreeObject *self, const Vec4 *p);   /* 0x00165800 */
extern void  SoultreeObject_SetOrientation(SoultreeObject *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode); /* 0x00168080 */

static const char kFile[] = "Toy.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
u32 g_defaultQuad[4];                               /* 0x004a7b10 */

#define DYNMODEL_TEMPDATA_VTABLE    (DynamicModelTempData_vtable)
#define PROCEDURAL_TEMPDATA_VTABLE  (ProceduralTempData_vtable)
#define KEYFRAMED_TEMPDATA_VTABLE   (KeyFramedTempData_vtable)
#define BASIC_DYNMODEL_VTABLE       (BasicDynamicModel_vtable)
#define KEYFRAMED_MODEL_VTABLE      (KeyFramedModel_vtable)
#define PROCEDURAL_MODEL_VTABLE     (ProceduralModel_vtable)
#define DYNAMIC_MODELS_VTABLE       (DynamicModels_vtable)
#define BASIC_TRIGACT_VTABLE        ((void **)BasicTriggerAction_vtable)
#define ANIMATION_TRIGACT_VTABLE    (AnimationTriggerAction_vtable)
#define SEQUENCE_TRIGACT_VTABLE     (AnimationSequenceChangeTriggerAction_vtable)
#define RESET_TRIGACT_VTABLE        (ResetAnimationTriggerAction_vtable)
#define HIDE_TRIGACT_VTABLE         (HideAnimationTriggerAction_vtable)
#define ENABLE_TRIGACT_VTABLE       (EnableTriggerAction_vtable)
#define ANIM_TEXMAP_TRIGACT_VTABLE  (AnimatedTexMapTriggerAction_vtable)
#define SOUND_TRIGACT_VTABLE        (SoundTriggerAction_vtable)
#define STOP_SOUND_TRIGACT_VTABLE   (StopSoundTriggerAction_vtable)
#define PHYSICS_TRIGACT_VTABLE      (PhysicsObjectTriggerAction_vtable)
#define SHADER_PASS_TRIGACT_VTABLE  (ShaderPassTriggerAction_vtable)
#define PARTICLES_TRIGACT_VTABLE    (ParticlesTriggerAction_vtable)
#define BASIC_TRIGGER_VTABLE        (BasicTrigger_vtable)
#define TRIGGERS_VTABLE             (Triggers_vtable)
#define EMITTER_TEMPDATA_VTABLE     (ParticleEmitterTempData_vtable)
#define SCENE_EMITTER_VTABLE        (SceneParticleEmitter_vtable)
#define PARTICLE_EMITTERS_VTABLE    (ParticleEmitters_vtable)
#define CAMERA_FACING_VTABLE        (CameraFacingObjects_vtable)
#define CORD_TEMPDATA_VTABLE        (SegmentedCordTempData_vtable)
#define SCENE_CORD_VTABLE           (SceneSegmentedCord_vtable)
#define SEGMENTED_CORDS_VTABLE      (SegmentedCords_vtable)
#define VCALL(o, vp, slot, T)   VIRTUAL_CALL(o, vp, slot, T)
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)
#define DEG2RAD                 0.01745329f
#define PI                      3.1415927f

/* the vector header (static initializer 0x44f9d0, not yet curated) */
#include "curated/v4.h"
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7b10 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7b20 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7b30 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7b40 */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* src into dst, max characters at most (inlined) */
#define Str_CopyMax(dst, src, max) \
    do { \
    s32 n = strlen((src)); \
 \
    n = (n > (max)) ? (max) : n; \
    strncpy((dst), (src), n); \
    (dst)[n] = '\0'; \
    } while (0)

/* the same into a buffer of size bytes: the size in the count's variable
   first (a block: a do-while would align its branch target) */
#define Str_CopySize(dst, src, size) \
    { \
        s32 n = (size); \
        s32 len = strlen((src)); \
 \
        if (n - 1 < len) \
            len = n - 1; \
        n = len; \
        strncpy((dst), (src), n); \
        (dst)[n] = '\0'; \
    }

/* name's part before its '.' (50 characters at most) (inlined twice) */
static inline void Str_CopyStem(char *dst, const char *name)
{
    s32 n = strcspn(name, ".");

    n = (n < 0x32) ? n : 0x32;
    strncpy(dst, name, n);
    dst[n] = '\0';
}

/* s's last '.' (NULL without one) (inlined) */
static inline char *Str_LastDot(char *s)
{
    char *dot;

    return strrchr(s, '.');
}

/* name's extension cut off: the bytes from its last '.' cleared
   (inlined) */
static inline void Str_CutExtension(char *name)
{
    char *dot = Str_LastDot(name);

    if (dot != NULL)
        memset(dot, 0, strlen(dot));
}

/* an angle in degrees as radians in -pi .. pi (one wrap) (inlined three
   times) */
static inline float Deg_ToRad(const float &deg)
{
    float r = DEG2RAD * deg;

    if (r > PI)
        return r - 2.0f * PI;
    if (r < -PI)
        return 2.0f * PI + r;
    return r;
}

/* ---- the dynamic models' values ---- */

/* 0x0023bbe0 (132 B) */
DynamicModelTempData *DynamicModelTempData_ctor(DynamicModelTempData *self)
{
    self->vptr = DYNMODEL_TEMPDATA_VTABLE;
    Str_CopyMax(self->name, "none", 0x103);
    self->isGlobal = 0;
    self->useLighting = 1;
    self->startingZone = 1;
    return self;
}

/* 0x0023bc70 (76 B) */
DynamicModelTempData *DynamicModelTempData_dtor(DynamicModelTempData *self, short flag)
{
    if (self != NULL) {
        self->vptr = DYNMODEL_TEMPDATA_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023bcc0 (132 B) vtable slot 0: the shared values; "StartingZone"
   from 1. 1 */
int DynamicModelTempData_Read(DynamicModelTempData *self, ParameterBlock *pb)
{
    ParameterBlock_GetInt(pb, "IsGlobal", 0, &self->isGlobal);
    ParameterBlock_GetInt(pb, "UseLighting", 1, &self->useLighting);
    ParameterBlock_GetInt(pb, "StartingZone", 1, &self->startingZone);
    self->startingZone--;
    return 1;
}

/* 0x0023bd50 (188 B) */
ProceduralTempData *ProceduralTempData_ctor(ProceduralTempData *volatile self)
{
    DynamicModelTempData_ctor(&self->base);
    self->base.vptr = PROCEDURAL_TEMPDATA_VTABLE;
    Str_CopyMax(self->path, "none", 0x103);
    self->fps = 0.0f;
    self->lagDistance = 0;
    self->frontWheelsTurn = 0;
    self->pathIsLevel = 1;
    self->driveOnSoultrees = 1;
    self->tireCount = 0;
    self->triggersTriggers = 0;
    return self;
}

/* 0x0023be10 (360 B) vtable slot 0: the car's model ("SLT"), path
   ("VUE") and driving. 1 */
int ProceduralTempData_Read(ProceduralTempData *self, ParameterBlock *pb)
{
    char file[0x110];

    DynamicModelTempData_Read(&self->base, pb);
    ParameterBlock_GetString(pb, "SLT", "none", file, 0x104);
    Str_CopyStem(self->base.name, file);
    ParameterBlock_GetString(pb, "VUE", "none", self->path, -1);
    ParameterBlock_GetFloat(pb, "FPS", 0.0f, &self->fps);
    ParameterBlock_GetInt(pb, "LagDistance", 0, &self->lagDistance);
    ParameterBlock_GetInt(pb, "FrontWheelsTurn", 0, &self->frontWheelsTurn);
    ParameterBlock_GetInt(pb, "PathIsLevel", 1, &self->pathIsLevel);
    ParameterBlock_GetInt(pb, "DriveOnSoultrees", 1, &self->driveOnSoultrees);
    ParameterBlock_GetInt(pb, "NumberOfTires", 0, &self->tireCount);
    ParameterBlock_GetInt(pb, "NeedsToTriggerTriggers", 0, &self->triggersTriggers);
    return 1;
}

/* 0x0023bf80 (60 B) */
KeyFramedTempData *KeyFramedTempData_ctor(KeyFramedTempData *self)
{
    DynamicModelTempData_ctor(&self->base);
    self->base.vptr = KEYFRAMED_TEMPDATA_VTABLE;
    self->useCollision = 1;
    return self;
}

/* 0x0023bfc0 (184 B) vtable slot 0: the character ("MCF"). 1 */
int KeyFramedTempData_Read(KeyFramedTempData *self, ParameterBlock *pb)
{
    char file[0x110];

    DynamicModelTempData_Read(&self->base, pb);
    ParameterBlock_GetString(pb, "MCF", "none", file, 0x104);
    Str_CopyStem(self->base.name, file);
    ParameterBlock_GetInt(pb, "UseCollision", 1, &self->useCollision);
    return 1;
}

/* the values deleted (KeyFramedTempData's inline dtor) */
static inline void KeyFramedTempData_Delete(KeyFramedTempData *d)
{
    if (d != NULL) {
        d->base.vptr = KEYFRAMED_TEMPDATA_VTABLE;
        DynamicModelTempData_dtor(&d->base, 0);
        Mem_Delete(d);
    }
}

/* the values deleted (ProceduralTempData's inline dtor) */
static inline void ProceduralTempData_Delete(ProceduralTempData *d)
{
    if (d != NULL) {
        d->base.vptr = PROCEDURAL_TEMPDATA_VTABLE;
        DynamicModelTempData_dtor(&d->base, 0);
        Mem_Delete(d);
    }
}

/* ---- the dynamic models ---- */

/* 0x0023c080 (116 B) at the origin */
BasicDynamicModel *BasicDynamicModel_ctor(BasicDynamicModel *self)
{
    self->vptr = BASIC_DYNMODEL_VTABLE;
    VU0_SET_DEFAULT(&self->offset);
    VU0_SET_DEFAULT(&self->look);
    VU0_SET_DEFAULT(&self->up);
    self->visSpace = NULL;
    self->collSpace = NULL;
    self->kind = 0;
    self->offset = s_origin;
    self->look = s_origin;
    self->up = s_origin;
    self->yaw = 0.0f;
    self->roll = 0.0f;
    self->pitch = 0.0f;
    self->soundCount = 0;
    self->sounds = NULL;
    self->loopSounds = NULL;
    return self;
}

/* 0x0023c100 (220 B) vtable slot 0: the sounds freed, the loops
   released */
BasicDynamicModel *BasicDynamicModel_dtor(BasicDynamicModel *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = BASIC_DYNMODEL_VTABLE;
        if (self->sounds != NULL) {
            for (i = 0; i < self->soundCount; i++)
                if (self->sounds[i] != NULL)
                    Mem_Delete(self->sounds[i]);
            Mem_FreeUntagged(self->sounds);
            self->sounds = NULL;
        }
        if (self->loopSounds != NULL) {
            VIRTUAL_CALL(&(self->loopSounds)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
                &self->loopSounds->base);
            self->loopSounds = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023c1e0 (424 B) vtable slot 1: the placement ("Look", "Up",
   "Offset", "Yaw", "Pitch", "Roll") and the sounds an animation plays
   ("NumberOfSounds"; one that does not read is dropped). 1 */
int BasicDynamicModel_Read(BasicDynamicModel *self, ParameterBlock *pb)
{
    TriggeredAnimObjectSound *s;
    s32 i;

    ParameterBlock_GetVector(pb, "Look", &s_origin.x, &self->look.x);
    ParameterBlock_GetVector(pb, "Up", &s_origin.x, &self->up.x);
    ParameterBlock_GetVector(pb, "Offset", &s_origin.x, &self->offset.x);
    ParameterBlock_GetFloat(pb, "Yaw", 0.0f, &self->yaw);
    ParameterBlock_GetFloat(pb, "Pitch", 0.0f, &self->pitch);
    ParameterBlock_GetFloat(pb, "Roll", 0.0f, &self->roll);
    ParameterBlock_GetInt(pb, "NumberOfSounds", 0, &self->soundCount);
    if (self->soundCount > 0)
        self->sounds = (TriggeredAnimObjectSound **)Mem_Alloc(self->soundCount << 2, kFile, 0xb6);
    for (i = 0; i < self->soundCount; i++) {
        s = (TriggeredAnimObjectSound *)Mem_New(0x114, kFile, 0xba);
        if (s != NULL)
            s = TriggeredAnimObjectSound_ctor(s);
        self->sounds[i] = s;
        if (TriggeredAnimObjectSound_Read(self->sounds[i], pb, i) == 0) {
            Mem_Delete(self->sounds[i]);
            self->sounds[i] = NULL;
        }
    }
    return 1;
}

/* 0x0023c390 (304 B) */
KeyFramedModel *KeyFramedModel_ctor(KeyFramedModel *volatile self)
{
    BasicDynamicModel_ctor(&self->base);
    self->base.vptr = KEYFRAMED_MODEL_VTABLE;
    self->motionCount = 0;
    self->motions = NULL;
    self->sequenceCount = 0;
    self->sequenceLengths = NULL;
    self->probabilities = NULL;
    self->loop = NULL;
    self->active = NULL;
    self->startActive = NULL;
    self->startSequence = 0;
    self->sequence = 0;
    self->nextSequence = -1;
    self->step = 0;
    self->nextStep = 0;
    self->blend = NULL;
    self->changeMotion = 1;
    self->elapsed = 0.0f;
    self->sequences = NULL;
    self->sequenceNames = NULL;
    Str_CopyMax(self->refName, "none", 0x103);
    self->character = NULL;
    self->data = NULL;
    self->charMotions = NULL;
    return self;
}

/* an array freed (inlined seven times) */
static inline void FreeArray(void **array)
{
    if (*array != NULL) {
        Mem_FreeUntagged(*array);
        *array = NULL;
    }
}

/* 0x0023c4c0 (660 B) vtable slot 0 */
KeyFramedModel *KeyFramedModel_dtor(KeyFramedModel *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = KEYFRAMED_MODEL_VTABLE;
        if (self->motions != NULL) {
            for (i = 0; i < self->motionCount; i++)
                if (self->motions[i] != NULL)
                    Mem_FreeUntagged(self->motions[i]);
            Mem_FreeUntagged(self->motions);
            self->motions = NULL;
        }
        FreeArray((void **)&self->sequenceLengths);
        if (self->sequences != NULL) {
            for (i = 0; i < self->sequenceCount; i++)
                if (self->sequences[i] != NULL)
                    Mem_FreeUntagged(self->sequences[i]);
            Mem_FreeUntagged(self->sequences);
            self->sequences = NULL;
        }
        if (self->probabilities != NULL) {
            for (i = 0; i < self->sequenceCount; i++)
                if (self->probabilities[i] != NULL)
                    Mem_FreeUntagged(self->probabilities[i]);
            Mem_FreeUntagged(self->probabilities);
            self->probabilities = NULL;
        }
        FreeArray((void **)&self->loop);
        FreeArray((void **)&self->startActive);
        FreeArray((void **)&self->active);
        FreeArray((void **)&self->blend);
        if (self->sequenceNames != NULL) {
            for (i = 0; i < self->sequenceCount; i++)
                if (self->sequenceNames[i] != NULL)
                    Mem_FreeUntagged(self->sequenceNames[i]);
            Mem_FreeUntagged(self->sequenceNames);
            self->sequenceNames = NULL;
        }
        if (self->data != NULL) {
            KeyFramedTempData_Delete(self->data);
            self->data = NULL;
        }
        FreeArray((void **)&self->charMotions);
        BasicDynamicModel_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a comma list of ints into out[count]; "none" fills it with def
   (inlined twice) */
static inline void ReadIntList(ParameterBlock *pb, const char *key, s32 *out, s32 count, s32 def)
{
    char text[0x110];
    char *t;
    s32 i;

    ParameterBlock_GetString(pb, key, "none", text, 0x104);
    if (strcmp(text, "none") != 0) {
        t = strtok(text, ",");
        for (i = 0; t != NULL && i < count; i++) {
            out[i] = atoi(t);
            t = strtok(NULL, ",");
        }
    } else {
        for (i = 0; i < count; i++)
            out[i] = def;
    }
}

/* ReadIntList into the caller's buffers (inlined) */
#define ReadIntList_In(text, pb, key, out, count, def) \
    do { \
    char *t; \
    s32 j; \
 \
    ParameterBlock_GetString((pb), (key), "none", (text), 0x104); \
    if (strcmp((text), "none") != 0) { \
        t = strtok((text), ","); \
        for (j = 0; t != NULL && j < (count); j++) { \
            (out)[j] = atoi(t); \
            t = strtok(NULL, ","); \
        } \
    } else { \
        for (j = 0; j < (count); j++) \
            (out)[j] = (def); \
    } \
    } while (0)

#define ReadIntList_In2(text, pb, key, out, count, def) \
    do { \
    char *t; \
    s32 j; \
    s32 k; \
 \
    ParameterBlock_GetString((pb), (key), "none", (text), 0x104); \
    if (strcmp((text), "none") != 0) { \
        t = strtok((text), ","); \
        for (j = 0; t != NULL && j < (count); j++) { \
            (out)[j] = atoi(t); \
            t = strtok(NULL, ","); \
        } \
    } else { \
        for (k = 0; k < (count); k++) \
            (out)[k] = (def); \
    } \
    } while (0)

/* 0x0023c760 (1632 B) vtable slot 1: "ReferenceName", the motions
   ("NumberOfMotions", "MotionToPlay<n>"), the sequences
   ("NumberOfSequences" and per sequence its length, motions,
   probabilities, blend, loop, active and name), the shared values, the
   looping sounds and the character's values */
void KeyFramedModel_Read(KeyFramedModel *self, ParameterBlock *pb)
{
    char key[0x110];
    char text[0x110];
    SoundList *l;
    KeyFramedTempData *d;
    s32 i;

    ParameterBlock_GetString(pb, "ReferenceName", "none", self->refName, 0x104);
    ParameterBlock_GetInt(pb, "NumberOfMotions", 0, &self->motionCount);
    if (self->motionCount > 0) {
        self->motions = (char **)Mem_Alloc(self->motionCount << 2, kFile, 0x130);
        for (i = 0; i < self->motionCount; i++) {
            self->motions[i] = (char *)Mem_Alloc(0x104, kFile, 0x133);
            snprintf(key, 0x104, "MotionToPlay%d", i + 1);
            ParameterBlock_GetString(pb, key, "none", self->motions[i], 0x104);
        }
    }
    ParameterBlock_GetInt(pb, "NumberOfSequences", 1, &self->sequenceCount);
    if (self->sequenceCount > 0) {
        self->sequenceLengths = (s32 *)Mem_Alloc(self->sequenceCount << 2, kFile, 0x13c);
        self->sequences = (s32 **)Mem_Alloc(self->sequenceCount << 2, kFile, 0x13d);
        self->probabilities = (s32 **)Mem_Alloc(self->sequenceCount << 2, kFile, 0x13e);
        self->blend = (s32 *)Mem_Alloc(self->sequenceCount << 2, kFile, 0x13f);
        self->loop = (s32 *)Mem_Alloc(self->sequenceCount << 2, kFile, 0x140);
        self->active = (s32 *)Mem_Alloc(self->sequenceCount << 2, kFile, 0x141);
        self->sequenceNames = (char **)Mem_Alloc(self->sequenceCount << 2, kFile, 0x142);
    }
    for (i = 0; i < self->sequenceCount; i++) {
        snprintf(key, 0x104, "NumberInSequence%d", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &self->sequenceLengths[i]);
        self->sequences[i] = (s32 *)Mem_Alloc(self->sequenceLengths[i] << 2, kFile, 0x14a);
        snprintf(key, 0x104, "MotionSequence%d", i + 1);
        ReadIntList_In2(text, pb, key, self->sequences[i], self->sequenceLengths[i], 1);
        self->probabilities[i] = (s32 *)Mem_Alloc(self->sequenceLengths[i] << 2, kFile, 0x15d);
        snprintf(key, 0x104, "ProbabilityList%d", i + 1);
        ReadIntList_In(text, pb, key, self->probabilities[i], self->sequenceLengths[i], 100);
        snprintf(key, 0x104, "BlendSequence%d", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &self->blend[i]);
        snprintf(key, 0x104, "LoopSequence%d", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &self->loop[i]);
        snprintf(key, 0x104, "SequenceActive%d", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &self->active[i]);
        self->sequenceNames[i] = (char *)Mem_Alloc(0x104, kFile, 0x179);
        snprintf(key, 0x104, "NameOfSequence%d", i + 1);
        ParameterBlock_GetString(pb, key, "none", self->sequenceNames[i], 0x104);
    }
    BasicDynamicModel_Read(&self->base, pb);
    l = (SoundList *)Mem_New(0x38, kFile, 0x181);
    if (l != NULL)
        l = ContinuousAnimObjectSounds_ctor(l, 1);
    self->base.loopSounds = l;
    if (VCALL(self->base.loopSounds, base.vptr, SOUNDLIST_SLOT_LOAD,
              int (*)(SoundList *, ParameterBlock *))(self->base.loopSounds, pb) == 0) {
        VIRTUAL_CALL(&(self->base.loopSounds)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
            &self->base.loopSounds->base);
        self->base.loopSounds = NULL;
    }
    d = (KeyFramedTempData *)Mem_New(0x118, kFile, 0x187);
    if (d != NULL)
        d = KeyFramedTempData_ctor(d);
    self->data = d;
    VCALL(&self->data->base, vptr, 0x08, int (*)(KeyFramedTempData *, ParameterBlock *))(self->data,
                                                                                        pb);
}

/* a and b the same place (x, y, z) (inlined) */
static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* p's virtual base (the pointer p starts with), NULL for NULL (inlined) */
static inline void *VBase_Of(void *p)
{
    if (p != NULL)
        p = *(void **)p;
    return p;
}

/* 0x0023cdc0 (1520 B) vtable slot 2: the character ("<name>.mcf" with
   its "<name>.col") in its starting zone, the bounds a sphere, placed
   (the look and up, else the angles), its motions, a child of the toys;
   the first active sequence's first motion started (stopped when that
   sequence is not active). Its values freed; the sounds loaded in the
   scene's group. 0 (all freed) when it does not load */
int KeyFramedModel_Create(KeyFramedModel *self, BasicScene *scene)
{
    char mcf[0x110];
    char col[0x110];
    Vec4 look, up;
    CollisionCharacter *c;
    SoultreeNode *model;
    s32 i;

    snprintf(mcf, 0x104, "%s.mcf", self->data->base.name);
    snprintf(col, 0x104, "%s.col", self->data->base.name);
    self->base.visSpace = scene->visSpaces[self->data->base.startingZone];
    self->base.collSpace = scene->collSpaces[self->data->base.startingZone];
    c = (CollisionCharacter *)Mem_New(0x2f0, kFile, 0x19e);
    if (c != NULL)
        c = CollisionCharacter_ctor(c, 1, 1);
    self->character = c;
    if (CollisionCharacter_Load(self->character, mcf, col, NULL, 1, 1, self->data->useCollision,
                                self->data->base.useLighting) == NULL) {
        Scene_Unhandled();
        VIRTUAL_CALL(self->character->vbase, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
            self->character->vbase);
        self->character = NULL;
        KeyFramedTempData_Delete(self->data);
        self->data = NULL;
        return 0;
    }
    BIT_OF(self->character->model->flags150, 0, 3) = 1;
    BIT_OF(self->character->model->flags150, 0, 4) = 1;
    Vec4_Default(&look);
    Vec4_Default(&up);
    if (Vec4_Equal3(&self->base.look, &s_origin) != false) {
        Orientation_ToVectors(&look, &up, Deg_ToRad(self->base.yaw), Deg_ToRad(self->base.pitch),
                              Deg_ToRad(self->base.roll));
    } else {
        look = self->base.look;
        up = self->base.up;
    }
    model = self->character->model;
    SoultreeObject_SetPosition(model, &self->base.offset);
    SoultreeObject_SetOrientation(self->character->model, &look, &up, 0, 1, 0);
    if (self->motionCount > 0) {
        self->charMotions = (CharacterMotion **)Mem_Alloc(self->motionCount << 2, kFile, 0x1bf);
        for (i = 0; i < self->motionCount; i++)
            self->charMotions[i] = Character_AddMotion(
                (Character *)self->character,
                MotionLibrary_Find(g_motionLibrary, self->motions[i], 1));
    }
    CollisionCharacter_InsertInSpace(self->character, self->base.visSpace, self->base.collSpace,
                                     2);
    GameObject_AddChild(&scene->dynamicModels->base,
                        (GameObject *)VBase_Of(self->character), 2);
    self->sequence = 0;
    self->step = 0;
    for (i = 0; i < self->sequenceCount; i++) {
        if (self->active[i] == 1) {
            self->sequence = i;
            break;
        }
    }
    Character_SetMotion((Character *)self->character, KeyFramedModel_CurrentMotion(self));
    Character_Update((Character *)self->character, 0.0f, 0, NULL);
    if (self->active[self->sequence] == 0)
        ((Character *)self->character)->field_10 = 1;
    CollisionCharacter_UpdateSearch(self->character);
    self->startActive = (s32 *)Mem_Alloc(self->sequenceCount << 2, kFile, 0x1dd);
    memcpy(self->startActive, self->active, self->sequenceCount << 2);
    self->startSequence = self->sequence;
    KeyFramedTempData_Delete(self->data);
    self->data = NULL;
    for (i = 0; i < self->base.soundCount; i++)
        TriggeredAnimObjectSound_Load(self->base.sounds[i], scene->soundGroup);
    if (self->base.loopSounds != NULL) {
        const char *name = self->refName;

            VCALL(self->base.loopSounds, base.vptr, SOUNDLIST_SLOT_CREATE,
                  int (*)(SoundList *, BasicScene *, SoultreeNode *, const char *, void *))(
                self->base.loopSounds, scene, self->character->model, name,
                scene->soundGroup);
    }
    return 1;
}

/* 0x0023d3b0 (56 B) the playing sequence's motion */
CharacterMotion *KeyFramedModel_CurrentMotion(KeyFramedModel *self)
{
    return self->charMotions[self->sequences[self->sequence][self->step] - 1];
}

/* 0x0023d3f0 (56 B) the next sequence's motion */
CharacterMotion *KeyFramedModel_NextMotion(KeyFramedModel *self)
{
    return self->charMotions[self->sequences[self->nextSequence][self->nextStep] - 1];
}

/* 0x0023d430 (132 B) the sequence named name (0 when none is) */
s32 KeyFramedModel_FindSequence(KeyFramedModel *self, const char *name)
{
    s32 i;

    for (i = 0; i < self->sequenceCount; i++)
        if (stricmp(name, self->sequenceNames[i]) == 0)
            return i;
    return 0;
}

/* 0x0023d4c0 (60 B) */
ProceduralModel *ProceduralModel_ctor(ProceduralModel *self)
{
    BasicDynamicModel_ctor(&self->base);
    self->base.vptr = PROCEDURAL_MODEL_VTABLE;
    self->car = NULL;
    self->data = NULL;
    return self;
}

/* 0x0023d500 (160 B) vtable slot 0 */
ProceduralModel *ProceduralModel_dtor(ProceduralModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PROCEDURAL_MODEL_VTABLE;
        if (self->data != NULL) {
            ProceduralTempData_Delete(self->data);
            self->data = NULL;
        }
        BasicDynamicModel_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023d5a0 (196 B) vtable slot 1: the looping sounds and the car's
   values (not the placement: the car starts at the origin's offset) */
void ProceduralModel_Read(ProceduralModel *self, ParameterBlock *pb)
{
    SoundList *l;
    ProceduralTempData *d;

    l = (SoundList *)Mem_New(0x38, kFile, 0x21a);
    if (l != NULL)
        l = ContinuousAnimObjectSounds_ctor(l, 1);
    self->base.loopSounds = l;
    if (VCALL(self->base.loopSounds, base.vptr, SOUNDLIST_SLOT_LOAD,
              int (*)(SoundList *, ParameterBlock *))(self->base.loopSounds, pb) == 0) {
        VIRTUAL_CALL(&(self->base.loopSounds)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
            &self->base.loopSounds->base);
        self->base.loopSounds = NULL;
    }
    d = (ProceduralTempData *)Mem_New(0x234, kFile, 0x220);
    if (d != NULL)
        d = ProceduralTempData_ctor(d);
    self->data = d;
    VCALL(&self->data->base, vptr, 0x08, int (*)(ProceduralTempData *, ParameterBlock *))(
        self->data, pb);
}

/* 0x0023d670 (608 B) vtable slot 2: the car ("<name>.slt", "<name>.col")
   on its path in its starting zone, a child of the toys, its sounds on
   its model; its values freed. 0 (all freed) when it does not load */
int ProceduralModel_Create(ProceduralModel *self, BasicScene *scene)
{
    char slt[0x110];
    char col[0x110];
    ProceduralTempData *d;
    CarProcedural *car;

    snprintf(slt, 0x104, "%s.slt", self->data->base.name);
    snprintf(col, 0x104, "%s.col", self->data->base.name);
    self->base.visSpace = scene->visSpaces[self->data->base.startingZone];
    self->base.collSpace = scene->collSpaces[self->data->base.startingZone];
    car = (CarProcedural *)Mem_New(0x540, kFile, 0x236);
    if (car != NULL)
        car = CarProcedural_ctor(car, 1);
    self->car = car;
    d = self->data;
    if (!(VCALL(self->car, base.vptr, CP_SLOT_CREATE,
              CarProcedural *(*)(CarProcedural *, const char *, char *, struct Terrain *,
                                 const char *, const Vec4 *, s32, s32, float, float, float,
                                 float, float, float, u32, s32, s32))(
            self->car, slt, col, NULL, d->path, &self->base.offset, d->pathIsLevel,
            d->frontWheelsTurn, d->fps, (float)d->lagDistance, 1.0f, 0.0f, 0.0f, 0.0f,
            d->tireCount, d->driveOnSoultrees, d->triggersTriggers))) {
        Scene_Unhandled();
        VIRTUAL_CALL(&(self->car)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->car->base);
        self->car = NULL;
        ProceduralTempData_Delete(self->data);
        self->data = NULL;
        return 0;
    }
    SoultreeObject_InsertInSpace(self->car->model, self->base.visSpace, 2);
    SHAPE_FN(self->car->mesh, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(self->car->mesh);
    CollisionObject_Place(self->car->mesh, self->base.collSpace, 2);
    if (self->car->rayMesh != NULL) {
        SHAPE_FN(self->car->rayMesh, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(
            self->car->rayMesh);
        CollisionObject_Place(self->car->rayMesh, self->base.collSpace, 2);
    }
    GameObject_AddChild(&scene->dynamicModels->base, &self->car->base, 0);
    if (self->base.loopSounds != NULL)
        VCALL(self->base.loopSounds, base.vptr, SOUNDLIST_SLOT_CREATE,
              int (*)(SoundList *, BasicScene *, SoultreeNode *, const char *, void *))(
            self->base.loopSounds, scene, self->car->model, NULL, scene->soundGroup);
    ProceduralTempData_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x0023d8d0 (60 B) */
ToyList *DynamicModels_ctor(ToyList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = DYNAMIC_MODELS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x0023d910 (224 B) vtable slot 0: the models deleted */
ToyList *DynamicModels_dtor(ToyList *self, short flag)
{
    BasicDynamicModel *m;
    s32 i;

    if (self != NULL) {
        self->base.vptr = DYNAMIC_MODELS_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                m = (BasicDynamicModel *)self->items[i];
                if (m != NULL && m != NULL)
                    VCALL(m, vptr, DYNMODEL_SLOT_DTOR, void (*)(BasicDynamicModel *, short))(m, 1);
            }
            Mem_FreeUntagged(self->items);
            self->items = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023d9f0 (416 B) vtable slot 27: "Animations": the models after
   those already read ("Animation<n>", numbered from 1 in each file; one
   whose section is missing is left unset, as the original); 0 without
   the section */
int DynamicModels_Load(ToyList *self, ParameterBlock *pb)
{
    char section[0x110];
    char type[0x10c];
    BasicDynamicModel *m;
    s32 n;
    s32 i;
    s32 first;
    s32 end;

    if (ParameterBlock_SelectSection(pb, "Animations") == 0)
        return 0;
    ParameterBlock_GetInt(pb, "NumberOfAnimations", 0, &n);
    if (n > 0) {
        if (self->items != NULL) {
            first = self->count;
            self->count = first + n;
            end = self->count;
            self->items = (void **)Mem_Realloc(self->items, self->count << 2, kFile, 0x2aa);
        } else {
            self->count = n;
            end = self->count;
            first = 0;
            self->items = (void **)Mem_Alloc(self->count << 2, kFile, 0x2b0);
        }
        for (i = first; i < end; i++) {
            snprintf(section, 0x104, "Animation%d", i + 1 - first);
            if (ParameterBlock_SelectSection(pb, section) == 0)
                continue;
            ParameterBlock_GetString(pb, "AnimationType", "none", type, 0x104);
            VCALL(self, base.vptr, DYNMODELS_SLOT_MAKE, void (*)(ToyList *, s32, s32))(
                self, DynamicModels_TypeOf(self, type), i);
            m = (BasicDynamicModel *)self->items[i];
            VCALL(m, vptr, DYNMODEL_SLOT_READ, void (*)(BasicDynamicModel *, ParameterBlock *))(m,
                                                                                              pb);
        }
    }
    return 1;
}

/* 0x0023db90 (284 B) vtable slot 28: model index made of kind (unknown:
   keyframed) */
void DynamicModels_Make(ToyList *self, s32 kind, s32 index)
{
    BasicDynamicModel *m;

    if (kind == TOY_KEYFRAMED) {
        m = (BasicDynamicModel *)Mem_New(0x1d0, kFile, 0x2d0);
        if (m != NULL)
            m = &KeyFramedModel_ctor((KeyFramedModel *)m)->base;
        self->items[index] = m;
    } else if (kind == TOY_PROCEDURAL) {
        m = (BasicDynamicModel *)Mem_New(0x80, kFile, 0x2d4);
        if (m != NULL)
            m = &ProceduralModel_ctor((ProceduralModel *)m)->base;
        self->items[index] = m;
    } else {
        m = (BasicDynamicModel *)Mem_New(0x1d0, kFile, 0x2d8);
        if (m != NULL)
            m = &KeyFramedModel_ctor((KeyFramedModel *)m)->base;
        kind = TOY_KEYFRAMED;
        self->items[index] = m;
    }
    ((BasicDynamicModel *)self->items[index])->kind = kind;
}

/* 0x0023dcb0 (92 B) "KeyFramed", "Procedural", else 0 */
s32 DynamicModels_TypeOf(ToyList *self, const char *name)
{
    if (strcmp(name, "KeyFramed") == 0)
        return TOY_KEYFRAMED;
    if (!(strcmp(name, "Procedural")))
        return TOY_PROCEDURAL;
    return 0;
}

/* 0x0023dd10 (128 B) vtable slot 29: each model made. 1 */
int DynamicModels_Create(ToyList *self, BasicScene *scene)
{
    BasicDynamicModel *m;
    s32 i;

    for (i = 0; i < self->count; i++) {
        m = (BasicDynamicModel *)self->items[i];
        VCALL(m, vptr, DYNMODEL_SLOT_CREATE, int (*)(BasicDynamicModel *, BasicScene *))(m, scene);
    }
    return 1;
}

/* ---- the trigger actions ---- */

/* 0x0023dd90 (28 B) */
BasicTriggerAction *BasicTriggerAction_ctor(BasicTriggerAction *self)
{
    self->vptr = BASIC_TRIGACT_VTABLE;
    self->kind = 0;
    self->specificObject[0] = '\0';
    return self;
}

/* 0x0023ddb0 (56 B) "SpecificObject". 1 */
int BasicTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb,
                            struct BasicScene *scene)       /* (scene not used) */
{
    ParameterBlock_GetString(pb, "SpecificObject", "", self->specificObject, 0x103);
    return 1;
}

/* the keyframed toy an action means: its number (from 1) or, for -1, the
   last one whose reference name is name (inlined three times) */
static inline s32 Toys_Find(BasicScene *scene, s32 toy, const char *name)
{
    KeyFramedModel *m;
    s32 i, found;

    if (toy == -1) {
        found = -1;
        for (i = 0; i < scene->dynamicModels->count; i++) {
            m = (KeyFramedModel *)scene->dynamicModels->items[i];
            if (m->base.kind == TOY_KEYFRAMED && strcmp(name, m->refName) == 0)
                found = i;
        }
    } else
        found = toy - 1;
    return found;
}

/* 0x0023ddf0 (68 B) */
AnimationTriggerAction *AnimationTriggerAction_ctor(AnimationTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = ANIMATION_TRIGACT_VTABLE;
    self->timeTillReset = 0.0f;
    self->animName[0] = '\0';
    self->toy = -1;
    return self;
}

/* 0x0023de40 (128 B) vtable slot 0 */
void AnimationTriggerAction_Read(AnimationTriggerAction *self, ParameterBlock *pb,
                                 BasicScene *scene)
{
    ParameterBlock_GetFloat(pb, "TimeTillReset", 0.0f, &self->timeTillReset);
    ParameterBlock_GetString(pb, "AnimationNameRef", "", self->animName, 0x77);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023dec0 (268 B) vtable slot 1: the toy found (its first sequence
   made inactive), played on entering. 1 */
int AnimationTriggerAction_Setup(AnimationTriggerAction *self, BasicScene *scene,
                                 TriggerObject *trigger)
{
    KeyFramedModel *m;
    s32 toy;

    toy = Toys_Find(scene, self->toy, self->animName);
    m = (KeyFramedModel *)scene->dynamicModels->items[toy];
    strcpy(self->animName, m->refName);
    self->toy = toy;
    m->active[0] = 0;
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, m, AnimationManager_PlayAction);
    return 1;
}

/* 0x0023dfd0 (72 B) */
AnimationSequenceChangeTriggerAction *AnimationSequenceChangeTriggerAction_ctor(
    AnimationSequenceChangeTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base.base);
    self->base.base.vptr = SEQUENCE_TRIGACT_VTABLE;
    self->base.timeTillReset = 0.0f;
    self->base.animName[0] = '\0';
    self->base.toy = -1;
    self->newSequence[0] = '\0';
    return self;
}

/* 0x0023e020 (160 B) vtable slot 0 */
void AnimationSequenceChangeTriggerAction_Read(AnimationSequenceChangeTriggerAction *self,
                                               ParameterBlock *pb, BasicScene *scene)
{
    ParameterBlock_GetFloat(pb, "TimeTillReset", 0.0f, &self->base.timeTillReset);
    ParameterBlock_GetString(pb, "AnimationNameRef", "", self->base.animName, 0x77);
    ParameterBlock_GetString(pb, "NewSequence", "", self->newSequence, 0x77);
    BasicTriggerAction_Read(&self->base.base, pb, scene);
}

/* 0x0023e0c0 (260 B) vtable slot 1: the toy found; its sequence changed
   on entering. 1 */
int AnimationSequenceChangeTriggerAction_Setup(AnimationSequenceChangeTriggerAction *self,
                                               BasicScene *scene, TriggerObject *trigger)
{
    s32 toy;

    toy = Toys_Find(scene, self->base.toy, self->base.animName);
    strcpy(self->base.animName,
           ((KeyFramedModel *)scene->dynamicModels->items[toy])->refName);
    self->base.toy = toy;
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, self, AnimationManager_SequenceAction);
    return 1;
}

/* 0x0023e1d0 (72 B) */
ResetAnimationTriggerAction *ResetAnimationTriggerAction_ctor(ResetAnimationTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = RESET_TRIGACT_VTABLE;
    self->toy = -1;
    self->animName[0] = '\0';
    self->triggerName[0] = '\0';
    self->triggers = NULL;
    return self;
}

/* 0x0023e220 (136 B) vtable slot 0 */
void ResetAnimationTriggerAction_Read(ResetAnimationTriggerAction *self, ParameterBlock *pb,
                                      BasicScene *scene)
{
    ParameterBlock_GetString(pb, "AnimationNameRef", "", self->animName, 0x77);
    ParameterBlock_GetString(pb, "TriggerToResetNameRef", "", self->triggerName, 0x77);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023e2b0 (276 B) vtable slot 1: the toy found (its first sequence
   made inactive), the scene's triggers kept; reset on entering. 1 */
int ResetAnimationTriggerAction_Setup(ResetAnimationTriggerAction *self, BasicScene *scene,
                                      TriggerObject *trigger)
{
    KeyFramedModel *m;
    s32 toy;

    toy = Toys_Find(scene, self->toy, self->animName);
    m = (KeyFramedModel *)scene->dynamicModels->items[toy];
    strcpy(self->animName, m->refName);
    self->toy = toy;
    m->active[0] = 0;
    self->triggers = scene->triggers;
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, self, AnimationManager_ResetAction);
    return 1;
}

/* 0x0023e3d0 (64 B) */
HideAnimationTriggerAction *HideAnimationTriggerAction_ctor(HideAnimationTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = HIDE_TRIGACT_VTABLE;
    self->toy = -1;
    self->animName[0] = '\0';
    return self;
}

/* 0x0023e410 (104 B) vtable slot 0 */
void HideAnimationTriggerAction_Read(HideAnimationTriggerAction *self, ParameterBlock *pb,
                                     BasicScene *scene)
{
    ParameterBlock_GetString(pb, "AnimationNameRef", "", self->animName, 0x77);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023e480 (236 B) vtable slot 1: the toy found by name; hidden on
   entering. (A toy given by number is not used: -1, as the original.)
   1 */
int HideAnimationTriggerAction_Setup(HideAnimationTriggerAction *self, BasicScene *scene,
                                     TriggerObject *trigger)
{
    KeyFramedModel *m;
    s32 toy, i;

    toy = -1;
    if (self->toy == -1) {
        for (i = 0; i < scene->dynamicModels->count; i++) {
            m = (KeyFramedModel *)scene->dynamicModels->items[i];
            if (m->base.kind == TOY_KEYFRAMED && strcmp(self->animName, m->refName) == 0)
                toy = i;
        }
    }
    m = (KeyFramedModel *)scene->dynamicModels->items[toy];
    self->toy = toy;
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, m, AnimationManager_HideAction);
    return 1;
}

/* 0x0023e570 (44 B) a trigger action (data: the BasicTrigger): its
   trigger activated on entering */
void EnableTriggerAction_Run(CollisionObject *other, TriggerObject *trigger, void *data,
                             int entering)
{
    TriggerObject *t;

    if (entering != 0) {
        t = ((BasicTrigger *)data)->object;
        VCALL(t, base.vptr, GO_SLOT_ACTIVATE, void (*)(TriggerObject *))(t);
    }
}

/* 0x0023e5a0 (56 B) */
EnableTriggerAction *EnableTriggerAction_ctor(EnableTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = ENABLE_TRIGACT_VTABLE;
    self->triggerName[0] = '\0';
    return self;
}

/* 0x0023e5e0 (96 B) vtable slot 0 */
void EnableTriggerAction_Read(EnableTriggerAction *self, ParameterBlock *pb, BasicScene *scene)
{
    ParameterBlock_GetText(pb, "TriggerNameRef", self->triggerName, 0x77);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023e640 (212 B) vtable slot 1: the trigger named (else the last
   one), enabled on entering. 1 */
int EnableTriggerAction_Setup(EnableTriggerAction *self, BasicScene *scene,
                              TriggerObject *trigger)
{
    s32 i;
    BasicTrigger *t;
    int found;

    found = 0;
    t = NULL;
    for (i = 0; i < scene->triggers->count && !found; i++) {
        t = (BasicTrigger *)scene->triggers->items[i];
        if (strcmp(t->name, self->triggerName) == 0)
            found = 1;
    }
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, t, EnableTriggerAction_Run);
    return 1;
}

/* 0x0023e720 (32 B) a trigger action (data: the action): its animated
   texture on, on entering */
void AnimatedTexMapTriggerAction_Run(CollisionObject *other, TriggerObject *trigger, void *data,
                                     int entering)
{
    if (entering != 0)
        AnimTexMapRef_Enable(((AnimatedTexMapTriggerAction *)data)->ref);
}

/* 0x0023e740 (72 B) */
AnimatedTexMapTriggerAction *AnimatedTexMapTriggerAction_ctor(AnimatedTexMapTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = ANIM_TEXMAP_TRIGACT_VTABLE;
    self->objectName[0] = '\0';
    self->textureName[0] = '\0';
    self->startEnabled = 1;
    self->ref = NULL;
    return self;
}

/* 0x0023e790 (108 B) (not virtual: the trigger's dtor calls it for its
   kind) */
AnimatedTexMapTriggerAction *AnimatedTexMapTriggerAction_dtor(AnimatedTexMapTriggerAction *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.vptr = ANIM_TEXMAP_TRIGACT_VTABLE;
        if (self->ref != NULL)
            AnimTexMapRef_dtor(self->ref, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023e800 (144 B) vtable slot 0 */
void AnimatedTexMapTriggerAction_Read(AnimatedTexMapTriggerAction *self, ParameterBlock *pb,
                                      BasicScene *scene)
{
    ParameterBlock_GetText(pb, "ObjectName", self->objectName, 0x77);
    ParameterBlock_GetText(pb, "TextureName", self->textureName, 0x103);
    ParameterBlock_GetInt(pb, "StartEnabled", 1, &self->startEnabled);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023e890 (164 B) vtable slot 1: the zone model named and its
   animated texture (the scene sets its material: slot 95); enabled on
   entering. 0 without the model */
int AnimatedTexMapTriggerAction_Setup(AnimatedTexMapTriggerAction *self, BasicScene *scene,
                                      TriggerObject *trigger)
{
    SoultreeNode *model;
    AnimTexMapRef *ref;

    model = VCALL(scene, base.vptr, SCENE_SLOT_FIND_MODEL,
                  SoultreeNode *(*)(BasicScene *, const char *))(scene, self->objectName);
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, self, AnimatedTexMapTriggerAction_Run);
    if (model == NULL)
        return 0;
    ref = (AnimTexMapRef *)Mem_New(8, kFile, 0x438);
    if (ref != NULL)
        ref = AnimTexMapRef_ctor(ref, (RenderableObject *)model, self->startEnabled);
    self->ref = ref;
    return 1;
}

/* 0x0023e940 (76 B) */
SoundTriggerAction *SoundTriggerAction_ctor(SoundTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = SOUND_TRIGACT_VTABLE;
    self->fileName[0] = '\0';
    self->positional = 0;
    self->voice = NULL;
    self->isGlobal = 0;
    self->minDistance = 0.0f;
    self->maxDistance = 0.0f;
    return self;
}

/* 0x0023e990 (200 B) vtable slot 0 */
void SoundTriggerAction_Read(SoundTriggerAction *self, ParameterBlock *pb, BasicScene *scene)
{
    ParameterBlock_GetText(pb, "FileName", self->fileName, 0x103);
    ParameterBlock_GetInt(pb, "Positional", 0, &self->positional);
    ParameterBlock_GetInt(pb, "IsGlobalSound", 0, &self->isGlobal);
    ParameterBlock_GetFloat(pb, "MinDistance", 10.0f, &self->minDistance);
    ParameterBlock_GetFloat(pb, "MaxDistance", 50.0f, &self->maxDistance);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023ea60 (180 B) vtable slot 1: the voice, from the global or the
   track's sounds (the scene's slots 93, 94), in the scene's group;
   played on entering (Scene_PlayTriggerSound). 1 */
int SoundTriggerAction_Setup(SoundTriggerAction *self, BasicScene *scene, TriggerObject *trigger)
{
    if (!(self->isGlobal == 0))
        VCALL(scene, base.vptr, SCENE_SLOT_GLOBAL_SOUNDS, int (*)(BasicScene *))(scene);
    else
        VCALL(scene, base.vptr, SCENE_SLOT_TRACK_SOUNDS, int (*)(BasicScene *))(scene);
    self->voice = PSXAudio_CreateSound(((Game *)g_gameConfig)->sound->audio, scene->soundGroup,
                                       self->fileName, 1, 1, NULL, 0);
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, self, Scene_PlayTriggerSound);
    return 1;
}

/* 0x0023eb20 (56 B) */
StopSoundTriggerAction *StopSoundTriggerAction_ctor(StopSoundTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = STOP_SOUND_TRIGACT_VTABLE;
    self->fileName[0] = '\0';
    return self;
}

/* 0x0023eb60 (96 B) vtable slot 0 */
void StopSoundTriggerAction_Read(StopSoundTriggerAction *self, ParameterBlock *pb,
                                 BasicScene *scene)
{
    ParameterBlock_GetText(pb, "FileName", self->fileName, 0x103);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023ebc0 (48 B) vtable slot 1: the emitter of the file disabled on
   entering (Scene_DisableTriggerEmitter). 1 */
int StopSoundTriggerAction_Setup(StopSoundTriggerAction *self, BasicScene *scene,
                                 TriggerObject *trigger)
{
    if (trigger != NULL)
        TriggerObject_AddAction(trigger, self->fileName, Scene_DisableTriggerEmitter);
    return 1;
}

/* 0x0023ebf0 (56 B) */
PhysicsObjectTriggerAction *PhysicsObjectTriggerAction_ctor(PhysicsObjectTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = PHYSICS_TRIGACT_VTABLE;
    self->modelNumber = 0;
    return self;
}

/* 0x0023ec30 (96 B) vtable slot 0 */
void PhysicsObjectTriggerAction_Read(PhysicsObjectTriggerAction *self, ParameterBlock *pb,
                                     BasicScene *scene)
{
    ParameterBlock_GetInt(pb, "ModelNumber", 0, &self->modelNumber);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023ec90 (76 B) vtable slot 1: the first zone's physics model woken
   on entering. 1 */
int PhysicsObjectTriggerAction_Setup(PhysicsObjectTriggerAction *self, BasicScene *scene,
                                     TriggerObject *trigger)
{
    PhysicsObjectStaticModel *m =
        (PhysicsObjectStaticModel *)scene->zoneModels[0]->items[self->modelNumber];

    if (trigger != NULL)
        TriggerObject_AddAction(trigger, m->object, PhysicsObject_WakeAction);
    return 1;
}

/* 0x0023ece0 (56 B) a trigger action (data: the action): entered or
   left */
void ShaderPassTriggerAction_Run(CollisionObject *other, TriggerObject *trigger, void *data,
                                 int entering)
{
    if (entering != 0)
        ShaderPassTriggerAction_Enter((ShaderPassTriggerAction *)data);
    else if (entering == 0)
        ShaderPassTriggerAction_Exit((ShaderPassTriggerAction *)data);
}

/* 0x0023ed20 (280 B) the material's animation callback (arg: the action):
   once entered, both layers restart from their first frame now; after
   that, the animation runs until both layers have finished, when they
   are rewound and the action stops (0). 1 while it runs */
int ShaderPassTriggerAction_OnPass(void *arg, struct ShaderAnim *anim)
{
    ShaderPassTriggerAction *self = (ShaderPassTriggerAction *)arg;
    AnimatedMap *m;
    int done;
    s32 i;

    done = 1;
    if (self->pending != 0) {
        for (i = 0; i < 2; i++) {
            m = anim->layerFrame[i];
            if (m != NULL) {
                m->frame = 0.0f;
                BIT_OF(anim->layerFrame[i]->flags, 0, 3) = 0;
                anim->layerFrame[i]->lastTimeMs = ((Game *)g_gameConfig)->now;
            }
        }
        self->pending = 0;
    } else {
        AnimatedMap *n;
        s32 j;

        for (j = 0; j < 2; j++) {
            n = anim->layerFrame[j];
            if (n != NULL) {
                if (BIT_OF(n->flags, 0, 3)) {
                    n->frame = 0.0f;
                    BIT_OF(anim->layerFrame[j]->flags, 0, 3) = 0;
                } else {
                    done = 0;
                }
            }
        }
        if (done) {
            ShaderPassTriggerAction_Stop(self);
            return 0;
        }
    }
    return 1;
}

/* 0x0023ee40 (116 B) */
ShaderPassTriggerAction *ShaderPassTriggerAction_ctor(ShaderPassTriggerAction *volatile self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = SHADER_PASS_TRIGACT_VTABLE;
    IntArray_ctor(&self->enterShaders, 10, 100000);
    IntArray_ctor(&self->exitShaders, 10, 100000);
    self->model = NULL;
    self->pending = 0;
    return self;
}

/* a "a,b,..." list of ints into a (inlined twice) */
static inline void IntArray_ReadList(IntArray *a, ParameterBlock *pb, const char *key, char *text)
{
    Tokenizer tok;
    char *t;
    s32 i;

    ParameterBlock_GetString(pb, key, "1", text, 0x80);
    Tokenizer_Set(&tok, text);
    t = Tokenizer_Next(&tok, ",\n");
    for (i = 0; t != NULL; i++) {
        *IntArray_At(a, i) = atoi(t);
        t = Tokenizer_Next(&tok, ",\n");
    }
}

/* the same with i set at its declaration (the first call) */
static inline void IntArray_ReadListI0(IntArray *a, ParameterBlock *pb, const char *key, char *text)
{
    Tokenizer tok;
    char *t;
    s32 i = 0;

    ParameterBlock_GetString(pb, key, "1", text, 0x80);
    Tokenizer_Set(&tok, text);
    t = Tokenizer_Next(&tok, ",\n");
    for (; t != NULL; i++) {
        *IntArray_At(a, i) = atoi(t);
        t = Tokenizer_Next(&tok, ",\n");
    }
}

/* 0x0023eec0 (384 B) vtable slot 0: the shaders ("EnterShader",
   "ExitShader") and "ShaderPassTriggerType" */
void ShaderPassTriggerAction_Read(ShaderPassTriggerAction *self, ParameterBlock *pb,
                                  BasicScene *scene)
{
    char text[0x80];

    IntArray_ReadListI0(&self->enterShaders, pb, "EnterShader", text);
    IntArray_ReadList(&self->exitShaders, pb, "ExitShader", text);
    ParameterBlock_GetString(pb, "ShaderPassTriggerType", "", text, 0x80);
    self->type = ShaderPassTriggerAction_TypeOf(self, text);
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023f040 (308 B) vtable slot 1: the standard zone model named (the
   last one); run on entering and leaving. 1 */
int ShaderPassTriggerAction_Setup(ShaderPassTriggerAction *self, BasicScene *scene,
                                  TriggerObject *trigger)
{
    s32 z, i;
    SceneObjectList *l;
    StandardStaticModel *m;

    if (strcmp(self->base.specificObject, "") != 0) {
        for (z = 0; z < scene->zoneCount; z++) {
            l = scene->zoneModels[z];
            for (i = 0; i < l->count; i++) {
                m = (StandardStaticModel *)l->items[i];
                if (m != NULL && m->base.type == STATIC_STANDARD
                    && strcmp(m->model->node.name, self->base.specificObject) == 0)
                    self->model = m->model;
            }
        }
        if (trigger != NULL)
            TriggerObject_AddAction(trigger, self, ShaderPassTriggerAction_Run);
    }
    return 1;
}

/* the material of the model's first part (inlined) */
static inline PSXSurfaceMaterial *Model_FirstMaterial(RenderableObject *m)
{
    return (PSXSurfaceMaterial *)
        g_materialTable->entries[m->data->levels[0].parts[0].materialId].object;
}

/* 0x0023f180 (216 B) entered: a "Wait" action takes the material's
   animation callback; the enter shaders gone through (nothing done with
   them, as the original) */
void ShaderPassTriggerAction_Enter(ShaderPassTriggerAction *self)
{
    s32 i;

    if (self->model != NULL) {
        if (self->type == SHADERPASS_WAIT)
            SurfaceMaterial_SetAnimCallback(Model_FirstMaterial(self->model),
                                            ShaderPassTriggerAction_OnPass, self);
        for (i = 0; i < self->enterShaders.used; i++)
            ;
        self->pending = 1;
    }
}

/* 0x0023f260 (52 B) left: an exit action stops */
void ShaderPassTriggerAction_Exit(ShaderPassTriggerAction *self)
{
    if (self->model != NULL && self->type == SHADERPASS_EXIT)
        ShaderPassTriggerAction_Stop(self);
}

/* 0x0023f2a0 (116 B) the exit shaders gone through (nothing done with
   them, as the original) */
void ShaderPassTriggerAction_Stop(ShaderPassTriggerAction *self)
{
    s32 i;

    if (self->model != NULL) {
        for (i = 0; i < self->exitShaders.used; i++)
            ;
        self->pending = 0;
    }
}

/* 0x0023f320 (88 B) "EnterOnNoExit", "Wait", else exit */
s32 ShaderPassTriggerAction_TypeOf(ShaderPassTriggerAction *self, const char *name)
{
    if (strcmp(name, "EnterOnNoExit") == 0)
        return SHADERPASS_ENTER_ONLY;
    if (strcmp(name, "Wait") == 0)
        return SHADERPASS_WAIT;
    return SHADERPASS_EXIT;
}

/* 0x0023f380 (64 B) */
ParticlesTriggerAction *ParticlesTriggerAction_ctor(ParticlesTriggerAction *self)
{
    BasicTriggerAction_ctor(&self->base);
    self->base.vptr = PARTICLES_TRIGACT_VTABLE;
    self->group = 0;
    self->instance = 0;
    self->turnOn = 0;
    return self;
}

/* 0x0023f3c0 (160 B) vtable slot 0: the emitter, its group after those
   the scene had before the toy file */
void ParticlesTriggerAction_Read(ParticlesTriggerAction *self, ParameterBlock *pb,
                                 BasicScene *scene)
{
    ParameterBlock_GetInt(pb, "EmitterNumber", 0, &self->group);
    ParameterBlock_GetInt(pb, "InstanceNumber", 0, &self->instance);
    ParameterBlock_GetInt(pb, "TurnOn", 1, &self->turnOn);
    self->group += scene->particleEmitterBase;
    BasicTriggerAction_Read(&self->base, pb, scene);
}

/* 0x0023f460 (740 B) vtable slot 1: the emitter started (or stopped) on
   entering, for the emitter kinds the scene makes (the same code for
   each kind, as the original). 1 */
int ParticlesTriggerAction_Setup(ParticlesTriggerAction *self, BasicScene *scene,
                                 TriggerObject *trigger)
{
    SceneParticleEmitter *g;
    GameObject *e;

    g = (SceneParticleEmitter *)scene->particleEmitters->items[self->group - 1];
    switch (g->type) {
    case 0:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 1:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 2:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 8:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 9:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 11:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 12:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    case 13:
        e = g->emitters[self->instance - 1];
        if (self->turnOn != 0)
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Show);
        else
            TriggerObject_AddAction(trigger, e, (TriggerActionFn)WaterAction_Hide);
        break;
    }
    return 1;
}

/* 0x0023f750 (32 B) the variants' update callback (arg: the reference):
   on or not */
int AnimTexMapRef_IsEnabled(void *arg, struct ShaderAnim *anim)
{
    AnimTexMapRef *self = (AnimTexMapRef *)arg;

    if (self == NULL)
        return 0;
    return self->enabled;
}

/* 0x0023f770 (36 B) (nothing set without a model) */
AnimTexMapRef *AnimTexMapRef_ctor(AnimTexMapRef *self, RenderableObject *model, s32 enabled)
{
    if (model == NULL)
        return self;
    self->enabled = enabled;
    self->model = model;
    return self;
}

/* 0x0023f7a0 (108 B) the model's variants of material ("": all) updated
   while enabled */
void AnimTexMapRef_SetTexture(AnimTexMapRef *self, const char *material)
{
    s32 id = -1;

    if (material[0] != '\0')
        id = NamedTable_FindIndex(g_materialTable, material, 1);
    RenderableObject_RegisterAnimVariants(self->model, id);
    RenderableObject_SetAnimCallback(self->model, AnimTexMapRef_IsEnabled, self, id);
}

/* 0x0023f810 (68 B) */
AnimTexMapRef *AnimTexMapRef_dtor(AnimTexMapRef *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* 0x0023f860 (12 B) */
void AnimTexMapRef_Enable(AnimTexMapRef *self)
{
    self->enabled = 1;
}

/* 0x0023f870 (692 B) creation slot 0: an action of kind (unknown: none,
   *out not set) */
void BasicTriggerActionCreation_Make(SceneCreation *self, s32 *kind, BasicTriggerAction **out)
{
    void *a;

    if (*kind == TRIGACT_ANIMATION) {
        a = Mem_New(0x18c, kFile, 0x605);
        if (a != NULL)
            a = (__typeof__(a))&AnimationTriggerAction_ctor((AnimationTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_CHANGE_SEQUENCE) {
        a = Mem_New(0x204, kFile, 0x608);
        if (a != NULL)
            a = (__typeof__(a))&AnimationSequenceChangeTriggerAction_ctor( (AnimationSequenceChangeTriggerAction *)a)->base.base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_RESET_ANIMATION) {
        a = Mem_New(0x204, kFile, 0x60b);
        if (a != NULL)
            a = (__typeof__(a))&ResetAnimationTriggerAction_ctor((ResetAnimationTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_HIDE_ANIMATION) {
        a = Mem_New(0x188, kFile, 0x60e);
        if (a != NULL)
            a = (__typeof__(a))&HideAnimationTriggerAction_ctor((HideAnimationTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_ENABLE_TRIGGER) {
        a = Mem_New(0x184, kFile, 0x611);
        if (a != NULL)
            a = (__typeof__(a))&EnableTriggerAction_ctor((EnableTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_ANIM_TEXMAP) {
        a = Mem_New(0x290, kFile, 0x614);
        if (a != NULL)
            a = (__typeof__(a))&AnimatedTexMapTriggerAction_ctor((AnimatedTexMapTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_PHYSICS_OBJECT) {
        a = Mem_New(0x110, kFile, 0x617);
        if (a != NULL)
            a = (__typeof__(a))&PhysicsObjectTriggerAction_ctor((PhysicsObjectTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_SOUND) {
        a = Mem_New(0x224, kFile, 0x61a);
        if (a != NULL)
            a = (__typeof__(a))&SoundTriggerAction_ctor((SoundTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_STOP_SOUND) {
        a = Mem_New(0x210, kFile, 0x61d);
        if (a != NULL)
            a = (__typeof__(a))&StopSoundTriggerAction_ctor((StopSoundTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_SHADER_PASS) {
        a = Mem_New(0x148, kFile, 0x620);
        if (a != NULL)
            a = (__typeof__(a))&ShaderPassTriggerAction_ctor((ShaderPassTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    } else if (*kind == TRIGACT_PARTICLES) {
        a = Mem_New(0x118, kFile, 0x623);
        if (a != NULL)
            a = (__typeof__(a))&ParticlesTriggerAction_ctor((ParticlesTriggerAction *)a)->base;
        *out = (__typeof__(*out))a;
    }
}

/* 0x0023fb30 (344 B) creation slot 1: the kind named ("ActionType"), 0
   when unknown */
s32 BasicTriggerActionCreation_TypeOf(SceneCreation *self, const char *name)
{
    if (strcmp(name, "Animation") == 0)
        return TRIGACT_ANIMATION;
    if (strcmp(name, "ChangeAnimSequence") == 0)
        return TRIGACT_CHANGE_SEQUENCE;
    if (strcmp(name, "ResetAnimation") == 0)
        return TRIGACT_RESET_ANIMATION;
    if (strcmp(name, "HideAnimation") == 0)
        return TRIGACT_HIDE_ANIMATION;
    if (strcmp(name, "EnableTrigger") == 0)
        return TRIGACT_ENABLE_TRIGGER;
    if (strcmp(name, "AnimTexmapTrigger") == 0)
        return TRIGACT_ANIM_TEXMAP;
    if (strcmp(name, "Sound") == 0)
        return TRIGACT_SOUND;
    if (strcmp(name, "StopSound") == 0)
        return TRIGACT_STOP_SOUND;
    if (strcmp(name, "PhysicsObject") == 0)
        return TRIGACT_PHYSICS_OBJECT;
    if (strcmp(name, "ShaderPass") == 0)
        return TRIGACT_SHADER_PASS;
    if (!(strcmp(name, "Particles")))
        return TRIGACT_PARTICLES;
    return 0;
}

/* ---- the triggers ---- */

/* 0x0023fc90 (100 B) at the origin, no angles */
TriggerShape *TriggerShape_ctor(TriggerShape *self)
{
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->box);
    VU0_SET_DEFAULT(&self->look);
    VU0_SET_DEFAULT(&self->up);
    self->pos = s_origin;
    self->box = s_origin;
    self->look = s_origin;
    self->up = s_origin;
    self->yaw = 0.0f;
    self->pitch = 0.0f;
    self->roll = 0.0f;
    self->radius = 0.0f;
    return self;
}

/* 0x0023fd00 (316 B) "Position", "Box", "Radius" and, given "Yaw", the
   angles ("Pitch", "Roll") else "LookVector" and "UpVector". 1 */
int TriggerShape_Read(TriggerShape *self, ParameterBlock *pb, s32 n)
{
    ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->pos.x);
    ParameterBlock_GetVector(pb, "Box", &s_origin.x, &self->box.x);
    ParameterBlock_GetFloat(pb, "Radius", 0.0f, &self->radius);
    if (ParameterBlock_GetFloat(pb, "Yaw", 0.0f, &self->yaw) != 0)
        {
        ParameterBlock_GetFloat(pb, "Pitch", 0.0f, &self->pitch);
        ParameterBlock_GetFloat(pb, "Roll", 0.0f, &self->roll);
        Orientation_ToVectors(&self->look, &self->up, self->yaw * DEG2RAD, self->pitch * DEG2RAD,
                              self->roll * DEG2RAD);
    }
    else
        {
        ParameterBlock_GetVector(pb, "LookVector", &s_axisZ.x, &self->look.x);
        ParameterBlock_GetVector(pb, "UpVector", &s_axisY.x, &self->up.x);
    }
    return 1;
}

/* 0x0023fe40 (44 B) */
BasicTrigger *BasicTrigger_ctor(BasicTrigger *self)
{
    self->vptr = BASIC_TRIGGER_VTABLE;
    self->object = NULL;
    self->shape = NULL;
    self->actionCount = 0;
    self->actions = NULL;
    self->startEnabled = 1;
    return self;
}

/* 0x0023fe70 (264 B) its shape and actions deleted (an animated texture
   action through its own dtor; the array not cleared) */
BasicTrigger *BasicTrigger_dtor(BasicTrigger *self, short flag)
{
    BasicTriggerAction *a;
    s32 i;

    if (self != NULL) {
        self->vptr = BASIC_TRIGGER_VTABLE;
        if (self->shape != NULL) {
            Mem_Delete(self->shape);
            self->shape = NULL;
        }
        if (self->actions != NULL) {
            for (i = 0; i < self->actionCount; i++) {
                a = self->actions[i];
                if (a != NULL) {
                    if (a->kind == TRIGACT_ANIM_TEXMAP)
                        AnimatedTexMapTriggerAction_dtor((AnimatedTexMapTriggerAction *)a, 1);
                    else
                        Mem_Delete(a);
                    self->actions[i] = NULL;
                }
            }
            Mem_FreeUntagged(self->actions);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023ff80 (980 B) vtable slot 0: trigger n's values ("Name",
   "NumberOfActions", "Zone", "IgnoreTrigger", "StartEnabled",
   "ParentName", "ParentNodeName", "RandomTriggerPercent"), its shape,
   the TriggerObject (on clock; "OneTimeOnly"; disabled unless it
   starts enabled) and its actions ("Trigger<n>Action<a>": the counters
   and delay it runs at, then the action creation makes of
   "ActionType"; a missing section is skipped). 0 without actions */
int BasicTrigger_Read(BasicTrigger *self, ParameterBlock *pb, BasicScene *scene, s32 n,
                      SceneCreation *creation, const float *clock)
{
    char section[0x110];
    char type[0x110];
    char parentName[0x110];
    char parentNodeName[0x108];
    TriggerShape *shape;
    TriggerObject *t;
    BasicTriggerAction *a;
    s32 kind, i;
    u32 once;

    kind = 0;
    ParameterBlock_GetString(pb, "Name", "", self->name, 0x78);
    ParameterBlock_GetInt(pb, "NumberOfActions", 0, &self->actionCount);
    ParameterBlock_GetInt(pb, "Zone", 1, &self->zone);
    ParameterBlock_GetString(pb, "IgnoreTrigger", "", self->ignoreTrigger, 0x78);
    ParameterBlock_GetInt(pb, "StartEnabled", 1, &self->startEnabled);
    ParameterBlock_GetString(pb, "ParentName", "", parentName, 0x104);
    ParameterBlock_GetString(pb, "ParentNodeName", "", parentNodeName, 0x104);
    self->zone--;
    ParameterBlock_GetInt(pb, "RandomTriggerPercent", 100, &self->chance);
    shape = (TriggerShape *)Mem_New(0x50, kFile, 0x6a0);
    if (shape != NULL)
        shape = TriggerShape_ctor(shape);
    self->shape = shape;
    TriggerShape_Read(self->shape, pb, n);
    t = (TriggerObject *)Mem_New(0x2f0, kFile, 0x6a3);
    if (t != NULL)
        t = TriggerObject_ctor(t, 1);
    self->object = t;
    shape = self->shape;
    TriggerObject_Create(self->object, &shape->pos, &shape->box, &shape->look, &shape->up,
                         self->actionCount, self->chance, shape->radius, clock);
    ParameterBlock_GetInt(pb, "OneTimeOnly", 0, (s32 *)&once);
    BIT_OF(self->object->flags, 0, 3) = once;
    strcpy(self->object->parentName, parentName);
    strcpy(self->object->parentNodeName, parentNodeName);
    if (self->startEnabled == 0)
        VCALL(self->object, base.vptr, GO_SLOT_DEACTIVATE, void (*)(TriggerObject *))(self->object);
    if (self->actionCount == 0)
        return 0;
    self->actions = (BasicTriggerAction **)Mem_Alloc(self->actionCount << 2, kFile, 0x6bb);
    for (i = 0; i < self->actionCount; i++) {
        snprintf(section, 0x104, "Trigger%dAction%d", n, i + 1);
        if (ParameterBlock_SelectSection(pb, section) == 0) {
            Scene_Unhandled();
            continue;
        }
        ParameterBlock_GetString(pb, "ActionType", "none", type, 0x104);
        ParameterBlock_GetInt(pb, "TriggerCounterEquals", -1, &self->object->counterEquals[i]);
        ParameterBlock_GetInt(pb, "TriggerCounterGreaterThan", -1, &self->object->counterAbove[i]);
        ParameterBlock_GetFloat(pb, "TriggerActionDelayTimer", 0.0f, &self->object->delays[i]);
        kind = VCALL(creation, vptr, CREATION_SLOT_TYPE_OF, s32 (*)(SceneCreation *, const char *))(
            creation, type);
        VCALL(creation, vptr, CREATION_SLOT_MAKE,
              void (*)(SceneCreation *, s32 *, BasicTriggerAction **))(creation, &kind,
                                                                      &self->actions[i]);
        if (kind != 0) {
            self->actions[i]->kind = kind;
            a = self->actions[i];
            VCALL(a, vptr, TRIGACT_SLOT_READ,
                  void (*)(BasicTriggerAction *, ParameterBlock *, BasicScene *))(a, pb, scene);
        }
    }
    return 1;
}

/* 0x00240360 (172 B) vtable slot 1: placed in its zone's collision node,
   its actions set up on it, its shape freed. 1 */
int BasicTrigger_Setup(BasicTrigger *self, BasicScene *scene)
{
    BasicTriggerAction *a;
    s32 i;

    TriggerObject_Place(self->object, scene->collSpaces[self->zone]);
    for (i = 0; i < self->actionCount; i++) {
        a = self->actions[i];
        VCALL(a, vptr, TRIGACT_SLOT_SETUP,
              int (*)(BasicTriggerAction *, BasicScene *, TriggerObject *))(a, scene, self->object);
    }
    Mem_Delete(self->shape);
    self->shape = NULL;
    return 1;
}

/* 0x00240410 (60 B) */
ToyList *Triggers_ctor(ToyList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = TRIGGERS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00240450 (208 B) vtable slot 0: the triggers deleted */
ToyList *Triggers_dtor(ToyList *self, short flag)
{
    BasicTrigger *t;
    s32 i;

    if (self != NULL) {
        self->base.vptr = TRIGGERS_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                t = (BasicTrigger *)self->items[i];
                if (t != NULL)
                    BasicTrigger_dtor(t, 1);
            }
            Mem_FreeUntagged(self->items);
            self->items = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00240520 (452 B) vtable slot 27: "Triggers": the triggers after those
   already read ("Trigger<n>", numbered from 1 in each file; one whose
   section is missing is left unset, as the original), their actions
   made by creation; 0 without the section */
int Triggers_Load(ToyList *self, BasicScene *scene, ParameterBlock *pb, SceneCreation *creation,
                  const float *clock)
{
    char section[0x10c];
    BasicTrigger *t;
    s32 n;
    s32 end;
    s32 i;
    s32 first;

    if (ParameterBlock_SelectSection(pb, "Triggers") == 0)
        return 0;
    ParameterBlock_GetInt(pb, "NumberOfTriggers", 0, &n);
    if (n > 0) {
        if (self->items != NULL) {
            first = self->count;
            self->count = first + n;
            end = self->count;
            self->items = (void **)Mem_Realloc(self->items, end << 2, kFile, 0x723);
        } else {
            self->count = n;
            end = self->count;
            first = 0;
            self->items = (void **)Mem_Alloc(end << 2, kFile, 0x729);
        }
        for (i = first; i < end; i++) {
            snprintf(section, 0x104, "Trigger%d", i + 1 - first);
            if (ParameterBlock_SelectSection(pb, section) == 0)
                continue;
            t = (BasicTrigger *)Mem_New(0x110, kFile, 0x733);
            if (t != NULL)
                t = BasicTrigger_ctor(t);
            self->items[i] = t;
            t = (BasicTrigger *)self->items[i];
            VCALL(t, vptr, 0x08,
                  int (*)(BasicTrigger *, ParameterBlock *, BasicScene *, s32, SceneCreation *,
                          const float *))(t, pb, scene, i + 1 - first, creation, clock);
        }
    }
    return 1;
}

/* 0x002406f0 (292 B) the triggers that ignore the player, the AI or the
   animations ("IgnoreTrigger" holding "PLAYER", "AI", "ANIMATIONS")
   handed to the scene (its slots 53, 54, 55) */
void Triggers_Create(ToyList *self, BasicScene *scene)
{
    BasicTrigger *t;
    s32 i;

    for (i = 0; i < self->count; i++) {
        t = (BasicTrigger *)self->items[i];
        if (strstr(t->ignoreTrigger, "PLAYER") != NULL)
            VCALL(scene, base.vptr, SCENE_SLOT_IGNORE_PLAYER, void (*)(BasicScene *, BasicTrigger *))(
                scene, (BasicTrigger *)self->items[i]);
        if (strstr(((BasicTrigger *)self->items[i])->ignoreTrigger, "AI") != NULL)
            VCALL(scene, base.vptr, SCENE_SLOT_IGNORE_AI, void (*)(BasicScene *, BasicTrigger *))(
                scene, (BasicTrigger *)self->items[i]);
        if (strstr(((BasicTrigger *)self->items[i])->ignoreTrigger, "ANIMATIONS") != NULL)
            VCALL(scene, base.vptr, SCENE_SLOT_PAIR_TRIGGER,
                  void (*)(BasicScene *, TriggerObject **))(
                scene, &((BasicTrigger *)self->items[i])->object);
    }
}

/* 0x00240820 (624 B) each trigger with a parent follows it: a keyframed
   toy's collider on the parent node named, or a procedural toy whose
   model (without its extension) is named */
void Triggers_BindModels(ToyList *self, ToyList *models)
{
    char parent[0x40];
    char name[0x40];
    BasicDynamicModel *m;
    CollisionCharacter *c;
    MeshCollision *col;
    SoultreeNode *node;
    const char *pn;
    s32 i, j, k;
    int found;
    ProceduralModel *mp;

    for (i = 0; i < self->count; i++) {
        m = (BasicDynamicModel *)self->items[i];
        pn = ((BasicTrigger *)m)->object->parentName;
        if (pn[0] == '\0')
            continue;
        strcpy(parent, pn);
        for (found = 0, j = 0; j < models->count && !found; j++) {
            m = (BasicDynamicModel *)models->items[j];
            if (m == NULL)
                continue;
            if (m->kind == TOY_KEYFRAMED) {
                if (strcmp(parent, ((KeyFramedModel *)m)->refName) != 0)
                    continue;
                c = ((KeyFramedModel *)m)->character;
                node = SoultreeObject_FindByName(
                    c->model, ((BasicTrigger *)self->items[i])->object->parentNodeName);
                k = 0;
                while (!found && k < c->colliderCount) {
                    col = (MeshCollision *)c->colliders[k];
                    if (col->mesh.space == node) {
                        found = 1;
                        ((BasicTrigger *)self->items[i])->object->node =
                            ((PhysicsRigidBody *)col->base.field_7c)->model;
                    } else {
                        k++;
                    }
                }
            } else {
                mp = (ProceduralModel *)m;
                strcpy(name, mp->car->name);
                Str_CutExtension(name);
                if (stricmp(name, parent) == 0) {
                    found = 1;
                    ((BasicTrigger *)self->items[i])->object->node =
                        ((PhysicsRigidBody *)mp->car)->model;
                }
            }
        }
    }
}

/* 0x00240a90 (244 B) vtable slot 28: each trigger's shape read again
   (the shape not freed, as the original) */
int Triggers_ReadShapes(ToyList *self, ParameterBlock *pb)
{
    char section[0x110];
    TriggerShape *s;
    s32 i;

    for (i = 0; i < self->count; i++) {
        snprintf(section, 0x104, "Trigger%d", i + 1);
        if (ParameterBlock_SelectSection(pb, section) == 0)
            continue;
        s = (TriggerShape *)Mem_New(0x50, kFile, 0x797);
        if (s != NULL)
            s = TriggerShape_ctor(s);
        TriggerShape_Read(s, pb, i);
        TriggerObject_SetShape(((BasicTrigger *)self->items[i])->object, &s->pos, &s->box, &s->look,
                               &s->up, s->radius);
    }
    return 1;
}

/* 0x00240b90 (168 B) vtable slot 29: each trigger set up and its object
   a child. 1 */
int Triggers_Setup(ToyList *self, BasicScene *scene)
{
    BasicTrigger *t;
    s32 i;

    for (i = 0; i < self->count; i++) {
        t = (BasicTrigger *)self->items[i];
        if (t != NULL) {
            VCALL(t, vptr, 0x0c, int (*)(BasicTrigger *, BasicScene *))(t, scene);
            GameObject_AddChild(&self->base, &((BasicTrigger *)self->items[i])->object->base,
                                0x402);
        }
    }
    return 1;
}

/* 0x00240c40 (388 B) vtable slot 30: back to the start: each trigger
   unfired at count 0, enabled as it starts, the toys its hide actions
   hid shown */
void Triggers_Restart(ToyList *self, BasicScene *scene)
{
    BasicTrigger *t;
    HideAnimationTriggerAction *a;
    KeyFramedModel *m;
    s32 i, j;

    for (i = 0; i < self->count; i++) {
        t = (BasicTrigger *)self->items[i];
        BIT_OF(t->object->flags, 0, 4) = 0;
        ((BasicTrigger *)self->items[i])->object->counter = 0;
        t = (BasicTrigger *)self->items[i];
        if (!(t->startEnabled == 0))
        VCALL(t->object, base.vptr, GO_SLOT_ACTIVATE, void (*)(TriggerObject *))(t->object);
    else
        VCALL(t->object, base.vptr, GO_SLOT_DEACTIVATE, void (*)(TriggerObject *))(t->object);
    for (j = 0; j < ((BasicTrigger *)self->items[i])->actionCount; j++) {
        a = (HideAnimationTriggerAction *)((BasicTrigger *)self->items[i])->actions[j];
        if (a->base.kind == TRIGACT_HIDE_ANIMATION) {
            m = (KeyFramedModel *)scene->dynamicModels->items[a->toy];
            VCALL(m->character->vbase, vptr, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(
                m->character->vbase);
        }
    }
    }
}

/* ---- the particle emitters ---- */

/* 0x00240dd0 (220 B) */
ParticleEmitterTempData *ParticleEmitterTempData_ctor(ParticleEmitterTempData *self)
{
    self->vptr = EMITTER_TEMPDATA_VTABLE;
    VU0_SET_DEFAULT(&self->offset);
    Str_CopySize(self->attachTo, "none", 0x104)
    Str_CopySize(self->emitterFile, "none", 0x104)
    self->startingZone = 0;
    self->type = 0;
    self->offset = s_origin;
    return self;
}

/* 0x00240eb0 (328 B) vtable slot 0: the zone, kind and what the group
   attaches to ("AttachToSoultree", "ChildObject"; none: one at
   "Position"), its instances and offset, the emitter's file and
   "StartOn". 1 */
int ParticleEmitterTempData_Read(ParticleEmitterTempData *self, ParameterBlock *pb)
{
    ParameterBlock_GetInt(pb, "StartingZone", 0, &self->startingZone);
    ParameterBlock_GetInt(pb, "TypeID", 0, &self->type);
    ParameterBlock_GetString(pb, "AttachToSoultree", "NONE", self->attachTo, -1);
    if (strcmp(self->attachTo, "NONE") == 0) {
        ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->offset.x);
        self->instanceCount = 1;
    } else {
        ParameterBlock_GetString(pb, "ChildObject", "NONE", self->childObject, -1);
        ParameterBlock_GetVector(pb, "OffsetFromSoultree", &s_origin.x, &self->offset.x);
        ParameterBlock_GetInt(pb, "NumberOfInstances", 1, &self->instanceCount);
    }
    ParameterBlock_GetString(pb, "EmitterFilename", "NONE", self->emitterFile, -1);
    ParameterBlock_GetInt(pb, "StartOn", 1, &self->startOn);
    return 1;
}

/* 0x00241000 (28 B) */
SceneParticleEmitter *SceneParticleEmitter_ctor(SceneParticleEmitter *self)
{
    self->vptr = SCENE_EMITTER_VTABLE;
    self->emitters = NULL;
    self->data = NULL;
    return self;
}

/* 0x00241020 (136 B) */
SceneParticleEmitter *SceneParticleEmitter_dtor(SceneParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->vptr = SCENE_EMITTER_VTABLE;
        if (self->data != NULL) {
            Mem_Delete(self->data);
            self->data = NULL;
        }
        if (self->emitters != NULL) {
            Mem_FreeUntagged(self->emitters);
            self->emitters = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002410b0 (104 B) vtable slot 0: its values */
void SceneParticleEmitter_Read(SceneParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitterTempData *d;

    d = (ParticleEmitterTempData *)Mem_New(0x340, kFile, 0x829);
    if (d != NULL)
        d = ParticleEmitterTempData_ctor(d);
    self->data = d;
    VCALL(self->data, vptr, 0x08, int (*)(ParticleEmitterTempData *, ParameterBlock *))(self->data,
                                                                                       pb);
}

/* the file name in path (name and extension) is name, case aside
   (inlined four times) */
static inline int Path_FileIs(const char *path, const char *name)
{
    char drive[4];
    char dir[0x100];
    char file[0x110];
    char ext[0x10c];

    SplitPath(path, drive, dir, file, ext);
    strcat(file, ext);
    return stricmp(file, name) == 0;
}

/* Path_FileIs into the caller's buffers (inlined) */
static inline int Path_FileIs_In(char *drive, char *dir, char *file, char *ext, const char *path, const char *name)
{
    SplitPath(path, drive, dir, file, ext);
    strcat(file, ext);
    return stricmp(file, name) == 0;
}

/* the group's instances of one emitter class: their array, each made
   (a case of the kind) */
#define GROUP_NEW(arr, T, size, line) \
    arr = (T **)Mem_Alloc(self->data->instanceCount << 2, kFile, (line)); \
    for (i = 0; i < self->data->instanceCount; i++) { \
        void *p_ = (void *)Mem_New((size), kFile, (line) + 2); \
 \
        if (p_ != NULL) \
            p_ = (void *)T##_ctor((T *)p_, 1); \
        arr[i] = (T *)p_; \
    } \
    self->emitters = (GameObject **)arr

/* the next instance attached (SceneParticleEmitter slot 2) and, when it
   took, a child of the scene's emitters */
#define GROUP_ATTACH_ONE(arr, node) \
    if (VCALL(self, vptr, SCENEEMIT_SLOT_ATTACH, \
              int (*)(SceneParticleEmitter *, BasicScene *, GameObject *, SoultreeNode *))( \
            self, scene, (GameObject *)(arr)[placed], (node)) != 0) \
        GameObject_AddChild(&scene->particleEmitters->base, (GameObject *)(arr)[placed], 0x402)

/* GROUP_ATTACH_ONE from the kind's array (inlined three times) */
#define GROUP_ATTACH(node) \
    switch (self->type) { \
    case EMITTER_SMOKE: \
        GROUP_ATTACH_ONE(smoke, node); \
        break; \
    case EMITTER_DUST: \
        GROUP_ATTACH_ONE(dust, node); \
        break; \
    case EMITTER_SPARK: \
        GROUP_ATTACH_ONE(spark, node); \
        break; \
    case EMITTER_FIRE: \
        GROUP_ATTACH_ONE(fire, node); \
        break; \
    case EMITTER_EXPLOSION: \
        GROUP_ATTACH_ONE(explosion, node); \
        break; \
    case EMITTER_FIREWORK: \
        GROUP_ATTACH_ONE(firework, node); \
        break; \
    case EMITTER_FOG: \
        GROUP_ATTACH_ONE(fog, node); \
        break; \
    case EMITTER_SNOW: \
        GROUP_ATTACH_ONE(snow, node); \
        break; \
    }

/* 0x00241120 (4096 B) vtable slot 1: the group's instances made (of the
   kind's emitter class); with nothing to attach to, the first one
   placed alone; else one per zone model, then per toy (the character's
   body, the car's model; its "ChildObject" node), whose name matches,
   until all are placed. Its values freed. 0 without a file or
   instances, or for an unknown kind */
int SceneParticleEmitter_Create(SceneParticleEmitter *self, BasicScene *scene)
{
    SoultreeNode *node;
    s32 j;
    char drive[4];
    char dir[0x100];
    char file[0x110];
    char ext[0x10c];
    SmokeParticleEmitter **smoke;
    DustParticleEmitter **dust;
    SparkParticleEmitter **spark;
    FireParticleEmitter **fire;
    ExplosionParticleEmitter **explosion;
    FireworkParticleEmitter **firework;
    FogParticleEmitter **fog;
    SnowParticleEmitter **snow;
    SceneObjectList *l;
    ToyList *toys;
    StandardStaticModel *m;
    BasicDynamicModel *t;
    s32 placed, i, z;

    if (stricmp(self->data->emitterFile, "NONE") == 0)
        return 0;
    self->type = self->data->type;
    if (!(self->data->instanceCount < 1)) {
        switch (self->type) {
        case EMITTER_SMOKE:
            GROUP_NEW(smoke, SmokeParticleEmitter, 0x280, 0x849);
            break;
        case EMITTER_DUST:
            GROUP_NEW(dust, DustParticleEmitter, 0x230, 0x850);
            break;
        case EMITTER_SPARK:
            GROUP_NEW(spark, SparkParticleEmitter, 0x260, 0x857);
            break;
        case EMITTER_FIRE:
            GROUP_NEW(fire, FireParticleEmitter, 0x250, 0x85e);
            break;
        case EMITTER_EXPLOSION:
            GROUP_NEW(explosion, ExplosionParticleEmitter, 0x250, 0x865);
            break;
        case EMITTER_FIREWORK:
            GROUP_NEW(firework, FireworkParticleEmitter, 0x270, 0x86c);
            break;
        case EMITTER_FOG:
            GROUP_NEW(fog, FogParticleEmitter, 0x270, 0x873);
            break;
        case EMITTER_SNOW:
            GROUP_NEW(snow, SnowParticleEmitter, 0x260, 0x87a);
            break;
        default:
            return 0;
        }
        self->count = self->data->instanceCount;
        self->started = self->data->startOn;
    } else {
        return 0;
    }
    if (stricmp(self->data->attachTo, "NONE") != 0) {
        placed = 0;
        for (z = 0; z < scene->zoneCount; z++) {
            {
                SceneObjectList *models = scene->zoneModels[z];
                for (j = 0; j < models->count; j++) {
                    m = (StandardStaticModel *)models->items[j];
                    if (m == NULL || m->model == NULL
                        || stricmp(m->model->node.name, self->data->attachTo) != 0)
                        continue;
                    node = &m->model->node;
                    if (stricmp(self->data->childObject, "NONE") != 0)
                        node = (SoultreeNode *)SoultreeObject_FindByName(node, self->data->childObject);
                    GROUP_ATTACH(node);
                    placed++;
                    if (placed >= self->data->instanceCount)
                        break;
                }
            }
            if (placed >= self->data->instanceCount)
                break;
        }
        toys = scene->dynamicModels;
        if (toys != NULL && placed < self->data->instanceCount) {
            for (j = 0; j < toys->count; j++) {
                t = (BasicDynamicModel *)toys->items[j];
                if (t == NULL)
                    continue;
                if (t->kind == TOY_KEYFRAMED) {
                    KeyFramedModel *k = (KeyFramedModel *)t;

                    SplitPath(((Character *)k->character)->name, drive, dir, file, ext);
                    strcat(file, ext);
                    if (stricmp(file, self->data->attachTo) != 0)
                        continue;
                    node = k->character->body;
                    if (stricmp(self->data->childObject, "NONE") != 0)
                        node = (SoultreeNode *)SoultreeObject_FindByName(node, self->data->childObject);
                    GROUP_ATTACH(node);
                    placed++;
                    if (placed >= self->data->instanceCount)
                        break;
                } else if (t->kind == TOY_PROCEDURAL) {
                    ProceduralModel *pm = (ProceduralModel *)t;

                    SplitPath(pm->car->name, drive, dir, file, ext);
                    strcat(file, ext);
                    if (stricmp(file, self->data->attachTo) != 0)
                        continue;
                    node = ((PhysicsRigidBody *)pm->car)->model;
                    if (stricmp(self->data->childObject, "NONE") != 0)
                        node = (SoultreeNode *)SoultreeObject_FindByName(node, self->data->childObject);
                    GROUP_ATTACH(node);
                    placed++;
                    if (placed >= self->data->instanceCount)
                        break;
                }
            }
        }
    } else {
        if (VCALL(self, vptr, SCENEEMIT_SLOT_ATTACH,
                  int (*)(SceneParticleEmitter *, BasicScene *, GameObject *, SoultreeNode *))(
                self, scene, self->emitters[0], NULL) != 0)
            GameObject_AddChild(&scene->particleEmitters->base, self->emitters[0], 0x402);
        else
            return 0;
    }
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* one emitter type attached: set up on the scene's particles, placed (twice,
   as the original) when it has no node, started or stopped */
#define EMITTER_ATTACH(T, PLACE) \
    {  \
        T *em = (T *)e;  \
        T##_Setup(em, scene->particles, self->data->emitterFile, node, &self->data->offset);  \
        if (node == NULL) {  \
            PLACE;  \
            PLACE;  \
        }  \
        if (self->started != 0) {  \
            VCALL((GameObject *)em, vptr, PE_SLOT_START, void (*)(GameObject *))((GameObject *)em);  \
            VCALL((GameObject *)em, vptr, GO_SLOT_ACTIVATE, void (*)(GameObject *))((GameObject *)em);  \
        } else {  \
            VCALL((GameObject *)em, vptr, PE_SLOT_STOP, void (*)(GameObject *))((GameObject *)em);  \
            VCALL((GameObject *)em, vptr, GO_SLOT_DEACTIVATE, void (*)(GameObject *))((GameObject *)em);  \
        }  \
    }

/* the same for an emitter that is not placed */
#define EMITTER_ATTACH_FIXED(T) \
    {  \
        T *em = (T *)e;  \
        T##_Setup(em, scene->particles, self->data->emitterFile, node, &self->data->offset);  \
        if (self->started != 0) {  \
            VCALL((GameObject *)em, vptr, PE_SLOT_START, void (*)(GameObject *))((GameObject *)em);  \
            VCALL((GameObject *)em, vptr, GO_SLOT_ACTIVATE, void (*)(GameObject *))((GameObject *)em);  \
        } else {  \
            VCALL((GameObject *)em, vptr, PE_SLOT_STOP, void (*)(GameObject *))((GameObject *)em);  \
            VCALL((GameObject *)em, vptr, GO_SLOT_DEACTIVATE, void (*)(GameObject *))((GameObject *)em);  \
        }  \
    }

/* 0x00242120 (1408 B) vtable slot 2: emitter e set up for the kind (the
   environment's particles, the file, attached to node at the offset;
   alone, placed at it twice), then started or stopped as the group
   starts. 0 for an unknown kind */
int SceneParticleEmitter_Attach(SceneParticleEmitter *self, BasicScene *scene, GameObject *e,
                                SoultreeNode *node)
{
    switch (self->type) {
    case EMITTER_SMOKE:
        EMITTER_ATTACH(SmokeParticleEmitter, ParticleEmitter_SetPosition((ParticleEmitter *)em, &self->data->offset));
        break;
    case EMITTER_DUST:
        EMITTER_ATTACH(DustParticleEmitter, DustParticleEmitter_SetPositionScale(em, 0.5f, &self->data->offset));
        break;
    case EMITTER_SPARK:
        EMITTER_ATTACH(SparkParticleEmitter, ParticleEmitter_SetPosition((ParticleEmitter *)em, &self->data->offset));
        break;
    case EMITTER_FIRE:
        EMITTER_ATTACH(FireParticleEmitter, ParticleEmitter_SetPosition((ParticleEmitter *)em, &self->data->offset));
        break;
    case EMITTER_EXPLOSION:
        EMITTER_ATTACH(ExplosionParticleEmitter, ParticleEmitter_SetPosition((ParticleEmitter *)em, &self->data->offset));
        break;
    case EMITTER_FIREWORK:
        EMITTER_ATTACH(FireworkParticleEmitter, ParticleEmitter_SetPosition((ParticleEmitter *)em, &self->data->offset));
        break;
    case EMITTER_FOG:
        EMITTER_ATTACH_FIXED(FogParticleEmitter);
        break;
    case EMITTER_SNOW:
        EMITTER_ATTACH(SnowParticleEmitter, ParticleEmitter_SetPosition((ParticleEmitter *)em, &self->data->offset));
        break;
    default:
        return 0;
    }
    return 1;
}

/* 0x002426a0 (60 B) */
ToyList *ParticleEmitters_ctor(ToyList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = PARTICLE_EMITTERS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x002426e0 (208 B) vtable slot 0 */
ToyList *ParticleEmitters_dtor(ToyList *self, short flag)
{
    SceneParticleEmitter *g;
    s32 i;

    if (self != NULL) {
        self->base.vptr = PARTICLE_EMITTERS_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                g = (SceneParticleEmitter *)self->items[i];
                if (g != NULL)
                    SceneParticleEmitter_dtor(g, 1);
            }
            Mem_FreeUntagged(self->items);
            self->items = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002427b0 (392 B) vtable slot 27: "ParticleEmitters": the groups after
   those already read ("ParticleEmitter<n>", numbered from 1 in each
   file); 0 without the section */
int ParticleEmitters_Load(ToyList *self, ParameterBlock *pb)
{
    char section[0x10c];
    SceneParticleEmitter *g;
    s32 n;
    s32 i;
    s32 first;
    s32 end;

    if (ParameterBlock_SelectSection(pb, "ParticleEmitters") == 0)
        return 0;
    ParameterBlock_GetInt(pb, "NumberOfEmitters", 0, &n);
    if (n > 0) {
        if (self->items != NULL) {
            first = self->count;
            self->count = first + n;
            end = self->count;
            self->items = (void **)Mem_Realloc(self->items, self->count << 2, kFile, 0xa48);
        } else {
            self->count = n;
            end = self->count;
            first = 0;
            self->items = (void **)Mem_Alloc(self->count << 2, kFile, 0xa4e);
        }
        for (i = first; i < end; i++) {
            snprintf(section, 0x104, "ParticleEmitter%d", i + 1 - first);
            if (ParameterBlock_SelectSection(pb, section) == 0)
                continue;
            g = (SceneParticleEmitter *)Mem_New(0x18, kFile, 0xa59);
            if (g != NULL)
                g = SceneParticleEmitter_ctor(g);
            self->items[i] = g;
            g = (SceneParticleEmitter *)self->items[i];
            VCALL(g, vptr, 0x08, void (*)(SceneParticleEmitter *, ParameterBlock *))(g, pb);
        }
    }
    return 1;
}

/* 0x00242940 (16 B) vtable slot 12 */
int ParticleEmitters_Tick(ToyList *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* 0x00242950 (128 B) vtable slot 28: each group made. 1 */
int ParticleEmitters_Create(ToyList *self, BasicScene *scene)
{
    SceneParticleEmitter *g;
    s32 i;

    for (i = 0; i < self->count; i++) {
        g = (SceneParticleEmitter *)self->items[i];
        VCALL(g, vptr, SCENEEMIT_SLOT_CREATE, int (*)(SceneParticleEmitter *, BasicScene *))(g,
                                                                                           scene);
    }
    return 1;
}

/* 0x002429d0 (188 B) vtable slot 29: the first single emitter whose file
   holds name (NULL when none does) */
GameObject *ParticleEmitters_Find(ToyList *self, const char *name)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (strstr(((ParticleEmitter *)((SceneParticleEmitter *)self->items[i])->emitters[0])->path, name) != NULL && ((SceneParticleEmitter *)self->items[i])->count == 1)
            return ((SceneParticleEmitter *)self->items[i])->emitters[0];
    }
    return NULL;
}

/* ---- the camera facing objects ---- */

/* 0x00242a90 (60 B) */
ToyList *CameraFacingObjects_ctor(ToyList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = CAMERA_FACING_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00242ad0 (212 B) vtable slot 0 (the array not cleared) */
ToyList *CameraFacingObjects_dtor(ToyList *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = CAMERA_FACING_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                Mem_FreeUntagged(((CameraFacingObject *)self->items[i])->instances);
                Mem_Delete(self->items[i]);
            }
            Mem_FreeUntagged(self->items);
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a string's terminator at n (inlined: the base added first) */
static inline void Str_Term(char *d, s32 n)
{
    *(d + n) = 0;
}

/* 0x00242bb0 (1076 B) "CameraFacingObjects": the objects after those
   already read ("CameraFacingObject<n>", numbered from 1 in each file):
   the model, instances, distances, locked axis and placement, the
   instances' slots cleared (one for a model made of its own) */
int CameraFacingObjects_Load(ToyList *self, ParameterBlock *pb)
{
#define ITEM_ ((CameraFacingObject *)self->items[i])
    char section[0x110];
    char name[0x110];
    Vec4 axis, pos, look, up;
    CameraFacingObject *o;
    s32 n, first, end, i, count, k;
    float minDistance, maxDistance, fade;

    if (ParameterBlock_SelectSection(pb, "CameraFacingObjects") == 0)
        return;
    {
        ParameterBlock_GetInt(pb, "NumberOfCameraFacingObjects", 0, &n);
        if (!(n <= 0)) {
            if (self->items != NULL) {
                first = self->count;
                self->count = first + n;
                end = self->count;
                self->items = (void **)Mem_Realloc(self->items, end << 2, kFile, 0xab6);
            } else {
                self->count = n;
                end = self->count;
                first = 0;
                self->items = (void **)Mem_Alloc(end << 2, kFile, 0xabc);
            }
            for (i = first; i < end; i++) {
                snprintf(section, 0x104, "CameraFacingObject%d", i + 1 - first);
                if (ParameterBlock_SelectSection(pb, section) == 0)
                    continue;
                Vec4_Default(&axis);
                Vec4_Default(&pos);
                Vec4_Default(&look);
                Vec4_Default(&up);
                ParameterBlock_GetString(pb, "ObjectName", "none", name, -1);
                ParameterBlock_GetInt(pb, "NumberOfInstances", 1, &count);
                ParameterBlock_GetFloat(pb, "MinDistance", 0.0f, &minDistance);
                ParameterBlock_GetFloat(pb, "MaxDistance", 0.0f, &maxDistance);
                ParameterBlock_GetFloat(pb, "FadeDistance", 0.0f, &fade);
                ParameterBlock_GetVector(pb, "LockedAxis", &s_origin.x, &axis.x);
                ParameterBlock_GetVector(pb, "Position", &s_origin.x, &pos.x);
                ParameterBlock_GetVector(pb, "Look", &s_origin.x, &look.x);
                ParameterBlock_GetVector(pb, "Up", &s_origin.x, &up.x);
                o = (CameraFacingObject *)Mem_New(0x170, kFile, 0xad6);
                if (o != NULL) {
                    Vec4_Default(&o->lockedAxis);
                    Vec4_Default(&o->pos);
                    Vec4_Default(&o->look);
                    Vec4_Default(&o->up);
                }
                self->items[i] = o;
                {
                    s32 n = 0x104;
                    s32 len = strlen(name);

                    len = (n - 1 < len) ? n - 1 : len;
                    n = len;
                    strncpy(ITEM_->name, name, n);
                    Str_Term(ITEM_->name, n);
                }
                ITEM_->instanceCount = count;
                ITEM_->minDistance = minDistance;
                ITEM_->maxDistance = maxDistance;
                ITEM_->fadeDistance = fade;
                ITEM_->lockedAxis = axis;
                ITEM_->pos = pos;
                ITEM_->look = look;
                ITEM_->up = up;
                if (count == 0) {
                    ITEM_->instances = (SoultreeNode **)Mem_New(4, kFile, 0xae3);
                    ITEM_->instances[0] = NULL;
                } else {
                    ITEM_->instances = (SoultreeNode **)Mem_Alloc(count << 2, kFile, 0xae7);
                    for (k = 0; k < count; k++)
                        ITEM_->instances[k] = NULL;
                }
            }
        }
    }
}
#undef ITEM_

/* 0x00242ff0 (1116 B) each object's instances found: none given, its
   model ("<name>.slt") made in the current zone at its placement; else
   the characters of that model, or failing them the first zone's
   models of that name, up to the instances wanted */
void CameraFacingObjects_Create(ToyList *self, BasicScene *scene)
{
    char path[0x110];
    CameraFacingObject *o;
    SoultreeNode *model;
    s32 i, j, found;
    StandardStaticModel *m;
    KeyFramedModel *t;

    if (self->count == 0)
        return;
    for (i = 0; i < self->count; i++) {
        o = (CameraFacingObject *)self->items[i];
        found = 0;
        if (o->instanceCount == 0) {
            snprintf(path, 0x104, "%s.slt", o->name);
            model = (SoultreeNode *)Mem_New(0x1d0, kFile, 0xb02);
            if (model != NULL)
                model = PSXRenderableObject_ctor(model, 1);
            ((CameraFacingObject *)self->items[i])->instances[0] = model;
            model = ((CameraFacingObject *)self->items[i])->instances[0];
            if (VCALL(model, vptr, RO_SLOT_LOAD, int (*)(SoultreeNode *, const char *, s32, s32))(
                    model, path, 0, 1) != 0) {
                Str_CopyMax(model->name, path, 0x3f);
                SoultreeObject_SetPositionVal(model, &((CameraFacingObject *)self->items[i])->pos);
                o = (CameraFacingObject *)self->items[i];
                SoultreeObject_SetOrientation(model, &o->look, &o->up, 1, 0, 0);
                SoultreeObject_InsertInSpace(model, scene->visSpaces[scene->zone], 1);
                GameObject_AddChild(&scene->zoneModels[scene->zone]->base,
                                    UPCAST_M(model, go), 0);
                ((CameraFacingObject *)self->items[i])->instanceCount = 1;
            }
            continue;
        }
        for (j = 0; j < scene->dynamicModels->count; j++) {
            t = (KeyFramedModel *)scene->dynamicModels->items[j];
            if (t == NULL || t->base.kind != TOY_KEYFRAMED)
                continue;
            SplitPath(t->character->model->name, NULL, NULL, path, NULL);
            if (stricmp(path, ((CameraFacingObject *)self->items[i])->name) == 0) {
                ((CameraFacingObject *)self->items[i])->instances[found++] = t->character->model;
                if (found >= ((CameraFacingObject *)self->items[i])->instanceCount)
                    break;
            }
        }
        if (found != 0)
            continue;
        for (j = 0; j < scene->zoneModels[0]->count; j++) {
            m = (StandardStaticModel *)scene->zoneModels[0]->items[j];
            if (m == NULL || m->base.type != STATIC_STANDARD || m->model == NULL)
                continue;
            Str_CopyMax(path, m->model->node.name, 0x103);
            Str_CutExtension(path);
            if (stricmp(path, ((CameraFacingObject *)self->items[i])->name) == 0) {
                ((CameraFacingObject *)self->items[i])->instances[found++] = &m->model->node;
                if (found >= ((CameraFacingObject *)self->items[i])->instanceCount)
                    break;
            }
        }
    }
}

/* v / |v| (VU0 RSQRT; the w kept) (inlined) */
static inline Vec4 Normalize3(const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float k = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    Vec4 r;

    r.x = v->x * k;
    r.y = v->y * k;
    r.z = v->z * k;
    r.w = v->w;
    return r;
#endif
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline Vec4 Cross3(const Vec4 *a, const Vec4 *b)
{
    Vec4 r;

    VU0_CROSS(&r, a, b);
    return r;
}

static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* v less its part along axis (inlined twice) */
#include "curated/v4.h"                 /* V4: the vector class */

#define VEC4_FLATTEN(v, axis) ((const V4 &)*(v) - (const V4 &)*(axis) * VU0_DOT3(v, axis))

/* a and b at the same point: the chain evaluated as a bool (an inline operator==) */
static inline bool Vec3_Eq(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a and b apart: the chain evaluated as a bool (an inline operator!=).
   On REFERENCES: a pointer parameter given `&s_origin` (a V4) takes an
   implicit V4 * -> Vec4 * cast, a node that makes the address of its y and
   z cost 3 against the local's 0, and a binary operator evaluates its
   right operand first when it costs over 2 more than the left */
static inline bool Vec3_Ne(const Vec4 &a, const Vec4 &b)
{
    bool r = a.x != b.x || a.y != b.y || a.z != b.z;

    return r;
}

/* 0x00243450 (2096 B) vtable slot 14: each instance in view turned to
   face the camera (about the locked axis when there is one: its forward
   turned by the angle between it and the camera's direction, both
   flattened), up kept toward y; hidden nearer than the minimum or
   farther than the maximum distance and faded over the fade distance
   (the distances taken as ints, as the original) */
int CameraFacingObjects_PrepareGeom(ToyList *self)
{
    static s8 s_init;                                       /* (gp) */
    static s32 s_unused;                                    /* 0x004a7b50 (-1) */
    Vec4 face, up, fwd0, fa, ua, fwd, pos, side, axis;
    VU0_SET_DEFAULT(&face);
    VU0_SET_DEFAULT(&up);
    VU0_SET_DEFAULT(&fwd0);
    VU0_SET_DEFAULT(&fa);
    VU0_SET_DEFAULT(&ua);
    VU0_SET_DEFAULT(&fwd);
    VU0_SET_DEFAULT(&pos);
    VU0_SET_DEFAULT(&side);
    VU0_SET_DEFAULT(&axis);
    Vec4 camPos;
    float dist, angle;
    s32 i, k, near, far, fade;

    camPos = g_renderer->camera->pos;
    if (s_init == 0) {
        s_unused = -1;
        s_init = 1;
    }
    for (i = 0; i < self->count; i++) {
        CameraFacingObject *o;

        o = (CameraFacingObject *)self->items[i];
        if (o->instances == NULL)
            continue;
        for (k = 0; k < ((CameraFacingObject *)self->items[i])->instanceCount; k++) {
            SoultreeNode *m;

            m = ((CameraFacingObject *)self->items[i])->instances[k];
            if (m == NULL || !((m->placement != NULL && SoultreePlacement_InView(m->placement)) || ((CameraFacingObject *)self->items[i])->instances[k]->placement == NULL))
                continue;
            SoultreeObject_GetPosition(((CameraFacingObject *)self->items[i])->instances[k], &pos);
            face = Vec4Diff(pos, camPos);
            dist = SQRTF(face.x * face.x + face.y * face.y + face.z * face.z);
            VU0_NORMALIZE(&face, &face);
            axis = ((CameraFacingObject *)self->items[i])->lockedAxis;
            if (Vec3_Ne(axis, s_origin)) {
                SoultreeObject_GetAxesIn(((CameraFacingObject *)self->items[i])->instances[k], NULL,
                                         &fa, &ua);
                fwd0 = fa;
                (V4 &)fa = VEC4_FLATTEN(&fa, &axis);
                VU0_NORMALIZE(&fa, &fa);
                (V4 &)face = VEC4_FLATTEN(&face, &axis);
                VU0_NORMALIZE(&face, &face);
                angle = FastAcosPrecise(VU0_DOT3(&fa, &face));
                VU0_Cross(&axis, &fa, &face);
                VU0_NORMALIZE(&axis, &axis);
                Vec4_RotateAbout(&axis, &fwd0, &fwd, angle);
                VU0_NORMALIZE(&fwd, &fwd);
            } else {
                fwd = face;
            }
            VU0_Cross(&side, &fwd, &s_axisY);
            VU0_NORMALIZE(&side, &side);
            VU0_Cross(&up, &side, &fwd);
            VU0_NORMALIZE(&up, &up);
            SoultreeObject_SetOrientationIn(((CameraFacingObject *)self->items[i])->instances[k], NULL,
                                            &fwd, &up, 0, 1, 0);
            o = (CameraFacingObject *)self->items[i];
            near = (s32)o->minDistance;
            far = (s32)o->maxDistance;
            fade = (s32)o->fadeDistance;
            if ((float)near > 0.0f) {
                if (dist < (float)near) {
                    SoultreeObject_Hide(o->instances[k]);
                } else {
                    SoultreeObject_Show(o->instances[k]);
                    if (dist < (float)(near + fade))
                        RenderableObject_ExchangeW190(
                            (RenderableObject *)((CameraFacingObject *)self->items[i])->instances[k],
                            (dist - (float)near) / (float)fade);
                }
            }
            if ((float)far > 0.0f) {
                if (dist > (float)far) {
                    SoultreeObject_Hide(((CameraFacingObject *)self->items[i])->instances[k]);
                } else {
                    SoultreeObject_Show(((CameraFacingObject *)self->items[i])->instances[k]);
                    if (dist > (float)(far - fade))
                        RenderableObject_ExchangeW190(
                            (RenderableObject *)((CameraFacingObject *)self->items[i])->instances[k],
                            ((float)far - dist) / (float)fade);
                }
            }
            SoultreeObject_UpdateSearch(((CameraFacingObject *)self->items[i])->instances[k]);
        }
    }
    return GameObject_PrepareGeom(&self->base);
}

/* ---- the segmented cords ---- */

/* 0x00243c80 (224 B) */
SegmentedCordTempData *SegmentedCordTempData_ctor(SegmentedCordTempData *self)
{
    self->vptr = CORD_TEMPDATA_VTABLE;
    VU0_SET_DEFAULT(&self->offset);
    Str_CopySize(self->attachTo, "", 0x104)
    Str_CopySize(self->segmentFile, "", 0x104)
    self->endSegmentFile = NULL;
    self->offset = s_origin;
    self->segmentCount = 0;
    self->separation = 0.0f;
    return self;
}

/* 0x00243d60 (336 B) vtable slot 0: the segments, what the cords attach
   to, their offset and instances, the segment files (the end one freed
   for "NONE"). 1 */
int SegmentedCordTempData_Read(SegmentedCordTempData *self, ParameterBlock *pb)
{
    ParameterBlock_GetInt(pb, "NumberOfSegments", 0, &self->segmentCount);
    ParameterBlock_GetFloat(pb, "SeparationDistance", 0.0f, &self->separation);
    ParameterBlock_GetString(pb, "AttachToSoultree", "NONE", self->attachTo, -1);
    ParameterBlock_GetString(pb, "ChildObject", "NONE", self->childObject, -1);
    ParameterBlock_GetVector(pb, "OffsetFromSoultree", &s_origin.x, &self->offset.x);
    ParameterBlock_GetInt(pb, "NumberOfInstances", 1, &self->instanceCount);
    ParameterBlock_GetString(pb, "SegmentFilename", "NONE", self->segmentFile, -1);
    self->endSegmentFile = (char *)Mem_Alloc(0x104, kFile, 0xbbe);
    ParameterBlock_GetString(pb, "EndSegmentFilename", "NONE", self->endSegmentFile, -1);
    if (stricmp(self->endSegmentFile, "NONE") == 0) {
        Mem_FreeUntagged(self->endSegmentFile);
        self->endSegmentFile = NULL;
    }
    return 1;
}

/* 0x00243eb0 (28 B) */
SceneSegmentedCord *SceneSegmentedCord_ctor(SceneSegmentedCord *self)
{
    self->vptr = SCENE_CORD_VTABLE;
    self->cords = NULL;
    self->data = NULL;
    return self;
}

/* 0x00243ed0 (136 B) */
SceneSegmentedCord *SceneSegmentedCord_dtor(SceneSegmentedCord *self, short flag)
{
    if (self != NULL) {
        self->vptr = SCENE_CORD_VTABLE;
        if (self->data != NULL) {
            Mem_Delete(self->data);
            self->data = NULL;
        }
        if (self->cords != NULL) {
            Mem_FreeUntagged(self->cords);
            self->cords = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00243f60 (104 B) vtable slot 0: its values */
void SceneSegmentedCord_Read(SceneSegmentedCord *self, ParameterBlock *pb)
{
    SegmentedCordTempData *d;

    d = (SegmentedCordTempData *)Mem_New(0x340, kFile, 0xbdf);
    if (d != NULL)
        d = SegmentedCordTempData_ctor(d);
    self->data = d;
    VCALL(self->data, vptr, 0x08, int (*)(SegmentedCordTempData *, ParameterBlock *))(self->data,
                                                                                     pb);
}

/* a cord set up on node in space and a child of the scene's cords
   (inlined three times) */
#define Cord_Attach(self, scene, c, space, node) \
    do { \
    SegmentedCordTempData *d = (self)->data; \
 \
    SegmentedCord_Init((c), d->segmentCount, d->separation, d->segmentFile, (scene), (space), (node), &d->offset, d->endSegmentFile); \
    GameObject_AddChild(&(scene)->cords->base, &(c)->base, 2); \
    } while (0)

/* 0x00243fd0 (1288 B) vtable slot 1: the cords made, one per zone model,
   then per toy (in its zone), whose name matches, until all are made;
   its values freed. 0 without segments' file, attachment or
   instances */
int SceneSegmentedCord_Create(SceneSegmentedCord *self, BasicScene *scene)
{
    char drive[4];
    char dir[0x100];
    char file[0x110];
    char ext[0x10c];
    StandardStaticModel *m;
    s32 j;
    SceneObjectList *l;
    ToyList *dm;
    BasicDynamicModel *t;
    SegmentedCord *c;
    SoultreeNode *node;
    s32 placed, i, z;
    KeyFramedModel *tp;
    ProceduralModel *pp;

    if (stricmp(self->data->segmentFile, "NONE") == 0)
        return 0;
    if (stricmp(self->data->attachTo, "NONE") == 0)
        return 0;
    if (!(self->data->instanceCount < 1)) {
        self->count = self->data->instanceCount;
        self->cords = (SegmentedCord **)Mem_Alloc(self->count << 2, kFile, 0xbf4);
        for (i = 0; i < self->count; i++) {
            c = (SegmentedCord *)Mem_New(0x80, kFile, 0xbf6);
            if (c != NULL)
                c = SegmentedCord_ctor(c, 1);
            self->cords[i] = c;
        }
    } else {
        return 0;
    }
    placed = 0;
    for (z = 0; z < scene->zoneCount; z++) {
        l = scene->zoneModels[z];
        for (j = 0; j < l->count; j++) {
            m = (StandardStaticModel *)l->items[j];
            if (m == NULL || m->model == NULL
                || stricmp(m->model->node.name, self->data->attachTo) != 0)
                continue;
            node = &m->model->node;
            if (stricmp(self->data->childObject, "NONE") != 0)
                node = SoultreeObject_FindByName(node, self->data->childObject);
            Cord_Attach(self, scene, self->cords[placed], z, node);
            placed++;
            if (placed >= self->data->instanceCount)
                break;
        }
        if (placed >= self->data->instanceCount)
            break;
    }
    dm = scene->dynamicModels;
    if (dm != NULL && placed < self->data->instanceCount) {
        for (j = 0; j < dm->count; j++) {
            t = (BasicDynamicModel *)dm->items[j];
            if (t == NULL)
                continue;
            if (t->kind == TOY_KEYFRAMED) {
                tp = (KeyFramedModel *)t;
                SplitPath(((Character *)tp->character)->name, drive, dir, file, ext);
                strcat(file, ext);
                if (stricmp(file, self->data->attachTo) != 0)
                    continue;
                node = tp->character->body;
                if (stricmp(self->data->childObject, "NONE") != 0)
                    node = SoultreeObject_FindByName(node, self->data->childObject);
                Cord_Attach(self, scene, self->cords[placed], t->visSpace->id, node);
                placed++;
                if (placed >= self->data->instanceCount)
                    break;
            } else if (t->kind == TOY_PROCEDURAL) {
                pp = (ProceduralModel *)t;
                SplitPath(pp->car->name, drive, dir, file, ext);
                strcat(file, ext);
                if (stricmp(file, self->data->attachTo) != 0)
                    continue;
                node = ((PhysicsRigidBody *)pp->car)->model;
                if (stricmp(self->data->childObject, "NONE") != 0)
                    node = SoultreeObject_FindByName(node, self->data->childObject);
                Cord_Attach(self, scene, self->cords[placed], t->visSpace->id, node);
                placed++;
                if (placed >= self->data->instanceCount)
                    break;
            }
        }
    }
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x002444e0 (60 B) */
ToyList *SegmentedCords_ctor(ToyList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SEGMENTED_CORDS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00244520 (208 B) vtable slot 0 */
ToyList *SegmentedCords_dtor(ToyList *self, short flag)
{
    SceneSegmentedCord *c;
    s32 i;

    if (self != NULL) {
        self->base.vptr = SEGMENTED_CORDS_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                c = (SceneSegmentedCord *)self->items[i];
                if (c != NULL)
                    SceneSegmentedCord_dtor(c, 1);
            }
            Mem_FreeUntagged(self->items);
            self->items = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002445f0 (392 B) vtable slot 27: "SegmentedCords": the cords after
   those already read ("SegmentedCord<n>", numbered from 1 in each file);
   0 without the section */
int SegmentedCords_Load(ToyList *self, ParameterBlock *pb)
{
    char section[0x10c];
    SceneSegmentedCord *c;
    s32 n;
    s32 i;
    s32 first;
    s32 end;

    if (ParameterBlock_SelectSection(pb, "SegmentedCords") == 0)
        return 0;
    ParameterBlock_GetInt(pb, "NumberOfCords", 0, &n);
    if (n > 0) {
        if (self->items != NULL) {
            first = self->count;
            self->count = first + n;
            end = self->count;
            self->items = (void **)Mem_Realloc(self->items, self->count << 2, kFile, 0xcac);
        } else {
            self->count = n;
            end = self->count;
            first = 0;
            self->items = (void **)Mem_Alloc(self->count << 2, kFile, 0xcb2);
        }
        for (i = first; i < end; i++) {
            snprintf(section, 0x104, "SegmentedCord%d", i + 1 - first);
            if (ParameterBlock_SelectSection(pb, section) == 0)
                continue;
            c = (SceneSegmentedCord *)Mem_New(0x10, kFile, 0xcbd);
            if (c != NULL)
                c = SceneSegmentedCord_ctor(c);
            self->items[i] = c;
            c = (SceneSegmentedCord *)self->items[i];
            VCALL(c, vptr, 0x08, void (*)(SceneSegmentedCord *, ParameterBlock *))(c, pb);
        }
    }
    return 1;
}

/* 0x00244780 (16 B) vtable slot 12 */
int SegmentedCords_Tick(ToyList *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* 0x00244790 (128 B) vtable slot 28: each cord made. 1 */
int SegmentedCords_Create(ToyList *self, BasicScene *scene)
{
    SceneSegmentedCord *c;
    s32 i;

    for (i = 0; i < self->count; i++) {
        c = (SceneSegmentedCord *)self->items[i];
        VCALL(c, vptr, 0x0c, int (*)(SceneSegmentedCord *, BasicScene *))(c, scene);
    }
    return 1;
}

/* ---- DynamicArray<int> (DynamicArray.h's inline methods) ---- */

/* 0x00244810 (92 B) capacity slots (none for 0) */
IntArray *IntArray_ctor(IntArray *self, s32 capacity, s32 maxSize)
{
    self->useDefault = 0;
    self->capacity = capacity;
    self->maxSize = maxSize;
    self->used = 0;
    if (!(self->capacity < 1))
        self->data = (s32 *)Mem_Alloc(self->capacity << 2, "DynamicArray.h", 0x37);
    else
        self->data = NULL;
    return self;
}

/* 0x00244870 (104 B) element i, grown to twice past it when beyond the
   capacity */
s32 *IntArray_At(IntArray *self, s32 i)
{
    if (i >= self->capacity)
        IntArray_Resize(self, (i + 1) * 2);
    if (i + 1 > self->used)
        self->used = i + 1;
    return &self->data[i];
}

/* 0x002448e0 (480 B) n slots: the kept ones copied, new ones the
   default when it is used; a shrink drops used to n - 1. 0 for none or
   when the block is not had */
int IntArray_Resize(IntArray *self, s32 n)
{
    s32 *old;
    s32 keep, i;

    if (n < 1)
        return 0;
    if (n < self->capacity)
        self->used = n - 1;
    old = self->data;
    self->data = (s32 *)Mem_Alloc(n << 2, "DynamicArray.h", 0x4b);
    if (self->data == NULL)
        return 0;
    keep = self->capacity;
    keep = (keep < n) ? keep : n;
    for (i = 0; i < keep; i++)
        self->data[i] = old[i];
    if (self->capacity < keep && self->useDefault != 0)
        for (i = self->capacity; i < keep; i++)
            self->data[i] = self->def;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042f440 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042f458 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042f468 */
static const void *SegmentedCords_typeinfo_bases[] = {       /* 0x0042f470 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SegmentedCords_typeinfo[2] = { "SegmentedCords", SegmentedCords_typeinfo_bases };      /* 0x0042f488 */
static const void *SceneSegmentedCord_typeinfo[2] = { "SceneSegmentedCord", 0 };  /* 0x0042f4a8 */
static const void *SegmentedCordTempData_typeinfo[2] = { "SegmentedCordTempData", 0 }; /* 0x0042f4c8 */
static const void *CameraFacingObjects_typeinfo_bases[] = {  /* 0x0042f4d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CameraFacingObjects_typeinfo[2] = { "CameraFacingObjects", CameraFacingObjects_typeinfo_bases }; /* 0x0042f4e8 */
static const void *ParticleEmitters_typeinfo_bases[] = {     /* 0x0042f4f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleEmitters_typeinfo[2] = { "ParticleEmitters", ParticleEmitters_typeinfo_bases };    /* 0x0042f508 */
static const void *SceneParticleEmitter_typeinfo[2] = { "SceneParticleEmitter", 0 }; /* 0x0042f528 */
static const void *ParticleEmitterTempData_typeinfo[2] = { "ParticleEmitterTempData", 0 }; /* 0x0042f548 */
static const void *Triggers_typeinfo_bases[] = {             /* 0x0042f550 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Triggers_typeinfo[2] = { "Triggers", Triggers_typeinfo_bases };            /* 0x0042f568 */
static const void *BasicTrigger_typeinfo[2] = { "BasicTrigger", 0 };        /* 0x0042f580 */
static const void *BasicTriggerActionCreation_typeinfo[2] = { "BasicTriggerActionCreation", 0 }; /* 0x0042f5b0 */
static const void *BasicTriggerAction_typeinfo[2] = { "BasicTriggerAction", 0 };  /* 0x0042f5f8 */
static const void *ParticlesTriggerAction_typeinfo_bases[] = { /* 0x0042f600 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *ParticlesTriggerAction_typeinfo[2] = { "ParticlesTriggerAction", ParticlesTriggerAction_typeinfo_bases }; /* 0x0042f610 */
static const void *ShaderPassTriggerAction_typeinfo_bases[] = { /* 0x0042f638 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *ShaderPassTriggerAction_typeinfo[2] = { "ShaderPassTriggerAction", ShaderPassTriggerAction_typeinfo_bases }; /* 0x0042f648 */
static const void *PhysicsObjectTriggerAction_typeinfo_bases[] = { /* 0x0042f670 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *PhysicsObjectTriggerAction_typeinfo[2] = { "PhysicsObjectTriggerAction", PhysicsObjectTriggerAction_typeinfo_bases }; /* 0x0042f680 */
static const void *StopSoundTriggerAction_typeinfo_bases[] = { /* 0x0042f6a8 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *StopSoundTriggerAction_typeinfo[2] = { "StopSoundTriggerAction", StopSoundTriggerAction_typeinfo_bases }; /* 0x0042f6b8 */
static const void *SoundTriggerAction_typeinfo_bases[] = {   /* 0x0042f6d8 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *SoundTriggerAction_typeinfo[2] = { "SoundTriggerAction", SoundTriggerAction_typeinfo_bases };  /* 0x0042f6e8 */
static const void *AnimatedTexMapTriggerAction_typeinfo_bases[] = { /* 0x0042f710 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *AnimatedTexMapTriggerAction_typeinfo[2] = { "AnimatedTexMapTriggerAction", AnimatedTexMapTriggerAction_typeinfo_bases }; /* 0x0042f720 */
static const void *EnableTriggerAction_typeinfo_bases[] = {  /* 0x0042f748 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *EnableTriggerAction_typeinfo[2] = { "EnableTriggerAction", EnableTriggerAction_typeinfo_bases }; /* 0x0042f758 */
static const void *HideAnimationTriggerAction_typeinfo_bases[] = { /* 0x0042f780 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *HideAnimationTriggerAction_typeinfo[2] = { "HideAnimationTriggerAction", HideAnimationTriggerAction_typeinfo_bases }; /* 0x0042f790 */
static const void *ResetAnimationTriggerAction_typeinfo_bases[] = { /* 0x0042f7c0 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *ResetAnimationTriggerAction_typeinfo[2] = { "ResetAnimationTriggerAction", ResetAnimationTriggerAction_typeinfo_bases }; /* 0x0042f7d0 */
static const void *AnimationSequenceChangeTriggerAction_typeinfo_bases[] = { /* 0x0042f808 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *AnimationSequenceChangeTriggerAction_typeinfo[2] = { "AnimationSequenceChangeTriggerAction", AnimationSequenceChangeTriggerAction_typeinfo_bases }; /* 0x0042f818 */
static const void *AnimationTriggerAction_typeinfo_bases[] = { /* 0x0042f838 */
    (void *)BasicTriggerAction_typeinfo, 0, 0, 0,
};
static const void *AnimationTriggerAction_typeinfo[2] = { "AnimationTriggerAction", AnimationTriggerAction_typeinfo_bases }; /* 0x0042f848 */
static const void *DynamicModels_typeinfo_bases[] = {        /* 0x0042f860 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *DynamicModels_typeinfo[2] = { "DynamicModels", DynamicModels_typeinfo_bases };       /* 0x0042f878 */
static const void *BasicDynamicModel_typeinfo[2] = { "BasicDynamicModel", 0 };   /* 0x0042f8a8 */
static const void *ProceduralModel_typeinfo_bases[] = {      /* 0x0042f8b0 */
    (void *)BasicDynamicModel_typeinfo, 0, 0, 0,
};
static const void *ProceduralModel_typeinfo[2] = { "ProceduralModel", ProceduralModel_typeinfo_bases };     /* 0x0042f8c0 */
static const void *KeyFramedModel_typeinfo_bases[] = {       /* 0x0042f8d8 */
    (void *)BasicDynamicModel_typeinfo, 0, 0, 0,
};
static const void *KeyFramedModel_typeinfo[2] = { "KeyFramedModel", KeyFramedModel_typeinfo_bases };      /* 0x0042f8e8 */
static const void *DynamicModelTempData_typeinfo[2] = { "DynamicModelTempData", 0 }; /* 0x0042f928 */
static const void *KeyFramedTempData_typeinfo_bases[] = {    /* 0x0042f930 */
    (void *)DynamicModelTempData_typeinfo, 0, 0, 0,
};
static const void *KeyFramedTempData_typeinfo[2] = { "KeyFramedTempData", KeyFramedTempData_typeinfo_bases };   /* 0x0042f940 */
static const void *ProceduralTempData_typeinfo_bases[] = {   /* 0x0042f968 */
    (void *)DynamicModelTempData_typeinfo, 0, 0, 0,
};
static const void *ProceduralTempData_typeinfo[2] = { "ProceduralTempData", ProceduralTempData_typeinfo_bases };  /* 0x0042f978 */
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
void *SegmentedCords_vtable[] = {             /* 0x00458e30 */
    (void *)SegmentedCords_typeinfo, 0, (void *)SegmentedCords_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SegmentedCords_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SegmentedCords_Load, (void *)SegmentedCords_Create,
};
void *SceneSegmentedCord_vtable[] = {         /* 0x00458eb0 */
    (void *)SceneSegmentedCord_typeinfo, 0, (void *)SceneSegmentedCord_Read,
    (void *)SceneSegmentedCord_Create,
};
void *SegmentedCordTempData_vtable[] = {      /* 0x00458ec0 */
    (void *)SegmentedCordTempData_typeinfo, 0, (void *)SegmentedCordTempData_Read,
};
void *CameraFacingObjects_vtable[] = {        /* 0x00458ed0 */
    (void *)CameraFacingObjects_typeinfo, 0, (void *)CameraFacingObjects_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)CameraFacingObjects_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *ParticleEmitters_vtable[] = {           /* 0x00458f50 */
    (void *)ParticleEmitters_typeinfo, 0, (void *)ParticleEmitters_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ParticleEmitters_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitters_Load, (void *)ParticleEmitters_Create,
    (void *)ParticleEmitters_Find,
};
void *SceneParticleEmitter_vtable[] = {       /* 0x00458fd0 */
    (void *)SceneParticleEmitter_typeinfo, 0, (void *)SceneParticleEmitter_Read,
    (void *)SceneParticleEmitter_Create, (void *)SceneParticleEmitter_Attach,
};
void *ParticleEmitterTempData_vtable[] = {    /* 0x00458fe8 */
    (void *)ParticleEmitterTempData_typeinfo, 0, (void *)ParticleEmitterTempData_Read,
};
void *Triggers_vtable[] = {                   /* 0x00459000 */
    (void *)Triggers_typeinfo, 0, (void *)Triggers_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Triggers_Load, (void *)Triggers_ReadShapes,
    (void *)Triggers_Setup, (void *)Triggers_Restart,
};
void *BasicTrigger_vtable[] = {               /* 0x00459090 */
    (void *)BasicTrigger_typeinfo, 0, (void *)BasicTrigger_Read, (void *)BasicTrigger_Setup,
};
void *BasicTriggerActionCreation_vtable[] = { /* 0x004590a0 */
    (void *)BasicTriggerActionCreation_typeinfo, 0, (void *)BasicTriggerActionCreation_Make,
    (void *)BasicTriggerActionCreation_TypeOf,
};
void *ParticlesTriggerAction_vtable[] = {     /* 0x004590b0 */
    (void *)ParticlesTriggerAction_typeinfo, 0, (void *)ParticlesTriggerAction_Read,
    (void *)ParticlesTriggerAction_Setup,
};
void *ShaderPassTriggerAction_vtable[] = {    /* 0x004590c0 */
    (void *)ShaderPassTriggerAction_typeinfo, 0, (void *)ShaderPassTriggerAction_Read,
    (void *)ShaderPassTriggerAction_Setup,
};
void *PhysicsObjectTriggerAction_vtable[] = { /* 0x004590d0 */
    (void *)PhysicsObjectTriggerAction_typeinfo, 0, (void *)PhysicsObjectTriggerAction_Read,
    (void *)PhysicsObjectTriggerAction_Setup,
};
void *StopSoundTriggerAction_vtable[] = {     /* 0x004590e0 */
    (void *)StopSoundTriggerAction_typeinfo, 0, (void *)StopSoundTriggerAction_Read,
    (void *)StopSoundTriggerAction_Setup,
};
void *SoundTriggerAction_vtable[] = {         /* 0x004590f0 */
    (void *)SoundTriggerAction_typeinfo, 0, (void *)SoundTriggerAction_Read, (void *)SoundTriggerAction_Setup,
};
void *AnimatedTexMapTriggerAction_vtable[] = { /* 0x00459100 */
    (void *)AnimatedTexMapTriggerAction_typeinfo, 0, (void *)AnimatedTexMapTriggerAction_Read,
    (void *)AnimatedTexMapTriggerAction_Setup,
};
void *EnableTriggerAction_vtable[] = {        /* 0x00459110 */
    (void *)EnableTriggerAction_typeinfo, 0, (void *)EnableTriggerAction_Read,
    (void *)EnableTriggerAction_Setup,
};
void *HideAnimationTriggerAction_vtable[] = { /* 0x00459120 */
    (void *)HideAnimationTriggerAction_typeinfo, 0, (void *)HideAnimationTriggerAction_Read,
    (void *)HideAnimationTriggerAction_Setup,
};
void *ResetAnimationTriggerAction_vtable[] = { /* 0x00459130 */
    (void *)ResetAnimationTriggerAction_typeinfo, 0, (void *)ResetAnimationTriggerAction_Read,
    (void *)ResetAnimationTriggerAction_Setup,
};
void *AnimationSequenceChangeTriggerAction_vtable[] = { /* 0x00459140 */
    (void *)AnimationSequenceChangeTriggerAction_typeinfo, 0,
    (void *)AnimationSequenceChangeTriggerAction_Read, (void *)AnimationSequenceChangeTriggerAction_Setup,
};
void *AnimationTriggerAction_vtable[] = {     /* 0x00459150 */
    (void *)AnimationTriggerAction_typeinfo, 0, (void *)AnimationTriggerAction_Read,
    (void *)AnimationTriggerAction_Setup,
};
void *DynamicModels_vtable[] = {              /* 0x00459170 */
    (void *)DynamicModels_typeinfo, 0, (void *)DynamicModels_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)DynamicModels_Load, (void *)DynamicModels_Make,
    (void *)DynamicModels_Create,
};
void *ProceduralModel_vtable[] = {            /* 0x004591f0 */
    (void *)ProceduralModel_typeinfo, 0, (void *)ProceduralModel_dtor, (void *)ProceduralModel_Read,
    (void *)ProceduralModel_Create,
};
void *KeyFramedModel_vtable[] = {             /* 0x00459210 */
    (void *)KeyFramedModel_typeinfo, 0, (void *)KeyFramedModel_dtor, (void *)KeyFramedModel_Read,
    (void *)KeyFramedModel_Create,
};
void *BasicDynamicModel_vtable[] = {          /* 0x00459230 */
    (void *)BasicDynamicModel_typeinfo, 0, (void *)BasicDynamicModel_dtor, (void *)BasicDynamicModel_Read,
};
void *KeyFramedTempData_vtable[] = {          /* 0x00459248 */
    (void *)KeyFramedTempData_typeinfo, 0, (void *)KeyFramedTempData_Read,
};
void *ProceduralTempData_vtable[] = {         /* 0x00459258 */
    (void *)ProceduralTempData_typeinfo, 0, (void *)ProceduralTempData_Read,
};
void *DynamicModelTempData_vtable[] = {       /* 0x00459268 */
    (void *)DynamicModelTempData_typeinfo, 0, (void *)DynamicModelTempData_Read,
};

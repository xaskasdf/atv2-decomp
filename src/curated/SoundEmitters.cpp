/* SoundEmitters.cpp - curated reconstruction of TU "SoundEmitters.cpp"
 * (0x1c0b30-0x1c505f, asserts name the file). It holds the sound emitter
 * classes, all GameObjects: SoundEmitter (vtable 0x454f30) and its
 * subclasses SoultreeSoundEmitter, KeyFramedAnimSoundEmitter,
 * AmbientEmitter, ResponseEmitter, MaterialSoundEmitter and VehicleEmitter.
 * It also holds the listener wrapper they mix against and the
 * ContainerList<T> instances they use. MW emits the inline functions
 * (0x1c4660-0x1c46b0 and the ContainerList templates) at the end of the
 * TU.
 *
 * Part 1: SoundListener (0x1c0b30-0x1c0eef) and the SoundEmitter base
 * (0x1c0ef0-0x1c1b8f, plus its inlines 0x1c4660-0x1c46af).
 * Part 2: SoultreeSoundEmitter, KeyFramedAnimSoundEmitter, AmbientEmitter
 * and ResponseEmitter (0x1c1b90-0x1c332f).
 * Part 3: MaterialSoundEmitter and VehicleEmitter (0x1c3330-0x1c465f).
 * Part 4: the ContainerList<T*> instances (0x1c46b0-0x1c505f).
 *
 * Every body was checked against the disassembly. Ghidra lost the float
 * arguments ($f12/$f13/$f14) of SoundListener_Init, SoundEmitter_Setup and
 * Sound3D_Compute, the 128-bit Vec4 copies (lq/sq), and the arguments
 * forwarded by the voice wrappers.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/sound_emitters.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499040 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499050 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00499060 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00499070 (not used) */

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */
extern "C" u32   strlen(const char *s);                                             /* FUN_0036fb98 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */


static const float kFltMax = 3.4028235e38f;    /* 0x7f7fffff */

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

#define VOICE_CALL(v, slot, T) VIRTUAL_CALL((v), vptr, (slot), T)

typedef struct ParameterBlock { u8 opaque[0x440]; } ParameterBlock;

extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* Parameterblocks_internal_00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* Parameterblocks_internal_00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetText(ParameterBlock *pb, const char *key, char *out,
                                    s32 max);                                  /* FUN_00141ca0: no default,
                                                                                  quotes stripped */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                     /* FUN_00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                                     float *out);                              /* FUN_00142200 */
extern "C" int   snprintf(char *dst, u32 n, const char *fmt, ...);                  /* FUN_001039d0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */

/* g_gameConfig (DAT_00404818) starts with the AuralScape */
extern void *g_gameConfig;
#define GAME_SCAPE()    (*(AuralScape **)g_gameConfig)

extern void PSXSoundGroup_DestroySound(PSXSoundGroup *group, PSXSound *voice); /* 0x00151300 */

/* soultree.c: world position of node (sub NULL), and a node by name */
extern void SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */

/* ContainerList<T*> instances, emitted at the end of this TU */
ContainerList *ContainerList_KeyFrameSound_ctor(ContainerList *self);           /* 0x001c4c90 */
int            ContainerList_KeyFrameSound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x001c4cc0 */
int            ContainerList_KeyFrameSound_Add(ContainerList *self, KeyFrameSound *item); /* 0x001c4d40 */
KeyFrameSound *ContainerList_KeyFrameSound_Get(ContainerList *self, s32 i);     /* 0x001c4dc0 */
ContainerList *ContainerList_ResponseEvent_ctor(ContainerList *self);           /* 0x001c49d0 */
int            ContainerList_ResponseEvent_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x001c4a00 */
int            ContainerList_ResponseEvent_Add(ContainerList *self, ResponseEvent *item); /* 0x001c4a80 */
int            ContainerList_ResponseEvent_AddUnique(ContainerList *self, ResponseEvent *item); /* 0x001c4b00 */
int            ContainerList_ResponseEvent_RemoveAt(ContainerList *self, s32 i); /* 0x001c4bd0 */
ResponseEvent *ContainerList_ResponseEvent_Get(ContainerList *self, s32 i);     /* 0x001c4c30 */
void           ContainerList_ResponseEvent_Clear(ContainerList *self);          /* 0x001c4c50 */

ContainerList *ContainerList_MaterialLoopSound_ctor(ContainerList *self);       /* 0x001c46b0 */
int            ContainerList_MaterialLoopSound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x001c46e0 */
int            ContainerList_MaterialLoopSound_Add(ContainerList *self, MaterialLoopSound *item); /* 0x001c4760 */
MaterialLoopSound *ContainerList_MaterialLoopSound_Get(ContainerList *self, s32 i); /* 0x001c47e0 */
void           ContainerList_MaterialLoopSound_Clear(ContainerList *self);      /* 0x001c4800 */
ContainerList *ContainerList_MaterialImpactSound_ctor(ContainerList *self);     /* 0x001c4840 */
int            ContainerList_MaterialImpactSound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x001c4870 */
int            ContainerList_MaterialImpactSound_Add(ContainerList *self, MaterialImpactSound *item); /* 0x001c48f0 */
MaterialImpactSound *ContainerList_MaterialImpactSound_Get(ContainerList *self, s32 i); /* 0x001c4970 */
void           ContainerList_MaterialImpactSound_Clear(ContainerList *self);    /* 0x001c4990 */
int ContainerList_MaterialLoopSound_Grow(ContainerList *self, s32 capacity);
int ContainerList_MaterialImpactSound_Grow(ContainerList *self, s32 capacity);
int ContainerList_ResponseEvent_Grow(ContainerList *self, s32 capacity);
int ContainerList_KeyFrameSound_Grow(ContainerList *self, s32 capacity);

/* the copy of ContainerList<PSXSound *> the linker kept (PSXAudio.cpp) */
extern ContainerList *ContainerList_Sound_ctor(ContainerList *self);           /* 0x001519e0 */
extern int  ContainerList_Sound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x00151a10 */

extern void *Mem_Alloc(u32 size, const char *file, int line);                   /* FUN_00103ee0 */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */


static const char kFile[] = "SoundEmitters.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_soundEmitterSerial;                           /* 0x00499080 */
static const char kListFile[] = "ContainerList.h";

/* ========================================================== SoundListener */

/* 0x001c0b30 (24 B) */
SoundListener *SoundListener_ctor(SoundListener *self)
{
    self->scape = NULL;
    self->listener = NULL;
    self->enabled = 1;
    return self;
}

/* 0x001c0b50 (108 B) releases the PSXAudio listener */
SoundListener *SoundListener_dtor(SoundListener *self, short flag)
{
    if (self != NULL) {
        if (self->listener != NULL) {
            BASEOBJECT_RELEASE(self->listener);
            self->listener = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

int SoundListener_SetDopplerFactor(SoundListener *self, float factor);
int SoundListener_SetRolloffFactor(SoundListener *self, float factor);
int SoundListener_SetDistanceFactor(SoundListener *self, float factor);
int SoundListener_Commit(SoundListener *self);

/* 0x001c0bc0 (204 B) creates the listener in the owner's audio system and
   sets its factors (distance factor 0.3048: the game measures in feet) */
int SoundListener_Init(SoundListener *self, AuralScape *scape, float doppler, float rolloff)
{
    if (scape == NULL)
        return 0;
    self->scape = scape;
    self->listener = PSXAudio_CreateListener(self->scape->audio);
    if (self->listener == NULL)
        return 0;
    if (!SoundListener_SetDopplerFactor(self, doppler))
        return 0;
    if (!SoundListener_SetRolloffFactor(self, rolloff))
        return 0;
    if (!SoundListener_SetDistanceFactor(self, 0.3048f))
        return 0;
    if (SoundListener_Commit(self) != 0)
        return 1;
    return 0;
}

/* 0x001c0c90 (44 B) */
int SoundListener_Commit(SoundListener *self)
{
    if (self->listener != NULL)
        return Listener_CommitDeferred(self->listener) != 0;
    return 0;
}

/* 0x001c0cc0 (44 B) */
int SoundListener_SetDistanceFactor(SoundListener *self, float factor)
{
    if (self->listener != NULL)
        return Listener_SetDistanceFactor(self->listener, factor, 1) != 0;
    return 0;
}

/* 0x001c0cf0 (44 B) */
int SoundListener_SetDopplerFactor(SoundListener *self, float factor)
{
    if (self->listener != NULL)
        return Listener_SetDopplerFactor(self->listener, factor, 1) != 0;
    return 0;
}

/* 0x001c0d20 (44 B) */
int SoundListener_SetRolloffFactor(SoundListener *self, float factor)
{
    if (self->listener != NULL)
        return Listener_SetRolloffFactor(self->listener, factor, 1) != 0;
    return 0;
}

/* 0x001c0d50 (80 B) */
int SoundListener_GetOrientation(SoundListener *self, Vec4 *front, Vec4 *top)
{
    Listener *l = self->listener;

    if (l == NULL)
        return 0;
    front->x = l->front.x;
    front->y = l->front.y;
    front->z = l->front.z;
    top->x = l->top.x;
    top->y = l->top.y;
    top->z = l->top.z;
    return 1;
}

/* 0x001c0da0 (80 B) */
int SoundListener_SetOrientation(SoundListener *self, const Vec4 *front, const Vec4 *top)
{
    Listener *l = self->listener;

    if (l == NULL)
        return 0;
    l->front.x = front->x;
    l->front.y = front->y;
    l->front.z = front->z;
    l->top.x = top->x;
    l->top.y = top->y;
    l->top.z = top->z;
    return 1;
}

/* 0x001c0df0 (56 B) */
int SoundListener_GetPosition(SoundListener *self, Vec4 *pos)
{
    Listener *l = self->listener;

    if (l == NULL)
        return 0;
    pos->x = l->position.x;
    pos->y = l->position.y;
    pos->z = l->position.z;
    return 1;
}

/* 0x001c0e30 (56 B) */
int SoundListener_SetPosition(SoundListener *self, const Vec4 *pos)
{
    Listener *l = self->listener;

    if (l == NULL)
        return 0;
    l->position.x = pos->x;
    l->position.y = pos->y;
    l->position.z = pos->z;
    return 1;
}

/* 0x001c0e70 (56 B) */
int SoundListener_GetVelocity(SoundListener *self, Vec4 *vel)
{
    Listener *l = self->listener;

    if (l == NULL)
        return 0;
    vel->x = l->velocity.x;
    vel->y = l->velocity.y;
    vel->z = l->velocity.z;
    return 1;
}

/* 0x001c0eb0 (56 B) */
int SoundListener_SetVelocity(SoundListener *self, const Vec4 *vel)
{
    Listener *l = self->listener;

    if (l == NULL)
        return 0;
    l->velocity.x = vel->x;
    l->velocity.y = vel->y;
    l->velocity.z = vel->z;
    return 1;
}

/* =========================================================== SoundEmitter */

/* 0x001c0ef0 (544 B) SoundEmitter::SoundEmitter. The position starts at
   FLT_MAX (out of every listener's range). */
SoundEmitter *SoundEmitter_ctor(SoundEmitter *volatile self, AuralScape *scape, void *group, s16 id,
                                int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SoundEmitter_vtable;
    Vec4_Default(&self->prevPosition);
    Vec4_Default(&self->field_80);
    Vec4_Default(&self->position);
    Vec4_Default(&self->velocity);
    memset(&self->params, 0, sizeof(SoundEmitterParams));
    self->scape = scape;
    self->group = group;
    self->voice = NULL;
    {
        Vec4 t;

        VEC4_SET(&t, kFltMax, kFltMax, kFltMax, 1.0f);
        self->prevPosition = t;
        {
            SoundEmitter *s_ = self;        /* (one read of this: the position from */

            s_->position = s_->prevPosition; /* the previous one just set) */
        }
    }
    self->field_80 = s_axisY;
    self->velocity = s_origin;
    self->emitterFlags = 0;
    self->cullDistance = 0.0f;
    self->playChance = 100.0f;
    strcpy(self->name, "");
    self->id = id;
    BIT_OF(self->state, 0, 0) = 0;
    BIT_OF(self->state, 0, 1) = 0;
    BIT_OF(self->state, 0, 2) = 0;
    BIT_OF(self->state, 0, 3) = 0;
    BIT_OF(self->state, 0, 4) = 0;
    self->serial = g_soundEmitterSerial++;
    self->nearestDistance = 0.0f;
    self->loopPending = 0;
    self->enabled = 1;
    self->prevPosition = s_origin;
    return self;
}

/* 0x001c1110 (96 B) SoundEmitter::~SoundEmitter (vtable slot 0) */
SoundEmitter *SoundEmitter_dtor(SoundEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SoundEmitter_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c1170 (360 B) sets the emitter up for use; on failure (no audio
   owner) it releases itself and returns NULL */
SoundEmitter *SoundEmitter_Setup(SoundEmitter *self, const SoundEmitterParams *params,
                                 const Vec4 *position, const Vec4 *velocity, u32 flags,
                                 int force04, int state08, float cullDistance,
                                 float playChance)
{
    if (!(GameObject_Self(&self->base) == NULL || self->scape == NULL)) {
        if (!(flags & SNDEMIT_02) || (flags & SNDEMIT_04) || force04)
        BIT_OF(self->state, 0, 2) = 1;
    BIT_OF(self->state, 0, 3) = state08;
    self->params = *params;
    self->position = *position;
    self->velocity = *velocity;
    self->emitterFlags = flags;
    self->cullDistance = cullDistance;
    self->playChance = playChance;
    return self;
    }
    VIRTUAL_CALL(self, base.vptr, 0x10, s32 (*)(SoundEmitter *))(self);    /* Release */
        return NULL;
}

/* 0x001c12e0 (716 B) mixes the voice for the nearest enabled listener.
   SNDEMIT_ONCE emitters are audible inside cullDistance (and re-armed on
   leaving it); the others inside 1.2 x maxDistance. */
void SoundEmitter_Update3D(SoundEmitter *self, s32 count, SoundListener **listeners)
{
    Vec4 lpos, front, top, lvel, offset;
    s32  i, volume, doppler;
    s64  angle;                         /* Sound3D_Compute stores 64 bits */
    float dx, dy, dz, d;

    Vec4_Default(&lpos);
    Vec4_Default(&front);
    Vec4_Default(&top);
    Vec4_Default(&lvel);
    Vec4_Default(&offset);
    self->nearestDistance = kFltMax;
    for (i = 0; i < count; i++) {
        if (listeners[i]->enabled != 0) {
            SoundListener_GetPosition(listeners[i], &lpos);
            dz = FABSF(self->position.z - lpos.z);
            {
                float zz = dz * dz;
                float xx;

                dx = FABSF(self->position.x - lpos.x);
                xx = dx * dx;
                dy = FABSF(self->position.y - lpos.y);
                d = SQRTF(zz + (xx + dy * dy));
            }
            if (d < self->nearestDistance) {
                self->nearest = listeners[i];
                self->nearestDistance = d;
            }
        }
    }

    BIT_OF(self->state, 0, 1) = 0;
    if (self->emitterFlags & SNDEMIT_ONCE) {
        if (!(self->nearestDistance <= self->cullDistance)) {
            if ((self->emitterFlags & SNDEMIT_RETRIGGER) && (self->state & SNDSTATE_TRIGGERED))
                BIT_OF(self->state, 0, 0) = 0;
            BIT_OF(self->state, 0, 4) = 0;
            return;
        }
    } else if (!(self->nearestDistance < 1.2f * self->params.maxDistance)) {
        return;
    }

    BIT_OF(self->state, 0, 1) = 1;
    SoundListener_GetOrientation(self->nearest, &front, &top);
    SoundListener_GetVelocity(self->nearest, &lvel);
    SoundListener_GetPosition(self->nearest, &lpos);
    {
        Vec4 t_;
        VEC4_SET(&t_, self->position.x - lpos.x, self->position.y - lpos.y, self->position.z - lpos.z, 1.0f);
        offset = t_;
    }
    if (Sound3D_Compute(self->nearestDistance, self->params.minDistance,
                        self->params.maxDistance, &front, &offset, &lvel, &self->velocity,
                        &volume, &angle, &doppler))
    {
        s32 a = (s32)angle;
        s32 v = volume;

        VIRTUAL_CALL(self, base.vptr, SE_SLOT_APPLY_3D, int (*)(SoundEmitter *, s32, s32, const Vec4 *, s32))(self, v, a, &lpos, doppler);
    }
}

/* 0x001c15b0 (8 B) */
PSXSound *SoundEmitter_GetVoice(SoundEmitter *self)
{
    return self->voice;
}

/* 0x001c15c0 (76 B) adopts voice, stopping it first when stop is set */
int SoundEmitter_SetVoice(SoundEmitter *self, PSXSound *voice, int stop)
{
    if (stop)
        VOICE_CALL(voice, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(voice, 0);
    self->voice = voice;
    return 1;
}

/* 0x001c1610 (76 B) vtable slot 27; a looping Play counts as playing */
int SoundEmitter_IsPlaying(SoundEmitter *self)
{
    PSXSound *v = self->voice;

    if (v == NULL)
        return 0;
    if (self->loopPending != 0)
        return 1;
    return VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v);
}

/* 0x001c1660 (96 B) vtable slot 29 */
void SoundEmitter_SetParams(SoundEmitter *self, const SoundEmitterParams *params)
{
    self->prevPosition = self->position;
    self->params = *params;
    /* the voice read again and tested (the original keeps the load: a test whose
       body is compiled out) */
    if (*(PSXSound * volatile *)&self->voice)
        return;
}

/* 0x001c16c0 (116 B) vtable slot 30: moves the emitter (either may be NULL)
   and passes the motion to the voice */
void SoundEmitter_SetPositionVelocity(SoundEmitter *self, const Vec4 *position,
                                      const Vec4 *velocity)
{
    if (position != NULL) {
        self->prevPosition = self->position;
        self->position = *position;
    }
    if (velocity != NULL)
        self->velocity = *velocity;
    if (self->voice != NULL) {
        VOICE_CALL(self->voice, SOUND_SLOT_SET_POSITION, int (*)(PSXSound *, const Vec4 *))(
            self->voice, &self->position);
        VOICE_CALL(self->voice, SOUND_SLOT_SET_VELOCITY, int (*)(PSXSound *, const Vec4 *))(
            self->voice, &self->velocity);
    }
}

/* 0x001c1740 (48 B) */
int SoundEmitter_SetVolume(SoundEmitter *self, s32 volume)
{
    if (self->voice != NULL)
        return VOICE_CALL(self->voice, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(
            self->voice, volume);
    return 0;
}

/* 0x001c1770 (48 B) -1 without a voice */
s32 SoundEmitter_GetVolume(SoundEmitter *self)
{
    if (self->voice != NULL)
        return VOICE_CALL(self->voice, SOUND_SLOT_GET_VOLUME, s32 (*)(PSXSound *))(self->voice);
    return -1;
}

/* 0x001c17a0 (48 B) vtable slot 36: hands Update3D's mix to the voice */
int SoundEmitter_Apply3D(SoundEmitter *self, s32 volume, s32 angle, const Vec4 *listenerPos,
                         s32 doppler)
{
    if (self->voice != NULL)
        return VOICE_CALL(self->voice, SOUND_SLOT_APPLY_3D,
                          int (*)(PSXSound *, s32, s32, const Vec4 *, s32))(
            self->voice, volume, angle, listenerPos, doppler);
    return 0;
}

/* 0x001c17d0 (104 B) vtable slot 33 */
int SoundEmitter_Stop(SoundEmitter *self)
{
    BIT_OF(self->state, 0, 4) = 0;
    if (self->voice == NULL)
        return 0;
    if (self->loopPending != 0)
        self->loopPending = 0;
    return VOICE_CALL(self->voice, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(self->voice, 0);
}

/* 0x001c1840 (396 B) creates the voice for sound file name (once: not with
   a voice or after an SNDEMIT_ONCE trigger) and places it */
int SoundEmitter_Load(SoundEmitter *self, const char *name, int looping)
{
    u32 create;
    s32 len;

    if (self->voice != NULL || (self->state & SNDSTATE_TRIGGERED))
        return 0;
    if (!(BIT_OF(self->state, 0, 3)))
        create = SOUND_CREATE_08;
    else
        create = 0;
    if (looping || (self->emitterFlags & SNDEMIT_LOOP))
        create |= SOUND_CREATE_LOOP;
    if (self->emitterFlags & SNDEMIT_STREAM)
        create |= SOUND_CREATE_STREAM;
    else
        create |= SOUND_CREATE_STATIC;
    if (self->emitterFlags & SNDEMIT_04)
        create |= SOUND_CREATE_10;
    self->voice = PSXAudio_CreateSound(self->scape->audio, self->group, name, create, 3, &self->params,
                                       0);
    len = strlen(name);
    len = (len > 0x103) ? 0x103 : len;
    strncpy(self->name, name, len);
    self->name[len] = '\0';
    if (self->voice == NULL)
        return 0;
    if (self->emitterFlags & SNDEMIT_04) {
        VIRTUAL_CALL(self, base.vptr, SE_SLOT_SET_PARAMS, void (*)(SoundEmitter *, const SoundEmitterParams *))(self, &self->params);
        VIRTUAL_CALL(self, base.vptr, SE_SLOT_SET_MOTION, void (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(self, &self->position, &self->velocity);
        return 1;
    }
    VOICE_CALL(self->voice, SOUND_SLOT_SET_DISTANCE, int (*)(PSXSound *, float, float))(
        self->voice, self->params.minDistance, self->params.maxDistance);
    VIRTUAL_CALL(self, base.vptr, SE_SLOT_SET_MOTION, void (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(self, &self->position, &self->velocity);
    return 1;
}

/* 0x001c19d0 (76 B) drops the voice reference (BaseObject slot 2, Release) */
void SoundEmitter_ReleaseVoice(SoundEmitter *self)
{
    if (self->voice != NULL &&
        VOICE_CALL(self->voice, 0x10, s32 (*)(PSXSound *))(self->voice) == 0)
        self->voice = NULL;
    self->voice = NULL;
}

/* 0x001c1a20 (12 B) vtable slot 31 */
void SoundEmitter_Enable(SoundEmitter *self)
{
    self->enabled = 1;
}

/* 0x001c1a30 (16 B, missing from the catalog) vtable slot 32: disables and
   stops (a tail jump to slot 33) */
int SoundEmitter_Disable(SoundEmitter *self)
{
    self->enabled = 0;
    return VIRTUAL_CALL(self, base.vptr, SE_SLOT_STOP, int (*)(SoundEmitter *))(self);
}

/* 0x001c1a50 (316 B) vtable slot 34. An SNDEMIT_ONCE emitter plays once per
   trigger. Below 100% playChance it rolls once (a failed roll still returns
   1). */
int SoundEmitter_Play(SoundEmitter *self)
{
    if (self->voice == NULL)
        return 0;
    if ((self->emitterFlags & SNDEMIT_ONCE) && (self->state & SNDSTATE_TRIGGERED))
        return 0;
    if (self->playChance < 100.0f) {
        if (BIT_OF(self->state, 0, 4))
            return 1;
        BIT_OF(self->state, 0, 4) = 1;
        if (!((float)rand() * 4.656613e-10f * 100.0f <= self->playChance))
            return 1;
    }
    if (self->emitterFlags & SNDEMIT_ONCE)
        BIT_OF(self->state, 0, 0) = 1;
    if (self->emitterFlags & SNDEMIT_LOOP)
        self->loopPending = 1;
    return VOICE_CALL(self->voice, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(self->voice, 0);
}

/* =================================================== SoultreeSoundEmitter */

/* 0x001c1b90 (60 B) SoultreeSoundEmitter::SoultreeSoundEmitter (the
   SoundEmitter arguments pass through) */
SoultreeSoundEmitter *SoultreeSoundEmitter_ctor(SoultreeSoundEmitter *self, AuralScape *scape,
                                                void *group, s16 id, int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = SoultreeSoundEmitter_vtable;
    self->node = NULL;
    self->model = NULL;
    return self;
}

/* 0x001c1bd0 (96 B) SoultreeSoundEmitter::~SoultreeSoundEmitter (vtable slot 0) */
SoultreeSoundEmitter *SoultreeSoundEmitter_dtor(SoultreeSoundEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SoultreeSoundEmitter_vtable;
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c1c30 (124 B) Setup, then follows the node nodeName of model (the
   model itself when it has no such node). It returns self even when Setup
   failed and released it, as in the original. */
SoultreeSoundEmitter *SoultreeSoundEmitter_Setup(SoultreeSoundEmitter *self, const char *nodeName,
                                                 SoultreeNode *model,
                                                 const SoundEmitterParams *params,
                                                 const Vec4 *position, const Vec4 *velocity,
                                                 u32 flags, int force04, int state08,
                                                 float cullDistance, float playChance)
{
    SoundEmitter_Setup(&self->base, params, position, velocity, flags, force04, state08,
                       cullDistance, playChance);
    self->model = model;
    if (self->model != NULL)
        self->node = SoultreeObject_FindByName(self->model, nodeName);
    else
        self->node = NULL;
    return self;
}

/* v * k member by member (x, y, z), w 1, as a temporary */
struct Vec4ScaledBy : Vec4 {
    Vec4ScaledBy(const Vec4 &v, float k) { x = v.x * k; y = v.y * k; z = v.z * k; w = 1.0f; }
};

/* 0x001c1cb0 (392 B) vtable slot 12: follows the node's (or the model's)
   world position; unless SNDEMIT_02, derives the velocity from the
   movement */
int SoultreeSoundEmitter_Tick(SoultreeSoundEmitter *self, float dt)
{
    SoundEmitter *e = &self->base;
    Vec4  pos, d;
    float inv;

    pos = s_origin;
    if (self->node != NULL)
        SoultreeObject_GetPositionIn(self->node, NULL, &pos);
    else if (self->model != NULL)
        SoultreeObject_GetPositionIn(self->model, NULL, &pos);
    else
        pos = e->position;
    e->prevPosition = e->position;
    e->position = pos;
    if (SoundEmitter_GetVoice(e) != NULL)
        VOICE_CALL(SoundEmitter_GetVoice(e), SOUND_SLOT_SET_POSITION,
                   int (*)(PSXSound *, const Vec4 *))(SoundEmitter_GetVoice(e), &pos);
    if (SoundEmitter_GetVoice(e) != NULL && !(e->emitterFlags & SNDEMIT_02)) {
        d = Vec4DiffM(e->position, e->prevPosition);
        if (dt > 0.0f) {
            inv = 1.0f / dt;
            e->velocity = Vec4ScaledBy(d, inv);
        }
        VOICE_CALL(SoundEmitter_GetVoice(e), SOUND_SLOT_SET_VELOCITY,
                   int (*)(PSXSound *, const Vec4 *))(SoundEmitter_GetVoice(e), &e->velocity);
    }
    return GameObject_Tick(&e->base, dt);
}

/* 0x001c1e40 (8 B, missing from the catalog) vtable slot 36: a jump to
   SoundEmitter_Apply3D (KeyFramedAnimSoundEmitter shares it) */
int SoultreeSoundEmitter_Apply3D(SoultreeSoundEmitter *self, s32 volume, s32 angle,
                                 const Vec4 *listenerPos, s32 doppler)
{
    return SoundEmitter_Apply3D(&self->base, volume, angle, listenerPos, doppler);
}

/* ============================================== KeyFramedAnimSoundEmitter */

/* 0x001c1e50 (104 B) KeyFramedAnimSoundEmitter::KeyFramedAnimSoundEmitter */
KeyFramedAnimSoundEmitter *KeyFramedAnimSoundEmitter_ctor(KeyFramedAnimSoundEmitter *volatile self,
                                                          AuralScape *scape, void *group,
                                                          s16 id, int active)
{
    SoultreeSoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.base.vptr = KeyFramedAnimSoundEmitter_vtable;
    ContainerList_KeyFrameSound_ctor(&self->sounds);
    ContainerList_KeyFrameSound_Init(&self->sounds, 1, 0x10);
    self->lastFrame = 0.0f;
    self->field_300 = 1;
    return self;
}

/* 0x001c1ec0 (172 B) vtable slot 0: frees the sound records (not their
   voices) and the list */
KeyFramedAnimSoundEmitter *KeyFramedAnimSoundEmitter_dtor(KeyFramedAnimSoundEmitter *self,
                                                          short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.base.vptr = KeyFramedAnimSoundEmitter_vtable;
        for (i = 0; i < self->sounds.count; i++)
            Mem_Delete(ContainerList_KeyFrameSound_Get(&self->sounds, i));
        if (&self->sounds != NULL)               /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->sounds.items);
        SoultreeSoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

int KeyFramedAnimSoundEmitter_Load(KeyFramedAnimSoundEmitter *self, const char *name);

/* 0x001c1f70 (120 B) follows anim; loads audio\<name>. NULL when the file
   fails to load. */
KeyFramedAnimSoundEmitter *KeyFramedAnimSoundEmitter_Create(KeyFramedAnimSoundEmitter *self,
                                                            const char *name,
                                                            KeyFrameAnimRef *anim,
                                                            const char *nodeName,
                                                            SoultreeNode *model,
                                                            const SoundEmitterParams *params,
                                                            const Vec4 *position,
                                                            const Vec4 *velocity, u32 flags,
                                                            int force04, int state08,
                                                            float cullDistance,
                                                            float playChance)
{
    SoultreeSoundEmitter_Setup(&self->base, nodeName, model, params, position, velocity, flags,
                               force04, state08, cullDistance, playChance);
    self->anim = anim;
    return KeyFramedAnimSoundEmitter_Load(self, name) ? self : NULL;
}

/* 0x001c1ff0 (728 B) reads audio\<name>: [KeyFrameAnimEmitter]
   NumberOfSounds/NumberOfStartPoints, [Sound<n>] File/Looping/Primary
   (each voice is created here), [StartPoint<n>] SoundId/StartPoint */
int KeyFramedAnimSoundEmitter_Load(KeyFramedAnimSoundEmitter *self, const char *name)
{
    SoundEmitter      *e = &self->base.base;
    char               path[0x110];
    char               file[0x110];
    char               section[0x110];
    ParameterBlock     pb;
    s32                soundCount, pointCount, looping, primary, i;
    u32                create;
    s32                len;
    KeyFrameSound     *s;

    ParameterBlock_ctor(&pb);
    len = strlen(name);
    len = (len > 0x103) ? 0x103 : len;
    strncpy(e->name, name, len);
    e->name[len] = '\0';
    snprintf(path, 0x104, "%s%s", "audio\\", name);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    snprintf(section, 0x104, "KeyFrameAnimEmitter");
    if (ParameterBlock_SelectSection(&pb, section)) {
        ParameterBlock_GetInt(&pb, "NumberOfSounds", 0, &soundCount);
        ParameterBlock_GetInt(&pb, "NumberOfStartPoints", 0, &pointCount);
        for (i = 1; i <= soundCount; i++) {
            snprintf(section, 0x104, "Sound%d", i);
            if (ParameterBlock_SelectSection(&pb, section)) {
                ParameterBlock_GetString(&pb, "File", "", file, -1);
                ParameterBlock_GetInt(&pb, "Looping", 0, &looping);
                ParameterBlock_GetInt(&pb, "Primary", 0, &primary);
                s = (KeyFrameSound *)Mem_New(sizeof(KeyFrameSound), kFile, 839);
                s->looping = looping;
                s->primary = primary;
                create = SOUND_CREATE_STATIC;
                if (!BIT_OF(e->state, 0, 3))
                    create |= SOUND_CREATE_08;
                if (looping)
                    create |= SOUND_CREATE_LOOP;
                s->voice = PSXAudio_CreateSound(e->scape->audio, e->group, file, create, 1,
                                                &e->params, 0);
                ContainerList_KeyFrameSound_Add(&self->sounds, s);
            }
        }
        for (i = 1; i <= pointCount; i++) {
            snprintf(section, 0x104, "StartPoint%d", i);
            if (ParameterBlock_SelectSection(&pb, section)) {
                ParameterBlock_GetInt(&pb, "SoundId", -1, &self->startPoints[i - 1].soundId);
                ParameterBlock_GetFloat(&pb, "StartPoint", 0.0f, &self->startPoints[i - 1].frame);
                self->startPoints[i - 1].fired = 0;
            }
        }
        self->startPointCount = pointCount;
    }
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* v / k (the reciprocal first; x, y, z, w 1), as a temporary */
struct KF_DivM : Vec4 {
    KF_DivM(const Vec4 &v, float k) { float inv = 1.0f / k; x = v.x * inv; y = v.y * inv; z = v.z * inv; w = 1.0f; }
};

/* 0x001c22d0 (1020 B) vtable slot 12. Follows the node, then plays the
   start points the animation has passed since the last tick (all re-armed
   when it loops). A primary sound becomes the emitter's voice; the others
   start only while the emitter's voice plays. Non-looping sounds that play
   get their 3D mix refreshed. */
int KeyFramedAnimSoundEmitter_Tick(KeyFramedAnimSoundEmitter *self, float dt)
{
    SoundEmitter       *e = &self->base.base;
    KeyFrameAnimRef    *anim;
    KeyFrameStartPoint *sp;
    KeyFrameSound      *s;
    Vec4  pos, d;
    float frame;
    s32   i;

    pos = s_origin;
    if (self->base.node != NULL)
        SoultreeObject_GetPositionIn(self->base.node, NULL, &pos);
    else if (self->base.model != NULL)
        SoultreeObject_GetPositionIn(self->base.model, NULL, &pos);
    else
        pos = e->position;
    e->prevPosition = e->position;
    e->position = pos;
    if (!(e->emitterFlags & SNDEMIT_02)) {
        d = Vec4DiffM(e->position, e->prevPosition);
        if (dt > 0.0f)
            e->velocity = KF_DivM(d, dt);
    }

    if (self->field_300 != 0 && e->scape->enabled != 0) {
        anim = self->anim;
        if (anim != NULL && anim->object->flags & GOFLAG_ACTIVE && anim->field_10 == 0) {
            frame = anim->frame;
            if (frame < self->lastFrame) {
                for (i = 0; i < self->startPointCount; i++)
                    self->startPoints[i].fired = 0;
            }
            for (i = 0; i < self->startPointCount; i++) {
                if (self->startPoints[i].frame < frame && self->startPoints[i].fired == 0) {
                    s = ContainerList_KeyFrameSound_Get(&self->sounds, self->startPoints[i].soundId - 1);
                    if (s->primary != 0) {
                        if (VIRTUAL_CALL(e, base.vptr, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(e))
                            VIRTUAL_CALL(e, base.vptr, SE_SLOT_STOP, int (*)(SoundEmitter *))(e);
                        SoundEmitter_SetVoice(e, s->voice, 0);
                        self->startPoints[i].fired = 1;
                    } else {
                        if (e->voice != NULL &&
                            VOICE_CALL(e->voice, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(
                                e->voice)) {
                            if (AuralScape_Play3D(e->scape, s->voice, &e->position, &e->velocity,
                                                  e->params.minDistance, e->params.maxDistance))
                                VOICE_CALL(s->voice, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(
                                    s->voice, 4);
                            self->startPoints[i].fired = 1;
                        }
                    }
                }
            }
            self->lastFrame = frame;
        } else {
            if (SoundEmitter_GetVoice(e) != NULL &&
                VIRTUAL_CALL(e, base.vptr, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(e))
                VIRTUAL_CALL(e, base.vptr, SE_SLOT_STOP, int (*)(SoundEmitter *))(e);
        }
    }

    if (SoundEmitter_GetVoice(e) != NULL) {
        VOICE_CALL(SoundEmitter_GetVoice(e), SOUND_SLOT_SET_POSITION,
                   int (*)(PSXSound *, const Vec4 *))(SoundEmitter_GetVoice(e), &pos);
        VOICE_CALL(SoundEmitter_GetVoice(e), SOUND_SLOT_SET_VELOCITY,
                   int (*)(PSXSound *, const Vec4 *))(SoundEmitter_GetVoice(e), &e->velocity);
    }
    for (i = 0; i < self->sounds.count; i++) {
        s = ContainerList_KeyFrameSound_Get(&self->sounds, i);
        if (s->looping == 0 &&
            VOICE_CALL(s->voice, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(s->voice))
            AuralScape_Play3D(e->scape, s->voice, &e->position, &e->velocity,
                              e->params.minDistance, e->params.maxDistance);
    }
    return GameObject_Tick(&e->base, dt);
}

/* 0x001c26d0 (48 B) vtable slot 31: enables only while the animation's
   object is active */
void KeyFramedAnimSoundEmitter_Enable(KeyFramedAnimSoundEmitter *self)
{
    if (self->anim != NULL && (self->anim->object->flags & GOFLAG_ACTIVE) == 1)
        self->base.base.enabled = 1;
}

/* ========================================================= AmbientEmitter */

/* 0x001c2700 (60 B) AmbientEmitter::AmbientEmitter */
AmbientEmitter *AmbientEmitter_ctor(AmbientEmitter *self, AuralScape *scape, void *group, s16 id,
                                    int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = AmbientEmitter_vtable;
    self->interval = 0.0f;
    self->elapsed = 0.0f;
    return self;
}

/* 0x001c2740 (96 B) AmbientEmitter::~AmbientEmitter (vtable slot 0) */
AmbientEmitter *AmbientEmitter_dtor(AmbientEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = AmbientEmitter_vtable;
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c27a0 (92 B) Setup and Load */
AmbientEmitter *AmbientEmitter_Create(AmbientEmitter *self, const char *name,
                                      const SoundEmitterParams *params, const Vec4 *position,
                                      const Vec4 *velocity, u32 flags, int force04, float cullDistance,
                                      int state08, float playChance)
{
    SoundEmitter_Setup(&self->base, params, position, velocity, flags, force04, state08,
                       cullDistance, playChance);
    SoundEmitter_Load(&self->base, name, 0);
    return self;
}

/* 0x001c2800 (8 B) */
void AmbientEmitter_SetInterval(AmbientEmitter *self, float interval)
{
    self->interval = interval;
}

/* 0x001c2810 (104 B) vtable slot 34: plays without the trigger and chance
   logic of SoundEmitter_Play */
int AmbientEmitter_Play(AmbientEmitter *self)
{
    if (SoundEmitter_GetVoice(&self->base) == NULL)
        return 0;
    if (self->base.emitterFlags & SNDEMIT_LOOP)
        self->base.loopPending = 1;
    return VOICE_CALL(SoundEmitter_GetVoice(&self->base), SOUND_SLOT_PLAY,
                      int (*)(PSXSound *, int))(SoundEmitter_GetVoice(&self->base), 0);
}

/* 0x001c2880 (300 B) vtable slot 12: once interval has passed and the
   voice is idle, plays again (rolling playChance each time). A looping
   emitter that has started only ticks the children. */
int AmbientEmitter_Tick(AmbientEmitter *self, float dt)
{
    SoundEmitter *e = &self->base;

    if (!(!((e->emitterFlags & 0x8)) || e->loopPending == 0)) {
        return GameObject_Tick(&e->base, dt);
    }
    self->elapsed = self->elapsed + dt;
        if (self->elapsed >= self->interval&&
            !VIRTUAL_CALL(e, base.vptr, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(e)) {
            if (e->playChance < 100.0f) {
                if ((float)rand() * 4.656613e-10f * 100.0f <= e->playChance) {
                    self->elapsed = 0.0f;
                    VIRTUAL_CALL(e, base.vptr, SE_SLOT_PLAY, int (*)(SoundEmitter *))(e);
                }
            } else {
                self->elapsed = 0.0f;
                VIRTUAL_CALL(e, base.vptr, SE_SLOT_PLAY, int (*)(SoundEmitter *))(e);
            }
        }
        return GameObject_Tick(&e->base, dt);
}

/* 0x001c29b0 (8 B, missing from the catalog) vtable slot 36: a jump to
   SoundEmitter_Apply3D */
int AmbientEmitter_Apply3D(AmbientEmitter *self, s32 volume, s32 angle, const Vec4 *listenerPos,
                           s32 doppler)
{
    return SoundEmitter_Apply3D(&self->base, volume, angle, listenerPos, doppler);
}

/* ======================================================== ResponseEmitter */

/* 0x001c29c0 (172 B) ResponseEmitter::ResponseEmitter; the event voices
   are created in group */
ResponseEmitter *ResponseEmitter_ctor(ResponseEmitter *volatile self, AuralScape *scape, void *group,
                                      s16 id, int active, s32 destroyVoices)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = ResponseEmitter_vtable;
    ContainerList_ResponseEvent_ctor(&self->events);
    ContainerList_ResponseEvent_ctor(&self->active);
    ContainerList_ResponseEvent_Init(&self->events, 1, 0x10);
    ContainerList_ResponseEvent_Init(&self->active, 1, 0x10);
    self->positional = 0;
    self->playing = 0;
    self->destroyVoices = destroyVoices;
    self->eventGroup = group;
    return self;
}

/* 0x001c2a70 (292 B) vtable slot 0 */
ResponseEmitter *ResponseEmitter_dtor(ResponseEmitter *self, short flag)
{
    s32            i;
    ResponseEvent *ev;

    if (self != NULL) {
        self->base.base.vptr = ResponseEmitter_vtable;
        for (i = 0; i < self->events.count; i++) {
            ev = ContainerList_ResponseEvent_Get(&self->events, i);
            if (ev != NULL) {
                if (self->destroyVoices != 0)
                    PSXSoundGroup_DestroySound((PSXSoundGroup *)self->eventGroup, ev->voice);
                Mem_Delete(ev);
            }
        }
        ContainerList_ResponseEvent_Clear(&self->events);
        ContainerList_ResponseEvent_Clear(&self->active);
        if (self->positional != 0)
            AuralScape_RemoveEmitter(GAME_SCAPE(), &self->base);
        if (&self->active != NULL)               /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->active.items);
        if (&self->events != NULL)
            Mem_FreeUntagged(self->events.items);
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c2ba0 (40 B) SoundEmitter_Setup that returns the emitter either way */
ResponseEmitter *ResponseEmitter_Setup(ResponseEmitter *self, const SoundEmitterParams *params,
                                       const Vec4 *position, const Vec4 *velocity, u32 flags,
                                       int force04, int state08, float cullDistance,
                                       float playChance)
{
    SoundEmitter_Setup(&self->base, params, position, velocity, flags, force04, state08,
                       cullDistance, playChance);
    return self;
}

int  ResponseEmitter_StartVoice(ResponseEmitter *self, PSXSound *voice, int restart,
                                int keepMix);
void ResponseEmitter_StopVoice(ResponseEmitter *self, PSXSound *voice);

/* 0x001c2bd0 (232 B) starts every event numbered index and makes its voice
   the emitter's */
int ResponseEmitter_Trigger(ResponseEmitter *self, s32 index, int restart, int keepMix)
{
    ResponseEvent *ev;
    s32            i;
    int            result = 0;

    for (i = 0; i < self->events.count; i++) {
        ev = ContainerList_ResponseEvent_Get(&self->events, i);
        if (index == ev->index) {
            result = ResponseEmitter_StartVoice(
                self, ContainerList_ResponseEvent_Get(&self->events, i)->voice, restart, keepMix);
            ContainerList_ResponseEvent_AddUnique(&self->active,
                                                  ContainerList_ResponseEvent_Get(&self->events, i));
            SoundEmitter_SetVoice(&self->base,
                                  ContainerList_ResponseEvent_Get(&self->events, i)->voice, 0);
        }
    }
    return result;
}

/* 0x001c2cc0 (108 B) stops the active events. RemoveAt moves the last entry
   into the hole and the loop still advances, so it skips entries, as in
   the original. */
void ResponseEmitter_StopAll(ResponseEmitter *self)
{
    s32 i;
    PSXSound * v;

    for (i = 0; i < self->active.count; i++) {
        v = ContainerList_ResponseEvent_Get(&self->active, i)->voice;
        if (v != NULL)
            ResponseEmitter_StopVoice(self, v);
        ContainerList_ResponseEvent_RemoveAt(&self->active, i);
    }
}

/* 0x001c2d30 (124 B) the voice of the first event numbered index */
PSXSound *ResponseEmitter_FindVoice(ResponseEmitter *self, s32 index)
{
    s32 i;

    for (i = 0; i < self->events.count; i++) {
        if (index == ContainerList_ResponseEvent_Get(&self->events, i)->index)
            return ContainerList_ResponseEvent_Get(&self->events, i)->voice;
    }
    return NULL;
}

int ResponseEmitter_Load(ResponseEmitter *self, ParameterBlock *pb, const char *prefix,
                         s32 maxEvents);

/* 0x001c2db0 (188 B) loads [<prefix>ResponseEmitter] from audio\<name> */
int ResponseEmitter_LoadFile(ResponseEmitter *self, const char *name, const char *prefix,
                             s32 maxEvents)
{
    char           path[0x110];
    ParameterBlock pb;
    int            ok;

    ParameterBlock_ctor(&pb);
    snprintf(path, 0x104, "%s%s", "audio\\", name);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    ok = ResponseEmitter_Load(self, &pb, prefix, maxEvents);
    ParameterBlock_dtor(&pb, -1);
    return ok;
}

/* 0x001c2e70 (584 B) [<prefix>ResponseEmitter] NumEvents/Positional, then
   [<prefix>Event<n>] FileName/IsStereo/IsLoop/IsStream for at most
   maxEvents events (-1: all). A positional emitter registers with the
   AuralScape. */
int ResponseEmitter_Load(ResponseEmitter *self, ParameterBlock *pb, const char *prefix,
                         s32 maxEvents)
{
    SoundEmitter  *e = &self->base;
    ResponseEvent *ev;
    char           file[0x110], section[0x110];
    s32            stereo, loop, stream, count, i;
    u32            create;

    if (pb == NULL)
        return 0;
    snprintf(section, 0x104, "%sResponseEmitter", prefix);
    if (ParameterBlock_SelectSection(pb, section)) {
        ParameterBlock_GetInt(pb, "NumEvents", 0, &count);
        ParameterBlock_GetInt(pb, "Positional", 0, &self->positional);
        if (maxEvents != -1 && maxEvents < count)
            count = maxEvents;
        for (i = 1; i <= count; i++) {
            snprintf(section, 0x104, "%sEvent%d", prefix, i);
            if (ParameterBlock_SelectSection(pb, section)) {
                ParameterBlock_GetText(pb, "FileName", file, -1);
                ParameterBlock_GetInt(pb, "IsStereo", 0, &stereo);
                ParameterBlock_GetInt(pb, "IsLoop", 0, &loop);
                ParameterBlock_GetInt(pb, "IsStream", 0, &stream);
                ev = (ResponseEvent *)Mem_New(sizeof(ResponseEvent), kFile, 1474);
                ev->index = i;
                create = SOUND_CREATE_STREAM;
                switch (stream) {
                case 0:
                    create = SOUND_CREATE_STATIC;
                    break;
                }
                if (stereo != 0)
                    create |= SOUND_CREATE_STEREO;
                if (loop != 0)
                    create |= SOUND_CREATE_LOOP;
                if (!(BIT_OF(e->state, 0, 3)))
                    create |= SOUND_CREATE_08;
                ev->voice = PSXAudio_CreateSound(e->scape->audio, self->eventGroup, file, create, 7,
                                                 &e->params, 0);
                ContainerList_ResponseEvent_Add(&self->events, ev);
            }
        }
        if (self->positional != 0)
            AuralScape_AddEmitter(GAME_SCAPE(), &self->base, 0);
    }
    return 1;
}

/* 0x001c30c0 (12 B, missing from the catalog) vtable slot 34 */
int ResponseEmitter_Play(ResponseEmitter *self)
{
    self->playing = 1;
    return 1;
}

/* 0x001c30d0 (48 B) vtable slot 33 */
int ResponseEmitter_Stop(ResponseEmitter *self)
{
    self->playing = 0;
    ResponseEmitter_StopAll(self);
    return SoundEmitter_Stop(&self->base);
}

/* 0x001c3100 (176 B) makes voice the emitter's and plays it. Play flags:
   bit0 restart, bit1 keepMix, bit2 set for positional emitters, which mix
   it for the nearest listener first. */
int ResponseEmitter_StartVoice(ResponseEmitter *self, PSXSound *voice, int restart, int keepMix)
{
    s32 flags;

    SoundEmitter_SetVoice(&self->base, voice, 0);
    flags = 0;
    if (restart != 0)
        flags |= 1;
    if (keepMix != 0)
        flags |= 2;
    if (self->positional != 0) {
        AuralScape_Play3D(GAME_SCAPE(), voice, &self->base.position, &self->base.velocity,
                          self->base.params.minDistance, self->base.params.maxDistance);
        flags |= 4;
    }
    return VOICE_CALL(voice, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(voice, flags);
}

/* 0x001c31b0 (24 B) a tail jump to voice->Stop(0) */
void ResponseEmitter_StopVoice(ResponseEmitter *self, PSXSound *voice)
{
    VOICE_CALL(voice, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(voice, 0);
}

/* 0x001c31d0 (12 B, missing from the catalog) vtable slot 27 */
int ResponseEmitter_IsPlaying(ResponseEmitter *self)
{
    return 0 < self->active.count;
}

/* 0x001c31e0 (176 B) vtable slot 36: mixes every active event voice */
int ResponseEmitter_Apply3D(ResponseEmitter *self, s32 volume, s32 angle, const Vec4 *listenerPos,
                            s32 doppler)
{
    PSXSound *v;
    s32       i;

    for (i = 0; i < self->active.count; i++) {
        v = ContainerList_ResponseEvent_Get(&self->active, i)->voice;
        if (v != NULL)
            VOICE_CALL(v, SOUND_SLOT_APPLY_3D, int (*)(PSXSound *, s32, s32, const Vec4 *, s32))(
                v, volume, angle, listenerPos, doppler);
    }
    return 1;
}

/* 0x001c3290 (148 B) vtable slot 12: drops the events that finished */
int ResponseEmitter_Tick(ResponseEmitter *self, float dt)
{
    ResponseEvent *ev;
    s32            i;

    for (i = 0; i < self->active.count; i++) {
        ev = ContainerList_ResponseEvent_Get(&self->active, i);
        if (ev->voice != NULL &&
            !VOICE_CALL(ev->voice, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(ev->voice))
            ContainerList_ResponseEvent_RemoveAt(&self->active, i);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* =================================================== MaterialSoundEmitter */

/* 0x001c3330 (172 B) MaterialSoundEmitter::MaterialSoundEmitter */
MaterialSoundEmitter *MaterialSoundEmitter_ctor(MaterialSoundEmitter *volatile self, AuralScape *scape,
                                                void *group, s16 id, int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = MaterialSoundEmitter_vtable;
    ContainerList_MaterialImpactSound_ctor(&self->impacts);
    ContainerList_MaterialLoopSound_ctor(&self->loops1);
    ContainerList_MaterialLoopSound_ctor(&self->loops0);
    ContainerList_MaterialImpactSound_Init(&self->impacts, 1, 0x10);
    ContainerList_MaterialLoopSound_Init(&self->loops1, 1, 0x10);
    ContainerList_MaterialLoopSound_Init(&self->loops0, 1, 0x10);
    self->currentLoop = -1;
    self->currentSet = 1;
    return self;
}

/* 0x001c33e0 (364 B) vtable slot 0: deletes the sound records (the voices
   stay with their sound group) */
MaterialSoundEmitter *MaterialSoundEmitter_dtor(MaterialSoundEmitter *self, short flag)
{
    void *rec;
    s32   i;

    if (self != NULL) {
        self->base.base.vptr = MaterialSoundEmitter_vtable;
        for (i = 0; i < self->impacts.count; i++) {
            rec = ContainerList_MaterialImpactSound_Get(&self->impacts, i);
            if (rec != NULL)
                Mem_Delete(rec);
        }
        ContainerList_MaterialImpactSound_Clear(&self->impacts);
        for (i = 0; i < self->loops1.count; i++) {
            rec = ContainerList_MaterialLoopSound_Get(&self->loops1, i);
            if (rec != NULL)
                Mem_Delete(rec);
        }
        ContainerList_MaterialLoopSound_Clear(&self->loops1);
        for (i = 0; i < self->loops0.count; i++) {
            rec = ContainerList_MaterialLoopSound_Get(&self->loops0, i);
            if (rec != NULL)
                Mem_Delete(rec);
        }
        ContainerList_MaterialLoopSound_Clear(&self->loops0);
        if (&self->loops0 != NULL)               /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->loops0.items);
        if (&self->loops1 != NULL)
            Mem_FreeUntagged(self->loops1.items);
        if (&self->impacts != NULL)
            Mem_FreeUntagged(self->impacts.items);
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c3550 (40 B) SoundEmitter_Setup that returns the emitter either way */
MaterialSoundEmitter *MaterialSoundEmitter_Setup(MaterialSoundEmitter *self,
                                                 const SoundEmitterParams *params,
                                                 const Vec4 *position, const Vec4 *velocity,
                                                 u32 flags, int force04, int state08,
                                                 float cullDistance, float playChance)
{
    SoundEmitter_Setup(&self->base, params, position, velocity, flags, force04, state08,
                       cullDistance, playChance);
    return self;
}

/* 0x001c3580 (208 B) vtable slot 37: adds impact sound name (looked up by
   its position, 1-based); params gives its distances */
int MaterialSoundEmitter_AddImpactSound(MaterialSoundEmitter *self, s32 id, const char *name,
                                        const SoundEmitterParams *params)
{
    SoundEmitter        *e = &self->base;
    PSXSound            *voice;
    MaterialImpactSound *rec;

    if (params != NULL) {
        e->params.minDistance = params->minDistance;
        e->params.maxDistance = params->maxDistance;
    }
    voice = PSXAudio_CreateSound(e->scape->audio, e->group, name,
                                 SOUND_CREATE_STATIC | SOUND_CREATE_08, 1, &e->params, 0);
    if (voice == NULL)
        return 0;
    rec = (MaterialImpactSound *)Mem_New(sizeof(MaterialImpactSound), kFile, 1661);
    rec->voice = voice;
    rec->id = id;
    if (params != NULL)
        {
        rec->minDistance = params->minDistance;
        rec->maxDistance = params->maxDistance;
    }
    else
        {
        rec->minDistance = 0.0f;
        rec->maxDistance = 0.0f;
    }
    ContainerList_MaterialImpactSound_Add(&self->impacts, rec);
    return 1;
}

/* 0x001c3650 (320 B) vtable slot 38: plays impact n (1-based) at pos with
   volume 0-100, unless it is still playing */
int MaterialSoundEmitter_PlayImpact(MaterialSoundEmitter *self, s32 n, const Vec4 *pos,
                                    s32 volume)
{
    MaterialImpactSound *rec;

    if (!(n > 0) || !(n <= self->impacts.count))
        return 0;
    if (0 > volume)
        volume = 0;
    volume = (volume < 100) ? volume : 100;
    rec = ContainerList_MaterialImpactSound_Get(&self->impacts, n - 1);
    if (!VOICE_CALL(rec->voice, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(rec->voice)) {
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(
            rec->voice, volume * 100 / 100);
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_POSITION, int (*)(PSXSound *, const Vec4 *))(
            rec->voice, pos);
        AuralScape_Play3D(self->base.scape, rec->voice, pos, &s_origin,
                          rec->minDistance, rec->maxDistance);
        return VOICE_CALL(rec->voice, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(rec->voice, 4);
    }
    return 0;
}

/* 0x001c3790 (68 B) vtable slot 39 */
PSXSound *MaterialSoundEmitter_GetImpactVoice(MaterialSoundEmitter *self, s32 n)
{
    if (n < 1 || self->impacts.count < n)
        return NULL;
    return ContainerList_MaterialImpactSound_Get(&self->impacts, n - 1)->voice;
}

/* 0x001c37e0 (168 B) vtable slot 40: creates rec's looping voice and adds
   rec to loop set 0 or 1 (the emitter owns rec from now on) */
int MaterialSoundEmitter_AddLoopSound(MaterialSoundEmitter *self, const char *name,
                                      MaterialLoopSound *rec, s32 set)
{
    SoundEmitter *e = &self->base;
    PSXSound     *voice;

    e->params.minDistance = rec->minDistance;
    e->params.maxDistance = rec->maxDistance;
    voice = PSXAudio_CreateSound(e->scape->audio, e->group, name,
                                 SOUND_CREATE_LOOP | SOUND_CREATE_08 | SOUND_CREATE_STATIC, 1,
                                 &e->params, 0);
    if (voice == NULL)
        return 0;
    rec->voice = voice;
    if (!(set == 0))
        ContainerList_MaterialLoopSound_Add(&self->loops1, rec);
    else
        ContainerList_MaterialLoopSound_Add(&self->loops0, rec);
    return 1;
}

int MaterialSoundEmitter_IsOtherLoop(MaterialSoundEmitter *self, s32 n, s32 set);

#define MSE_CALL(self, slot, T) VIRTUAL_CALL((self), base.base.vptr, (slot), T)

/* the loop record n (1-based) of a set */
#define LOOP_OF(self, set, n) \
    ((set) != 0 ? ContainerList_MaterialLoopSound_Get(&(self)->loops1, (n) - 1) \
                : ContainerList_MaterialLoopSound_Get(&(self)->loops0, (n) - 1))

/* 0x001c3890 (512 B) vtable slot 41: starts loop n of set (stopping the
   current loop of another sound); speed sets pitch and volume, scaled by
   volume percent */
int MaterialSoundEmitter_StartLoop(MaterialSoundEmitter *self, s32 n, const Vec4 *pos, s32 speed,
                                   s32 volume, s32 set)
{
    MaterialLoopSound *rec;
    s32                pitch, mix;

    if (set != 0) {
        if (n < 1 || self->loops1.count < n)
            return 0;
    } else if (n < 1 || self->loops0.count < n) {
        return 0;
    }
    if (MaterialSoundEmitter_IsOtherLoop(self, n, set) &&
        MSE_CALL(self, MSE_SLOT_IS_LOOP_PLAYING, int (*)(MaterialSoundEmitter *, s32))(
            self, self->currentLoop))
        MSE_CALL(self, MSE_SLOT_STOP_LOOP, int (*)(MaterialSoundEmitter *, s32))(
            self, self->currentLoop);
    rec = LOOP_OF(self, set, n);
    if (!(VOICE_CALL(rec->voice, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(rec->voice))) {
        self->currentLoop = n;
        self->currentSet = set;
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_POSITION, int (*)(PSXSound *, const Vec4 *))(
            rec->voice, pos);
        MSE_CALL(self, MSE_SLOT_LOOP_MIX, void (*)(MaterialSoundEmitter *, s32, s32, s32 *, s32 *))(
            self, n, speed, &pitch, &mix);
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(
            rec->voice, mix * volume / 100);
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_PITCH, int (*)(PSXSound *, s32))(rec->voice, pitch);
        AuralScape_Play3D(self->base.scape, rec->voice, pos, &s_origin, rec->minDistance,
                          rec->maxDistance);
        return VOICE_CALL(rec->voice, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(rec->voice, 4);
    }
    return 0;
}

/* 0x001c3a90 (572 B) vtable slot 42: like StartLoop, but when loop n is
   already the current one it only updates it (UpdateLoop) */
int MaterialSoundEmitter_PlayLoop(MaterialSoundEmitter *self, s32 n, const Vec4 *pos, s32 speed,
                                  s32 volume, s32 set)
{
    MaterialLoopSound *rec;
    s32                pitch, mix;

    if (set != 0) {
        if (n < 1 || self->loops1.count < n) {
            return 0;
        }
    } else {
        if (n < 1 || self->loops0.count < n)
            return 0;
    }
    if (!(!MaterialSoundEmitter_IsOtherLoop(self, n, set) ||
        !MSE_CALL(self, MSE_SLOT_IS_LOOP_PLAYING, int (*)(MaterialSoundEmitter *, s32))(
            self, self->currentLoop))) {
        MSE_CALL(self, MSE_SLOT_STOP_LOOP, int (*)(MaterialSoundEmitter *, s32))(
            self, self->currentLoop);
    } else {
        if (self->currentLoop > -1)
            return MSE_CALL(self, MSE_SLOT_UPDATE_LOOP,
                            int (*)(MaterialSoundEmitter *, const Vec4 *, s32, s32))(
                self, pos, speed, volume);
    }
    rec = LOOP_OF(self, set, n);
    if (!(VOICE_CALL(rec->voice, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(rec->voice))) {
        self->currentLoop = n;
        self->currentSet = set;
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_POSITION, int (*)(PSXSound *, const Vec4 *))(
            rec->voice, pos);
        MSE_CALL(self, MSE_SLOT_LOOP_MIX, void (*)(MaterialSoundEmitter *, s32, s32, s32 *, s32 *))(
            self, n, speed, &pitch, &mix);
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(
            rec->voice, mix * volume / 100);
        VOICE_CALL(rec->voice, SOUND_SLOT_SET_PITCH, int (*)(PSXSound *, s32))(rec->voice, pitch);
        AuralScape_Play3D(self->base.scape, rec->voice, pos, &s_origin, rec->minDistance,
                          rec->maxDistance);
        return VOICE_CALL(rec->voice, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(rec->voice, 4);
    }
    return 0;
}

/* 0x001c3cd0 (176 B) vtable slot 43: loop n of the current set */
int MaterialSoundEmitter_IsLoopPlaying(MaterialSoundEmitter *self, s32 n)
{
    PSXSound *v;

    if (self->currentSet != 0) {
        if (n < 1 || self->loops1.count < n)
            return 0;
        v = ContainerList_MaterialLoopSound_Get(&self->loops1, n - 1)->voice;
        return VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v);
    } else {
        if (n < 1 || self->loops0.count < n)
            return 0;
        v = ContainerList_MaterialLoopSound_Get(&self->loops0, n - 1)->voice;
        return VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v);
    }
}

/* 0x001c3d80 (300 B) vtable slot 44: moves the current loop and re-mixes
   it for speed (the pitch changes at once) */
int MaterialSoundEmitter_UpdateLoop(MaterialSoundEmitter *self, const Vec4 *pos, s32 speed,
                                    s32 volume)
{
    MaterialLoopSound *rec;
    s32                pitch, mix;

    if (self->currentLoop < 0)
        return 0;
    rec = LOOP_OF(self, self->currentSet, self->currentLoop);
    MSE_CALL(self, MSE_SLOT_LOOP_MIX, void (*)(MaterialSoundEmitter *, s32, s32, s32 *, s32 *))(
        self, self->currentLoop, speed, &pitch, &mix);
    VOICE_CALL(rec->voice, SOUND_SLOT_SET_POSITION, int (*)(PSXSound *, const Vec4 *))(
        rec->voice, pos);
    VOICE_CALL(rec->voice, SOUND_SLOT_SET_PITCH_NOW, int (*)(PSXSound *, s32))(rec->voice, pitch);
    VOICE_CALL(rec->voice, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(
        rec->voice, mix * volume / 100);
    AuralScape_Play3D(self->base.scape, rec->voice, pos, &s_origin, rec->minDistance,
                      rec->maxDistance);
    return 1;
}

/* 0x001c3eb0 (692 B) vtable slot 45: pitch and volume of loop n (current
   set) at speed. The random generator is seeded once from the CD clock
   (SEED_RANDOM_ONCE). */
void MaterialSoundEmitter_LoopMix(MaterialSoundEmitter *self, s32 n, s32 speed, s32 *pitch,
                                  s32 *volume)
{
    PSXSound          *voice;
    MaterialLoopSound *rec;
    float              base;
    s32                step, vol, k;
    s32                delta;

    if (self->currentSet != 0)
        rec = ContainerList_MaterialLoopSound_Get(&self->loops1, n - 1);
    else
        rec = ContainerList_MaterialLoopSound_Get(&self->loops0, n - 1);
    voice = rec->voice;
    base = VOICE_CALL(voice, SOUND_SLOT_BASE_PITCH, s32 (*)(PSXSound *))(voice);
    if (rec->pitchStep == -1)
        FTOI_STORE_S(rec->pitchStep, rec->pitchRange *
                                         (float)(VOICE_CALL(voice, SOUND_SLOT_BASE_PITCH,
                                                            s32 (*)(PSXSound *))(voice) /
                                                 rec->baseSpeed) + 0.5f);
    step = rec->pitchStep;
    SEED_RANDOM_ONCE();
    FTOI_STORE_S(*pitch, base + (float)((delta = rec->pitchStep * (speed - rec->baseSpeed)) -
                                        (s32)((float)(step + 1) * (4.656613e-10f * (float)rand()))));
    if (speed <= rec->peakSpeed) {
        k = (100 - rec->minVolume) / (rec->peakSpeed - rec->lowSpeed);
        vol = rec->minVolume + k * (speed - rec->lowSpeed);
    } else if (rec->peakSpeed < speed) {
        k = -(100 - rec->minVolume) / (rec->highSpeed - rec->peakSpeed);
        vol = rec->minVolume + k * (speed - rec->highSpeed);
    }
    vol = (vol < 100) ? vol : 100;
    *volume = (vol > 0) ? vol : 0;
}

/* 0x001c4170 (232 B) vtable slot 46: stops loop n of the current set */
int MaterialSoundEmitter_StopLoop(MaterialSoundEmitter *self, s32 n)
{
    PSXSound *v;

    if (self->currentSet != 0) {
        if (n < 1 || self->loops1.count < n)
            return 0;
    } else if (n < 1 || self->loops0.count < n) {
        return 0;
    }
    if (self->currentSet != 0)
        v = ContainerList_MaterialLoopSound_Get(&self->loops1, n - 1)->voice;
    else
        v = ContainerList_MaterialLoopSound_Get(&self->loops0, n - 1)->voice;
    self->currentLoop = -1;
    if (VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
        return VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 0);
    return 1;
}

/* 0x001c4260 (236 B) vtable slot 47 */
int MaterialSoundEmitter_StopAllLoops(MaterialSoundEmitter *self)
{
    PSXSound *v;
    s32       n;

    for (n = 1; n <= self->loops1.count; n++) {
        v = ContainerList_MaterialLoopSound_Get(&self->loops1, n - 1)->voice;
        if (VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
            VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 0);
    }
    for (n = 1; n <= self->loops0.count; n++) {
        v = ContainerList_MaterialLoopSound_Get(&self->loops0, n - 1)->voice;
        if (VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
            VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 0);
    }
    self->currentLoop = -1;
    return 1;
}

/* 0x001c4350 (128 B) vtable slot 48 */
int MaterialSoundEmitter_StopImpact(MaterialSoundEmitter *self, s32 n)
{
    PSXSound *v;

    if (n < 1 || self->impacts.count < n)
        return 0;
    v = ContainerList_MaterialImpactSound_Get(&self->impacts, n - 1)->voice;
    if (!VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
        return 1;
    return VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 0);
}

/* 0x001c43d0 (140 B) vtable slot 49 */
int MaterialSoundEmitter_StopAllImpacts(MaterialSoundEmitter *self)
{
    PSXSound *v;
    s32       n;

    for (n = 1; n <= self->impacts.count; n++) {
        v = ContainerList_MaterialImpactSound_Get(&self->impacts, n - 1)->voice;
        if (VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
            VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 0);
    }
    return 1;
}

/* 0x001c4460 (144 B) vtable slot 50: loop n of the current set */
PSXSound *MaterialSoundEmitter_GetLoopVoice(MaterialSoundEmitter *self, s32 n)
{
    if (self->currentSet != 0) {
        if (n < 1 || self->loops1.count < n)
        return NULL;
    return ContainerList_MaterialLoopSound_Get(&self->loops1, n - 1)->voice;
    }
    if (n < 1 || self->loops0.count < n)
            return NULL;
        return ContainerList_MaterialLoopSound_Get(&self->loops0, n - 1)->voice;
}

/* 0x001c44f0 (80 B) vtable slot 51 (no range check) */
PSXSound *MaterialSoundEmitter_GetCurrentLoopVoice(MaterialSoundEmitter *self)
{
    if (self->currentSet != 0)
        return ContainerList_MaterialLoopSound_Get(&self->loops1, self->currentLoop - 1)->voice;
    return ContainerList_MaterialLoopSound_Get(&self->loops0, self->currentLoop - 1)->voice;
}

/* 0x001c4540 (52 B) whether loop n of set differs from the current loop */
int MaterialSoundEmitter_IsOtherLoop(MaterialSoundEmitter *self, s32 n, s32 set)
{
    if (self->currentLoop < 0)
        return 1;
    if (self->currentSet != set)
        return 1;
    return self->currentLoop != n;
}

/* ========================================================= VehicleEmitter */

/* 0x001c4580 (92 B) VehicleEmitter::VehicleEmitter */
VehicleEmitter *VehicleEmitter_ctor(VehicleEmitter *volatile self, AuralScape *scape, void *group, s16 id,
                                    int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = VehicleEmitter_vtable;
    ContainerList_Sound_ctor(&self->field_1e0);
    self->field_1f4 = 0;
    ContainerList_Sound_Init(&self->field_1e0, 1, 0x10);
    return self;
}

/* 0x001c45e0 (116 B) VehicleEmitter::~VehicleEmitter (vtable slot 0) */
VehicleEmitter *VehicleEmitter_dtor(VehicleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = VehicleEmitter_vtable;
        if (&self->field_1e0 != NULL)                       /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->field_1e0.items);
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ============================================ SoundEmitter inline members */

/* 0x001c4660 (40 B) an inline wrapper around Setup that returns the emitter
   either way (called from 0x2ca9dc) */
SoundEmitter *SoundEmitter_SetupInline(SoundEmitter *self, const SoundEmitterParams *params,
                                       const Vec4 *position, const Vec4 *velocity, u32 flags,
                                       int force04, int state08, float cullDistance,
                                       float playChance)
{
    SoundEmitter_Setup(self, params, position, velocity, flags, force04, state08,
                       cullDistance, playChance);
    return self;
}

/* 0x001c4690 (16 B) vtable slot 28 */
int SoundEmitter_HasVoice(SoundEmitter *self)
{
    return self->voice != NULL ? 1 : 0;
}

/* 0x001c46a0 (8 B, missing from the catalog) vtable slot 35: 0 in every
   emitter class */
int SoundEmitter_virtual_35(SoundEmitter *self)
{
    return 0;
}

/* ======================================== ContainerList<T*> (ContainerList.h) */

/* MW instantiates the template once per element type and emits the copies
   at the end of the TU. Each copy is one of: ctor, Init, Add, AddUnique,
   RemoveAt, Get, Clear, Grow. Grow is the last of every instance. */

/* 0x001c46b0 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_MaterialLoopSound_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001c46e0 (124 B) allocates capacity slots */
int ContainerList_MaterialLoopSound_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x001c4760 (124 B) appends, growing by growBy */
int ContainerList_MaterialLoopSound_Add(ContainerList *self, MaterialLoopSound *item)
{
    if (!(self->count < self->capacity || ContainerList_MaterialLoopSound_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x001c47e0 (20 B) */
MaterialLoopSound *ContainerList_MaterialLoopSound_Get(ContainerList *self, s32 i)
{
    return (MaterialLoopSound *)self->items[i];
}

/* 0x001c4800 (56 B) empties (the items are not freed) */
void ContainerList_MaterialLoopSound_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x001c4840 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_MaterialImpactSound_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001c4870 (124 B) allocates capacity slots */
int ContainerList_MaterialImpactSound_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x001c48f0 (124 B) appends, growing by growBy */
int ContainerList_MaterialImpactSound_Add(ContainerList *self, MaterialImpactSound *item)
{
    if (!(self->count < self->capacity || ContainerList_MaterialImpactSound_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x001c4970 (20 B) */
MaterialImpactSound *ContainerList_MaterialImpactSound_Get(ContainerList *self, s32 i)
{
    return (MaterialImpactSound *)self->items[i];
}

/* 0x001c4990 (56 B) empties (the items are not freed) */
void ContainerList_MaterialImpactSound_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x001c49d0 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_ResponseEvent_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001c4a00 (124 B) allocates capacity slots */
int ContainerList_ResponseEvent_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x001c4a80 (124 B) appends, growing by growBy */
int ContainerList_ResponseEvent_Add(ContainerList *self, ResponseEvent *item)
{
    if (!(self->count < self->capacity || ContainerList_ResponseEvent_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x001c4b00 (196 B) appends unless already present */
int ContainerList_ResponseEvent_AddUnique(ContainerList *self, ResponseEvent *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity || ContainerList_ResponseEvent_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x001c4bd0 (92 B) moves the last item into slot i */
int ContainerList_ResponseEvent_RemoveAt(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    self->items[i] = self->items[self->count - 1];
        self->count--;
        return 1;
}

/* 0x001c4c30 (20 B) */
ResponseEvent *ContainerList_ResponseEvent_Get(ContainerList *self, s32 i)
{
    return (ResponseEvent *)self->items[i];
}

/* 0x001c4c50 (56 B) empties (the items are not freed) */
void ContainerList_ResponseEvent_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x001c4c90 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_KeyFrameSound_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001c4cc0 (124 B) allocates capacity slots */
int ContainerList_KeyFrameSound_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x001c4d40 (124 B) appends, growing by growBy */
int ContainerList_KeyFrameSound_Add(ContainerList *self, KeyFrameSound *item)
{
    if (!(self->count < self->capacity || ContainerList_KeyFrameSound_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x001c4dc0 (20 B) */
KeyFrameSound *ContainerList_KeyFrameSound_Get(ContainerList *self, s32 i)
{
    return (KeyFrameSound *)self->items[i];
}

/* 0x001c4de0 (152 B) reallocates to capacity slots */
int ContainerList_MaterialLoopSound_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* 0x001c4e80 (152 B) reallocates to capacity slots */
int ContainerList_MaterialImpactSound_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* 0x001c4f20 (152 B) reallocates to capacity slots */
int ContainerList_ResponseEvent_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* 0x001c4fc0 (152 B) reallocates to capacity slots */
int ContainerList_KeyFrameSound_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004255e0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004255f8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00425608 */
static const void *SoundEmitter_typeinfo_bases[] = {         /* 0x00425620 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SoundEmitter_typeinfo[2] = { "SoundEmitter", SoundEmitter_typeinfo_bases };        /* 0x00425638 */
static const void *ResponseEmitter_typeinfo_bases[] = {      /* 0x00425650 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *ResponseEmitter_typeinfo[2] = { "ResponseEmitter", ResponseEmitter_typeinfo_bases };     /* 0x00425670 */
static const void *VehicleEmitter_typeinfo_bases[] = {       /* 0x00425690 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *VehicleEmitter_typeinfo[2] = { "VehicleEmitter", VehicleEmitter_typeinfo_bases };      /* 0x004256b0 */
static const void *MaterialSoundEmitter_typeinfo_bases[] = { /* 0x004256e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *MaterialSoundEmitter_typeinfo[2] = { "MaterialSoundEmitter", MaterialSoundEmitter_typeinfo_bases }; /* 0x00425700 */
static const void *AmbientEmitter_typeinfo_bases[] = {       /* 0x00425720 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *AmbientEmitter_typeinfo[2] = { "AmbientEmitter", AmbientEmitter_typeinfo_bases };      /* 0x00425740 */
static const void *SoultreeSoundEmitter_typeinfo_bases[] = { /* 0x00425790 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *SoultreeSoundEmitter_typeinfo[2] = { "SoultreeSoundEmitter", SoultreeSoundEmitter_typeinfo_bases }; /* 0x004257b0 */
static const void *KeyFramedAnimSoundEmitter_typeinfo_bases[] = { /* 0x004257c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, (void *)SoultreeSoundEmitter_typeinfo, 0, 0, 0,
};
static const void *KeyFramedAnimSoundEmitter_typeinfo[2] = { "KeyFramedAnimSoundEmitter", KeyFramedAnimSoundEmitter_typeinfo_bases }; /* 0x004257e8 */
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
void *VehicleEmitter_vtable[] = {             /* 0x00454b30 */
    (void *)VehicleEmitter_typeinfo, 0, (void *)VehicleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying, (void *)SoundEmitter_HasVoice,
    (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable,
    (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop, (void *)SoundEmitter_Play,
    (void *)SoundEmitter_virtual_35, (void *)SoundEmitter_Apply3D,
};
void *MaterialSoundEmitter_vtable[] = {       /* 0x00454bd0 */
    (void *)MaterialSoundEmitter_typeinfo, 0, (void *)MaterialSoundEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying, (void *)SoundEmitter_HasVoice,
    (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable,
    (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop, (void *)SoundEmitter_Play,
    (void *)SoundEmitter_virtual_35, (void *)SoundEmitter_Apply3D,
    (void *)MaterialSoundEmitter_AddImpactSound, (void *)MaterialSoundEmitter_PlayImpact,
    (void *)MaterialSoundEmitter_GetImpactVoice, (void *)MaterialSoundEmitter_AddLoopSound,
    (void *)MaterialSoundEmitter_StartLoop, (void *)MaterialSoundEmitter_PlayLoop,
    (void *)MaterialSoundEmitter_IsLoopPlaying, (void *)MaterialSoundEmitter_UpdateLoop,
    (void *)MaterialSoundEmitter_LoopMix, (void *)MaterialSoundEmitter_StopLoop,
    (void *)MaterialSoundEmitter_StopAllLoops, (void *)MaterialSoundEmitter_StopImpact,
    (void *)MaterialSoundEmitter_StopAllImpacts, (void *)MaterialSoundEmitter_GetLoopVoice,
    (void *)MaterialSoundEmitter_GetCurrentLoopVoice,
};
void *ResponseEmitter_vtable[] = {            /* 0x00454cb0 */
    (void *)ResponseEmitter_typeinfo, 0, (void *)ResponseEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ResponseEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ResponseEmitter_IsPlaying, (void *)SoundEmitter_HasVoice,
    (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable,
    (void *)SoundEmitter_Disable, (void *)ResponseEmitter_Stop, (void *)ResponseEmitter_Play,
    (void *)SoundEmitter_virtual_35, (void *)ResponseEmitter_Apply3D,
};
void *AmbientEmitter_vtable[] = {             /* 0x00454d50 */
    (void *)AmbientEmitter_typeinfo, 0, (void *)AmbientEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)AmbientEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying, (void *)SoundEmitter_HasVoice,
    (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable,
    (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop, (void *)AmbientEmitter_Play,
    (void *)SoundEmitter_virtual_35, (void *)AmbientEmitter_Apply3D,
};
void *KeyFramedAnimSoundEmitter_vtable[] = {  /* 0x00454df0 */
    (void *)KeyFramedAnimSoundEmitter_typeinfo, 0, (void *)KeyFramedAnimSoundEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)KeyFramedAnimSoundEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying,
    (void *)SoundEmitter_HasVoice, (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity,
    (void *)KeyFramedAnimSoundEmitter_Enable, (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop,
    (void *)SoundEmitter_Play, (void *)SoundEmitter_virtual_35, (void *)SoultreeSoundEmitter_Apply3D,
};
void *SoultreeSoundEmitter_vtable[] = {       /* 0x00454e90 */
    (void *)SoultreeSoundEmitter_typeinfo, 0, (void *)SoultreeSoundEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SoultreeSoundEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying, (void *)SoundEmitter_HasVoice,
    (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable,
    (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop, (void *)SoundEmitter_Play,
    (void *)SoundEmitter_virtual_35, (void *)SoultreeSoundEmitter_Apply3D,
};
void *SoundEmitter_vtable[] = {               /* 0x00454f30 */
    (void *)SoundEmitter_typeinfo, 0, (void *)SoundEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying, (void *)SoundEmitter_HasVoice,
    (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable,
    (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop, (void *)SoundEmitter_Play,
    (void *)SoundEmitter_virtual_35, (void *)SoundEmitter_Apply3D,
};

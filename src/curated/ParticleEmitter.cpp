/* ParticleEmitter.cpp - curated reconstruction of TU "ParticleEmitter.cpp"
 * (0x19a470-0x19b7cf, asserts at 0x4218c0): ParticleEmitter (vtable
 * 0x453fd0 : GameObject, 0x220 B; see curated/particle_emitter.h), the
 * base of the particle emitters. Water.cpp ends before it; the
 * MassParticleEmitter TU follows at 0x19b7d0.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"                 /* Mem_*, snprintf, strcpy, GAMECFG_S32 */
#include "curated/psx_file_io.h"       /* fopen, fclose */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497b50 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497b60 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00497b70 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00497b80 (not used) */

struct ParameterBlock { u8 opaque[0x440]; };
extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* Parameterblocks_internal_00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* Parameterblocks_internal_00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern int   rand(void);                                                        /* 0x0036e7a0 */

/* the default vector of the emitters' configs ("Velocity" here), set by
   this TU's static initializer (0x44db60, the vector header's origin; its
   axes after it at 0x497b60-0x497b80 are never read) */
Vec4 g_particleOrigin = { 0.0f, 0.0f, 0.0f, 1.0f };    /* 0x00497b50 */

static const char kFile[] = "ParticleEmitter.cpp";

#define PE_CALL(e, slot)        VIRTUAL_CALL((e), base.vptr, (slot), void (*)(ParticleEmitter *))(e)

/* rand() scaled to [0, 1) (inlined) */
static inline float Rand01(void)
{
    return 4.656613e-10f * (float)rand();
}

/* not emitting this frame: the idle time grows, the position is noted
   (inlined) */
static inline void ParticleEmitter_Idle(ParticleEmitter *self, float dt)
{
    self->accum = self->accum + dt;
    self->prevPos = self->pos;
    BIT_OF(self->flags, 0, 3) = 0;
}

/* 0x0019a470 (400 B) */
ParticleEmitter *ParticleEmitter_ctor(ParticleEmitter *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = ParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->prevPos);
    VU0_SET_DEFAULT(&self->offset);
    VU0_SET_DEFAULT(&self->velocity);
    VU0_SET_DEFAULT(&self->color);
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->prevPos = self->pos = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->offset = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->velocity = t;
    }
    BIT_OF(self->flags, 0, 1) = 1;
    self->group = NULL;
    self->attach = NULL;
    self->life = 4000.0f;
    self->growth = 6.0f;
    self->initialSize = 1.0f;
    self->emitRate = 10.0f;
    self->minPerFrame = 0.0f;
    self->size = 0.0f;
    BIT_OF(self->flags, 0, 2) = 0;
    self->mirrorX = 0;
    self->mirrorY = 0;
    self->frame = 0;
    BIT_OF(self->flags, 0, 3) = 0;
    self->field_198 = 0xffffff;
    self->props = 0;
    self->accum = 0.0f;
    self->ageAtBirth = 0.0f;
    self->firstFrame = 0;
    self->lastFrame = 0;
    self->particleGroup = -1;
    self->emitMode = PE_MODE_ALWAYS;
    self->delay = 0.0f;
    self->delayTime = 0.0f;
    self->timer = 0.0f;
    self->minTimeOn = 0.0f;
    self->timeOn = 0.0f;
    self->minTimeOff = 0.0f;
    self->timeOff = 0.0f;
    BIT_OF(self->flags, 0, 0) = 0;
    self->forcedSets = NULL;
    return self;
}

/* 0x0019a600 (120 B) vtable slot 0 */
ParticleEmitter *ParticleEmitter_dtor(ParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = ParticleEmitter_vtable;
        if (self->forcedSets != NULL)
            Mem_FreeUntagged(self->forcedSets);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019a680 (1132 B) vtable slot 12: the position (following the node),
   then the delay and the emit mode's timers (Start and Stop through the
   vtable). 0: the subclass emits this frame; 1: not (paused, the first
   frame, delayed or off) */
int ParticleEmitter_Tick(ParticleEmitter *self, float dt)
{
    Vec4 off;

    if (GAMECFG_S32(CFG_PAUSED))
        return 1;
    if (BIT_OF(self->flags, 0, 1)) {
        BIT_OF(self->flags, 0, 1) = 0;
        self->prevPos = self->pos;
        return 1;
    }
    if (self->attach != NULL) {
        self->prevPos = self->pos;
        SoultreeObject_GetPositionIn(self->attach, NULL, &self->pos);
        SoultreeObject_DirToWorld(&off, self->attach, &self->offset);
        self->pos.x = self->pos.x + off.x;
        self->pos.y = self->pos.y + off.y;
        self->pos.z = self->pos.z + off.z;
    }
    if (!(self->delay <= 0.0f)) {
        if (BIT_OF(self->flags, 0, 2))
            self->delay = self->delay - dt;
        return 1;
    }
    if (self->emitMode == PE_MODE_ONE_SHOT) {
        if (BIT_OF(self->flags, 0, 2)) {
            if (!(self->timer <= 0.0f)) {
                self->timer = self->timer - dt;
                return 0;
            }
            if (BIT_OF(self->flags, 0, 0)) {
                PE_CALL(self, PE_SLOT_STOP);
                return 1;
            }
            goto emit;
        }
        ParticleEmitter_Idle(self, dt);                     /* inlined */
        return 1;
    } else if (self->emitMode == PE_MODE_RANDOM) {
        if (BIT_OF(self->flags, 0, 2)) {
            if (self->timer <= 0.0f)
                goto emit;
            self->timer = self->timer - dt;
            if (self->timer <= 0.0f) {
                self->timer = self->minTimeOff + (self->timeOff - self->minTimeOff) * Rand01();
                PE_CALL(self, PE_SLOT_STOP);
                return 1;
            }
            return 0;
        }
        if (self->timer <= 0.0f)
            goto emit;
        self->timer = self->timer - dt;
        if (self->timer <= 0.0f) {
            self->timer = self->minTimeOn + (self->timeOn - self->minTimeOn) * Rand01();
            PE_CALL(self, PE_SLOT_START);
            self->accum = 0.0f;
            return 0;
        }
        ParticleEmitter_Idle(self, dt);
        return 1;
    } else if (self->emitMode == PE_MODE_TIMED) {
        if (BIT_OF(self->flags, 0, 2)) {
            if (self->timer <= 0.0f)
                goto emit;
            self->timer = self->timer - dt;
            if (self->timer <= 0.0f) {
                self->timer = self->timeOff;
                PE_CALL(self, PE_SLOT_STOP);
                return 1;
            }
            return 0;
        }
        if (self->timer <= 0.0f)
            goto emit;
        self->timer = self->timer - dt;
        if (self->timer <= 0.0f) {
            self->timer = self->timeOn;
            PE_CALL(self, PE_SLOT_START);
            self->accum = 0.0f;
            return 0;
        }
        ParticleEmitter_Idle(self, dt);
        return 1;
    }
emit:
    if (!BIT_OF(self->flags, 0, 2)) {
        ParticleEmitter_Idle(self, dt);
        return 1;
    }
    if (!BIT_OF(self->flags, 0, 3))
        BIT_OF(self->flags, 0, 3) = 1;
    return 0;
}

/* 0x0019aaf0 (100 B) vtable slot 27: following attach (its offset, when
   given) */
ParticleEmitter *ParticleEmitter_Init(ParticleEmitter *self, Particles *group, SoultreeNode *attach,
                                      const Vec4 *offset)
{
    GameObject_Self(&self->base);
    self->group = group;
    if (attach != NULL) {
        self->attach = attach;
        if (offset != NULL)
            self->offset = *offset;
    }
    return self;
}

/* 0x0019ab60 (20 B) vtable slot 29 */
void ParticleEmitter_SetAttach(ParticleEmitter *self, SoultreeNode *attach, const Vec4 *offset)
{
    self->attach = attach;
    if (offset != NULL)
        self->offset = *offset;
}

/* 0x0019ab80 (8 B) vtable slot 28 */
void ParticleEmitter_SetGroup(ParticleEmitter *self, Particles *group)
{
    self->group = group;
}

/* 0x0019ab90 (40 B) */
void ParticleEmitter_SetPosition(ParticleEmitter *self, const Vec4 *p)
{
    Vec4 v;
    VEC4_COPY_SQ(&v, p);

    self->prevPos = self->pos;
    self->pos = v;
}

/* 0x0019abc0 (32 B) vtable slot 30 */
void ParticleEmitter_Start(ParticleEmitter *self)
{
    BIT_OF(self->flags, 0, 2) = 1;
    self->accum = 0.0f;
}

/* 0x0019abe0 (68 B) vtable slot 31 */
void ParticleEmitter_Stop(ParticleEmitter *self)
{
    BIT_OF(self->flags, 0, 2) = 0;
    BIT_OF(self->flags, 0, 3) = 0;
    self->prevPos = self->pos;
    self->accum = 0.0f;
}

/* 0x0019ac30 (180 B) vtable slot 32: the delay and the first timer again */
void ParticleEmitter_Reset(ParticleEmitter *self)
{
    self->delay = self->delayTime;
    if (self->emitMode == PE_MODE_ONE_SHOT) {
        self->timer = self->timeOn;
        BIT_OF(self->flags, 0, 0) = 0;
    } else if (self->emitMode == PE_MODE_RANDOM) {
        self->timer = self->minTimeOn + (self->timeOn - self->minTimeOn) * Rand01();
    } else if (self->emitMode == PE_MODE_TIMED) {
        self->timer = self->timeOn;
    }
}

/* 0x0019acf0 (8 B) vtable slot 23: the base's (a tail call) */
int ParticleEmitter_KeyDown(ParticleEmitter *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x0019ad00 (140 B) vtable slot 34: the config at path (LoadConfig); 0
   when there is none */
int ParticleEmitter_LoadFile(ParticleEmitter *self, const char *path)
{
    ParameterBlock pb;

    if (path != NULL) {
        ParameterBlock_ctor(&pb);
        if (ParameterBlock_Open(&pb, path, 0)) {
            VIRTUAL_CALL(self, base.vptr, PE_SLOT_LOAD_CONFIG, void (*)(ParticleEmitter *, ParameterBlock *))(
                self, &pb);
            ParameterBlock_dtor(&pb, -1);
            return 1;
        }
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    return 0;
}

/* a property flag set from a config switch (inlined) */
#define ParticleEmitter_Prop(self, on, bit) \
    {                                        \
        if (on)                              \
            (self)->props |= (bit);          \
        else                                 \
            (self)->props &= ~(bit);         \
    }

/* 0x0019ad90 (1880 B) vtable slot 35: "General Info", "Properties" and
   "Animation" from pb; 0 without one */
int ParticleEmitter_LoadConfig(ParticleEmitter *self, ParameterBlock *pb)
{
    Vec4  color;
    char  key[0x10];
    s32   mode, fades, hasVelocity, grows, fadeNonLinear, glows, gravity, lit, additive;
    s32   i;

    if (pb != NULL) {
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetInt(pb, "ParticleGroup", -1, &self->particleGroup);
        ParameterBlock_GetFloat(pb, "ParticleLife", 1000.0f, &self->life);
        ParameterBlock_GetFloat(pb, "InitialSize", 1.0f, &self->initialSize);
        ParameterBlock_GetFloat(pb, "Growth", 0.0f, &self->growth);
        ParameterBlock_GetFloat(pb, "EmitRate", 500.0f, &self->emitRate);
        ParameterBlock_GetFloat(pb, "MinParticlesPerFrame", 0.0f, &self->minPerFrame);
        ParameterBlock_GetFloat(pb, "AgeAtBirth", 0.0f, &self->ageAtBirth);
        self->ageAtBirth = self->ageAtBirth * self->life;
        ParameterBlock_GetVector(pb, "Velocity", &g_particleOrigin.x, &self->velocity.x);
        ParameterBlock_GetInt(pb, "EmitMode", 0, &mode);
        self->emitMode = mode;
        ParameterBlock_GetFloat(pb, "DelayTime", 0.0f, &self->delayTime);
        self->delay = self->delayTime;
        ParameterBlock_GetFloat(pb, "GroundLevel", 3.4028235e38f, &self->groundLevel);
        ParameterBlock_GetFloat(pb, "GravityMultiplier", 3.0f, &self->gravity);
        ParameterBlock_GetFloat(pb, "Restitution", 0.55f, &self->restitution);
        if (self->emitMode == PE_MODE_ONE_SHOT) {
            ParameterBlock_GetFloat(pb, "OneShotTime", 0.0f, &self->timeOn);
            self->timer = self->timeOn;
            BIT_OF(self->flags, 0, 0) = 0;
        } else if (self->emitMode == PE_MODE_RANDOM) {
            ParameterBlock_GetFloat(pb, "RandomMinTimeOn", 0.0f, &self->minTimeOn);
            ParameterBlock_GetFloat(pb, "RandomMaxTimeOn", 0.0f, &self->timeOn);
            ParameterBlock_GetFloat(pb, "RandomMinTimeOff", 0.0f, &self->minTimeOff);
            ParameterBlock_GetFloat(pb, "RandomMaxTimeOff", 0.0f, &self->timeOff);
            self->timer = self->minTimeOn + (self->timeOn - self->minTimeOn) * Rand01();
        } else if (self->emitMode == PE_MODE_TIMED) {
            ParameterBlock_GetFloat(pb, "TimedTimeOn", 0.0f, &self->timeOn);
            ParameterBlock_GetFloat(pb, "TimedTimeOff", 0.0f, &self->timeOff);
            self->timer = self->timeOn;
        }
        ParameterBlock_GetFloat(pb, "MinAlpha", 0.0f, &self->minAlpha);
        ParameterBlock_GetFloat(pb, "MaxAlpha", 128.0f, &self->maxAlpha);
        {
            Vec4 t_;
            VEC4_SET(&t_, 110.0f, 110.0f, 110.0f, 128.0f);
            color = t_;
        }
        ParameterBlock_GetVector(pb, "ParticleColor", &color.x, &self->color.x);

        ParameterBlock_SelectSection(pb, "Properties");
        ParameterBlock_GetInt(pb, "Fades", 0, &fades);
        ParameterBlock_GetInt(pb, "HasVelocity", 0, &hasVelocity);
        ParameterBlock_GetInt(pb, "Grows", 0, &grows);
        ParameterBlock_GetInt(pb, "FadeNonLinear", 0, &fadeNonLinear);
        ParameterBlock_GetInt(pb, "Glows", 0, &glows);
        ParameterBlock_GetInt(pb, "Additive", 0, &additive);
        ParameterBlock_GetInt(pb, "Gravity", 0, &gravity);
        ParameterBlock_GetInt(pb, "Lit", 1, &lit);
        ParameterBlock_GetInt(pb, "RandomMirrorAboutX", 0, &self->mirrorX);
        ParameterBlock_GetInt(pb, "RandomMirrorAboutY", 0, &self->mirrorY);
        ParticleEmitter_Prop(self, fades, PEP_FADES);           /* inlined */
        ParticleEmitter_Prop(self, hasVelocity, PEP_HAS_VELOCITY);
        ParticleEmitter_Prop(self, grows, PEP_GROWS);
        ParticleEmitter_Prop(self, fadeNonLinear, PEP_FADE_NON_LINEAR);
        ParticleEmitter_Prop(self, additive, PEP_ADDITIVE);
        ParticleEmitter_Prop(self, glows, PEP_GLOWS);
        ParticleEmitter_Prop(self, gravity, PEP_GRAVITY);
        ParticleEmitter_Prop(self, lit == 0, PEP_UNLIT);
        ParticleEmitter_Prop(self, self->groundLevel != 3.4028235e38f, PEP_GROUND);

        ParameterBlock_SelectSection(pb, "Animation");
        ParameterBlock_GetFloat(pb, "FramesPerSet", -1.0f, &self->framesPerSet);
        self->invFramesPerSet = 1.0f / self->framesPerSet;
        ParameterBlock_GetInt(pb, "NumberOfForcedSets", 0, &self->forcedSetCount);
        ParticleEmitter_Prop(self, self->framesPerSet > 1.0f, PEP_ANIMATED);
        if (self->forcedSetCount > 0) {
            if (self->forcedSets != NULL)
                Mem_FreeUntagged(self->forcedSets);
            self->forcedSets = (s32 *)Mem_Alloc(self->forcedSetCount * 4, kFile, 463);
            for (i = 0; i < self->forcedSetCount; i++) {
                snprintf(key, sizeof(key), "ForcedSet%d", i + 1);
                ParameterBlock_GetInt(pb, key, -1, &self->forcedSets[i]);
                self->forcedSets[i]--;
            }
        }
        return 1;
    }
    return 0;
}

/* 0x0019b4f0 (88 B) vtable slot 36: the config file again, when it is
   there. 1 */
int ParticleEmitter_Reload(ParticleEmitter *self)
{
    void *f = fopen(self->path, "r");

    if (f != NULL) {
        fclose(f);
        VIRTUAL_CALL(self, base.vptr, PE_SLOT_LOAD_FILE, int (*)(ParticleEmitter *, const char *))(
            self, self->path);
    }
    return 1;
}

/* 0x0019b550 (628 B) vtable slot 33: src's settings (and, with withPos,
   its place) */
void ParticleEmitter_Copy(ParticleEmitter *self, const ParticleEmitter *src, s32 withPos)
{
    s32 i;

    if (withPos != 0) {
        self->pos = src->pos;
        self->prevPos = src->prevPos;
        self->offset = src->offset;
        self->attach = src->attach;
    }
    self->velocity = src->velocity;
    BIT_OF(self->flags, 0, 1) = BIT_OF(src->flags, 0, 1);
    self->group = src->group;
    strcpy(self->path, src->path);
    self->life = src->life;
    self->growth = src->growth;
    self->initialSize = src->initialSize;
    self->emitRate = src->emitRate;
    self->size = src->size;
    BIT_OF(self->flags, 0, 2) = BIT_OF(src->flags, 0, 2);
    self->mirrorX = src->mirrorX;
    self->mirrorY = src->mirrorY;
    self->frame = src->frame;
    BIT_OF(self->flags, 0, 3) = BIT_OF(src->flags, 0, 3);
    self->field_198 = src->field_198;
    self->props = src->props;
    self->accum = src->accum;
    self->ageAtBirth = src->ageAtBirth;
    self->firstFrame = src->firstFrame;
    self->lastFrame = src->lastFrame;
    self->particleGroup = src->particleGroup;
    self->groundLevel = src->groundLevel;
    self->gravity = src->gravity;
    self->restitution = src->restitution;
    self->emitMode = src->emitMode;
    self->delay = src->delay;
    self->delayTime = src->delayTime;
    self->timer = src->timer;
    self->minTimeOn = src->minTimeOn;
    self->timeOn = src->timeOn;
    self->minTimeOff = src->minTimeOff;
    self->timeOff = src->timeOff;
    BIT_OF(self->flags, 0, 0) = BIT_OF(src->flags, 0, 0);
    self->framesPerSet = src->framesPerSet;
    self->invFramesPerSet = src->invFramesPerSet;
    self->forcedSetCount = src->forcedSetCount;
    self->minAlpha = src->minAlpha;
    self->maxAlpha = src->maxAlpha;
    self->color = src->color;
    if (self->forcedSets != NULL) {
        Mem_FreeUntagged(self->forcedSets);
        self->forcedSets = NULL;
    }
    if (self->forcedSetCount > 0) {
        self->forcedSets = (s32 *)Mem_Alloc(self->forcedSetCount * 4, kFile, 552);
        for (i = 0; i < self->forcedSetCount; i++)
            self->forcedSets[i] = src->forcedSets[i];
    }
}

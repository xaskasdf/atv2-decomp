/* FogParticleEmitter.cpp - curated reconstruction of TU
 * "FogParticleEmitter.cpp" (0x1a0c50-0x1a190f, no asserts):
 * FogParticleEmitter (vtable 0x453ad0 : ParticleEmitter, 0x270 B; see
 * curated/particle_emitter.h). FireworkParticleEmitter.cpp ends before
 * it; the SnowParticleEmitter TU follows at 0x1a1910.
 *
 * A fog volume: LoadConfig fills the box about the emitter with
 * ParticlesInVolume long-lived particles (PEP_FOG, each on a random frame
 * of the set, drifting at a random velocity up to OscillationMagnitude);
 * Tick only swings the oscillation time between -speed and speed, which
 * the particles' physics follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_audio.h"                  /* SEED_RANDOM_ONCE, rand */
#include "curated/vec4_make.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

/* the defaults without a config file (inlined twice) */
static inline void FogParticleEmitter_Defaults(FogParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;
    Vec4 hi, lo;

    pe->life = 750.0f;
    pe->initialSize = 1.0f;
    pe->emitRate = 350.0f;
    lo.x = -1.0f;
    lo.y = 0.0f;
    lo.z = -1.0f;
    lo.w = 1.0f;
    self->minRange = lo;
    hi.x = 1.0f;
    hi.y = 0.0f;
    hi.z = 1.0f;
    hi.w = 1.0f;
    self->maxRange = hi;
    pe->mirrorX = 1;
    pe->mirrorY = 1;
    self->fadeDist2 = 40000.0f;
    self->invFadeDist2 = -1.0f;
    self->particlesInVolume = 100.0f;
}

/* 0x001a0c50 (80 B) */
FogParticleEmitter *FogParticleEmitter_ctor(FogParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = FogParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minRange);   /* (vf0) */
    VU0_SET_DEFAULT(&self->maxRange);   /* (vf0) */
    self->base.prevPos = self->base.pos;
    self->base.accum = 0.0f;
    return self;
}

/* 0x001a0ca0 (96 B) vtable slot 0 */
FogParticleEmitter *FogParticleEmitter_dtor(FogParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = FogParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a0d00 (560 B): Init and placed: at the node followed plus the
   offset turned to the world, or at offset itself; then the config
   "particle\<name>". Without a group, the defaults on frames 85..100;
   with a group but no name, the emitter releases itself (NULL). */
FogParticleEmitter *FogParticleEmitter_Setup(FogParticleEmitter *self, Particles *group,
                                             const char *name, SoultreeNode *attach,
                                             const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;
    Vec4 v;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (attach != NULL) {
        SoultreeObject_GetPositionIn(pe->attach, NULL, &pe->pos);
        SoultreeObject_DirToWorld(&v, pe->attach, &pe->offset);
        pe->pos.x = pe->pos.x + v.x;
        pe->pos.y = pe->pos.y + v.y;
        pe->pos.z = pe->pos.z + v.z;
        pe->prevPos = pe->pos;
    } else {
        pe->prevPos = pe->pos = *offset;
    }
    if (group == NULL) {
        pe->lastFrame = 0x64;
        pe->firstFrame = 0x55;
        pe->frame = 0x55;
        FogParticleEmitter_Defaults(self);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            FogParticleEmitter_Defaults(self);
    }
    return self;
}

/* 0x001a0f30 (320 B) vtable slot 12: the oscillation swings on, turning
   just short of either end; then the base's. Always 1. */
int FogParticleEmitter_Tick(FogParticleEmitter *self, float dt)
{
    if (self->oscillationSpeed != -1.0f) {
        if (self->oscFlags & FOG_RISING)
            self->oscillationTime = self->oscillationTime + dt;
        else
            self->oscillationTime = self->oscillationTime - dt;
        self->oscillation = self->oscillationTime / self->oscillationSpeed;
        if (self->oscillationTime >= 0.0f) {
            if (!(self->oscillation <= 1.0f)) {
                BIT_OF(self->oscFlags, 0, 0) = 0;
                self->oscillationTime = self->oscillationSpeed - self->oscillationSpeed / 1000.0f;
            }
        } else {
            if (self->oscillation < -1.0f) {
                BIT_OF(self->oscFlags, 0, 0) = 1;
                self->oscillationTime = -self->oscillationSpeed + self->oscillationSpeed / 1000.0f;
            }
        }
    }
    ParticleEmitter_Tick(&self->base, dt);
    return 1;
}

/* 0x001a1070 (528 B) vtable slot 35: the base's, then "General Info"'s fog
   keys; PEP_FOG without PEP_GROWS; the frames from the group's set
   (without one, first 100 and last 85, as the original); then the volume
   is filled */
int FogParticleEmitter_LoadConfig(FogParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    if (pb != NULL) {
        ParticleEmitter_LoadConfig(pe, pb);
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetVector(pb, "MinRange", &g_particleOrigin.x, &self->minRange.x);
        ParameterBlock_GetVector(pb, "MaxRange", &g_particleOrigin.x, &self->maxRange.x);
        ParameterBlock_GetFloat(pb, "MinSize", pe->initialSize, &self->minSize);
        ParameterBlock_GetFloat(pb, "MaxSize", pe->initialSize, &self->maxSize);
        ParameterBlock_GetFloat(pb, "DistanceToFade", 200.0f, &self->fadeDist2);
        self->fadeDist2 = self->fadeDist2 * self->fadeDist2;
        self->invFadeDist2 = 1.0f / self->fadeDist2;
        ParameterBlock_GetFloat(pb, "ParticlesInVolume", 100.0f, &self->particlesInVolume);
        ParameterBlock_GetFloat(pb, "OscillationSpeed", 10.0f, &self->oscillationSpeed);
        ParameterBlock_GetFloat(pb, "OscillationMagnitude", 1.0f, &self->oscillationMagnitude);
        if (self->oscillationSpeed != -1.0f) {
            self->oscillationTime = 0.0f;
            self->oscillation = 0.0f;
            BIT_OF(self->oscFlags, 0, 0) = 1;
        }
        pe->props |= PEP_FOG;
        pe->props &= ~PEP_GROWS;
        set = Particles_FrameSet(pe->group, pe->particleGroup);
        if (set != NULL) {
            pe->lastFrame = set->last;
            pe->frame = pe->firstFrame = set->first;
        } else {
            pe->lastFrame = 0x55;
            pe->firstFrame = 0x64;
            pe->frame = 0x64;
        }
        FogParticleEmitter_Fill(self);
        return 1;
    }
    return 0;
}

/* 0x001a1280 (96 B) vtable slot 31: a one shot still timing is not
   stopped */
void FogParticleEmitter_Stop(FogParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;

    if (pe->emitMode == PE_MODE_ONE_SHOT && (BIT_OF(pe->flags, 0, 2)) && !(pe->timer <= 0.0f))
        return;
    ParticleEmitter_Stop(pe);
}

/* a random in 0 .. 1 (inlined: its result is an inline object, which the allocator
   scans before the function's locals and temporaries; written out, the three
   drift products' degrees stay at K and their saved registers swap) */
static inline float Fog_Rand01(void)
{
    return 4.656613e-10f * (float)rand();
}

/* 0x001a12e0 (1584 B): the emitter's old fog dies (no longer PEP_FOG, at
   the end of its life); then ParticlesInVolume particles (at least
   minPerFrame) at random in the box, as long as the group has room */
void FogParticleEmitter_Fill(FogParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;
    s32 i;
    Particle *part;
    Vec4 r, v;
    float rx, ry, size;
    s32 first, last;
    u8 mirrorX, mirrorY;

    for (i = 0; i < pe->group->count; i++) {
        if (pe->group->particles[i]->owner == pe) {
            pe->group->particles[i]->props &= ~PEP_FOG;
            pe->group->particles[i]->age = pe->group->particles[i]->life;
        }
    }
    self->particlesInVolume = FMAX(pe->minPerFrame, self->particlesInVolume);

    for (i = 0; (float)i < self->particlesInVolume; i++) {
        if (pe->group->count < pe->group->capacity) {
        rx = Fog_Rand01();
        ry = Fog_Rand01();
        {
            Vec4 t_;
            VEC4_SET(&t_, rx, ry, Fog_Rand01(), 1.0f);
            r = t_;
        }
        r.x = self->minRange.x + r.x * (self->maxRange.x - self->minRange.x);
        r.y = self->minRange.y + r.y * (self->maxRange.y - self->minRange.y);
        r.z = self->minRange.z + r.z * (self->maxRange.z - self->minRange.z);
        part = pe->group->particles[pe->group->count];
        part->pos = Vec4Sum(pe->pos, r);

        /* a drift of random direction, each axis up to the magnitude */
        if (self->oscillationSpeed != -1.0f) {
            v = Vec4Make(self->oscillationMagnitude * Fog_Rand01(), self->oscillationMagnitude * Fog_Rand01(), self->oscillationMagnitude * Fog_Rand01(), 1.0f);
            if (!(Fog_Rand01() <= 0.5f))
                v.x *= -1.0f;
            if (!(Fog_Rand01() <= 0.5f))
                v.y *= -1.0f;
            if (!(Fog_Rand01() <= 0.5f))
                v.z *= -1.0f;
            part->vel = v;
        }

        size = self->minSize + (self->maxSize - self->minSize) * Fog_Rand01();
        part->width = size;
        part->height = size;
        part->owner = pe;
        part->life = pe->life;
        part->age = pe->ageAtBirth;
        part->frame = pe->frame;
        part->invLife = 1.0f / part->life;
        part->growth = 0.0f;
        part->props = pe->props;
        mirrorX = rx > 0.5f;
        mirrorY = ry > 0.5f;
        if (mirrorX && pe->mirrorX != 0)
            part->props |= PEP_MIRROR_X;
        else
            part->props &= ~PEP_MIRROR_X;
        if (mirrorY && pe->mirrorY != 0)
            part->props |= PEP_MIRROR_Y;
        else
            part->props &= ~PEP_MIRROR_Y;
        pe->group->count++;

        /* the next one's frame: any of the set */
        pe->frame = RandomRangeReadBack(pe->firstFrame, pe->lastFrame);
        } else
            return;
    }
}

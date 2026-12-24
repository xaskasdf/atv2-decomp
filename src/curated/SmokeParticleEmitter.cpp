/* SmokeParticleEmitter.cpp - curated reconstruction of TU
 * "SmokeParticleEmitter.cpp" (0x19bfe0-0x19ce0f, no asserts):
 * SmokeParticleEmitter (vtable 0x453e90 : ParticleEmitter, 0x280 B; see
 * curated/particle_emitter.h). MassParticleEmitter.cpp ends before it;
 * the DustParticleEmitter TU follows at 0x19ce10.
 *
 * Smoke comes from moving: the speed (the distance moved this frame over
 * dt) sets the particles' size and life and, with the distance, how many
 * (within a rate band, a fraction carried to the next frame). They start
 * spread back along the path from the emitter, at its velocity turned to
 * the path (x to the side, y up, z along) plus noise, each on a random
 * frame of its set.
 *
 * Checked against the disassembly.
 */
#define CURATED_FTOI_STORE_N                   /* FTOI_STORE_N (curated/game_object.h) */
#include "curated/vu0.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_audio.h"                  /* SEED_RANDOM_ONCE, rand */
#include "curated/v4.h"
#include "curated/vec4_make.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

/* without a config: a fading, growing puff on frames 16..31 */
#define SMOKE_DEFAULT_PROPS     (PEP_FADES | PEP_HAS_VELOCITY | PEP_GROWS | PEP_FADE_NON_LINEAR)

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS2(r, a, b);
#else
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* v at length 1, its w kept; the VU's 1 / 0 is the largest float, so a
   zero v stays zero (VU0 RSQRT) (inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = d > 0.0f ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* 0x0019bfe0 (224 B) */
SmokeParticleEmitter *SmokeParticleEmitter_ctor(SmokeParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = SmokeParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minVelocityNoise);
    VU0_SET_DEFAULT(&self->maxVelocityNoise);
    self->carry = 0.0f;
    self->rateScale = 1.0f;
    self->minInitialSize = 0.0f;
    self->maxInitialSize = 5.0f;
    self->sizeToSpeed = 0.01f;
    self->minLife = 500.0f;
    self->maxLife = 3500.0f;
    self->minPercentLife = 0.5f;
    self->percentLifeConvergence = 1.0f;
    self->lifeToSpeed = 5.0f;
    self->initialPercentAge = 0.0f;
    self->minEmitRate = 0.0f;
    self->maxEmitRate = 1.0f;
    self->particlesToDistance = 0.01f;
    self->particlesToSpeed = 0.0f;
    self->minEmissionSpeed = 25.0f;
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->minVelocityNoise = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->maxVelocityNoise = t;
    }
    return self;
}

/* 0x0019c0c0 (96 B) vtable slot 0 */
SmokeParticleEmitter *SmokeParticleEmitter_dtor(SmokeParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SmokeParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019c120 (224 B): Init, then the config "particle\<name>". Without a
   group, the defaults; with a group but no name, the emitter releases
   itself (NULL). */
SmokeParticleEmitter *SmokeParticleEmitter_Setup(SmokeParticleEmitter *self, Particles *group,
                                                 const char *name, SoultreeNode *attach,
                                                 const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x1f;
        pe->firstFrame = 0x10;
        pe->frame = 0x10;
        pe->growth = 2.0f;
        pe->props |= SMOKE_DEFAULT_PROPS;
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0) {
            pe->growth = 2.0f;
            pe->props |= SMOKE_DEFAULT_PROPS;
        }
    }
    return self;
}

/* v at length 1 (VU0), as a temporary */
struct Smoke_Normalized : Vec4 {
    Smoke_Normalized(const Vec4 &v)
    {
        Vec4 r;

        VU0_SET_DEFAULT(&r);
        VU0_NORMALIZE(&r, &v);
        *(Vec4 *)this = r;
    }
};

/* a x b (VU0), as a temporary */
struct Smoke_Crossed : Vec4 {
    Smoke_Crossed(const Vec4 &a, const Vec4 &b)
    {
        Vec4 r;

        VU0_SET_DEFAULT(&r);
        VU0_CROSS2(&r, &a, &b);
        *(Vec4 *)this = r;
    }
};

/* a * b component by component, w 1, as a temporary */
struct Smoke_Mul : Vec4 {
    Smoke_Mul(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x * b.x, a.y * b.y, a.z * b.z, 1.0f); }
};

/* x^2 + y^2 + z^2 (inlined) */
static inline float Smoke_Dot(const Vec4 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

/* sqrt (inlined) */
static inline float Smoke_Sqrt(float x)
{
    return SQRTF(x);
}

/* |v| (x, y, z) (inlined) */
static inline float Smoke_Length(const Vec4 &v)
{
    return Smoke_Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* 0x0019c200 (2468 B) vtable slot 12: when the base lets it, the node
   followed (if any) is in view or not placed, and the emitter moves fast
   enough, this frame's puffs into the group. Always 1. */
int SmokeParticleEmitter_Tick(SmokeParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Particles *ps;
    s32 count, first, last, i;
    Particle *part;
    Vec4 delta, vel;
    float dist, speed, life, size, rate, partLife, lo, hi, inv;

    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if ((pe->attach) == NULL || SoultreeNode_InView((pe->attach)) || (pe->attach)->placement == NULL) {

        /* the path moved and the speed */
        delta = Vec4Diff(pe->pos, pe->prevPos);
        dist = Smoke_Length(delta);
        speed = dist / dt;

        /* the velocity in the path's frame: x to the side, y up, z along
           (not turned for moves of 0.25 or less) */
        VU0_SET_DEFAULT(&vel);   /* (vf0) */
        if (dist > 0.25f) {
            Vec4 side, up, fwd;

            VU0_SET_DEFAULT(&side);
            VU0_SET_DEFAULT(&up);
            VU0_SET_DEFAULT(&fwd);
            fwd = Smoke_Normalized(delta);
            if (FABSF(fwd.x) < 0.015625f && FABSF(fwd.z) < 0.015625f)
                side = Smoke_Crossed(Vec4Make(0.0f, 0.0f, 1.0f, 1.0f), fwd);   /* straight up or down: z */
            else
                side = Smoke_Crossed(Vec4Make(0.0f, 1.0f, 0.0f, 1.0f), fwd);
            side = Smoke_Normalized(side);
            up = Smoke_Crossed(fwd, side);
            up = Smoke_Normalized(up);
            vel = Vec4Sum(Vec4Sum(Vec4Scaled(side, pe->velocity.x), Vec4Scaled(up, pe->velocity.y)),
                          Vec4Scaled(fwd, pe->velocity.z));
        } else {
            vel = pe->velocity;
        }

        if (speed < self->minEmissionSpeed)
            return 1;

        size = self->sizeToSpeed * speed;
        if (size < self->minInitialSize)
            size = self->minInitialSize;
        else if (!(size <= self->maxInitialSize))
            size = self->maxInitialSize;
        life = self->lifeToSpeed * speed;
        if (life < self->minLife)
            life = self->minLife;
        else if (!(life <= self->maxLife))
            life = self->maxLife;

        /* how many: within the rate band over dt, the fraction carried */
        rate = self->particlesToDistance * dist + self->particlesToSpeed * speed;
        lo = self->minEmitRate * dt;
        if (rate < lo) {
            rate = lo;
        } else {
            hi = self->maxEmitRate * dt;
            if (!(rate <= hi))
                rate = hi;
        }
        rate *= self->rateScale;
        count = 0;
        rate += self->carry;
        if (!(rate <= 1.0f)) {
            FTOI_STORE_N(count, rate);
            self->carry = rate - (float)count;
        } else {
            self->carry = self->carry + rate;   /* as the original: the carry counts twice */
        }
        Vec4 p, step, noise;

        p = pe->pos;
        FTOI_STORE_N(count, FMAX(pe->minPerFrame, (float)count));
        if (!(count <= 0)) {

            if (pe->emitMode == PE_MODE_ONE_SHOT)
                BIT_OF(pe->flags, 0, 0) = 1;

            /* from the emitter back along the path */
            {
            float n = (float)count;

            inv = 1.0f / n;
        }
            step = Vec4Make(delta.x * inv, delta.y * inv, delta.z * inv, 1.0f);
            VU0_SET_DEFAULT(&noise);   /* (vf0) */
            for (i = 0; i < count; i++) {
                ps = pe->group;
                if (!(ps->count < ps->capacity))
                    break;
                part = ps->particles[ps->count];
                part->age = life * self->initialPercentAge;
                part->pos = p;
                part->frame = pe->frame;
                part->height = size;
                part->owner = pe;
                part->width = size;

                /* at least minPercentLife of the life; the rest shrinks as the
                   convergence and a random draw grow */
                {
                    float r = 4.656613e-10f * (float)rand();

                    partLife = life * (1.0f - self->minPercentLife)
                             * (1.0f / (1.0f + self->percentLifeConvergence * r))
                             + life * self->minPercentLife;
                }
                part->life = partLife;
                part->invLife = 1.0f / partLife;
                part->props = pe->props;
                part->growth = size * pe->growth;
                if (part->growth == 0.0f)
                    part->props &= ~PEP_GROWS;

                noise.x = 4.656613e-10f * (float)rand();
                noise.y = 4.656613e-10f * (float)rand();
                noise.z = 4.656613e-10f * (float)rand();
                noise = Vec4Sum(self->minVelocityNoise,
                                Smoke_Mul(Vec4Diff(self->maxVelocityNoise, self->minVelocityNoise), noise));
                part->vel = Vec4Sum(vel, noise);
                pe->group->count++;

                p.x = p.x - step.x;
                p.y = p.y - step.y;
                p.z = p.z - step.z;

                /* the next one's frame: any of the set */
                pe->frame = RandomRangeReadBack(pe->firstFrame, pe->lastFrame);
            }
        }
    }
    return 1;
}

/* 0x0019cbb0 (608 B) vtable slot 35: the base's, then "General Info"'s
   smoke keys; the frames from the group's set (16..31 without one) */
int SmokeParticleEmitter_LoadConfig(SmokeParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    if (pb != NULL) {
        ParticleEmitter_LoadConfig(pe, pb);
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetFloat(pb, "MinimumPercentLife", 0.5f, &self->minPercentLife);
        ParameterBlock_GetFloat(pb, "MinimumPercentLifeConvergance", 1.0f, &self->percentLifeConvergence);
        ParameterBlock_GetFloat(pb, "MinimumInitialSize", 0.0f, &self->minInitialSize);
        ParameterBlock_GetFloat(pb, "MaximumInitialSize", 5.0f, &self->maxInitialSize);
        ParameterBlock_GetFloat(pb, "InitialSizeToSpeedRatio", 0.01f, &self->sizeToSpeed);
        ParameterBlock_GetFloat(pb, "MinimumLife", 500.0f, &self->minLife);
        ParameterBlock_GetFloat(pb, "MaximumLife", 3500.0f, &self->maxLife);
        ParameterBlock_GetFloat(pb, "LifeToSpeedRatio", 5.0f, &self->lifeToSpeed);
        ParameterBlock_GetFloat(pb, "MinimumEmitRate", 0.0f, &self->minEmitRate);
        ParameterBlock_GetFloat(pb, "MaximumEmitRate", 10.0f, &self->maxEmitRate);
        ParameterBlock_GetFloat(pb, "ParticlesToDistanceRatio", 0.01f, &self->particlesToDistance);
        ParameterBlock_GetFloat(pb, "ParticlesToSpeedRatio", 0.0f, &self->particlesToSpeed);
        ParameterBlock_GetFloat(pb, "InitialPercentAge", 0.0f, &self->initialPercentAge);
        ParameterBlock_GetFloat(pb, "MinimumEmissionSpeed", 0.0f, &self->minEmissionSpeed);
        ParameterBlock_GetVector(pb, "MinimumVelocityNoise", &g_particleOrigin.x, &self->minVelocityNoise.x);
        ParameterBlock_GetVector(pb, "MaximumVelocityNoise", &g_particleOrigin.x, &self->maxVelocityNoise.x);
        set = Particles_FrameSet(pe->group, pe->particleGroup);
        if (set != NULL) {
            pe->lastFrame = set->last;
            pe->frame = pe->firstFrame = set->first;
        } else {
            pe->lastFrame = 0x1f;
            pe->firstFrame = 0x10;
            pe->frame = 0x10;
        }
        return 1;
    }
    return 0;
}

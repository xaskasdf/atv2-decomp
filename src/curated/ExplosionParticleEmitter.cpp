/* ExplosionParticleEmitter.cpp - curated reconstruction of TU
 * "ExplosionParticleEmitter.cpp" (0x19e8f0-0x19f35f, no asserts):
 * ExplosionParticleEmitter (vtable 0x453c10 : ParticleEmitter, 0x250 B,
 * laid out as FireParticleEmitter; see curated/particle_emitter.h).
 * FireParticleEmitter.cpp ends before it; the FireworkParticleEmitter TU
 * follows at 0x19f360.
 *
 * emitRate particles a second start about the emitter, spread in x and z
 * over the range, shorter lived in turn, at its velocity and, with
 * ApplySpreadToVelocity, rising at a random part of riseSpeed. Animated
 * ones take one of two frame sets (or a forced one), others any frame of
 * the set.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_audio.h"                  /* SEED_RANDOM_ONCE, rand */

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

/* bumped per particle: its low bits shorten the lives in turn */
/* the emission counter (0x00497ba0): a function static built by its
   constructor, so guarded (0x00461248) */
struct ExplosionCounter {
    s32 n;
    ExplosionCounter() { n = 0; }
};

/* the defaults without a config file (inlined twice) */
static inline void ExplosionParticleEmitter_Defaults(ExplosionParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;
    Vec4 hi, lo;

    pe->life = 750.0f;
    pe->initialSize = 1.0f;
    pe->emitRate = 350.0f;
    self->riseSpeed = 10.0f;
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
    pe->props |= PEP_HAS_VELOCITY;
    pe->mirrorX = 1;
    pe->mirrorY = 1;
    pe->framesPerSet = 7.0f;
}

/* 0x0019e8f0 (96 B) */
ExplosionParticleEmitter *ExplosionParticleEmitter_ctor(ExplosionParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = ExplosionParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minRange);   /* (vf0) */
    VU0_SET_DEFAULT(&self->maxRange);   /* (vf0) */
    self->base.prevPos = self->base.pos;
    self->base.accum = 0.0f;
    self->applySpreadToVelocity = 1;
    self->base.forcedSets = NULL;
    self->carry = 0.0f;
    return self;
}

/* 0x0019e950 (96 B) vtable slot 0 */
ExplosionParticleEmitter *ExplosionParticleEmitter_dtor(ExplosionParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = ExplosionParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019e9b0 (432 B): Init, then the config "particle\<name>". Without a
   group, the defaults on frames 85..100; with a group but no name, the
   emitter releases itself (NULL). */
ExplosionParticleEmitter *ExplosionParticleEmitter_Setup(ExplosionParticleEmitter *self,
                                                         Particles *group, const char *name,
                                                         SoultreeNode *attach, const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x64;
        pe->firstFrame = 0x55;
        pe->frame = 0x55;
        ExplosionParticleEmitter_Defaults(self);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            ExplosionParticleEmitter_Defaults(self);
    }
    return self;
}

/* 0x0019eb60 (1680 B) vtable slot 12: when the base lets it and the node
   followed (if any) is in view or not placed, this frame's burst into the
   group. Always 1. */
int ExplosionParticleEmitter_Tick(ExplosionParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Particles *ps;
    s32 i;
    Particle *part;
    Vec4 r;
    float n, acc, rx, ry, rz, range, f, t;
    s32 count, k, found, j, set, first, last;
    s32 mirrorX, mirrorY;

    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if (!(!((pe->attach) == NULL || SoultreeNode_InView(pe->attach) || (pe->attach)->placement == NULL))) {

        n = pe->emitRate * dt;
        if (!(n <= 1.0f)) {
            FTOI_STORE(count, n);
            self->carry = 0.0f;
        } else {
            acc = self->carry + n;
            self->carry = acc;
            if (acc == 0.0f) {
                count = 0;
            } else if (!(acc <= 1.0f)) {
                FTOI_STORE(count, acc);
                self->carry = 0.0f;
            } else {
                count = 0;
            }
        }
        static ExplosionCounter s_counter;

        f = FMAX(pe->minPerFrame, (float)count);
        FTOI_STORE(count, f);

        if (pe->emitMode == PE_MODE_ONE_SHOT && count > 0)
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; i < count; i++) {
            ps = pe->group;
            if (!(ps->count >= ps->capacity)) {
                s_counter.n++;
                rx = 4.656613e-10f * (float)rand();
                ry = 4.656613e-10f * (float)rand();
                rz = 4.656613e-10f * (float)rand();
                {
                    Vec4 t_;
                    VEC4_SET(&t_, rx, ry, rz, 1.0f);
                    r = t_;
                }
                r.x = self->minRange.x + r.x * (self->maxRange.x - self->minRange.x);
                r.z = self->minRange.z + r.z * (self->maxRange.z - self->minRange.z);

                /* the frame set: by halves of rz, or a forced one */
                set = 0;
                if (!(rz <= 0.5f))
                    set = 1;
                if (pe->forcedSets != NULL) {
                    found = 0;
                    for (j = 0; j < pe->forcedSetCount; j++)
                        if (set == pe->forcedSets[j])
                            found = 1;
                    if (!found) {
                        t = 0.5f + rz * (float)(pe->forcedSetCount - 1);
                        FTOI_STORE(k, t);
                        set = pe->forcedSets[k];
                    }
                }

                part = pe->group->particles[pe->group->count];
                part->pos = pe->pos;
                part->pos.x = part->pos.x + r.x;
                part->pos.z = part->pos.z + r.z;
                part->width = pe->initialSize;
                part->height = pe->initialSize;
                part->owner = pe;
                part->life = pe->life - 0.125f * (pe->life * (float)(s_counter.n & 3));
                part->age = pe->ageAtBirth;
                if (pe->props & PEP_ANIMATED) {
                    part->frame = (s32)((float)pe->firstFrame + (float)set * pe->framesPerSet);
                } else {
                    last = pe->lastFrame;
                    first = pe->firstFrame;
                    SEED_RANDOM_ONCE_READBACK();
                    range = (float)(last - first + 1);
                    part->frame = first + (s32)(range * (4.656613e-10f * (float)rand()));
                }
                part->invLife = 1.0f / part->life;
                part->growth = pe->growth;
                if (part->growth == 0.0f)
                    part->props &= ~PEP_GROWS;  /* as the original: before props is set below */
                part->props = pe->props;

                /* half of them mirrored, about each axis the emitter allows */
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

                part->vel = pe->velocity;
                if (self->applySpreadToVelocity != 0)
                    part->vel.y += self->riseSpeed * r.y;
                pe->group->count++;
            } else
                return 1;
        }
    }
    return 1;
}

/* 0x0019f1f0 (272 B) vtable slot 35: "General Info"'s keys, the base's
   (its Velocity y is the rise), then the frames from the group's set
   (without one, first 100 and last 85, as the original) */
int ExplosionParticleEmitter_LoadConfig(ExplosionParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    if (pb != NULL) {
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetVector(pb, "MinRange", &g_particleOrigin.x, &self->minRange.x);
        ParameterBlock_GetVector(pb, "MaxRange", &g_particleOrigin.x, &self->maxRange.x);
        ParameterBlock_GetInt(pb, "ApplySpreadToVelocity", 1, &self->applySpreadToVelocity);
        ParticleEmitter_LoadConfig(pe, pb);
        self->riseSpeed = pe->velocity.y;
        set = Particles_FrameSet(pe->group, pe->particleGroup);
        if (set != NULL) {
            pe->lastFrame = set->last;
            pe->frame = pe->firstFrame = set->first;
        } else {
            pe->lastFrame = 0x55;
            pe->firstFrame = 0x64;
            pe->frame = 0x64;
        }
        return 1;
    }
    return 0;
}

/* 0x0019f300 (96 B) vtable slot 31: a one shot burst still timing is not
   stopped */
void ExplosionParticleEmitter_Stop(ExplosionParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;

    if (pe->emitMode == PE_MODE_ONE_SHOT && (BIT_OF(pe->flags, 0, 2)) && !(pe->timer <= 0.0f))
        return;
    ParticleEmitter_Stop(pe);
}

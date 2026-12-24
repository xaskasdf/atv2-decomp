/* FireParticleEmitter.cpp - curated reconstruction of TU
 * "FireParticleEmitter.cpp" (0x19dee0-0x19e8ef, no asserts):
 * FireParticleEmitter (vtable 0x453cb0 : ParticleEmitter, 0x250 B; see
 * curated/particle_emitter.h). SparkParticleEmitter.cpp ends before it;
 * the ExplosionParticleEmitter TU follows at 0x19e8f0.
 *
 * The emitter's velocity is its motion. Flames (0.6 x emitRate a second)
 * start about the last position, spread in x and z over the range, each
 * on one of three frame sets (or one of the forced sets), shorter lived
 * in turn, older the faster the emitter goes (up to speed 650), moving
 * with it and, with ApplySpreadToVelocity, rising at a random part of
 * riseSpeed.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

/* bumped per flame: its low bits shorten the lives in turn */
/* the emission counter (0x00497b98): a function static built by its
   constructor, so guarded (0x00461244) */
struct FireCounter {
    s32 n;
    FireCounter() { n = 0; }
};

/* the defaults without a config file (inlined twice) */
static inline void FireParticleEmitter_Defaults(FireParticleEmitter *self)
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

/* 0x0019dee0 (96 B) */
FireParticleEmitter *FireParticleEmitter_ctor(FireParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = FireParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minRange);   /* (vf0) */
    VU0_SET_DEFAULT(&self->maxRange);   /* (vf0) */
    self->base.prevPos = self->base.pos;
    self->base.accum = 0.0f;
    self->applySpreadToVelocity = 1;
    self->carry = 0.0f;
    return self;
}

/* 0x0019df40 (96 B) vtable slot 0 */
FireParticleEmitter *FireParticleEmitter_dtor(FireParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = FireParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019dfa0 (432 B): Init, then the config "particle\<name>". Without a
   group, the defaults on frames 48..68; with a group but no name, the
   emitter releases itself (NULL). */
FireParticleEmitter *FireParticleEmitter_Setup(FireParticleEmitter *self, Particles *group,
                                               const char *name, SoultreeNode *attach,
                                               const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x44;
        pe->firstFrame = 0x30;
        pe->frame = 0x30;
        FireParticleEmitter_Defaults(self);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            FireParticleEmitter_Defaults(self);
    }
    return self;
}

extern int rand(void);

/* rand() scaled to [0, 1) (inlined: the call runs before the expression
   around it is loaded) */
static inline float Rand01(void)
{
    return (float)rand() * 4.656613e-10f;
}

/* whole particles due this frame for n wanted, the fraction carried over (inlined) */
static inline void Fire_Count(FireParticleEmitter *self, float n, s32 *count)
{
    float acc;

    if (!(n <= 1.0f)) {
        FTOI_STORE(*count, n);
        self->carry = 0.0f;
    } else {
        acc = self->carry + n;
        self->carry = acc;
        if (acc == 0.0f) {
            *count = 0;
        } else if (!(acc <= 1.0f)) {
            FTOI_STORE(*count, acc);
            self->carry = 0.0f;
        } else {
            *count = 0;
        }
    }
}

/* 0x0019e150 (1680 B) vtable slot 12: the velocity from the motion; when
   the base lets it and the node followed (if any) is in view or not
   placed, this frame's flames into the group. Always 1. */
int FireParticleEmitter_Tick(FireParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Particles *ps;
    s32 i;
    Particle *part;
    Vec4 delta, r;
    float invDt, speed, age, rx, ry, rz, m, t;
    s32 count, k, set, found, j;
    u8 mirrorX, mirrorY;

    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    invDt = 1.0f / dt;
    {
        Vec4 t_;
        VEC4_SET(&t_, pe->pos.x - pe->prevPos.x, pe->pos.y - pe->prevPos.y, pe->pos.z - pe->prevPos.z, 1.0f);
        delta = t_;
    }
    {
        Vec4 t_;
        VEC4_SET(&t_, delta.x * invDt, delta.y * invDt, delta.z * invDt, 1.0f);
        pe->velocity = t_;
    }
    if (!(!((pe->attach) == NULL || SoultreeNode_InView((pe->attach)) || (pe->attach)->placement == NULL))) {

        /* the faster, the older the flames start */
        speed = Vec4Length(&pe->velocity);
        age = speed / 650.0f;
        age = FMIN(1.0f, age);

        Fire_Count(self, 0.6f * (pe->emitRate * dt), &count);
        static FireCounter s_counter;

        m = FMAX(pe->minPerFrame, (float)count);
        FTOI_STORE(count, m);

        if (pe->emitMode == PE_MODE_ONE_SHOT && count > 0)
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; i < count; i++) {
            ps = pe->group;
            if (!(ps->count >= ps->capacity)) {
                s_counter.n++;
                rx = Rand01();
                ry = Rand01();
                rz = Rand01();
                {
                    Vec4 t_;
                    VEC4_SET(&t_, rx, ry, rz, 1.0f);
                    r = t_;
                }
                r.x = self->minRange.x + r.x * (self->maxRange.x - self->minRange.x);
                r.z = self->minRange.z + r.z * (self->maxRange.z - self->minRange.z);

                /* the frame set: by thirds of rz, or a forced one */
                set = 0;
                if (!(rz <= 0.33f))
                    set = 1;
                if (!(rz <= 0.66f))
                    set = 2;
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
                part->pos = pe->prevPos;
                part->pos.x = part->pos.x + r.x;
                part->pos.z = part->pos.z + r.z;
                part->width = pe->initialSize;
                part->height = pe->initialSize;
                part->owner = pe;
                part->life = pe->life - 0.125f * (pe->life * (float)(s_counter.n & 3));
                part->age = 0.5f * part->life * age;
                part->frame = (s32)((float)pe->firstFrame + (float)set * pe->framesPerSet);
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

/* 0x0019e7e0 (272 B) vtable slot 35: "General Info"'s fire keys, the
   base's (its Velocity y is the rise), then the frames from the group's
   set (without one, first 84 and last 64, as the original) */
int FireParticleEmitter_LoadConfig(FireParticleEmitter *self, ParameterBlock *pb)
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
            pe->lastFrame = 0x40;
            pe->firstFrame = 0x54;
            pe->frame = 0x54;
        }
        return 1;
    }
    return 0;
}

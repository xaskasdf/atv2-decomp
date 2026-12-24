/* SparkParticleEmitter.cpp - curated reconstruction of TU
 * "SparkParticleEmitter.cpp" (0x19d640-0x19dedf, no asserts):
 * SparkParticleEmitter (vtable 0x453d50 : ParticleEmitter, 0x260 B; see
 * curated/particle_emitter.h). DustParticleEmitter.cpp ends before it;
 * the FireParticleEmitter TU follows at 0x19dee0.
 *
 * Sparks fly from the emitter's position at emitRate a second (fewer as
 * the emitter's velocity drops below 5, when it is a moving one), each at
 * that velocity plus a random vector between minRange and maxRange, with
 * a random life and growth and, by chance, a mirrored texture. An emitter
 * idle for more than 0.25 s just follows its position.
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

/* the defaults without a config file (inlined twice) */
static inline void SparkParticleEmitter_Defaults(SparkParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;
    Vec4 hi, lo;

    pe->life = 325.0f;
    pe->growth = 0.0f;
    pe->emitRate = 2500.0f;
    pe->props = PEP_HAS_VELOCITY | PEP_GROWS;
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
}

/* 0x0019d640 (96 B) */
SparkParticleEmitter *SparkParticleEmitter_ctor(SparkParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = SparkParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minRange);   /* (vf0) */
    VU0_SET_DEFAULT(&self->maxRange);   /* (vf0) */
    self->base.prevPos = self->base.pos;
    self->base.accum = 0.0f;
    self->movingEmitter = 0;
    self->carry = 0.0f;
    return self;
}

/* 0x0019d6a0 (96 B) vtable slot 0 */
SparkParticleEmitter *SparkParticleEmitter_dtor(SparkParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SparkParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019d700 (368 B): Init, then the config "particle\<name>". Without a
   group, the defaults on frames 32..47; with a group but no name, the
   emitter releases itself (NULL). */
SparkParticleEmitter *SparkParticleEmitter_Setup(SparkParticleEmitter *self, Particles *group,
                                                 const char *name, SoultreeNode *attach,
                                                 const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x2f;
        pe->firstFrame = 0x20;
        pe->frame = 0x20;
        SparkParticleEmitter_Defaults(self);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            SparkParticleEmitter_Defaults(self);
    }
    return self;
}

/* 0x0019d870 (1392 B) vtable slot 12: when the base lets it, the emitter
   was idle no more than 0.25 s and the node followed (if any) is in view
   or not placed, this frame's sparks into the group. Always 1. */
int SparkParticleEmitter_Tick(SparkParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    float speed, n, acc, rx, ry, m;
    s32 count, i;
    u8 mirrorX, mirrorY;

    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if (!(pe->accum <= 0.25f)) {
        pe->prevPos = pe->pos;
        return 1;
    }
    if ((pe->attach) == NULL || SoultreeNode_InView((pe->attach)) || (pe->attach)->placement == NULL) {
        /* how many: emitRate a second, slower below speed 5 when moving */
        speed = Vec4Length(&pe->velocity);
        n = pe->emitRate * dt;
        if (speed < 5.0f && self->movingEmitter != 0) {
            if (speed < 0.5f)
                n = 0.0f;
            else
                n = n * (speed / 5.0f);
        }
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
        m = FMAX(pe->minPerFrame, (float)count);
        FTOI_STORE(count, m);

        if (pe->emitMode == PE_MODE_ONE_SHOT && count > 0)
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; i < count; i++) {
            Particles *ps;
            Particle *part;
            Vec4 r;

            rx = 4.656613e-10f * (float)rand();
            ry = 4.656613e-10f * (float)rand();
            {
                Vec4 t_;
                VEC4_SET(&t_, rx, ry, 4.656613e-10f * (float)rand(), 1.0f);
                r = t_;
            }
            r.x = self->minRange.x + r.x * (self->maxRange.x - self->minRange.x);
            r.y = self->minRange.y + r.y * (self->maxRange.y - self->minRange.y);
            r.z = self->minRange.z + r.z * (self->maxRange.z - self->minRange.z);

            ps = pe->group;
            if (ps->count != ps->capacity) {
            part = ps->particles[ps->count];
            part->age = 0.0f;
            part->pos = pe->pos;
            part->frame = pe->frame;
            part->growth = pe->growth * (4.656613e-10f * (float)rand());
            if (part->growth == 0.0f)
                part->props &= ~PEP_GROWS;  /* as the original: before props is set below */
            part->width = pe->initialSize;
            part->owner = pe;
            part->height = pe->initialSize;
            part->life = pe->life * (4.656613e-10f * (float)rand());
            part->invLife = 1.0f / part->life;
            {
                Vec4 t_;
                VEC4_SET(&t_, pe->velocity.x + r.x, pe->velocity.y + r.y, pe->velocity.z + r.z, 1.0f);
                part->vel = t_;
            }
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
            pe->group->count++;
            } else {
                pe->size = pe->initialSize;
                pe->accum = 0.0f;
                return 1;
            }

            pe->frame++;
            if (pe->frame > pe->lastFrame)
                pe->frame = pe->firstFrame;
        }
    }
    pe->size = pe->initialSize;
    pe->accum = 0.0f;
    return 1;
}

/* 0x0019dde0 (256 B) vtable slot 35: "General Info"'s spark keys, the
   base's, then the frames from the group's set (32..47 without one) */
int SparkParticleEmitter_LoadConfig(SparkParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    if (pb != NULL) {
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetInt(pb, "MovingEmitter", 1, &self->movingEmitter);
        ParameterBlock_GetVector(pb, "MinRange", &g_particleOrigin.x, &self->minRange.x);
        ParameterBlock_GetVector(pb, "MaxRange", &g_particleOrigin.x, &self->maxRange.x);
        ParticleEmitter_LoadConfig(pe, pb);
        set = Particles_FrameSet(pe->group, pe->particleGroup);
        if (set != NULL) {
            pe->lastFrame = set->last;
            pe->frame = pe->firstFrame = set->first;
        } else {
            pe->lastFrame = 0x2f;
            pe->firstFrame = 0x20;
            pe->frame = 0x20;
        }
        return 1;
    }
    return 0;
}

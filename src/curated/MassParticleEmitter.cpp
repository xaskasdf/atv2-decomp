/* MassParticleEmitter.cpp - curated reconstruction of TU
 * "MassParticleEmitter.cpp" (0x19b7d0-0x19bfdf, no asserts):
 * MassParticleEmitter (vtable 0x453f30 : ParticleEmitter, 0x840 B; see
 * curated/particle_emitter.h). ParticleEmitter.cpp ends before it; the
 * SmokeParticleEmitter TU follows at 0x19bfe0.
 *
 * Each frame it is on, it emits emitRate particles a second (at least
 * minPerFrame) spread along the path the emitter moved, each as if born
 * at its point of the path and flown since: at emitVelocity (scaled by
 * a jitter table) plus the system's gravity for its age. The sizes come
 * from a random table. Used by the quad's dirt, spray and dust emitters.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vec4_make.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern float sqrtf(float x);                                                    /* sqrt.s */

/* 0x0019b7d0 (432 B) */
MassParticleEmitter *MassParticleEmitter_ctor(MassParticleEmitter *volatile self, int active)
{
    s32 i;
    Vec4 *p;

    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = MassParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->emitVelocity);   /* (vf0) */
    p = self->jitter;
    do {
        VU0_SET_DEFAULT(p);   /* (vf0) */
        p++;
    } while (p < self->jitter + 0x20);
    self->sizeIndex = 0;
    self->jitterIndex = 0;
    self->carry = 0.0f;
    for (i = 0; i < 0x100; i++)
        self->sizes[i] = 0.25f * (4.656613e-10f * (float)rand());
    for (i = 0; i < 0x20; i++) {
        self->jitter[i].x = 0.5f + 4.656613e-10f * (float)rand();
        self->jitter[i].y = 0.5f + 4.656613e-10f * (float)rand();
        self->jitter[i].z = 0.5f + 4.656613e-10f * (float)rand();
    }
    return self;
}

/* 0x0019b980 (96 B) vtable slot 0 */
MassParticleEmitter *MassParticleEmitter_dtor(MassParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = MassParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* p's x, y and z moved by d (inlined) */
static inline void MassVec4AddTo(Vec4 &p, const Vec4 &d)
{
    p.x = p.x + d.x;
    p.y = p.y + d.y;
    p.z = p.z + d.z;
}

/* 0x0019b9e0 (1400 B) vtable slot 12: when the base lets it and the node
   followed (if any) is in view or not placed, this frame's particles into
   the group. Always 1. */
int MassParticleEmitter_Tick(MassParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    SoultreeNode *attach;
    Particles *ps;
    Vec4 delta, step, vstep, gstep, p;
    float dist, n, inv, left;
    s32 i;

    if (!BIT_OF(pe->flags, 0, 2))
        self->carry = 0.0f;
    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if (!(!(pe->attach == NULL || SoultreeNode_InView(pe->attach) || pe->attach->placement == NULL))) {

        /* the path moved */
        delta = Vec4Diff(pe->pos, pe->prevPos);
        dist = Vec4Length(&delta);    /* (unused) */
        (void)dist;

        /* how many: the time owed from the last frame counts */
        dt = dt + self->carry;
        n = pe->emitRate * dt;
        n = FMAX(pe->minPerFrame, n);
        inv = 1.0f / n;
        self->carry = dt - n / pe->emitRate;

        /* per particle: along the path, the flight at emitVelocity and the
           gravity, each over its share of the frame */
        step = Vec4Scaled(delta, inv);
        vstep = Vec4Scaled(Vec4Scaled(self->emitVelocity, dt), inv);
        gstep = Vec4Scaled(Vec4Scaled(pe->group->gravity, dt), inv);
        pe->size = pe->initialSize;

        /* the first particle left prevPos a whole frame ago */
        p = Vec4Sum(pe->prevPos, Vec4Scaled(vstep, n));

        if (pe->emitMode == PE_MODE_ONE_SHOT && !(n < 1.0f))
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; (float)i < n; i++) {
            ps = pe->group;
            if (ps->count < ps->capacity) {
                Particle *part;

                part = ps->particles[ps->count];
                part->age = pe->ageAtBirth;
                left = n - (float)i;
                part->pos = p;
                part->frame = pe->frame;
                part->height = part->width = self->sizes[self->sizeIndex];
                part->owner = pe;
                part->life = pe->life;
                part->invLife = 1.0f / part->life;
                part->vel = Vec4Sum(self->emitVelocity, Vec4Scaled(gstep, left));
                part->vel.x = part->vel.x * self->jitter[self->jitterIndex].x;
                part->vel.y = part->vel.y * self->jitter[self->jitterIndex].y;
                part->vel.z = part->vel.z * self->jitter[self->jitterIndex].z;
                part->props = pe->props;
                part->growth = 2.0f * self->sizes[self->sizeIndex];
                if (part->growth == 0.0f)
                    part->props &= ~0x8;
                pe->group->count++;

                /* the next one: a step along the path, a step's less flight */
                MassVec4AddTo(p, Vec4Diff(step, vstep));
            } else
                return 1;

            pe->frame++;
            if (pe->frame >= pe->lastFrame)
                pe->frame = pe->firstFrame;
            self->jitterIndex++;
            if (self->jitterIndex > 0x20)    /* as the original: jitter[0x20] is used, and reads
                                               sizeIndex, jitterIndex and sizes[0..1] */
                self->jitterIndex = 0;
            self->sizeIndex++;
            if (self->sizeIndex >= 0x100)
                self->sizeIndex = 0;
        }
    }
    return 1;
}

/* 0x0019bf60 (8 B) vtable slot 31: no time owed */
void MassParticleEmitter_Stop(MassParticleEmitter *self)
{
    self->carry = 0.0f;
    ParticleEmitter_Stop(&self->base);
}

/* 0x0019bf70 (112 B): src's tables and state, then the base's Copy (not a
   vtable slot; the subclasses' copies call it) */
void MassParticleEmitter_Copy(MassParticleEmitter *self, const MassParticleEmitter *src,
                              s32 withPos)
{
    s32 i;

    self->emitVelocity = src->emitVelocity;
    for (i = 0; i < 0x100; i++) {
        if (i < 0x20)
            self->jitter[i] = src->jitter[i];
        self->sizes[i] = src->sizes[i];
    }
    self->sizeIndex = src->sizeIndex;
    self->jitterIndex = src->jitterIndex;
    self->carry = src->carry;
    ParticleEmitter_Copy(&self->base, &src->base, withPos);
}

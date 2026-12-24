/* DustParticleEmitter.cpp - curated reconstruction of TU
 * "DustParticleEmitter.cpp" (0x19ce10-0x19d63f, no asserts):
 * DustParticleEmitter (vtable 0x453df0 : ParticleEmitter, 0x230 B; see
 * curated/particle_emitter.h). SmokeParticleEmitter.cpp ends before it;
 * the SparkParticleEmitter TU follows at 0x19d640.
 *
 * A dust trail: once the emitter moves 0.25 or more in a frame, the
 * particles' size follows the speed (scaled by sizeScale), their life the
 * size and the distance, and their count the distance squared over the
 * size (at most 4 a frame, a fraction carried). They are laid one step
 * apart from the last position on, with the emitter's velocity.
 *
 * Checked against the disassembly.
 */
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vu0.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern float sqrtf(float x);                                                    /* sqrt.s */

/* the trail's tuning (initialized data) */
static float s_maxSize = 6.0f;                  /* 0x00404fb0 the particles' largest size */
static float s_minMove = 0.25f;                 /* 0x00404fb8 less a frame emits nothing */
static float s_sizeSpacing = 1.0f;              /* 0x00404fc0 the spacing per size unit */
static float s_ageAtBirth = 0.25f;              /* 0x00404fc8 of the life */
static float s_growth = 2.0f;                   /* 0x00404fd0 of the size, a second */
static float s_rate = 0.05f;                    /* 0x00404fd8 particles per spacing */
static float s_lifeStep = 0.125f;               /* 0x00404fe0 of the life per counter step */

/* bumped per particle: its low bits shorten the lives in turn */
/* the emission counter: a function static built by its constructor, so
   guarded */
struct DustCounter {
    s32 n;
    DustCounter() { n = 0; }
};

/* without a config: long lived, growing dust on frames 16..31 */
#define DUST_DEFAULT_PROPS      (PEP_HAS_VELOCITY | PEP_GROWS | PEP_FADE_NON_LINEAR)

/* the defaults without a config file (inlined twice) */
static inline void DustParticleEmitter_Defaults(ParticleEmitter *pe)
{
    pe->life = 8000.0f;
    pe->ageAtBirth = 1000.0f;
    pe->initialSize = 1.0f;
    pe->growth = 6.0f;
    pe->emitRate = 10.0f;
    pe->props |= DUST_DEFAULT_PROPS;
}

/* 0x0019ce10 (64 B) */
DustParticleEmitter *DustParticleEmitter_ctor(DustParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = DustParticleEmitter_vtable;
    self->sizeScale = 0.0f;
    self->carry = 0.0f;
    return self;
}

/* 0x0019ce50 (96 B) vtable slot 0 */
DustParticleEmitter *DustParticleEmitter_dtor(DustParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = DustParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019ceb0 (288 B): Init, then the config "particle\<name>". Without a
   group, the defaults; with a group but no name, the emitter releases
   itself (NULL). */
DustParticleEmitter *DustParticleEmitter_Setup(DustParticleEmitter *self, Particles *group,
                                               const char *name, SoultreeNode *attach,
                                               const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x1f;
        pe->firstFrame = 0x10;
        pe->frame = 0x10;
        DustParticleEmitter_Defaults(pe);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            DustParticleEmitter_Defaults(pe);
    }
    return self;
}

/* 0x0019cfd0 (80 B): SetPosition, and the size scale */
void DustParticleEmitter_SetPositionScale(DustParticleEmitter *self, float sizeScale,
                                          const Vec4 *p)
{
    Vec4 v;

    VEC4_COPY_SQD(&v, p);

    ParticleEmitter_SetPosition(&self->base, &v);
    self->sizeScale = sizeScale;
}

/* 0x0019d020 (1440 B) vtable slot 12: when the base lets it, the node
   followed (if any) is in view or not placed, and the emitter moved far
   enough, this frame's dust into the group. Always 1. */
int DustParticleEmitter_Tick(DustParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Particles *ps;
    Particle *part;
    Vec4 delta, step, p;
    float dist, speed, life, n, inv, dsize, psize, acc, m;
    s32 count, i;

    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if ((pe->attach) == NULL || SoultreeNode_InView((pe->attach)) || (pe->attach)->placement == NULL) {
        {
            Vec4 t_;
            VEC4_SET(&t_, pe->pos.x - pe->prevPos.x, pe->pos.y - pe->prevPos.y, pe->pos.z - pe->prevPos.z, 1.0f);
            delta = t_;
        }
        dist = Vec4Length(&delta);
        speed = dist / dt;
        if (dist < s_minMove)
            return 1;

        /* the size from the speed, 0.1 to s_maxSize */
        if (self->sizeScale == 0.0f)
            pe->initialSize = 0.013333f * speed;
        else
            pe->initialSize = 0.013333f * self->sizeScale * speed;
        if (pe->initialSize < 0.1f)
            pe->initialSize = 0.1f;
        if (!(pe->initialSize <= s_maxSize))
            pe->initialSize = s_maxSize;

        /* the life from the size and the distance: at least 500, at most the
           config's (unless the move is short) */
        life = pe->initialSize * pe->life;
        life *= dist / 0.5f;
        if (life < 500.0f)
            life = 500.0f;
        else if (!(life <= pe->life) && !(dist <= 0.5f * s_minMove))
            life = pe->life;

        /* how many: the distance squared over the sizes' spacing */
        n = (dist * dist) / (s_sizeSpacing * (pe->initialSize + pe->size));
        n = FMAX(n, 0.05f);
        n = n * s_rate;
        inv = 1.0f / n;
        dsize = pe->initialSize - pe->size;
        pe->size = pe->initialSize;
        {
            Vec4 t_;
            VEC4_SET(&t_, inv * delta.x, inv * delta.y, inv * delta.z, 1.0f);
            step = t_;
        }
        dsize = inv * dsize;
        {
            Vec4 t_;
            VEC4_SET(&t_, pe->prevPos.x + step.x, pe->prevPos.y + step.y, pe->prevPos.z + step.z, 1.0f);
            p = t_;
        }
        psize = pe->initialSize + dsize;

        static DustCounter s_counter;

        if (!(n <= 1.0f)) {
            FTOI_STORE(count, n);
            self->carry = 0.0f;
        } else {
            acc = self->carry + n;
            self->carry = acc;
            if (!(acc <= 1.0f)) {
                FTOI_STORE(count, acc);
                self->carry = 0.0f;
            } else {
                count = 0;
            }
        }
        count = (count < 4) ? count : 4;
        m = FMAX(pe->minPerFrame, (float)count);
        FTOI_STORE(count, m);

        if (pe->emitMode == PE_MODE_ONE_SHOT && count > 0)
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; i < count; i++) {
            ps = pe->group;
            if (!(ps->count >= ps->capacity)) {
            s_counter.n++;
            part = pe->group->particles[pe->group->count];
            part->age = life * s_ageAtBirth;
            part->pos = p;
            part->frame = pe->frame;
            part->height = psize;
            part->owner = pe;
            part->width = psize;
            part->life = life - s_lifeStep * (life * (float)((s_counter.n & 3) + 2));
            part->invLife = 1.0f / part->life;
            part->props = pe->props;
            part->growth = psize * s_growth;
            if (part->growth == 0.0f)
                part->props &= ~PEP_GROWS;
            psize = psize + dsize;
            part->vel = pe->velocity;
            pe->group->count++;
            p.x = p.x + step.x;
            p.y = p.y + step.y;
            p.z = p.z + step.z;
            } else
                return 1;
            pe->frame++;
            if (pe->frame >= pe->lastFrame)
                pe->frame = pe->firstFrame;
        }
    }
    return 1;
}

/* 0x0019d5c0 (128 B) vtable slot 35: the base's, then the frames from the
   group's set (16..31 without one) */
int DustParticleEmitter_LoadConfig(DustParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    ParticleEmitter_LoadConfig(pe, pb);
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

/* FireworkParticleEmitter.cpp - curated reconstruction of TU
 * "FireworkParticleEmitter.cpp" (0x19f360-0x1a0c4f, no asserts):
 * FireworkParticleEmitter (vtable 0x453b70 : ParticleEmitter, 0x270 B;
 * see curated/particle_emitter.h). ExplosionParticleEmitter.cpp ends
 * before it.
 *
 * Each rocket leaves the emitter (where it was a frame ago) at its
 * velocity plus a random vector of the range, and is drawn as a stream of
 * segments along its flight: from MinStreamLength to MaxStreamLength of
 * them (fewer below speed 20 for a moving emitter), each separation x
 * size further on, from TailThickness to HeadThickness particles thick
 * (one more at a superbright head), the tail ones shorter lived. Its
 * velocity bends back by the segment's share along the way. The rockets
 * go to the group's particles, or to its VU particles when both the game
 * and the config ask for them.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"                 /* g_renderer, CAM_F32, Mem_*, strcpy, strcat */
#include "curated/vec4_make.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

/* initialized data */
static s32   s_useGpuParticles = 1;             /* 0x00404fa8 the game's switch for the VU path */
static float s_vuGravity = -32.0f;              /* 0x00404fe8 */
static s32   s_vuBatch = 20;                    /* 0x00404ff0 more VU particles than this: drawn now */

/* the defaults without a config file (inlined twice) */
static inline void FireworkParticleEmitter_Defaults(FireworkParticleEmitter *self)
{
    ParticleEmitter *pe = &self->base;
    Vec4 hi, lo;

    pe->life = 5000.0f;
    pe->growth = 0.0f;
    pe->emitRate = 500.0f;
    pe->props = PEP_ADDITIVE | PEP_HAS_VELOCITY | PEP_GLOWS;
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

/* the number of segments, rounded (inlined twice) */
static inline void FireworkParticleEmitter_StreamLength(FireworkParticleEmitter *self, float speedK, s32 *len)
{
    if (!(self->movingEmitter == 0))
        FTOI_STORE_S(*len, 0.5f + (1.0f + speedK * ((self->minStreamLength - 1.0f) +
                                             (self->maxStreamLength - self->minStreamLength) *
                                             (4.656613e-10f * (float)rand()))));
    else
        FTOI_STORE_S(*len, 0.5f + (self->minStreamLength + (self->maxStreamLength - self->minStreamLength) *
                                                 (4.656613e-10f * (float)rand())));
}

/* v += d (x, y, z), d a temporary (inlined) */
static inline void Firework_AddTo(Vec4 *v, const Vec4 &d)
{
    v->x = v->x + d.x;
    v->y = v->y + d.y;
    v->z = v->z + d.z;
}

/* the roots one and more inlines deeper: their result slots after the clamps' (the depth order) */
static inline float FW_RSqrt1(float d)
{
    float one = 1.0f;

    return RSQRTF(one, d);
}

static inline float FW_Sqrt1(float x)
{
    return SQRTF(x);
}

static inline float FW_Sqrt2(float x)
{
    return FW_Sqrt1(x);
}

static inline float FW_Sqrt3(float x)
{
    return FW_Sqrt2(x);
}

/* the stream's step along the flight, size x separation long; the origin
   vector when it does not move (inlined twice) */
static inline void FireworkParticleEmitter_StreamStep(FireworkParticleEmitter *self, Vec4 *dir,
                                               const Particle *head)
{
    float d, k;

    *dir = head->vel;
    d = dir->x * dir->x + dir->y * dir->y + dir->z * dir->z;
    if (d == 0.0f) {
        *dir = g_particleOrigin;
    } else {
        k = FW_RSqrt1(d);                                /* rsqrt.s */
        dir->x = dir->x * k;
        dir->y = dir->y * k;
        dir->z = dir->z * k;
    }
    k = self->separation * head->width;
    dir->x = dir->x * k;
    dir->y = dir->y * k;
    dir->z = dir->z * k;
}

/* the segments' particles per segment j of len (inlined twice) */
static inline void FireworkParticleEmitter_Thickness(FireworkParticleEmitter *self, s32 j, const s32 &len,
                                             float invLen, s32 *n)
{
    FTOI_STORE_S(*n, 0.5f + (self->tailThickness +
                          invLen * ((float)j * (self->headThickness - self->tailThickness))));
    if (j == len - 1 && self->superbrightHead != 0)
        (*n)++;
}

/* on to the next segment: a step further, the velocity bent back by the
   step for the segment's share t (inlined twice) */
static inline void FireworkParticleEmitter_NextSegment(Particle *head, const Vec4 *dir, float t, float rest)
{
    head->vel.x = head->vel.x - dir->x * (t * t);
    head->vel.y = head->vel.y - rest * dir->y;
    head->vel.z = head->vel.z - dir->z * (t * t);
    head->vel.y = head->vel.y - dir->y * t;
    head->pos.x = head->pos.x + dir->x;
    head->pos.y = head->pos.y + dir->y;
    head->pos.z = head->pos.z + dir->z;
}

/* half of them mirrored, about each axis the emitter allows (inlined
   twice) */
static inline void FireworkParticleEmitter_Mirror(ParticleEmitter *pe, u32 *props, s32 mirrorX,
                                           s32 mirrorY)
{
    if (mirrorX && pe->mirrorX != 0)
        *props |= PEP_MIRROR_X;
    else
        *props &= ~PEP_MIRROR_X;
    if (mirrorY && pe->mirrorY != 0)
        *props |= PEP_MIRROR_Y;
    else
        *props &= ~PEP_MIRROR_Y;
}

/* 0x0019f360 (96 B) */
FireworkParticleEmitter *FireworkParticleEmitter_ctor(FireworkParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = FireworkParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minRange);   /* (vf0) */
    VU0_SET_DEFAULT(&self->maxRange);   /* (vf0) */
    self->base.prevPos = self->base.pos;
    self->base.accum = 0.0f;
    self->useGpuParticles = 0;
    return self;
}

/* 0x0019f3c0 (96 B) vtable slot 0 */
FireworkParticleEmitter *FireworkParticleEmitter_dtor(FireworkParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = FireworkParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0019f420 (352 B): Init, then the config "particle\<name>". Without a
   group, the defaults on frame 104; with a group but no name, the
   emitter releases itself (NULL). */
FireworkParticleEmitter *FireworkParticleEmitter_Setup(FireworkParticleEmitter *self,
                                                       Particles *group, const char *name,
                                                       SoultreeNode *attach, const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x68;
        pe->firstFrame = 0x68;
        pe->frame = 0x68;
        FireworkParticleEmitter_Defaults(self);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            FireworkParticleEmitter_Defaults(self);
    }
    return self;
}

/* a random in 0 .. 1 (inlined: its result an inline object, as FogParticleEmitter.cpp's) */
static inline float Firework_Rand01(void)
{
    return 4.656613e-10f * (float)rand();
}

/* the look's colour */
static inline void ParticleVU_SetColor(ParticleVUPhysics *vu, float r, float g, float b)
{
    vu->color = Vec4Make(r, g, b, 1.0f);
}

static inline float DP_FMax(float a, float b)
{
    return FMAX(a, b);
}/* a roll in the upper half */
static inline u8 Firework_Over(float x)
{
    return x > 0.5f;
}



/* 0x0019f580 (2988 B): Tick's VU path. Activates the group's VU particles
   on the first frame, sets their look (faded with the fog by the camera's
   distance), streams this frame's rockets into them and draws them now
   when there are many. Always 1. */
int FireworkParticleEmitter_TickVu(FireworkParticleEmitter *self, float dt)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497ba8, guarded */
    ParticleEmitter *pe = &self->base;
    ParticleVUPhysics *vu;
    VUParticle *vp;
    Camera *cam;
    Vec4 toCam, r;
    Particle head;
    Vec4 dir;
    float n, speedK, speed, dist, fog, k, flen, invLen, rest, t, rx, ry;
    s32 i, j, m, len, thick, mirrorBits;

    (void)s_unused;
    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if (!(pe->accum <= 0.25f)) {
        pe->prevPos = pe->pos;
        return 1;
    }
    if ((pe->attach) == NULL || SoultreeNode_InView((pe->attach)) || (pe->attach)->placement == NULL) {
        n = pe->emitRate * dt;
        speedK = 1.0f;
        vu = pe->group->vu;
        if (vu == NULL)
            return 1;
        if (vu->active == 0) {
            ParticleVUPhysics_Activate(vu, pe->group->texture, 400, 12, 100);
            return 1;
        }

        /* the look */
        {
            float s = 50.0f;

            ParticleVUPhysics_SetScale(vu, s, 60.0f, s);
        }
        ParticleVUPhysics_SetAlpha(vu, pe->minAlpha, pe->maxAlpha);
        ParticleVU_SetColor(vu, pe->color.x, pe->color.y, pe->color.z);
        vu->deferRender = 1;
        vu->field_b0 = 0;
        vu->field_b4 = 500.0f;
        vu->groundLevel = pe->groundLevel - 5.0f;
        vu->gravity = s_vuGravity;
        cam = g_renderer->camera;
        if (cam != NULL) {
            {
                toCam = Vec4Diff(*(const Vec4 *)((const u8 *)cam + 0x180), pe->pos);

                dist = FW_Sqrt3(toCam.x * toCam.x + toCam.y * toCam.y + toCam.z * toCam.z);
            }
            k = g_renderer->vuConstW * (dist - g_renderer->vuConstZ);
            k = FMAX(0.0f, FMIN(255.0f, k));
            k = 0.0039f * k;
            ParticleVUPhysics_SetAlpha(vu, pe->minAlpha * k, pe->maxAlpha * k);
        }

        if (self->movingEmitter != 0) {
            speed = FW_Sqrt3(pe->velocity.x * pe->velocity.x + pe->velocity.y * pe->velocity.y +
                          pe->velocity.z * pe->velocity.z);
            static float s_fullSpeed = 20.0f;               /* 0x00497bb0, guarded */

            if (speed < s_fullSpeed)
                speedK = speed / s_fullSpeed;
        }
        float nc = FMAX(pe->minPerFrame, n);
        if (pe->emitMode == PE_MODE_ONE_SHOT && !(nc < 1.0f))
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; (float)i < nc; i++) {
            {
                float rollX = Firework_Rand01();
                ry = Firework_Rand01();
                r = Vec4Make(rollX, ry, Firework_Rand01(), 1.0f);

                /* the rocket: where the emitter was, at its velocity plus r */
                VU0_SET_DEFAULT(&head.pos);   /* (vf0) */
                VU0_SET_DEFAULT(&head.vel);   /* (vf0: constructed, not copied) */
                head.age = 0.0f;
                head.frame = pe->frame;
                head.width = pe->initialSize;
                head.height = pe->initialSize;
                r.x = self->minRange.x + r.x * (self->maxRange.x - self->minRange.x);
                r.y = self->minRange.y + r.y * (self->maxRange.y - self->minRange.y);
                r.z = self->minRange.z + r.z * (self->maxRange.z - self->minRange.z);
                head.life = pe->life * Firework_Rand01();
                head.vel = Vec4Sum(pe->velocity, r);
                head.pos = Vec4Diff(pe->pos, Vec4Scaled(pe->velocity, dt));
                head.growth = pe->growth * Firework_Rand01();
                head.invLife = 1.0f / head.life;
                head.props = pe->props;
                {
                    s32 mx = Firework_Over(rollX);
                    s32 my = Firework_Over(ry);

                    mirrorBits = (my << 1) | mx;
                    FireworkParticleEmitter_Mirror(pe, &head.props, mx, my);
                }
            }

            FireworkParticleEmitter_StreamStep(self, &dir, &head);
            FireworkParticleEmitter_StreamLength(self, speedK, &len);
            flen = (float)len;
            Firework_AddTo(&head.vel, Vec4Scaled(dir, flen));
            invLen = 1.0f / flen;

            for (j = 0; j < len; j++) {
                FireworkParticleEmitter_Thickness(self, j, len, invLen, &thick);
                t = DP_FMax(0.1f, (float)(j + 1) / (float)len);
                rest = 1.0f - t;
                for (m = 0; m < thick; m++) {
                    if (vu->count < vu->capacity) {
                        vp = &vu->particles[vu->count];
                        vp->age = head.age;
                        vp->pos = head.pos;
                        vp->growth = head.growth;
                        vp->size = head.width;
                        vp->life = head.life - rest * (self->tailLifeModifier * head.life);
                        vp->invLife = 1.0f / vp->life;
                        vp->vel = head.vel;
                        vp->mirror = mirrorBits;
                        vu->count++;
                    } else {
                        pe->size = pe->initialSize;
                        pe->accum = 0.0f;
                        return 1;
                    }
                }
                FireworkParticleEmitter_NextSegment(&head, &dir, t, rest);
            }

            pe->frame++;
            if (pe->frame > pe->lastFrame)
                pe->frame = pe->firstFrame;
        }

        /* the frame's cell of the texture: 8 a row from v = 0.51 */
        {
            s32 row = (pe->frame - pe->firstFrame) / 8;
            s32 col = (pe->frame - pe->firstFrame) % 8;
            float du = 0.125f;
            float dv = 0.0625f;

            vu->u0 = (float)col * du;
            vu->v0 = 0.51f + (float)row * dv;
            vu->u1 = vu->u0 + du;
            vu->v1 = vu->v0 + dv;
        }
        if (vu->count > s_vuBatch) {
            vu->deferRender = 0;
            ParticleVUPhysics_Render(vu, 0, vu->count, 2, 0);
            vu->deferRender = 1;
        }
    }
    pe->size = pe->initialSize;
    pe->accum = 0.0f;
    return 1;
}

/* 0x001a0130 (2368 B) vtable slot 12: the VU path when the game and the
   config ask for it; else, when the base lets it, the emitter was idle no
   more than 0.25 s and the node followed (if any) is in view or not
   placed, this frame's rockets into the group. Always 1 (or the VU
   path's). */
int FireworkParticleEmitter_Tick(FireworkParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Particles *ps;
    Particle *part;
    Vec4 r;
    Particle head;
    Vec4 dir;
    float n, speedK, speed, flen, invLen, rest, t, rx, ry;
    s32 i, j, m, len, thick;

    if (!(s_useGpuParticles == 0 || self->useGpuParticles == 0))
        return FireworkParticleEmitter_TickVu(self, dt);
    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    if (!(pe->accum <= 0.25f)) {
        pe->prevPos = pe->pos;
        return 1;
    }
    if ((pe->attach) == NULL || SoultreeNode_InView((pe->attach)) || (pe->attach)->placement == NULL) {
        n = pe->emitRate * dt;
        speedK = 1.0f;
        if (self->movingEmitter != 0) {

            speed = FW_Sqrt3(pe->velocity.x * pe->velocity.x + pe->velocity.y * pe->velocity.y +
                          pe->velocity.z * pe->velocity.z);
            static float s_fullSpeed = 20.0f;                       /* 0x00497bb8, guarded */
            if (speed < s_fullSpeed)
                speedK = speed / s_fullSpeed;
        }
        n = DP_FMax(pe->minPerFrame, n);
        if (pe->emitMode == PE_MODE_ONE_SHOT && !(n < 1.0f))
            BIT_OF(pe->flags, 0, 0) = 1;

        for (i = 0; (float)i < n; i++) {
            {
                float rollX = Firework_Rand01();
                ry = Firework_Rand01();
                r = Vec4Make(rollX, ry, Firework_Rand01(), 1.0f);
                r.x = self->minRange.x + r.x * (self->maxRange.x - self->minRange.x);
                r.y = self->minRange.y + r.y * (self->maxRange.y - self->minRange.y);
                r.z = self->minRange.z + r.z * (self->maxRange.z - self->minRange.z);

                /* the rocket: where the emitter was, at its velocity plus r */
                VU0_SET_DEFAULT(&head.pos);   /* (vf0) */
                VU0_SET_DEFAULT(&head.vel);   /* (vf0: constructed, not copied) */
                head.age = 0.0f;
                head.pos = Vec4Diff(pe->pos, Vec4Scaled(pe->velocity, dt));
                head.frame = pe->frame;
                head.growth = pe->growth * Firework_Rand01();
                head.width = pe->initialSize;
                head.height = pe->initialSize;
                head.life = pe->life * Firework_Rand01();
                head.invLife = 1.0f / head.life;
                head.vel = Vec4Sum(pe->velocity, r);
                head.props = pe->props;
                {
                    s32 mx = Firework_Over(rollX);
                    s32 my = Firework_Over(ry);

                    FireworkParticleEmitter_Mirror(pe, &head.props, mx, my);
                }
            }

            FireworkParticleEmitter_StreamStep(self, &dir, &head);
            FireworkParticleEmitter_StreamLength(self, speedK, &len);
            flen = (float)len;
            Firework_AddTo(&head.vel, Vec4Scaled(dir, flen));
            invLen = 1.0f / flen;

            for (j = 0; j < len; j++) {
                FireworkParticleEmitter_Thickness(self, j, len, invLen, &thick);
                t = DP_FMax(0.1f, (float)(j + 1) / (float)len);
                rest = 1.0f - t;
                for (m = 0; m < thick; m++) {
                    ps = pe->group;
                    if (ps->count != ps->capacity) {
                        part = ps->particles[ps->count];
                        part->age = head.age;
                        part->pos = head.pos;
                        part->frame = head.frame;
                        part->growth = head.growth;
                        if (part->growth == 0.0f)
                            part->props &= ~PEP_GROWS;  /* as the original: before props is set below */
                        part->width = head.width;
                        part->owner = pe;
                        part->height = head.height;
                        part->life = head.life - rest * (self->tailLifeModifier * head.life);
                        part->invLife = 1.0f / part->life;
                        part->vel = head.vel;
                        part->props = head.props;
                        pe->group->count++;
                    } else {
                        pe->size = pe->initialSize;
                        pe->accum = 0.0f;
                        return 1;
                    }
                }
                FireworkParticleEmitter_NextSegment(&head, &dir, t, rest);
            }

            pe->frame++;
            if (pe->frame > pe->lastFrame)
                pe->frame = pe->firstFrame;
        }
    }
    pe->size = pe->initialSize;
    pe->accum = 0.0f;
    return 1;
    return FireworkParticleEmitter_TickVu(self, dt);
}

/* 0x001a0a70 (480 B) vtable slot 35: "General Info"'s firework keys, the
   base's, then the frames from the group's set (32..47 without one) */
int FireworkParticleEmitter_LoadConfig(FireworkParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    if (pb != NULL) {
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetFloat(pb, "MinStreamLength", 3.0f, &self->minStreamLength);
        ParameterBlock_GetFloat(pb, "MaxStreamLength", 5.0f, &self->maxStreamLength);
        ParameterBlock_GetFloat(pb, "TailThickness", 1.0f, &self->tailThickness);
        ParameterBlock_GetFloat(pb, "HeadThickness", 2.0f, &self->headThickness);
        ParameterBlock_GetFloat(pb, "ParticleSeparationFactor", 1.5f, &self->separation);
        ParameterBlock_GetFloat(pb, "TailLifeModifier", 0.6f, &self->tailLifeModifier);
        ParameterBlock_GetInt(pb, "SuperbrightHead", 1, &self->superbrightHead);
        ParameterBlock_GetVector(pb, "MinRange", &g_particleOrigin.x, &self->minRange.x);
        ParameterBlock_GetVector(pb, "MaxRange", &g_particleOrigin.x, &self->maxRange.x);
        ParameterBlock_GetInt(pb, "MovingEmitter", 0, &self->movingEmitter);
        ParameterBlock_GetInt(pb, "UseGpuParticles", 0, &self->useGpuParticles);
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

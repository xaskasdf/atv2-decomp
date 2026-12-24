/* QuadzillaParticleManager.cpp - curated reconstruction of the TU at
 * 0x1d9320-0x1dc90f (no asserts; named for its first class): the quad's
 * particle system and its emitters (see curated/quad_particles.h) -
 * QuadzillaParticleManager, the rear tires' dust, the wheels' dirt chunks
 * and spray, the exhaust smoke, and the water spray and splash drawn by
 * the group's VU particles. ArcadeTireModel.cpp ends before it;
 * QuadVehicle.cpp follows at 0x1dc910. (This file replaces the legacy
 * QuadRearTireDustParticleEmitter.cpp and QuadDirtChunkParticleEmitter.cpp
 * stubs, whose entries are all here.)
 *
 * The dust: per frame up to 4 particles along the path moved, bigger and
 * longer lived the faster, swaying side to side along dir. The dirt: Mass
 * emitters, their frame sets by the surface touched. The smoke: puffs for
 * a quarter second after each Puff, their sizes stepping along the path.
 * The water spray: a fan of 90 / ringStep particles a frame from a ring
 * of 120 directions, its middle against dir; the splash: a ring of 1024
 * random directions, emitRate particles a frame fading out over 0.2 s.
 * Both water emitters take the scene's light as their colour.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/quad_particles.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_audio.h"                  /* SEED_RANDOM_ONCE, rand */
#include "curated/light.h"                      /* LightManager_FindByType */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

extern int   Particles_Render3D(Particles *self);                               /* 0x001457b0 (vtable slot 16) */
extern float PolyCos(float x);                                                  /* 0x001ab0e0 */
extern float PolySin(float x);                                                  /* 0x001ab180 */
extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */
extern float fabsf(float x);                                                    /* abs.s */
extern float g_dat_004083a8;                    /* 2: the dust's sway speed */
extern float g_dat_004083b0;                    /* pi / 2: the dust's sway rate */
extern float g_dat_004083b8;                    /* 0.5: the sun's part of the water's colour */

#define QPM_VTABLE              (QuadzillaParticleManager_vtable)
#define DUST_VTABLE             (QuadRearTireDustParticleEmitter_vtable)
#define DIRT_CHUNK_VTABLE       (QuadDirtChunkParticleEmitter_vtable)
#define DIRT_SPRAY_VTABLE       (QuadDirtSprayParticleEmitter_vtable)
#define SMOKE_VTABLE            (QuadSmokeParticleEmitter_vtable)
#define WATER_SPRAY_VTABLE      (QuadWaterSprayParticleEmitter_vtable)
#define WATER_SPLASH_VTABLE     (QuadWaterSplashParticleEmitter_vtable)

#define PI                      3.1415927f
#define TWO_PI                  6.2831855f
#define GRAVITY                 32.2f   /* ft/s/s */
#define PEP_40                  0x0040  /* the dirt chunks' (not a config property) */

/* the frame sets (Particles.frameSets) the emitters start from; the
   dust's, chunks' and spray's add the surface (1 .. 7) */
#define FS_DUST                 0
#define FS_SMOKE                9
#define FS_DIRT_SPRAY           10
#define FS_DIRT_CHUNK           18

/* the vector header's origin and Z axis (static initializer 0x0044ea10;
   its X and Y axes, 0x004a2630 and 0x004a2640, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2620 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2630 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a2640 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a2650 */

/* the water emitters' tables, filled by the first ctor */
static s32   s_ringInit;                                /* 0x004a2660 */
static V4    s_ring[120];                               /* 0x004a2670 the spray's: about y, 0.9 .. 1 long */
static Vec4  s_cells[16];                               /* 0x004a2df0 the texture's 4 x 4 cells (u0, v0, u1, v1) */
static s32   s_cellsInit;                               /* 0x004a2ef0 */
static s32   s_splashRingInit;                          /* 0x004a2ef8 */
static V4    s_splashRing[1024];                        /* 0x004a2f00 the splash's: random about y */
static s32   s_randInit;                                /* 0x004a6f00 */
float        g_quadRandom[16];                          /* 0x004a6f10 0 .. 1 (AnimatedQuadVehicle.cpp
                                                           reads it too) */

/* a Vec4 member's default, (0, 0, 0, 1) from vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a . b (VU0) (inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* the frame set base + surface (1 .. 7), else base (a switch, inlined) */
static inline ParticleFrameSet *SurfaceFrameSet(ParticleEmitter *pe, s32 base, s32 surface)
{
    switch (surface) {
    case 1:
        return Particles_FrameSet(pe->group, base + 1);
    case 2:
        return Particles_FrameSet(pe->group, base + 2);
    case 3:
        return Particles_FrameSet(pe->group, base + 3);
    case 4:
        return Particles_FrameSet(pe->group, base + 4);
    case 5:
        return Particles_FrameSet(pe->group, base + 5);
    case 6:
        return Particles_FrameSet(pe->group, base + 6);
    case 7:
        return Particles_FrameSet(pe->group, base + 7);
    default:
        return Particles_FrameSet(pe->group, base);
    }
}

/* the scene's light into color: the ambient light's (type 4) plus the
   sun's (type 2) times g_dat_004083b8; unchanged without an ambient light
   (inlined) */
static inline void SceneLightColor(Vec4 *color)
{
    LightEmitter *amb, *sun;
    float b, g, r;
    Vec4 t;

    amb = LightManager_FindByType(g_lightManager, LIGHT_TYPE_AMBIENT);
    if (amb == NULL)
        return;
    r = amb->desc.ambient[0];
    g = amb->desc.ambient[1];
    b = amb->desc.ambient[2];
    sun = LightManager_FindByType(g_lightManager, LIGHT_TYPE_DIRECTIONAL);
    if (sun != NULL) {
        r = r + sun->desc.diffuse[0] * g_dat_004083b8;
        g = g + sun->desc.diffuse[1] * g_dat_004083b8;
        b = b + sun->desc.diffuse[2] * g_dat_004083b8;
    }
    VEC4_SET(&t, r, g, b, 1.0f);
    *color = t;
}

/* ------------------------------------------------ QuadzillaParticleManager */

/* 0x001d9320 (60 B) */
QuadzillaParticleManager *QuadzillaParticleManager_ctor(QuadzillaParticleManager *self,
                                                        int active)
{
    Particles_ctor(&self->base, active);
    self->base.base.vptr = QPM_VTABLE;
    self->viewport = -1;
    return self;
}

/* 0x001d9360 (96 B) vtable slot 0 */
QuadzillaParticleManager *QuadzillaParticleManager_dtor(QuadzillaParticleManager *self,
                                                        short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QPM_VTABLE;
        Particles_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d93c0 (24 B) the base's Init (with 100 VU particles), drawn only
   in viewport; the base as the result */
Particles *QuadzillaParticleManager_Init(QuadzillaParticleManager *self, const char *texture,
                                         s32 capacity, s32 viewport)
{
    self->viewport = viewport;
    return Particles_Init(&self->base, texture, capacity, 1, 100, 12, 100);
}

/* 0x001d93e0 (68 B) vtable slot 16: drawn in its viewport only */
int QuadzillaParticleManager_Render3D(QuadzillaParticleManager *self)
{
    if (self->viewport != -1 && self->viewport != GAMECFG_S32(CFG_FRAME_SLOT))
        return 1;
    return Particles_Render3D(&self->base);
}

/* ----------------------------------------- QuadRearTireDustParticleEmitter */

static inline float Rand01(void)
{
    return 4.656613e-10f * (float)rand();
}

/* 0x001d9430 (196 B) */
QuadRearTireDustParticleEmitter *QuadRearTireDustParticleEmitter_ctor(
    QuadRearTireDustParticleEmitter *volatile self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = DUST_VTABLE;
    Vec4_Default(&self->dir);
    self->field_220 = 0.0f;
    self->base.props |= PEP_HAS_VELOCITY | PEP_GROWS | PEP_FADE_NON_LINEAR;
    self->surface = 0;
    self->maxLife = 1000.0f;
    self->angle = TWO_PI * (4.656613e-10f * (float)rand());
    snprintf(self->base.path, 0x104, "%sQuadDust.emt", "particle\\");
    return self;
}

/* 0x001d9500 (96 B) vtable slot 0 */
QuadRearTireDustParticleEmitter *QuadRearTireDustParticleEmitter_dtor(
    QuadRearTireDustParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = DUST_VTABLE;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d9560 (416 B) the base's Init, then (with frame sets) the dust's
   frames from a random one and its config; the sway along dir, (1, 0, 1)
   without */
QuadRearTireDustParticleEmitter *QuadRearTireDustParticleEmitter_Init(
    QuadRearTireDustParticleEmitter *self, Particles *group, SoultreeNode *attach,
    const Vec4 *offset, const Vec4 *dir)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *fs;

    ParticleEmitter_Init(pe, group, attach, offset);
    fs = Particles_FrameSet(pe->group, FS_DUST);
    if (fs != NULL) {
        pe->lastFrame = fs->last;
        pe->firstFrame = fs->first;
        pe->frame = RandomRange(pe->firstFrame, pe->lastFrame);
        VIRTUAL_CALL(pe, base.vptr, PE_SLOT_LOAD_FILE, int (*)(ParticleEmitter *, const char *))(pe,
                                                                                        pe->path);
    }
    self->maxLife = pe->life;
    pe->size = pe->initialSize;
    if (dir != NULL) {
        self->dir = *dir;
    } else {
        self->dir.x = 1.0f;
        self->dir.y = 0.0f;
        self->dir.z = 1.0f;
    }
    return self;
}

/* 0x001d9700 (308 B) src's settings, the dust's too, from a random frame */
void QuadRearTireDustParticleEmitter_Copy(QuadRearTireDustParticleEmitter *self,
                                          const QuadRearTireDustParticleEmitter *src,
                                          s32 withPos)
{
    ParticleEmitter *pe = &self->base;

    ParticleEmitter_Copy(pe, &src->base, withPos);
    self->maxLife = src->maxLife;
    pe->initialSize = src->base.initialSize;
    self->dir = src->dir;
    pe->frame = RandomRange(pe->firstFrame, pe->lastFrame);
}

/* 0x001d9840 (380 B) the position, and on a new surface its frame set */
void QuadRearTireDustParticleEmitter_SetSurface(QuadRearTireDustParticleEmitter *self,
                                                const Vec4 *pos, s32 surface, float f)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *fs;
    Vec4 p;
    VEC4_COPY_SQD(&p, pos);

    ParticleEmitter_SetPosition(pe, &p);
    self->field_220 = f;
    if (self->surface == surface)
        return;
    fs = SurfaceFrameSet(pe, FS_DUST, surface);
    if (fs != NULL) {
        self->surface = surface;
        pe->lastFrame = fs->last;
        pe->frame = pe->firstFrame = fs->first;
    }
}

/* 0x001d99c0 (48 B) vtable slot 36: the config again, its life the most */
int QuadRearTireDustParticleEmitter_Reload(QuadRearTireDustParticleEmitter *self)
{
    int r = ParticleEmitter_LoadFile(&self->base, self->base.path);

    self->maxLife = self->base.life;
    return r;
}

/* 0x001d99f0 (1308 B) vtable slot 12: when the base lets it and the
   emitter moved 0.1 or more, 2 to 4 particles along the path (fewer when
   the group is full), lifted by 0.25 + their size, swaying along dir */
int QuadRearTireDustParticleEmitter_Tick(QuadRearTireDustParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Particle *part;
    Vec4 delta, step, p, vel;
    float dist, speed, size, growth, n, inv, k, s, age, lifeStep;
    s32 count, i;

    if (ParticleEmitter_Tick(pe, dt) != 0)
        return 1;
    delta = Vec4Diff(pe->pos, pe->prevPos);
    dist = Vec4Length(&delta);
    if (dist < 0.1f)
        return 1;
    speed = dist / dt;

    /* the life: 250 up to maxLife with the distance and size */
    pe->life = 2.0f * (dist * (pe->initialSize * self->maxLife));
    if (pe->life < 250.0f)
        pe->life = 250.0f;
    else if (!(pe->life <= self->maxLife))
        pe->life = self->maxLife;

    /* the size: 0.5 to 1 with the speed */
    size = 0.01333f * pe->initialSize * speed;
    if (!(size <= 1.0f))
        size = 1.0f;
    else if (size < 0.5f)
        size = 0.5f;
    growth = size * pe->growth;

    /* how many: 2 to 4 by the distance squared over the sizes' spacing */
    n = (dist * dist) / (0.45f * (size + pe->size));
    if (n < 2.0f)
        n = 2.0f;
    else if (!(n <= 4.0f))
        n = 4.0f;
    inv = 1.0f / n;
    FTOI_STORE(count, n);
    if (count > pe->group->capacity - pe->group->count)
        count = pe->group->capacity - pe->group->count;

    step = Vec4Scaled(delta, inv);
    p = Vec4Sum(pe->prevPos, step);
    p.y = p.y + (0.25f + size);

    /* the sway: dir times 2 sin(angle - pi), full from 30 ft/s */
    self->angle = fmodf(self->angle + g_dat_004083b0 * dt, TWO_PI);
    s = g_dat_004083a8 * PolySin(self->angle - PI) * FMIN(speed / 30.0f, 1.0f);
    vel = Vec4Sum(pe->velocity, Vec4Scaled(self->dir, s));

    age = 0.25f * pe->life;
    lifeStep = 0.125f * pe->life;
    static s32 s_counter = 0;                   /* 0x004a6f50, guarded */
    for (i = 0; i < count; i++) {
        s_counter++;
        part = pe->group->particles[pe->group->count];
        part->owner = pe;
        part->age = age;
        part->pos = p;
        part->frame = pe->frame;
        part->height = size;
        part->width = size;
        part->life = pe->life - lifeStep * (float)(s_counter & 3);
        part->invLife = 1.0f / part->life;
        part->props = pe->props;
        part->growth = growth;
        part->vel = vel;
        pe->group->count++;
        p.x = p.x + step.x;
        p.y = p.y + step.y;
        p.z = p.z + step.z;
        pe->frame++;
        if (!(pe->frame < pe->lastFrame))
            pe->frame = pe->firstFrame;
    }
    return 1;
}

/* -------------------------------------------- QuadDirtChunkParticleEmitter */

/* 0x001d9f10 (516 B) */
QuadDirtParticleEmitter *QuadDirtChunkParticleEmitter_ctor(QuadDirtParticleEmitter *volatile self,
                                                           int active)
{
    s32 i;

    MassParticleEmitter_ctor(&self->base, active);
    self->base.base.base.vptr = DIRT_CHUNK_VTABLE;
    self->base.base.life = 375.0f;
    self->base.base.ageAtBirth = 0.0f;
    self->base.base.initialSize = 1.0f;
    self->base.base.growth = 6.0f;
    self->base.base.emitRate = 40.0f;
    VEC3_SET(&self->base.emitVelocity, 0.0f, 2.0f, 0.0f);
    self->base.base.props |= PEP_HAS_VELOCITY | PEP_GRAVITY | PEP_40;
    for (i = 0; i < 0x100; i++)
        self->base.sizes[i] = 0.25f * (Rand01());
    for (i = 0; i < 0x20; i++) {
        self->base.jitter[i].x = 0.5f + Rand01();
        self->base.jitter[i].y = 0.5f + Rand01();
        self->base.jitter[i].z = 0.5f + Rand01();
    }
    self->base.base.lastFrame = 45;
    self->base.base.firstFrame = 29;
    self->base.base.frame = 29;
    self->surface = 0;
    snprintf(self->base.base.path, 0x104, "%sQuadDirtChunk.emt", "particle\\");
    return self;
}

/* 0x001da120 (96 B) vtable slot 0 */
QuadDirtParticleEmitter *QuadDirtChunkParticleEmitter_dtor(QuadDirtParticleEmitter *self,
                                                           short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = DIRT_CHUNK_VTABLE;
        MassParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001da180 (116 B) vtable slot 27: the base's Init, then (with frame
   sets) the chunks' frames and config */
QuadDirtParticleEmitter *QuadDirtChunkParticleEmitter_Init(QuadDirtParticleEmitter *self,
                                                           Particles *group,
                                                           SoultreeNode *attach,
                                                           const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base.base;
    ParticleFrameSet *fs;

    ParticleEmitter_Init(pe, group, attach, offset);
    fs = Particles_FrameSet(pe->group, FS_DIRT_CHUNK);
    if (fs != NULL) {
        pe->lastFrame = fs->last;
        pe->frame = pe->firstFrame = fs->first;
        VIRTUAL_CALL(pe, base.vptr, PE_SLOT_LOAD_FILE, int (*)(ParticleEmitter *, const char *))(pe,
                                                                                        pe->path);
    }
    pe->props = PEP_HAS_VELOCITY | PEP_GRAVITY | PEP_40;
    return self;
}

/* 0x001da200 (360 B) the position, and on a new surface its frame set */
void QuadDirtChunkParticleEmitter_SetSurface(QuadDirtParticleEmitter *self, const Vec4 *pos,
                                             s32 surface)
{
    ParticleEmitter *pe = &self->base.base;
    ParticleFrameSet *fs;
    Vec4 p;
    VEC4_COPY_SQD(&p, pos);

    ParticleEmitter_SetPosition(pe, &p);
    if (self->surface == surface)
        return;
    fs = SurfaceFrameSet(pe, FS_DIRT_CHUNK, surface);
    if (fs != NULL) {
        self->surface = surface;
        pe->lastFrame = fs->last;
        pe->frame = pe->firstFrame = fs->first;
    }
}

/* 0x001da370 (8 B) vtable slot 36 (a tail call) */
int QuadDirtChunkParticleEmitter_Reload(QuadDirtParticleEmitter *self)
{
    return ParticleEmitter_LoadFile(&self->base.base, self->base.base.path);
}

/* -------------------------------------------- QuadDirtSprayParticleEmitter */

/* 0x001da380 (452 B) */
QuadDirtParticleEmitter *QuadDirtSprayParticleEmitter_ctor(QuadDirtParticleEmitter *volatile self,
                                                           int active)
{
    float r;
    s32 i;

    MassParticleEmitter_ctor(&self->base, active);
    self->base.base.base.vptr = DIRT_SPRAY_VTABLE;
    self->base.base.life = 750.0f;
    self->base.base.ageAtBirth = 375.0f;
    self->base.base.initialSize = 1.0f;
    self->base.base.growth = 6.0f;
    self->base.base.emitRate = 50.0f;
    self->base.base.group = NULL;
    self->base.base.props |= PEP_FADES | PEP_HAS_VELOCITY | PEP_GROWS | PEP_GRAVITY;
    for (i = 0; i < 0x100; i++)
        self->base.sizes[i] = 0.25f + 0.25f * Rand01();
    for (i = 0; i < 0x20; i++) {
        r = 0.75f + 0.5f * Rand01();
        self->base.jitter[i].x = r;
        self->base.jitter[i].y = r;
        self->base.jitter[i].z = r;
        self->base.jitter[i].w = 1.0f;
    }
    self->base.base.lastFrame = 13;
    self->base.base.firstFrame = 0;
    self->base.base.frame = 0;
    self->surface = 0;
    snprintf(self->base.base.path, 0x104, "%sQuadDirtSpray.emt", "particle\\");
    return self;
}

/* 0x001da550 (96 B) vtable slot 0 */
QuadDirtParticleEmitter *QuadDirtSprayParticleEmitter_dtor(QuadDirtParticleEmitter *self,
                                                           short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = DIRT_SPRAY_VTABLE;
        MassParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001da5b0 (116 B) vtable slot 27: the base's Init, then (with frame
   sets) the spray's frames and config */
QuadDirtParticleEmitter *QuadDirtSprayParticleEmitter_Init(QuadDirtParticleEmitter *self,
                                                           Particles *group,
                                                           SoultreeNode *attach,
                                                           const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base.base;
    ParticleFrameSet *fs;

    ParticleEmitter_Init(pe, group, attach, offset);
    fs = Particles_FrameSet(pe->group, FS_DIRT_SPRAY);
    if (fs != NULL) {
        pe->lastFrame = fs->last;
        pe->frame = pe->firstFrame = fs->first;
        VIRTUAL_CALL(pe, base.vptr, PE_SLOT_LOAD_FILE, int (*)(ParticleEmitter *, const char *))(pe,
                                                                                        pe->path);
    }
    pe->props = PEP_FADES | PEP_HAS_VELOCITY | PEP_GROWS | PEP_GRAVITY;
    return self;
}

/* 0x001da630 (368 B) the position (gravity 2), and on a new surface its
   frame set */
void QuadDirtSprayParticleEmitter_SetSurface(QuadDirtParticleEmitter *self, const Vec4 *pos,
                                             s32 surface)
{
    ParticleEmitter *pe = &self->base.base;
    ParticleFrameSet *fs;
    Vec4 p;
    VEC4_COPY_SQD(&p, pos);

    ParticleEmitter_SetPosition(pe, &p);
    pe->gravity = 2.0f;
    if (self->surface == surface)
        return;
    fs = SurfaceFrameSet(pe, FS_DIRT_SPRAY, surface);
    if (fs != NULL) {
        self->surface = surface;
        pe->lastFrame = fs->last;
        pe->frame = pe->firstFrame = fs->first;
    }
}

/* 0x001da7a0 (8 B) vtable slot 36 (a tail call) */
int QuadDirtSprayParticleEmitter_Reload(QuadDirtParticleEmitter *self)
{
    return ParticleEmitter_LoadFile(&self->base.base, self->base.base.path);
}

/* ------------------------------------------------ QuadSmokeParticleEmitter */

/* 0x001da7b0 (384 B) */
QuadSmokeParticleEmitter *QuadSmokeParticleEmitter_ctor(QuadSmokeParticleEmitter *volatile self,
                                                        int active)
{
    s32 i, j, n;

    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = SMOKE_VTABLE;
    Vec4_Default(&self->fixedVelocity);
    self->base.life = 1000.0f;
    self->base.initialSize = 0.2f;
    self->base.growth = 2.75f;
    self->puffing = 0;
    self->puffTime = 0.25f;
    self->timeLeft = 0.0f;
    self->useFixed = 0;
    self->base.props = PEP_FADES | PEP_HAS_VELOCITY | PEP_GROWS | PEP_UNLIT;
    n = 0;
    for (i = 0; i < 0x40; i++) {
        for (j = 0; j < 4; j++) {
            self->growths[n] = 1.0f + 2.0f * Rand01();
            n++;
        }
    }
    self->growthIndex = 0;
    self->burst = 0;
    self->base.lastFrame = 0;
    self->base.firstFrame = 0;
    self->base.frame = 0;
    snprintf(self->base.path, 0x104, "%sQuadSmoke.emt", "particle\\");
    return self;
}

/* 0x001da930 (96 B) vtable slot 0 */
QuadSmokeParticleEmitter *QuadSmokeParticleEmitter_dtor(QuadSmokeParticleEmitter *self,
                                                        short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SMOKE_VTABLE;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001da990 (100 B) vtable slot 27: the base's Init, then (with frame
   sets) the smoke's frames and config */
QuadSmokeParticleEmitter *QuadSmokeParticleEmitter_Init(QuadSmokeParticleEmitter *self,
                                                        Particles *group, SoultreeNode *attach,
                                                        const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *fs;

    ParticleEmitter_Init(pe, group, attach, offset);
    fs = Particles_FrameSet(pe->group, FS_SMOKE);
    if (fs != NULL) {
        pe->lastFrame = fs->last;
        pe->frame = pe->firstFrame = fs->first;
        ParticleEmitter_LoadFile(pe, pe->path);
    }
    return self;
}

/* 0x001daa00 (972 B) vtable slot 12: while puffing (on, and until
   timeLeft runs out), particles spread back along the path from the
   last position, their sizes stepping from initialSize, at velocity (or
   fixedVelocity) */
int QuadSmokeParticleEmitter_Tick(QuadSmokeParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;
    Vec4 delta, step, p, vel;
    float dist, n, inv, sizeStep, t;
    s32 i;

    if (GAMECFG_S32(CFG_PAUSED))
        return 1;
    if (!BIT_OF(pe->flags, 0, 2))
        return 1;
    if (!self->puffing)
        return 1;
    t = self->timeLeft;
    if (t <= 0.0f) {
        self->timeLeft = 0.0f;
        self->puffing = 0;
        self->burst = 0;
        return 1;
    }
    if (BIT_OF(pe->flags, 0, 1)) {
        BIT_OF(pe->flags, 0, 1) = 0;
        pe->prevPos = pe->pos;
        return 1;
    }
    self->timeLeft = t - dt;

    delta = Vec4Diff(pe->pos, pe->prevPos);
    dist = Vec4Length(&delta);
    if (self->burst)
        n = 5.0f;
    else if (self->useFixed)
        n = 200.0f * dt;
    else
        n = dist / pe->initialSize;
    inv = 1.0f / n;
    step = Vec4Scaled(delta, inv);
    sizeStep = inv * (3.0f * dt - pe->initialSize);
    p = Vec4Sum(pe->prevPos, delta);
    vel = s_origin;
    if (self->useFixed)
        vel = self->fixedVelocity;
    else
        vel = pe->velocity;

    for (i = 0; (float)i < n; i++) {
        Particles *ps;

        ps = pe->group;
        if (ps->count < ps->capacity) {
            Particle *part;

            part = ps->particles[ps->count];
            part->owner = pe;
            part->age = 100.0f;
            part->pos = p;
            part->frame = pe->frame;
            part->width = pe->initialSize + sizeStep * (float)i;
            part->life = 100.0f + (pe->life - pe->life * (4.656613e-10f * (float)rand()));
            part->invLife = 1.0f / part->life;
            part->growth = self->growths[self->growthIndex];
            part->vel = vel;
            part->props = pe->props;
            pe->group->count++;
            p.x = p.x - step.x;                             /* back from the first (as the original) */
            p.y = p.y - step.y;
            p.z = p.z - step.z;
        }
        pe->frame++;
        if (pe->frame > pe->lastFrame)
            pe->frame = pe->firstFrame;
        self->growthIndex++;
        if (!(self->growthIndex < 0x100))
            self->growthIndex = 0;
    }
    return 1;
}

/* 0x001dadd0 (44 B) a puff: puffTime of smoke, the emitter on */
void QuadSmokeParticleEmitter_Puff(QuadSmokeParticleEmitter *self)
{
    self->puffing = 1;
    self->timeLeft = self->puffTime;
    BIT_OF(self->base.flags, 0, 2) = 1;
}

/* 0x001dae00 (192 B) vtable slot 35: the base's config, then the
   growths from 1 to 1 + the config's growth */
int QuadSmokeParticleEmitter_LoadConfig(QuadSmokeParticleEmitter *self, ParameterBlock *pb)
{
    s32 i, j, n;

    ParticleEmitter_LoadConfig(&self->base, pb);
    n = 0;
    for (i = 0; i < 0x40; i++) {
        for (j = 0; j < 4; j++) {
            self->growths[n] = 1.0f + self->base.growth * (4.656613e-10f * (float)rand());
            n++;
        }
    }
    return 0;
}

/* 0x001daec0 (8 B) vtable slot 36 (a tail call) */
int QuadSmokeParticleEmitter_Reload(QuadSmokeParticleEmitter *self)
{
    return ParticleEmitter_LoadFile(&self->base, self->base.path);
}

/* ------------------------------------------- QuadWaterSprayParticleEmitter */

/* 0x001daed0 (960 B) (the first one fills the ring, cell and random
   tables) */
QuadWaterSprayParticleEmitter *QuadWaterSprayParticleEmitter_ctor(QuadWaterSprayParticleEmitter *volatile self, int active)
{
    float a;
    s32 i;
    s32 j;
    s32 n;

    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = WATER_SPRAY_VTABLE;
    Vec4_Default(&self->origin);
    Vec4_Default(&self->dir);
    Vec4_Default(&self->color);
    snprintf(self->base.path, 0x104, "%sQuadWaterSpray.emt", "particle\\");
    self->base.emitRate = 120.0f;
    self->origin = s_origin;
    self->dir = s_origin;
    self->spread = 6.0f;
    self->base.life = 800.0f;
    self->firstCell = 0;
    self->lastCell = 15;
    self->ringStep = 5;

    if (!s_ringInit) {
        for (i = 0; i < 120; i++) {
            a = TWO_PI * (float)i / 120.0f - PI;
            s_ring[i].x = PolyCos(a) * (0.9f + 0.1f * Rand01());
            s_ring[i].y = 0.0f;
            s_ring[i].z = PolySin(a) * (0.9f + 0.1f * Rand01());
            s_ring[i].w = 0.0f;
        }
        s_ringInit = 1;
    }
    if (!s_cellsInit) {
        n = 0;
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 4; j++) {
                s_cells[n].x = 32.0f * (float)i / 128.0f;
                s_cells[n].y = 32.0f * (float)j / 256.0f;
                s_cells[n].z = 32.0f * (float)(i + 1) / 128.0f;
                s_cells[n].w = 32.0f * (float)(j + 1) / 256.0f;
                n++;
            }
        }
        s_cellsInit = 1;
    }
    if (!s_randInit) {
        for (i = 0; i < 16; i++)
            g_quadRandom[i] = 4.656613e-10f * (float)rand();
        s_randInit = 1;
    }
    self->randIndex = 0;
    self->ringIndex = 0;
    self->color = s_origin;
    return self;
}

/* 0x001db290 (96 B) vtable slot 0 */
QuadWaterSprayParticleEmitter *QuadWaterSprayParticleEmitter_dtor(
    QuadWaterSprayParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = WATER_SPRAY_VTABLE;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001db2f0 (52 B) vtable slot 27: the base's Init; size 0.5, growth 2 */
ParticleEmitter *QuadWaterSprayParticleEmitter_Init(QuadWaterSprayParticleEmitter *self,
                                                    Particles *group, SoultreeNode *attach,
                                                    const Vec4 *offset)
{
    ParticleEmitter *r = ParticleEmitter_Init(&self->base, group, attach, offset);

    self->base.initialSize = 0.5f;
    self->base.growth = 2.0f;
    return r;
}

/* |v| (inlined) */
static inline float Len3(const Vec4 *v)
{
    return SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z);
}

/* the speed root and its clamp deeper than the spread ones (the slot order) */
static inline float SS_FMin1(float a, float b)
{
    return FMIN(a, b);
}

static inline float SS_FMin2(float a, float b)
{
    return SS_FMin1(a, b);
}

static inline float SS_Len3a(const Vec4 *v)
{
    return Len3(v);
}

static inline float SS_Len3b(const Vec4 *v)
{
    return SS_Len3a(v);
}

/* 0x001db330 (352 B) the spray from origin, dir up to twice as strong
   with the speed (full at 200), rising 3 to 6 with dir's length */
void QuadWaterSprayParticleEmitter_SetSpray(QuadWaterSprayParticleEmitter *self,
                                            const Vec4 *origin, const Vec4 *dir,
                                            const Vec4 *vel, float radius)
{
    Vec4 t;
    Vec4 add;
    float k, j;

    self->radius = radius;
    self->origin = *origin;
    k = SS_Len3b(vel) / 200.0f;
    float amount = SS_FMin2(k, 1.0f);
    VEC4_SET(&add, amount * dir->x, amount * dir->y, amount * dir->z, 1.0f);
    VEC4_SET(&t, dir->x + add.x, dir->y + add.y, dir->z + add.z, 1.0f);
    self->dir = t;
    j = Len3(dir) / 30.0f;
    float spread = FMAX(0.25f, (FMIN(j, 0.5f)));
    self->rise = 12.0f * spread;
}

/* 0x001db490 (16 B) the texture's cells picked from, and the ring's step */
void QuadWaterSprayParticleEmitter_SetLook(QuadWaterSprayParticleEmitter *self, s32 firstCell,
                                           s32 lastCell, s32 ringStep)
{
    self->firstCell = firstCell;
    self->lastCell = lastCell;
    self->ringStep = ringStep;
}

/* a random int in [0, hi], the seed read back (inlined) */
/* FTOI_STORE two inlines deep, as the original's (Emit): the inliner expands
   depth 1 of the whole function before depth 2, so the asm's operand
   temporaries are created after the objects of every statement's first
   level, and coloured after them (a function-level asm's are created when
   it is parsed, before every inline object) */
static inline void QW_FtoiStoreAsm(s32 *p, float f)
{
    FTOI_STORE(*p, f);
}
static inline void QW_FtoiStore(s32 *p, float f)
{
    QW_FtoiStoreAsm(p, f);
}
static inline s32 RandomUpToReadBack(s32 hi)
{
    float range;

    SEED_RANDOM_ONCE_READBACK();
    range = (float)(hi + 1);
    return (s32)(range * (4.656613e-10f * (float)rand()));
}

/* 0x001db4a0 (2020 B) the spray into the group's VU particles (the last
   frame's drawn first; activated the first time): 90 / ringStep of them
   ringStep apart round the ring from a random step past the direction
   against dir, their speeds out and up rising to full over the fan's first
   half, each scaled 0.9 .. 1 at random; from a random cell of the texture */
int QuadWaterSprayParticleEmitter_Emit(QuadWaterSprayParticleEmitter *self, float dt)
{
    static s32 s_unusedA = -1;                  /* 0x004a6f58, guarded */
    ParticleEmitter *pe = &self->base;
    ParticleVUPhysics *vu;
    Vec4 dir;
    float len2, k, a, fan, half, quarter;
    s32 ring, count, cell;

    (void)s_unusedA;
    vu = pe->group->vu;
    if (vu == NULL)
        return 1;
    if (!vu->active) {
        ParticleVUPhysics_Activate(vu, pe->group->texture, 900, 12, 1000);
    } else {
        if (vu->count > 0)
            ParticleVUPhysics_Render(vu, 0, vu->count, 2, 0);
        {
            float s = 200.0f;

            ParticleVUPhysics_SetScale(vu, s, 50.0f, s);
        }
        ParticleVUPhysics_SetAlpha(vu, 64.0f, 127.0f);
        (V4 &)vu->color = V4(self->color.x, self->color.y, self->color.z, 1.0f);
        vu->deferRender = 0;
        vu->field_b0 = 0;
        vu->groundLevel = self->origin.y - 20.0f;
        vu->gravity = -GRAVITY;

        /* the fan's middle: dir's heading about y, turned by 3/4 pi */
        dir = self->dir;
        len2 = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
        if (len2 == 0.0f) {
            dir = s_origin;
        } else {
            k = RSQRTF(1.0f, len2);                             /* rsqrt.s */
            dir.x = dir.x * k;
            dir.y = dir.y * k;
            dir.z = dir.z * k;
        }
        V4M side;

        side.SetCross((const V4 &)s_axisZ, (const V4 &)dir);
        a = FastAcos(VU0_DOT3(&s_axisZ, &dir));
        if (side.y < 0.0f)
            a = TWO_PI - a;
        a = 2.3561945f + (TWO_PI - a);
        if (!(a <= TWO_PI))
            a = a - TWO_PI;
        FTOI_STORE_S(ring, 120.0f * (a / TWO_PI));
        ring = ring + RandomUpToReadBack(self->ringStep - 1);
        ring = ring % 120;
        self->ringIndex = ring;

        fan = 90.0f / (float)self->ringStep;
        QW_FtoiStore(&count, fan);
        half = 0.5f * fan;
        quarter = 0.5f * half;
        static s32 s_unusedB = -1;              /* 0x004a6f60, guarded */

        (void)s_unusedB;
        Vec4 cRise, cSpread, cHalf, cQuarter, cRadius, cI;

        cRise.y = self->rise;
        cSpread.x = self->spread;
        cSpread.z = self->spread;
        cHalf.x = half;
        cQuarter.x = quarter;
        cRadius.x = self->radius;
        cRadius.y = self->radius;
        cRadius.z = self->radius;
        {
            const Vec4 *po = &self->origin;
            V4 vel;
            VUParticle *part;
            s32 i;
            Vec4 *pv = &vel;

            for (i = 0; i < count; i++) {
                if (!(vu->count < vu->capacity))
                    return 1;
                vel = s_ring[self->ringIndex];
                self->ringIndex = self->ringIndex + self->ringStep;
                self->ringIndex = self->ringIndex % 120;
                part = &vu->particles[vu->count];
                float place = (float)i;
                const Vec4 *pd = &self->dir;    /* (hoisted by the back end, after the ring's) */
                /* (VU0) the position on the ring; the speed's part by the place in
                   the fan, (half - |half - min(i + quarter, half)|) / half */
                asm volatile {
                    swc1 place, cI.x
                    lqc2 $vf1, 0(pv)
                    lqc2 $vf2, 0(pd)
                    lqc2 $vf3, 0(po)
                    lqc2 $vf4, cQuarter
                    lqc2 $vf5, cRise
                    lqc2 $vf6, cSpread
                    lqc2 $vf7, cHalf
                    lqc2 $vf8, cRadius
                    lqc2 $vf9, cI
                    vmul.xyz $vf16, $vf1, $vf8
                    vadd.xyz $vf17, $vf3, $vf16
                    sqc2 $vf17, 0(part)
                    vadd.x $vf18, $vf9, $vf4
                    vmini.x $vf19, $vf18, $vf7
                    vsub.x $vf20, $vf7, $vf19
                    vabs.x $vf21, $vf20
                    vsub.x $vf22, $vf7, $vf21
                    vdiv $Q, $vf22x, $vf7x
                    vwaitq
                    vmulq.xz $vf23, $vf6, $Q
                    vmul.xz $vf1, $vf1, $vf23
                    vmulq.y $vf1, $vf5, $Q
                    vadd.xyz $vf1, $vf1, $vf2
                    sqc2 $vf1, 0(pv)
                }

                if (!(self->randIndex < 12))
                    self->randIndex = 0;
                vel.x = vel.x * (0.9f + 0.1f * g_quadRandom[self->randIndex]); /* (y's too, as the original) */
                vel.y = vel.y * (0.9f + 0.1f * g_quadRandom[self->randIndex++]);
                vel.z = vel.z * (0.9f + 0.1f * g_quadRandom[self->randIndex++]);
                part->age = 800.0f * (dt * g_quadRandom[self->randIndex++] - dt);
                part->size = pe->initialSize;
                part->life = pe->life;
                part->invLife = 1.0f / pe->life;
                part->vel = vel;
                part->growth = 0.002f * pe->growth;
                vu->count++;
            }
        }

        cell = RandomRangeReadBack(self->firstCell, self->lastCell);
        vu->u0 = s_cells[cell].x;
        vu->v0 = s_cells[cell].y;
        vu->u1 = s_cells[cell].z;
        vu->v1 = s_cells[cell].w;
        ParticleVUPhysics_Render(vu, 0, vu->count, 2, 0);
    }
    return 1;
}

/* 0x001dbc90 (376 B) vtable slot 12: the first time, the scene's light;
   while on, the spray (Emit); off, the time off counted */
int QuadWaterSprayParticleEmitter_Tick(QuadWaterSprayParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;

    if (GAMECFG_S32(CFG_PAUSED))
        return 1;
    if (BIT_OF(pe->flags, 0, 1)) {
        BIT_OF(pe->flags, 0, 1) = 0;
        pe->prevPos = self->origin;
        SceneLightColor(&self->color);
        return 1;
    }
    if (!BIT_OF(pe->flags, 0, 2)) {
        pe->accum = pe->accum + dt;
        pe->prevPos = self->origin;
        BIT_OF(pe->flags, 0, 3) = 0;
        return 1;
    }
    if (!BIT_OF(pe->flags, 0, 3))
        BIT_OF(pe->flags, 0, 3) = 1;
    QuadWaterSprayParticleEmitter_Emit(self, dt);
    return 1;
}

/* ------------------------------------------ QuadWaterSplashParticleEmitter */

/* 0x001dbe10 (560 B) (the first one fills the ring) */
QuadWaterSplashParticleEmitter *QuadWaterSplashParticleEmitter_ctor(
    QuadWaterSplashParticleEmitter *volatile self, int active)
{
    float a;
    s32 i;

    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = WATER_SPLASH_VTABLE;
    Vec4_Default(&self->origin);
    Vec4_Default(&self->velocity);
    Vec4_Default(&self->color);
    self->base.emitRate = 0.0f;
    self->origin = s_origin;
    self->velocity = s_origin;
    self->time = 0.0f;
    self->duration = 0.0f;
    self->active = 0;
    BIT_OF(self->base.flags, 0, 1) = 1;

    if (!s_splashRingInit) {
        for (i = 0; i < 0x400; i++) {
            a = TWO_PI * Rand01() - PI;
            s_splashRing[i].x = PolyCos(a) * (0.9f + 0.1f * Rand01());
            s_splashRing[i].y = 0.0f;
            s_splashRing[i].z = PolySin(a) * (0.9f + 0.1f * Rand01());
            s_splashRing[i].w = 0.0f;
        }
        s_splashRingInit = 1;
    }
    self->ringIndex = 0;
    self->color = s_origin;
    return self;
}

/* 0x001dc040 (96 B) vtable slot 0 */
QuadWaterSplashParticleEmitter *QuadWaterSplashParticleEmitter_dtor(
    QuadWaterSplashParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = WATER_SPLASH_VTABLE;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001dc0a0 (472 B) a splash at pos for duration, the ring's speeds by
   how fast vel falls (full from 10), drifting at half vel along the
   ground */
void QuadWaterSplashParticleEmitter_Splash(QuadWaterSplashParticleEmitter *self,
                                           const Vec4 *pos, const Vec4 *vel, float scale)
{
    float fall, k;

    fall = -vel->y;
    self->origin = *pos;
    self->velocity = Vec4ScaledM(*vel, 0.5f);
    self->velocity.y = 0.0f;
    self->time = 0.0f;
    static float s_duration = 0.2f;                         /* 0x004a6f68, guarded */
    self->duration = s_duration;
    self->invDuration = 1.0f / self->duration;
    static float s_riseScale = 0.5f;                        /* 0x004a6f70, guarded */
    self->riseScale = s_riseScale;
    self->base.life = 1000.0f;
    self->active = 1;
    self->rise = self->riseScale * scale;                   /* (both overwritten below) */
    self->spread = scale;
    self->radius = scale;
    static float s_maxFall = 10.0f;                         /* 0x004a6f78, guarded */
    static float s_invMaxFall = 1.0f / s_maxFall;           /* 0x004a6f80, guarded */
    if (fall > s_maxFall)
        fall = s_maxFall;
    k = fall * s_invMaxFall;
    static float s_rise = 15.0f;                            /* 0x004a6f88, guarded */
    static float s_spread = 5.0f;                           /* 0x004a6f90, guarded */
    self->rise = s_rise * k;
    self->spread = s_spread * k;
    self->base.emitRate = 100.0f * k;
}

int QuadWaterSplashParticleEmitter_Emit(QuadWaterSplashParticleEmitter *self, float dt);

/* 0x001dc280 (376 B) vtable slot 12: the first time, the scene's light;
   while on, the splash (Emit); off, the time off counted */
int QuadWaterSplashParticleEmitter_Tick(QuadWaterSplashParticleEmitter *self, float dt)
{
    ParticleEmitter *pe = &self->base;

    if (GAMECFG_S32(CFG_PAUSED))
        return 1;
    if (BIT_OF(pe->flags, 0, 1)) {
        BIT_OF(pe->flags, 0, 1) = 0;
        pe->prevPos = self->origin;
        SceneLightColor(&self->color);
        return 1;
    }
    if (!BIT_OF(pe->flags, 0, 2)) {
        pe->accum = pe->accum + dt;
        pe->prevPos = self->origin;
        BIT_OF(pe->flags, 0, 3) = 0;
        return 1;
    }
    if (!BIT_OF(pe->flags, 0, 3))
        BIT_OF(pe->flags, 0, 3) = 1;
    QuadWaterSplashParticleEmitter_Emit(self, dt);
    return 1;
}

/* the VU group's colour: c's rgb, alpha 1 (inlined) */
static inline void SplashVU_SetColor(ParticleVUPhysics *vu, const Vec4 *c)
{
    Vec4 t;

    VEC4_SET(&t, c->x, c->y, c->z, 1.0f);
    vu->color = t;
}

/* a random index below n, the seed read back (inlined) */
static inline s32 RandomIndexReadBack(s32 n)
{
    float range;

    SEED_RANDOM_ONCE_READBACK();
    range = (float)n;
    return (s32)(range * (4.656613e-10f * (float)rand()));
}

/* 0x001dc400 (1296 B) while active, the splash into the group's VU
   particles (the last frame's drawn first; activated the first time):
   emitRate particles less as the splash ends, from the ring of radius
   about origin, out at spread and up at rise plus velocity; from a random
   one of the texture's first 8 cells */
int QuadWaterSplashParticleEmitter_Emit(QuadWaterSplashParticleEmitter *self, float dt)
{
    static s32 s_unusedA = -1;                  /* 0x004a6f98, guarded */
    ParticleEmitter *pe = &self->base;
    ParticleVUPhysics *vu;
    VUParticle *part;
    Vec4 dir;
    float speed, scale;
    s32 count, cell, i;

    (void)s_unusedA;
    if (!self->active)
        return 1;
    vu = pe->group->vu;
    if (vu == NULL)
        return 1;
    if (!vu->active) {
        ParticleVUPhysics_Activate(vu, pe->group->texture, 900, 12, 1000);
    } else {
        if (vu->count > 0)
            ParticleVUPhysics_Render(vu, 0, vu->count, 2, 0);
        speed = SQRTF(self->velocity.x * self->velocity.x + self->velocity.y * self->velocity.y +
                      self->velocity.z * self->velocity.z);
        ParticleVUPhysics_SetScale(vu, scale, self->rise, scale = 1.1f * (self->spread + speed));
        ParticleVUPhysics_SetAlpha(vu, 64.0f, 128.0f);
        SplashVU_SetColor(vu, &self->color);
        vu->groundLevel = -20.0f;
        vu->gravity = -GRAVITY;
        vu->deferRender = 0;
        vu->field_b0 = 0;

        FTOI_STORE(count, pe->emitRate * (1.0f - self->time * self->invDuration));
        self->time = self->time + dt;
        if (!(self->time <= self->duration))
            self->active = 0;
        static s32 s_unusedB = -1;              /* 0x004a6fa0, guarded */
        (void)s_unusedB;
        for (i = 0; i < count; i++) {
            if (!(vu->count < vu->capacity))
                return 1;
            dir = s_splashRing[self->ringIndex];
            self->ringIndex++;
            if (self->ringIndex == 0x400)
                self->ringIndex = 0;
            part = &vu->particles[vu->count];
            part->pos = Vec4Sum(self->origin, Vec4Scaled(dir, self->radius));
            dir.x = dir.x * self->spread;
            dir.y = self->rise;
            dir.z = dir.z * self->spread;
            dir.x = dir.x + self->velocity.x;
            dir.y = dir.y + self->velocity.y;
            dir.z = dir.z + self->velocity.z;
            part->age = 1000.0f * (dt * (4.656613e-10f * (float)rand()) - dt);
            part->size = 0.35f;
            part->life = pe->life;
            part->invLife = 1.0f / pe->life;
            part->vel = dir;
            part->growth = 0.004f;
            vu->count++;
        }

        cell = RandomIndexReadBack(8);
        vu->u0 = s_cells[cell].x;
        vu->v0 = s_cells[cell].y;
        vu->u1 = s_cells[cell].z;
        vu->v1 = s_cells[cell].w;
        ParticleVUPhysics_Render(vu, 0, vu->count, 2, 0);
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00426a20 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00426a38 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00426a48 */
static const void *ParticleEmitter_typeinfo_bases[] = {      /* 0x00426a60 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleEmitter_typeinfo[2] = { "ParticleEmitter", ParticleEmitter_typeinfo_bases };     /* 0x00426a78 */
static const void *QuadWaterSplashParticleEmitter_typeinfo_bases[] = { /* 0x00426a80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadWaterSplashParticleEmitter_typeinfo[2] = { "QuadWaterSplashParticleEmitter", QuadWaterSplashParticleEmitter_typeinfo_bases }; /* 0x00426aa0 */
static const void *QuadWaterSprayParticleEmitter_typeinfo_bases[] = { /* 0x00426ad0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadWaterSprayParticleEmitter_typeinfo[2] = { "QuadWaterSprayParticleEmitter", QuadWaterSprayParticleEmitter_typeinfo_bases }; /* 0x00426af0 */
static const void *QuadSmokeParticleEmitter_typeinfo_bases[] = { /* 0x00426b20 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadSmokeParticleEmitter_typeinfo[2] = { "QuadSmokeParticleEmitter", QuadSmokeParticleEmitter_typeinfo_bases }; /* 0x00426b40 */
static const void *MassParticleEmitter_typeinfo_bases[] = {  /* 0x00426b90 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *MassParticleEmitter_typeinfo[2] = { "MassParticleEmitter", MassParticleEmitter_typeinfo_bases }; /* 0x00426bb0 */
static const void *QuadDirtSprayParticleEmitter_typeinfo_bases[] = { /* 0x00426bc0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, (void *)MassParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadDirtSprayParticleEmitter_typeinfo[2] = { "QuadDirtSprayParticleEmitter", QuadDirtSprayParticleEmitter_typeinfo_bases }; /* 0x00426be8 */
static const void *QuadDirtChunkParticleEmitter_typeinfo_bases[] = { /* 0x00426c10 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, (void *)MassParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadDirtChunkParticleEmitter_typeinfo[2] = { "QuadDirtChunkParticleEmitter", QuadDirtChunkParticleEmitter_typeinfo_bases }; /* 0x00426c38 */
static const void *QuadRearTireDustParticleEmitter_typeinfo_bases[] = { /* 0x00426c60 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadRearTireDustParticleEmitter_typeinfo[2] = { "QuadRearTireDustParticleEmitter", QuadRearTireDustParticleEmitter_typeinfo_bases }; /* 0x00426c80 */
static const void *ParticleManager_typeinfo_bases[] = {      /* 0x00426cc0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleManager_typeinfo[2] = { "ParticleManager", ParticleManager_typeinfo_bases };     /* 0x00426cd8 */
static const void *QuadzillaParticleManager_typeinfo_bases[] = { /* 0x00426ce0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleManager_typeinfo, 0, 0, 0,
};
static const void *QuadzillaParticleManager_typeinfo[2] = { "QuadzillaParticleManager", QuadzillaParticleManager_typeinfo_bases }; /* 0x00426d00 */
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
int ParticleEmitter_KeyDown(struct ParticleEmitter *, int, int);
int ParticleEmitter_Reload(struct ParticleEmitter *);
void ParticleEmitter_Reset(struct ParticleEmitter *);
void ParticleEmitter_SetAttach(struct ParticleEmitter *, struct SoultreeNode *, struct Vec4 const *);
void ParticleEmitter_SetGroup(struct ParticleEmitter *, struct Particles *);
void ParticleEmitter_Start(struct ParticleEmitter *);
int Particles_PrepareGeom(struct Particles *);
int Particles_Tick(struct Particles *, float);
void *QuadWaterSplashParticleEmitter_vtable[] = { /* 0x00455980 */
    (void *)QuadWaterSplashParticleEmitter_typeinfo, 0, (void *)QuadWaterSplashParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadWaterSplashParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)ParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)ParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *QuadWaterSprayParticleEmitter_vtable[] = { /* 0x00455a20 */
    (void *)QuadWaterSprayParticleEmitter_typeinfo, 0, (void *)QuadWaterSprayParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadWaterSprayParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadWaterSprayParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)ParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)ParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *QuadSmokeParticleEmitter_vtable[] = {   /* 0x00455ac0 */
    (void *)QuadSmokeParticleEmitter_typeinfo, 0, (void *)QuadSmokeParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadSmokeParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadSmokeParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)ParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)QuadSmokeParticleEmitter_LoadConfig,
    (void *)QuadSmokeParticleEmitter_Reload,
};
void *QuadDirtSprayParticleEmitter_vtable[] = { /* 0x00455b60 */
    (void *)QuadDirtSprayParticleEmitter_typeinfo, 0, (void *)QuadDirtSprayParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)MassParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadDirtSprayParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)MassParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)ParticleEmitter_LoadConfig,
    (void *)QuadDirtSprayParticleEmitter_Reload,
};
void *QuadDirtChunkParticleEmitter_vtable[] = { /* 0x00455c00 */
    (void *)QuadDirtChunkParticleEmitter_typeinfo, 0, (void *)QuadDirtChunkParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)MassParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadDirtChunkParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)MassParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)ParticleEmitter_LoadConfig,
    (void *)QuadDirtChunkParticleEmitter_Reload,
};
void *QuadRearTireDustParticleEmitter_vtable[] = { /* 0x00455ca0 */
    (void *)QuadRearTireDustParticleEmitter_typeinfo, 0, (void *)QuadRearTireDustParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadRearTireDustParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)ParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)ParticleEmitter_LoadConfig,
    (void *)QuadRearTireDustParticleEmitter_Reload,
};
void *QuadzillaParticleManager_vtable[] = {   /* 0x00455d40 */
    (void *)QuadzillaParticleManager_typeinfo, 0, (void *)QuadzillaParticleManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)Particles_Tick,
    (void *)GameObject_Slot13, (void *)Particles_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaParticleManager_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)Particles_Init,
};

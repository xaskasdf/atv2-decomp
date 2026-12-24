/* Particles.cpp - curated reconstruction of TU "Particles.cpp"
 * (0x143310-0x1458df, asserts at 0x41ed60): Particles (class
 * ParticleManager by its typeinfo, vtable 0x452580 : GameObject, 0x1e0 B;
 * see curated/particle_emitter.h), the particle system the emitters feed.
 * Init sizes the pool and loads "particle\<texture>.prt" (the frames' UVs
 * and the groups' frame ranges; a built-in 61-frame atlas without one)
 * and the texture's material; Tick ages, moves, bounces and animates the
 * particles; PrepareGeom sorts the visible ones back to front in depth
 * buckets and lights the quad's corners; Render3D builds the VU1 packets
 * (camera-facing quads in batches of 12) and queues them on the material.
 * Parameterblocks.cpp ends before it; PeakStat.cpp follows at 0x1458e0.
 *
 * Checked against the disassembly; loops the compiler unrolled are written
 * plainly.
 */
#include "curated/vu0.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"
#include "curated/light.h"                /* LightManager_ShadeNormals */
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004864a0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004864b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004864c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004864d0 (not used) */

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* 0x001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* 0x00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* 0x00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* 0x00141810 */
extern int   ParameterBlock_ReadInt(ParameterBlock *pb, const char *key, s32 *out); /* 0x00141fc0 */
extern int   ParameterBlock_ReadFloat(ParameterBlock *pb, const char *key, float *out); /* 0x001420f0 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                      /* 0x00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* 0x001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                                     float *out);                               /* 0x00142200 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);  /* 0x001bd0f0 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern s32   SurfaceMaterial_GetTexId(PSXSurfaceMaterial *self, s32 pass, s32 layer); /* 0x001c0340 */
extern ParticleVUPhysics *ParticleVUPhysics_ctor(ParticleVUPhysics *self);     /* 0x001d0910 */
extern int   ParticleVUPhysics_Init(ParticleVUPhysics *self, const char *texName, s32 slotCount,
                                    s32 batch, s32 capacity);                   /* 0x001d0c90 */
extern void  ParticleVUPhysics_ClearSlots(ParticleVUPhysics *self);             /* 0x001d1720 */
extern int   ParticleVUPhysics_Draw(ParticleVUPhysics *self);                   /* 0x001d2280 */
extern float fabsf(float x);                                                    /* abs.s */
extern float sqrtf(float x);                                                    /* (VU0 RSQRT) */

extern struct Terrain *g_terrain;               /* 0x00489178 the last terrain loaded */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern char  g_particleDir[];                   /* 0x00406140 "particle\" */
extern u32   g_dat_00408360;                    /* the material table's load data */

/* a ParameterBlock, completed here (Parameterblocks.cpp) */
typedef struct ParameterBlock {
    u8          opaque[0x440];
} ParameterBlock;

#define PARTICLES_VTABLE        (ParticleManager_vtable)
#define GEOM_SLOT_LOAD          0xc     /* (const char *name, u32 data) */
#define VU_SLOT_UPDATE          0x18    /* (float dt) ParticleVUPhysics_Update */
#define CAM_VEC(c, off)         ((Vec4 *)((u8 *)(c) + (off)))   /* the Camera's */
#define CAM_POS                 0x180
#define CAM_FORWARD             0x190
#define CAM_UP                  0x1a0
#define CAM_VIEW                0x260   /* the view matrix's rows */

/* props bits Tick reads besides the emitters' (particle_emitter.h) */
#define PEP_SYS_GRAVITY         0x0010  /* the system's gravity */
#define PEP_LANDS               0x0040  /* settles on the terrain, then fades */
#define PEP_FRAME_STEP          0x0100  /* the next frame at s_frameTimes */

/* the times (ms) a stepping particle moves to its set's next frame */
static float s_frameTimes[8] = {                /* 0x00404820 */
    80.0f, 180.0f, 280.0f, 380.0f, 520.0f, 720.0f, 1000.0f, 1300.0f
};
static s32   s_drawParticles = 1;               /* 0x00404840: 0 skips Render3D */
static s32   s_bucketCount = 500;               /* 0x00404848: the last Init's (500 before the first) */

/* a qword of floats or words for the VU1 constants */
typedef union ParticleQword {
    float       f[4];
    s32         i[4];
    u64         d[2];
} ParticleQword;

/* the text after the last '.' of s, the dot included (strrchr inlined) */
static inline char *Particles_LastDot(char *s)
{
    return strrchr(s, '.');
}

/* 0x00143310 (376 B, built without optimization; the Vec4 members'
   ctors set them to (0, 0, 0, 1) first) */
Particles *Particles_ctor(Particles *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = PARTICLES_VTABLE;
    VU0_SET_DEFAULT(&self->field_30);              /* the members' ctors */
    VU0_SET_DEFAULT(&self->gravity);
    {
        Particles *s_;
        Vec4 *p = self->cornerNormals;

        do {
            VU0_SET_DEFAULT(p);
            p++;
        } while (p < (s_ = self)->cornerNormals + 4);
        {
            ParticleCorner *c = s_->corners;  /* their ctors do nothing */

            do {
                c++;
            } while (c < s_->corners + 4);
        }
        DmaRenderItem_ctor(&s_->header);
    }
    DmaRenderItem_ctor(&self->field_1a0);
    self->count = 0;
    self->visibleCount = 0;
    self->capacity = 0;
    self->gravity.x = 0.0f;
    self->gravity.y = -64.0f;
    self->gravity.z = 0.0f;
    self->frameUV = NULL;
    self->frameCount = 0;
    self->uvScaled = 0;
    self->texture = NULL;
    self->particles = NULL;
    self->frameSets = NULL;
    self->groupCount = 0;
    self->field_148 = 1;
    self->geom = NULL;
    self->shaderInstance = NULL;
    self->frameStamp = 0;
    self->bucketCount = 0;
    self->buckets = NULL;
    self->packets = NULL;
    self->field_1d0 = 0;
    self->field_1d4 = 0;
    self->vu = NULL;
    self->pool = NULL;
    self->glowScalar = 255.0f;
    return self;
}

/* 0x00143490 (352 B) vtable slot 0 */
Particles *Particles_dtor(Particles *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PARTICLES_VTABLE;
        if (self->texture != NULL)
            VIRTUAL_CALL_AT(8, 0x10, void (*)(void *))(self->texture);
        if (self->particles != NULL)
            Mem_FreeUntagged(self->particles);
        if (self->pool != NULL)
            if (self->pool != NULL)                 /* delete: its own test */
                Mem_FreeUntagged((u8 *)self->pool - 0x10);      /* delete[] (its count header) */
        if (self->frameUV != NULL)
            Mem_FreeUntagged(self->frameUV);
        if (self->frameSets != NULL)
            Mem_FreeUntagged(self->frameSets);
        if (self->geom != NULL)
            if (self->geom != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->geom, vptr, 8, void (*)(PSXSurfaceGeometry *, int))(self->geom, 1);
        if (self->packets != NULL) {
            Mem_Free(self->packets, __FILE__, 0x6e);
            self->packets = NULL;
        }
        if (self->buckets != NULL)
            Mem_FreeUntagged(self->buckets);
        if (self->vu != NULL)
            VIRTUAL_CALL(self->vu, vptr, 0x10, void (*)(ParticleVUPhysics *))(self->vu);
        DmaRenderItem_dtor(&self->field_1a0, -1);
        DmaRenderItem_dtor(&self->header, -1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

int Particles_LoadConfig(Particles *self, const char *name);
Particle *Particle_ctor(Particle *self);

/* (x, y, z) normalized, w kept (VU0 RSQRT) (inlined) */
static inline void Particles_Normalize(Vec4 *out, const Vec4 &v)
{
    VU0_NORMALIZE(out, &v);
}

/* 0x001435f0 (1160 B) vtable slot 27: capacity particles of texture (its
   ".prt" and material); with useVu the VU particles too (vuSlots lists
   of vuBatch, vuCapacity particles) */
Particles *Particles_Init(Particles *self, const char *texture, s32 capacity, s32 useVu,
                          s32 vuSlots, s32 vuBatch, s32 vuCapacity)
{
    char name[0x80], saved[0x80];
    char *dot;
    ParticleVUPhysics *vu;
    PSXSurfaceGeometry *geom;
    s32 i, n, size;

    GameObject_Self(&self->base);
    self->capacity = capacity;
    vu = (ParticleVUPhysics *)Mem_New(0x140, __FILE__, 0x9c);
    self->vu = (vu != NULL) ? ParticleVUPhysics_ctor(vu) : vu;
    self->bucketCount = capacity / 2;
    if (self->bucketCount > 0)
        self->buckets = (ParticleBucket *)Mem_Alloc(self->bucketCount * sizeof(ParticleBucket),
                                                    __FILE__, 0xa1);
    s_bucketCount = self->bucketCount;
    for (i = 0; i < self->bucketCount; i++) {
        self->buckets[i].stamp = 0;
        self->buckets[i].head = NULL;
    }
    size = (self->capacity + (self->capacity / 12 + 1)) * 64 + 0x10;
    self->packets = (DmaTag *)Mem_AllocAligned(64, size, __FILE__, 0xae);
    memset(self->packets, 0, size);
    if (self->capacity > 0) {
        self->particles = (Particle **)Mem_Alloc(self->capacity * 4, __FILE__, 0xb3);
        n = self->capacity;
        self->pool = (Particle *)__construct_new_array(Mem_Alloc(n * sizeof(Particle) + 0x10,
                                                                 __FILE__, 0xb4),
                                                       (void *)Particle_ctor, NULL,
                                                       sizeof(Particle), n);
        for (i = 0; i < self->capacity; i++)
            self->particles[i] = &self->pool[i];
    }
    Particles_LoadConfig(self, texture);
    strcpy(saved, g_texturePath);
    strcpy(g_texturePath, g_particleDir);
    strcpy(name, texture);
    dot = Particles_LastDot(name);
    if (dot != NULL)
        memset(dot, 0, strlen(dot));
    geom = (PSXSurfaceGeometry *)Mem_New(0x2c, __FILE__, 0xd0);
    self->geom = (geom != NULL) ? PSXSurfaceGeometry_ctor(geom) : geom;
    VIRTUAL_CALL(self->geom, vptr, GEOM_SLOT_LOAD, void (*)(PSXSurfaceGeometry *, const char *, u32))(
        self->geom, name, g_dat_00408360);
    if (useVu)
        ParticleVUPhysics_Init(self->vu, name, vuSlots, vuBatch, vuCapacity);
    strcpy(g_texturePath, saved);
    self->field_148 = 1;
    self->corners[0].offset.x = -1.0f;
    self->corners[0].offset.y = 1.0f;
    self->corners[0].offset.z = 0.0f;
    self->corners[1].offset.x = -1.0f;
    self->corners[1].offset.y = -1.0f;
    self->corners[1].offset.z = 0.0f;
    self->corners[2].offset.x = 1.0f;
    self->corners[2].offset.y = 1.0f;
    self->corners[2].offset.z = 0.0f;
    self->corners[3].offset.x = 1.0f;
    self->corners[3].offset.y = -1.0f;
    self->corners[3].offset.z = 0.0f;
    Particles_Normalize(&self->cornerNormals[0], Vec4Make(-1.0f, 1.0f, 0.25f, 1.0f));
    Particles_Normalize(&self->cornerNormals[1], Vec4Make(-1.0f, -1.0f, 0.25f, 1.0f));
    Particles_Normalize(&self->cornerNormals[2], Vec4Make(1.0f, 1.0f, 0.25f, 1.0f));
    Particles_Normalize(&self->cornerNormals[3], Vec4Make(1.0f, -1.0f, 0.25f, 1.0f));
    return self;
}

/* 0x00143a80 (20 B) a pool particle (new[]'s ctor) */
Particle *Particle_ctor(Particle *self)
{
    VU0_SET_DEFAULT(&self->pos);   /* (the Vec4 defaults) */
    VU0_SET_DEFAULT(&self->vel);
    return self;
}

#ifdef __MWERKS__
/* p->xyz += v->xyz * *k (VU0; the scale read through its address) */
#define VU0_ADD_SCALED(k, v, p) \
    __asm__ __volatile__( \
    "lw $8, 0(%0)\n" \
    "lqc2 $vf1, 0(%2)\n" \
    "lqc2 $vf2, 0(%1)\n" \
    "qmtc2 $8, $vf4\n" \
    "vmulx.xyz $vf5, $vf2, $vf4x\n" \
    "vadd.xyz $vf1, $vf1, $vf5\n" \
    "sqc2 $vf1, 0(%2)\n" \
    : : "r"(k), "r"(v), "r"(p) : "$8", "memory")
#else
#define VU0_ADD_SCALED(k, v, p) \
    do { \
        (p)->x += (v)->x * *(k); \
        (p)->y += (v)->y * *(k); \
        (p)->z += (v)->z * *(k); \
    } while (0)
#endif

/* a geometry's material (inlined) */
static inline PSXSurfaceMaterial *Particles_MaterialOf(const PSXSurfaceGeometry *g)
{
    return (PSXSurfaceMaterial *)g_materialTable->entries[g->materialId].object;
}

/* d.xyz += (v * k).xyz, the scaled vector a temporary of its own (inlined) */
static inline void PT_AddScaled(Vec4 *d, const Vec4 &v, float k)
{
    Vec4Scaled t(v, k);

    d->x += t.x;
    d->y += t.y;
    d->z += t.z;
}

/* the same through a second inline level (the gravity: its temporary after the fog's) */
static inline void PT_AddScaled2(Vec4 *d, const Vec4 &v, float k)
{
    PT_AddScaled(d, v, k);
}

/* 0x00143aa0 (2140 B) vtable slot 12: the particles aged (ms; the expired
   ones moved past the live), grown, moved, landed, bounced and animated;
   nothing while paused */
int Particles_Tick(Particles *self, float dt)
{
    PSXSurfaceMaterial *mat;
    ParticleEmitter *e;
    Vec4 drift;
    float w, h, ms, step, oldY, k;
    s32 i, j, n, n2, flags, first;
    __typeof__(j) j2;

    if (GAMECFG_S32(CFG_PAUSED) != 0)
        return 1;
    mat = Particles_MaterialOf(self->geom);
    SurfaceMaterial_ClampLod(mat);
    if (!self->uvScaled) {
        TextureMap *tex;

        {
            s32 id = SurfaceMaterial_GetTexId(mat, 0, 0);

            tex = (TextureMap *)g_textureTable->entries[id].object;
        }
        if (tex != NULL) {
            w = (float)tex->width;
            h = (float)tex->height;
        }
        for (i = 0; i < self->frameCount; i++) {
            self->frameUV[i][0] /= w;
            self->frameUV[i][1] /= h;
            self->frameUV[i][2] /= w;
            self->frameUV[i][3] /= h;
            self->frameUV[i][4] /= w;
            self->frameUV[i][5] /= h;
            self->frameUV[i][6] /= w;
            self->frameUV[i][7] /= h;
        }
        self->uvScaled = 1;
    }
    if (self->vu != NULL && self->vu->active)
        VIRTUAL_CALL(self->vu, vptr, VU_SLOT_UPDATE, int (*)(ParticleVUPhysics *, float))(self->vu, dt);
    static s32 s_profA = -1;                    /* 0x004864f0, guarded (not read) */
    static s32 s_profB = -1;                    /* 0x004864f8, guarded (not read) */
    (void)s_profA;
    (void)s_profB;
    ms = 1000.0f * dt;
    drift = Vec4Scaled(self->field_30, dt);     /* (not used) */
    (void)drift;
    for (n2 = 0; n2 < self->count; n2++) {
        Particle *p;
        ParticleFrameSet *set;

        if (!(self->particles[n2]->props & PEP_FOG)) {
            self->particles[n2]->age += ms;
            if (!(self->particles[n2]->age <= self->particles[n2]->life)) {
                /* expired: swapped with the last live one, which is then
                   handled unaged (as the original) */
                Particle *t = self->particles[n2];

                self->particles[n2] = self->particles[self->count - 1];
                self->particles[self->count - 1] = t;
                self->count--;
                if (n2 == self->count)
                    break;
            }
        }
        step = dt;
        p = self->particles[n2];
        flags = p->props & 0x7fc;
        if (flags == 0)
            continue;
        if (flags & PEP_GROWS) {
            k = p->growth * step;
            p->width += k;
            if (p->width <= 0.0f) {
                p->width = 0.0f;
                p->age = p->life;
            } else {
                p->pos.y += k;
            }
            flags &= ~PEP_GROWS;
        }
        if (flags & PEP_HAS_VELOCITY) {
            VU0_ADD_SCALED(&step, &p->vel, &p->pos);
            flags &= ~PEP_HAS_VELOCITY;
            if (flags & PEP_LANDS) {
                oldY = p->pos.y;
                Terrain_GetGround(g_terrain, &p->pos, NULL, 0, NULL);
                p->pos.y += 0.2f;
                if (p->pos.y >= oldY && p->age > 250.0f) {
                    /* on the ground: it stays there and fades */
                    p->props &= ~(PEP_GROUND | PEP_LANDS | PEP_GRAVITY | PEP_SYS_GRAVITY |
                                  PEP_HAS_VELOCITY);
                    static float s_landFade = 1500.0f;          /* 0x004864e0, guarded */
                    static float s_invLandFade = 1.0f / s_landFade; /* 0x004864e8, guarded */
                    p->props |= PEP_FADES;
                    if (p->life - p->age < s_landFade) {
                        p->life = s_landFade;
                        p->invLife = s_invLandFade;
                    }
                } else {
                    p->pos.y = oldY;
                }
            }
        }
        if (flags & PEP_SYS_GRAVITY) {
            PT_AddScaled2(&p->vel, self->gravity, step);
            flags &= ~PEP_SYS_GRAVITY;
        }
        if (flags & PEP_GRAVITY) {
            p->vel.y -= 32.2f * p->owner->gravity * step;
            flags &= ~PEP_GRAVITY;
        }
        if (flags & PEP_FOG) {
            FogParticleEmitter *fog;

            fog = (FogParticleEmitter *)p->owner;
            if (fog->oscillationSpeed != -1.0f) {
                PT_AddScaled(&p->pos, p->vel, fog->oscillation);
            }
            flags &= ~PEP_FOG;
        }
        if (flags & PEP_GROUND) {
            if (p->pos.y < (p->owner)->groundLevel && p->vel.y < 0.0f) {
                {
                    float fade = (p->owner)->restitution;
                    p->vel.x *= fade;
                    p->vel.y *= fade;
                    p->vel.z *= fade;
                }
                p->vel.y = -p->vel.y;
                if (FABSF(p->pos.y - p->owner->groundLevel) < 0.1f)
                    p->vel.y = 0.0f;
            }
            flags &= ~PEP_GROUND;
        }
        if (flags & PEP_FRAME_STEP) {
            set = Particles_FrameSet(self, p->owner->particleGroup);
            n = (s32)p->owner->framesPerSet - 1;
            if (set != NULL) {
                j = p->frame - set->first;
                j = ((j < n)) ? j : n;
                if (!(p->age <= s_frameTimes[j]))
                    p->frame++;
            }
            flags &= ~PEP_FRAME_STEP;
        }
        if (flags & PEP_ANIMATED) {
            set = Particles_FrameSet(self, p->owner->particleGroup);
            {
                s32 count = (s32)p->owner->framesPerSet;

                if (set != NULL) {
                    /* the run of count frames it is in, the frame by its age */
                    first = set->first;
                    for (j2 = 0; !(p->frame < first + (j2 + 1) * count); j2++)
                        ;
                    first = first + j2 * count;
                    {
                        s32 idx = (s32)(p->age / (p->life / (float)count));

                        if (count - 1 < idx)
                            idx = count - 1;
                        p->frame = first + idx;
                    }
                }
            }
        }
    }
    return 1;
}

/* 0x00144300 (1828 B) "particle\<name>" with the extension ".prt": its
   "General Info" (TextureMap, NumFrames, NumGroups, GlowScalar), each
   "Group%d"'s FirstFrame/LastFrame and each "Frame%d"'s UVLeft, UVRight,
   UVTop and UVBottom (texels); 1. Without the file a built-in atlas of 61
   frames in texture units (18-28 left unset, as the original); 0. */
int Particles_LoadConfig(Particles *self, const char *name)
{
    ParameterBlock pb;
    char path[0x110], texName[0x110], section[0x40];
    char *dot;
    float l, r, t, b, size;
    s32 i, j, row;

    ParameterBlock_ctor(&pb);
    strcpy(path, g_particleDir);
    strcat(path, name);
    dot = Particles_LastDot(path);
    if (dot != NULL)
        strcpy(dot, ".prt");
    else
        strcat(path, ".prt");
    if (ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_SelectSection(&pb, "General Info");
        ParameterBlock_GetString(&pb, "TextureMap", "", texName, -1);
        ParameterBlock_GetInt(&pb, "NumFrames", 0, &self->frameCount);
        ParameterBlock_GetInt(&pb, "NumGroups", 0, &self->groupCount);
        ParameterBlock_GetFloat(&pb, "GlowScalar", 255.0f, &self->glowScalar);
        if (self->groupCount > 0) {
            self->frameSets = (ParticleFrameSet *)Mem_Alloc(self->groupCount *
                                                            sizeof(ParticleFrameSet),
                                                            __FILE__, 0x1df);
            for (i = 0; i < self->groupCount; i++) {
                snprintf(section, 0x40, "Group%d", i);
                ParameterBlock_SelectSection(&pb, section);
                ParameterBlock_ReadInt(&pb, "FirstFrame", &self->frameSets[i].first);
                ParameterBlock_ReadInt(&pb, "LastFrame", &self->frameSets[i].last);
            }
        }
        if (self->frameCount > 0) {
            self->frameUV = (float (*)[8])Mem_Alloc(self->frameCount * 0x20, __FILE__, 0x1eb);
            for (i = 0; i < self->frameCount; i++) {
                l = 0.0f;
                r = 0.0f;
                t = 0.0f;
                b = 0.0f;
                snprintf(section, 0x40, "Frame%d", i);
                ParameterBlock_SelectSection(&pb, section);
                ParameterBlock_ReadFloat(&pb, "UVLeft", &l);
                ParameterBlock_ReadFloat(&pb, "UVRight", &r);
                ParameterBlock_ReadFloat(&pb, "UVTop", &t);
                ParameterBlock_ReadFloat(&pb, "UVBottom", &b);
                self->frameUV[i][0] = l;
                self->frameUV[i][1] = t;
                self->frameUV[i][2] = r;
                self->frameUV[i][3] = t;
                self->frameUV[i][4] = r;
                self->frameUV[i][5] = b;
                self->frameUV[i][6] = l;
                self->frameUV[i][7] = b;
            }
        }
        self->uvScaled = 0;
        ParameterBlock_dtor(&pb, -1);
        return 1;
    }
    self->frameCount = 61;
    self->frameUV = (float (*)[8])Mem_Alloc(self->frameCount * 0x20, __FILE__, 0x210);
    /* 0-13: quarter cells from the top left, 4 a row */
    for (j = 0; j < 14; j++) {
        float fl, ft, fr, fb;

        row = j / 4;
        ft = 0.25f * (float)row;
        fl = 0.25f * (float)(j - row * 4);
        fb = 0.25f + ft;
        fr = 0.25f + fl;
        self->frameUV[j][0] = fl;
        self->frameUV[j][1] = ft;
        self->frameUV[j][2] = fr;
        self->frameUV[j][3] = ft;
        self->frameUV[j][4] = fr;
        self->frameUV[j][5] = fb;
        self->frameUV[j][6] = fl;
        self->frameUV[j][7] = fb;
    }
    /* 14-17: eighth cells at (0.25, 0.75), 2 a row */
    size = 0.125f;
    for (i = 14; i < 18; i++) {
        float fl, ft, fr, fb;

        row = (i - 14) / 2;
        ft = 0.75f + 0.25f * (float)row / 2.0f;
        fl = 0.25f + 0.25f * (float)((i - 14) - row * 2) / 2.0f;
        fb = size + ft;
        fr = size + fl;
        self->frameUV[i][0] = fl;
        self->frameUV[i][1] = ft;
        self->frameUV[i][2] = fr;
        self->frameUV[i][3] = ft;
        self->frameUV[i][4] = fr;
        self->frameUV[i][5] = fb;
        self->frameUV[i][6] = fl;
        self->frameUV[i][7] = fb;
    }
    /* 29-44: sixteenth cells at (0.5, 0.75), 4 a row */
    size = 0.0625f;
    for (i = 29; i < 45; i++) {
        float fl, ft, fr, fb;

        row = (i - 29) / 4;
        ft = 0.75f + 0.25f * (float)row / 4.0f;
        fl = 0.5f + 0.25f * (float)((i - 29) - row * 4) / 4.0f;
        fb = size + ft;
        fr = size + fl;
        self->frameUV[i][0] = fl;
        self->frameUV[i][1] = ft;
        self->frameUV[i][2] = fr;
        self->frameUV[i][3] = ft;
        self->frameUV[i][4] = fr;
        self->frameUV[i][5] = fb;
        self->frameUV[i][6] = fl;
        self->frameUV[i][7] = fb;
    }
    /* 45-60: sixteenth cells at (0.75, 0.75), 4 a row */
    for (i = 45; i < 61; i++) {
        float fl, ft, fr, fb;

        row = (i - 45) / 4;
        ft = 0.75f + 0.25f * (float)row / 4.0f;
        fl = 0.75f + 0.25f * (float)((i - 45) - row * 4) / 4.0f;
        fb = size + ft;
        fr = size + fl;
        self->frameUV[i][0] = fl;
        self->frameUV[i][1] = ft;
        self->frameUV[i][2] = fr;
        self->frameUV[i][3] = ft;
        self->frameUV[i][4] = fr;
        self->frameUV[i][5] = fb;
        self->frameUV[i][6] = fl;
        self->frameUV[i][7] = fb;
    }
    self->uvScaled = 1;
    ParameterBlock_dtor(&pb, -1);
    return 0;
}

/* 0x00144a30 (132 B) only the fog particles kept (and the VU slots freed) */
void Particles_KeepFog(Particles *self)
{
    s32 n, i;

    n = 0;
    for (i = 0; i < self->count; i++) {
        if (self->particles[i]->props & PEP_FOG)
            self->particles[n++] = self->particles[i];
    }
    self->count = n;
    if (self->vu != NULL)
        ParticleVUPhysics_ClearSlots(self->vu);
}

/* the frame at pos looking along look with up kept (VU0, inlined) */
static inline void Particles_Frame(Vec4 m[4], const Vec4 *pos, const Vec4 *up, const Vec4 *look)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *look;
    y = *up;
    VU0_BASIS_C(m, &x, &y, &z, pos, 1, 1);
}

#ifdef __MWERKS__
/* the view matrix into vf1..vf4, kept for PARTICLES_VIEW_Z (VU0) */
#define PARTICLES_VIEW_LOAD(m) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%0)\n" \
    "lqc2 $vf2, 16(%0)\n" \
    "lqc2 $vf3, 32(%0)\n" \
    "lqc2 $vf4, 48(%0)\n" \
    : : "r"(m) : "memory")
/* *out = the view depth (z) of v through the loaded matrix (VU0) */
#define PARTICLES_VIEW_Z(out, v) \
    __asm__ __volatile__( \
    "lqc2 $vf5, 0(%1)\n" \
    "vmulax.wxyz $ACC, $vf1, $vf5x\n" \
    "vmadday.wxyz $ACC, $vf2, $vf5y\n" \
    "vmaddaz.wxyz $ACC, $vf3, $vf5z\n" \
    "vmaddw.wxyz $vf6, $vf4, $vf0w\n" \
    "vaddz.x $vf6, $vf0, $vf6z\n" \
    "qmfc2 $8, $vf6\n" \
    "sw $8, 0(%0)\n" \
    : : "r"(out), "r"(v) : "$8", "memory")
#else
#define PARTICLES_VIEW_LOAD(m) ((void)0)
#define PARTICLES_VIEW_Z(out, v) (*(out) = view[0].z * (v)->x + view[1].z * (v)->y + view[2].z * (v)->z + view[3].z)
#endif

/* 0x00144ac0 (1228 B) vtable slot 14: the material's pass, the particles
   in front of the camera bucketed by depth (far buckets first), and the
   quad's corners lit as a camera-facing quad 100 ft ahead */
int Particles_PrepareGeom(Particles *self)
{
    s32 idx, i;
    Particle *p;
    const Vec4 *view;
    Camera *cam;
    PSXSurfaceMaterial *mat;
    Vec4 m[4], pos, dir;
    float z, scale;
    s32 n;

    self->shaderInstance = NULL;
    if (!(self->count > 0))
        return 1;
    static s32 s_profA = -1;                    /* 0x00486500, guarded (not read) */
    (void)s_profA;
    mat = Particles_MaterialOf(self->geom);
    SurfaceMaterial_ClampLod(mat);
    self->shaderInstance = g_surfaceShaderList->instances[mat->shaderIndex[0]];
    static s32 s_profB = -1;                    /* 0x00486508, guarded (not read) */
    (void)s_profB;
    cam = g_renderer->camera;
    static s32 s_profC = -1;                    /* 0x00486510, guarded (not read) */
    (void)s_profC;
    view = CAM_VEC(cam, CAM_VIEW);
    self->visibleCount = 0;
    scale = (float)s_bucketCount / 16777000.0f;
    self->minBucket = 0x7fffffff;
    self->maxBucket = 0;
    self->frameStamp++;
    PARTICLES_VIEW_LOAD(view);
    self->field_1d0 = 0;
    for (i = 0; i < self->count; i++) {
        p = self->particles[i];
        PARTICLES_VIEW_Z(&z, &p->pos);
        if (!(z < 16777000.0f))
            continue;
        FTOI_STORE(n, z * scale);
        idx = s_bucketCount - n;
        if (!(idx < s_bucketCount))
            continue;
        if (self->buckets[idx].stamp < self->frameStamp) {
            self->buckets[idx].head = p;
            self->buckets[idx].stamp = self->frameStamp;
            p->next = NULL;
        } else {
            p->next = self->buckets[idx].head;
            self->buckets[idx].head = p;
        }
        self->visibleCount++;
        self->minBucket = (idx < self->minBucket) ? idx : self->minBucket;
        self->maxBucket = (self->maxBucket < idx) ? idx : self->maxBucket;
    }
    if (self->visibleCount == 0)
        return 1;
    static s32 s_profD = -1;                    /* 0x00486518, guarded (not read) */
    (void)s_profD;
    VU0_SET_DEFAULT(&pos);
    pos = Vec4Sum(*CAM_VEC(g_renderer->camera, CAM_POS), Vec4Scaled(*CAM_VEC(g_renderer->camera, CAM_FORWARD), 100.0f));
    dir = Vec4Make(-CAM_VEC(g_renderer->camera, CAM_FORWARD)->x, -CAM_VEC(g_renderer->camera, CAM_FORWARD)->y,
                   -CAM_VEC(g_renderer->camera, CAM_FORWARD)->z, 1.0f);
    /* the frame facing back along dir with the camera's up kept */
    Particles_Frame(m, &pos, CAM_VEC(g_renderer->camera, CAM_UP), &dir);
    LightManager_ShadeNormals(g_lightManager, m, 4, self->cornerNormals, self->corners,
                              sizeof(Vec4));
    self->corners[0].color &= 0xffffff;
    self->corners[1].color &= 0xffffff;
    self->corners[2].color &= 0xffffff;
    self->corners[3].color &= 0xffffff;
    return 1;
}

/* 0x00144f90 (520 B) the VU1 program's constants: the camera's fog value,
   the white tint, the four corners' colours and an identity matrix */
void Particles_BuildHeader(Particles *self)
{
    s32 i;
    DmaRenderItem *h = &self->header;
    ParticleQword q;
    Vec4 m[4];

    DmaRenderItem_Init(h, 1, 0x80);
    DmaRenderItem_AddWord(h, 0x11000000);       /* FLUSH */
    DmaRenderItem_AddWord(h, 0x03000000);       /* BASE 0 */
    DmaRenderItem_AddWord(h, 0x02000000);       /* OFFSET 0 */
    DmaRenderItem_BeginBlock(h, 0x29, 0xc);
    q.i[0] = 6;
    q.i[3] = 0;
    q.i[1] = 0;
    q.f[2] = *(float *)((u8 *)g_renderer->camera + 0x1e8);
    DmaRenderItem_AddAD(h, q.d);
    DmaRenderItem_EndBlock(h);
    DmaRenderItem_BeginBlock(h, 0x2a, 0xc);
    q.f[3] = 1.0f;
    q.f[2] = 1.0f;
    q.f[1] = 1.0f;
    q.f[0] = 1.0f;
    DmaRenderItem_AddAD(h, q.d);
    DmaRenderItem_EndBlock(h);
    DmaRenderItem_BeginBlock(h, 0x2e, 0xc);
    for (i = 0; i < 4; i++) {
        q.f[0] = (float)(((s32)self->corners[i].color >> 16) & 0xff);
        q.f[1] = (float)(((s32)self->corners[i].color >> 8) & 0xff);
        q.f[2] = (float)((s32)self->corners[i].color & 0xff);
        q.i[3] = 0x40;
        DmaRenderItem_AddAD(h, q.d);
    }
    DmaRenderItem_EndBlock(h);
    DmaRenderItem_BeginBlock(h, 0, 0xc);
    VU0_IDENTITY(m);
    DmaRenderItem_AddMatrix(h, m);
    DmaRenderItem_EndBlock(h);
    DmaRenderItem_AddWord(h, 0x14000010);       /* MSCAL 0x10 */
    DmaRenderItem_AddWord(h, 0x10000000);       /* FLUSHE */
    DmaRenderItem_AddWord(h, 0x03000099);       /* BASE 0x99 */
    DmaRenderItem_AddWord(h, 0x020001b3);       /* OFFSET 0x1b3 */
    DmaRenderItem_Close(h);
}

/* the square of the distance from a to b */
static inline float Particles_Dist2(const Vec4 *a, const Vec4 *b)
{
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;

    return dx * dx + dy * dy + dz * dz;
}

typedef unsigned int u128 __attribute__((mode(TI)));

/* 0x001451a0 (1552 B) the visible particles, far buckets first, in VU1
   batches of up to 12 behind a REF tag at packets: per batch an UNPACK,
   the GIF tag (strips, PRE, ST/RGBAQ/XYZF2), the count, then a record per
   particle (its position - the first of each run of same-blend particles
   holding the run's length, negative when additive - its size twice and
   its alpha) and its frame's UVs (mirrored as asked), closed by MSCNT */
#pragma global_optimizer off
void Particles_BuildPackets(Particles *self)
{
    const float *src;
    float *qp;
    GifTag *gif;
    s32 qwc;
    s32 n;
    s32 batches;
    s32 rem;
    s32 b;
    s32 total;
    s32 i;
    s32 bucket;
    u32 *runStart;
    s32 runLen;
    s32 runAdd;
    Particle *p;
    u32 *q;
    u32 *uv;
    float alpha, base;

    if (self->packets != NULL) {
        s32 count = self->visibleCount;

        n = 12;
        if (count < n)
            n = count;
        total = self->visibleCount;
        p = NULL;
        bucket = self->maxBucket + 1;
        q = (u32 *)(self->packets + 1);
        batches = total / n;
        rem = total - n * batches;
        if (rem != 0)
            batches++;
        for (b = 0; b < batches; b++) {
            if (b == batches - 1 && rem != 0)
                n = rem;
            q[0] = 0;
            q[1] = 0;
            q[2] = 0;
            q[3] = 0x6c008000 | ((n * 4 + 2) << 16);  /* UNPACK V4-32, n x 4 + 2 qwords */
            q += 4;
            gif = (GifTag *)q;
            *(u128 *)q = 0;
            gif->NLOOP = n * 4;
            gif->EOP = 1;
            gif->PRE = 1;
            gif->PRIM = 0x7c;                       /* strip, Gouraud, textured, fog, blended */
            gif->FLG = 0;
            gif->NREG = 3;
            gif->REGS0 = 2;                         /* ST */
            gif->REGS1 = 1;                         /* RGBAQ */
            gif->REGS2 = 4;                         /* XYZF2 */
            q += 4;
            q[0] = n;
            q[3] = 0;
            q[2] = 0;
            q[1] = 0;
            q += 4;
            uv = q + n * 8;
            for (i = 0; i < n; i++) {
                if (p == NULL) {
                    bucket--;
                    while (self->buckets[bucket].stamp != self->frameStamp)
                        bucket--;
                    p = self->buckets[bucket].head;
                }
                *(Vec4 *)q = p->pos;
                if (i == 0) {
                    runStart = q;
                    runLen = 1;
                    runAdd = p->props & PEP_ADDITIVE;
                } else if (((p->props & PEP_ADDITIVE) && runAdd != 1) || (!(p->props & PEP_ADDITIVE) && runAdd == 1)) {
                    if (runStart != NULL)
                        if (runAdd == 1)
                            runStart[3] = -runLen;
                        else
                            runStart[3] = runLen;
                    runStart = q;
                    runLen = 1;
                    runAdd = p->props & PEP_ADDITIVE;
                } else {
                    runLen++;
                }
                base = 64.0f;
                if (p->props & PEP_GLOWS)
                    base = self->glowScalar;
                if (p->props & PEP_FADES) {
                    alpha = base * (1.0f - p->age * p->invLife);
                } else if (p->props & PEP_FADE_NON_LINEAR) {
#ifdef __MWERKS__
                    /* (the original's VU0: (h / w)^3 through Q) */
                    float *pb = &base;
                    float *pa = &alpha;

                    asm {
                        lw $t0, 60(p)
                        lw $t1, 56(p)
                        lwc1 $f1, 44(p)
                        lwc1 $f2, 52(p)
                        lwc1 $f3, 0(pb)
                        qmtc2 $t0, $vf1
                        qmtc2 $t1, $vf2
                        vmul.x $vf3, $vf1, $vf1
                        vmul.x $vf4, $vf2, $vf2
                        vmul.x $vf3, $vf3, $vf1
                        vmul.x $vf4, $vf4, $vf2
                        vdiv $Q, $vf3x, $vf4x
                        vwaitq
                        vaddq.x $vf5, $vf0, $Q
                        qmfc2 $t0, $vf5
                        mtc1 $t0, $f5
                        mul.s $f4, $f1, $f2
                        mul.s $f4, $f4, $f3
                        mul.s $f4, $f4, $f5
                        swc1 $f4, 0(pa)
                    }
#else
                    alpha = p->age * p->invLife * base *
                            ((p->height * p->height * p->height) / (p->width * p->width * p->width));
#endif
                } else if (p->props & PEP_FOG) {
                    FogParticleEmitter *fog = (FogParticleEmitter *)p->owner;
                    Vec4 *eye = CAM_VEC(g_renderer->camera, CAM_POS);
                    float d2 = Particles_Dist2(&p->pos, eye);
                    float f = 1.0f - p->age * p->invLife;

                    if (d2 < fog->fadeDist2)
                        f = f * (d2 * fog->invFadeDist2);
                    alpha = f * base;
                } else {
                    alpha = base;
                }
                qp = (float *)q;
                qp[4] = qp[5] = p->width;
                q[6] = 0;
                qp[7] = alpha;
                src = self->frameUV[p->frame];
                q += 8;
                if ((p->props & PEP_MIRROR_X) || (p->props & PEP_MIRROR_Y)) {
                    if (p->props & PEP_MIRROR_X) {
                        ((float *)uv)[0] = src[2];
                        ((float *)uv)[2] = src[0];
                        ((float *)uv)[4] = src[6];
                        ((float *)uv)[6] = src[4];
                    } else {
                        ((float *)uv)[0] = src[0];
                        ((float *)uv)[2] = src[2];
                        ((float *)uv)[4] = src[4];
                        ((float *)uv)[6] = src[6];
                    }
                    if (p->props & PEP_MIRROR_Y) {
                        ((float *)uv)[1] = src[5];
                        ((float *)uv)[3] = src[7];
                        ((float *)uv)[5] = src[1];
                        ((float *)uv)[7] = src[3];
                    } else {
                        ((float *)uv)[1] = src[1];
                        ((float *)uv)[3] = src[3];
                        ((float *)uv)[5] = src[5];
                        ((float *)uv)[7] = src[7];
                    }
                } else {
                    u128 t0_ = ((const u128 *)src)[0];
                    u128 t1_ = ((const u128 *)src)[1];

                    ((u128 *)uv)[0] = t0_;
                    ((u128 *)uv)[1] = t1_;
                }
                p = p->next;
                uv += 8;
            }
            if (runStart != NULL)
                if (runAdd == 1)
                    runStart[3] = -runLen;
                else
                    runStart[3] = runLen;
            uv[0] = 0;
            uv[1] = 0;
            uv[2] = 0;
            uv[3] = 0x17000000;                     /* MSCNT */
            q = uv + 4;
        }
        qwc = (u32)((u8 *)q - (u8 *)(self->packets + 1)) >> 4;
        {
            DmaTag *t_ = (DmaTag *)self->packets;

            INIT_REF_TAG(t_, qwc);
        }
        self->geom->statA = (u16)((s16)self->visibleCount * 4);
        self->geom->statB = (u16)self->visibleCount;
    }
}
#pragma global_optimizer reset

/* 0x001457b0 (304 B) vtable slot 16: the VU particles drawn; then, with
   particles visible, the header and packets built and queued on the
   material's pass */
int Particles_Render3D(Particles *self)
{
    if (self->vu != NULL && self->vu->active)
        ParticleVUPhysics_Draw(self->vu);
    if (!s_drawParticles)
        return 1;
    if (self->count == 0 || !(self->visibleCount > 0))
        return 1;
    static s32 s_profA = -1;                    /* 0x00486520, guarded (not read) */
    static s32 s_profB = -1;                    /* 0x00486528, guarded (not read) */
    (void)s_profA;
    (void)s_profB;
    Particles_BuildHeader(self);
    static s32 s_profC = -1;                    /* 0x00486530, guarded (not read) */
    (void)s_profC;
    Particles_BuildPackets(self);
    static s32 s_profD = -1;                    /* 0x00486538, guarded (not read) */
    (void)s_profD;
    self->geom->packet = self->packets;
    PSXSurfaceShaderList_Queue(self->shaderInstance, self->geom, (DmaTag *)&self->header, NULL,
                               NULL, NULL);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041ee50 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041ee68 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041ee78 */
static const void *ParticleManager_typeinfo_bases[] = {      /* 0x0041ee80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleManager_typeinfo[2] = { "ParticleManager", ParticleManager_typeinfo_bases };     /* 0x0041ee98 */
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
void *ParticleManager_vtable[] = {            /* 0x00452580 */
    (void *)ParticleManager_typeinfo, 0, (void *)Particles_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)Particles_Tick, (void *)GameObject_Slot13,
    (void *)Particles_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)Particles_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Particles_Init,
};

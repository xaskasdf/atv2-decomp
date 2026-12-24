/* SnowParticleEmitter.cpp - curated reconstruction of TU
 * "SnowParticleEmitter.cpp" (0x1a1910-0x1a20bf, no asserts):
 * SnowParticleEmitter (vtable 0x453a30 : ParticleEmitter, 0x260 B; see
 * curated/particle_emitter.h). FogParticleEmitter.cpp ends before it.
 *
 * Snow runs on the group's VU particles and skips the base's timers: on
 * while started, unless the game is paused. Each flake takes three
 * numbers of a table of 600 randoms (filled by the first Setup): its
 * velocity is the emitter's plus the range's, it starts at the emitter's
 * height, spread along that velocity, and lives a random part of the
 * life. The flakes show one half of the texture or the other.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"                 /* g_gameConfig, Mem_*, strcpy, strcat */

extern int   rand(void);                                                        /* 0x0036e7a0 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

/* the randoms the flakes draw on */
static s32   s_randomsReady = 0;                /* 0x00497bc0 */
static float s_randoms[600];                    /* 0x00497bd0 0 .. 1 */
static s32   s_randomIndex = 0;                 /* 0x00498530 three a flake */

/* the defaults without a config file (inlined twice) */
static inline void SnowParticleEmitter_Defaults(SnowParticleEmitter *self)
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

/* 0x001a1910 (96 B) */
SnowParticleEmitter *SnowParticleEmitter_ctor(SnowParticleEmitter *self, int active)
{
    ParticleEmitter_ctor(&self->base, active);
    self->base.base.vptr = SnowParticleEmitter_vtable;
    VU0_SET_DEFAULT(&self->minRange);   /* (vf0) */
    VU0_SET_DEFAULT(&self->maxRange);   /* (vf0) */
    self->base.prevPos = self->base.pos;
    self->base.accum = 0.0f;
    self->movingEmitter = 0;
    return self;
}

/* 0x001a1970 (96 B) vtable slot 0 */
SnowParticleEmitter *SnowParticleEmitter_dtor(SnowParticleEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SnowParticleEmitter_vtable;
        ParticleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a19d0 (464 B): Init, then the config "particle\<name>" (without a
   group, the defaults on frames 32..47; with a group but no name, the
   emitter releases itself: NULL); the first one fills the randoms */
SnowParticleEmitter *SnowParticleEmitter_Setup(SnowParticleEmitter *self, Particles *group,
                                               const char *name, SoultreeNode *attach,
                                               const Vec4 *offset)
{
    ParticleEmitter *pe = &self->base;
    s32 i;

    ParticleEmitter_Init(pe, group, attach, offset);
    if (group == NULL) {
        pe->lastFrame = 0x2f;
        pe->firstFrame = 0x20;
        pe->frame = 0x20;
        SnowParticleEmitter_Defaults(self);
    } else {
        pe->group = group;
        strcpy(pe->path, "particle\\");
        if (name == NULL) {
            VIRTUAL_CALL(&(pe)->base, vptr, 0x10, s32 (*)(GameObject *))(&pe->base);   /* Release */
            return NULL;
        }
        strcat(pe->path, name);
        if (ParticleEmitter_LoadFile(pe, pe->path) == 0)
            SnowParticleEmitter_Defaults(self);
    }
    if (s_randomsReady == 0) {
        for (i = 0; i < 600; i++)
            s_randoms[i] = 4.656613e-10f * (float)rand();
        s_randomsReady = 1;
    }
    return self;
}

#ifdef __MWERKS__
/* VU0: a flake's velocity (min + (max - min) r + vel), its start (pos +
   v r.w in x and z, pos.y) and lv.w = 1 / (lv.x *= r.y) */
#define SNOW_VU0_EMIT(pos, minR, maxR, vel0, epos, r, vel, lv) \
    __asm__ __volatile__( \
    "lqc2 $vf6, 0(%7)\n" \
    "lqc2 $vf1, 0(%1)\n" \
    "lqc2 $vf2, 0(%2)\n" \
    "lqc2 $vf3, 0(%5)\n" \
    "vmuly.x $vf6, $vf6, $vf3y\n" \
    "lqc2 $vf4, 0(%3)\n" \
    "lqc2 $vf5, 0(%4)\n" \
    "vadda.xyz $ACC, $vf1, $vf0\n" \
    "vdiv $Q, $vf0w, $vf6x\n" \
    "vsub.xyz $vf10, $vf2, $vf1\n" \
    "vadd.y $vf15, $vf5, $vf0\n" \
    "nop\n" \
    "nop\n" \
    "vmadda.xyz $ACC, $vf10, $vf3\n" \
    "vmaddw.xyz $vf13, $vf4, $vf0w\n" \
    "vadda.xyz $ACC, $vf5, $vf0\n" \
    "vmulq.w $vf6, $vf0, $Q\n" \
    "nop\n" \
    "vmaddw.xz $vf15, $vf13, $vf3w\n" \
    "sqc2 $vf15, 0(%0)\n" \
    "sqc2 $vf13, 0(%6)\n" \
    "sqc2 $vf6, 0(%7)\n" \
    : : "r"(pos), "r"(minR), "r"(maxR), "r"(vel0), "r"(epos), "r"(r), "r"(vel), "r"(lv) : "memory")
#else
#define SNOW_VU0_EMIT(pos, minR, maxR, vel0, epos, r, vel, lv) \
    do { \
        (vel)->x = (minR)->x + ((maxR)->x - (minR)->x) * (r)->x + (vel0)->x; \
        (vel)->y = (minR)->y + ((maxR)->y - (minR)->y) * (r)->y + (vel0)->y; \
        (vel)->z = (minR)->z + ((maxR)->z - (minR)->z) * (r)->z + (vel0)->z; \
        (pos)->x = (epos)->x + (vel)->x * (r)->w; \
        (pos)->y = (epos)->y; \
        (pos)->z = (epos)->z + (vel)->z * (r)->w; \
        (lv)->x *= (r)->y; \
        (lv)->w = ((lv)->x != 0.0f) ? 1.0f / (lv)->x : 3.4028235e38f; \
    } while (0)
#endif

/* lv.x read back in asm (one that nothing after it moves above, as the
   original's order shows) */
#ifdef __MWERKS__
#define SNOW_READ_BACK(f, m) asm volatile { lwc1 f, m }
#else
#define SNOW_READ_BACK(f, m) ((f) = (m))
#endif

/* the particles' colour, its alpha 1 (inlined) */
static inline void SnowVU_SetColor(ParticleVUPhysics *vu, const Vec4 *c)
{
    Vec4 t;

    VEC4_SET(&t, c->x, c->y, c->z, 1.0f);
    vu->color = t;
}

/* 0x001a1ba0 (1012 B) vtable slot 12: unless paused, the first frame or
   stopped, this frame's flakes into the group's VU particles (activated
   on the first frame they exist). Always 1. */
int SnowParticleEmitter_Tick(SnowParticleEmitter *self, float dt)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00498538, guarded */
    ParticleEmitter *pe = &self->base;
    ParticleVUPhysics *vu;
    VUParticle *vp;
    Vec4 r, lv;
    float zero;
    float rx, ry, rz;
    s32 i;
    float n;

    (void)s_unused;
    if (GAMECFG_S32(0x120) != 0)                            /* paused */
        return 1;
    if (BIT_OF(pe->flags, 0, 1)) {
        BIT_OF(pe->flags, 0, 1) = 0;
        pe->prevPos = pe->pos;
        return 1;
    }
    if (!BIT_OF(pe->flags, 0, 2))
        return 1;
    vu = pe->group->vu;
    if (vu == NULL)
        return 1;
    if (vu->active == 0) {
        ParticleVUPhysics_Activate(vu, pe->group->texture, 400, 12, 100);
        return 1;
    }

    {
        float y = 50.0f, xz = 100.0f;

        ParticleVUPhysics_SetScale(vu, xz, y, xz);
    }
    ParticleVUPhysics_SetAlpha(vu, pe->minAlpha, pe->maxAlpha);
    SnowVU_SetColor(vu, &pe->color);
    vu->deferRender = 1;
    vu->field_b0 = 0;
    vu->groundLevel = -10000.0f;
    vu->gravity = 0.0f;
    n = pe->emitRate * dt;
    {
        float r_;

        __asm__ __volatile__("max.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r_), "f"(pe->minPerFrame), "f"(n) : "memory");
        n = r_;
    }

    for (i = 0; (float)i < n; i++) {
        if (vu->count < vu->capacity) {
            vp = &vu->particles[vu->count];
            zero = 0.0f;
            if (!(s_randomIndex < 596))
                s_randomIndex = 0;
            rx = s_randoms[s_randomIndex++];
            ry = s_randoms[s_randomIndex++];
            rz = s_randoms[s_randomIndex++];
            {
                Vec4 t;

                t.w = self->spread;
                t.x = rx;
                t.y = ry;
                t.z = rz;
                r = t;
            }
            {
                Vec4 t;

                t.x = pe->life;
                t.y = 0.0f;
                t.z = 0.0f;
                t.w = 0.0f;
                lv = t;
            }
            vp->size = pe->initialSize;
            SNOW_VU0_EMIT(&vp->pos, &self->minRange, &self->maxRange, &pe->velocity, &pe->pos, &r,
                          &vp->vel, &lv);
            {
                float life;

                SNOW_READ_BACK(life, lv.x);
                vp->life = life;
            }
            vp->invLife = lv.w;
            vp->age = zero;
            vp->growth = zero;
            {
                s32 m = rx > 0.5f;

                vp->mirror = ((ry > 0.5f) << 1) | m;
            }
            vu->count++;
        }
        pe->frame++;
        if (pe->frame > pe->lastFrame)
            pe->frame = pe->firstFrame;
    }

    /* the last flake's draw picks the half of the texture shown */
    if (rz > 0.5f) {
        vu->u0 = 0.0f;
        vu->v0 = 0.0f;
        vu->u1 = 0.5f;
        vu->v1 = 1.0f;
    } else {
        vu->u0 = 0.5f;
        vu->v0 = 0.0f;
        vu->u1 = 1.0f;
        vu->v1 = 1.0f;
    }
    pe->size = pe->initialSize;
    pe->accum = 0.0f;
    return 1;
}

/* 0x001a1fa0 (288 B) vtable slot 35: "General Info"'s snow keys, the
   base's, then the frames from the group's set (32..47 without one) */
int SnowParticleEmitter_LoadConfig(SnowParticleEmitter *self, ParameterBlock *pb)
{
    ParticleEmitter *pe = &self->base;
    ParticleFrameSet *set;

    if (pb != NULL) {
        ParameterBlock_SelectSection(pb, "General Info");
        ParameterBlock_GetInt(pb, "MovingEmitter", 1, &self->movingEmitter);
        ParameterBlock_GetVector(pb, "MinRange", &g_particleOrigin.x, &self->minRange.x);
        ParameterBlock_GetVector(pb, "MaxRange", &g_particleOrigin.x, &self->maxRange.x);
        ParameterBlock_GetFloat(pb, "EmitterSpread", 1.0f, &self->spread);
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

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00421c58 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00421c70 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00421c80 */
static const void *ParticleEmitter_typeinfo_bases[] = {      /* 0x00421ca0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleEmitter_typeinfo[2] = { "ParticleEmitter", ParticleEmitter_typeinfo_bases };     /* 0x00421cb8 */
static const void *SnowParticleEmitter_typeinfo_bases[] = {  /* 0x00421cc0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *SnowParticleEmitter_typeinfo[2] = { "SnowParticleEmitter", SnowParticleEmitter_typeinfo_bases }; /* 0x00421ce0 */
static const void *FogParticleEmitter_typeinfo_bases[] = {   /* 0x00421d10 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *FogParticleEmitter_typeinfo[2] = { "FogParticleEmitter", FogParticleEmitter_typeinfo_bases };  /* 0x00421d30 */
static const void *FireworkParticleEmitter_typeinfo_bases[] = { /* 0x00421d60 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *FireworkParticleEmitter_typeinfo[2] = { "FireworkParticleEmitter", FireworkParticleEmitter_typeinfo_bases }; /* 0x00421d80 */
static const void *ExplosionParticleEmitter_typeinfo_bases[] = { /* 0x00421db0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *ExplosionParticleEmitter_typeinfo[2] = { "ExplosionParticleEmitter", ExplosionParticleEmitter_typeinfo_bases }; /* 0x00421dd0 */
static const void *FireParticleEmitter_typeinfo_bases[] = {  /* 0x00421e00 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *FireParticleEmitter_typeinfo[2] = { "FireParticleEmitter", FireParticleEmitter_typeinfo_bases }; /* 0x00421e20 */
static const void *SparkParticleEmitter_typeinfo_bases[] = { /* 0x00421e50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *SparkParticleEmitter_typeinfo[2] = { "SparkParticleEmitter", SparkParticleEmitter_typeinfo_bases }; /* 0x00421e70 */
static const void *DustParticleEmitter_typeinfo_bases[] = {  /* 0x00421ea0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *DustParticleEmitter_typeinfo[2] = { "DustParticleEmitter", DustParticleEmitter_typeinfo_bases }; /* 0x00421ec0 */
static const void *SmokeParticleEmitter_typeinfo_bases[] = { /* 0x00421ef0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *SmokeParticleEmitter_typeinfo[2] = { "SmokeParticleEmitter", SmokeParticleEmitter_typeinfo_bases }; /* 0x00421f10 */
static const void *MassParticleEmitter_typeinfo_bases[] = {  /* 0x00421f40 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ParticleEmitter_typeinfo, 0, 0, 0,
};
static const void *MassParticleEmitter_typeinfo[2] = { "MassParticleEmitter", MassParticleEmitter_typeinfo_bases }; /* 0x00421f60 */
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
void *SnowParticleEmitter_vtable[] = {        /* 0x00453a30 */
    (void *)SnowParticleEmitter_typeinfo, 0, (void *)SnowParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SnowParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)ParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)SnowParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *FogParticleEmitter_vtable[] = {         /* 0x00453ad0 */
    (void *)FogParticleEmitter_typeinfo, 0, (void *)FogParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)FogParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)FogParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)FogParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *FireworkParticleEmitter_vtable[] = {    /* 0x00453b70 */
    (void *)FireworkParticleEmitter_typeinfo, 0, (void *)FireworkParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)FireworkParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)ParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)FireworkParticleEmitter_LoadConfig,
    (void *)ParticleEmitter_Reload,
};
void *ExplosionParticleEmitter_vtable[] = {   /* 0x00453c10 */
    (void *)ExplosionParticleEmitter_typeinfo, 0, (void *)ExplosionParticleEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)ExplosionParticleEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init,
    (void *)ParticleEmitter_SetGroup, (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start,
    (void *)ExplosionParticleEmitter_Stop, (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy,
    (void *)ParticleEmitter_LoadFile, (void *)ExplosionParticleEmitter_LoadConfig,
    (void *)ParticleEmitter_Reload,
};
void *FireParticleEmitter_vtable[] = {        /* 0x00453cb0 */
    (void *)FireParticleEmitter_typeinfo, 0, (void *)FireParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)FireParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)ParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)FireParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *SparkParticleEmitter_vtable[] = {       /* 0x00453d50 */
    (void *)SparkParticleEmitter_typeinfo, 0, (void *)SparkParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SparkParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)ParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)SparkParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *DustParticleEmitter_vtable[] = {        /* 0x00453df0 */
    (void *)DustParticleEmitter_typeinfo, 0, (void *)DustParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)DustParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)ParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)DustParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *SmokeParticleEmitter_vtable[] = {       /* 0x00453e90 */
    (void *)SmokeParticleEmitter_typeinfo, 0, (void *)SmokeParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SmokeParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)ParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)SmokeParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *MassParticleEmitter_vtable[] = {        /* 0x00453f30 */
    (void *)MassParticleEmitter_typeinfo, 0, (void *)MassParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)MassParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)MassParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)ParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};
void *ParticleEmitter_vtable[] = {            /* 0x00453fd0 */
    (void *)ParticleEmitter_typeinfo, 0, (void *)ParticleEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ParticleEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ParticleEmitter_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ParticleEmitter_Init, (void *)ParticleEmitter_SetGroup,
    (void *)ParticleEmitter_SetAttach, (void *)ParticleEmitter_Start, (void *)ParticleEmitter_Stop,
    (void *)ParticleEmitter_Reset, (void *)ParticleEmitter_Copy, (void *)ParticleEmitter_LoadFile,
    (void *)ParticleEmitter_LoadConfig, (void *)ParticleEmitter_Reload,
};

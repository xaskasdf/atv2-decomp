/* Scene.cpp - curated reconstruction of TU "Scene.cpp" (0x1fb830-0x20824f,
 * asserts at 0x4291c8): BasicScene (vtable 0x456e10 : GameObject; see
 * curated/scene.h), the level read from its .scn, and the classes that
 * build it. ProjectedShadow.cpp ends before it; QuadzillaScene.cpp
 * follows.
 *
 * Curated in full: the trigger actions' sound callbacks and the colour
 * parser (0x1fb830-0x1fbb4f); the scene made, destroyed and loaded from
 * its .scn, toy file and .aud (0x1fbb50-0x1fef0f); its search spaces,
 * lights, fog, environment (terrain, water, eco system, sky cubes),
 * shadows, physics objects, sounds, tick and fog blending
 * (0x1fef10-0x201d2f); the player's start, zones, portals, terrain
 * zones, environment, lights and fog values (0x201d30-0x20445f); the
 * sounds (0x204460-0x20639f) and the zones' static models and collision
 * objects, their section values (*TempData) and the zones' physics
 * objects (0x2063a0-0x20824f).
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/scene.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/toy.h"                /* the toys */
#include "curated/physics_object.h"     /* PhysicsObject, SpringCollisionModel */
#include "curated/psx_audio.h"          /* PSXAudio_CreateSound, PSXSound */
#include "curated/game.h"               /* Game: the sound world */
#include "curated/light.h"              /* LightEmitter, g_lightManager */
#include "curated/tokenizer.h"
#include "curated/camera_behavior.h"    /* CamFilter */
#include "curated/search_node.h"        /* g_outsideNode, g_defaultPlacement */
#include "curated/particle_emitter.h"   /* PE_SLOT_*, Particles */
#include "curated/terrain_shadow.h"     /* Terrain, ProjectedShadow, TerrainShadow */
#include "curated/eco_system.h"
#include "curated/water.h"              /* PSXWater, PSXWaterDisplacement, g_dataDir */
#include "curated/sky_cube.h"
#include "curated/fog.h"
#include "curated/instance_master.h"
#include "curated/data_access.h"        /* File_Exists */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, memcpy */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                      /* 0x0036fd20 */
extern "C" u32   strlen(const char *s);                                             /* 0x0036fb98 */
extern u32   strcspn(const char *s, const char *reject);                        /* 0x0036fb18 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern float sqrtf(float x);                                                    /* VU0 rsqrt */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, Vec4Arg p);  /* 0x001657c0 */
extern void  SoultreeObject_SetOrientation(SoultreeObject *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode); /* 0x00168080 */
extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *self, int active);  /* 0x001b10d0 */
extern char *strtok(char *s, const char *delims);                               /* 0x00371398 */
extern "C" int   atoi(const char *s);                                               /* 0x00369570 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
typedef struct LightFlare LightFlare;
extern LightFlare *LightFlare_ctor(LightFlare *self, int active);               /* 0x001c65d0 */
extern void  LightFlare_Init(LightFlare *self, const Vec4 *pos, const u32 *argb,
                             const char *material, s32 rotate, float size);     /* 0x001c66f0 */
extern void  LightFlare_Place(LightFlare *self, void *space, s32 mode);         /* 0x001c76d0 */

static const char kFile[] = "Scene.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
BasicScene * g_scene;                               /* 0x004a7430 */

#define PLAYER_START_VTABLE         (PlayerStart_vtable)
#define ZONE_INFO_VTABLE            (ZoneInfo_vtable)
#define PORTAL_INFO_VTABLE          (PortalInfo_vtable)
#define TERRAIN_ZONE_INFO_VTABLE    (TerrainZoneInfo_vtable)
#define TERRAIN_ZONE_VTABLE         (TerrainZone_vtable)
#define ENVIRONMENT_INFO_VTABLE     (EnvironmentInfo_vtable)
#define LIGHT_TEMPDATA_VTABLE       (LightTempData_vtable)
#define LIGHT_VTABLE                (Light_vtable)
#define LIGHTS_VTABLE               (Lights_vtable)
#define FOG_INFO_VTABLE             (FogInfo_vtable)
#define BASIC_SCENE_VTABLE          (BasicScene_vtable)
#define BASIC_SOUND_TEMPDATA_VTABLE (BasicSoundTempData_vtable)
#define DRIVE_ON_TEMPDATA_VTABLE    (DriveOnSoundTempData_vtable)
#define CONTINUOUS_TEMPDATA_VTABLE  (ContinuousSoundTempData_vtable)
#define SOULTREE_TEMPDATA_VTABLE    (SoultreeSoundTempData_vtable)
#define AMBIENT_TEMPDATA_VTABLE     (AmbientSoundTempData_vtable)
#define BASIC_SOUND_VTABLE          ((void **)BasicSound_vtable)
#define SOULTREE_SOUND_VTABLE       (SoultreeSound_vtable)
#define TRIGGERED_SOUND_VTABLE      (TriggeredAnimObjectSound_vtable)
#define CONTINUOUS_SOUND_VTABLE     (ContinuousAnimObjectSound_vtable)
#define AMBIENT_SOUND_VTABLE        (AmbientSound_vtable)
#define AMBIENT_SOUNDS_VTABLE       (AmbientSounds_vtable)
#define CONTINUOUS_SOUNDS_VTABLE    (ContinuousAnimObjectSounds_vtable)
#define SOULTREE_SOUNDS_VTABLE      (SoultreeSounds_vtable)
#define COLLISION_SOUNDS_VTABLE     (CollisionSounds_vtable)
#define DRIVE_ON_SOUNDS_VTABLE      (DriveOnSounds_vtable)
#define INSTANCE_MASTER_TEMPDATA_VTABLE (InstanceMasterTempData_vtable)
#define STATIC_TEMPDATA_VTABLE      (StaticModelTempData_vtable)
#define STANDARD_TEMPDATA_VTABLE    (StandardStaticTempData_vtable)
#define PHYSICS_TEMPDATA_VTABLE     (PhysicsObjectTempData_vtable)
#define COLLISION_TEMPDATA_VTABLE   (CollisionObjectTempData_vtable)
#define BASIC_STATIC_VTABLE         (BasicStaticModel_vtable)
#define STANDARD_STATIC_VTABLE      (StandardStaticModel_vtable)
#define BASIC_COLLISION_VTABLE      (BasicCollisionObject_vtable)
#define PHYSICS_STATIC_VTABLE       (PhysicsObjectStaticModel_vtable)
#define STATIC_MODELS_VTABLE        (StaticModels_vtable)
#define COLLISION_OBJECTS_VTABLE    (CollisionObjects_vtable)
#define STATIC_MODELS_CREATION_VTABLE (StaticModelsCreation_vtable)
#define COLLISION_OBJECTS_CREATION_VTABLE (CollisionObjectsCreation_vtable)
#define TRIGGER_ACTION_CREATION_VTABLE (BasicTriggerActionCreation_vtable)  /* BasicTriggerActionCreation */
#define MIN(a, b)               ((a) < (b) ? (a) : (b))
#define MAX(a, b)               ((a) > (b) ? (a) : (b))
#define VCALL(o, vp, slot, T)   VIRTUAL_CALL(o, vp, slot, T)
#define TOYLIST_RELEASE(l)      (VIRTUAL_CALL(&((l))->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))( \
                                     &(l)->base))


/* the vector header (static initializer, not yet curated) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a73f0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7400 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7410 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7420 */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline Vec4 Cross3(const Vec4 *a, const Vec4 *b)
{
    Vec4 r;

    VEC4_SET(&r, a->y * b->z - a->z * b->y, a->z * b->x - a->x * b->z,
             a->x * b->y - a->y * b->x, 0.0f);
    return r;
}

/* v / |v|, w 0 (VU0 RSQRT) (inlined) */
static inline Vec4 Unit3(const Vec4 *v)
{
    float k = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    Vec4 r;

    VEC4_SET(&r, v->x * k, v->y * k, v->z * k, 0.0f);
    return r;
}

/* the placement up and look give at pos: the up squared to the look,
   rows side, up, look, pos (VU0, inlined) */
static inline void Mat_FromUpLook(Vec4 m[4], const Vec4 *pos, const Vec4 *up, const Vec4 *look)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *look;
    y = *up;
    VU0_BASIS_C(m, &x, &y, &z, pos, 0, 1);
}

/* src's first n characters (at most max) and a NUL (inlined) */
#define Str_CopyMax(dst, src, max) \
    do { \
    s32 n = strlen((src)); \
 \
    n = (n > (max)) ? (max) : n; \
    strncpy((dst), (src), n); \
    (dst)[n] = '\0'; \
    } while (0)

/* the same into a buffer of size bytes: the size in the count's variable
   first (a block: a do-while would align its branch target) */
#define Str_CopySize(dst, src, size) \
    { \
        s32 n = (size); \
        s32 len = strlen((src)); \
 \
        if (n - 1 < len) \
            len = n - 1; \
        n = len; \
        strncpy((dst), (src), n); \
        (dst)[n] = '\0'; \
    }

/* name's part before its '.' (50 characters at most) (inlined twice) */
static inline void Str_CopyStem(char *dst, const char *name)
{
    s32 n = strcspn(name, ".");

    n = (n < 0x32) ? n : 0x32;
    strncpy(dst, name, n);
    dst[n] = '\0';
}

/* ---- BasicScene: the trigger actions' sound callbacks ---- */

/* 0x001fb830 (172 B) a trigger's sound action (TriggerActionFn; data the
   SoundTriggerAction): on entry the voice plays, at the trigger when it is 3D (and
   only when it can be heard there), unless the scene's sounds are
   paused */
void Scene_PlayTriggerSound(CollisionObject *other, TriggerObject *trigger, void *data,
                            int entering)
{
    Vec4 vel;
    SoundTriggerAction *a;

    if (entering == 0)
        return;
    if (g_scene != NULL && g_scene->soundGroup->paused != 0)
        return;
    vel = s_origin;
    a = (SoundTriggerAction *)data;
    if (a->positional != 0) {
        if (AuralScape_Play3D(((Game *)g_gameConfig)->sound, a->voice, &trigger->position, &vel,
                              a->minDistance, a->maxDistance) != 0)
            VCALL(a->voice, vptr, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(a->voice, 4);
    } else {
        VCALL(a->voice, vptr, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(a->voice, 0);
    }
}

/* 0x001fb8e0 (80 B) a trigger's action (data the emitter's name): on entry
   the emitter of that name is disabled */
void Scene_DisableTriggerEmitter(CollisionObject *other, TriggerObject *trigger, void *data,
                                 int entering)
{
    SoundEmitter *e;

    if (entering != 0) {
        e = AuralScape_FindEmitter(((Game *)g_gameConfig)->sound, (const char *)data);
        if (e != NULL)
            VCALL(e, base.vptr, SE_SLOT_DISABLE, void (*)(SoundEmitter *))(e);
    }
}

/* s's last '.' (NULL without one) (inlined) */
static inline char *Str_LastDot(char *s)
{
    char *dot;

    return strrchr(s, '.');
}

/* name's extension cut off: the bytes from its last '.' cleared
   (inlined twice) */
static inline void Str_CutExtension(char *name)
{
    char *dot = Str_LastDot(name);

    if (dot != NULL)
        memset(dot, 0, strlen(dot));
}

/* delete[] of a new[]'d array of objects without dtors (its 16-byte
   header first) (inlined) */
static inline void DeleteArray(void *p)
{
    if (p != NULL && p != NULL)
        Mem_FreeUntagged((u8 *)p - 0x10);
}

/* path's extension made ext (added when it has none) (inlined) */
static inline void Str_SetExtension(char *path, const char *ext)
{
    char *dot = Str_LastDot(path);

    if (dot != NULL)
        strcpy(dot, ext);
    else
        strcat(path, ext);
}

/* path opened in a new ParameterBlock kept in member; when it does not
   open the block deleted, member NULL and 0 returned (a block, three
   times) */
#define SCENE_OPEN_FILE(member, path, line) \
    { \
        ParameterBlock *pb_ = (ParameterBlock *)Mem_New(0x440, kFile, line); \
 \
        if (pb_ != NULL) \
            pb_ = ParameterBlock_ctor(pb_); \
        (member) = pb_; \
        if (ParameterBlock_Open((member), path, 0) == 0) { \
            ParameterBlock_dtor((member), 1); \
            (member) = NULL; \
            return 0; \
        } \
    }

/* 0x001fb930 (8 B) the error hook (empty) */
void Scene_Unhandled(void)
{
}

/* a color as the scene files give it (0-255 each) */
typedef struct SceneColor {
    float r, g, b, a;
} SceneColor;

/* 0x001fb940 (520 B) "r,g,b,a" (0-255; the missing ones, or all for
   "undef" or nothing, 255) */
SceneColor Scene_ParseColor(char *s)
{
    SceneColor c;
    char *t;

    t = strtok(s, ",");
    if (t == NULL || strcmp(s, "undef") == 0) {
        c.r = c.g = c.b = c.a = 255.0f;
        return c;
    }
    c.r = (float)atoi(t);
    t = strtok(NULL, ",");
    if (t == NULL) {
        c.g = c.b = c.a = 255.0f;
        return c;
    }
    c.g = (float)atoi(t);
    t = strtok(NULL, ",");
    if (t == NULL) {
        c.b = c.a = 255.0f;
        return c;
    }
    c.b = (float)atoi(t);
    t = strtok(NULL, ",");
    if (t == NULL) {
        c.a = 255.0f;
        return c;
    }
    c.a = (float)atoi(t);
    return c;
}

/* ---- BasicScene: made, destroyed and loaded ---- */

/* 0x001fbb50 (608 B) cleared (slot 28), with a sound group of its own
   (a child); the scene (g_scene) */
BasicScene *BasicScene_ctor(BasicScene *volatile self, int active)
{
    PSXSoundGroup *group;
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = BASIC_SCENE_VTABLE;
    self->field_30 = 1;
    { BasicScene * s_ = self; VCALL(s_, base.vptr, SCENE_SLOT_CLEAR, void (*)(BasicScene *))(s_); }
    group = (PSXSoundGroup *)Mem_New(0x60, kFile, 0x8a);
    if (group != NULL)
        group = PSXSoundGroup_ctor(group, ((Game *)g_gameConfig)->sound->audio, 1);
    self->soundGroup = group;
    group = self->soundGroup;
    if (group != NULL)
        PSXSoundGroup_AssignSlot(group, -1);
    { BasicScene * s_ = self; GameObject_AddChild(&s_->base, (GameObject *)s_->soundGroup, 2); }
    for (i = 0; i < 12; i++) {
        self->shadowCasters[i] = NULL;
        self->shadowReceivers[i] = NULL;
        self->terrainShadows[i] = NULL;
    }
    self->shadowCount = 0;
    self->particleEmitterBase = 0;
    self->zoneColliders = NULL;
    self->skyMounts = NULL;
    return g_scene = self;
}

/* each zone's search list released and the array freed (inlined four
   times) */
static inline void Zones_Release(SearchList ***lists, s32 zones)
{
    SearchList *l;
    s32 i;

    if (*lists != NULL) {
        for (i = 0; i < zones; i++) {
            l = (*lists)[i];
            if (l != NULL)
                VIRTUAL_CALL(l, base.vptr, GO_SLOT_RELEASE, void (*)(SearchList *))(l);
        }
        Mem_FreeUntagged(*lists);
        *lists = NULL;
    }
}

/* each zone's search list released and the array freed (written out four
   times: the list and the count reread at each use) */
#define ZONES_RELEASE(lists, zones) \
    do { \
        if ((lists) != NULL) { \
            for (i = 0; i < (zones); i++) { \
                SearchList *l_ = (lists)[i]; \
                \
                if (l_ != NULL) \
                    VIRTUAL_CALL(l_, base.vptr, GO_SLOT_RELEASE, void (*)(SearchList *))(l_); \
            } \
            Mem_FreeUntagged(lists); \
            (lists) = NULL; \
        } \
    } while (0)

/* 0x001fbdb0 (1136 B) vtable slot 0: the .scn closed (slot 37) and what
   the scene owns freed (its lists are children); the strip libraries,
   lights, default placement and sound emitters go too */
BasicScene *BasicScene_dtor(BasicScene *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = BASIC_SCENE_VTABLE;
        VCALL(self, base.vptr, SCENE_SLOT_CLOSE, void (*)(BasicScene *))(self);
        if (self->start != NULL) {
            Mem_Delete(self->start);
            self->start = NULL;
        }
        if (self->zones != NULL) {
            __destroy_new_array(self->zones, (void *)ZoneInfo_dtor);
            self->zones = NULL;
        }
        if (self->portals != NULL) {
            if (self->portals != NULL)
                Mem_FreeUntagged((u8 *)self->portals - 0x10);
            self->portals = NULL;
        }
        if (self->environment != NULL) {
            EnvironmentInfo_dtor(self->environment, 1);
            self->environment = NULL;
        }
        if (self->fog != NULL) {
            Mem_Delete(self->fog);
            self->fog = NULL;
        }
        if (self->terrainZones != NULL) {
            Mem_Delete(self->terrainZones);
            self->terrainZones = NULL;
        }
        if (self->zoneModels != NULL) {
            Mem_FreeUntagged(self->zoneModels);
            self->zoneModels = NULL;
        }
        if (self->physicsObjects != NULL) {
            Mem_FreeUntagged(self->physicsObjects);
            self->physicsObjects = NULL;
        }
        if (self->physics != NULL) {
            ZonePhysics_dtor(self->physics, 1);
            self->physics = NULL;
        }
        if (g_stripLibraries != NULL) {
            StripLibraries_dtor(g_stripLibraries, 1);
            g_stripLibraries = NULL;
        }
        if (self->visSpaces != NULL) {
            Mem_FreeUntagged(self->visSpaces);
            self->visSpaces = NULL;
        }
        if (self->collSpaces != NULL) {
            Mem_FreeUntagged(self->collSpaces);
            self->collSpaces = NULL;
        }
        if (self->zoneColliders != NULL) {
            Mem_FreeUntagged(self->zoneColliders);
            self->zoneColliders = NULL;
        }
        g_outsideNode = NULL;
        if (self->skyCubes != NULL)
            Mem_FreeUntagged(self->skyCubes);               /* (not cleared) */
        ZONES_RELEASE(self->visStaticLists, self->zoneCount);
        ZONES_RELEASE(self->visDynamicLists, self->zoneCount);
        ZONES_RELEASE(self->collStaticLists, self->zoneCount);
        ZONES_RELEASE(self->collDynamicLists, self->zoneCount);
        if (self->cameraFacing != NULL) {
            TOYLIST_RELEASE(self->cameraFacing);
            self->cameraFacing = NULL;
        }
        if (self->cameraZones != NULL) {
            Mem_FreeUntagged(self->cameraZones);
            self->cameraZones = NULL;
        }
        if (self->sunFlares != NULL) {
            Mem_FreeUntagged(self->sunFlares);
            self->sunFlares = NULL;
        }
        LightManager_Clear(g_lightManager);
        if (g_defaultPlacement != NULL) {
            SearchPlacement_dtor(g_defaultPlacement, 1);
            g_defaultPlacement = NULL;
        }
        if (((Game *)g_gameConfig)->sound != NULL)
            AuralScape_DestroyAllEmitters(((Game *)g_gameConfig)->sound);
        if (self->fogFilters[0] != NULL)
            Mem_Delete(self->fogFilters[0]);
        if (self->fogFilters[1] != NULL)
            Mem_Delete(self->fogFilters[1]);
        if (self->fogFilters[2] != NULL)
            Mem_Delete(self->fogFilters[2]);
        if (self->fogFilters[3] != NULL)
            Mem_Delete(self->fogFilters[3]);
        if (self->fogFilters[4] != NULL)
            Mem_Delete(self->fogFilters[4]);
        g_scene = NULL;
        self->skyMounts = NULL;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001fc220 (208 B) vtable slot 95: the triggers' animated texture
   actions' materials set again */
void BasicScene_ReapplyMaterials(BasicScene *self)
{
    AnimatedTexMapTriggerAction *a;
    s32 i, j;

    if (self->triggers != NULL) {
        for (i = 0; i < self->triggers->count; i++) {
            for (j = 0; j < ((BasicTrigger *)self->triggers->items[i])->actionCount; j++) {
                a = (AnimatedTexMapTriggerAction *)((BasicTrigger *)self->triggers->items[i])->actions[j];
                if (a->base.kind == TRIGACT_ANIM_TEXMAP)
                    AnimTexMapRef_SetTexture(a->ref, a->textureName);
            }
        }
    }
}

/* 0x001fc2f0 (604 B) vtable slot 27: back to the start: the physics
   objects and animations reset, the triggers restarted, the animations
   they start stopped and the emitters they start or stop back as their
   group begins */
void BasicScene_Restart(BasicScene *self)
{
#define TRIGGER_(i)     ((BasicTrigger *)self->triggers->items[i])
#define ACTION_(i, j)   (TRIGGER_(i)->actions[j])
    s32 i, j, k, toy;

    if (self->physics != NULL)
        ZonePhysics_Reset(self->physics);
    if (self->animations != NULL)
        AnimationManager_Reset(self->animations);
    if (self->triggers != NULL) {
        VCALL(self->triggers, base.vptr, TOYLIST_SLOT_RESTART, void (*)(ToyList *, BasicScene *))(
            self->triggers, self);
        for (i = 0; i < self->triggers->count; i++) {
            for (j = 0; j < TRIGGER_(i)->actionCount; j++) {
                toy = -1;
                if (ACTION_(i, j)->kind == TRIGACT_ANIMATION) {
                    for (k = 0; k < self->animations->models->count && toy == -1; k++)
                        if (strcmp(((AnimationTriggerAction *)ACTION_(i, j))->animName,
                                   ((KeyFramedModel *)self->animations->models->items[k])->refName) == 0)
                            toy = k;
                    AnimationManager_Stop(self->animations, toy, 0);
                }
                if (ACTION_(i, j)->kind == TRIGACT_PARTICLES) {
                    ParticlesTriggerAction *pa;
                    SceneParticleEmitter *group;
                    GameObject *e;

                    pa = (ParticlesTriggerAction *)ACTION_(i, j);
                    group = (SceneParticleEmitter *)self->particleEmitters->items[pa->group - 1];
                    e = group->emitters[pa->instance - 1];
                    VCALL(e, vptr, PE_SLOT_RESET, void (*)(GameObject *))(e);
                    if (group->started != 0) {
                        VCALL(e, vptr, PE_SLOT_START, void (*)(GameObject *))(e);
                        VCALL(e, vptr, GO_SLOT_ACTIVATE, void (*)(GameObject *))(e);
                    } else {
                        VCALL(e, vptr, PE_SLOT_STOP, void (*)(GameObject *))(e);
                        VCALL(e, vptr, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(e);
                    }
                }
            }
        }
    }
}
#undef TRIGGER_
#undef ACTION_

/* 0x001fc550 (284 B) vtable slot 28: nothing loaded */
void BasicScene_Clear(BasicScene *self)
{
    s32 i;

    self->scn = NULL;
    self->sounds = NULL;
    self->dir[0] = '\0';
    self->name[0] = '\0';
    self->sceneName[0] = '\0';
    self->start = NULL;
    self->zoneCount = 0;
    self->zones = NULL;
    self->zone = 0;
    self->portalCount = 0;
    self->useEnvironmentNode = 0;
    BIT_OF(self->flags390, 0, 0) = 0;
    self->portals = NULL;
    self->environment = NULL;
    self->lights = NULL;
    self->fog = NULL;
    self->terrainZones = NULL;
    self->zoneModels = NULL;
    self->dynamicModels = NULL;
    self->particleEmitters = NULL;
    self->instanceMasters = NULL;
    self->instanceMasterCount = 0;
    self->cameraFacing = NULL;
    self->distanceFog = NULL;
    self->skyCubes = NULL;
    self->terrain = NULL;
    self->water = NULL;
    self->waterDisplacement = NULL;
    self->ecoSystem = NULL;
    self->particles = NULL;
    self->animations = NULL;
    self->triggers = NULL;
    self->cameraCount = 0;
    self->cameraZones = NULL;
    self->sunFlares = NULL;
    self->sunFlareCount = 0;
    self->physicsObjectCount = 0;
    self->physicsObjects = NULL;
    self->physicsRoot = NULL;
    self->spaces = NULL;
    self->visSpaces = NULL;
    self->collSpaces = NULL;
    self->visStaticLists = NULL;
    self->collStaticLists = NULL;
    self->visDynamicLists = NULL;
    self->collDynamicLists = NULL;
    for (i = 0; i < 5; i++)
        self->fogFilters[i] = NULL;
    BIT_OF(self->flags4f8, 0, 0) = 0;
    BIT_OF(self->flags4f8, 0, 1) = 0;
    self->ambientSounds = NULL;
    self->soultreeSounds = NULL;
    self->collisionSounds = NULL;
    self->driveOnSounds = NULL;
    self->cords = NULL;
}

/* 0x001fc670 (8 B) vtable slot 10 */
BasicScene *BasicScene_Self(BasicScene *self)
{
    return self;
}

/* 0x001fc680 (464 B) vtable slot 29: opens path's .scn: the name its
   part after the last '\\', the directory "tracks\\" and the rest; 1 when
   it opened */
int BasicScene_Open(BasicScene *self, const char *path)
{
    char scn[0x110];
    char buf[0x110];
    char *t, *last = NULL;

    Str_CopyMax(buf, path, 0x103);
    t = strtok(buf, "\\");
    while (t != NULL) {
        last = t;
        t = strtok(NULL, "\\");
    }
    snprintf(self->name, 0x104, "%s", last);
    Str_CopyMax(buf, path, 0x103);
    buf[strlen(buf) - strlen(last)] = '\0';
    snprintf(self->dir, 0x104, "%s%s%s", "", "tracks\\", buf);
    snprintf(scn, 0x104, "%s%s.scn", self->dir, self->name);
    VCALL(self, base.vptr, SCENE_SLOT_CLOSE_TOY, void (*)(BasicScene *))(self);
    SCENE_OPEN_FILE(self->scn, scn, 0x1d2)
    return 1;
}

/* a fog filter (inlined five times) */
static inline CamFilter *FogFilter_New(s32 line)
{
    CamFilter *f = (CamFilter *)Mem_New(0x14, kFile, line);

    if (f != NULL) {
        f->value = 1.0f;
        f->time = 0.1f;
        f->max = 3.4028235e38f;
        f->min = -3.4028235e38f;
        f->k = 1.0f;
    }
    return f;
}

/* four floats copied as one (4-byte aligned) */
struct SceneRGBA { float r, g, b, a; };

/* 0x001fc850 (1664 B) vtable slot 30: "SceneInfo" (the name, portals and
   zones), the player's start (slot 63), the environment, lights and fog,
   the zones, portals and the zones' physics; the instance masters,
   models and collision objects (slots 31-33); the fog filters when the
   zones' fogs differ; "Environment"'s ambient colour flash. 0 without a
   .scn */
int BasicScene_LoadInfo(BasicScene *self)
{
    char text[0x40];
    ZoneInfo *zone;
    s32 i;
    void *p;

    if (self->scn == NULL) {
        Scene_Unhandled();
        return 0;
    }
    ParameterBlock_SelectSection(self->scn, "SceneInfo");
    ParameterBlock_GetText(self->scn, "SceneName", self->sceneName, -1);
    ParameterBlock_GetInt(self->scn, "NumPortals", 0, &self->portalCount);
    ParameterBlock_GetInt(self->scn, "NumZones", 1, &self->zoneCount);
    ParameterBlock_GetInt(self->scn, "UseEnvironmentNode", 0, &self->useEnvironmentNode);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_START, int (*)(BasicScene *))(self);

    p = Mem_New(0x554, kFile, 0x1fc);
    if (p != NULL)
        p = EnvironmentInfo_ctor((EnvironmentInfo *)p);
    self->environment = (EnvironmentInfo *)p;
    if (VCALL(self->environment, vptr, 0x08,
              int (*)(EnvironmentInfo *, ParameterBlock *, s32))(self->environment, self->scn,
                                                                 self->zoneCount) == 0) {
        EnvironmentInfo_dtor(self->environment, 1);
        self->environment = NULL;
    }

    p = Mem_New(0x48, kFile, 0x203);
    if (p != NULL)
        p = Lights_ctor((Lights *)p, 1);
    self->lights = (Lights *)p;
    VCALL(self->lights, base.vptr, LIGHTS_SLOT_SET_ZONES, void (*)(Lights *, s32))(self->lights,
                                                                                  self->zoneCount);
    if (VCALL(self->lights, base.vptr, LIGHTS_SLOT_LOAD, int (*)(Lights *, ParameterBlock *))(
            self->lights, self->scn) == 0) {
        VIRTUAL_CALL(self->lights, base.vptr, GO_SLOT_RELEASE, void (*)(Lights *))(self->lights);
        self->lights = NULL;
    }

    p = Mem_New(0x1c, kFile, 0x20b);
    if (p != NULL)
        p = FogInfo_ctor((FogInfo *)p);
    self->fog = (FogInfo *)p;
    if (VCALL(self->fog, vptr, 0x08, int (*)(FogInfo *, ParameterBlock *))(self->fog,
                                                                          self->scn) == 0) {
        Mem_Delete(self->fog);
        self->fog = NULL;
    }

    if (self->zoneCount >= 1) {
        self->zones = (ZoneInfo *)__construct_new_array(
            Mem_Alloc(self->zoneCount * 0x160 + 0x10, kFile, 0x214), (void *)ZoneInfo_ctor,
            (void *)ZoneInfo_dtor, 0x160, self->zoneCount);
        for (i = 0; i < self->zoneCount; i++) {
            zone = &self->zones[i];
            VCALL(zone, vptr, 0x08, int (*)(ZoneInfo *, BasicScene *, ParameterBlock *, s32))(
                zone, self, self->scn, i + 1);
        }
    } else {
        /* one zone, not new[]'d (the dtor deletes it as an array, as the
           original) */
        zone = (ZoneInfo *)Mem_New(0x160, kFile, 0x21d);
        if (zone != NULL)
            zone = ZoneInfo_ctor(zone);
        self->zones = zone;
        VCALL(self->zones, vptr, 0x08, int (*)(ZoneInfo *, BasicScene *, ParameterBlock *, s32))(
            self->zones, self, self->scn, 0);
    }
    if (self->portalCount > 0) {
        self->portals = (PortalInfo *)__construct_new_array(
            Mem_Alloc(self->portalCount * 0x50 + 0x10, kFile, 0x225), (void *)PortalInfo_ctor,
            NULL, 0x50, self->portalCount);
        for (i = 0; i < self->portalCount; i++) {
            VCALL(&self->portals[i], vptr, 0x08, int (*)(PortalInfo *, ParameterBlock *, s32))(&self->portals[i],
                                                                                   self->scn,
                                                                                   i + 1);
        }
    }

    p = Mem_New(0x10, kFile, 0x22c);
    if (p != NULL)
        p = ZonePhysics_ctor((ZonePhysics *)p);
    self->physics = (ZonePhysics *)p;
    ZonePhysics_Init(self->physics, self->zoneCount);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_MASTERS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_MODELS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_COLLIDERS, void (*)(BasicScene *))(self);
    if (self->flags4f8 & 1) {
        self->fogFilters[0] = FogFilter_New(0x237);
        self->fogFilters[1] = FogFilter_New(0x238);
        self->fogFilters[2] = FogFilter_New(0x239);
        self->fogFilters[3] = FogFilter_New(0x23a);
        self->fogFilters[4] = FogFilter_New(0x23b);
    }

    ParameterBlock_SelectSection(self->scn, "Environment");
    if (ParameterBlock_GetFloat(self->scn, "AmbientColorFlashMinIdleTime", 0.0f,
                                &self->flashMinIdleTime) != 0) {
        BIT_OF(self->flags390, 0, 0) = 1;
        ParameterBlock_GetFloat(self->scn, "AmbientColorFlashIdleTime", 0.0f,
                                &self->flashIdleTime);
        self->flashIdle = self->flashIdleTime;
        ParameterBlock_GetFloat(self->scn, "AmbientColorFlashMinDuration", 0.0f,
                                &self->flashMinDuration);
        ParameterBlock_GetFloat(self->scn, "AmbientColorFlashDuration", 0.0f,
                                &self->flashDuration);
        self->flashLength = self->flashDuration;
        ParameterBlock_GetString(self->scn, "AmbientColorFlashColorRGB", "undef", text, -1);
        {
            SceneColor c = Scene_ParseColor(text);

            self->flashColor.x = c.r * 0.5f;
            self->flashColor.y = c.g * 0.5f;
            self->flashColor.z = c.b * 0.5f;
        }
        self->flashColor.w = 64.0f;
        self->flashTime = 0.0f;
    }
    return 1;
}

/* 0x001fced0 (300 B) vtable slot 31: the strip libraries (g_stripLibraries)
   and the instance masters' values ("InstanceMasters",
   "InstanceMaster<n>") */
void BasicScene_LoadInstanceMasters(BasicScene *self)
{
    char buf[0x110];
    StripLibraries *libs;
    InstanceMasterTempData *im;
    s32 i;

    libs = (StripLibraries *)Mem_New(0x120, kFile, 0x25c);
    if (libs != NULL)
        libs = StripLibraries_ctor(libs);
    g_stripLibraries = libs;
    ParameterBlock_SelectSection(self->scn, "InstanceMasters");
    ParameterBlock_GetInt(self->scn, "NumberOfInstanceMasters", 0, &self->instanceMasterCount);
    if (self->instanceMasterCount > 0)
        self->instanceMasters = (InstanceMasterTempData *)__construct_new_array(
            Mem_Alloc(self->instanceMasterCount * 0x108 + 0x10, kFile, 0x264),
            (void *)InstanceMasterTempData_ctor, NULL, 0x108, self->instanceMasterCount);
    for (i = 0; i < self->instanceMasterCount; i++) {
        snprintf(buf, 0x104, "InstanceMaster%d", i + 1);
        ParameterBlock_SelectSection(self->scn, buf);
        im = &self->instanceMasters[i];
        VCALL(im, vptr, TEMPDATA_SLOT_READ, int (*)(InstanceMasterTempData *, ParameterBlock *))(
            im, self->scn);
    }
}

/* 0x001fd000 (336 B) vtable slot 32: each zone's static models (NULL
   where there are none; the array freed when no zone has any) */
void BasicScene_LoadZoneModels(BasicScene *self)
{
    SceneCreation creation;
    SceneObjectList *l;
    s32 i, made;

    made = 0;
    creation.vptr = STATIC_MODELS_CREATION_VTABLE;
    self->zoneModels = (SceneObjectList **)Mem_Alloc(self->zoneCount << 2, kFile, 0x273);
    for (i = 0; i < self->zoneCount; i++) {
        l = (SceneObjectList *)Mem_New(0x38, kFile, 0x275);
        if (l != NULL)
            l = StaticModels_ctor(l, 1);
        self->zoneModels[i] = l;
        l = self->zoneModels[i];
        if (VCALL(l, base.vptr, OBJLIST_SLOT_LOAD,
                  int (*)(SceneObjectList *, ZonePhysics *, ParameterBlock *, ZoneInfo *,
                          SceneCreation *))(l, self->physics, self->scn, &self->zones[i],
                                            &creation) == 0) {
            VIRTUAL_CALL(&(self->zoneModels[i])->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
                &self->zoneModels[i]->base);
            self->zoneModels[i] = NULL;
        } else {
            made++;
        }
    }
    if (made == 0) {
        Mem_FreeUntagged(self->zoneModels);
        self->zoneModels = NULL;
    }
}

/* 0x001fd150 (336 B) vtable slot 33: each zone's collision objects (as
   the models) */
void BasicScene_LoadZoneColliders(BasicScene *self)
{
    SceneCreation creation;
    SceneObjectList *l;
    s32 i, made;

    made = 0;
    creation.vptr = COLLISION_OBJECTS_CREATION_VTABLE;
    self->zoneColliders = (SceneObjectList **)Mem_Alloc(self->zoneCount << 2, kFile, 0x289);
    for (i = 0; i < self->zoneCount; i++) {
        l = (SceneObjectList *)Mem_New(0x38, kFile, 0x28b);
        if (l != NULL)
            l = CollisionObjects_ctor(l, 1);
        self->zoneColliders[i] = l;
        l = self->zoneColliders[i];
        if (VCALL(l, base.vptr, OBJLIST_SLOT_LOAD,
                  int (*)(SceneObjectList *, ParameterBlock *, ZoneInfo *, SceneCreation *))(
                l, self->scn, &self->zones[i], &creation) == 0) {
            VIRTUAL_CALL(&(self->zoneColliders[i])->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
                &self->zoneColliders[i]->base);
            self->zoneColliders[i] = NULL;
        } else {
            made++;
        }
    }
    if (made == 0) {
        Mem_FreeUntagged(self->zoneColliders);
        self->zoneColliders = NULL;
    }
}

/* 0x001fd2a0 (128 B) vtable slot 34: the terrain zones; when there are
   any, their collision objects (slot 45) */
void BasicScene_LoadTerrainZones(BasicScene *self)
{
    TerrainZone *tz;

    if (self->terrainZones == NULL) {
        tz = (TerrainZone *)Mem_New(0x148, kFile, 0x29d);
        if (tz != NULL)
            tz = TerrainZone_ctor(tz);
        self->terrainZones = tz;
    }
    if (VCALL(self->terrainZones, vptr, 0x08, int (*)(TerrainZone *, ParameterBlock *))(
            self->terrainZones, self->scn) != 0)
        VCALL(self, base.vptr, SCENE_SLOT_TERRAIN_COLLISION, void (*)(BasicScene *))(self);
}

/* a toy list made when there is none, then loaded; released when it
   failed and holds nothing (inlined four times) */
#define TOYLIST_LOAD(field, ctor, line, pb)                                          \
    do {                                                                             \
        if ((field) == NULL) {                                                       \
            ToyList *l_ = (ToyList *)Mem_New(0x38, kFile, (line));                   \
            if (l_ != NULL)                                                          \
                l_ = (ctor)(l_, 1);                                                  \
            (field) = l_;                                                            \
        }                                                                            \
        if (VCALL((field), base.vptr, TOYLIST_SLOT_LOAD,                             \
                  int (*)(ToyList *, ParameterBlock *))((field), (pb)) == 0 &&       \
            (field)->count == 0) {                                                   \
            TOYLIST_RELEASE(field);                                                  \
            (field) = NULL;                                                          \
        }                                                                            \
    } while (0)

/* 0x001fd320 (140 B) vtable slot 35: the dynamic models (toys) */
void BasicScene_LoadDynamicModels(BasicScene *self)
{
    TOYLIST_LOAD(self->dynamicModels, DynamicModels_ctor, 0x2a8, self->scn);
}

/* a sound list made in member and loaded from the .aud; released and
   member NULL when it fails (a block over the member, four times) */
#define SCENE_LOAD_SOUNDS(member, T, ctor, size, line) \
    { \
        void *p_ = Mem_New(size, kFile, line); \
 \
        if (p_ != NULL) \
            p_ = ctor((T *)p_, 1); \
        (member) = (T *)p_; \
        if (VCALL(&(member)->base, vptr, SOUNDLIST_SLOT_LOAD, \
                  int (*)(GameObject *, ParameterBlock *))(&(member)->base, self->sounds) == 0) { \
            VIRTUAL_CALL(&(member)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))( \
                &(member)->base); \
            (member) = NULL; \
        } \
    }

/* 0x001fd3b0 (412 B) vtable slot 59: the .aud's sound lists (ambient,
   soultree, collision and drive-on sounds), then the collision sounds'
   materials (slot 60) */
void BasicScene_LoadSoundLists(BasicScene *self)
{
    SCENE_LOAD_SOUNDS(self->ambientSounds, SoundList, AmbientSounds_ctor, 0x38, 0x2b5)
    SCENE_LOAD_SOUNDS(self->soultreeSounds, SoundList, SoultreeSounds_ctor, 0x40, 699)
    SCENE_LOAD_SOUNDS(self->collisionSounds, SoundList, CollisionSounds_ctor, 0x38, 0x2c1)
    SCENE_LOAD_SOUNDS(self->driveOnSounds, DriveOnSounds, DriveOnSounds_ctor, 0x40, 0x2c7)
    VCALL(self, base.vptr, SCENE_SLOT_SOUND_MATERIALS, void (*)(BasicScene *))(self);
}

/* the temp data of zone z's c-th collision object (both from 1) */
#define ZONE_COLLIDER_DATA(self, z, c)     (((BasicCollisionObject *)(self)->zoneColliders[(z) - 1]->items[(c) - 1])->data)

/* 0x001fd550 (584 B) vtable slot 60: the .aud's collision materials
   ("Sounds", "CollisionObjectsMaterial<m>", "Material<m>-Object<o>"): the
   collision objects named get material m, the others the default one
   when they have none */
void BasicScene_LoadSoundMaterials(BasicScene *self)
{
    char key[0x100];
    char name[0x104];
    s32 materials, def, objects;
    s32 m, o, z, c;

    materials = 0;
    def = 0;
    objects = 0;
    ParameterBlock_SelectSection(self->sounds, "Sounds");
    ParameterBlock_GetInt(self->sounds, "NumMaterials", 0, &materials);
    ParameterBlock_GetInt(self->sounds, "DefaultMaterial", 0, &def);
    for (m = 1; m <= materials; m++) {
        snprintf(key, 0x100, "CollisionObjectsMaterial%d", m);
        ParameterBlock_SelectSection(self->sounds, key);
        ParameterBlock_GetInt(self->sounds, "NumCollisionObjects", 0, &objects);
        for (o = 1; o <= objects; o++) {
            snprintf(key, 0x100, "Material%d-Object%d", m, o);
            ParameterBlock_SelectSection(self->sounds, key);
            ParameterBlock_GetString(self->sounds, "OBJ", "", name, -1);
            for (z = 1; z <= self->zoneCount; z++) {
                for (c = 1; c <= self->zoneColliders[z - 1]->count; c++) {
                    if (stricmp(name, ZONE_COLLIDER_DATA(self, z, c)->base.name) == 0)
                        ZONE_COLLIDER_DATA(self, z, c)->soundMaterial = m;
                    else if (def != 0 && ZONE_COLLIDER_DATA(self, z, c)->soundMaterial == 0)
                        ZONE_COLLIDER_DATA(self, z, c)->soundMaterial = def;
                }
            }
        }
    }
}

/* 0x001fd7a0 (740 B) vtable slot 61: the same materials for the toys:
   a character toy's collision objects, a car toy's mesh */
void BasicScene_LoadToyMaterials(BasicScene *self)
{
    char key[0x100];
    char name[0x104];
    s32 m, o, i;
    BasicDynamicModel *t;
    KeyFramedModel *kf;
    ProceduralModel *pm;
    s32 k;
    s32 materials, def, objects;

    materials = 0;
    def = 0;
    objects = 0;
    if (self->dynamicModels == NULL)
        return;
    ParameterBlock_SelectSection(self->sounds, "Sounds");
    ParameterBlock_GetInt(self->sounds, "NumMaterials", 0, &materials);
    ParameterBlock_GetInt(self->sounds, "DefaultMaterial", 0, &def);
    for (m = 1; m <= materials; m++) {
        snprintf(key, 0x100, "CollisionObjectsMaterial%d", m);
        ParameterBlock_SelectSection(self->sounds, key);
        ParameterBlock_GetInt(self->sounds, "NumCollisionObjects", 0, &objects);
        for (o = 1; o <= objects; o++) {
            snprintf(key, 0x100, "Material%d-Object%d", m, o);
            ParameterBlock_SelectSection(self->sounds, key);
            ParameterBlock_GetString(self->sounds, "OBJ", "", name, -1);
            for (i = 0; i < self->dynamicModels->count; i++) {
                t = (BasicDynamicModel *)self->dynamicModels->items[i];
                kf = (KeyFramedModel *)t;
                pm = (ProceduralModel *)t;
                if (t->kind == TOY_KEYFRAMED && kf->character != NULL && kf->character->colliders != NULL) {
                    if (stricmp(name, kf->refName) == 0) {
                        for (k = 0; k < kf->character->colliderCount; k++)
                            kf->character->colliders[k]->field_85 = (u8)m;
                    } else if (def != 0 && kf->character->colliders[0]->field_85 == 0) {
                        for (k = 0; k < kf->character->colliderCount; k++)
                            kf->character->colliders[k]->field_85 = (u8)def;
                    }
                }
                if (t->kind == TOY_PROCEDURAL && pm->car != NULL && pm->car->name != NULL) {
                    if (stricmp(name, pm->car->name) == 0) {
                        pm->car->mesh->field_85 = (u8)m;
                    } else if (def != 0) {
                        if (pm->car->mesh->field_85 == 0)
                            pm->car->mesh->field_85 = (u8)def;
                    }
                }
            }
        }
    }
}

/* 0x001fda90 (160 B) vtable slot 40: the triggers (made when there are
   none) and their actions */
void BasicScene_LoadTriggers(BasicScene *self)
{
    SceneCreation creation;
    ToyList *l;

    if (self->triggers == NULL) {
        l = (ToyList *)Mem_New(0x38, kFile, 0x353);
        if (l != NULL)
            l = Triggers_ctor(l, 1);
        self->triggers = l;
    }
    creation.vptr = TRIGGER_ACTION_CREATION_VTABLE;
    if (VCALL(self->triggers, base.vptr, TOYLIST_SLOT_LOAD,
              int (*)(ToyList *, BasicScene *, ParameterBlock *, SceneCreation *, s32))(
            self->triggers, self, self->scn, &creation, 0) == 0) {
        TOYLIST_RELEASE(self->triggers);
        self->triggers = NULL;
    }
}

/* 0x001fdb30 (352 B) vtable slot 41: the physics objects' values
   ("PhysicsObjects", "PhysicsObject<n>"), after those already read */
void BasicScene_LoadPhysicsObjects(BasicScene *self)
{
    char buf[0x10c];
    PhysicsObjectTempData *d;
    s32 n, i, end;

    ParameterBlock_SelectSection(self->scn, "PhysicsObjects");
    ParameterBlock_GetInt(self->scn, "NumberOfPhysicsObjects", 0, &n);
    if (n <= 0)
        return;
    if (self->physicsObjects == NULL) {
        self->physicsObjectCount = n;
        end = self->physicsObjectCount;
        i = 0;
        self->physicsObjects = (PhysicsObjectTempData **)Mem_Alloc(self->physicsObjectCount << 2,
                                                                   kFile, 0x36d);
    } else {
        i = self->physicsObjectCount;
        self->physicsObjectCount = i + n;
        end = self->physicsObjectCount;
        self->physicsObjects = (PhysicsObjectTempData **)Mem_Realloc(
            self->physicsObjects, self->physicsObjectCount << 2, kFile, 0x373);
    }
    for (; i < end; i++) {
        snprintf(buf, 0x104, "PhysicsObject%d", i + 1);
        ParameterBlock_SelectSection(self->scn, buf);
        d = (PhysicsObjectTempData *)Mem_New(0x290, kFile, 0x37c);
        if (d != NULL)
            d = PhysicsObjectTempData_ctor(d);
        self->physicsObjects[i] = d;
        d = self->physicsObjects[i];
        VCALL(&d->base, vptr, TEMPDATA_SLOT_READ_KIND,
              int (*)(PhysicsObjectTempData *, ParameterBlock *))(d, self->scn);
    }
}

/* 0x001fdc90 (548 B) vtable slot 42: "StaticModelParams": the standard
   models named ("Model<n>"'s "SLT", without its extension) receive
   shadows or not ("AllowShadowReceiving") */
void BasicScene_LoadStaticModelParams(BasicScene *self)
{
    char buf[0x110];
    char name[0x108];
    s32 n, allow, i, z, j;
    SceneObjectList *l;
    StandardStaticModel *m;

    if (self->zoneModels != NULL) {
        ParameterBlock_SelectSection(self->scn, "StaticModelParams");
        ParameterBlock_GetInt(self->scn, "NumberOfStaticModelParams", 0, &n);
        for (i = 0; i < n; i++) {
            snprintf(buf, 0x104, "Model%d", i + 1);
            ParameterBlock_SelectSection(self->scn, buf);
            ParameterBlock_GetString(self->scn, "SLT", "", name, -1);
            Str_CutExtension(name);
            ParameterBlock_GetInt(self->scn, "AllowShadowReceiving", 1, &allow);
            for (z = 0; z < self->zoneCount; z++) {
                l = self->zoneModels[z];
                for (j = 0; j < l->count; j++) {
                    m = (StandardStaticModel *)l->items[j];
                    if (m != NULL && m->base.type == STATIC_STANDARD
                        && stricmp(m->data->base.name, name) == 0)
                        m->data->base.shadowReceiver = allow;
                }
            }
        }
    }
}

/* 0x001fdec0 (64 B) vtable slot 43: the triggers' second load (slot 28)
   from the file */
void BasicScene_ReadTriggers(BasicScene *self)
{
    ToyList *l = self->triggers;

    if (l != NULL)
        VCALL(l, base.vptr, TOYLIST_SLOT_CREATE, void (*)(ToyList *, ParameterBlock *))(l,
                                                                                       self->scn);
}

/* 0x001fdf00 (64 B) vtable slot 37: the .scn (or .toy) closed */
void BasicScene_Close(BasicScene *self)
{
    if (self->scn != NULL) {
        ParameterBlock_dtor(self->scn, 1);
        self->scn = NULL;
    }
}

/* 0x001fdf40 (304 B) vtable slot 38: opens the directory's toy file name
   (its extension made ".toy"); 1 when it opened */
int BasicScene_OpenToy(BasicScene *self, const char *name)
{
    char path[0x110];

    snprintf(path, 0x104, "%s%s", self->dir, name);
    Str_SetExtension(path, ".toy");
    VCALL(self, base.vptr, SCENE_SLOT_CLOSE_TOY, void (*)(BasicScene *))(self);
    SCENE_OPEN_FILE(self->scn, path, 0x3ce)
    return 1;
}

/* 0x001fe070 (272 B) vtable slot 39: the toy file's contents: the terrain
   zones, toys, triggers, physics objects, cameras, sun flares, particle
   emitters, cords, camera facing objects, slot 50 and the static models'
   parameters. 0 when no file is open */
int BasicScene_LoadToy(BasicScene *self)
{
    if (self->scn == NULL)
        return 0;
    if (!(self->particleEmitters == NULL))
        self->particleEmitterBase = self->particleEmitters->count;
    else
        self->particleEmitterBase = 0;
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_TERRAIN_ZONES, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_DYNAMIC_MODELS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_TRIGGERS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_PHYSICS_OBJECTS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_CAMERAS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_SUN_FLARES, void (*)(BasicScene *, s32))(self, 0);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_EMITTERS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_CORDS, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_CAMERA_FACING, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_EXTRA, void (*)(BasicScene *))(self);
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_MODEL_PARAMS, void (*)(BasicScene *))(self);
    return 1;
}

/* 0x001fe180 (1344 B) vtable slot 46: the sun flares ("SunFlares",
   "SunFlare<n>"), after those already made: the texture, retrieve
   material ("flarezretrieve"), scales, size (128 x 128), vertex colour
   and direction ("LightDirection", else from "Position" to
   "TargetPosition"); with "Saturation" the colours it saturates between,
   the same for all zones or per zone. flag goes to each flare. (The
   scales are read without defaults: a missing one keeps the last
   flare's, as the original.) */
void BasicScene_LoadSunFlares(BasicScene *self, s32 flag)
{
    char texture[0x110];
    char material[0x110];
    char minText[0x40];
    char maxText[0x40];
    char text[0x40];
    char key[0x40];
    char section[0x40];
    float minColor[4];
    float maxColor[4];
    float color[4];
    Vec4 dir;
    Vec4 pos;
    Vec4 target;
    Vec4 down;
    s32 saturation;
    float minScale, maxScale;
    s32 n, width, height, end, first, i, z;
    int haveMin, haveMax;
    SunFlare *flare;

    saturation = 0;
    Vec4_Default(&dir);
    Vec4_Default(&pos);
    Vec4_Default(&target);
    VEC4_SET(&down, 0.0f, -1.0f, 0.0f, 1.0f);   /* not used */
    ParameterBlock_SelectSection(self->scn, "SunFlares");
    ParameterBlock_GetInt(self->scn, "NumberOfSunFlares", 0, &n);
    if (!(n <= 0)) {
        if (self->sunFlares == NULL) {
            self->sunFlareCount = n;
            end = self->sunFlareCount;
            first = 0;
            self->sunFlares = (SunFlare **)Mem_Alloc(end << 2, kFile, 0x42d);
        } else {
            first = self->sunFlareCount;
            self->sunFlareCount = first + n;
            end = self->sunFlareCount;
            self->sunFlares = (SunFlare **)Mem_Realloc(self->sunFlares, end << 2, kFile, 0x433);
        }
        for (i = first; i < end; i++) {
            snprintf(section, 0x40, "SunFlare%d", i + 1);
            if (ParameterBlock_SelectSection(self->scn, section) == 0)
                continue;
            ParameterBlock_GetText(self->scn, "TextureMap", texture, -1);
            ParameterBlock_GetString(self->scn, "RetrieveMaterial", "flarezretrieve", material, -1);
            ParameterBlock_ReadInt(self->scn, "Saturation", &saturation);
            ParameterBlock_ReadFloat(self->scn, "MinScale", &minScale);
            ParameterBlock_ReadFloat(self->scn, "MaxScale", &maxScale);
            ParameterBlock_GetInt(self->scn, "Width", 0x80, &width);
            ParameterBlock_GetInt(self->scn, "Height", 0x80, &height);
            ParameterBlock_GetString(self->scn, "VertexColor", "128,128,128", text, -1);
            *(SceneColor *)color = Scene_ParseColor(text);
            if (ParameterBlock_GetVector(self->scn, "LightDirection", &s_origin.x, &dir.x) == 0) {
                ParameterBlock_GetVector(self->scn, "Position", &s_axisY.x, &pos.x);
                ParameterBlock_GetVector(self->scn, "TargetPosition", &s_origin.x, &target.x);
                dir = Vec4Diff(target, pos);
            }
            flare = (SunFlare *)Mem_New(0xa0, kFile, 1099);
            if (flare != NULL)
                flare = SunFlare_ctor(flare, 1);
            self->sunFlares[i] = flare;
            SunFlare_Init(self->sunFlares[i], texture, material, &dir, minScale, maxScale, width, height,
                          self->zoneCount, color, flag);
            if (saturation == 0)
                continue;
            haveMin = ParameterBlock_GetText(self->scn, "SaturationMinColor", minText, -1);
            haveMax = ParameterBlock_GetText(self->scn, "SaturationMaxColor", maxText, -1);
            if (haveMin != 0 && haveMax != 0) {
                *(SceneColor *)minColor = Scene_ParseColor(minText);
                *(SceneColor *)maxColor = Scene_ParseColor(maxText);
                for (z = 0; z < self->zoneCount; z++)
                    SunFlare_SetSaturation(self->sunFlares[i], minColor, maxColor, z);
            } else {
                for (z = 0; z < self->zoneCount; z++) {
                    snprintf(key, 0x40, "%s%d", "SaturationMinColorForZone", z + 1);
                    ParameterBlock_GetText(self->scn, key, minText, -1);
                    *(SceneColor *)minColor = Scene_ParseColor(minText);
                    snprintf(key, 0x40, "%s%d", "SaturationMaxColorForZone", z + 1);
                    ParameterBlock_GetText(self->scn, key, maxText, -1);
                    *(SceneColor *)maxColor = Scene_ParseColor(maxText);
                    SunFlare_SetSaturation(self->sunFlares[i], minColor, maxColor, z);
                }
            }
        }
    }
}

/* 0x001fe6c0 (140 B) vtable slot 47: the particle emitters */
void BasicScene_LoadParticleEmitters(BasicScene *self)
{
    TOYLIST_LOAD(self->particleEmitters, ParticleEmitters_ctor, 0x46d, self->scn);
}

/* 0x001fe750 (140 B) vtable slot 48: the segmented cords */
void BasicScene_LoadCords(BasicScene *self)
{
    TOYLIST_LOAD(self->cords, SegmentedCords_ctor, 0x47a, self->scn);
}

/* 0x001fe7e0 (96 B) vtable slot 49: the camera facing objects */
void BasicScene_LoadCameraFacing(BasicScene *self)
{
    ToyList *l;

    if (self->cameraFacing == NULL) {
        l = (ToyList *)Mem_New(0x38, kFile, 0x487);
        if (l != NULL)
            l = CameraFacingObjects_ctor(l, 1);
        self->cameraFacing = l;
    }
    CameraFacingObjects_Load(self->cameraFacing, self->scn);
}

/* 0x001fe840 (304 B) vtable slot 44: the cut-scene cameras' first zones
   ("CSCameras", "CSCamera<n>"'s "InitialZone"), after those already
   read */
void BasicScene_LoadCameras(BasicScene *self)
{
    char buf[0x4c];
    s32 n, end, i;

    ParameterBlock_SelectSection(self->scn, "CSCameras");
    ParameterBlock_GetInt(self->scn, "NumberOfCameras", 0, &n);
    if (n <= 0)
        return;
    if (self->cameraZones != NULL) {
        i = self->cameraCount;
        self->cameraCount = i + n;
        end = self->cameraCount;
        self->cameraZones = (s32 *)Mem_Realloc(self->cameraZones, self->cameraCount << 2, kFile,
                                               0x49e);
    } else {
        self->cameraCount = n;
        i = 0;
        end = n;
        self->cameraZones = (s32 *)Mem_Alloc(self->cameraCount << 2, kFile, 0x4a4);
    }
    for (; i < end; i++) {
        snprintf(buf, 0x40, "CSCamera%d", i + 1);
        ParameterBlock_SelectSection(self->scn, buf);
        ParameterBlock_GetInt(self->scn, "InitialZone", 1, &self->cameraZones[i]);
    }
}

/* 0x001fe970 (520 B) vtable slot 45: "TerrainZoneCollision": the collision
   objects named ("ZoneCollisionObject<n>"'s "OBJ", without its
   extension) belong to terrain zone "TerrainZone" (their material, from
   0) */
void BasicScene_LoadTerrainZoneCollision(BasicScene *self)
{
    char buf[0x110];
    char name[0x108];
    BasicCollisionObject *o;
    s32 n, zone, i, z, j;

    ParameterBlock_SelectSection(self->scn, "TerrainZoneCollision");
    ParameterBlock_GetInt(self->scn, "NumCollisionObjects", 0, &n);
    for (i = 0; i < n; i++) {
        snprintf(buf, 0x104, "ZoneCollisionObject%d", i + 1);
        ParameterBlock_SelectSection(self->scn, buf);
        ParameterBlock_GetString(self->scn, "OBJ", "", name, -1);
        Str_CutExtension(name);
        ParameterBlock_GetInt(self->scn, "TerrainZone", 0, &zone);
        zone--;
        for (z = 0; z < self->zoneCount; z++) {
            for (j = 0; j < self->zoneColliders[z]->count; j++) {
                o = (BasicCollisionObject *)self->zoneColliders[z]->items[j];
                if (stricmp(name, o->data->base.name) == 0)
                    o->data->material = zone;
            }
        }
    }
}

/* 0x001feb80 (8 B) vtable slot 50: nothing more in the toy file */
void BasicScene_LoadExtra(BasicScene *self)
{
}

/* 0x001feb90 (48 B) vtable slot 51: the triggers made */
void BasicScene_CreateTriggers(BasicScene *self)
{
    if (self->triggers != NULL)
        Triggers_Create(self->triggers, self);
}

/* 0x001febc0 (64 B) vtable slot 52: the triggers' toys found */
void BasicScene_BindTriggers(BasicScene *self)
{
    if (self->triggers != NULL && self->dynamicModels != NULL)
        Triggers_BindModels(self->triggers, self->dynamicModels);
}

/* 0x001fec00 (8 B) vtable slot 53: a trigger the player is not to set
   off (nothing here) */
void BasicScene_IgnorePlayer(BasicScene *self, struct BasicTrigger *trigger)
{
}

/* 0x001fec10 (8 B) vtable slot 54: one the AI is not to (nothing here) */
void BasicScene_IgnoreAI(BasicScene *self, struct BasicTrigger *trigger)
{
}

/* 0x001fec20 (144 B) vtable slot 55: *trigger paired with every car
   toy's ray mesh */
void BasicScene_PairTrigger(BasicScene *self, TriggerObject **trigger)
{
    BasicDynamicModel *t;
    s32 i;

    for (i = 0; i < self->dynamicModels->count; i++) {
        t = (BasicDynamicModel *)self->dynamicModels->items[i];
        if (t->kind == TOY_PROCEDURAL)
            TriggerObject_AddPair(*trigger, ((ProceduralModel *)t)->car->rayMesh);
    }
}

/* 0x001fecb0 (64 B) vtable slot 56: the toy file (or .scn) closed */
void BasicScene_CloseToy(BasicScene *self)
{
    if (self->scn != NULL) {
        ParameterBlock_dtor(self->scn, 1);
        self->scn = NULL;
    }
}

/* 0x001fecf0 (288 B) vtable slot 57: opens the directory's "<name>.aud"
   (the sounds); 1 when it opened */
int BasicScene_OpenSounds(BasicScene *self, const char *name)
{
    char path[0x110];

    snprintf(path, 0x104, "%s%s.aud", self->dir, name);
    Str_SetExtension(path, ".aud");
    SCENE_OPEN_FILE(self->sounds, path, 0x513)
    return 1;
}

/* 0x001fee10 (64 B) vtable slot 58: the sound lists (slot 59) when the
   .aud is open */
int BasicScene_LoadSounds(BasicScene *self)
{
    if (self->sounds == NULL)
        return 0;
    VCALL(self, base.vptr, SCENE_SLOT_LOAD_SOUND_LISTS, void (*)(BasicScene *))(self);
    return 1;
}

/* 0x001fee50 (64 B) vtable slot 62: the .aud closed (the .scn's pointer
   cleared, not its own: as the original) */
void BasicScene_CloseSounds(BasicScene *self)
{
    if (self->sounds != NULL) {
        ParameterBlock_dtor(self->sounds, 1);
        self->scn = NULL;
    }
}

/* 0x001fee90 (128 B) vtable slot 63: the player's start ("SceneInfo");
   1 when it was read */
int BasicScene_LoadStart(BasicScene *self)
{
    PlayerStart *s;
    int ok;

    s = (PlayerStart *)Mem_New(0x30, kFile, 0x537);
    if (s != NULL)
        s = PlayerStart_ctor(s);
    self->start = s;
    if (VCALL(self->start, vptr, 0x08, int (*)(PlayerStart *, ParameterBlock *))(self->start,
                                                                                self->scn) == 0) {
        Mem_Delete(self->start);
        self->start = NULL;
        return 0;
    }
    return 1;
}

/* ---- BasicScene: the spaces and objects made ---- */

/* the global visibility quad tree made over a box at minCell (a block,
   three times; the eco system's passes its top and cell as locals) */
#define SCENE_NEW_TREE(minX, minY, minZ, maxX, maxY, maxZ, minCell, line) \
    { \
        VisibilityQuadTree *t_ = (VisibilityQuadTree *)Mem_New(0x8c8, kFile, line); \
 \
        if (t_ != NULL) \
            t_ = VisibilityQuadTree_ctor(t_); \
        g_visibilityQuadTree = t_; \
        if (VisibilityQuadTree_Init(t_, minX, minY, minZ, maxX, maxY, maxZ, minCell) == NULL) \
            Scene_Unhandled(); \
    }

/* a search list of 0x400 slots a block (inlined five times) */
static inline SearchList *Scene_NewList(s32 line)
{
    SearchList *l = (SearchList *)Mem_New(0x50, kFile, line);

    if (l != NULL)
        l = SearchList_ctor(l, 0x400);
    return l;
}

/* a search method's reference dropped (slot 2) */
#define METHOD_RELEASE(m)       (VIRTUAL_CALL((m), vptr, GO_SLOT_RELEASE, void (*)(SearchMethod *))(m))

/* the bare delete[] of such an array: one null test (the statement
   without an if around it) (inlined) */
static inline void DeleteArrayBare(void *p)
{
    if (p != NULL)
        Mem_FreeUntagged((u8 *)p - 0x10);
}

/* 0x001fef10 (1568 B) vtable slot 64: the search spaces: a visibility and
   a collision node per zone (the zone's exclusions hidden from the
   first), the portals between them (to the light manager too; the
   portals' values freed), then one quad tree and list for a single
   zone searched by quad tree, else each zone's static and dynamic
   searches (slots 66, 67) and the environment's node (slot 65) when
   used; the default placement in the first zone's collision node */
int BasicScene_CreateSpaces(BasicScene *self)
{
    GameObject *root;
    SearchNode *n;
    s32 i, a, b;
    Portal *portal, *placed;
    SearchList *list;
    SearchPlacement *place;

    root = (GameObject *)Mem_New(0x30, kFile, 0x543);
    if (root != NULL)
        root = GameObject_ctor(root, 1);
    self->spaces = root;
    self->visSpaces = (SearchNode **)Mem_Alloc(self->zoneCount << 2, kFile, 0x544);
    self->collSpaces = (SearchNode **)Mem_Alloc(self->zoneCount << 2, kFile, 0x545);
    LightManager_Init(g_lightManager, self->zoneCount, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                      0.0f);
    for (i = 0; i < self->zoneCount; i++) {
        n = (SearchNode *)Mem_New(0xb0, kFile, 0x549);
        if (n != NULL)
            n = SearchNode_ctor(n, 1);
        self->visSpaces[i] = n;
        n = (SearchNode *)Mem_New(0xb0, kFile, 0x54a);
        if (n != NULL)
            n = SearchNode_ctor(n, 1);
        self->collSpaces[i] = n;
        self->visSpaces[i]->id = i;
        self->collSpaces[i]->id = i;
        if (self->zones[i].exclusionCount > 0)
            SearchNode_SetHidden(self->visSpaces[i], self->zones[i].exclusions,
                                 self->zones[i].exclusionCount);
    }
    if (self->portalCount > 0) {
        for (i = 0; i < self->portalCount; i++) {
            portal = (Portal *)Mem_New(0xd0, kFile, 0x559);
            if (portal != NULL)
                portal = Portal_ctor(portal, 1);
            placed = Portal_Setup(portal, self->portals[i].vertex);
            GameObject_AddChild(self->spaces, (GameObject *)placed, 0);
            a = self->portals[i].connect1 - 1;
            b = self->portals[i].connect2 - 1;
            SearchNode_AddPortal(self->visSpaces[a], self->visSpaces[b], portal);
            SearchNode_AddPortal(self->collSpaces[a], self->collSpaces[b], portal);
            SearchNode_AddPortal(self->visSpaces[b], self->visSpaces[a], portal);
            SearchNode_AddPortal(self->collSpaces[b], self->collSpaces[a], portal);
            if (g_lightManager != NULL)
                LightManager_Connect(g_lightManager, a, b, portal);
        }
        DeleteArrayBare(self->portals);
        self->portals = NULL;
    }
    if (self->zoneCount == 1 && self->zones[0].visStatic == SEARCH_QUADTREE
        && self->zones[0].visDynamic == SEARCH_QUADTREE) {
        SCENE_NEW_TREE(self->environment->xMin, -3.4028235e38f, self->environment->zMin,
                       self->environment->xMax, 3.4028235e38f, self->environment->zMax,
                       self->environment->minDivisionSize, 0x573);
        VisibilityQuadTree_SetSearchCapacity(g_visibilityQuadTree, 5000);
        list = Scene_NewList(0x581);
        self->visSpaces[0]->id = 0;
        self->collSpaces[0]->id = 0;
        SearchNode_SetMethod1(self->visSpaces[0], (SearchMethod *)g_visibilityQuadTree);
        SearchNode_SetMethod2(self->visSpaces[0], &list->base);
        SearchNode_SetMethod1(self->collSpaces[0], (SearchMethod *)g_visibilityQuadTree);
        SearchNode_SetMethod2(self->collSpaces[0], &list->base);
        GameObject_AddChild(self->spaces, &self->visSpaces[0]->base, 0);
        GameObject_AddChild(self->spaces, &self->collSpaces[0]->base, 0);
        METHOD_RELEASE((SearchMethod *)g_visibilityQuadTree);
        METHOD_RELEASE(&list->base);
    } else {
        self->visStaticLists = (SearchList **)Mem_Alloc(self->zoneCount << 2, kFile, 0x5a1);
        self->collStaticLists = (SearchList **)Mem_Alloc(self->zoneCount << 2, kFile, 0x5a2);
        self->visDynamicLists = (SearchList **)Mem_Alloc(self->zoneCount << 2, kFile, 0x5a3);
        self->collDynamicLists = (SearchList **)Mem_Alloc(self->zoneCount << 2, kFile, 0x5a4);
        for (i = 0; i < self->zoneCount; i++) {
            GameObject_AddChild(self->spaces, &self->visSpaces[i]->base, 0x400);
            GameObject_AddChild(self->spaces, &self->collSpaces[i]->base, 0);
            self->visStaticLists[i] = NULL;
            self->collStaticLists[i] = NULL;
            self->visDynamicLists[i] = NULL;
            self->collDynamicLists[i] = NULL;
            VCALL(self, base.vptr, SCENE_SLOT_STATIC_SPACES, int (*)(BasicScene *, s32))(self, i);
            VCALL(self, base.vptr, SCENE_SLOT_DYNAMIC_SPACES, int (*)(BasicScene *, s32))(self, i);
        }
        if (self->useEnvironmentNode != 0)
            VCALL(self, base.vptr, SCENE_SLOT_ENVIRONMENT_NODE, int (*)(BasicScene *))(self);
    }
    place = (SearchPlacement *)Mem_New(0x30, kFile, 0x5c0);
    if (place != NULL)
        place = SearchPlacement_ctor(place);
    g_defaultPlacement = place;
    g_defaultPlacement->node = self->collSpaces[0];
    g_defaultPlacement->method = (SearchMethod *)g_visibilityQuadTree;
    return 1;
}

/* 0x001ff530 (368 B) vtable slot 65: the environment's node
   (g_outsideNode), searched by the visibility quad tree (made over the
   environment when there is none) */
int BasicScene_CreateEnvironmentNode(BasicScene *self)
{
    SearchNode *n;
    int made;

    made = 0;
    if (g_visibilityQuadTree == NULL) {
        SCENE_NEW_TREE(self->environment->xMin, -3.4028235e38f, self->environment->zMin,
                       self->environment->xMax, 3.4028235e38f, self->environment->zMax,
                       96.0f, 0x5cc);
        VisibilityQuadTree_SetSearchCapacity(g_visibilityQuadTree, 5000);
        made = 1;
    }
    if (g_outsideNode == NULL) {
        n = (SearchNode *)Mem_New(0xb0, kFile, 0x5de);
        if (n != NULL)
            n = SearchNode_ctor(n, 1);
        g_outsideNode = n;
        g_outsideNode->id = 0;
        GameObject_AddChild(self->spaces, &g_outsideNode->base, 0);
    }
    SearchNode_SetMethod1(g_outsideNode, (SearchMethod *)g_visibilityQuadTree);
    SearchNode_SetMethod2(g_outsideNode, (SearchMethod *)g_visibilityQuadTree);
    if (made)
        METHOD_RELEASE((SearchMethod *)g_visibilityQuadTree);
    return 1;
}

/* a zone's search of a kind for node's slot: a list (kept in lists) or
   a quad tree over the zone. The tree initialised is the global one, not
   the zone's new tree (as the original). 0 for an unknown kind
   (inlined four times) */
#define ZONE_CREATE_SEARCH(self, zone, kind, node, set, lists, listLine, treeLine)  \
    if ((kind) == SEARCH_LIST) {                                                     \
        (lists)[zone] = Scene_NewList(listLine);                                     \
        set((node), &(lists)[zone]->base);                                           \
    } else if ((kind) == SEARCH_QUADTREE) {                                          \
        VisibilityQuadTree *t_ = (VisibilityQuadTree *)Mem_New(0x8c8, kFile, (treeLine)); \
                                                                                     \
        if (t_ != NULL)                                                              \
            t_ = VisibilityQuadTree_ctor(t_);                                        \
        { float cell_ = 96.0f; float hi_ = 3.4028235e38f; float lo_ = -3.4028235e38f; \
        if (VisibilityQuadTree_Init(g_visibilityQuadTree, (self)->zones[zone].xMin, lo_, \
                                    (self)->zones[zone].zMin, (self)->zones[zone].xMax, \
                                    hi_, (self)->zones[zone].zMax, cell_) == NULL) \
            Scene_Unhandled();                                                       \
        } \
        VisibilityQuadTree_SetSearchCapacity(t_, 1000);                              \
        set((node), (SearchMethod *)t_);                                             \
        METHOD_RELEASE((SearchMethod *)t_);                                          \
    } else {                                                                         \
        Scene_Unhandled();                                                           \
        return 0;                                                                    \
    }

/* 0x001ff6a0 (736 B) vtable slot 66: zone's static searches (the nodes'
   first methods) */
int BasicScene_CreateStaticSpaces(BasicScene *self, s32 zone)
{
    ZONE_CREATE_SEARCH(self, zone, self->zones[zone].visStatic, ((__typeof__(self->visSpaces[0]) *)self->visSpaces)[zone], SearchNode_SetMethod1, self->visStaticLists, 0x5f2, 0x5f7)
    ZONE_CREATE_SEARCH(self, zone, self->zones[zone].collStatic, self->collSpaces[zone], SearchNode_SetMethod1, self->collStaticLists, 0x613, 0x618)
    return 1;
}

/* 0x001ff980 (736 B) vtable slot 67: zone's dynamic searches (the nodes'
   second methods) */
int BasicScene_CreateDynamicSpaces(BasicScene *self, s32 zone)
{
    ZONE_CREATE_SEARCH(self, zone, self->zones[zone].visDynamic, ((__typeof__(self->visSpaces[0]) *)self->visSpaces)[zone], SearchNode_SetMethod2, self->visDynamicLists, 0x63a, 0x63f)
    ZONE_CREATE_SEARCH(self, zone, self->zones[zone].collDynamic, self->collSpaces[zone], SearchNode_SetMethod2, self->collDynamicLists, 0x65b, 0x660)
    return 1;
}

/* 0x001ffc60 (320 B) vtable slot 68: the lights made (children of the
   list) and each zone's sun ("DirectionalLightColorForZone<n>", none
   below -255) */
int BasicScene_CreateLights(BasicScene *self)
{
    Light *l;
    float *c;
    s32 i;
    s32 j;

    for (i = 0; i < self->lights->count; i++) {
        l = &self->lights->lights[i];
        VCALL(l, vptr, 0x0c, int (*)(Light *, s32, BasicScene *))(l, i, self);
        GameObject_AddChild(&self->lights->base, (GameObject *)self->lights->lights[i].emitter, 2);
    }
    for (j = 0; j < self->zoneCount; j++) {
        c = self->lights->zoneColors[j];
        if (c[0] >= -255.0f)
            LightManager_SetNodeSun(g_lightManager, j, c, &self->lights->zoneApply[j]);
        else
            LightManager_SetNodeSun(g_lightManager, j, NULL, &self->lights->zoneApply[j]);
    }
    return 1;
}

/* 0x001ffda0 (368 B) vtable slot 69: the distance fog from the fog's
   values (far 768 and near 64 for -1), its values then freed; 1 without
   any */
int BasicScene_CreateFog(BasicScene *self, float far, float near)
{
    FogInfo *f = self->fog;
    float r, g, b, a;
    Fog *fog;
    u32 color;

    if (f == NULL)
        return 1;
    a = f->color[3];
    r = f->color[0];
    g = f->color[1];
    b = f->color[2];
    color = (s32)b | ((s32)g << 8 | ((s32)a << 24 | (s32)r << 16));
    fog = (Fog *)Mem_New(0x68, kFile, 0x69d);
    if (fog != NULL)
        fog = Fog_ctor(fog, 1);
    self->distanceFog = fog;
    if (far == -1.0f)
        far = 768.0f;
    if (near == -1.0f)
        near = 64.0f;
    if (Fog_Init(self->distanceFog,
                 color, self->fog->visibility,
                 self->fog->haziness, far, near, 64.0f) == NULL) {
        Scene_Unhandled();
        VIRTUAL_CALL(&(self->distanceFog)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
            &self->distanceFog->base);
        self->distanceFog = NULL;
        return 0;
    }
    Mem_Delete(self->fog);
    self->fog = NULL;
    return 1;
}

/* 0x001fff10 (288 B) vtable slot 70: the environment's particles (its
   "ParticleTextureMap"; none for "none") */
int BasicScene_CreateParticles(BasicScene *self, s32 capacity, s32 useVu, s32 vuSlots,
                               s32 vuBatch, s32 vuCapacity)
{
    char texture[0x110];
    Particles *p;

    if (self->environment == NULL)
        return 1;
    if (strcmp(self->environment->particleTexture, "none") == 0)
        return 0;
    strcpy(texture, self->environment->particleTexture);
    p = (Particles *)Mem_New(0x1e0, kFile, 0x6cd);
    if (p != NULL)
        p = Particles_ctor(p, 1);
    self->particles = p;
    if (VCALL(self->particles, base.vptr, 0x74,
              Particles *(*)(Particles *, const char *, s32, s32, s32, s32, s32))(
            self->particles, texture, capacity, useVu, vuSlots, vuBatch, vuCapacity) == NULL) {
        VIRTUAL_CALL(&(self->particles)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
            &self->particles->base);
        self->particles = NULL;
        return 0;
    }
    return 1;
}

/* 0x00200030 (224 B) vtable slot 71: the instance masters (children,
   in the strip libraries by their model's name); their values freed */
int BasicScene_CreateInstanceMasters(BasicScene *self)
{
    s32 i;
    InstanceMaster *m;

    for (i = 0; i < self->instanceMasterCount; i++) {
        m = (InstanceMaster *)Mem_New(0x38, kFile, 0x6e7);
        if (m != NULL)
            m = PSXInstanceMaster_ctor(m, 1);
        PSXInstanceMaster_Load(m, self->instanceMasters[i].model);
        GameObject_AddChild(&self->base, &m->base, 0);
        StripLibraries_Add(g_stripLibraries, self->instanceMasters[i].model,
                           (struct StripLibrary *)m);
    }
    if (self->instanceMasters != NULL) {
        if (self->instanceMasters != NULL)
            Mem_FreeUntagged((u8 *)self->instanceMasters - 0x10);
        self->instanceMasters = NULL;
    }
    return 1;
}

/* 0x00200110 (224 B) vtable slot 72: each zone's static models made (the
   environment seen from the zone or not), then its physics models
   (slot 36) */
int BasicScene_CreateZoneModels(BasicScene *self)
{
    SceneObjectList *l;
    s32 i;

    if (self->zoneModels == NULL)
        return 1;
    for (i = 0; i < self->zoneCount; i++) {
        self->zone = i;
        self->visSpaces[i]->showOutside = BIT_OF(self->zones[i].flags, 0, 1);
        l = self->zoneModels[i];
        if (l->count > 0)
            StaticModels_Create(l, self);
        VCALL(self, base.vptr, SCENE_SLOT_CREATE_PHYSICS_MODELS, void (*)(BasicScene *))(self);
    }
    return 1;
}

/* 0x002001f0 (160 B) vtable slot 36: the current zone's physics models'
   slot 3 */
void BasicScene_CreatePhysicsModels(BasicScene *self)
{
    SceneObjectList *l;
    BasicStaticModel *m;
    s32 i;

    for (i = 0; (l = self->zoneModels[self->zone], i < l->count); i++) {
        m = (BasicStaticModel *)l->items[i];
        if (m->type == STATIC_PHYSICS_OBJECT)
            VCALL(m, vptr, STATICMODEL_SLOT_3, void (*)(BasicStaticModel *, BasicScene *))(m,
                                                                                          self);
    }
}

/* 0x00200290 (128 B) vtable slot 73: the toys made and the animation
   manager over them */
int BasicScene_CreateAnimations(BasicScene *self)
{
    AnimationManager *m;

    if (self->dynamicModels == NULL)
        return 1;
    m = (AnimationManager *)Mem_New(0x40, kFile, 0x71e);
    if (m != NULL)
        m = AnimationManager_ctor(m, 1);
    self->animations = m;
    VCALL(self->dynamicModels, base.vptr, TOYLIST_SLOT_CREATE2,
          void (*)(ToyList *, BasicScene *))(self->dynamicModels, self);
    AnimationManager_SetModels(self->animations, self->dynamicModels);
    return 1;
}

/* 0x00200310 (64 B) vtable slot 74: the particle emitters made */
int BasicScene_CreateParticleEmitters(BasicScene *self)
{
    ToyList *l = self->particleEmitters;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, TOYLIST_SLOT_CREATE, void (*)(ToyList *, BasicScene *))(l, self);
    return 1;
}

/* 0x00200350 (64 B) vtable slot 75: the cords made */
int BasicScene_CreateCords(BasicScene *self)
{
    ToyList *l = self->cords;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, TOYLIST_SLOT_CREATE, void (*)(ToyList *, BasicScene *))(l, self);
    return 1;
}

/* 0x00200390 (48 B) vtable slot 83: the camera facing objects made */
int BasicScene_CreateCameraFacing(BasicScene *self)
{
    if (self->cameraFacing != NULL)
        CameraFacingObjects_Create(self->cameraFacing, self);
    return 1;
}

/* 0x002003c0 (144 B) vtable slot 76: each zone's collision objects made */
int BasicScene_CreateColliders(BasicScene *self)
{
    SceneObjectList *l;
    s32 i;

    if (self->zoneColliders == NULL)
        return 1;
    for (i = 0; i < self->zoneCount; i++) {
        self->zone = i;
        l = self->zoneColliders[i];
        if (l->count > 0)
            VCALL(l, base.vptr, OBJLIST_SLOT_CREATE, int (*)(SceneObjectList *, BasicScene *))(
                l, self);
    }
    return 1;
}

/* 0x00200450 (512 B) vtable slot 77: the terrain ("TerrainFile" as .tri,
   else .tr2); 0 when neither exists, 1 without an environment */
int BasicScene_CreateTerrain(BasicScene *self)
{
    char path[0x110];
    Terrain *t;
    int found;

    if (self->environment == NULL)
        return 1;
    found = 0;
    snprintf(path, 0x104, "%s%s", self->dir, self->environment->terrainFile);
    Str_SetExtension(path, ".tri");
    if (File_Exists(g_fileReader, path) != 0)
        {
        found = 1;
    }
    else
        {
        Str_SetExtension(path, ".tr2");
        if (File_Exists(g_fileReader, path) != 0)
            found = 1;
    }
    if (found == 1) {
        t = (Terrain *)Mem_New(0xdc0, kFile, 0x77a);
        if (t != NULL)
            t = Terrain_ctor(t, 1);
        self->terrain = t;
        self->terrain = Terrain_Load(self->terrain, path, (void *)1, 8, NULL, 0, 0, 0, 8);
    }
    return found;
}

/* 0x00200650 (432 B) vtable slot 78: the water ("WaterFile"; none for
   "none"), size 120 at quality 0, else 90, with layers layers; the
   environment's node made first when there is no quad tree. 1 when there
   is water (or none wanted) */
int BasicScene_CreateWater(BasicScene *self, s32 quality, s32 layers)
{
    char path[0x110];
    PSXWater *w;
    float scale;
    s32 size;

    if (self->environment == NULL)
        return 1;
    if (strcmp(self->environment->waterFile, "none") == 0)
        return 1;
    switch (quality) {
    case 0:
        scale = 2.0f;
        size = 0x78;
        break;
    case 1:
        scale = 2.0f;
        size = 0x5a;
        break;
    case 2:
        scale = 2.0f;
        size = 0x5a;
        break;
    default:
    case 3:
    case 4:
        scale = 2.0f;
        size = 0x5a;
        break;
    }
    snprintf(path, 0x104, "%s%s", self->dir, self->environment->waterFile);
    if (File_Exists(g_fileReader, path) != 0) {
        if (g_visibilityQuadTree == NULL) {
            self->useEnvironmentNode = 1;
            VCALL(self, base.vptr, SCENE_SLOT_ENVIRONMENT_NODE, int (*)(BasicScene *))(self);
        }
        w = (PSXWater *)Mem_New(0x450, kFile, 0x7b1);
        if (w != NULL)
            w = PSXWater_ctor(w, 1);
        self->water = w;
        VCALL(self->water, water.base.vptr, 0x74,
              PSXWater *(*)(PSXWater *, const char *, void *, s32, s32, s32, float, float))(
            self->water, path, g_lightManager, layers, size, 0, scale, 1.0f);
    }
    if (self->water == NULL)
        return 0;
    return 1;
}

/* 0x00200800 (256 B) vtable slot 79: the water's displacement (the data
   directory's "baseDisplacement.tga"); 1 without water */
int BasicScene_CreateWaterDisplacement(BasicScene *self, s32 arg, s32 count)
{
    char texture[0x80];
    PSXWaterDisplacement *d;

    if (strcmp(self->environment->waterFile, "none") == 0)
        return 1;
    snprintf(texture, 0x80, "%sbaseDisplacement.tga", g_dataDir);
    d = (PSXWaterDisplacement *)Mem_New(0x360, kFile, 0x7ce);
    if (d != NULL)
        d = PSXWaterDisplacement_ctor(d);
    VCALL(d, base.base.vptr, 0x80,
          PSXWaterDisplacement *(*)(PSXWaterDisplacement *, PSXWater *, const char *, void *,
                                    const char *, s32, s32))(d, self->water, texture,
                                                             g_lightManager, "tracks\\", count,
                                                             arg);
    self->waterDisplacement = d;
    Water_SetDisplacement(&self->water->water, &d->base);
    if (!(self->waterDisplacement != NULL))
        return 0;
    return 1;
}

/* 0x00200900 (416 B) vtable slot 80: the eco system ("EcoFile", for
   "none" the scene's "<name>.est"); a single zone without a quad tree
   gets one over the environment, more zones the environment's node */
int BasicScene_CreateEcoSystem(BasicScene *self)
{
    EcoSystem *e;
    EnvironmentInfo *env;

    if (self->environment == NULL)
        return 1;
    if (strcmp(self->environment->ecoFile, "none") == 0)
        snprintf(self->environment->ecoFile, 0x104, "%s%s.est", self->dir, self->name);
    e = (EcoSystem *)Mem_New(0x2200, kFile, 0x7ea);
    if (e != NULL)
        e = EcoSystem_ctor(e, 1);
    self->ecoSystem = e;
    if (g_visibilityQuadTree == NULL) {
        if (self->zoneCount == 1) {
            float top = 3.4028235e38f; float bottom = -3.4028235e38f; float cell = 96.0f;

            SCENE_NEW_TREE(self->environment->xMin, bottom, self->environment->zMin,
                           self->environment->xMax, top, self->environment->zMax,
                           cell, 0x7f3);
            VisibilityQuadTree_SetSearchCapacity(g_visibilityQuadTree, 5000);
        } else {
            self->useEnvironmentNode = 1;
            VCALL(self, base.vptr, SCENE_SLOT_ENVIRONMENT_NODE, int (*)(BasicScene *))(self);
        }
    }
    env = self->environment;
    if (EcoSystem_Init(self->ecoSystem, self->terrain, env->ecoFile, 0x115c, 1, 9, 0,
                       env->ecoDistance2D, env->ecoDistance3D) == NULL) {
        self->ecoSystem = NULL;
        return 0;
    }
    return 1;
}

/* 0x00200aa0 (400 B) vtable slot 81: the sky cubes ("CubeFile<n>"; none
   for "none"), 1024 high; drawn with useVu or not */
int BasicScene_CreateSkyCubes(BasicScene *self, s32 useVu)
{
    EnvironmentInfo *env = self->environment;
    SkyCube *c;
    s32 i;

    if (env == NULL)
        return 1;
    if (env->skyCount == 0)
        return 1;
    self->skyCubes = (SkyCube **)Mem_Alloc(env->skyCount << 2, kFile, 0x81e);
    for (i = 0; i < self->environment->skyCount; i++) {
        if (strcmp(self->environment->cubeFiles[i], "none") == 0)
            continue;
        c = (SkyCube *)Mem_New(0xaf0, kFile, 0x823);
        if (c != NULL)
            c = SkyCube_ctor(c, 1);
        self->skyCubes[i] = c;
        Cubedraw_SetZWrite(1);
        Cubedraw_SetUseVU(useVu);
        if (SkyCube_Load(self->skyCubes[i], self->environment->cubeFiles[i], 1024.0f) == NULL) {
            Scene_Unhandled();
            VIRTUAL_CALL(&(self->skyCubes[i])->base.base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(
                &self->skyCubes[i]->base.base);
            self->skyCubes[i] = NULL;
            return 0;
        }
    }
    BIT_OF(self->flags4f8, 0, 1) = 1;
    return 1;
}

/* 0x00200c30 (528 B) vtable slot 82: count shadows: each a caster
   ("shadowCaster<n>"), its receiver ("shadowReceiver<n>") and with a
   terrain its terrain receiver ("terrainShadowReceiver<n>"), lit from
   (1000, 1000, 1000) along (-0.3, -0.3, -0.3) */
int BasicScene_CreateShadows(BasicScene *self, s32 count)
{
    Vec4 pos;
    Vec4 dir;
    char name[0x80];
    char terrainName[0x80];
    ProjectedShadow *s;
    ObjectShadow *o;
    TerrainShadow *t;
    s32 i;

    VU0_SET_DEFAULT(&pos);
    VU0_SET_DEFAULT(&dir);
    self->shadowCount = count;
    {
        Vec4 t_;
        VEC4_SET(&t_, 1000.0f, 1000.0f, 1000.0f, 1.0f);
        pos = t_;
    }
    {
        Vec4 t_;
        VEC4_SET(&t_, -0.3f, -0.3f, -0.3f, 1.0f);
        dir = t_;
    }
    LightManager_FindByType(g_lightManager, 2);             /* (not used) */
    for (i = 0; i < count; i++) {
        s = (ProjectedShadow *)Mem_New(0x170, kFile, 0x849);
        if (s != NULL)
            s = ProjectedShadow_ctor(s, 1);
        self->shadowCasters[i] = s;
        snprintf(name, 0x80, "shadowCaster%d", i + 1);
        self->shadowCasters[i] = ProjectedShadow_Load(self->shadowCasters[i], name);
        if (self->shadowCasters[i] == NULL)
            continue;
        snprintf(name, 0x80, "shadowReceiver%d", i + 1);
        o = (ObjectShadow *)Mem_New(0x378, kFile, 0x84f);
        if (o != NULL)
            o = ObjectShadow_ctor(o, 1);
        self->shadowReceivers[i] = ObjectShadow_Init(o, self->shadowCasters[i], name);
        if (self->terrain != NULL) {
            snprintf(terrainName, 0x80, "terrainShadowReceiver%d", i + 1);
            t = (TerrainShadow *)Mem_New(0x260, kFile, 0x855);
            if (t != NULL)
                t = TerrainShadow_ctor(t, 1);
            self->terrainShadows[i] = TerrainShadow_Init(t, self->terrain, self->shadowCasters[i],
                                                         terrainName);
        }
        ProjectedShadow_SetLight(self->shadowCasters[i], &pos, &dir, 3);
    }
    return 1;
}

/* 0x00200e40 (64 B) vtable slot 84: the triggers' slot 29 */
int BasicScene_LinkTriggers(BasicScene *self)
{
    ToyList *l = self->triggers;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, TOYLIST_SLOT_CREATE2, void (*)(ToyList *, BasicScene *))(l, self);
    return 1;
}

/* 0x00200e80 (816 B) vtable slot 85: the physics objects: each standard
   model whose name holds a physics object's file becomes that object
   (on the model, the terrain and water, the zone's spaces; its weight,
   friction and the spring model's scales, its centre of mass), a child
   of the physics objects' root, and the zone's model a
   PhysicsObjectStaticModel over it */
int BasicScene_CreatePhysicsObjects(BasicScene *self)
{
    s32 j;
    GameObject *root;
    SceneObjectList *l;
    StandardStaticModel *m;
    PhysicsObjectStaticModel *pm;
    PhysicsObjectTempData *d;
    s32 i;
    s32 z;
    PhysicsObject *o;

    if (self->physicsObjects == NULL)
        return 1;
    root = (GameObject *)Mem_New(0x30, kFile, 0x87b);
    if (root != NULL)
        root = GameObject_ctor(root, 1);
    self->physicsRoot = root;
    for (i = 0; i < self->physicsObjectCount; i++) {
        for (z = 0; z < self->zoneCount; z++) {
            l = self->zoneModels[z];
            for (j = 0; j < l->count; j++) {
                m = (StandardStaticModel *)l->items[j];
                if (m == NULL || m->base.type != STATIC_STANDARD || m->model == NULL
                    || strstr(m->model->node.name, self->physicsObjects[i]->file) == NULL)
                    continue;
                o = (PhysicsObject *)Mem_New(0x1a0, kFile, 0x88f);
                if (o != NULL)
                    o = PhysicsObject_ctor(o, 1);
                PhysicsObject_Attach(o, &m->model->node, self->terrain, self->water,
                                     self->physicsObjects[i]->file, self->visSpaces[z],
                                     self->collSpaces[z]);
                d = self->physicsObjects[i];
                VIRTUAL_CALL(o, base.vptr, PO_SLOT_SET_PHYSICS, void (*)(PhysicsObject *, float, float, float, float, float, float, float,
                           float, float, float, float, float, float, float, float,
                           float))(
                    o, d->weight, d->inertiaScale, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, d->friction,
                    d->restitution, d->drag, d->angularRateDrag, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                o->springs->impulseSpin = self->physicsObjects[i]->angularImpulseScale;
                o->springs->frictionTorque = self->physicsObjects[i]->frictionTorqueScale;
                o->springs->pushLinear = self->physicsObjects[i]->unpenetrationScale;
                o->springs->pushAngular = self->physicsObjects[i]->unrotationScale;
                o->springs->springTorque = 0.0f;
                o->body->centreOfMass = self->physicsObjects[i]->cg;
                VIRTUAL_CALL(o, base.vptr, PO_SLOT_PLACE, void (*)(PhysicsObject *))(o);
                GameObject_AddChild(self->physicsRoot, &o->base, 2);
                pm = (PhysicsObjectStaticModel *)Mem_New(0x10, kFile, 0x8b1);
                if (pm != NULL)
                    pm = PhysicsObjectStaticModel_ctor(pm);
                pm->base.type = STATIC_PHYSICS_OBJECT;
                pm->object = o;
                l->items[j] = pm;
                if (m != NULL)
                    VCALL(&m->base, vptr, STATICMODEL_SLOT_DTOR,
                          void (*)(BasicStaticModel *, short))(&m->base, 1);
            }
        }
    }
    return 1;
}

/* 0x002011b0 (208 B) vtable slot 86: the zones' physics objects placed */
int BasicScene_PlacePhysicsObjects(BasicScene *self)
{
    s32 z;
    SceneObjectList *l;
    PhysicsObjectStaticModel *m;
    s32 j;

    for (z = 0; z < self->zoneCount; z++) {
        l = self->zoneModels[z];
        for (j = 0; j < l->count; j++) {
            m = (PhysicsObjectStaticModel *)l->items[j];
            if (m->base.type == STATIC_PHYSICS_OBJECT)
                VIRTUAL_CALL(m->object, base.vptr, PO_SLOT_PLACE, void (*)(PhysicsObject *))(m->object);
        }
    }
    return 1;
}

/* 0x00201280 (64 B) vtable slot 87: the ambient sounds made in the
   scene's sound group */
int BasicScene_CreateAmbientSounds(BasicScene *self)
{
    SoundList *l = self->ambientSounds;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, SOUNDLIST_SLOT_CREATE, int (*)(SoundList *, void *))(l,
                                                                            self->soundGroup);
    return 1;
}

/* 0x002012c0 (64 B) vtable slot 88: the soultree sounds */
int BasicScene_CreateSoultreeSounds(BasicScene *self)
{
    SoundList *l = self->soultreeSounds;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, SOUNDLIST_SLOT_CREATE, int (*)(SoundList *, void *))(l,
                                                                            self->soundGroup);
    return 1;
}

/* 0x00201300 (64 B) vtable slot 89: the collision sounds, into emitter */
int BasicScene_CreateCollisionSounds(BasicScene *self, MaterialSoundEmitter *emitter)
{
    SoundList *l = self->collisionSounds;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, SOUNDLIST_SLOT_CREATE,
          int (*)(SoundList *, void *, MaterialSoundEmitter *))(l, self->soundGroup, emitter);
    return 1;
}

/* 0x00201340 (48 B) vtable slot 90: the collision sounds' values freed */
void BasicScene_FreeCollisionSounds(BasicScene *self)
{
    if (self->collisionSounds != NULL)
        VCALL(self->collisionSounds, base.vptr, SOUNDLIST_SLOT_FREE, void (*)(SoundList *))(
            self->collisionSounds);
}

/* 0x00201370 (64 B) vtable slot 91: the drive-on sounds, into emitter */
int BasicScene_CreateDriveOnSounds(BasicScene *self, MaterialSoundEmitter *emitter)
{
    DriveOnSounds *l = self->driveOnSounds;

    if (l == NULL)
        return 1;
    VCALL(l, base.vptr, SOUNDLIST_SLOT_CREATE,
          int (*)(DriveOnSounds *, void *, MaterialSoundEmitter *))(l, self->soundGroup,
                                                                    emitter);
    return 1;
}

/* 0x002013b0 (48 B) vtable slot 92: the drive-on sounds' values freed */
void BasicScene_FreeDriveOnSounds(BasicScene *self)
{
    if (self->driveOnSounds != NULL)
        VCALL(self->driveOnSounds, base.vptr, SOUNDLIST_SLOT_FREE, void (*)(DriveOnSounds *))(
            self->driveOnSounds);
}

/* 0x002013e0 (8 B) vtable slot 93 */
int BasicScene_Slot93(BasicScene *self)
{
    return 1;
}

/* 0x002013f0 (8 B) vtable slot 94 */
int BasicScene_Slot94(BasicScene *self)
{
    return 1;
}

/* 0x00201400 (256 B) vtable slot 96: the first zone model whose name name
   holds (a physics model's object is taken as one, as the original);
   NULL for "" */
SoultreeNode *BasicScene_FindModel(BasicScene *self, const char *name)
{
    s32 z;
    s32 j;
    SceneObjectList *l;
    __typeof__(((StandardStaticModel *)0)->model) m;

    if (strcmp(name, "") != 0) {
        for (z = 0; z < self->zoneCount; z++) {
            l = self->zoneModels[z];
            for (j = 0; j < l->count; j++) {
                m = ((StandardStaticModel *)l->items[j])->model;
                if (m != NULL && strstr(name, m->node.name) != NULL)
                    return &m->node;
            }
        }
    }
    return NULL;
}

/* 0x00201500 (272 B) vtable slot 97: the first toy whose model's name
   name holds: a character's, a car's; NULL for "" */
SoultreeNode *BasicScene_FindToyModel(BasicScene *self, const char *name)
{
    BasicDynamicModel *t;
    CollisionCharacter *c;
    CarProcedural *car;
    SoultreeNode *m;
    s32 i;

    if (strcmp(name, "") != 0) {
        for (i = 0; i < self->dynamicModels->count; i++) {
            t = (BasicDynamicModel *)self->dynamicModels->items[i];
            if (t == NULL)
                continue;
            if (t->kind == TOY_KEYFRAMED) {
                c = ((KeyFramedModel *)t)->character;
                if (c != NULL && (m = c->model) != NULL
                    && strstr(name, ((Character *)c)->modelFile) != NULL)
                    return m;
            } else if (t->kind == TOY_PROCEDURAL) {
                car = ((ProceduralModel *)t)->car;
                if ((m = car->model) != NULL && strstr(name, car->name) != NULL)
                    return m;
            }
        }
    }
    return NULL;
}

/* 0x00201610 (336 B) vtable slot 12: the materials applied again on the
   first tick; the ambient colour flash (between flashes an idle of at
   least the minimum, then a flash of at most the minimum duration: as
   the original) */
int BasicScene_Tick(BasicScene *self, float dt)
{
    float t, u;

    if (self->field_30 != 0) {
        self->field_30 = 0;
        VCALL(self, base.vptr, SCENE_SLOT_REAPPLY_MATERIALS, void (*)(BasicScene *))(self);
    }
    if (self->flags390 & 1) {
        if (!(self->flashTime <= self->flashIdle))
            LightManager_SetAmbient(g_lightManager, &self->flashColor);
        else
            LightManager_RestoreAmbient(g_lightManager);
        if (!(self->flashTime <= self->flashLength)) {
            self->flashTime = 0.0f;
            t = (float)rand() * 4.656613e-10f;
            t = self->flashIdleTime * t;
            self->flashIdle = FMAX(t, self->flashMinIdleTime);
            u = self->flashDuration * ((float)rand() * 4.656613e-10f);
            self->flashLength = self->flashIdle + FMIN(self->flashMinDuration, u);
        }
        self->flashTime += dt;
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x00201760 (112 B) vtable slot 18: the sound world paused with it */
int BasicScene_Pause(BasicScene *self, int paused)
{
    if (!(paused == 0))
        AuralScape_Disable(((Game *)g_gameConfig)->sound);
    else
        AuralScape_Enable(((Game *)g_gameConfig)->sound);
    return GameObject_Pause(&self->base, paused);
}

/* a fog filter's step toward in (inlined five times) */
static inline float FogFilter_Step(CamFilter *f, float in, float dt)
{
    f->k = FMIN(dt, f->time) / f->time;
    f->value = f->value + f->k * (in - f->value);
    return f->value;
}

/* 0x002017d0 (896 B) vtable slot 14: when the zones' fogs differ, the
   fog blended from the camera's zone and the portals near it (filtered
   with one view); the camera's zone's sky cube shown, the others hidden;
   the sky mountains kept on the camera */
int BasicScene_PrepareGeom(BasicScene *self)
{
    FogInfo fog;
    float vis;
    float haze;
    float r;
    float g;
    float b;
    float dt;
    s32 zone;
    s32 cube;
    s32 i;

    if (BIT_OF(self->flags4f8, 0, 0)) {
        FogInfo_ctor(&fog);
        BasicScene_BlendFog(self, &fog);
        if (((Game *)g_gameConfig)->cameraCount == 1) {
            dt = ((Game *)g_gameConfig)->avgFrameTime;
            vis = FogFilter_Step(self->fogFilters[0], fog.visibility, dt);
            haze = FogFilter_Step(self->fogFilters[1], fog.haziness, dt);
            r = FogFilter_Step(self->fogFilters[2], fog.color[0], dt);
            g = FogFilter_Step(self->fogFilters[3], fog.color[1], dt);
            b = FogFilter_Step(self->fogFilters[4], fog.color[2], dt);
            Fog_SetColor(self->distanceFog, (s32)r << 16 | (s32)g << 8 | (s32)b, vis, haze, 0);
        } else {
            Fog_SetColor(self->distanceFog,
                         (s32)fog.color[0] << 16 | (s32)fog.color[1] << 8 | (s32)fog.color[2],
                         fog.visibility, fog.haziness, 0);
        }
    }
    if (self->skyCubes != NULL && (zone = (g_renderer->camera)->node->id) < self->zoneCount) {
        cube = self->environment->cubeForZone[zone];
        for (i = 0; i < self->environment->skyCount; i++) {
            BIT_OF(self->skyCubes[i]->base.search.flags, 0, 1) = 0;
            self->skyCubes[i]->base.base.bits.active = 0;
        }
        if (cube >= 0 && BIT_OF(self->flags4f8, 0, 1)) {
            BIT_OF(self->skyCubes[cube]->base.search.flags, 0, 1) = 1;
            BIT_OF(self->skyCubes[cube]->base.base.flags, 0, 0) = 1;
        }
    }
    if (self->skyMounts != NULL) {
        SoultreeObject_SetPositionVal(&self->skyMounts->node, VEC4_ARG(&g_renderer->camera->pos));
        SoultreeObject_UpdateSearch(&self->skyMounts->node);
    }
    return GameObject_PrepareGeom(&self->base);
}

/* 0x00201b50 (480 B) the fog where the camera is: its zone's, blended
   with the zones of the portals within 200 of it by nearness */
void BasicScene_BlendFog(BasicScene *self, FogInfo *out)
{
    static s8 s_rangeSet;                                   /* (gp) */
    static float s_range;                                   /* 0x004a7438 */
    ZoneInfo *z;
    SearchNode *node;
    Vec4 *pos;
    SearchPortal *p;
    Camera *cam;
    ZoneInfo *zs;
    float vis, haze, sum, w, dist;

    cam = g_renderer->camera;
    node = cam->placement->node;
    pos = &cam->pos;
    if (s_rangeSet == 0) {
        s_range = 200.0f;
        s_rangeSet = 1;
    }
    z = (ZoneInfo *)(node->id * sizeof(ZoneInfo) + (u32)(zs = self->zones));
    SceneColor c = *(const SceneColor *)z->fog.color;
    sum = 1.0f;
    vis = z->fog.visibility;
    haze = z->fog.haziness;
    for (p = node->portals; p != NULL; p = p->next) {
        if (Portal_Overlap(p->portal, pos, s_range, &dist) == 0)
            continue;
        w = (s_range - dist) / s_range;
        z = &self->zones[p->target->id];
        sum += w;
        c.r += w * z->fog.color[0];
        c.g += w * z->fog.color[1];
        c.b += w * z->fog.color[2];
        vis += w * z->fog.visibility;
        haze += w * z->fog.haziness;
    }
    out->color[0] = c.r / sum;
    out->color[1] = c.g / sum;
    out->color[2] = c.b / sum;
    out->visibility = vis / sum;
    out->haziness = haze / sum;
}

/* 0x00201d30 (56 B) at the origin, looking along z */
PlayerStart *PlayerStart_ctor(PlayerStart *self)
{
    self->vptr = PLAYER_START_VTABLE;
    Vec4_Default(&self->pos);
    Vec4_Default(&self->dir);
    self->pos = s_origin;
    self->dir = s_axisZ;
    return self;
}

/* 0x00201d70 (136 B) vtable slot 0: "SceneInfo"'s "DefaultStartPosition"
   and "DefaultStartDirection". 0 without the section */
int PlayerStart_Read(PlayerStart *self, ParameterBlock *pb)
{
    if (!ParameterBlock_SelectSection(pb, "SceneInfo"))
        return 0;
    ParameterBlock_GetVector(pb, "DefaultStartPosition", &s_origin.x, &self->pos.x);
    ParameterBlock_GetVector(pb, "DefaultStartDirection", &s_axisZ.x, &self->dir.x);
    return 1;
}

/* 0x00201e00 (236 B) "StaticModels", the quad trees, its fog the
   default */
ZoneInfo *ZoneInfo_ctor(ZoneInfo *self)
{
    self->vptr = ZONE_INFO_VTABLE;
    FogInfo_ctor(&self->fog);
    self->index = 0;
    Str_CopyMax(self->name, "StaticModels", 0x103);
    self->modelCount = 0;
    self->visDynamic = SEARCH_QUADTREE;
    self->visStatic = SEARCH_QUADTREE;
    self->collDynamic = SEARCH_QUADTREE;
    self->collStatic = SEARCH_QUADTREE;
    self->exclusions = NULL;
    self->exclusionCount = 0;
    self->reverb = 0;
    BIT_OF(self->flags, 0, 0) = 1;
    BIT_OF(self->flags, 0, 1) = 1;
    BIT_OF(self->flags, 0, 2) = 1;
    return self;
}

/* 0x00201ef0 (108 B) */
ZoneInfo *ZoneInfo_dtor(ZoneInfo *self, short flag)
{
    if (self != NULL) {
        self->vptr = ZONE_INFO_VTABLE;
        if (self->exclusions != NULL)
            Mem_FreeUntagged(self->exclusions);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* whether two strings are the same (inlined) */
static inline s32 Str_Same(const char *a, const char *b)
{
    if (strcmp(a, b) == 0)
        return 1;
    return 0;
}

/* 0x00201f60 (1596 B) vtable slot 0: zone n's section ("Zone<n>"; the
   first may be "StaticModels"): whether the environment shows, its
   models, its spaces' search kinds (one for all, per kind, or per kind
   static and dynamic; the collision's "CollisionSearchType" sets the
   static visibility's, as the original), its bounds, reverb, fog (the
   scene's by default; a different one notes that the fogs differ) and
   excluded zones; then its collision objects' count ("Zone<n>"'s again,
   or "CollisionObjects"'s; else its models'). 0 for an unknown search
   kind; 1 without the section */
int ZoneInfo_Read(ZoneInfo *self, struct BasicScene *scene, ParameterBlock *pb, s32 n)
{
    char buf[0x110], sec[0x110], list[0x80], copy[0x80];
    Tokenizer tok, tok2;
    char *t;
    float c[4];
    u32 v;
    s32 i;

    self->index = n - 1;
    snprintf(self->name, 0x104, "Zone%d", n);
    if (!ParameterBlock_SelectSection(pb, self->name)) {
        if (n == 1) {
            snprintf(self->name, 0x104, "StaticModels");
            if (!ParameterBlock_SelectSection(pb, self->name))
                return 1;
        } else {
            return 1;
        }
    }
    ParameterBlock_GetInt(pb, "EnvironmentNodeVisible", 1, (s32 *)&v);
    BIT_OF(self->flags, 0, 1) = v;
    BIT_OF(self->flags, 0, 2) = Str_Same(self->name, "StaticModels");
    ParameterBlock_GetInt(pb, "NumberOfStaticModels", 0, &self->modelCount);
    if (ParameterBlock_GetString(pb, "SearchType", "None", buf, -1)) {
        self->visDynamic = ZoneInfo_SearchType(self, buf);
        self->visStatic = self->visDynamic;
        self->collDynamic = self->visDynamic;
        self->collStatic = self->visDynamic;
    } else {
        if (ParameterBlock_GetString(pb, "VisibilitySearchType", "None", buf, -1)) {
            self->visDynamic = ZoneInfo_SearchType(self, buf);
            self->visStatic = self->visDynamic;
        } else {
            ParameterBlock_GetString(pb, "StaticVisibilitySearchType", "QuadTree", buf, -1);
            self->visStatic = ZoneInfo_SearchType(self, buf);
            ParameterBlock_GetString(pb, "DynamicVisibilitySearchType", "QuadTree", buf, -1);
            self->visDynamic = ZoneInfo_SearchType(self, buf);
        }
        if (ParameterBlock_GetString(pb, "CollisionSearchType", "None", buf, -1)) {
            self->collDynamic = ZoneInfo_SearchType(self, buf);
            self->visStatic = self->visDynamic;
        } else {
            ParameterBlock_GetString(pb, "StaticCollisionSearchType", "QuadTree", buf, -1);
            self->collStatic = ZoneInfo_SearchType(self, buf);
            ParameterBlock_GetString(pb, "DynamicCollisionSearchType", "QuadTree", buf, -1);
            self->collDynamic = ZoneInfo_SearchType(self, buf);
        }
    }
    if (self->visDynamic == SEARCH_NONE || self->visStatic == SEARCH_NONE ||
        self->collDynamic == SEARCH_NONE || self->collStatic == SEARCH_NONE) {
        Scene_Unhandled();
        return 0;
    }
    ParameterBlock_GetFloat(pb, "Xmin", 0.0f, &self->xMin);
    ParameterBlock_GetFloat(pb, "Xmax", 0.0f, &self->xMax);
    ParameterBlock_GetFloat(pb, "Zmin", 0.0f, &self->zMin);
    ParameterBlock_GetFloat(pb, "Zmax", 0.0f, &self->zMax);
    ParameterBlock_GetInt(pb, "ZoneReverb", 0, &self->reverb);
    ParameterBlock_GetString(pb, "FogColorRGB", "undef", buf, -1);
    if (strcmp(buf, "undef") == 0) {
        {
            const FogInfo *fog = scene->fog;

            for (i = 0; i < 4; i++)
                self->fog.color[i] = fog->color[i];
        }
    } else {
        Scene_ParseColor(c, buf);
        for (i = 0; i < 4; i++)
            self->fog.color[i] = c[i];
    }
    ParameterBlock_GetFloat(pb, "FogVisibility", scene->fog->visibility, &self->fog.visibility);
    ParameterBlock_GetFloat(pb, "FogHaziness", scene->fog->haziness, &self->fog.haziness);
    if (!FogInfo_Equal(scene->fog, &self->fog))
        BIT_OF(scene->flags4f8, 0, 0) = 1;
    self->exclusionCount = 0;
    if (ParameterBlock_GetString(pb, "ExclusionList", "", list, 0x80)) {
        strcpy(copy, list);
        Tokenizer_Set(&tok, list);
        t = Tokenizer_Next(&tok, ",\n");
        while (t != NULL) {
            t = Tokenizer_Next(&tok, ",\n");
            self->exclusionCount++;
        }
        self->exclusions = (s32 *)Mem_Alloc(self->exclusionCount << 2, kFile, 2686);
        Tokenizer_Set(&tok2, copy);
        t = Tokenizer_Next(&tok2, ",\n");
        i = 0;
        while (t != NULL) {
            self->exclusions[i] = atoi(t) - 1;
            t = Tokenizer_Next(&tok2, ",\n");
            i++;
        }
    }
    snprintf(sec, 0x104, "Zone%d", n);
    if (!ParameterBlock_SelectSection(pb, sec)) {
        if (n == 1) {
            snprintf(sec, 0x104, "CollisionObjects");
            if (!ParameterBlock_SelectSection(pb, sec)) {
                self->objectCount = self->modelCount;
                BIT_OF(self->flags, 0, 0) = 0;
                return 1;
            }
        } else {
            return 1;
        }
    }
    ParameterBlock_GetInt(pb, "NumberOfCollisionObjects", -1, &self->objectCount);
    if (self->objectCount == -1) {
        BIT_OF(self->flags, 0, 0) = 0;
        self->objectCount = self->modelCount;
    }
    return 1;
}

/* 0x002025a0 (84 B) "QuadTree" 2, "List" 1, else 0 */
s32 ZoneInfo_SearchType(ZoneInfo *self, const char *name)
{
    (void)self;
    if (strcmp(name, "QuadTree") == 0)
        return SEARCH_QUADTREE;
    return strcmp(name, "List") == 0;
}

/* 0x00202600 (108 B) */
PortalInfo *PortalInfo_ctor(PortalInfo *self)
{
    s32 i;

    self->vptr = PORTAL_INFO_VTABLE;
    VU0_SET_DEFAULT_ARRAY(&self->vertex[0], &self->vertex[4]);
    for (i = 0; i < 4; i++)
        self->vertex[i] = s_origin;
    self->connect1 = 0;
    self->connect2 = 0;
    return self;
}

/* 0x00202670 (244 B) vtable slot 0: "Portal<n>"'s corners and zones. 1 */
int PortalInfo_Read(PortalInfo *self, ParameterBlock *pb, s32 n)
{
    char sec[0x110];

    snprintf(sec, 0x104, "Portal%d", n);
    ParameterBlock_SelectSection(pb, sec);
    ParameterBlock_GetVector(pb, "Vertex1", &s_origin.x, &self->vertex[0].x);
    ParameterBlock_GetVector(pb, "Vertex2", &s_origin.x, &self->vertex[1].x);
    ParameterBlock_GetVector(pb, "Vertex3", &s_origin.x, &self->vertex[2].x);
    ParameterBlock_GetVector(pb, "Vertex4", &s_origin.x, &self->vertex[3].x);
    ParameterBlock_GetInt(pb, "Connect1", 0, &self->connect1);
    ParameterBlock_GetInt(pb, "Connect2", 0, &self->connect2);
    return 1;
}

/* 0x00202770 (56 B) */
TerrainZoneInfo *TerrainZoneInfo_ctor(TerrainZoneInfo *self)
{
    self->vptr = TERRAIN_ZONE_INFO_VTABLE;
    self->drag = 0.0f;
    self->friction = 1.0f;
    self->traction = 1.0f;
    self->powerslide = 1.0f;
    self->braking = 1.0f;
    self->generateDust = 1;
    self->generateDirt = 1;
    return self;
}

/* 0x002027b0 (320 B) vtable slot 0: the surface's values; 1 when all
   were there */
int TerrainZoneInfo_Read(TerrainZoneInfo *self, ParameterBlock *pb)
{
    int ok = 1;

    if (ParameterBlock_GetFloat(pb, "SurfaceDrag", 0.0f, &self->drag) == 0)
        ok = 0;
    if (ParameterBlock_GetFloat(pb, "SurfaceFriction", 1.0f, &self->friction) == 0)
        ok = 0;
    if (ParameterBlock_GetFloat(pb, "SurfaceTraction", 1.0f, &self->traction) == 0)
        ok = 0;
    if (ParameterBlock_GetFloat(pb, "PowerslideFrictionScale", 1.0f, &self->powerslide) == 0)
        ok = 0;
    if (ParameterBlock_GetFloat(pb, "SurfaceBraking", 1.0f, &self->braking) == 0)
        ok = 0;
    if (ParameterBlock_GetInt(pb, "GenerateDust", 1, &self->generateDust) == 0)
        ok = 0;
    if (ParameterBlock_GetInt(pb, "GenerateDirt", 1, &self->generateDirt) == 0)
        ok = 0;
    return ok;
}

/* 0x002028f0 (92 B) */
TerrainZone *TerrainZone_ctor(TerrainZone *self)
{
    TerrainZoneInfo *p;

    self->vptr = TERRAIN_ZONE_VTABLE;
    p = self->zones;
    do {
        TerrainZoneInfo_ctor(p);
        p++;
    } while (p < self->zones + 10);
    self->count = 0;
    return self;
}

/* 0x00202950 (196 B) vtable slot 0: "TerrainZone1" .. "TerrainZone10"
   (each found read into the next free one... after count, as the
   original); 0 without any */
int TerrainZone_Read(TerrainZone *self, ParameterBlock *pb)
{
    char sec[0x110];
    TerrainZoneInfo *z;
    s32 i, found;

    found = 0;
    for (i = 0; i < 10; i++) {
        snprintf(sec, 0x104, "TerrainZone%d", i + 1);
        if (ParameterBlock_SelectSection(pb, sec)) {
            z = &self->zones[self->count + i];
            VIRTUAL_CALL(z, vptr, 0x08, int (*)(TerrainZoneInfo *, ParameterBlock *))(z, pb);
            found++;
        }
    }
    self->count += found;
    if (!(found == 0))
        return 1;
    return 0;
}

/* 0x00202a20 (224 B) */
EnvironmentInfo *EnvironmentInfo_ctor(EnvironmentInfo *self)
{
    self->vptr = ENVIRONMENT_INFO_VTABLE;
    self->skyCount = 0;
    self->cubeFiles = NULL;
    self->cubeForZone = NULL;
    Str_CopyMax(self->terrainFile, "none", 0x103);
    Str_CopyMax(self->waterFile, "none", 0x103);
    self->terrainWidth = 0.0f;
    self->terrainBreadth = 0.0f;
    self->widthScale = 0.0f;
    self->breadthScale = 0.0f;
    self->borderWidth = 0.0f;
    self->xMin = 0.0f;
    self->xMax = 0.0f;
    self->zMin = 0.0f;
    self->zMax = 0.0f;
    return self;
}

/* 0x00202b00 (208 B) */
EnvironmentInfo *EnvironmentInfo_dtor(EnvironmentInfo *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = ENVIRONMENT_INFO_VTABLE;
        for (i = 0; i < self->skyCount; i++) {
            if (self->cubeFiles[i] != NULL)
                Mem_FreeUntagged(self->cubeFiles[i]);
        }
        if (self->cubeFiles != NULL)
            Mem_FreeUntagged(self->cubeFiles);
        if (self->cubeForZone != NULL)
            Mem_FreeUntagged(self->cubeForZone);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00202bd0 (1324 B) vtable slot 0: "Environment": the sky cubes (a
   single "none" none) and each zone's, the ecosystem
   ("tracks\<name>.est"), the terrain (its bounds from its size when not
   given), the distances, the water and the particles' texture. 0 without
   the section */
int EnvironmentInfo_Read(EnvironmentInfo *self, ParameterBlock *pb, s32 zones)
{
    char key[0x110], key2[0x110], name[0x110];
    s32 i;

    if (!ParameterBlock_SelectSection(pb, "Environment"))
        return 0;
    ParameterBlock_GetInt(pb, "NumberOfSkyCubes", 1, &self->skyCount);
    if (self->skyCount > 0) {
        self->cubeFiles = (char **)Mem_Alloc(self->skyCount << 2, kFile, 2889);
        for (i = 0; i < self->skyCount; i++) {
            self->cubeFiles[i] = (char *)Mem_Alloc(0x104, kFile, 2892);
            snprintf(key, 0x104, "%s%d", "CubeFile", i + 1);
            if (!ParameterBlock_GetString(pb, key, "none", self->cubeFiles[i], -1) && i == 0) {
                snprintf(key, 0x104, "%s", "CubeFile");
                ParameterBlock_GetString(pb, key, "none", self->cubeFiles[0], -1);
            }
        }
        if (zones > 0) {
            self->cubeForZone = (s32 *)Mem_Alloc(zones << 2, kFile, 2902);
            for (i = 0; i < zones; i++) {
                snprintf(key2, 0x104, "%s%d", "CubeFileForZone", i + 1);
                ParameterBlock_GetInt(pb, key2, 1, &self->cubeForZone[i]);
                self->cubeForZone[i] = self->cubeForZone[i] - 1;
            }
        }
    }
    if (self->skyCount == 1 && self->cubeFiles != NULL && strcmp(self->cubeFiles[0], "none") == 0) {
        Mem_FreeUntagged(self->cubeFiles[0]);
        self->cubeFiles[0] = NULL;
        self->skyCount = 0;
    }
    ParameterBlock_GetString(pb, "EcosystemFile", "none", self->ecoFile, -1);
    if (strcmp(self->ecoFile, "none") != 0) {
        Str_CutExtension(self->ecoFile);
        strcpy(name, self->ecoFile);
        snprintf(self->ecoFile, 0x104, "%s%s.est", "tracks\\", name);
    }
    ParameterBlock_GetString(pb, "TerrainFile", "none", self->terrainFile, -1);
    ParameterBlock_GetFloat(pb, "TerrainWidth", 0.0f, &self->terrainWidth);
    ParameterBlock_GetFloat(pb, "TerrainBreadth", 0.0f, &self->terrainBreadth);
    ParameterBlock_GetFloat(pb, "TerrainWidthScale", 0.0f, &self->widthScale);
    ParameterBlock_GetFloat(pb, "TerrainBreadthScale", 0.0f, &self->breadthScale);
    ParameterBlock_GetFloat(pb, "TerrainBorderWidth", 0.0f, &self->borderWidth);
    if (!ParameterBlock_GetFloat(pb, "Xmin", 0.0f, &self->xMin))
        self->xMin = -self->borderWidth;
    if (!ParameterBlock_GetFloat(pb, "Xmax", 0.0f, &self->xMax))
        self->xMax = self->borderWidth + self->terrainWidth * self->widthScale * 256.0f;
    if (!ParameterBlock_GetFloat(pb, "Zmin", 0.0f, &self->zMin))
        self->zMin = -self->borderWidth;
    if (!ParameterBlock_GetFloat(pb, "Zmax", 0.0f, &self->zMax))
        self->zMax = self->borderWidth + self->terrainBreadth * self->breadthScale * 256.0f;
    if (!ParameterBlock_GetFloat(pb, "MinDivisionSize", 0.0f, &self->minDivisionSize))
        self->minDivisionSize = 96.0f;
    ParameterBlock_GetFloat(pb, "EcoDistance2D", 180.0f, &self->ecoDistance2D);
    ParameterBlock_GetFloat(pb, "EcoDistance3D", 120.0f, &self->ecoDistance3D);
    ParameterBlock_GetString(pb, "WaterFile", "none", self->waterFile, -1);
    ParameterBlock_GetString(pb, "ParticleTextureMapName", "none", self->particleTexture, -1);
    return 1;
}

/* 0x00203100 (364 B) an ambient light that emits */
LightTempData *LightTempData_ctor(LightTempData *self)
{
    self->vptr = LIGHT_TEMPDATA_VTABLE;
    self->type = LIGHT_TYPE_AMBIENT;
    memset(self->color, 0, 0x10);
    self->pos = NULL;
    self->dir = NULL;
    self->atten = NULL;
    self->range = 0.0f;
    self->zone = 0;
    BIT_OF(self->flags, 0, 0) = 0;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 1;
    BIT_OF(self->flags, 0, 3) = 0;
    BIT_OF(self->flags, 0, 4) = 0;
    self->flareTurning = 1;
    BIT_OF(self->flags, 0, 5) = 0;
    BIT_OF(self->flags, 0, 6) = 0;
    memset(self->lensLayers, 0, 5);
    memset(self->lensColor, 0, 0x10);
    self->lensBrightness = 1.0f;
    self->lensTexture[0] = '\0';
    memset(self->flareColor, 0, 0x10);
    self->flareSize = 1.0f;
    self->lensTexture[0] = '\0';
    self->flashPattern = 0xffffffff;
    self->flashPeriod = 1.0f;
    self->flashFilter = 0.0f;
    return self;
}

/* 0x00203270 (160 B) */
LightTempData *LightTempData_dtor(LightTempData *self, short flag)
{
    if (self != NULL) {
        self->vptr = LIGHT_TEMPDATA_VTABLE;
        if (self->pos != NULL) {
            Mem_Delete(self->pos);
            self->pos = NULL;
        }
        if (self->dir != NULL) {
            Mem_Delete(self->dir);
            self->dir = NULL;
        }
        if (self->atten != NULL) {
            Mem_Delete(self->atten);
            self->atten = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a new Vec4 (0, 0, 0, 1) (inlined thrice) */
static inline Vec4 *Vec4_New(s32 line)
{
    Vec4 *v = (Vec4 *)Mem_New(0x10, kFile, line);

    if (v != NULL)
        Vec4_Default(v);
    return v;
}

/* 0x00203310 (1964 B) vtable slot 0: "Light<i+1>": its kind (unknown:
   ambient), colour and zone; for all but an ambient light its position,
   direction (or towards its target), attenuation, range, cones and flags,
   the lens flare's colour, brightness, layers and texture, the light
   flare's colour, size, texture (no extension) and turning, the flasher's
   pattern (a bit a digit, the last lowest), period and filter. 1 */
int LightTempData_Read(LightTempData *self, ParameterBlock *pb, s32 i)
{
    char sec[0x110], buf[0x110];
    Vec4 target;
    float defAtten[4];
    char layers[0x40], pattern[0x80];
    char *t;
    u32 v;
    s32 k;

    v = 0;
    snprintf(sec, 0x104, "Light%d", i + 1);
    ParameterBlock_SelectSection(pb, sec);
    ParameterBlock_GetString(pb, "Type", "none", buf, -1);
    self->type = LightTempData_TypeOf(self, buf);
    if (self->type == LIGHT_TYPE_0) {
        Scene_Unhandled();
        self->type = LIGHT_TYPE_AMBIENT;
    }
    ParameterBlock_GetString(pb, "ColorRGB", "none", buf, -1);
    *(SceneColor *)self->color = Scene_ParseColor(buf);
    ParameterBlock_GetInt(pb, "InitialZone", 1, &self->zone);
    self->zone = self->zone - 1;
    if (self->type == LIGHT_TYPE_AMBIENT)
        return 1;
    self->pos = Vec4_New(3057);
    self->dir = Vec4_New(3058);
    self->atten = Vec4_New(3059);
    ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->pos->x);
    Vec4_Default(&target);
    if (ParameterBlock_GetVector(pb, "LookVector", &s_origin.x, &target.x)) {
        *self->dir = target;
    } else if (ParameterBlock_GetVector(pb, "TargetPosition", &s_origin.x, &target.x)) {
        *self->dir = Vec4Diff(target, *self->pos);
    } else {
        *self->dir = s_origin;
    }
    defAtten[0] = 0.03f;
    defAtten[1] = 0.002f;
    defAtten[2] = 0.001f;
    defAtten[3] = 1.0f;
    ParameterBlock_GetVector(pb, "Attenuation", defAtten, &self->atten->x);
    ParameterBlock_GetFloat(pb, "Range", 0.0f, &self->range);
    ParameterBlock_GetFloat(pb, "InnerConeAngle", 30.0f, &self->innerCone);
    ParameterBlock_GetFloat(pb, "OuterConeAngle", 45.0f, &self->outerCone);
    ParameterBlock_GetInt(pb, "PlaceLightAtInfinity", 1, (s32 *)&v);
    BIT_OF(self->flags, 0, 0) = v;
    ParameterBlock_GetInt(pb, "CastsShadows", 1, (s32 *)&v);
    BIT_OF(self->flags, 0, 1) = v;
    ParameterBlock_GetInt(pb, "EmitsLight", 1, (s32 *)&v);
    BIT_OF(self->flags, 0, 2) = v;
    ParameterBlock_GetInt(pb, "HasLensFlare", 0, (s32 *)&v);
    BIT_OF(self->flags, 0, 3) = v;
    if (BIT_OF(self->flags, 0, 3)) {
        ParameterBlock_GetString(pb, "LensFlareColorRGB", "undef", buf, -1);
        *(SceneColor *)self->lensColor = Scene_ParseColor(buf);
        ParameterBlock_GetFloat(pb, "LensFlareBrightness", 1.0f, &self->lensBrightness);
        k = 0;
        ParameterBlock_GetString(pb, "LensFlareLayersVisible", "T,T,T,T,T", layers, -1);
        for (t = strtok(layers, ","); t != NULL; t = strtok(NULL, ","), k++) {
            if (*t == 'T')
                self->lensLayers[k] = 1;
            else
                self->lensLayers[k] = 0;
        }
        ParameterBlock_GetString(pb, "LensFlareTextureMapName", "none", self->lensTexture, -1);
    }
    ParameterBlock_GetInt(pb, "HasLightFlare", 0, (s32 *)&v);
    BIT_OF(self->flags, 0, 4) = v;
    if (BIT_OF(self->flags, 0, 4)) {
        ParameterBlock_GetString(pb, "LightFlareColorRGB", "undef", buf, -1);
        *(SceneColor *)self->flareColor = Scene_ParseColor(buf);
        ParameterBlock_GetFloat(pb, "LightFlareSize", 1.0f, &self->flareSize);
        ParameterBlock_GetString(pb, "LightFlareTextureMapName", "none", self->flareTexture, -1);
        Str_CutExtension(self->flareTexture);
        ParameterBlock_GetInt(pb, "LightFlareTurning", 1, &self->flareTurning);
    }
    ParameterBlock_GetInt(pb, "HasFlasher", 0, (s32 *)&v);
    BIT_OF(self->flags, 0, 5) = v;
    if (BIT_OF(self->flags, 0, 5)) {
        self->flashPattern = 0;
        if (!ParameterBlock_GetString(pb, "FlashPattern", "none", pattern, -1)) {
            BIT_OF(self->flags, 0, 5) = 0;
        } else {
            for (t = strtok(pattern, ","); t != NULL; t = strtok(NULL, ",")) {
                self->flashPattern = self->flashPattern << 1;
                if (*t != '0')
                    self->flashPattern |= 1;
            }
        }
        ParameterBlock_GetFloat(pb, "FlashPeriod", 1.0f, &self->flashPeriod);
        ParameterBlock_GetFloat(pb, "FlashFilter", 1.0f, &self->flashFilter);
    }
    ParameterBlock_GetInt(pb, "ShowDebugSphere", 0, (s32 *)&v);
    BIT_OF(self->flags, 0, 6) = v;
    return 1;
}

/* 0x00203ac0 (148 B) */
s32 LightTempData_TypeOf(LightTempData *self, const char *name)
{
    (void)self;
    if (strcmp(name, "Ambient") == 0)
        return LIGHT_TYPE_AMBIENT;
    if (strcmp(name, "Directional") == 0)
        return LIGHT_TYPE_DIRECTIONAL;
    if (strcmp(name, "ObjectPoint") == 0)
        return LIGHT_TYPE_POINT;
    if (!(strcmp(name, "Spotlight")))
        return LIGHT_TYPE_SPOT;
    return LIGHT_TYPE_0;
}

/* 0x00203b60 (28 B) */
Light *Light_ctor(Light *self)
{
    self->vptr = LIGHT_VTABLE;
    self->emitter = NULL;
    self->data = NULL;
    return self;
}

/* 0x00203b80 (112 B) */
Light *Light_dtor(Light *self, short flag)
{
    if (self != NULL) {
        self->vptr = LIGHT_VTABLE;
        if (self->data != NULL) {
            LightTempData_dtor(self->data, 1);
            self->data = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00203bf0 (120 B) vtable slot 0: its values */
void Light_Read(Light *self, ParameterBlock *pb, s32 i)
{
    LightTempData *d = (LightTempData *)Mem_New(0xf8, kFile, 3213);

    if (d != NULL)
        d = LightTempData_ctor(d);
    self->data = d;
    VIRTUAL_CALL(self->data, vptr, 0x08, int (*)(LightTempData *, ParameterBlock *, s32))(self->data, pb, i);
}

/* 0x00203c70 (656 B) vtable slot 1: the LightEmitter (when it emits or has
   a flare; a spotlight its cones, the lens flare's texture), into the
   light manager's zone when it emits; its light flare (a child of the
   emitter, in the zone's space); its flasher; the values freed. 0 when
   it cannot be set up */
int Light_Create(Light *self, s32 id, struct BasicScene *scene)
{
    LightTempData *d;
    LightFlare *flare;
    u32 argb;
    void *p;

    d = self->data;
    if (BIT_OF(d->flags, 0, 2) || BIT_OF(d->flags, 0, 4)) {
        p = Mem_New(0xe0, kFile, 3228);
        if (p != NULL)
            p = (__typeof__(p))LightEmitter_ctor((LightEmitter *)p, 1);
        self->emitter = (__typeof__(self->emitter))p;
        if (LightEmitter_Setup(self->emitter, self->data->type, self->data->color, self->data->pos, self->data->dir, &self->data->atten->x,
                               BIT_OF(self->data->flags, 0, 6), 0,
                               (BIT_OF(self->data->flags, 0, 3)) ? self->data->lensTexture : NULL, id,
                               self->data->range) == NULL) {
            d = self->data;
            Scene_Unhandled();
            VIRTUAL_CALL(self->emitter, base.vptr, GO_SLOT_RELEASE, void (*)(LightEmitter *))(self->emitter);
            self->emitter = NULL;
            LightTempData_dtor(self->data, 1);
            self->data = NULL;
            return 0;
        }
        if (self->data->type == LIGHT_TYPE_SPOT)
            LightEmitter_SetCone(self->emitter, self->data->innerCone, self->data->outerCone);
    }
    if (BIT_OF(self->data->flags, 0, 2))
        LightManager_Add(g_lightManager, self->emitter, self->data->zone);
    d = self->data;
    if (BIT_OF(d->flags, 0, 4)) {
        argb = (u32)(s32)d->flareColor[3] << 24 | (u32)(s32)d->flareColor[0] << 16 | (u32)(s32)d->flareColor[1] << 8 | (u32)(s32)d->flareColor[2];
        p = Mem_New(0xa0, kFile, 3261);
        flare = (LightFlare *)p;
        if (flare)
            flare = LightFlare_ctor(flare, 1);
        d = self->data;
        LightFlare_Init(flare, d->pos, &argb, d->flareTexture, d->flareTurning, d->flareSize);
        LightFlare_Place(flare, scene->visSpaces[self->data->zone], 1);
        LightEmitter_SetFlare(self->emitter, flare);
    }
    d = self->data;
    if (BIT_OF(d->flags, 0, 5))
        LightEmitter_SetAnim(self->emitter, d->flashPattern, d->flashPeriod, d->flashFilter);
    LightTempData_dtor(self->data, 1);
    self->data = NULL;
    return 1;
}

/* 0x00203f00 (68 B) */
Lights *Lights_ctor(Lights *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = LIGHTS_VTABLE;
    self->count = 0;
    self->lights = NULL;
    self->zoneColors = NULL;
    self->zoneApply = NULL;
    return self;
}

/* 0x00203f50 (172 B) vtable slot 0 */
Lights *Lights_dtor(Lights *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = LIGHTS_VTABLE;
        if (self->lights != NULL) {
            __destroy_new_array(self->lights, (void *)Light_dtor);
            self->lights = NULL;
        }
        if (self->zoneColors != NULL) {
            Mem_FreeUntagged(self->zoneColors);
            self->zoneColors = NULL;
        }
        if (self->zoneApply != NULL) {
            Mem_FreeUntagged(self->zoneApply);
            self->zoneApply = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00204000 (100 B) vtable slot 27: zones' sun colours and switches */
void Lights_SetZones(Lights *self, s32 zones)
{
    self->zoneCount = zones;
    if (zones > 0) {
        self->zoneColors = (float (*)[4])Mem_Alloc(zones * sizeof(float[4]), kFile, 3321);
        self->zoneApply = (s32 *)Mem_Alloc(zones * sizeof(s32), kFile, 3322);
    }
}

/* 0x00204070 (496 B) vtable slot 28: "Lights": the lights (each its
   values) and each zone's sun colour (-256: none) and switch. 0 without
   the section */
int Lights_Load(Lights *self, ParameterBlock *pb)
{
    char key[0x40], buf[0x40];
    float c[4];
    Light *l;
    s32 i, k;
    float *dst;

    if (!ParameterBlock_SelectSection(pb, "Lights"))
        return 0;
    ParameterBlock_GetInt(pb, "NumberOfLights", 0, &self->count);
    self->lights = (Light *)__construct_new_array(Mem_Alloc(self->count * 0xc + 0x10, kFile, 3334),
                                                  (void *)Light_ctor, (void *)Light_dtor, 0xc,
                                                  self->count);
    for (i = 0; i < self->zoneCount; i++) {
        snprintf(key, 0x40, "%s%d", "DirectionalLightColorForZone", i + 1);
        if (ParameterBlock_GetString(pb, key, "undef", buf, -1)) {
            Scene_ParseColor(c, buf);
            dst = self->zoneColors[i];
            for (k = 0; k < 4; k++)
                dst[k] = c[k];
        } else {
            self->zoneColors[i][0] = -256.0f;
        }
        snprintf(key, 0x40, "%s%d", "ApplyDirectionalLightForZone", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &self->zoneApply[i]);
    }
    for (k = 0; k < self->count; k++) {
        l = &self->lights[k];
        VIRTUAL_CALL(l, vptr, 0x08, void (*)(Light *, ParameterBlock *, s32))(l, pb, k);
    }
    return 1;
}

/* 0x00204260 (76 B) black, visibility 1, haziness 0.5 */
FogInfo *FogInfo_ctor(FogInfo *self)
{
    self->vptr = FOG_INFO_VTABLE;
    memset(self->color, 0, 0x10);
    self->visibility = 1.0f;
    self->haziness = 0.5f;
    return self;
}

/* the four colour channels equal (inlined) */
static inline int FogColor_Equal(const float *a, const float *b)
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

/* 0x002042b0 (224 B) */
int FogInfo_Equal(const FogInfo *a, const FogInfo *b)
{
    return FogColor_Equal(a->color, b->color) &&
           a->visibility == b->visibility && a->haziness == b->haziness;
}

/* 0x00204390 (204 B) vtable slot 0: "Fog". 0 without it */
int FogInfo_Read(FogInfo *self, ParameterBlock *pb)
{
    char buf[0x110];
    float c[4];
    s32 i;

    if (!ParameterBlock_SelectSection(pb, "Fog"))
        return 0;
    ParameterBlock_GetString(pb, "ColorRGB", "undef", buf, -1);
    Scene_ParseColor(c, buf);
    for (i = 0; i < 4; i++)
        self->color[i] = c[i];
    ParameterBlock_GetFloat(pb, "Visibility", 1.0f, &self->visibility);
    ParameterBlock_GetFloat(pb, "Haziness", 0.5f, &self->haziness);
    return 1;
}

/* the emitter flags a sound's values ask for (inlined twice) */
static inline u32 Sound_Flags(const BasicSoundTempData *d)
{
    u32 f = SNDEMIT_02;

    if (d->oneShot != 0)
        f |= SNDEMIT_ONCE;
    if (d->looping != 0)
        f |= SNDEMIT_LOOP;
    if (d->isStream != 0)
        f |= SNDEMIT_STREAM;
    if (d->resetWhenInaudible != 0)
        f |= SNDEMIT_RETRIGGER;
    return f;
}

/* the same without SNDEMIT_02 (the continuous animated sounds') */
static inline u32 Sound_Flags0(const BasicSoundTempData *d)
{
    u32 f = 0;

    if (d->oneShot != 0)
        f |= SNDEMIT_ONCE;
    if (d->looping != 0)
        f |= SNDEMIT_LOOP;
    if (d->isStream != 0)
        f |= SNDEMIT_STREAM;
    if (d->resetWhenInaudible != 0)
        f |= SNDEMIT_RETRIGGER;
    return f;
}

/* 0x00204460 (204 B) */
BasicSoundTempData *BasicSoundTempData_ctor(BasicSoundTempData *self)
{
    self->vptr = BASIC_SOUND_TEMPDATA_VTABLE;
    Vec4_Default(&self->pos);
    Str_CopySize(self->file, "none", 0x104)
    self->pos = s_origin;
    self->maxDistance = 0.0f;
    self->minDistance = 0.0f;
    self->looping = 0;
    self->oneShot = 0;
    self->resetWhenInaudible = 0;
    self->force2D = 0;
    self->stereo = 0;
    self->oneShotDistance = 0.0f;
    self->triggerPercent = 0.0f;
    memset(&self->params, 0, sizeof(self->params));
    self->priority = 10;
    return self;
}

/* 0x00204530 (408 B) vtable slot 0: the file, the position, the flags,
   the distances (the emitter's too), the priority. 0 without a file */
int BasicSoundTempData_Read(BasicSoundTempData *self, ParameterBlock *pb)
{
    if (!ParameterBlock_GetString(pb, "SoundResourceFile", "none", self->file, -1))
        return 0;
    ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->pos.x);
    ParameterBlock_GetInt(pb, "Looping", 0, &self->looping);
    ParameterBlock_GetInt(pb, "OneShot", 0, &self->oneShot);
    ParameterBlock_GetInt(pb, "ResetWhenInaudible", 0, &self->resetWhenInaudible);
    ParameterBlock_GetInt(pb, "Force2D", 0, &self->force2D);
    ParameterBlock_GetInt(pb, "Stereo", 0, &self->stereo);
    ParameterBlock_GetFloat(pb, "OneShotDistance", 20.0f, &self->oneShotDistance);
    ParameterBlock_GetFloat(pb, "RandomTriggerPercent", 100.0f, &self->triggerPercent);
    ParameterBlock_GetFloat(pb, "MaxDistance", 0.0f, &self->maxDistance);
    ParameterBlock_GetFloat(pb, "MinDistance", 0.0f, &self->minDistance);
    ParameterBlock_GetInt(pb, "Priority", 10, &self->priority);
    ParameterBlock_GetInt(pb, "IsStream", 0, &self->isStream);
    self->params.minDistance = self->minDistance;
    self->params.maxDistance = self->maxDistance;
    return 1;
}

/* 0x002046d0 (76 B) */
DriveOnSoundTempData *DriveOnSoundTempData_ctor(DriveOnSoundTempData *self)
{
    BasicSoundTempData_ctor(&self->base);
    self->base.vptr = DRIVE_ON_TEMPDATA_VTABLE;
    self->sampleSpeed = 0;
    self->minVolume = 0;
    self->minSpeed = 0;
    self->maxSpeed = 0;
    self->resonantSpeed = 0;
    self->freqSlope = 0.0f;
    return self;
}

/* 0x00204720 (208 B) vtable slot 0: the surface's speeds */
int DriveOnSoundTempData_Read(DriveOnSoundTempData *self, ParameterBlock *pb)
{
    if (!BasicSoundTempData_Read(&self->base, pb))
        return 0;
    ParameterBlock_GetInt(pb, "MaterialSampleSpeed", 0, &self->sampleSpeed);
    ParameterBlock_GetInt(pb, "MaterialMinVolume", 0, &self->minVolume);
    ParameterBlock_GetInt(pb, "MaterialMinSpeed", 0, &self->minSpeed);
    ParameterBlock_GetInt(pb, "MaterialMaxSpeed", 0, &self->maxSpeed);
    ParameterBlock_GetInt(pb, "MaterialResonantFreqSpeed", 0, &self->resonantSpeed);
    ParameterBlock_GetFloat(pb, "MaterialFreqSlope", 0.0f, &self->freqSlope);
    return 1;
}

/* 0x002047f0 (124 B) */
ContinuousSoundTempData *ContinuousSoundTempData_ctor(ContinuousSoundTempData *self)
{
    BasicSoundTempData_ctor(&self->base);
    self->base.vptr = CONTINUOUS_TEMPDATA_VTABLE;
    Str_CopyMax(self->attachTo, "body", 0x103);
    self->startDisabled = 0;
    return self;
}

/* 0x00204870 (152 B) vtable slot 0 */
int ContinuousSoundTempData_Read(ContinuousSoundTempData *self, ParameterBlock *pb)
{
    if (!BasicSoundTempData_Read(&self->base, pb))
        return 0;
    ParameterBlock_GetString(pb, "AttachToObject", "body", self->attachTo, -1);
    ParameterBlock_GetInt(pb, "StartDisabled", 0, &self->startDisabled);
    ParameterBlock_GetString(pb, "SoundConfigFile", "", self->configFile, -1);
    return 1;
}

/* 0x00204910 (120 B) */
SoultreeSoundTempData *SoultreeSoundTempData_ctor(SoultreeSoundTempData *self)
{
    BasicSoundTempData_ctor(&self->base);
    self->base.vptr = SOULTREE_TEMPDATA_VTABLE;
    Str_CopyMax(self->attachTo, "body", 0x103);
    return self;
}

/* 0x00204990 (96 B) vtable slot 0 */
int SoultreeSoundTempData_Read(SoultreeSoundTempData *self, ParameterBlock *pb)
{
    if (!BasicSoundTempData_Read(&self->base, pb))
        return 0;
    ParameterBlock_GetString(pb, "AttachToObject", "body", self->attachTo, -1);
    return 1;
}

/* 0x002049f0 (56 B) */
AmbientSoundTempData *AmbientSoundTempData_ctor(AmbientSoundTempData *self)
{
    BasicSoundTempData_ctor(&self->base);
    self->base.vptr = AMBIENT_TEMPDATA_VTABLE;
    self->cycleTime = 0.0f;
    return self;
}

/* 0x00204a30 (88 B) vtable slot 0 */
int AmbientSoundTempData_Read(AmbientSoundTempData *self, ParameterBlock *pb)
{
    if (!BasicSoundTempData_Read(&self->base, pb))
        return 0;
    ParameterBlock_GetFloat(pb, "CycleTime", 0.0f, &self->cycleTime);
    return 1;
}

/* 0x00204a90 (20 B) */
BasicSound *BasicSound_ctor(BasicSound *self)
{
    self->vptr = BASIC_SOUND_VTABLE;
    return self;
}

/* 0x00204ab0 (60 B) */
SoultreeSound *SoultreeSound_ctor(SoultreeSound *self)
{
    BasicSound_ctor(&self->base);
    self->base.vptr = SOULTREE_SOUND_VTABLE;
    self->emitter = NULL;
    self->data = NULL;
    return self;
}

/* the values of type T read by its vtable slot 0, freed when there is no
   file (inlined four times) */
#define SOUND_READ_DATA(field, T, size, line, ctor)                                       \
    do {                                                                                  \
        T *d_ = (T *)Mem_New(size, kFile, line);                                         \
        if (d_ != NULL)                                                                   \
            d_ = ctor(d_);                                                                \
        self->field = d_;                                                                 \
        if (!VIRTUAL_CALL(self->field, base.vptr, 0x08, int (*)(T *, ParameterBlock *))(       \
                self->field, pb)) {                                                       \
            Mem_Delete(self->field);                                                      \
            self->field = NULL;                                                           \
            return 0;                                                                     \
        }                                                                                 \
    } while (0)

/* 0x00204af0 (136 B) vtable slot 0: its values. 0 without a file */
int SoultreeSound_Read(SoultreeSound *self, ParameterBlock *pb)
{
    SOUND_READ_DATA(data, SoultreeSoundTempData, 0x290, 3546, SoultreeSoundTempData_ctor);
    return 1;
}

/* 0x00204b80 (200 B) vtable slot 1: the emitter on model's node in group
   (once, looping, a stream, re-armed as its values say); the values
   freed */
int SoultreeSound_Create(SoultreeSound *self, SoultreeNode *model, void *group)
{
    SoultreeSoundTempData *d = self->data;

    self->emitter = &AuralScape_CreateSoultreeEmitter(
                         ((Game *)g_gameConfig)->sound, d->attachTo, model, group, d->base.file,
                         &d->base.params, &d->base.pos, &s_origin, 1, (s16)d->base.priority,
                         Sound_Flags(&d->base), 0, d->base.force2D, d->base.oneShotDistance,
                         d->base.triggerPercent)->base;
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x00204c50 (36 B) */
TriggeredAnimObjectSound *TriggeredAnimObjectSound_ctor(TriggeredAnimObjectSound *self)
{
    self->vptr = TRIGGERED_SOUND_VTABLE;
    self->voice = NULL;
    self->timeStart = 0.0f;
    self->name[0] = '\0';
    self->played = 0;
    return self;
}

/* 0x00204c80 (80 B) its voice in group (static, 2D). 1 */
int TriggeredAnimObjectSound_Load(TriggeredAnimObjectSound *self, void *group)
{
    self->voice = PSXAudio_CreateSound(((Game *)g_gameConfig)->sound->audio, group, self->name,
                                       SOUND_CREATE_STATIC, 1, NULL, 0);
    return 1;
}

/* 0x00204cd0 (84 B) vtable slot 0: played (the sound world on) */
int TriggeredAnimObjectSound_Play(TriggeredAnimObjectSound *self)
{
    if (self->voice != NULL && ((Game *)g_gameConfig)->sound->enabled != 0)
        return VIRTUAL_CALL(self->voice, vptr, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(self->voice, 2);
    return 0;
}

/* 0x00204d30 (156 B) "Sound<i+1>" and "Sound<i+1>TimeStart". 1 */
int TriggeredAnimObjectSound_Read(TriggeredAnimObjectSound *self, ParameterBlock *pb, s32 i)
{
    char key[0x40];

    snprintf(key, 0x3c, "Sound%d", i + 1);
    ParameterBlock_GetString(pb, key, "None", self->name, -1);
    snprintf(key, 0x3c, "Sound%dTimeStart", i + 1);
    ParameterBlock_GetFloat(pb, key, 0.0f, &self->timeStart);
    return 1;
}

/* 0x00204dd0 (64 B) */
ContinuousAnimObjectSound *ContinuousAnimObjectSound_ctor(ContinuousAnimObjectSound *self)
{
    BasicSound_ctor(&self->base);
    self->base.vptr = CONTINUOUS_SOUND_VTABLE;
    self->emitter = NULL;
    self->data = NULL;
    self->animEmitter = NULL;
    return self;
}

/* 0x00204e10 (136 B) vtable slot 0: its values. 0 without a file */
int ContinuousAnimObjectSound_Read(ContinuousAnimObjectSound *self, ParameterBlock *pb)
{
    SOUND_READ_DATA(data, ContinuousSoundTempData, 0x390, 3641, ContinuousSoundTempData_ctor);
    return 1;
}

/* 0x00204ea0 (452 B) vtable slot 2: the emitter keyed to the animation of
   the scene's toy named toy (the first such animated one; none: no
   animation), on model's node (disabled when its values say); the values
   freed */
int ContinuousAnimObjectSound_CreateAnimated(ContinuousAnimObjectSound *self, BasicScene *scene,
                                             SoultreeNode *model, const char *toy, void *group)
{
    u32 flags;
    s32 i;
    KeyFrameAnimRef *anim = NULL;
    KeyFramedModel *t;
    ContinuousSoundTempData *d;

    flags = 0;
    if (self->data->base.oneShot != 0)
        flags |= SNDEMIT_ONCE;
    if (self->data->base.looping != 0)
        flags |= SNDEMIT_LOOP;
    if (self->data->base.isStream != 0)
        flags |= SNDEMIT_STREAM;
    if (self->data->base.resetWhenInaudible != 0)
        flags |= SNDEMIT_RETRIGGER;
    for (i = 0; i < scene->dynamicModels->count; i++) {
        t = (KeyFramedModel *)scene->dynamicModels->items[i];
        if (scene->dynamicModels->items[i] != NULL && t->base.kind == TOY_KEYFRAMED && strcmp(toy, t->refName) == 0) {
            anim = (KeyFrameAnimRef *)t->character;
            break;
        }
    }
    d = self->data;
    self->animEmitter = &AuralScape_CreateKeyFramedEmitter(
                             ((Game *)g_gameConfig)->sound, d->configFile, anim, d->attachTo, model,
                             group, NULL, &d->base.params, &d->base.pos, &s_origin, 1,
                             (s16)d->base.priority, flags, 0, d->base.force2D,
                             d->base.oneShotDistance, d->base.triggerPercent)->base.base;
    if (self->data->startDisabled != 0)
        VIRTUAL_CALL(self->animEmitter, base.vptr, GO_SLOT_DEACTIVATE, void (*)(SoundEmitter *))(
            self->animEmitter);
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x00205070 (236 B) vtable slot 1: the emitter on model's node (disabled
   when its values say); the values freed */
int ContinuousAnimObjectSound_Create(ContinuousAnimObjectSound *self, SoultreeNode *model,
                                     void *group)
{
    ContinuousSoundTempData *d = self->data;

    self->emitter = &AuralScape_CreateSoultreeEmitter(
                         ((Game *)g_gameConfig)->sound, d->attachTo, model, group, d->base.file,
                         &d->base.params, &d->base.pos, &s_origin, 1, (s16)d->base.priority,
                         Sound_Flags0(&d->base), 0, d->base.force2D, d->base.oneShotDistance,
                         d->base.triggerPercent)->base;
    if (self->data->startDisabled != 0)
        VIRTUAL_CALL(self->emitter, base.vptr, GO_SLOT_DEACTIVATE, void (*)(SoundEmitter *))(
            self->emitter);
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x00205160 (60 B) */
AmbientSound *AmbientSound_ctor(AmbientSound *self)
{
    BasicSound_ctor(&self->base);
    self->base.vptr = AMBIENT_SOUND_VTABLE;
    self->emitter = NULL;
    self->data = NULL;
    return self;
}

/* 0x002051a0 (136 B) vtable slot 0: its values. 0 without a file */
int AmbientSound_Read(AmbientSound *self, ParameterBlock *pb)
{
    SOUND_READ_DATA(data, AmbientSoundTempData, 400, 3764, AmbientSoundTempData_ctor);
    return 1;
}

/* 0x00205230 (216 B) the AmbientEmitter in group (looping or not), every
   CycleTime seconds; the values freed */
int AmbientSound_Create(AmbientSound *self, void *group)
{
    AmbientSoundTempData *d;
    AmbientEmitter *e;
    u32 flags;

    flags = SNDEMIT_02;
    if (self->data->base.looping != 0)
        flags |= SNDEMIT_LOOP;
    e = (AmbientEmitter *)Mem_New(0x1f0, kFile, 3781);
    if (e != NULL)
        e = AmbientEmitter_ctor(e, ((Game *)g_gameConfig)->sound, group,
                                (s16)self->data->base.priority, 1);
    self->emitter = e;
    d = self->data;
    AmbientEmitter_Create(self->emitter, d->base.file, &d->base.params, &d->base.pos, &s_origin,
                          flags, 0, d->base.oneShotDistance, d->base.force2D,
                          d->base.triggerPercent);
    AmbientEmitter_SetInterval(self->emitter, self->data->cycleTime);
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x00205310 (60 B) */
SoundList *AmbientSounds_ctor(SoundList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = AMBIENT_SOUNDS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00205350 (128 B) vtable slot 0 */
SoundList *AmbientSounds_dtor(SoundList *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = AMBIENT_SOUNDS_VTABLE;
        DeleteArray(self->items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the sounds' section "Sounds" and its count key (inlined thrice) */
static inline s32 Sounds_Count(ParameterBlock *pb, const char *key, s32 *count)
{
    ParameterBlock_SelectSection(pb, "Sounds");
    ParameterBlock_GetInt(pb, key, 0, count);
    return *count;
}

/* 0x002053d0 (280 B) vtable slot 27: "NumAmbientSounds" sounds from
   "AmbientSound<n>". 0 without any */
int AmbientSounds_Load(SoundList *self, ParameterBlock *pb)
{
    char sec[0x110];
    AmbientSound *a;
    s32 i;

    if (Sounds_Count(pb, "NumAmbientSounds", &self->count) == 0)
        return 0;
    self->items = __construct_new_array(Mem_Alloc(self->count * 0xc + 0x10, kFile, 3827),
                                        (void *)AmbientSound_ctor, NULL, 0xc, self->count);
    for (i = 0; i < self->count; i++) {
        snprintf(sec, 0x104, "AmbientSound%d", i + 1);
        ParameterBlock_SelectSection(pb, sec);
        a = &((AmbientSound *)self->items)[i];
        VIRTUAL_CALL(a, base.vptr, SOUND_OBJ_SLOT_READ, int (*)(AmbientSound *, ParameterBlock *))(a, pb);
    }
    return 1;
}

/* 0x002054f0 (144 B) vtable slot 28: each made in group, its emitter a
   child */
int AmbientSounds_Create(SoundList *self, void *group)
{
    AmbientSound *a;
    s32 i;

    for (i = 0; i < self->count; i++) {
        AmbientSound_Create(&((AmbientSound *)self->items)[i], group);
        a = &((AmbientSound *)self->items)[i];
        GameObject_AddChild(&self->base, (GameObject *)a->emitter, 2);
    }
    return 1;
}

/* 0x00205580 (60 B) */
SoundList *ContinuousAnimObjectSounds_ctor(SoundList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = CONTINUOUS_SOUNDS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x002055c0 (128 B) vtable slot 0 */
SoundList *ContinuousAnimObjectSounds_dtor(SoundList *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = CONTINUOUS_SOUNDS_VTABLE;
        DeleteArray(self->items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00205640 (284 B) vtable slot 27: the selected section's
   "NumberOfLoopingSounds" sounds from "<section>LoopSound<n>"; the
   section selected again. 0 without any */
int ContinuousAnimObjectSounds_Load(SoundList *self, ParameterBlock *pb)
{
    char sec[0x110], cur[0x110];
    ContinuousAnimObjectSound *c;
    s32 i;

    ParameterBlock_GetInt(pb, "NumberOfLoopingSounds", 0, &self->count);
    if (self->count == 0)
        return 0;
    self->items = __construct_new_array(Mem_Alloc(self->count * 0x10 + 0x10, kFile, 3873),
                                        (void *)ContinuousAnimObjectSound_ctor, NULL, 0x10,
                                        self->count);
    ParameterBlock_GetSectionName(pb, cur);
    for (i = 0; i < self->count; i++) {
        snprintf(sec, 0x104, "%sLoopSound%d", cur, i + 1);
        ParameterBlock_SelectSection(pb, sec);
        c = &((ContinuousAnimObjectSound *)self->items)[i];
        VIRTUAL_CALL(c, base.vptr, SOUND_OBJ_SLOT_READ, int (*)(ContinuousAnimObjectSound *, ParameterBlock *))(c, pb);
    }
    ParameterBlock_SelectSection(pb, cur);
    return 1;
}

/* 0x00205760 (244 B) vtable slot 28: each made on model - keyed to the
   toy's animation when it names a config file */
int ContinuousAnimObjectSounds_Create(SoundList *self, BasicScene *scene, SoultreeNode *model,
                                      const char *toy, void *group)
{
    s32 i;

#define SOUND_AT(i) (&((ContinuousAnimObjectSound *)self->items)[i])
    for (i = 0; i < self->count; i++) {
        if (!(strlen(SOUND_AT(i)->data->configFile) == 0))
            VIRTUAL_CALL(SOUND_AT(i), base.vptr, SOUND_OBJ_SLOT_CREATE2,
                         int (*)(ContinuousAnimObjectSound *, BasicScene *, SoultreeNode *, const char *,
                                 void *))(SOUND_AT(i), scene, model, toy, group);
        else
            VIRTUAL_CALL(SOUND_AT(i), base.vptr, SOUND_OBJ_SLOT_CREATE,
                         int (*)(ContinuousAnimObjectSound *, SoultreeNode *, void *))(SOUND_AT(i), model, group);
    }
#undef SOUND_AT
    return 1;
}

/* 0x00205860 (64 B) */
SoundList *SoultreeSounds_ctor(SoundList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SOULTREE_SOUNDS_VTABLE;
    self->count = 0;
    self->items = NULL;
    self->field_38 = 0;
    return self;
}

/* 0x002058a0 (128 B) vtable slot 0 */
SoundList *SoultreeSounds_dtor(SoundList *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SOULTREE_SOUNDS_VTABLE;
        DeleteArray(self->items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00205920 (280 B) vtable slot 27: "NumSoultreeSounds" sounds from
   "SoultreeSound<n>". 0 without any */
int SoultreeSounds_Load(SoundList *self, ParameterBlock *pb)
{
    char sec[0x110];
    SoultreeSound *t;
    s32 i;

    if (Sounds_Count(pb, "NumSoultreeSounds", &self->count) == 0)
        return 0;
    self->items = __construct_new_array(Mem_Alloc(self->count * 0xc + 0x10, kFile, 3934),
                                        (void *)SoultreeSound_ctor, NULL, 0xc, self->count);
    for (i = 0; i < self->count; i++) {
        snprintf(sec, 0x104, "SoultreeSound%d", i + 1);
        ParameterBlock_SelectSection(pb, sec);
        t = &((SoultreeSound *)self->items)[i];
        VIRTUAL_CALL(t, base.vptr, SOUND_OBJ_SLOT_READ, int (*)(SoultreeSound *, ParameterBlock *))(t, pb);
    }
    return 1;
}

/* 0x00205a40 (128 B) vtable slot 28: each made in group (on no model) */
int SoultreeSounds_Create(SoundList *self, void *group)
{
    SoultreeSound *t;
    s32 i;

    for (i = 0; i < self->count; i++) {
        t = &((SoultreeSound *)self->items)[i];
        VIRTUAL_CALL(t, base.vptr, SOUND_OBJ_SLOT_CREATE, int (*)(SoultreeSound *, SoultreeNode *, void *))(
            t, NULL, group);
    }
    return 1;
}

/* 0x00205ac0 (8 B) vtable slot 23 (the inline's copy) */
int SoultreeSounds_KeyDown(SoundList *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x00205ad0 (8 B) vtable slot 12 (the inline's copy) */
int SoultreeSounds_Tick(SoundList *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* 0x00205ae0 (60 B) */
SoundList *CollisionSounds_ctor(SoundList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = COLLISION_SOUNDS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00205b20 (128 B) vtable slot 0 */
SoundList *CollisionSounds_dtor(SoundList *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = COLLISION_SOUNDS_VTABLE;
        DeleteArray(self->items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00205ba0 (280 B) vtable slot 27: "NumMaterialCollisionSounds" values
   from "MaterialCollisionSound<n>". 0 without any */
int CollisionSounds_Load(SoundList *self, ParameterBlock *pb)
{
    char sec[0x110];
    BasicSoundTempData *d;
    s32 i;

    if (Sounds_Count(pb, "NumMaterialCollisionSounds", &self->count) == 0)
        return 0;
    self->items = __construct_new_array(Mem_Alloc(self->count * 0x180 + 0x10, kFile, 4021),
                                        (void *)BasicSoundTempData_ctor, NULL, 0x180,
                                        self->count);
    for (i = 0; i < self->count; i++) {
        snprintf(sec, 0x104, "MaterialCollisionSound%d", i + 1);
        ParameterBlock_SelectSection(pb, sec);
        d = &((BasicSoundTempData *)self->items)[i];
        VIRTUAL_CALL(d, vptr, 0x08, int (*)(BasicSoundTempData *, ParameterBlock *))(d, pb);
    }
    return 1;
}

/* 0x00205cc0 (196 B) vtable slot 28: each the emitter's impact sound n
   (a message made, not shown, when one fails). 0 without the sound
   world */
int CollisionSounds_Create(SoundList *self, void *unused, MaterialSoundEmitter *emitter)
{
    char msg[0x100];
    s32 i;

    (void)unused;
    if (((Game *)g_gameConfig)->sound == NULL)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (!VIRTUAL_CALL(emitter, base.base.vptr, MSE_SLOT_ADD_IMPACT, int (*)(MaterialSoundEmitter *, s32, const char *, const SoundEmitterParams *))(emitter, i + 1, ((BasicSoundTempData *)self->items)[i].file,
                                                                   &((BasicSoundTempData *)self->items)[i].params))
            snprintf(msg, 0x100, "\nScene: Failed to load material collision sound %d - %s\n",
                     i + 1, ((BasicSoundTempData *)self->items)[i].file);
    }
    return 1;
}

/* 0x00205d90 (64 B) vtable slot 29: the values freed */
void CollisionSounds_Free(SoundList *self)
{
    if (self->items != NULL) {
        if (self->items != NULL)                            /* delete[]: its own test */
            Mem_FreeUntagged((u8 *)self->items - 0x10);
        self->items = NULL;
    }
}

/* 0x00205dd0 (68 B) */
DriveOnSounds *DriveOnSounds_ctor(DriveOnSounds *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = DRIVE_ON_SOUNDS_VTABLE;
    self->materialCount = 0;
    self->materials = NULL;
    self->terrainCount = 0;
    self->terrains = NULL;
    return self;
}

/* 0x00205e20 (156 B) vtable slot 0 */
DriveOnSounds *DriveOnSounds_dtor(DriveOnSounds *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = DRIVE_ON_SOUNDS_VTABLE;
        DeleteArray(self->materials);
        DeleteArray(self->terrains);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a surface's loops' values (inlined twice) */
static inline DriveOnSoundTempData *DriveOn_Load(ParameterBlock *pb, s32 count, s32 line,
                                          const char *fmt)
{
    char sec[0x110];
    DriveOnSoundTempData *a, *d;
    s32 i;

    a = (DriveOnSoundTempData *)__construct_new_array(Mem_Alloc(count * 0x1a0 + 0x10, kFile, line),
                                                      (void *)DriveOnSoundTempData_ctor, NULL,
                                                      0x1a0, count);
    for (i = 0; i < count; i++) {
        snprintf(sec, 0x104, fmt, i + 1);
        ParameterBlock_SelectSection(pb, sec);
        d = &a[i];
        VIRTUAL_CALL(d, base.vptr, 0x08, int (*)(DriveOnSoundTempData *, ParameterBlock *))(d, pb);
    }
    return a;
}

/* DriveOn_Load into the caller's buffers (inlined) */
static inline DriveOnSoundTempData *DriveOn_Load_In(char *sec, ParameterBlock *pb, s32 count, s32 line,
                                          const char *fmt)
{
    DriveOnSoundTempData *a, *d;
    s32 i;

    a = (DriveOnSoundTempData *)__construct_new_array(Mem_Alloc(count * 0x1a0 + 0x10, kFile, line),
                                                      (void *)DriveOnSoundTempData_ctor, NULL,
                                                      0x1a0, count);
    for (i = 0; i < count; i++) {
        snprintf(sec, 0x104, fmt, i + 1);
        ParameterBlock_SelectSection(pb, sec);
        d = &a[i];
        VIRTUAL_CALL(d, base.vptr, 0x08, int (*)(DriveOnSoundTempData *, ParameterBlock *))(d, pb);
    }
    return a;
}

/* 0x00205ec0 (504 B) vtable slot 27: the materials' and the terrain's
   drive-on loops ("MaterialDriveOnSound<n>", "TerrainDriveOnSound<n>").
   0 without any */
int DriveOnSounds_Load(DriveOnSounds *self, ParameterBlock *pb)
{
    char sec[0x110];
    DriveOnSoundTempData *d;
    s32 i;

    ParameterBlock_SelectSection(pb, "Sounds");
    ParameterBlock_GetInt(pb, "NumMaterialDriveOnSounds", 0, &self->materialCount);
    ParameterBlock_GetInt(pb, "NumTerrainDriveOnSounds", 0, &self->terrainCount);
    if (self->materialCount == 0 && self->terrainCount == 0)
        return 0;
    if (self->materialCount != 0) {
        self->materials = (DriveOnSoundTempData *)__construct_new_array(
            Mem_Alloc(self->materialCount * 0x1a0 + 0x10, kFile, 4089), (void *)DriveOnSoundTempData_ctor, NULL,
            0x1a0, self->materialCount);
        for (i = 0; i < self->materialCount; i++) {
            snprintf(sec, 0x104, "MaterialDriveOnSound%d", i + 1);
            ParameterBlock_SelectSection(pb, sec);
            d = &self->materials[i];
            VIRTUAL_CALL(d, base.vptr, 0x08, int (*)(DriveOnSoundTempData *, ParameterBlock *))(d, pb);
        }
    }
    if (self->terrainCount != 0) {
        self->terrains = (DriveOnSoundTempData *)__construct_new_array(
            Mem_Alloc(self->terrainCount * 0x1a0 + 0x10, kFile, 4101), (void *)DriveOnSoundTempData_ctor, NULL,
            0x1a0, self->terrainCount);
        for (i = 0; i < self->terrainCount; i++) {
            snprintf(sec, 0x104, "TerrainDriveOnSound%d", i + 1);
            ParameterBlock_SelectSection(pb, sec);
            d = &self->terrains[i];
            VIRTUAL_CALL(d, base.vptr, 0x08, int (*)(DriveOnSoundTempData *, ParameterBlock *))(d, pb);
        }
    }
    return 1;
}

/* a loop's record for the emitter (set 1: the materials', 0: the
   terrain's) (inlined twice) */
static inline void DriveOn_Add(MaterialSoundEmitter *emitter, DriveOnSoundTempData *d, s32 n, s32 line,
                        s32 set)
{
    char msg[0x100];
    MaterialLoopSound *r = (MaterialLoopSound *)Mem_New(0x2c, kFile, line);

    r->field_4 = n;
    r->baseSpeed = d->sampleSpeed;
    r->minVolume = d->minVolume;
    r->lowSpeed = d->minSpeed;
    r->highSpeed = d->maxSpeed;
    r->peakSpeed = d->resonantSpeed;
    r->pitchRange = d->freqSlope;
    r->minDistance = d->base.minDistance;
    r->maxDistance = d->base.maxDistance;
    r->pitchStep = -1;
    if (!VIRTUAL_CALL(emitter, base.base.vptr, MSE_SLOT_ADD_LOOP, int (*)(MaterialSoundEmitter *, const char *, MaterialLoopSound *, s32))(emitter, d->base.file, r, set))
        snprintf(msg, 0x100, "\nScene: Failed to load material drive-on sound %d - %s\n", n,
                 d->base.file);
}

/* DriveOn_Add into the caller's buffers (inlined) */
#define DriveOn_Add_In(msg, emitter, d, n, line, set) \
    do { \
    MaterialLoopSound *r = (MaterialLoopSound *)Mem_New(0x2c, kFile, (line)); \
 \
    r->field_4 = (n); \
    r->baseSpeed = (d)->sampleSpeed; \
    r->minVolume = (d)->minVolume; \
    r->lowSpeed = (d)->minSpeed; \
    r->highSpeed = (d)->maxSpeed; \
    r->peakSpeed = (d)->resonantSpeed; \
    r->pitchRange = (d)->freqSlope; \
    r->minDistance = (d)->base.minDistance; \
    r->maxDistance = (d)->base.maxDistance; \
    r->pitchStep = -1; \
    if (!VIRTUAL_CALL((emitter), base.base.vptr, MSE_SLOT_ADD_LOOP, int (*)(MaterialSoundEmitter *, const char *, MaterialLoopSound *, s32))((emitter), (d)->base.file, r, (set))) \
        snprintf((msg), 0x100, "\nScene: Failed to load material drive-on sound %d - %s\n", (n), \
                 (d)->base.file); \
    } while (0)

/* 0x002060c0 (632 B) vtable slot 28: the emitter's loops (the materials'
   set 1, the terrain's set 0). 0 without the sound world */
int DriveOnSounds_Create(DriveOnSounds *self, void *unused, MaterialSoundEmitter *emitter)
{
    char msg[0x100];
    s32 i;

    (void)unused;
    if (((Game *)g_gameConfig)->sound == NULL)
        return 0;
    for (i = 0; i < self->materialCount; i++)
        DriveOn_Add_In(msg, emitter, &self->materials[i], i + 1, 4126, 1);
    for (i = 0; i < self->terrainCount; i++)
        DriveOn_Add_In(msg, emitter, &self->terrains[i], i + 1, 4148, 0);
    return 1;
}

/* 0x00206340 (92 B) vtable slot 29: the values freed */
void DriveOnSounds_Free(DriveOnSounds *self)
{
    if (self->materials != NULL) {
        if (self->materials != NULL)
            Mem_FreeUntagged((u8 *)self->materials - 0x10);
        self->materials = NULL;
    }
    if (self->terrains != NULL) {
        if (self->terrains != NULL)
            Mem_FreeUntagged((u8 *)self->terrains - 0x10);
        self->terrains = NULL;
    }
}

/* 0x002063a0 (60 B) */
InstanceMasterTempData *InstanceMasterTempData_ctor(InstanceMasterTempData *self)
{
    self->vptr = INSTANCE_MASTER_TEMPDATA_VTABLE;
    strcpy(self->model, "");
    return self;
}

/* 0x002063e0 (56 B) vtable slot 0 */
int InstanceMasterTempData_Read(InstanceMasterTempData *self, ParameterBlock *pb)
{
    ParameterBlock_GetString(pb, "Model", "", self->model, -1);
    return 1;
}

/* 0x00206420 (208 B) "none" at the origin, looking along z, up y, lit */
StaticModelTempData *StaticModelTempData_ctor(StaticModelTempData *self)
{
    self->vptr = STATIC_TEMPDATA_VTABLE;
    Vec4_Default(&self->pos);
    Vec4_Default(&self->look);
    Vec4_Default(&self->up);
    Str_CopySize(self->name, "none", 0x104)
    self->pos = s_origin;
    self->look = s_axisZ;
    self->up = s_axisY;
    self->useLighting = 1;
    self->useDynamicLighting = 0;
    self->shadowReceiver = 1;
    return self;
}

/* 0x002064f0 (288 B) vtable slot 0: "SLT"'s name, the placement, the
   lighting */
int StaticModelTempData_Read(StaticModelTempData *self, ParameterBlock *pb)
{
    char buf[0x110];

    ParameterBlock_GetString(pb, "SLT", "none", buf, -1);
    Str_CopyStem(self->name, buf);
    ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->pos.x);
    ParameterBlock_GetVector(pb, "LookVector", &s_axisZ.x, &self->look.x);
    ParameterBlock_GetVector(pb, "UpVector", &s_axisY.x, &self->up.x);
    ParameterBlock_GetInt(pb, "UseLighting", 1, &self->useLighting);
    ParameterBlock_GetInt(pb, "UseDynamicLighting", 0, &self->useDynamicLighting);
    return 1;
}

/* 0x00206610 (120 B) */
StandardStaticTempData *StandardStaticTempData_ctor(StandardStaticTempData *self)
{
    StaticModelTempData_ctor(&self->base);
    self->base.vptr = STANDARD_TEMPDATA_VTABLE;
    Str_CopyMax(self->file, "none", 0x103);
    return self;
}

/* 0x00206690 (32 B) vtable slot 0 */
int StandardStaticTempData_Read(StandardStaticTempData *self, ParameterBlock *pb)
{
    StaticModelTempData_Read(&self->base, pb);
    return 1;
}

/* 0x002066b0 (144 B) everything 0 (the defaults are Read's) */
PhysicsObjectTempData *PhysicsObjectTempData_ctor(PhysicsObjectTempData *self)
{
    StaticModelTempData_ctor(&self->base);
    self->base.vptr = PHYSICS_TEMPDATA_VTABLE;
    Vec4_Default(&self->cg);
    strcpy(self->file, "");
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->cg = t;
    }
    self->weight = 0.0f;
    self->inertiaScale = 0.0f;
    self->friction = 0.0f;
    self->restitution = 0.0f;
    self->drag = 0.0f;
    self->angularRateDrag = 0.0f;
    self->angularImpulseScale = 0.0f;
    self->frictionTorqueScale = 0.0f;
    self->unpenetrationScale = 0.0f;
    self->unrotationScale = 0.0f;
    return self;
}

/* 0x00206740 (76 B) */
PhysicsObjectTempData *PhysicsObjectTempData_dtor(PhysicsObjectTempData *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PHYSICS_TEMPDATA_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00206790 (360 B) vtable slot 1: the model and the physics constants */
int PhysicsObjectTempData_Read(PhysicsObjectTempData *self, ParameterBlock *pb)
{
    ParameterBlock_GetString(pb, "SLT", "none", self->file, -1);
    ParameterBlock_GetFloat(pb, "Weight", 0.0f, &self->weight);
    ParameterBlock_GetFloat(pb, "InertiaScale", 1.0f, &self->inertiaScale);
    ParameterBlock_GetVector(pb, "CG", &s_origin.x, &self->cg.x);
    ParameterBlock_GetFloat(pb, "Restitution", 0.0f, &self->restitution);
    ParameterBlock_GetFloat(pb, "Friction", 0.0f, &self->friction);
    ParameterBlock_GetFloat(pb, "Drag", 0.0f, &self->drag);
    ParameterBlock_GetFloat(pb, "AngularRateDrag", 0.0f, &self->angularRateDrag);
    ParameterBlock_GetFloat(pb, "AngularImpulseScale", 0.0f, &self->angularImpulseScale);
    ParameterBlock_GetFloat(pb, "FrictionTorqueScale", 1.0f, &self->frictionTorqueScale);
    ParameterBlock_GetFloat(pb, "UnpenetrationScale", 0.5f, &self->unpenetrationScale);
    ParameterBlock_GetFloat(pb, "UnrotationScale", 0.0f, &self->unrotationScale);
    return 1;
}

/* 0x00206900 (64 B) */
CollisionObjectTempData *CollisionObjectTempData_ctor(CollisionObjectTempData *self)
{
    StaticModelTempData_ctor(&self->base);
    self->base.vptr = COLLISION_TEMPDATA_VTABLE;
    self->material = 0;
    self->soundMaterial = 0;
    self->field_158 = 0;
    return self;
}

/* 0x00206940 (192 B) vtable slot 1: the shared values, the name "COL"'s
   (else "SLT"'s) */
int CollisionObjectTempData_Read(CollisionObjectTempData *self, ParameterBlock *pb)
{
    char buf[0x110];

    StaticModelTempData_Read(&self->base, pb);
    if (!ParameterBlock_GetString(pb, "COL", "none", buf, -1))
        ParameterBlock_GetString(pb, "SLT", "none", buf, -1);
    Str_CopyStem(self->base.name, buf);
    return 1;
}

/* 0x00206a00 (24 B) */
BasicStaticModel *BasicStaticModel_ctor(BasicStaticModel *self)
{
    self->vptr = BASIC_STATIC_VTABLE;
    self->type = 0;
    return self;
}

/* 0x00206a20 (76 B) vtable slot 0 */
BasicStaticModel *BasicStaticModel_dtor(BasicStaticModel *self, short flag)
{
    if (self != NULL) {
        self->vptr = BASIC_STATIC_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00206a70 (60 B) */
StandardStaticModel *StandardStaticModel_ctor(StandardStaticModel *self)
{
    BasicStaticModel_ctor(&self->base);
    self->base.vptr = STANDARD_STATIC_VTABLE;
    self->model = NULL;
    self->data = NULL;
    return self;
}

/* 0x00206ab0 (124 B) vtable slot 0 */
StandardStaticModel *StandardStaticModel_dtor(StandardStaticModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = STANDARD_STATIC_VTABLE;
        if (self->data != NULL) {
            Mem_Delete(self->data);
            self->data = NULL;
        }
        BasicStaticModel_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00206b30 (104 B) vtable slot 1: its section's values */
void StandardStaticModel_Read(StandardStaticModel *self, ParameterBlock *pb)
{
    StandardStaticTempData *d = (StandardStaticTempData *)Mem_New(0x260, kFile, 4358);

    if (d != NULL)
        d = StandardStaticTempData_ctor(d);
    self->data = d;
    VCALL(&self->data->base, vptr, TEMPDATA_SLOT_READ,
          int (*)(StaticModelTempData *, ParameterBlock *))(&self->data->base, pb);
}

/* 0x00206ba0 (496 B) vtable slot 2: "<name>.slt" loaded into the zone's
   space (lit as its values say, shadows received or not), placed and
   made a child of the zone's models; its values freed. A model whose
   name starts "skymnts" is the scene's sky mounts. 0 for "none" */
int StandardStaticModel_Create(StandardStaticModel *self, BasicScene *scene)
{
    StandardStaticTempData *d = self->data;
    RenderableObject *m;

    if (strcmp(d->base.name, "none") == 0)
        return 0;
    snprintf(self->data->file, 0x104, "%s.slt", self->data->base.name);
    m = (RenderableObject *)Mem_New(0x1d0, kFile, 4375);
    if (m != NULL)
        m = (RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)m, 1);
    self->model = m;
    if (!(!VIRTUAL_CALL_AT(0x168, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
            self->model, self->data->file, 0, self->data->base.useDynamicLighting))) {
        BIT_OF(self->model->flags173, 0, 3) = self->data->base.shadowReceiver;
        Str_CopyMax(self->model->node.name, self->data->file, 0x3f);
        SoultreeObject_SetPositionVal(&self->model->node, VEC4_ARG(&self->data->base.pos));
        SoultreeObject_SetOrientation(&self->model->node, &self->data->base.look,
                                      &self->data->base.up, 1, 0, 0);
        SoultreeObject_InsertInSpace(&self->model->node, scene->visSpaces[scene->zone], 1);
        GameObject_AddChild(&scene->zoneModels[scene->zone]->base,
                            (self->model != NULL) ? &self->model->node.go : (GameObject *)self->model, 0);
    } else {
        self->model = NULL;
    }
    Mem_Delete(self->data);
    self->data = NULL;
    if (self->model != NULL && strncasecmp(self->model->node.name, "skymnts", 7) == 0)
        scene->skyMounts = self->model;
    return 1;
}

/* 0x00206d90 (32 B) */
BasicCollisionObject *BasicCollisionObject_ctor(BasicCollisionObject *self)
{
    self->vptr = BASIC_COLLISION_VTABLE;
    self->type = 0;
    self->object = NULL;
    self->data = NULL;
    return self;
}

/* 0x00206db0 (112 B) */
BasicCollisionObject *BasicCollisionObject_dtor(BasicCollisionObject *self, short flag)
{
    if (self != NULL) {
        self->vptr = BASIC_COLLISION_VTABLE;
        if (self->data != NULL) {
            Mem_Delete(self->data);
            self->data = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00206e20 (104 B) vtable slot 0: its section's values */
void BasicCollisionObject_Read(BasicCollisionObject *self, ParameterBlock *pb)
{
    CollisionObjectTempData *d = (CollisionObjectTempData *)Mem_New(0x160, kFile, 4420);

    if (d != NULL)
        d = CollisionObjectTempData_ctor(d);
    self->data = d;
    VCALL(&self->data->base, vptr, TEMPDATA_SLOT_READ_KIND,
          int (*)(CollisionObjectTempData *, ParameterBlock *))(self->data, pb);
}

/* 0x00206e90 (584 B) vtable slot 1: the ".col" loaded (a static object,
   its material and surface), a child of the zone's collision objects,
   placed (twice) and put into the zone's collision space; its values
   freed. 0 for "none" (or the kind 2) */
int BasicCollisionObject_Create(BasicCollisionObject *self, BasicScene *scene)
{
    char name[0x110];
    Vec4 m[4];
    CollisionObjectTempData *d;

    if (self->type == 2) {
        Mem_Delete(self->data);
        self->data = NULL;
        return 0;
    }
    if (strcmp(self->data->base.name, "none") == 0)
        return 0;
    strcpy(name, self->data->base.name);
    { s32 flags = 0xd; self->object = CollisionObject_Load(NULL, name, flags); }
    if (self->object != NULL) {
        self->object->field_80 = g_collStaticObject;
        if (self->data->soundMaterial > 0)
            self->object->field_85 = (u8)self->data->soundMaterial;
        self->object->field_84 = (u8)self->data->material;
        GameObject_AddChild(&scene->zoneColliders[scene->zone]->base,
                            (self->object != NULL) ? &self->object->node : (GameObject *)self->object, 0);
        Mat_FromUpLook(m, &self->data->base.pos, &self->data->base.up, &self->data->base.look);
        VIRTUAL_CALL(self->object, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, Vec4 *))(
            self->object, m);
        VIRTUAL_CALL(self->object, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, Vec4 *))(
            self->object, m);
        CollisionObject_Place(self->object, scene->collSpaces[scene->zone], 1);
    }
    Mem_Delete(self->data);
    self->data = NULL;
    return 1;
}

/* 0x002070e0 (60 B) */
PhysicsObjectStaticModel *PhysicsObjectStaticModel_ctor(PhysicsObjectStaticModel *self)
{
    BasicStaticModel_ctor(&self->base);
    self->base.vptr = PHYSICS_STATIC_VTABLE;
    self->object = NULL;
    self->data = NULL;
    return self;
}

/* 0x00207120 (124 B) vtable slot 0 */
PhysicsObjectStaticModel *PhysicsObjectStaticModel_dtor(PhysicsObjectStaticModel *self,
                                                        short flag)
{
    if (self != NULL) {
        self->base.vptr = PHYSICS_STATIC_VTABLE;
        if (self->data != NULL) {
            PhysicsObjectTempData_dtor(self->data, 1);
            self->data = NULL;
        }
        BasicStaticModel_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002071a0 (104 B) vtable slot 1: its section's shared values (the
   physics constants are the physics object section's) */
void PhysicsObjectStaticModel_Read(PhysicsObjectStaticModel *self, ParameterBlock *pb)
{
    PhysicsObjectTempData *d = (PhysicsObjectTempData *)Mem_New(0x290, kFile, 4501);

    if (d != NULL)
        d = PhysicsObjectTempData_ctor(d);
    self->data = d;
    VCALL(&self->data->base, vptr, TEMPDATA_SLOT_READ,
          int (*)(StaticModelTempData *, ParameterBlock *))(&self->data->base, pb);
}

/* 0x00207210 (512 B) vtable slot 2: the PhysicsObject from "<file>.slt"
   in the zone's spaces, its constants (weight, inertia, friction,
   restitution; the centre of mass; the spring model's scales), placed, a
   child of the zone's models and one of its physics objects. 0 (the
   values freed) when it does not load */
int PhysicsObjectStaticModel_Create(PhysicsObjectStaticModel *self, BasicScene *scene)
{
    char path[0x110];
    PhysicsObject *o;
    PhysicsObjectTempData *d;

    snprintf(path, 0x104, "%s.slt", self->data->file);
    o = (PhysicsObject *)Mem_New(0x1a0, kFile, 4515);
    if (o != NULL)
        o = PhysicsObject_ctor(o, 1);
    self->object = o;
    d = self->data;
    if (PhysicsObject_Create(self->object, d->base.pos, d->base.look, d->base.up, NULL, NULL,
                             path, scene->visSpaces[scene->zone],
                             scene->collSpaces[scene->zone]) == NULL) {
        Scene_Unhandled();
        VIRTUAL_CALL(&(self->object)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->object->base);
        self->object = NULL;
        PhysicsObjectTempData_dtor(self->data, 1);
        self->data = NULL;
        return 0;
    }
    d = self->data;
    VIRTUAL_CALL(self->object, base.vptr, PO_SLOT_SET_PHYSICS, void (*)(PhysicsObject *, float, float, float, float, float, float, float, float, float,
               float, float, float, float, float, float, float))(self->object, d->weight, d->inertiaScale, 0.0f, 0.0f,
                                         0.0f, 0.0f, 0.0f, d->friction, d->restitution, 0.0f,
                                         0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    self->object->body->centreOfMass = self->data->cg;
    self->object->springs->impulseSpin = self->data->angularImpulseScale;
    self->object->springs->frictionTorque = self->data->frictionTorqueScale;
    self->object->springs->pushLinear = self->data->unpenetrationScale;
    self->object->springs->pushAngular = self->data->unrotationScale;
    VIRTUAL_CALL(self->object, base.vptr, PO_SLOT_PLACE, void (*)(PhysicsObject *))(self->object);
    GameObject_AddChild(&scene->zoneModels[scene->zone]->base, &self->object->base, 2);
    ZonePhysics_Add(scene->physics, scene->zone, self->object);
    return 1;
}

/* 0x00207410 (8 B) vtable slot 3 */
void PhysicsObjectStaticModel_Slot3(PhysicsObjectStaticModel *self)
{
    (void)self;
}

/* 0x00207420 (60 B) */
SceneObjectList *StaticModels_ctor(SceneObjectList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = STATIC_MODELS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00207460 (240 B) vtable slot 0: the models (their own dtors) */
SceneObjectList *StaticModels_dtor(SceneObjectList *self, short flag)
{
    BasicStaticModel *m;
    s32 i;

    if (self != NULL) {
        self->base.vptr = STATIC_MODELS_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                m = (BasicStaticModel *)self->items[i];
                if (m != NULL) {
                    if (m != NULL)
                        VIRTUAL_CALL(m, vptr, STATICMODEL_SLOT_DTOR, void (*)(BasicStaticModel *, short))(
                            m, 1);
                    self->items[i] = NULL;
                }
            }
            Mem_FreeUntagged(self->items);
            self->items = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a zone's section for object i: "Model%d" (one-zone names), else
   "<zone>-Model%d" (inlined) */
static inline void Zone_ModelSection(char *buf, struct ZoneInfo *zone, s32 i)
{
    if (BIT_OF(zone->flags, 0, 2))
        snprintf(buf, 0x104, "Model%d", i + 1);
    else
        snprintf(buf, 0x104, "%s-Model%d", zone->name, i + 1);
}

/* 0x00207550 (456 B) vtable slot 27: the zone's models, each made by
   creation from its section's "StaticType" (the missing sections left
   unset, as the original) and its values read; the zone's physics
   objects counted. 0 without any */
int StaticModels_Load(SceneObjectList *self, ZonePhysics *physics, ParameterBlock *pb,
                      struct ZoneInfo *zone, SceneCreation *creation)
{
    char type[0x110], sec[0x10c];
    BasicStaticModel *m;
    s32 kind, phys, i;

    phys = 0;
    self->count = zone->modelCount;
    if (zone->modelCount == 0)
        return 0;
    self->items = (void **)Mem_Alloc(self->count << 2, kFile, 4621);
    for (i = 0; i < self->count; i++) {
        Zone_ModelSection(sec, zone, i);
        if (ParameterBlock_SelectSection(pb, sec)) {
            ParameterBlock_GetString(pb, "StaticType", "Standard", type, -1);
            kind = VCALL(creation, vptr, CREATION_SLOT_TYPE_OF,
                         s32 (*)(SceneCreation *, const char *))(creation, type);
            VCALL(creation, vptr, CREATION_SLOT_MAKE, void (*)(SceneCreation *, s32 *, void **))(
                creation, &kind, &self->items[i]);
            m = (BasicStaticModel *)self->items[i];
            VCALL(m, vptr, STATICMODEL_SLOT_READ, void (*)(BasicStaticModel *, ParameterBlock *))(
                m, pb);
            if (kind == STATIC_PHYSICS_OBJECT)
                phys++;
        }
    }
    if (phys > 0)
        ZonePhysics_Alloc(physics, zone->index, phys);
    return 1;
}

/* 0x00207720 (128 B) each model made */
int StaticModels_Create(SceneObjectList *self, BasicScene *scene)
{
    BasicStaticModel *m;
    s32 i;

    for (i = 0; i < self->count; i++) {
        m = (BasicStaticModel *)self->items[i];
        VCALL(m, vptr, STATICMODEL_SLOT_CREATE, int (*)(BasicStaticModel *, BasicScene *))(m, scene);
    }
    return 1;
}

/* 0x002077a0 (236 B) vtable slot 0: a model of the kind (a standard one
   for another, the kind set so) */
void StaticModelsCreation_Make(SceneCreation *self, s32 *type, BasicStaticModel **out)
{
    void *p;

    (void)self;
    if (*type == STATIC_STANDARD) {
        p = Mem_New(0x10, kFile, 4677);
        if (p != NULL)
            p = (__typeof__(p))&StandardStaticModel_ctor((StandardStaticModel *)p)->base;
        *out = (__typeof__(*out))p;
    } else if (*type == STATIC_PHYSICS_OBJECT) {
        p = Mem_New(0x10, kFile, 4681);
        if (p != NULL)
            p = (__typeof__(p))&PhysicsObjectStaticModel_ctor((PhysicsObjectStaticModel *)p)->base;
        *out = (__typeof__(*out))p;
    } else {
        p = Mem_New(0x10, kFile, 4685);
        if (p != NULL)
            p = (__typeof__(p))&StandardStaticModel_ctor((StandardStaticModel *)p)->base;
        *out = (__typeof__(*out))p;
        *type = STATIC_STANDARD;
    }
    (*out)->type = *type;
}

/* 0x00207890 (92 B) vtable slot 1 */
s32 StaticModelsCreation_TypeOf(SceneCreation *self, const char *name)
{
    (void)self;
    if (strcmp(name, "Standard") == 0)
        return STATIC_STANDARD;
    if (!(strcmp(name, "PhysicsObject")))
        return STATIC_PHYSICS_OBJECT;
    return 0;
}

/* 0x002078f0 (60 B) */
SceneObjectList *CollisionObjects_ctor(SceneObjectList *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = COLLISION_OBJECTS_VTABLE;
    self->count = 0;
    self->items = NULL;
    return self;
}

/* 0x00207930 (216 B) vtable slot 0 */
SceneObjectList *CollisionObjects_dtor(SceneObjectList *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = COLLISION_OBJECTS_VTABLE;
        if (self->items != NULL) {
            for (i = 0; i < self->count; i++) {
                if (self->items[i] != NULL) {
                    BasicCollisionObject_dtor((BasicCollisionObject *)self->items[i], 1);
                    self->items[i] = NULL;
                }
            }
            Mem_FreeUntagged(self->items);
            self->items = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00207a10 (476 B) vtable slot 27: the zone's collision objects
   ("[<zone>-]Object%d", or its models' sections), each made by creation
   and its values read. 0 without any */
int CollisionObjects_Load(SceneObjectList *self, ParameterBlock *pb, struct ZoneInfo *zone,
                          SceneCreation *creation)
{
    char type[0x110], sec[0x10c];
    BasicCollisionObject *o;
    s32 kind, i;

    self->count = zone->objectCount;
    if (zone->objectCount == 0)
        return 0;
    self->items = (void **)Mem_Alloc(self->count << 2, kFile, 4739);
    for (i = 0; i < self->count; i++) {
        if (zone->flags & ZONEF_OBJECT_NAMES) {
            if (BIT_OF(zone->flags, 0, 2))
                snprintf(sec, 0x104, "Object%d", i + 1);
            else
                snprintf(sec, 0x104, "%s-Object%d", zone->name, i + 1);
        } else
            Zone_ModelSection(sec, zone, i);
        if (ParameterBlock_SelectSection(pb, sec)) {
            ParameterBlock_GetString(pb, "StaticType", "Standard", type, -1);
            kind = VCALL(creation, vptr, CREATION_SLOT_TYPE_OF,
                         s32 (*)(SceneCreation *, const char *))(creation, type);
            VCALL(creation, vptr, CREATION_SLOT_MAKE, void (*)(SceneCreation *, s32 *, void **))(
                creation, &kind, &self->items[i]);
            o = (BasicCollisionObject *)self->items[i];
            VCALL(o, vptr, COLLOBJ_SLOT_READ, void (*)(BasicCollisionObject *, ParameterBlock *))(
                o, pb);
        }
    }
    return 1;
}

/* 0x00207bf0 (128 B) vtable slot 28: each collision object made */
int CollisionObjects_Create(SceneObjectList *self, BasicScene *scene)
{
    BasicCollisionObject *o;
    s32 i;

    for (i = 0; i < self->count; i++) {
        o = (BasicCollisionObject *)self->items[i];
        VCALL(o, vptr, COLLOBJ_SLOT_CREATE, int (*)(BasicCollisionObject *, BasicScene *))(o, scene);
    }
    return 1;
}

/* 0x00207c70 (104 B) vtable slot 0 */
void CollisionObjectsCreation_Make(SceneCreation *self, s32 *type, BasicCollisionObject **out)
{
    void *p = Mem_New(0x10, kFile, 4795);

    (void)self;
    if (p != NULL)
        p = (__typeof__(p))BasicCollisionObject_ctor((BasicCollisionObject *)p);
    *out = (__typeof__(*out))p;
    (*out)->type = *type;
}

/* 0x00207ce0 (92 B) vtable slot 1 */
s32 CollisionObjectsCreation_TypeOf(SceneCreation *self, const char *name)
{
    (void)self;
    if (strcmp(name, "Standard") == 0)
        return STATIC_STANDARD;
    if (!(strcmp(name, "PhysicsObject")))
        return STATIC_PHYSICS_OBJECT;
    return 0;
}

/* 0x00207d40 (24 B) */
ZonePhysics *ZonePhysics_ctor(ZonePhysics *self)
{
    self->objects = NULL;
    self->capacity = NULL;
    self->used = NULL;
    self->zoneCount = 0;
    return self;
}

/* 0x00207d60 (212 B) */
ZonePhysics *ZonePhysics_dtor(ZonePhysics *self, short flag)
{
    s32 i;

    if (self != NULL) {
        if (self->objects != NULL) {
            for (i = 0; i < self->zoneCount; i++)
                Mem_FreeUntagged(self->objects[i]);
            Mem_FreeUntagged(self->objects);
            self->objects = NULL;
        }
        if (self->capacity != NULL) {
            Mem_FreeUntagged(self->capacity);
            self->capacity = NULL;
        }
        if (self->used != NULL) {
            Mem_FreeUntagged(self->used);
            self->used = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00207e40 (216 B) zones' empty lists (once). 0 for none */
int ZonePhysics_Init(ZonePhysics *self, s32 zones)
{
    s32 i;

    if (zones < 1 || self->capacity != NULL)
        return 0;
    self->zoneCount = zones;
    self->capacity = (s32 *)Mem_Alloc(self->zoneCount << 2, kFile, 4851);
    self->used = (s32 *)Mem_Alloc(self->zoneCount << 2, kFile, 4852);
    self->objects = (struct PhysicsObject ***)Mem_Alloc(self->zoneCount << 2, kFile, 4853);
    for (i = 0; i < self->zoneCount; i++) {
        self->objects[i] = NULL;
        self->capacity[i] = 0;
        self->used[i] = 0;
    }
    return 1;
}

/* 0x00207f20 (388 B) zone's list of count (once), cleared */
int ZonePhysics_Alloc(ZonePhysics *self, s32 zone, s32 count)
{
    s32 i;

    if (count < 0 || self->objects[zone] != NULL)
        return 0;
    self->capacity[zone] = count;
    self->objects[zone] = (struct PhysicsObject **)Mem_Alloc(count << 2, kFile, 4868);
    for (i = 0; i < count; i++)
        self->objects[zone][i] = NULL;
    return 1;
}

/* 0x002080b0 (156 B) object added to zone's list. 0 when full */
int ZonePhysics_Add(ZonePhysics *self, s32 zone, struct PhysicsObject *object)
{
    s32 n;

    if (zone < 0 || zone >= self->zoneCount || (n = self->used[zone]) < 0 ||
        n >= self->capacity[zone])
        return 0;
    if (self->objects[zone] == NULL)
        return 0;
    self->objects[zone][n] = object;
    self->used[zone] = self->used[zone] + 1;
    return 1;
}

/* 0x00208150 (256 B) every physics object placed again, its body asleep */
void ZonePhysics_Reset(ZonePhysics *self)
{
    PhysicsObject *o;
    s32 z, i;

    if (self->objects == NULL)
        return;
    for (z = 0; z < self->zoneCount; z++) {
        if (self->objects[z] == NULL)
            continue;
        for (i = 0; i < self->capacity[z]; i++) {
            o = self->objects[z][i];
            if (o != NULL) {
                VIRTUAL_CALL(o, base.vptr, PO_SLOT_PLACE, void (*)(PhysicsObject *))(o);
                VIRTUAL_CALL(self->objects[z][i]->body, base.vptr, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(self->objects[z][i]->body, 0);
            }
        }
    }
    (void)s_axisX;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CollisionObjectsCreation_typeinfo[2] = { "CollisionObjectsCreation", 0 }; /* 0x0042a430 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042a448 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042a460 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042a470 */
static const void *CollisionObjects_typeinfo_bases[] = {     /* 0x0042a480 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObjects_typeinfo[2] = { "CollisionObjects", CollisionObjects_typeinfo_bases };    /* 0x0042a498 */
static const void *StaticModelsCreation_typeinfo[2] = { "StaticModelsCreation", 0 }; /* 0x0042a4b8 */
static const void *StaticModels_typeinfo_bases[] = {         /* 0x0042a4c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *StaticModels_typeinfo[2] = { "StaticModels", StaticModels_typeinfo_bases };        /* 0x0042a4d8 */
static const void *BasicStaticModel_typeinfo[2] = { "BasicStaticModel", 0 };    /* 0x0042a518 */
static const void *PhysicsObjectStaticModel_typeinfo_bases[] = { /* 0x0042a520 */
    (void *)BasicStaticModel_typeinfo, 0, 0, 0,
};
static const void *PhysicsObjectStaticModel_typeinfo[2] = { "PhysicsObjectStaticModel", PhysicsObjectStaticModel_typeinfo_bases }; /* 0x0042a530 */
static const void *BasicCollisionObject_typeinfo[2] = { "BasicCollisionObject", 0 }; /* 0x0042a558 */
static const void *StandardStaticModel_typeinfo_bases[] = {  /* 0x0042a578 */
    (void *)BasicStaticModel_typeinfo, 0, 0, 0,
};
static const void *StandardStaticModel_typeinfo[2] = { "StandardStaticModel", StandardStaticModel_typeinfo_bases }; /* 0x0042a588 */
static const void *StaticModelTempData_typeinfo[2] = { "StaticModelTempData", 0 }; /* 0x0042a5c8 */
static const void *CollisionObjectTempData_typeinfo_bases[] = { /* 0x0042a5d0 */
    (void *)StaticModelTempData_typeinfo, 0, 0, 0,
};
static const void *CollisionObjectTempData_typeinfo[2] = { "CollisionObjectTempData", CollisionObjectTempData_typeinfo_bases }; /* 0x0042a5e0 */
static const void *PhysicsObjectTempData_typeinfo_bases[] = { /* 0x0042a608 */
    (void *)StaticModelTempData_typeinfo, 0, 0, 0,
};
static const void *PhysicsObjectTempData_typeinfo[2] = { "PhysicsObjectTempData", PhysicsObjectTempData_typeinfo_bases }; /* 0x0042a618 */
static const void *StandardStaticTempData_typeinfo_bases[] = { /* 0x0042a638 */
    (void *)StaticModelTempData_typeinfo, 0, 0, 0,
};
static const void *StandardStaticTempData_typeinfo[2] = { "StandardStaticTempData", StandardStaticTempData_typeinfo_bases }; /* 0x0042a648 */
static const void *InstanceMasterTempData_typeinfo[2] = { "InstanceMasterTempData", 0 }; /* 0x0042a668 */
static const void *DriveOnSounds_typeinfo_bases[] = {        /* 0x0042a680 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *DriveOnSounds_typeinfo[2] = { "DriveOnSounds", DriveOnSounds_typeinfo_bases };       /* 0x0042a698 */
static const void *CollisionSounds_typeinfo_bases[] = {      /* 0x0042a6b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CollisionSounds_typeinfo[2] = { "CollisionSounds", CollisionSounds_typeinfo_bases };     /* 0x0042a6c8 */
static const void *SoultreeSounds_typeinfo_bases[] = {       /* 0x0042a6e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeSounds_typeinfo[2] = { "SoultreeSounds", SoultreeSounds_typeinfo_bases };      /* 0x0042a6f8 */
static const void *ContinuousAnimObjectSounds_typeinfo_bases[] = { /* 0x0042a720 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ContinuousAnimObjectSounds_typeinfo[2] = { "ContinuousAnimObjectSounds", ContinuousAnimObjectSounds_typeinfo_bases }; /* 0x0042a738 */
static const void *AmbientSounds_typeinfo_bases[] = {        /* 0x0042a750 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *AmbientSounds_typeinfo[2] = { "AmbientSounds", AmbientSounds_typeinfo_bases };       /* 0x0042a768 */
static const void *BasicSound_typeinfo[2] = { "BasicSound", 0 };          /* 0x0042a790 */
void *BasicSound_vtable[4] = {                /* 0x00456ca0 pure */
    (void *)BasicSound_typeinfo, 0, 0, 0 };
static const void *AmbientSound_typeinfo_bases[] = {         /* 0x0042a798 */
    (void *)BasicSound_typeinfo, 0, 0, 0,
};
static const void *AmbientSound_typeinfo[2] = { "AmbientSound", AmbientSound_typeinfo_bases };        /* 0x0042a7a8 */
static const void *ContinuousAnimObjectSound_typeinfo_bases[] = { /* 0x0042a7d0 */
    (void *)BasicSound_typeinfo, 0, 0, 0,
};
static const void *ContinuousAnimObjectSound_typeinfo[2] = { "ContinuousAnimObjectSound", ContinuousAnimObjectSound_typeinfo_bases }; /* 0x0042a7e0 */
static const void *TriggeredAnimObjectSound_typeinfo[2] = { "TriggeredAnimObjectSound", 0 }; /* 0x0042a810 */
static const void *SoultreeSound_typeinfo_bases[] = {        /* 0x0042a828 */
    (void *)BasicSound_typeinfo, 0, 0, 0,
};
static const void *SoultreeSound_typeinfo[2] = { "SoultreeSound", SoultreeSound_typeinfo_bases };       /* 0x0042a838 */
static const void *BasicSoundTempData_typeinfo[2] = { "BasicSoundTempData", 0 };  /* 0x0042a878 */
static const void *AmbientSoundTempData_typeinfo_bases[] = { /* 0x0042a880 */
    (void *)BasicSoundTempData_typeinfo, 0, 0, 0,
};
static const void *AmbientSoundTempData_typeinfo[2] = { "AmbientSoundTempData", AmbientSoundTempData_typeinfo_bases }; /* 0x0042a890 */
static const void *SoultreeSoundTempData_typeinfo_bases[] = { /* 0x0042a8b8 */
    (void *)BasicSoundTempData_typeinfo, 0, 0, 0,
};
static const void *SoultreeSoundTempData_typeinfo[2] = { "SoultreeSoundTempData", SoultreeSoundTempData_typeinfo_bases }; /* 0x0042a8c8 */
static const void *ContinuousSoundTempData_typeinfo_bases[] = { /* 0x0042a8e8 */
    (void *)BasicSoundTempData_typeinfo, 0, 0, 0,
};
static const void *ContinuousSoundTempData_typeinfo[2] = { "ContinuousSoundTempData", ContinuousSoundTempData_typeinfo_bases }; /* 0x0042a8f8 */
static const void *DriveOnSoundTempData_typeinfo_bases[] = { /* 0x0042a918 */
    (void *)BasicSoundTempData_typeinfo, 0, 0, 0,
};
static const void *DriveOnSoundTempData_typeinfo[2] = { "DriveOnSoundTempData", DriveOnSoundTempData_typeinfo_bases }; /* 0x0042a928 */
static const void *FogInfo_typeinfo[2] = { "FogInfo", 0 };             /* 0x0042a938 */
static const void *Lights_typeinfo_bases[] = {               /* 0x0042a940 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Lights_typeinfo[2] = { "Lights", Lights_typeinfo_bases };              /* 0x0042a958 */
static const void *Light_typeinfo[2] = { "Light", 0 };               /* 0x0042a968 */
static const void *LightTempData_typeinfo[2] = { "LightTempData", 0 };       /* 0x0042a980 */
static const void *EnvironmentInfo_typeinfo[2] = { "EnvironmentInfo", 0 };     /* 0x0042a9a0 */
static const void *TerrainZone_typeinfo[2] = { "TerrainZone", 0 };         /* 0x0042a9a8 */
static const void *TerrainZoneInfo_typeinfo[2] = { "TerrainZoneInfo", 0 };     /* 0x0042a9c0 */
static const void *PortalInfo_typeinfo[2] = { "PortalInfo", 0 };          /* 0x0042a9d8 */
static const void *ZoneInfo_typeinfo[2] = { "ZoneInfo", 0 };            /* 0x0042a9f0 */
static const void *PlayerStart_typeinfo[2] = { "PlayerStart", 0 };         /* 0x0042aa08 */
static const void *BasicScene_typeinfo_bases[] = {           /* 0x0042aa20 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *BasicScene_typeinfo[2] = { "BasicScene", BasicScene_typeinfo_bases };          /* 0x0042aa38 */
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
void *CollisionObjectsCreation_vtable[] = {   /* 0x004567f0 */
    (void *)CollisionObjectsCreation_typeinfo, 0, (void *)CollisionObjectsCreation_Make,
    (void *)CollisionObjectsCreation_TypeOf,
};
void *CollisionObjects_vtable[] = {           /* 0x00456800 */
    (void *)CollisionObjects_typeinfo, 0, (void *)CollisionObjects_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)CollisionObjects_Load, (void *)CollisionObjects_Create,
};
void *StaticModelsCreation_vtable[] = {       /* 0x00456880 */
    (void *)StaticModelsCreation_typeinfo, 0, (void *)StaticModelsCreation_Make,
    (void *)StaticModelsCreation_TypeOf,
};
void *StaticModels_vtable[] = {               /* 0x00456890 */
    (void *)StaticModels_typeinfo, 0, (void *)StaticModels_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)StaticModels_Load,
};
void *PhysicsObjectStaticModel_vtable[] = {   /* 0x00456910 */
    (void *)PhysicsObjectStaticModel_typeinfo, 0, (void *)PhysicsObjectStaticModel_dtor,
    (void *)PhysicsObjectStaticModel_Read, (void *)PhysicsObjectStaticModel_Create,
    (void *)PhysicsObjectStaticModel_Slot3,
};
void *BasicCollisionObject_vtable[] = {       /* 0x00456930 */
    (void *)BasicCollisionObject_typeinfo, 0, (void *)BasicCollisionObject_Read,
    (void *)BasicCollisionObject_Create,
};
void *StandardStaticModel_vtable[] = {        /* 0x00456940 */
    (void *)StandardStaticModel_typeinfo, 0, (void *)StandardStaticModel_dtor,
    (void *)StandardStaticModel_Read, (void *)StandardStaticModel_Create,
};
void *BasicStaticModel_vtable[] = {           /* 0x00456960 */
    (void *)BasicStaticModel_typeinfo, 0, (void *)BasicStaticModel_dtor,
};
void *CollisionObjectTempData_vtable[] = {    /* 0x00456980 */
    (void *)CollisionObjectTempData_typeinfo, 0, (void *)StaticModelTempData_Read,
    (void *)CollisionObjectTempData_Read,
};
void *PhysicsObjectTempData_vtable[] = {      /* 0x00456990 */
    (void *)PhysicsObjectTempData_typeinfo, 0, (void *)StaticModelTempData_Read,
    (void *)PhysicsObjectTempData_Read,
};
void *StandardStaticTempData_vtable[] = {     /* 0x004569a0 */
    (void *)StandardStaticTempData_typeinfo, 0, (void *)StandardStaticTempData_Read,
};
void *StaticModelTempData_vtable[] = {        /* 0x004569b0 */
    (void *)StaticModelTempData_typeinfo, 0, (void *)StaticModelTempData_Read,
};
void *InstanceMasterTempData_vtable[] = {     /* 0x004569c0 */
    (void *)InstanceMasterTempData_typeinfo, 0, (void *)InstanceMasterTempData_Read,
};
void *DriveOnSounds_vtable[] = {              /* 0x004569d0 */
    (void *)DriveOnSounds_typeinfo, 0, (void *)DriveOnSounds_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)DriveOnSounds_Load, (void *)DriveOnSounds_Create,
    (void *)DriveOnSounds_Free,
};
void *CollisionSounds_vtable[] = {            /* 0x00456a50 */
    (void *)CollisionSounds_typeinfo, 0, (void *)CollisionSounds_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)CollisionSounds_Load, (void *)CollisionSounds_Create,
    (void *)CollisionSounds_Free,
};
void *SoultreeSounds_vtable[] = {             /* 0x00456ad0 */
    (void *)SoultreeSounds_typeinfo, 0, (void *)SoultreeSounds_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)SoultreeSounds_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)SoultreeSounds_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SoultreeSounds_Load, (void *)SoultreeSounds_Create,
};
void *ContinuousAnimObjectSounds_vtable[] = { /* 0x00456b50 */
    (void *)ContinuousAnimObjectSounds_typeinfo, 0, (void *)ContinuousAnimObjectSounds_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)ContinuousAnimObjectSounds_Load,
    (void *)ContinuousAnimObjectSounds_Create,
};
void *AmbientSounds_vtable[] = {              /* 0x00456bd0 */
    (void *)AmbientSounds_typeinfo, 0, (void *)AmbientSounds_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)AmbientSounds_Load, (void *)AmbientSounds_Create,
};
void *AmbientSound_vtable[] = {               /* 0x00456c50 */
    (void *)AmbientSound_typeinfo, 0, (void *)AmbientSound_Read,
};
void *ContinuousAnimObjectSound_vtable[] = {  /* 0x00456c60 */
    (void *)ContinuousAnimObjectSound_typeinfo, 0, (void *)ContinuousAnimObjectSound_Read,
    (void *)ContinuousAnimObjectSound_Create, (void *)ContinuousAnimObjectSound_CreateAnimated,
};
void *TriggeredAnimObjectSound_vtable[] = {   /* 0x00456c78 */
    (void *)TriggeredAnimObjectSound_typeinfo, 0, (void *)TriggeredAnimObjectSound_Play,
};
void *SoultreeSound_vtable[] = {              /* 0x00456c90 */
    (void *)SoultreeSound_typeinfo, 0, (void *)SoultreeSound_Read, (void *)SoultreeSound_Create,
};
void *AmbientSoundTempData_vtable[] = {       /* 0x00456cb0 */
    (void *)AmbientSoundTempData_typeinfo, 0, (void *)AmbientSoundTempData_Read,
};
void *SoultreeSoundTempData_vtable[] = {      /* 0x00456cc0 */
    (void *)SoultreeSoundTempData_typeinfo, 0, (void *)SoultreeSoundTempData_Read,
};
void *ContinuousSoundTempData_vtable[] = {    /* 0x00456cd0 */
    (void *)ContinuousSoundTempData_typeinfo, 0, (void *)ContinuousSoundTempData_Read,
};
void *DriveOnSoundTempData_vtable[] = {       /* 0x00456ce0 */
    (void *)DriveOnSoundTempData_typeinfo, 0, (void *)DriveOnSoundTempData_Read,
};
void *BasicSoundTempData_vtable[] = {         /* 0x00456cf0 */
    (void *)BasicSoundTempData_typeinfo, 0, (void *)BasicSoundTempData_Read,
};
void *FogInfo_vtable[] = {                    /* 0x00456d00 */
    (void *)FogInfo_typeinfo, 0, (void *)FogInfo_Read,
};
void *Lights_vtable[] = {                     /* 0x00456d10 */
    (void *)Lights_typeinfo, 0, (void *)Lights_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)Lights_SetZones, (void *)Lights_Load,
};
void *Light_vtable[] = {                      /* 0x00456d90 */
    (void *)Light_typeinfo, 0, (void *)Light_Read, (void *)Light_Create,
};
void *LightTempData_vtable[] = {              /* 0x00456da0 */
    (void *)LightTempData_typeinfo, 0, (void *)LightTempData_Read,
};
void *EnvironmentInfo_vtable[] = {            /* 0x00456db0 */
    (void *)EnvironmentInfo_typeinfo, 0, (void *)EnvironmentInfo_Read,
};
void *TerrainZone_vtable[] = {                /* 0x00456dc0 */
    (void *)TerrainZone_typeinfo, 0, (void *)TerrainZone_Read,
};
void *TerrainZoneInfo_vtable[] = {            /* 0x00456dd0 */
    (void *)TerrainZoneInfo_typeinfo, 0, (void *)TerrainZoneInfo_Read,
};
void *PortalInfo_vtable[] = {                 /* 0x00456de0 */
    (void *)PortalInfo_typeinfo, 0, (void *)PortalInfo_Read,
};
void *ZoneInfo_vtable[] = {                   /* 0x00456df0 */
    (void *)ZoneInfo_typeinfo, 0, (void *)ZoneInfo_Read,
};
void *PlayerStart_vtable[] = {                /* 0x00456e00 */
    (void *)PlayerStart_typeinfo, 0, (void *)PlayerStart_Read,
};
void *BasicScene_vtable[] = {                 /* 0x00456e10 */
    (void *)BasicScene_typeinfo, 0, (void *)BasicScene_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)BasicScene_Self,
    (void *)GameObject_TickInactive, (void *)BasicScene_Tick, (void *)GameObject_Slot13,
    (void *)BasicScene_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)BasicScene_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)BasicScene_Restart, (void *)BasicScene_Clear,
    (void *)BasicScene_Open, (void *)BasicScene_LoadInfo, (void *)BasicScene_LoadInstanceMasters,
    (void *)BasicScene_LoadZoneModels, (void *)BasicScene_LoadZoneColliders,
    (void *)BasicScene_LoadTerrainZones, (void *)BasicScene_LoadDynamicModels,
    (void *)BasicScene_CreatePhysicsModels, (void *)BasicScene_Close, (void *)BasicScene_OpenToy,
    (void *)BasicScene_LoadToy, (void *)BasicScene_LoadTriggers, (void *)BasicScene_LoadPhysicsObjects,
    (void *)BasicScene_LoadStaticModelParams, (void *)BasicScene_ReadTriggers, (void *)BasicScene_LoadCameras,
    (void *)BasicScene_LoadTerrainZoneCollision, (void *)BasicScene_LoadSunFlares,
    (void *)BasicScene_LoadParticleEmitters, (void *)BasicScene_LoadCords,
    (void *)BasicScene_LoadCameraFacing, (void *)BasicScene_LoadExtra, (void *)BasicScene_CreateTriggers,
    (void *)BasicScene_BindTriggers, (void *)BasicScene_IgnorePlayer, (void *)BasicScene_IgnoreAI,
    (void *)BasicScene_PairTrigger, (void *)BasicScene_CloseToy, (void *)BasicScene_OpenSounds,
    (void *)BasicScene_LoadSounds, (void *)BasicScene_LoadSoundLists, (void *)BasicScene_LoadSoundMaterials,
    (void *)BasicScene_LoadToyMaterials, (void *)BasicScene_CloseSounds, (void *)BasicScene_LoadStart,
    (void *)BasicScene_CreateSpaces, (void *)BasicScene_CreateEnvironmentNode,
    (void *)BasicScene_CreateStaticSpaces, (void *)BasicScene_CreateDynamicSpaces,
    (void *)BasicScene_CreateLights, (void *)BasicScene_CreateFog, (void *)BasicScene_CreateParticles,
    (void *)BasicScene_CreateInstanceMasters, (void *)BasicScene_CreateZoneModels,
    (void *)BasicScene_CreateAnimations, (void *)BasicScene_CreateParticleEmitters,
    (void *)BasicScene_CreateCords, (void *)BasicScene_CreateColliders, (void *)BasicScene_CreateTerrain,
    (void *)BasicScene_CreateWater, (void *)BasicScene_CreateWaterDisplacement,
    (void *)BasicScene_CreateEcoSystem, (void *)BasicScene_CreateSkyCubes, (void *)BasicScene_CreateShadows,
    (void *)BasicScene_CreateCameraFacing, (void *)BasicScene_LinkTriggers,
    (void *)BasicScene_CreatePhysicsObjects, (void *)BasicScene_PlacePhysicsObjects,
    (void *)BasicScene_CreateAmbientSounds, (void *)BasicScene_CreateSoultreeSounds,
    (void *)BasicScene_CreateCollisionSounds, (void *)BasicScene_FreeCollisionSounds,
    (void *)BasicScene_CreateDriveOnSounds, (void *)BasicScene_FreeDriveOnSounds, (void *)BasicScene_Slot93,
    (void *)BasicScene_Slot94, (void *)BasicScene_ReapplyMaterials, (void *)BasicScene_FindModel,
    (void *)BasicScene_FindToyModel,
};

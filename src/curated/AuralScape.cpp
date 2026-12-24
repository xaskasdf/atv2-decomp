/* AuralScape.cpp - curated reconstruction of TU "AuralScape.cpp"
 * (0x172e70-0x1748df, asserts at 0x420710): the sound world (vtable
 * 0x453310). It owns the audio system, up to four listeners and the sound
 * emitters, places each emitter's voice for its nearest listener, and
 * creates the emitter kinds the game asks for by name. The TU ends with
 * MW's copy of ContainerList<SoundEmitter *>; PSXTextureMapManager.cpp
 * follows at 0x1748e0.
 *
 * The readable modules split it: AuralScape.c holds 0x172e70-0x173cc0,
 * ContainerList_h.c the rest. Checked against the disassembly; the VU0
 * vector code is written as plain float math.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/sound_emitters.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a310 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a320 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x0048a330 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x0048a340 (not used) */
static V4 s_unusedVecs[4];                          /* 0x0048a350 (not used; __construct_array) */
#ifndef CURATED_STRRCHR
#define CURATED_STRRCHR
#ifdef __MWERKS__
/* strrchr: inlined everywhere in the binary (a header inline): the end
   found, then back to the first character or c */
extern "C" inline char *strrchr(const char *s, int c)
{
    char *p = (char *)s;
    char *b = p;

    while (*p++ != '\0')
        ;
    do {
        p--;
    } while (p != b && *p != c);
    return (*p == c) ? p : 0;
}
#else
extern "C" char *strrchr(const char *s, int c);
#endif
#endif

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern void *Mem_Alloc(u32 size, const char *file, int line);                   /* FUN_00103ee0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern "C" u32   strlen(const char *s);                                             /* FUN_0036fb98 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */
extern "C" int   stricmp(const char *a, const char *b);                             /* FUN_0036f6b0 */
extern float fabsf(float x);                                                    /* abs.s */
extern float sqrtf(float x);                                                    /* sqrt.s */

/* atan2 as acos(x / |(x, y)|), negated for y < 0 */
extern float FastAtan2(float y, float x);                                       /* FUN_001ab880 */

extern PSXSoundInterface *PSXSoundInterface_ctor(PSXSoundInterface *self);      /* 0x0014da00 */

/* ContainerList<SoundEmitter *>, emitted at the end of this TU */
ContainerList *ContainerList_Emitter_ctor(ContainerList *self);                 /* 0x00174540 */
int  ContainerList_Emitter_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x00174570 */
int  ContainerList_Emitter_Add(ContainerList *self, SoundEmitter *item);        /* 0x001745f0 */
int  ContainerList_Emitter_AddUnique(ContainerList *self, SoundEmitter *item);  /* 0x00174670 */
int  ContainerList_Emitter_Remove(ContainerList *self, SoundEmitter *item);     /* 0x00174740 */
SoundEmitter *ContainerList_Emitter_Get(ContainerList *self, s32 i);            /* 0x001747c0 */
void ContainerList_Emitter_Sort(ContainerList *self,
                                int (*compare)(const void *, const void *));    /* 0x001747e0 */
void ContainerList_Emitter_Clear(ContainerList *self);                          /* 0x00174800 */
int  ContainerList_Emitter_Grow(ContainerList *self, s32 capacity);             /* 0x00174840 */

static const char kFile[] = "AuralScape.cpp";
static const char kListFile[] = "ContainerList.h";

#define IFACE_CALL(a, slot, T)  VIRTUAL_CALL((a), base.vptr, (slot), T)
#define SE_CALL(e, slot, T)     VIRTUAL_CALL((e), base.vptr, (slot), T)

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* ============================================================== 3D mixing */

/* 0x00172e70 (632 B) the mix of one sound for a listener. volume: 100
   inside minDistance, falling linearly to 0 at maxDistance (and -2500
   until computed). angle: the heading of listenerFront minus the heading
   of offset, in degrees 0-359. doppler: the velocity difference
   (emitter - listener, y dropped) along the normalised listenerFront -
   offset. Returns 0 at or beyond maxDistance. */
int Sound3D_Compute(float distance, float minDistance, float maxDistance,
                    const Vec4 *listenerFront, const Vec4 *offset,
                    const Vec4 *listenerVelocity, const Vec4 *emitterVelocity,
                    s32 *volume, s64 *angle, s32 *doppler)
{
    Vec4 lvel, evel;

    VEC4_COPY_CTOR2(&lvel, listenerVelocity, &evel, emitterVelocity);
    Vec4  dir, rel;
    float inv;
    s32   falloff, offsetHeading, heading, a;

    *volume = -2500;
    *angle = 0;
    *doppler = 0;
    if (!(distance < maxDistance)) {
        *volume = 0;
        return 0;
    }
    if (distance <= minDistance) {
        *volume = 100;
    } else {
        FTOI_STORE_S(falloff, 100.0f * ((distance - minDistance) / (maxDistance - minDistance)));
        *volume = 100 - falloff;
    }
    offsetHeading = 0;
    heading = 0;
    FTOI_STORE_S(heading, 57.29578f * FastAtan2(listenerFront->z, listenerFront->x) + 0.5f);
    FTOI_STORE_S(offsetHeading, 57.29578f * FastAtan2(offset->z, offset->x) + 0.5f);
    a = heading - offsetHeading;
    if (a < 0)
        a += 360;
    *angle = a;

    {
        Vec4 t_;
        VEC4_SET(&t_, listenerFront->x - offset->x, listenerFront->y - offset->y, listenerFront->z - offset->z, 1.0f);
        dir = t_;
    }
    VU0_Normalize(&dir, &dir);
    {
        Vec4 t_;
        VEC4_SET(&t_, evel.x - lvel.x, evel.y - lvel.y, evel.z - lvel.z, 1.0f);
        rel = t_;
    }
    rel.y = 0.0f;
    FTOI_STORE(*doppler, VU0_DOT3(&dir, &rel) + 0.5f);
    return 1;
}

/* 0x001730f0 (44 B, missing from the catalog) qsort order for the mix's
   voice dropping: the farthest emitter first */
int AuralScape_CompareDistance(const void *a, const void *b)
{
    SoundEmitter *p = *(SoundEmitter **)a, *q = *(SoundEmitter **)b;

    if (p->nearestDistance > q->nearestDistance)
        return -1;
    return 1;
}

/* ============================================================== AuralScape */

/* 0x00173120 (272 B) AuralScape::AuralScape: enabled, no audio system yet */
AuralScape *AuralScape_ctor(AuralScape *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = AuralScape_vtable;
    ContainerList_Emitter_ctor(&self->tickers);
    ContainerList_Emitter_ctor(&self->emitters);
    ContainerList_Emitter_ctor(&self->audible);
    ContainerList_Emitter_ctor(&self->playing);
    self->extraVoices = 0;
    self->driverVoices = 0;
    self->voicesInUse = 0;
    self->field_5c = 0;
    self->listenerCount = 0;
    self->field_50 = 0;
    self->field_30 = 0;
    self->listeners[0] = NULL;
    self->listeners[1] = NULL;
    self->listeners[2] = NULL;
    self->listeners[3] = NULL;
    self->field_b8 = -1;
    BIT_OF(self->flags, 0, 0) = 1;
    self->audioReady = 0;
    self->enabled = 1;
    self->listenersPlaced = 0;
    ContainerList_Emitter_Init(&self->tickers, 1, 0x10);
    return self;
}

/* delete p (virtual dtor), inlined */
static inline void SoundInterface_Delete(PSXSoundInterface *p)
{
    if (p != NULL)
        IFACE_CALL(p, IFACE_SLOT_DTOR, void (*)(PSXSoundInterface *, short))(p, 1);
}

/* 0x00173230 (280 B) AuralScape::~AuralScape (vtable slot 0): deletes the
   listeners and the audio system; the emitters are tree children */
AuralScape *AuralScape_dtor(AuralScape *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = AuralScape_vtable;
        for (i = 0; i < 4; i++) {
            if (self->listeners[i] != NULL)
                SoundListener_dtor(self->listeners[i], 1);  /* delete */
        }
        if (self->audio != NULL)                            /* delete audio (virtual) */
            SoundInterface_Delete(self->audio);
        if (&self->playing != NULL)              /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->playing.items);
        if (&self->audible != NULL)
            Mem_FreeUntagged(self->audible.items);
        if (&self->emitters != NULL)
            Mem_FreeUntagged(self->emitters.items);
        if (&self->tickers != NULL)
            Mem_FreeUntagged(self->tickers.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00173350 (300 B) creates and starts the audio system (capacity and arg
   go to its Init). The voice budget is extraVoices plus the driver's
   voices. On a failure after the audio system exists, the AuralScape
   releases itself; NULL then. */
AuralScape *AuralScape_Init(AuralScape *self, s32 extraVoices, s32 capacity, s32 arg)
{
    void *mem;

    if (GameObject_Self(&self->base) == NULL)
        return NULL;
    mem = Mem_New(0x9980, kFile, 244);                      /* PSXSoundInterface with its driver */
    if (mem != NULL)
        mem = (__typeof__(mem))PSXSoundInterface_ctor((PSXSoundInterface *)mem);
    self->audio = (__typeof__(self->audio))mem;
    if (self->audio == NULL)
        return NULL;
    if (IFACE_CALL(self->audio, IFACE_SLOT_INIT, int (*)(PSXSoundInterface *, s32, s32))(
            self->audio, capacity, arg) != 0)
        return NULL;
    self->extraVoices = extraVoices;
    self->driverVoices =
        IFACE_CALL(self->audio, IFACE_SLOT_VOICE_COUNT, s32 (*)(PSXSoundInterface *))(self->audio);
    if (ContainerList_Emitter_Init(&self->emitters, 8, 0x10) &&
        ContainerList_Emitter_Init(&self->audible, 8, 0x10) &&
        ContainerList_Emitter_Init(&self->playing, 8, 0x10))
        return self;
    BASEOBJECT_RELEASE(&self->base);
    return NULL;
}

/* 0x00173480 (196 B) creates listener index with the given Doppler and
   rolloff factors */
int AuralScape_AddListener(AuralScape *self, s32 index, float doppler, float rolloff)
{
    void *mem;

    mem = Mem_New(sizeof(SoundListener), kFile, 317);
    if (mem != NULL)
        mem = (__typeof__(mem))SoundListener_ctor((SoundListener *)mem);
    self->listeners[index] = (__typeof__(self->listeners[index]))mem;
    if (self->listeners[index] == NULL ||
        !SoundListener_Init(self->listeners[index], self, doppler, rolloff)) {
        SoundListener_dtor(self->listeners[index], 1);     /* delete */
        self->listeners[index] = NULL;
        return 0;
    }
    self->listenerCount++;
    self->listenersPlaced = 0;
    return 1;
}

/* 0x00173550 (112 B) */
int AuralScape_RemoveListener(AuralScape *self, s32 index)
{
    SoundListener *l = self->listeners[index];

    if (l != NULL) {
        SoundListener_dtor(l, 1);                           /* delete */
        self->listeners[index] = NULL;
        self->listenerCount--;
        self->listenersPlaced = 0;
        self->field_50--;
        return 1;
    }
    return 0;
}

/* 0x001735c0 (176 B) moves listener index; NULL arguments are left as
   they are (the orientation needs both vectors). Each position counts
   towards the next mix. */
void AuralScape_SetListener(AuralScape *self, s32 index, const Vec4 *pos, const Vec4 *front,
                            const Vec4 *top, const Vec4 *vel)
{
    if (self->listeners[index] == NULL)
        return;
    if (pos != NULL) {
        SoundListener_SetPosition(self->listeners[index], pos);
        self->listenersPlaced++;
    }
    if (front != NULL && top != NULL)
        SoundListener_SetOrientation(self->listeners[index], front, top);
    if (vel != NULL)
        SoundListener_SetVelocity(self->listeners[index], vel);
}

/* 0x00173670 (92 B) */
void AuralScape_StopAll(AuralScape *self)
{
    SoundEmitter *e;
    s32           i;

    for (i = 0; i < self->emitters.count; i++) {
        e = ContainerList_Emitter_Get(&self->emitters, i);
        SE_CALL(e, SE_SLOT_STOP, int (*)(SoundEmitter *))(e);
    }
}

/* 0x001736d0 (8 B) */
void AuralScape_Disable(AuralScape *self)
{
    self->enabled = 0;
}

/* 0x001736e0 (12 B) */
void AuralScape_Enable(AuralScape *self)
{
    self->enabled = 1;
}

/* 0x001736f0 (616 B) once every listener has been placed: mixes each
   emitter for its nearest listener, commits the listeners, starts the
   audible enabled emitters that are not playing (muted, so the start does
   not jump the volume), stops the inaudible ones (unless SNDEMIT_KEEP), and
   when more voices are in use than the budget allows drops the voice of
   the farthest emitter that is not playing. The exit test of that loop
   ends it after the first voice. */
void AuralScape_Mix(AuralScape *self)
{
    s32           i, freeVoices, volume, zero;
    SoundEmitter *e;
    Vec4          unused0, unused1;                         /* never read */

    zero = 0;
    Vec4_Default(&unused0);
    Vec4_Default(&unused1);
    if (self->listenersPlaced < self->listenerCount)
        return;
    for (i = 0; i < self->emitters.count; i++) {
        e = ContainerList_Emitter_Get(&self->emitters, i);
        SoundEmitter_Update3D(e, self->listenerCount, self->listeners);
    }
    for (i = 0; i < self->listenerCount; i++)
        SoundListener_Commit(self->listeners[i]);
    ContainerList_Emitter_Clear(&self->audible);
    ContainerList_Emitter_Clear(&self->playing);
    for (i = 0; i < self->emitters.count; i++) {
        e = ContainerList_Emitter_Get(&self->emitters, i);
        if (e->enabled == 0)
            continue;
        if (BIT_OF(e->state, 0, 1)) {
            ContainerList_Emitter_Add(&self->audible, e);
            if (SE_CALL(e, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(e)) {
                ContainerList_Emitter_Add(&self->playing, e);
            } else {
                volume = SoundEmitter_GetVolume(e);
                SoundEmitter_SetVolume(e, 0);
                if (SE_CALL(e, SE_SLOT_PLAY, int (*)(SoundEmitter *))(e))
                    ContainerList_Emitter_Add(&self->playing, e);
                SoundEmitter_SetVolume(e, volume);
            }
        } else if (SE_CALL(e, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(e) &&
                   !(e->emitterFlags & SNDEMIT_KEEP)) {
            SE_CALL(e, SE_SLOT_STOP, int (*)(SoundEmitter *))(e);
        }
    }
    freeVoices = self->extraVoices + self->driverVoices - self->voicesInUse;
    if (zero > freeVoices) {
        ContainerList_Emitter_Sort(&self->emitters, AuralScape_CompareDistance);
        for (i = 0; i < self->emitters.count; i++) {
            e = ContainerList_Emitter_Get(&self->emitters, i);
            if (!SE_CALL(e, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(e)) {
                freeVoices++;
                SoundEmitter_ReleaseVoice(e);
                self->voicesInUse--;
                if (zero >= freeVoices)
                    return;
            }
        }
    }
}

/* 0x00173960 (228 B) vtable slot 12: updates the audio system; until it
   reports ready only the children tick. Then mixes (when enabled) and
   ticks the registered emitters. */
int AuralScape_Tick(AuralScape *self, float dt)
{
    SoundEmitter *e;
    s32           i;

    IFACE_CALL(self->audio, IFACE_SLOT_UPDATE, void (*)(PSXSoundInterface *, float))(self->audio,
                                                                                     dt);
    if (self->audioReady == 0) {
        if (IFACE_CALL(self->audio, IFACE_SLOT_POLL, s32 (*)(PSXSoundInterface *))(self->audio))
            return GameObject_Tick(&self->base, dt);
        self->audioReady = 1;
    }
    if (self->enabled != 0)
        AuralScape_Mix(self);
    for (i = 0; i < self->tickers.count; i++) {
        e = ContainerList_Emitter_Get(&self->tickers, i);
        SE_CALL(e, GO_SLOT_TICK, int (*)(SoundEmitter *, float))(e, dt);
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x00173a50 (8 B, missing from the catalog) vtable slot 23 */
int AuralScape_KeyDown(AuralScape *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x00173a60 (104 B) unregisters e, takes it out of the tree and releases
   it */
int AuralScape_DestroyEmitter(AuralScape *self, SoundEmitter *e)
{
    if (e == NULL)
        return 0;
    ContainerList_Emitter_Remove(&self->tickers, e);
    ContainerList_Emitter_Remove(&self->emitters, e);
    GameObject_Unlink(&e->base);
    BASEOBJECT_RELEASE(&e->base);
    return 1;
}

/* 0x00173ad0 (72 B) */
int AuralScape_DestroyAllEmitters(AuralScape *self)
{
    while (self->emitters.count != 0)
        AuralScape_DestroyEmitter(self, ContainerList_Emitter_Get(&self->emitters, 0));
    return 1;
}

/* 0x00173b20 (416 B) a SoultreeSoundEmitter following node nodeName of
   model; with soundName it loads that sound (looping with SNDEMIT_LOOP).
   It joins the emitters and the tree (ticked). */
SoultreeSoundEmitter *AuralScape_CreateSoultreeEmitter(AuralScape *self, const char *nodeName,
                                                       SoultreeNode *model, void *group,
                                                       const char *soundName,
                                                       const SoundEmitterParams *params,
                                                       const Vec4 *position, const Vec4 *velocity,
                                                       int active, s16 id, u32 flags, int force04,
                                                       int state08, float cullDistance,
                                                       float playChance)
{
    SoultreeSoundEmitter *e;
    void                 *mem;

    e = (__typeof__(e))Mem_New(sizeof(SoultreeSoundEmitter), kFile, 932);
    if (e != NULL)
        e = (__typeof__(e))SoultreeSoundEmitter_ctor((SoultreeSoundEmitter *)e, self, group, id, active);
    if (e == NULL)
        return NULL;
    if (SoultreeSoundEmitter_Setup(e, nodeName, model, params, position, velocity, flags, force04,
                                   state08, cullDistance, playChance) == NULL) {
        if (e != NULL)                                      /* delete e (virtual) */
            VIRTUAL_CALL(e, base.base.vptr, 8, void (*)(SoultreeSoundEmitter *, short))(e, 1);
        return NULL;
    }
    if (soundName != NULL) {
        if (flags & SNDEMIT_LOOP)
            SoundEmitter_Load(&e->base, soundName, 1);
        else
            SoundEmitter_Load(&e->base, soundName, 0);
    }
    ContainerList_Emitter_Add(&self->emitters, &e->base);
    GameObject_AddChild(&self->base, &e->base.base, GOEVENT_TICK);
    return e;
}

/* 0x00173cc0 (432 B) a KeyFramedAnimSoundEmitter for anim, read from
   audio\<name>; otherwise as CreateSoultreeEmitter */
KeyFramedAnimSoundEmitter *AuralScape_CreateKeyFramedEmitter(
    AuralScape *self, const char *name, KeyFrameAnimRef *anim, const char *nodeName,
    SoultreeNode *model, void *group, const char *soundName, const SoundEmitterParams *params,
    const Vec4 *position, const Vec4 *velocity, int active, s16 id, u32 flags, int force04,
    int state08, float cullDistance, float playChance)
{
    KeyFramedAnimSoundEmitter *e;
    void                      *mem;

    e = (__typeof__(e))Mem_New(sizeof(KeyFramedAnimSoundEmitter), kFile, 1014);
    if (e != NULL)
        e = (__typeof__(e))KeyFramedAnimSoundEmitter_ctor((KeyFramedAnimSoundEmitter *)e, self, group, id, active);
    if (e == NULL)
        return NULL;
    if (KeyFramedAnimSoundEmitter_Create(e, name, anim, nodeName, model, params, position,
                                         velocity, flags, force04, state08, cullDistance,
                                         playChance) == NULL) {
        if (e != NULL)                                      /* delete e (virtual) */
            VIRTUAL_CALL(e, base.base.base.vptr, 8, void (*)(KeyFramedAnimSoundEmitter *, short))(e, 1);
        return NULL;
    }
    if (soundName != NULL) {
        if (flags & SNDEMIT_LOOP)
            SoundEmitter_Load(&e->base.base, soundName, 1);
        else
            SoundEmitter_Load(&e->base.base, soundName, 0);
    }
    ContainerList_Emitter_Add(&self->emitters, &e->base.base);
    GameObject_AddChild(&self->base, &e->base.base.base, GOEVENT_TICK);
    return e;
}

/* 0x00173e70 (232 B) a MaterialSoundEmitter (id 5) at its own position:
   heard everywhere (maxDistance 1e9), SNDEMIT_02. It is not registered or
   put in the tree. */
MaterialSoundEmitter *AuralScape_CreateMaterialEmitter(AuralScape *self, void *group)
{
    MaterialSoundEmitter *e;
    SoundEmitterParams    params;
    void                 *mem;

    mem = Mem_New(sizeof(MaterialSoundEmitter), kFile, 1077);
    e = (MaterialSoundEmitter *)mem;
    if (e)
        e = MaterialSoundEmitter_ctor(e, self, group, 5, 1);
    if (e == NULL)
        return NULL;
    params.field_0 = 360;
    params.field_4 = 360;
    params.field_8 = 0;
    params.minDistance = 0.0f;
    params.maxDistance = 1.0e9f;
    params.field_18 = 0;
    params.field_1c = 0.3048f;
    params.field_20 = 1.0f;
    params.field_24 = 1.0f;
    MaterialSoundEmitter_Setup(e, &params, &e->base.position, &e->base.velocity, SNDEMIT_02, 0, 0,
                               20.0f, 100.0f);
    return e;
}

/* 0x00173f60 (84 B) registers e for mixing; tick: the AuralScape also
   ticks it (once) */
int AuralScape_AddEmitter(AuralScape *self, SoundEmitter *e, int tick)
{
    if (e == NULL)
        return 0;
    if (tick)
        ContainerList_Emitter_AddUnique(&self->tickers, e);
    return ContainerList_Emitter_Add(&self->emitters, e);
}

/* 0x00173fc0 (76 B) */
int AuralScape_RemoveEmitter(AuralScape *self, SoundEmitter *e)
{
    if (e == NULL)
        return 0;
    ContainerList_Emitter_Remove(&self->tickers, e);
    return ContainerList_Emitter_Remove(&self->emitters, e);
}

/* copies src (at most 0x103 characters) and cuts it at its last '.'
   (inlined three times in FindEmitter) */
static inline void CopyBaseName(char *dst, const char *src)
{
    s32   n;
    char *p;

    n = strlen(src);
    n = (0x103 < n) ? 0x103 : n;
    strncpy(dst, src, n);
    dst[n] = '\0';
    p = dst;
    p = strrchr(dst, '.');
    if (p != NULL)
        memset(p, 0, strlen(p));
}

/* 0x00174010 (732 B) the first emitter whose file name, or whose voice's
   file name, matches name; extensions and case are ignored */
SoundEmitter *AuralScape_FindEmitter(AuralScape *self, const char *name)
{
    char          wanted[0x110];
    char          other[0x110];
    s32           i;
    SoundEmitter *e;
    PSXSound     *v;

    CopyBaseName(wanted, name);
    for (i = 0; i < self->emitters.count; i++) {
        e = ContainerList_Emitter_Get(&self->emitters, i);
        if (e == NULL)
            continue;
        CopyBaseName(other, e->name);
        if (stricmp(wanted, other) == 0)
            return e;
        v = e->voice;
        if (v != NULL)
            CopyBaseName(other, v->name);
        if (stricmp(wanted, other) == 0)
            return e;
    }
    return NULL;
}

/* 0x001742f0 (588 B) mixes voice (may be NULL) at pos for the nearest
   listener and applies the mix; returns Sound3D_Compute's result, 0
   without listeners */
int AuralScape_Play3D(AuralScape *self, PSXSound *voice, const Vec4 *pos, const Vec4 *vel,
                      float minDistance, float maxDistance)
{
    Vec4  nearestPos, lpos, front, top, offset, lvel;
    s32   i, best, volume, doppler;
    s64   angle;
    float dx, dy, dz, d, bestDistance;
    int   result;

    Vec4_Default(&nearestPos);
    Vec4_Default(&lpos);
    Vec4_Default(&front);
    Vec4_Default(&top);
    Vec4_Default(&offset);
    Vec4_Default(&lvel);
    if (!(self->listenerCount <= 0)) {
        best = 0;
        bestDistance = 3.4028235e38f;                           /* FLT_MAX */
        for (i = 0; i < self->listenerCount; i++) {
            SoundListener_GetPosition(self->listeners[i], &lpos);
            dz = FABSF(lpos.z - pos->z);
            {
                float zz = dz * dz;
                float xx;

                dx = FABSF(lpos.x - pos->x);
                xx = dx * dx;
                dy = FABSF(lpos.y - pos->y);
                d = SQRTF(zz + (xx + dy * dy));
            }
            if (d < bestDistance) {
                nearestPos = lpos;
                bestDistance = d;
                best = i;
            }
        }
        SoundListener_GetOrientation(self->listeners[best], &front, &top);
        SoundListener_GetVelocity(self->listeners[best], &lvel);
        {
            Vec4 t_;
            VEC4_SET(&t_, pos->x - nearestPos.x, pos->y - nearestPos.y, pos->z - nearestPos.z, 1.0f);
            offset = t_;
        }
        result = Sound3D_Compute(bestDistance, minDistance, maxDistance, &front, &offset, &lvel, vel,
                                 &volume, &angle, &doppler);
        if (voice != NULL) {
            s32 a = (s32)angle;
            s32 v = volume;

            VIRTUAL_CALL(voice, vptr, SOUND_SLOT_APPLY_3D, int (*)(PSXSound *, s32, s32, const Vec4 *, s32))(
                voice, v, a, &nearestPos, doppler);
        }
        return result;
    }
    return 0;
}

/* ==================================== ContainerList<SoundEmitter *> copy */

/* 0x00174540 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Emitter_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00174570 (124 B) allocates capacity slots */
int ContainerList_Emitter_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x001745f0 (124 B) appends, growing by growBy */
int ContainerList_Emitter_Add(ContainerList *self, SoundEmitter *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_Emitter_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00174670 (196 B) appends unless already present */
int ContainerList_Emitter_AddUnique(ContainerList *self, SoundEmitter *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity ||
        ContainerList_Emitter_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00174740 (124 B) removes item; the last item takes its slot */
int ContainerList_Emitter_Remove(ContainerList *self, SoundEmitter *item)
{
    s32 i;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item) {
            self->items[i] = self->items[self->count - 1];
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* 0x001747c0 (20 B) */
SoundEmitter *ContainerList_Emitter_Get(ContainerList *self, s32 i)
{
    return (SoundEmitter *)self->items[i];
}

/* 0x001747e0 (20 B) */
void ContainerList_Emitter_Sort(ContainerList *self, int (*compare)(const void *, const void *))
{
    qsort(self->items, self->count, 4, compare);
}

/* 0x00174800 (56 B) empties (the items are not freed) */
void ContainerList_Emitter_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x00174840 (152 B) reallocates to capacity slots */
int ContainerList_Emitter_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420740 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420758 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420768 */
static const void *AuralScape_typeinfo_bases[] = {           /* 0x00420770 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *AuralScape_typeinfo[2] = { "AuralScape", AuralScape_typeinfo_bases };          /* 0x00420788 */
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
void *AuralScape_vtable[] = {                 /* 0x00453310 */
    (void *)AuralScape_typeinfo, 0, (void *)AuralScape_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)AuralScape_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)AuralScape_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

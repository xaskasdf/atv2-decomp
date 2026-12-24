/* QuadzillaAudio.cpp - curated reconstruction of TU "QuadzillaAudio.cpp"
 * (0x2c9b00-0x2ce36f, its name at 0x439070): the game's sounds
 * (curated/quadzilla_audio.h) - the sound-name sets an event reads (the
 * riders' voices, the engines, the impacts), the voice helpers, and the
 * emitters: the quad's engine (its idle, accelerations by speed, decel,
 * power, sputter, rev and reset sounds chained one after another), the
 * crowd (boos, cheers, gasps, the win, the stomping), the rider's voice
 * and body impacts, and the quad's collisions (each side's surface
 * sounds, landings, splashes, quad-to-quad hits, wreck tumbles). Two of
 * ContainerList<PSXSound *>'s methods close the TU.
 * QuadzillaInGameMenus.cpp ends before it; PSXShadowCaster.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_audio.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/rainbow_ps2_snd.h"    /* RainbowPS2Snd_GetVoiceTime */
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/wrecker.h"            /* Wrecker */
#include "curated/scene.h"              /* SCENE_SLOT_CREATE_*_SOUNDS */
#include "curated/parameter_block.h"
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf */
#include "curated/vu0.h"
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern ContainerList *ContainerList_String_ctor(ContainerList *self);          /* 0x002184b0 */
extern int   ContainerList_String_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002184e0 */
extern char *ContainerList_String_Get(ContainerList *self, s32 i);             /* 0x002185e0 */
extern s32   ContainerList_String_Remove(ContainerList *self, s32 i);          /* 0x002ac550 */
extern ContainerList *ContainerList_Sound_ctor(ContainerList *self);           /* 0x001519e0 */
extern int   ContainerList_Sound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x00151a10 */
extern int   ContainerList_Sound_Add(ContainerList *self, PSXSound *item);      /* 0x00151a90 */
extern PSXSound *ContainerList_Sound_Get(ContainerList *self, s32 i);           /* 0x00151b90 */
extern PSXSound *PSXSound_ctor(PSXSound *self, PSXSoundInterface *audio, PSXSoundGroup *group,
                               int active);                                     /* 0x0014dfd0 */
extern int   PSXSound_ResetMix(PSXSound *self);                                 /* 0x0014ebb0 */
extern PSXSound *SoundEmitter_GetVoice(SoundEmitter *self);                     /* 0x001c15b0 */
extern int   SoundEmitter_SetVoice(SoundEmitter *self, PSXSound *voice, int stop); /* 0x001c15c0 */
extern VehicleEmitter *VehicleEmitter_ctor(VehicleEmitter *self, AuralScape *scape, void *group,
                                           s16 id, int active);                 /* 0x001c4580 */
extern VehicleEmitter *VehicleEmitter_dtor(VehicleEmitter *self, short flag);   /* 0x001c45e0 */
extern SoundEmitter *SoundEmitter_SetupInline(SoundEmitter *self, const SoundEmitterParams *params,
                                              const Vec4 *position, const Vec4 *velocity,
                                              u32 flags, int force04, int state08,
                                              float cullDistance, float playChance); /* 0x001c4660 */

static const char kFile[] = "QuadzillaAudio.cpp";

#define QES_VTABLE              (QuadzillaEngineSoundEmitter_vtable)
#define QCR_VTABLE              (QuadzillaCrowdReactionSoundEmitter_vtable)
#define QRS_VTABLE              (QuadzillaRiderSoundEmitter_vtable)
#define QRI_VTABLE              (QuadzillaRiderImpactSoundEmitter_vtable)
#define QCS_VTABLE              (QuadzillaCollisionSoundEmitter_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define VOICE_CALL(v, slot, T)  VIRTUAL_CALL((v), vptr, (slot), T)
#define SOUND_SLOT_DTOR         0x08    /* 0 (short flag) */
#define SOUND_SLOT_LOAD         0x18    /* 4 (name, flags, mode, params, unused) */
#define SOUND_SLOT_APPLY_MIX    0x2c    /* 9 (s32) */
#define SOUND_SLOT_PAUSE        0x50    /* 18 (int) */
/* a MaterialSoundEmitter's (SoundEmitters.cpp) */
#define MSE_SLOT_PLAY_IMPACT    0xa0    /* 38 (s32 n, const Vec4 *pos, s32 volume) */
#define MSE_SLOT_PLAY_LOOP      0xb0    /* 42 (s32 n, const Vec4 *pos, s32 speed, s32 volume,
                                           s32 set) */
#define MSE_SLOT_STOP_LOOPS     0xc4    /* 47 */
#define MSE_SLOT_STOP_IMPACTS   0xcc    /* 49 */
#define MSE_CALL(e, slot, T)    VIRTUAL_CALL((e), base.base.vptr, (slot), T)
#define SE_CALL(e, slot, T)     VIRTUAL_CALL(((SoundEmitter *)(e)), base.vptr, (slot), T)
#define FT_S_TO_MPH             0.68182f
#define MPH_TO_FT_S             1.46666f
#define RANDF()                 ((float)rand() * 4.656613e-10f)

/* the rider's (QuadzillaRider, not yet curated) */
#define RIDER_QUAD(r)           (*(struct QuadzillaVehicle **)((u8 *)(r) + 0x238))
#define RIDER_WRECKER(r)        (*(Wrecker **)((u8 *)(r) + 0x24c))
#define RIDER_MALE(r)           (*(s32 *)((u8 *)(r) + 0x268))
#define RIDER_NEAR(r)           (*(s32 *)((u8 *)(r) + 0x26c))   /* a player's: heard closer */
#define RIDER_POS(r)            ((Vec4 *)((u8 *)(r) + 0x290))
#define RIDER_VEL(r)            ((Vec4 *)((u8 *)(r) + 0x2b0))

/* the vector header (static initializer 0x0044fef0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9120 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9130 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9140 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a9150 (not used) */

/* ~ContainerList (inlined): the items array */
static inline void ContainerList_Dtor(ContainerList *l)
{
    if (l != NULL)
        Mem_FreeUntagged(l->items);
}

/* a voice that ends on its own plays once; a looping one loops */
static inline void Emitter_SetOnce(SoundEmitter *self)
{
    BIT_OF(self->state, 0, 0) = 1;                  /* SNDSTATE_TRIGGERED */
    self->emitterFlags |= SNDEMIT_ONCE;
}

/* 0x002c9b00 (160 B) a random index of count other than *last (kept) */
s32 QuadzillaAudio_PickRandom(s32 count, s32 *last)
{
    s32 i;

    if (count > 1) {
        i = FTOI((float)count * ((float)rand() * 4.656613e-10f));
    if (i == *last)
        i = (i + 1) % count;
    *last = i;
    return i;
    }
    *last = 0;
        return 0;
}

/* 0x002c9ba0 (168 B) a voice in group for each of names */
void QuadzillaAudio_CreateSounds(ContainerList *names, ContainerList *sounds, void *group,
                                 u32 flags)
{
    s32 i;

    for (i = 0; i < names->count; i++)
        ContainerList_Sound_Add(sounds, PSXAudio_CreateSound(GAME()->base.base.sound->audio, group,
                                                             ContainerList_String_Get(names, i),
                                                             flags, 1, NULL, 0));
}

/* 0x002c9c50 (108 B) every voice of sounds destroyed in group */
void QuadzillaAudio_DestroySounds(ContainerList *sounds, PSXSoundGroup *group)
{
    PSXSound *s;

    while (sounds->count != 0) {
        s = ContainerList_Sound_Get(sounds, 0);
        ContainerList_Sound_RemoveAt(sounds, 0);
        PSXSoundGroup_DestroySound(group, s);
    }
}

/* 0x002c9cc0 (248 B) *out a voice of name in group, loaded with flags, at
   full volume. 0 (and *out NULL) when it can't be loaded */
int QuadzillaAudio_LoopSound(void **out, const char *name, s32 flags, PSXSoundGroup *group)
{
    PSXSound *s;
    void *p;

    p = Mem_New(0x1d0, kFile, 72);
    if (p != NULL)
        p = (__typeof__(p))PSXSound_ctor((PSXSound *)p, GAME()->base.base.sound->audio, group, 1);
    *out = (__typeof__(*out))p;
    s = (PSXSound *)*out;
    if (!VOICE_CALL(s, SOUND_SLOT_LOAD, int (*)(PSXSound *, const char *, s32, s32, void *, s32))(
            s, name, flags, 3, NULL, 0)) {
        s = (PSXSound *)*out;
        if (s != NULL) {
            if (s != NULL)
                VOICE_CALL(s, SOUND_SLOT_DTOR, void (*)(PSXSound *, short))(s, 1);
            *out = NULL;
        }
        return 0;
    }
    s = (PSXSound *)*out;
    VOICE_CALL(s, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(s, 100);
    return 1;
}

/* 0x002c9dc0 (104 B) every name freed */
void QuadzillaAudio_FreeNames(ContainerList *names)
{
    char *s;

    while (names->count != 0) {
        s = ContainerList_String_Get(names, 0);
        ContainerList_String_Remove(names, 0);
        Mem_Free(s, kFile, 93);
    }
}

/* 0x002c9e30 (436 B) */
RiderSounds *RiderSounds_ctor(RiderSounds *volatile self)
{
    ContainerList_String_ctor(&self->femaleBang);
    ContainerList_String_ctor(&self->femaleSmallWreck);
    ContainerList_String_ctor(&self->femaleMedWreck);
    ContainerList_String_ctor(&self->femaleHardWreck);
    ContainerList_String_ctor(&self->femaleJostle);
    ContainerList_String_ctor(&self->femaleFall);
    ContainerList_String_ctor(&self->maleBang);
    ContainerList_String_ctor(&self->maleSmallWreck);
    ContainerList_String_ctor(&self->maleMedWreck);
    ContainerList_String_ctor(&self->maleHardWreck);
    ContainerList_String_ctor(&self->maleJostle);
    ContainerList_String_ctor(&self->maleFall);
    ContainerList_String_ctor(&self->bodyImpact);
    ContainerList_String_Init(&self->femaleBang, 1, 0x10);
    ContainerList_String_Init(&self->femaleSmallWreck, 1, 0x10);
    ContainerList_String_Init(&self->femaleMedWreck, 1, 0x10);
    ContainerList_String_Init(&self->femaleHardWreck, 1, 0x10);
    ContainerList_String_Init(&self->femaleJostle, 1, 0x10);
    ContainerList_String_Init(&self->femaleFall, 1, 0x10);
    ContainerList_String_Init(&self->maleBang, 1, 0x10);
    ContainerList_String_Init(&self->maleSmallWreck, 1, 0x10);
    ContainerList_String_Init(&self->maleMedWreck, 1, 0x10);
    ContainerList_String_Init(&self->maleHardWreck, 1, 0x10);
    ContainerList_String_Init(&self->maleJostle, 1, 0x10);
    ContainerList_String_Init(&self->maleFall, 1, 0x10);
    ContainerList_String_Init(&self->bodyImpact, 1, 0x10);
    return self;
}

/* 0x002c9ff0 (504 B) the names freed */
RiderSounds *RiderSounds_dtor(RiderSounds *self, short flag)
{
    char *s;

    if (self != NULL) {
        QuadzillaAudio_FreeNames(&self->femaleBang);
        QuadzillaAudio_FreeNames(&self->femaleSmallWreck);
        QuadzillaAudio_FreeNames(&self->femaleMedWreck);
        QuadzillaAudio_FreeNames(&self->femaleHardWreck);
        QuadzillaAudio_FreeNames(&self->femaleJostle);
        QuadzillaAudio_FreeNames(&self->femaleFall);
        QuadzillaAudio_FreeNames(&self->maleBang);
        QuadzillaAudio_FreeNames(&self->maleSmallWreck);
        QuadzillaAudio_FreeNames(&self->maleMedWreck);
        QuadzillaAudio_FreeNames(&self->maleHardWreck);
        QuadzillaAudio_FreeNames(&self->maleJostle);
        QuadzillaAudio_FreeNames(&self->maleFall);
        while (self->bodyImpact.count != 0) {
            s = ContainerList_String_Get(&self->bodyImpact, 0);
            ContainerList_String_Remove(&self->bodyImpact, 0);
            Mem_Free(s, kFile, 136);
        }
        ContainerList_Dtor(&self->bodyImpact);
        ContainerList_Dtor(&self->maleFall);
        ContainerList_Dtor(&self->maleJostle);
        ContainerList_Dtor(&self->maleHardWreck);
        ContainerList_Dtor(&self->maleMedWreck);
        ContainerList_Dtor(&self->maleSmallWreck);
        ContainerList_Dtor(&self->maleBang);
        ContainerList_Dtor(&self->femaleFall);
        ContainerList_Dtor(&self->femaleJostle);
        ContainerList_Dtor(&self->femaleHardWreck);
        ContainerList_Dtor(&self->femaleMedWreck);
        ContainerList_Dtor(&self->femaleSmallWreck);
        ContainerList_Dtor(&self->femaleBang);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ca1f0 (396 B) the lists and the default parameters */
EngineSoundSet *EngineSoundSet_ctor(EngineSoundSet *volatile self)
{
    ContainerList_String_ctor(&self->idle);
    ContainerList_String_ctor(&self->lowAccel);
    ContainerList_String_ctor(&self->midAccel);
    ContainerList_String_ctor(&self->highAccel);
    ContainerList_String_ctor(&self->decel);
    ContainerList_String_ctor(&self->power);
    ContainerList_String_ctor(&self->sputter);
    ContainerList_String_ctor(&self->rev);
    ContainerList_String_ctor(&self->reset);
    ContainerList_String_Init(&self->idle, 1, 0x10);
    ContainerList_String_Init(&self->lowAccel, 1, 0x10);
    ContainerList_String_Init(&self->midAccel, 1, 0x10);
    ContainerList_String_Init(&self->highAccel, 1, 0x10);
    ContainerList_String_Init(&self->decel, 1, 0x10);
    ContainerList_String_Init(&self->power, 1, 0x10);
    ContainerList_String_Init(&self->sputter, 1, 0x10);
    ContainerList_String_Init(&self->rev, 1, 0x10);
    ContainerList_String_Init(&self->reset, 1, 0x10);
    self->lowTorqueSpeed = 15.0f;
    self->midTorqueSpeed = 30.0f;
    self->airborneTimeToDecel = 0.5f;
    self->minAttenuationDistance = 70.0f;
    self->maxAttenuationDistance = 100.0f;
    self->dopplerFactor = 1.0f;
    self->overlapTime = 0.15f;
    return self;
}

/* 0x002ca380 (324 B) the names freed */
EngineSoundSet *EngineSoundSet_dtor(EngineSoundSet *self, short flag)
{
    if (self != NULL) {
        QuadzillaAudio_FreeNames(&self->idle);
        QuadzillaAudio_FreeNames(&self->lowAccel);
        QuadzillaAudio_FreeNames(&self->midAccel);
        QuadzillaAudio_FreeNames(&self->highAccel);
        QuadzillaAudio_FreeNames(&self->decel);
        QuadzillaAudio_FreeNames(&self->power);
        QuadzillaAudio_FreeNames(&self->sputter);
        QuadzillaAudio_FreeNames(&self->rev);
        QuadzillaAudio_FreeNames(&self->reset);
        ContainerList_Dtor(&self->reset);
        ContainerList_Dtor(&self->rev);
        ContainerList_Dtor(&self->sputter);
        ContainerList_Dtor(&self->power);
        ContainerList_Dtor(&self->decel);
        ContainerList_Dtor(&self->highAccel);
        ContainerList_Dtor(&self->midAccel);
        ContainerList_Dtor(&self->lowAccel);
        ContainerList_Dtor(&self->idle);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ca4d0 (84 B) */
ImpactSounds *ImpactSounds_ctor(ImpactSounds *volatile self)
{
    ContainerList_String_ctor(&self->quadToQuad);
    ContainerList_String_ctor(&self->wreck);
    ContainerList_String_Init(&self->quadToQuad, 1, 0x10);
    ContainerList_String_Init(&self->wreck, 1, 0x10);
    return self;
}

/* 0x002ca530 (128 B) the names freed */
ImpactSounds *ImpactSounds_dtor(ImpactSounds *self, short flag)
{
    if (self != NULL) {
        QuadzillaAudio_FreeNames(&self->quadToQuad);
        QuadzillaAudio_FreeNames(&self->wreck);
        if (&self->wreck != NULL)
            Mem_FreeUntagged(self->wreck.items);
        if (&self->quadToQuad != NULL)
            Mem_FreeUntagged(self->quadToQuad.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ================================================== the engine's sounds */

/* 0x002ca5b0 (540 B) no quad yet; idle */
QuadzillaEngineSoundEmitter *QuadzillaEngineSoundEmitter_ctor(
    QuadzillaEngineSoundEmitter *volatile self, AuralScape *scape, PSXSoundGroup *group, s16 id, int active)
{
    VehicleEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.base.vptr = QES_VTABLE;
    ContainerList_Sound_ctor(&self->idle);
    ContainerList_Sound_ctor(&self->lowAccel);
    ContainerList_Sound_ctor(&self->midAccel);
    ContainerList_Sound_ctor(&self->highAccel);
    ContainerList_Sound_ctor(&self->decel);
    ContainerList_Sound_ctor(&self->power);
    ContainerList_Sound_ctor(&self->sputter);
    ContainerList_Sound_ctor(&self->rev);
    ContainerList_Sound_ctor(&self->reset);
    self->state = QES_NONE;
    self->next = QES_NONE;
    ContainerList_Sound_Init(&self->idle, 1, 0x10);
    ContainerList_Sound_Init(&self->lowAccel, 1, 0x10);
    ContainerList_Sound_Init(&self->midAccel, 1, 0x10);
    ContainerList_Sound_Init(&self->highAccel, 1, 0x10);
    ContainerList_Sound_Init(&self->decel, 1, 0x10);
    ContainerList_Sound_Init(&self->power, 1, 0x10);
    ContainerList_Sound_Init(&self->sputter, 1, 0x10);
    ContainerList_Sound_Init(&self->rev, 1, 0x10);
    ContainerList_Sound_Init(&self->reset, 1, 0x10);
    self->isPlayer = 0;
    self->letOff = 0.25f;
    self->changed = 0;
    self->wasOnGround = 1;
    self->throttleOn = 0;
    self->quad = NULL;
    self->throttle = NULL;
    self->onGround = NULL;
    self->lowTorqueSpeed = 15.0f;
    self->midTorqueSpeed = 30.0f;
    self->airborneTimeToDecel = 1.0f;
    self->airTime = 0.0f;
    self->paused = 0;
    self->lastLow = -1;
    self->lastMid = -1;
    self->lastHigh = -1;
    self->lastPower = -1;
    self->lastSputter = -1;
    self->overlapTime = 0.15f;
    return self;
}

/* 0x002ca7d0 (284 B) vtable slot 0: the voices destroyed */
QuadzillaEngineSoundEmitter *QuadzillaEngineSoundEmitter_dtor(QuadzillaEngineSoundEmitter *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = QES_VTABLE;
        QuadzillaEngineSoundEmitter_FreeSounds(self);
        ContainerList_Dtor(&self->reset);
        ContainerList_Dtor(&self->rev);
        ContainerList_Dtor(&self->sputter);
        ContainerList_Dtor(&self->power);
        ContainerList_Dtor(&self->decel);
        ContainerList_Dtor(&self->highAccel);
        ContainerList_Dtor(&self->midAccel);
        ContainerList_Dtor(&self->lowAccel);
        ContainerList_Dtor(&self->idle);
        VehicleEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ca8f0 (260 B) quad's engine with set's sounds (hockey's heard from
   3000 to 4000 ft); a player's (VEHF_08) decel waits a moment. The
   emitter (its Setup's answer) */
QuadzillaEngineSoundEmitter *QuadzillaEngineSoundEmitter_Init(QuadzillaEngineSoundEmitter *self,
                                                              QuadzillaVehicle *quad,
                                                              EngineSoundSet *set, u32 flags)
{
    SoundEmitterParams params;                  /* only the distances set (as the original) */

    self->quad = quad;
    self->throttle = &self->quad->base.base.engine->throttle;
    self->onGround = &self->quad->onGround;
    if (GAME()->settings->eventType == EVENT_HOCKEY) {
        params.minDistance = 3000.0f;
        params.maxDistance = 4000.0f;
    } else {
        params.minDistance = set->minAttenuationDistance;
        params.maxDistance = set->maxAttenuationDistance;
    }
    self->lowTorqueSpeed = set->lowTorqueSpeed * MPH_TO_FT_S;
    self->midTorqueSpeed = set->midTorqueSpeed * MPH_TO_FT_S;
    self->airborneTimeToDecel = set->airborneTimeToDecel;
    self->overlapTime = set->overlapTime;
    if (flags & VEHF_08)
        self->isPlayer = 1;
    QuadzillaEngineSoundEmitter_Load(self, set);
    return (QuadzillaEngineSoundEmitter *)SoundEmitter_SetupInline(
        &self->base.base, &params, &s_origin, &s_origin, 2, 0, 0, params.maxDistance, 100.0f);
}

/* 0x002caa00 (192 B) vtable slot 18: the playing voice paused or resumed
   (once). Whether it changed */
int QuadzillaEngineSoundEmitter_Pause(QuadzillaEngineSoundEmitter *self, int pause)
{
    PSXSound *v = SoundEmitter_GetVoice(&self->base.base);

    if (v != NULL && VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v)) {
        if (pause) {
            if (!self->paused) {
                VOICE_CALL(v, SOUND_SLOT_PAUSE, int (*)(PSXSound *, int))(v, 1);
                self->paused = 1;
                return 1;
            }
        } else {
            if (self->paused) {
                VOICE_CALL(v, SOUND_SLOT_PAUSE, int (*)(PSXSound *, int))(v, 0);
                self->paused = 0;
                return 1;
            }
        }
    }
    return 0;
}

/* 0x002caac0 (108 B) vtable slot 12: unpaused, the sounds switched (or the
   next chained), the voice at the quad; then the object's */
int QuadzillaEngineSoundEmitter_Tick(QuadzillaEngineSoundEmitter *self, float dt)
{
    if (self->paused == 0) {
        self->changed = 0;
        QuadzillaEngineSoundEmitter_Update(self, dt);
        if (self->changed == 0)
            QuadzillaEngineSoundEmitter_Continue(self, dt);
        QuadzillaEngineSoundEmitter_SetMotion(self);
    }
    return GameObject_Tick(&self->base.base.base, dt);
}

/* 0x002cab30 (52 B) the voice at the quad, moving with its body. 1 */
int QuadzillaEngineSoundEmitter_SetMotion(QuadzillaEngineSoundEmitter *self)
{
    SE_CALL(self, SE_SLOT_SET_MOTION, int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(
        &self->base.base, &self->quad->pos, &self->quad->base.base.body->velocity);
    return 1;
}

/* 0x002cab70 (104 B) heard: the reset sound, then idle; else straight to
   idle */
void QuadzillaEngineSoundEmitter_Reset(QuadzillaEngineSoundEmitter *self)
{
    if (BIT_OF(self->base.base.state, 0, 1)) {
        self->state = QES_RESET;
        QuadzillaEngineSoundEmitter_Switch(self, ContainerList_Sound_Get(&self->reset, 0), 0);
        self->next = QES_IDLE;
    } else {
        QuadzillaEngineSoundEmitter_Idle(self);
    }
}

/* 0x002cabe0 (32 B) Reset. 1 */
int QuadzillaEngineSoundEmitter_Restart(QuadzillaEngineSoundEmitter *self)
{
    QuadzillaEngineSoundEmitter_Reset(self);
    return 1;
}

/* a sound list emptied, each sound destroyed (FreeSounds: per list) */
#define ENGINE_DRAIN(l) \
    while (self->l.count != 0) { \
        s = ContainerList_Sound_Get(&self->l, 0); \
        ContainerList_Sound_RemoveAt(&self->l, 0); \
        PSXSoundGroup_DestroySound((PSXSoundGroup *)self->base.base.group, s); \
    }

/* 0x002cac00 (548 B) every list's voices destroyed. 1 */
int QuadzillaEngineSoundEmitter_FreeSounds(QuadzillaEngineSoundEmitter *self)
{
    PSXSound *s;

    ENGINE_DRAIN(idle);
    ENGINE_DRAIN(lowAccel);
    ENGINE_DRAIN(midAccel);
    ENGINE_DRAIN(highAccel);
    ENGINE_DRAIN(decel);
    ENGINE_DRAIN(power);
    ENGINE_DRAIN(sputter);
    ENGINE_DRAIN(rev);
    ENGINE_DRAIN(reset);
    return 1;
}

/* the voices of names into sounds (inlined) */
static inline PSXSound *Engine_Create(QuadzillaEngineSoundEmitter *self, ContainerList *names,
                               ContainerList *sounds, u32 flags, PSXSound *last)
{
    PSXSound *s = last;
    s32 i;

    for (i = 0; i < names->count; i++) {
        s = PSXAudio_CreateSound(self->base.base.scape->audio, self->base.base.group,
                                 ContainerList_String_Get(names, i), flags, 1, NULL, 0);
        if (s != NULL)
            ContainerList_Sound_Add(sounds, s);
    }
    return s;
}

/* 0x002cae30 (948 B) set's voices (the idle looping); the emitter's voice
   the last made */
void QuadzillaEngineSoundEmitter_Load(QuadzillaEngineSoundEmitter *self, EngineSoundSet *set)
{
    PSXSound *s = NULL;

    s = Engine_Create(self, &set->reset, &self->reset, 1, s);
    s = Engine_Create(self, &set->lowAccel, &self->lowAccel, 1, s);
    s = Engine_Create(self, &set->midAccel, &self->midAccel, 1, s);
    s = Engine_Create(self, &set->highAccel, &self->highAccel, 1, s);
    s = Engine_Create(self, &set->decel, &self->decel, 1, s);
    s = Engine_Create(self, &set->rev, &self->rev, 1, s);
    s = Engine_Create(self, &set->power, &self->power, 1, s);
    s = Engine_Create(self, &set->sputter, &self->sputter, 1, s);
    s = Engine_Create(self, &set->idle, &self->idle, 0x81, s);
    SoundEmitter_SetVoice(&self->base.base, s, 0);
}

/* the accelerations', power's, sputter's ... states */
/* 0x002cb1f0 (648 B) the sounds switched for the throttle: in the air a
   rev on the throttle, a decel once it's off (or after the airborne
   delay); on the ground an acceleration when it's opened from idle or
   decel, a decel when it's let off (a player's after letOff) */
void QuadzillaEngineSoundEmitter_Update(QuadzillaEngineSoundEmitter *self, float dt)
{
    if (*self->onGround != 0) {
        if (*self->throttle > 0.1f) {
            self->letOff = 0.25f;
            switch (self->state) {
            case QES_DECEL:
            case QES_IDLE:
            case QES_REV:
            case QES_NONE:
                QuadzillaEngineSoundEmitter_Accelerate(self);
                self->changed = 1;
                break;
            }
            self->throttleOn = 1;
        } else {
            self->letOff -= dt;
            if (self->isPlayer == 0 || self->letOff <= 0.0f) {
                switch (self->state) {
                case QES_POWER:
                case QES_SPUTTER:
                case QES_HIGH_ACCEL:
                case QES_MID_ACCEL:
                case QES_LOW_ACCEL:
                    QuadzillaEngineSoundEmitter_Decelerate(self);
                    self->changed = 1;
                    break;
                }
            }
            self->throttleOn = 0;
        }
        self->wasOnGround = 1;
    } else {
        if (self->wasOnGround != 0)
            self->airTime = self->airborneTimeToDecel;
        if (self->airTime > 0.0f)
            self->airTime -= dt;
        if (*self->throttle > 0.1f) {
            if (self->throttleOn == 0) {
                self->airTime = 0.0f;
                QuadzillaEngineSoundEmitter_Rev(self);
                self->changed = 1;
            } else if (self->airTime <= 0.0f) {
                switch (self->state) {
                case QES_POWER:
                case QES_SPUTTER:
                case QES_HIGH_ACCEL:
                case QES_MID_ACCEL:
                case QES_LOW_ACCEL:
                    self->airTime = 0.0f;
                    QuadzillaEngineSoundEmitter_Decelerate(self);
                    self->changed = 1;
                    break;
                }
            }
            self->throttleOn = 1;
        } else {
            switch (self->state) {
            case QES_POWER:
            case QES_SPUTTER:
            case QES_HIGH_ACCEL:
            case QES_MID_ACCEL:
            case QES_LOW_ACCEL:
                QuadzillaEngineSoundEmitter_Decelerate(self);
                self->changed = 1;
                break;
            }
            self->throttleOn = 0;
        }
        self->wasOnGround = 0;
    }
}

/* 0x002cb480 (312 B) an acceleration for the body's speed (after a rev the
   high one), then power */
void QuadzillaEngineSoundEmitter_Accelerate(QuadzillaEngineSoundEmitter *self)
{
    float speed;

    if (self->state == QES_REV) {
        self->state = QES_HIGH_ACCEL;
        QuadzillaEngineSoundEmitter_Switch(
            self, ContainerList_Sound_Get(&self->highAccel,
                                          QuadzillaAudio_PickRandom(self->highAccel.count,
                                                                    &self->lastHigh)), 0);
    } else {
        speed = self->quad->base.base.body->speed;
        if (speed <= self->lowTorqueSpeed) {
            self->state = QES_LOW_ACCEL;
            QuadzillaEngineSoundEmitter_Switch(
                self, ContainerList_Sound_Get(&self->lowAccel,
                                              QuadzillaAudio_PickRandom(self->lowAccel.count,
                                                                        &self->lastLow)), 0);
        } else if (speed <= self->midTorqueSpeed) {
            self->state = QES_MID_ACCEL;
            QuadzillaEngineSoundEmitter_Switch(
                self, ContainerList_Sound_Get(&self->midAccel,
                                              QuadzillaAudio_PickRandom(self->midAccel.count,
                                                                        &self->lastMid)), 0);
        } else {
            self->state = QES_HIGH_ACCEL;
            QuadzillaEngineSoundEmitter_Switch(
                self, ContainerList_Sound_Get(&self->highAccel,
                                              QuadzillaAudio_PickRandom(self->highAccel.count,
                                                                        &self->lastHigh)), 0);
        }
    }
    self->next = QES_POWER;
}

/* 0x002cb5c0 (76 B) the decel, then idle */
void QuadzillaEngineSoundEmitter_Decelerate(QuadzillaEngineSoundEmitter *self)
{
    self->state = QES_DECEL;
    QuadzillaEngineSoundEmitter_Switch(self, ContainerList_Sound_Get(&self->decel, 0), 0);
    self->next = QES_IDLE;
}

/* 0x002cb610 (84 B) the idle loop (kept playing on) */
void QuadzillaEngineSoundEmitter_Idle(QuadzillaEngineSoundEmitter *self)
{
    self->state = QES_IDLE;
    if (self->idle.count != 0)
        QuadzillaEngineSoundEmitter_Switch(self, ContainerList_Sound_Get(&self->idle, 0), 1);
    self->next = QES_IDLE;
}

/* 0x002cb670 (88 B) a power sound, then a sputter */
void QuadzillaEngineSoundEmitter_Power(QuadzillaEngineSoundEmitter *self)
{
    self->state = QES_POWER;
    QuadzillaEngineSoundEmitter_Switch(
        self, ContainerList_Sound_Get(&self->power,
                                      QuadzillaAudio_PickRandom(self->power.count,
                                                                &self->lastPower)), 1);
    self->next = QES_SPUTTER;
}

/* 0x002cb6d0 (88 B) a sputter, then power */
void QuadzillaEngineSoundEmitter_Sputter(QuadzillaEngineSoundEmitter *self)
{
    self->state = QES_SPUTTER;
    QuadzillaEngineSoundEmitter_Switch(
        self, ContainerList_Sound_Get(&self->sputter,
                                      QuadzillaAudio_PickRandom(self->sputter.count,
                                                                &self->lastSputter)), 1);
    self->next = QES_POWER;
}

/* 0x002cb730 (84 B) the rev, then idle */
void QuadzillaEngineSoundEmitter_Rev(QuadzillaEngineSoundEmitter *self)
{
    self->state = QES_REV;
    if (self->rev.count != 0)
        QuadzillaEngineSoundEmitter_Switch(self, ContainerList_Sound_Get(&self->rev, 0), 0);
    self->next = QES_IDLE;
}

/* 0x002cb790 (236 B) the voice overlapTime from its end: the next one
   started */
void QuadzillaEngineSoundEmitter_Continue(QuadzillaEngineSoundEmitter *self, float dt)
{
    PSXSound *v = SoundEmitter_GetVoice(&self->base.base);
    float t;

    if (v->handle == -1)
        t = -1.0f;
    else
        t = RainbowPS2Snd_GetVoiceTime(SND_DRIVER(v->audio), v->handle);
    if (!(self->overlapTime + t >= v->duration))
        return;
    switch (self->next) {
    case QES_NONE:
        self->state = self->next;
        self->next = QES_NONE;
        break;
    case QES_IDLE:
        if (self->state != QES_IDLE)
            QuadzillaEngineSoundEmitter_Idle(self);
        break;
    case QES_POWER:
        QuadzillaEngineSoundEmitter_Power(self);
        break;
    case QES_SPUTTER:
        QuadzillaEngineSoundEmitter_Sputter(self);
        break;
    }
}

/* 0x002cb880 (84 B) vtable slot 34: a one-shot rearmed; the base's */
int QuadzillaEngineSoundEmitter_Play(QuadzillaEngineSoundEmitter *self)
{
    if (SoundEmitter_GetVoice(&self->base.base)->loop == 0)
        BIT_OF(self->base.base.state, 0, 0) = 0;
    return SoundEmitter_Play(&self->base.base);
}

/* 0x002cb8e0 (196 B) the voice switched to sound (the old one stopped
   unless keep), played once or looped. 0 while paused */
int QuadzillaEngineSoundEmitter_Switch(QuadzillaEngineSoundEmitter *self, PSXSound *sound, int keep)
{
    if (self->paused != 0)
        return 0;
    SoundEmitter_GetVoice(&self->base.base);
    if (!keep)
        SE_CALL(self, SE_SLOT_STOP, int (*)(SoundEmitter *))(&self->base.base);
    SoundEmitter_SetVoice(&self->base.base, sound, 1);
    if (sound->loop != 0)
        {
        self->base.base.emitterFlags = 0;
        self->base.base.emitterFlags |= SNDEMIT_LOOP;
    }
    else
        {
        BIT_OF(self->base.base.state, 0, 0) = 0;
        self->base.base.emitterFlags = 0;
        self->base.base.emitterFlags |= SNDEMIT_ONCE;
    }
    return 1;
}

/* =================================================== the crowd's sounds */

/* 0x002cb9b0 (216 B) */
QuadzillaCrowdReactionSoundEmitter *QuadzillaCrowdReactionSoundEmitter_ctor(
    QuadzillaCrowdReactionSoundEmitter *volatile self, AuralScape *scape, PSXSoundGroup *group, s16 id,
    int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = QCR_VTABLE;
    ContainerList_Sound_ctor(&self->boo);
    ContainerList_Sound_ctor(&self->cheer);
    ContainerList_Sound_ctor(&self->oh);
    ContainerList_Sound_ctor(&self->win);
    ContainerList_Sound_Init(&self->boo, 1, 0x10);
    ContainerList_Sound_Init(&self->cheer, 1, 0x10);
    ContainerList_Sound_Init(&self->oh, 1, 0x10);
    ContainerList_Sound_Init(&self->win, 1, 0x10);
    self->stomp = NULL;
    self->lastBoo = -1;
    self->lastCheer = -1;
    self->lastOh = -1;
    return self;
}

/* 0x002cba90 (184 B) vtable slot 0: the voices destroyed */
QuadzillaCrowdReactionSoundEmitter *QuadzillaCrowdReactionSoundEmitter_dtor(
    QuadzillaCrowdReactionSoundEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QCR_VTABLE;
        QuadzillaCrowdReactionSoundEmitter_FreeSounds(self);
        if (&self->win != NULL)
            Mem_FreeUntagged(self->win.items);
        if (&self->oh != NULL)
            Mem_FreeUntagged(self->oh.items);
        if (&self->cheer != NULL)
            Mem_FreeUntagged(self->cheer.items);
        if (&self->boo != NULL)
            Mem_FreeUntagged(self->boo.items);
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002cbb50 (92 B) vtable slot 10: set up (heard 20 ft on, the params
   left unset as the original) and the sounds read */
QuadzillaCrowdReactionSoundEmitter *QuadzillaCrowdReactionSoundEmitter_Setup(
    QuadzillaCrowdReactionSoundEmitter *self)
{
    SoundEmitterParams params;

    SoundEmitter_Setup(&self->base, &params, &s_origin, &s_origin, 0x22, 0, 0, 20.0f, 100.0f);
    QuadzillaCrowdReactionSoundEmitter_Load(self);
    return self;
}

/* 0x002cbbb0 (100 B) */
void QuadzillaCrowdReactionSoundEmitter_FreeSounds(QuadzillaCrowdReactionSoundEmitter *self)
{
    QuadzillaAudio_DestroySounds(&self->boo, (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&self->cheer, (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&self->oh, (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&self->win, (PSXSoundGroup *)self->base.group);
    if (self->stomp != NULL)
        PSXSoundGroup_DestroySound((PSXSoundGroup *)self->base.group, self->stomp);
}

/* a section's "Sound_<n>" of "NumSounds" into list (inlined) */
static inline PSXSound *Crowd_Read(QuadzillaCrowdReactionSoundEmitter *self, ParameterBlock *pb,
                            const char *section, ContainerList *list, PSXSound *last)
{
    char key[0x110];
    char name[0x110];
    s32 count;
    s32 i;

    if (!(!ParameterBlock_SelectSection(pb, section))) {
        ParameterBlock_GetInt(pb, "NumSounds", 0, &count);
        for (i = 1; i <= count; i++) {
            snprintf(key, 0x104, "Sound_%d", i);
            ParameterBlock_GetText(pb, key, name, -1);
            last = PSXAudio_CreateSound(GAME()->base.base.sound->audio, self->base.group, name, 2, 1,
                                        NULL, 0);
            ContainerList_Sound_Add(list, last);
        }
    }
    return last;
}

/* a section's sounds made and listed, with the caller's buffers and count; the last one
   made is kept (inlined) */
static inline PSXSound *Crowd_Read_In(char *key, char *name, s32 *count,
                                      QuadzillaCrowdReactionSoundEmitter *self, ParameterBlock *pb,
                                      const char *section, ContainerList *list, PSXSound *last)
{
    s32 i;

    if (!(!ParameterBlock_SelectSection(pb, section))) {
        ParameterBlock_GetInt(pb, "NumSounds", 0, count);
        for (i = 1; i <= *count; i++) {
            snprintf(key, 0x104, "Sound_%d", i);
            ParameterBlock_GetText(pb, key, name, -1);
            last = PSXAudio_CreateSound(GAME()->base.base.sound->audio, self->base.group, name, 2, 1,
                                        NULL, 0);
            ContainerList_Sound_Add(list, last);
        }
    }
    return last;
}

/* 0x002cbc20 (1092 B) "Audio\Crowd\crowd.aud"'s "Am" sections (the pro
   supercross' "Pro"): boos, cheers, gasps, wins, the stomping loop */
void QuadzillaCrowdReactionSoundEmitter_Load(QuadzillaCrowdReactionSoundEmitter *self)
{
    char section[0x110];
    char prefix[0x110];
    char key[0x110];
    char name[0x110];
    ParameterBlock pb;
    PSXSound *last;                             /* (unset when none is made, as the original) */
    s32 count;

    ParameterBlock_ctor(&pb);
    ParameterBlock_Open(&pb, "Audio\\Crowd\\crowd.aud", 0);
    if (GAME()->settings->category == CATEGORY_PRO_SUPERCROSS)
        strcpy(prefix, "Pro");
    else
        strcpy(prefix, "Am");
    snprintf(section, 0x104, "%sBoo", prefix);
    last = Crowd_Read_In(key, name, &count, self, &pb, section, &self->boo, last);
    snprintf(section, 0x104, "%sCheer", prefix);
    last = Crowd_Read_In(key, name, &count, self, &pb, section, &self->cheer, last);
    snprintf(section, 0x104, "%sOh", prefix);
    last = Crowd_Read_In(key, name, &count, self, &pb, section, &self->oh, last);
    snprintf(section, 0x104, "%sWin", prefix);
    last = Crowd_Read_In(key, name, &count, self, &pb, section, &self->win, last);
    SoundEmitter_SetVoice(&self->base, last, 0);
    snprintf(section, 0x104, "%sStomp", prefix);
    if (ParameterBlock_SelectSection(&pb, section)) {
        ParameterBlock_GetInt(&pb, "NumSounds", 0, &count);
        ParameterBlock_GetText(&pb, "Sound_1", name, -1);
        last = PSXAudio_CreateSound(GAME()->base.base.sound->audio, self->base.group, name, 0x82, 1,
                                    NULL, 0);
        self->stomp = last;
    }
    ParameterBlock_dtor(&pb, -1);
}

/* list's random sound (another than *last), played (inlined) */
static inline void Crowd_PlayRandom(QuadzillaCrowdReactionSoundEmitter *self, ContainerList *list,
                             s32 *last)
{
    float r = 4.656613e-10f * (float)rand();
    s32 count = list->count;
    s32 i;

    FTOI_STORE_S(i, (float)count * r);
    if (1 < count && i == *last)
        i = (i + 1) % count;
    QuadzillaCrowdReactionSoundEmitter_PlaySound(self, ContainerList_Sound_Get(list, i));
    *last = i;
}

/* 0x002cc070 (180 B) a boo (a crash) */
void QuadzillaCrowdReactionSoundEmitter_Boo(QuadzillaCrowdReactionSoundEmitter *self)
{
    Crowd_PlayRandom(self, &self->boo, &self->lastBoo);
}

/* 0x002cc130 (180 B) a cheer (a stunt) */
void QuadzillaCrowdReactionSoundEmitter_Cheer(QuadzillaCrowdReactionSoundEmitter *self)
{
    Crowd_PlayRandom(self, &self->cheer, &self->lastCheer);
}

/* 0x002cc1f0 (180 B) a gasp */
void QuadzillaCrowdReactionSoundEmitter_Oh(QuadzillaCrowdReactionSoundEmitter *self)
{
    Crowd_PlayRandom(self, &self->oh, &self->lastOh);
}

/* 0x002cc2b0 (52 B) a win's roar */
void QuadzillaCrowdReactionSoundEmitter_Win(QuadzillaCrowdReactionSoundEmitter *self)
{
    QuadzillaCrowdReactionSoundEmitter_PlaySound(self, ContainerList_Sound_Random(&self->win));
}

/* 0x002cc2f0 (40 B) the stomping (a jump) */
void QuadzillaCrowdReactionSoundEmitter_Stomp(QuadzillaCrowdReactionSoundEmitter *self)
{
    if (self->stomp != NULL)
        QuadzillaCrowdReactionSoundEmitter_PlaySound(self, self->stomp);
}

/* 0x002cc320 (68 B) the stomping stopped (a landing) */
void QuadzillaCrowdReactionSoundEmitter_StopStomp(QuadzillaCrowdReactionSoundEmitter *self)
{
    PSXSound *v = SoundEmitter_GetVoice(&self->base);

    if (self->stomp == v)
        VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 1);
}

/* 0x002cc370 (184 B) sound played, unless another is still playing (the
   stomping is cut). Whether it started */
int QuadzillaCrowdReactionSoundEmitter_PlaySound(QuadzillaCrowdReactionSoundEmitter *self,
                                                 PSXSound *sound)
{
    PSXSound *v = SoundEmitter_GetVoice(&self->base);

    if (self->stomp != NULL && self->stomp == v) {
        VOICE_CALL(v, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(v, 1);
    } else {
        if (VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
            return 0;
    }
    if (!SoundEmitter_SetVoice(&self->base, sound, 0))
        return 0;
    VOICE_CALL(sound, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(sound, 0);
    return 1;
}

/* =================================================== the rider's voice */

/* 0x002cc430 (296 B) */
QuadzillaRiderSoundEmitter *QuadzillaRiderSoundEmitter_ctor(QuadzillaRiderSoundEmitter *volatile self,
                                                            AuralScape *scape,
                                                            PSXSoundGroup *group, s16 id,
                                                            int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = QRS_VTABLE;
    ContainerList_Sound_ctor(&self->bang);
    ContainerList_Sound_ctor(&self->smallWreck);
    ContainerList_Sound_ctor(&self->medWreck);
    ContainerList_Sound_ctor(&self->hardWreck);
    ContainerList_Sound_ctor(&self->jostle);
    ContainerList_Sound_ctor(&self->fall);
    ContainerList_Sound_Init(&self->bang, 1, 0x10);
    ContainerList_Sound_Init(&self->smallWreck, 1, 0x10);
    ContainerList_Sound_Init(&self->medWreck, 1, 0x10);
    ContainerList_Sound_Init(&self->hardWreck, 1, 0x10);
    ContainerList_Sound_Init(&self->jostle, 1, 0x10);
    ContainerList_Sound_Init(&self->fall, 1, 0x10);
    self->rider = NULL;
    self->quad = NULL;
    self->lastBang = -1;
    self->lastJostle = -1;
    self->lastFall = -1;
    self->kind = 0;
    return self;
}

/* 0x002cc560 (224 B) vtable slot 0: the voices destroyed */
QuadzillaRiderSoundEmitter *QuadzillaRiderSoundEmitter_dtor(QuadzillaRiderSoundEmitter *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QRS_VTABLE;
        QuadzillaRiderSoundEmitter_FreeSounds(self);
        ContainerList_Dtor(&self->fall);
        ContainerList_Dtor(&self->jostle);
        ContainerList_Dtor(&self->hardWreck);
        ContainerList_Dtor(&self->medWreck);
        ContainerList_Dtor(&self->smallWreck);
        ContainerList_Dtor(&self->bang);
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002cc640 (280 B) rider's voice (heard to range; a player's within 60
   ft at full volume), its sex's sounds; one-shots */
QuadzillaRiderSoundEmitter *QuadzillaRiderSoundEmitter_Init(float range,
                                                            QuadzillaRiderSoundEmitter *self,
                                                            void *rider, RiderSounds *sounds)
{
    SoundEmitterParams params;

    self->rider = rider;
    self->quad = RIDER_QUAD(self->rider);
    if (GAME()->settings->eventType == EVENT_HOCKEY) {
        params.minDistance = 3000.0f;
        params.maxDistance = 4000.0f;
    } else {
        params.minDistance = 30.0f;
        if (RIDER_NEAR(self->rider) != 0) {
            params.minDistance *= 2.0f;
            params.minDistance = FMIN(params.minDistance, range);
        }
        params.maxDistance = range;
    }
    SoundEmitter_Setup(&self->base, &params, &s_origin, &s_origin, 0x22, 0, 0, params.maxDistance,
                       100.0f);
    QuadzillaRiderSoundEmitter_Load(self, sounds);
    Emitter_SetOnce(&self->base);
    return self;
}

/* 0x002cc760 (104 B) */
void QuadzillaRiderSoundEmitter_FreeSounds(QuadzillaRiderSoundEmitter *self)
{
    QuadzillaAudio_DestroySounds(&(&self->bang)[0], (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&(&self->bang)[1], (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&(&self->bang)[2], (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&(&self->bang)[3], (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&(&self->bang)[4], (PSXSoundGroup *)self->base.group);
    QuadzillaAudio_DestroySounds(&(&self->bang)[5], (PSXSoundGroup *)self->base.group);
}

/* 0x002cc7d0 (332 B) the woman's or the man's voices; the first bang the
   voice */
void QuadzillaRiderSoundEmitter_Load(QuadzillaRiderSoundEmitter *self, RiderSounds *sounds)
{
    if (RIDER_MALE(self->rider) != 0) {
        QuadzillaAudio_CreateSounds(&sounds->maleBang, &self->bang, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->maleSmallWreck, &self->smallWreck, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->maleMedWreck, &self->medWreck, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->maleHardWreck, &self->hardWreck, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->maleJostle, &self->jostle, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->maleFall, &self->fall, self->base.group, 2);
    } else {
        QuadzillaAudio_CreateSounds(&sounds->femaleBang, &self->bang, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->femaleSmallWreck, &self->smallWreck, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->femaleMedWreck, &self->medWreck, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->femaleHardWreck, &self->hardWreck, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->femaleJostle, &self->jostle, self->base.group, 2);
        QuadzillaAudio_CreateSounds(&sounds->femaleFall, &self->fall, self->base.group, 2);
    }
    SoundEmitter_SetVoice(&self->base, ContainerList_Sound_Get(&self->bang, 0), 0);
}

/* list's random sound (another than *last), played (inlined) */
static inline void Rider_PlayRandom(QuadzillaRiderSoundEmitter *self, ContainerList *list, s32 *last,
                                    s32 *pi)
{
    float r = 4.656613e-10f * (float)rand();
    s32 count = list->count;

    FTOI_STORE_S(*pi, (float)count * r);
    if (1 < count && *pi == *last)
        *pi = (*pi + 1) % count;
    QuadzillaRiderSoundEmitter_PlaySound(self, ContainerList_Sound_Get(list, *pi));
    *last = *pi;
}

/* 0x002cc920 (824 B) the rider says kind (QRV_*; a wreck's by speed:
   small, medium, hard); the voice turned on first */
void QuadzillaRiderSoundEmitter_Say(QuadzillaRiderSoundEmitter *self, s32 kind, float speed)
{
    ContainerList *list;
    s32 count;
    s32 i;

    if (!(self->base.base.flags & GOFLAG_ACTIVE)) {
        QuadzillaRiderSoundEmitter_SetMotion(self);
        GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(QuadzillaRiderSoundEmitter *))(self);
    }
    switch (kind) {
    case QRV_WRECK:
        if (speed < 20.0f)
            list = &self->smallWreck;
        else if (speed < 40.0f)
            list = &self->medWreck;
        else
            list = &self->hardWreck;
        {
            float r = 4.656613e-10f * (float)rand();

            count = list->count;
            FTOI_STORE_S(i, (float)count * r);
            if (1 < count)
                i = (i + 1) % count;
        }
        QuadzillaRiderSoundEmitter_PlaySound(self, ContainerList_Sound_Get(list, i));
        break;
    case QRV_BANG:
        Rider_PlayRandom(self, &self->bang, &self->lastBang, &i);
        break;
    case QRV_JOSTLE:
        Rider_PlayRandom(self, &self->jostle, &self->lastJostle, &i);
        break;
    case QRV_FALL:
        Rider_PlayRandom(self, &self->fall, &self->lastFall, &i);
        break;
    }
    self->kind = kind;
}

/* 0x002ccc60 (300 B) vtable slot 12: the voice at the rider; a finished
   one forgotten; the rider thrown (its quad wrecking): a wreck cry at its
   speed (a fall's cut short); then the object's */
int QuadzillaRiderSoundEmitter_Tick(QuadzillaRiderSoundEmitter *self, float dt)
{
    Wrecker *w;
    float speed;

    QuadzillaRiderSoundEmitter_SetMotion(self);
    if (self->kind != 0 &&
        !SE_CALL(self, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(&self->base))
        self->kind = 0;
    if (self->quad != NULL && self->quad->wreckState != 0) {
        w = RIDER_WRECKER(self->rider);
        { Vec4 *v = (Vec4 *)&w->peakImpulse; speed = SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z); }
        if (speed > 0.0f) {
            if (self->kind == QRV_FALL) {
                SE_CALL(self, SE_SLOT_STOP, int (*)(SoundEmitter *))(&self->base);
                QuadzillaRiderSoundEmitter_Say(self, QRV_WRECK, speed);
            } else if (speed > 3.0f) {
                QuadzillaRiderSoundEmitter_Say(self, QRV_WRECK, speed);
            }
        }
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002ccd90 (48 B) the voice at the rider. 1 */
int QuadzillaRiderSoundEmitter_SetMotion(QuadzillaRiderSoundEmitter *self)
{
    SE_CALL(self, SE_SLOT_SET_MOTION, int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(
        &self->base, RIDER_POS(self->rider), RIDER_VEL(self->rider));
    return 1;
}

/* 0x002ccdc0 (200 B) heard and quiet: sound played once from its base
   mix. The SetVoice's answer (0 when not played) */
int QuadzillaRiderSoundEmitter_PlaySound(QuadzillaRiderSoundEmitter *self, PSXSound *sound)
{
    PSXSound *v = SoundEmitter_GetVoice(&self->base);

    if (!(BIT_OF(self->base.state, 0, 1)) ||
        VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
        return 0;
    PSXSound_ResetMix(sound);
    VOICE_CALL(sound, SOUND_SLOT_APPLY_MIX, int (*)(PSXSound *, s32))(sound, 0);
    VOICE_CALL(sound, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(sound, 4);
    Emitter_SetOnce(&self->base);
    return SoundEmitter_SetVoice(&self->base, sound, 0);
}

/* ========================================== the rider's body impacts */

/* 0x002cce90 (124 B) */
QuadzillaRiderImpactSoundEmitter *QuadzillaRiderImpactSoundEmitter_ctor(
    QuadzillaRiderImpactSoundEmitter *volatile self, AuralScape *scape, PSXSoundGroup *group, s16 id,
    int active)
{
    SoundEmitter_ctor(&self->base, scape, group, id, active);
    self->base.base.vptr = QRI_VTABLE;
    ContainerList_Sound_ctor(&self->impacts);
    ContainerList_Sound_Init(&self->impacts, 1, 0x10);
    self->rider = NULL;
    self->impulse = NULL;
    self->quad = NULL;
    self->playing = 0;
    self->step = 0;
    return self;
}

/* 0x002ccf10 (124 B) vtable slot 0: the voices destroyed */
QuadzillaRiderImpactSoundEmitter *QuadzillaRiderImpactSoundEmitter_dtor(
    QuadzillaRiderImpactSoundEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QRI_VTABLE;
        QuadzillaRiderImpactSoundEmitter_FreeSounds(self);
        if (&self->impacts != NULL)
            Mem_FreeUntagged(self->impacts.items);
        SoundEmitter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ccf90 (332 B) rider's body impacts (heard as its voice), one per
   70 / the sounds of speed */
QuadzillaRiderImpactSoundEmitter *QuadzillaRiderImpactSoundEmitter_Init(
    float range, QuadzillaRiderImpactSoundEmitter *self, void *rider, RiderSounds *sounds)
{
    SoundEmitterParams params;

    self->rider = rider;
    self->impulse = &RIDER_WRECKER(self->rider)->peakImpulse;
    self->quad = RIDER_QUAD(self->rider);
    if (GAME()->settings->eventType == EVENT_HOCKEY) {
        params.minDistance = 3000.0f;
        params.maxDistance = 4000.0f;
    } else {
        params.minDistance = 30.0f;
        if (RIDER_NEAR(self->rider) != 0) {
            params.minDistance *= 2.0f;
            params.minDistance = FMIN(params.minDistance, range);
        }
        params.maxDistance = range;
    }
    SoundEmitter_Setup(&self->base, &params, &s_origin, &s_origin, 0x42, 0, 0, params.maxDistance,
                       100.0f);
    QuadzillaRiderImpactSoundEmitter_Load(self, sounds);
    Emitter_SetOnce(&self->base);
    if (self->impacts.count != 0)
        self->step = 70 / self->impacts.count;
    return self;
}

/* 0x002cd0e0 (96 B) */
void QuadzillaRiderImpactSoundEmitter_FreeSounds(QuadzillaRiderImpactSoundEmitter *self)
{
    PSXSound *s;

    while (self->impacts.count != 0) {
        s = ContainerList_Sound_Get(&self->impacts, 0);
        ContainerList_Sound_RemoveAt(&self->impacts, 0);
        PSXSoundGroup_DestroySound((PSXSoundGroup *)self->base.group, s);
    }
}

/* 0x002cd140 (164 B) sounds' body impacts; the last the voice (unset
   with none, as the original) */
void QuadzillaRiderImpactSoundEmitter_Load(QuadzillaRiderImpactSoundEmitter *self,
                                           RiderSounds *sounds)
{
    PSXSound *s;                    /* unset with no sounds, as in the original */
    s32 i;

    for (i = 0; i < sounds->bodyImpact.count; i++) {
        s = PSXAudio_CreateSound(self->base.scape->audio, self->base.group,
                                 ContainerList_String_Get(&sounds->bodyImpact, i), 1, 1, NULL, 0);
        ContainerList_Sound_Add(&self->impacts, s);
    }
    SoundEmitter_SetVoice(&self->base, s, 0);
}

/* the impact sound for speed: one a step, give or take (inlined) */
static inline s32 Impact_Index(float speed, s32 step, s32 count)
{
    s32 i = FTOI(speed) / step - 1 + FTOI(RANDF() * 3.0f);

    i = (i > -1) ? i : 0;
    i = (i < count - 1) ? i : count - 1;
    return i;
}

/* v kept within lo .. hi (inlined) */
static inline s32 Impact_Clamp(s32 v, s32 lo, s32 hi)
{
    if (lo > v)
        v = lo;
    return (v < hi) ? v : hi;
}

/* the impact sound for speed: one a step, give or take; the count read after the roll (inlined) */
static inline s32 Impact_IndexOf(QuadzillaRiderImpactSoundEmitter *self, float speed)
{
    s32 i;

    i = FTOI(speed) / self->step - 1;
    return Impact_Clamp(i + FTOI(RANDF() * 3.0f), 0, self->impacts.count - 1);
}

/* 0x002cd1f0 (228 B) an impact for speed (the voice turned on first) */
void QuadzillaRiderImpactSoundEmitter_Hit(QuadzillaRiderImpactSoundEmitter *self, float speed)
{
    if (!(self->base.base.flags & GOFLAG_ACTIVE)) {
        QuadzillaRiderImpactSoundEmitter_SetMotion(self);
        GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(QuadzillaRiderImpactSoundEmitter *))(self);
    }
    QuadzillaRiderImpactSoundEmitter_PlaySound(
        self, ContainerList_Sound_Get(&self->impacts, Impact_IndexOf(self, speed)));
}

/* 0x002cd2e0 (268 B) vtable slot 12: the quad wrecking, the body's first
   impact (0.3) or a hard one (3) when quiet; then the object's */
int QuadzillaRiderImpactSoundEmitter_Tick(QuadzillaRiderImpactSoundEmitter *self, float dt)
{
    Vec4 *v = self->impulse;
    float speed = SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    QuadzillaRiderImpactSoundEmitter_SetMotion(self);
    if (!(self->quad == NULL || self->quad->wreckState != 0))
        {
        self->playing = 0;
    }
    else
        {
        if ((self->playing == 0 && speed >= 0.3f) ||
            (speed >= 3.0f &&
             !SE_CALL(self, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(&self->base))) {
            QuadzillaRiderImpactSoundEmitter_Hit(self, speed);
            self->playing = 1;
        }
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002cd3f0 (48 B) the voice at the rider. 1 */
int QuadzillaRiderImpactSoundEmitter_SetMotion(QuadzillaRiderImpactSoundEmitter *self)
{
    SE_CALL(self, SE_SLOT_SET_MOTION, int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(
        &self->base, RIDER_POS(self->rider), RIDER_VEL(self->rider));
    return 1;
}

/* 0x002cd420 (180 B) quiet: sound played once from its base mix. The
   SetVoice's answer (0 when not played) */
int QuadzillaRiderImpactSoundEmitter_PlaySound(QuadzillaRiderImpactSoundEmitter *self,
                                               PSXSound *sound)
{
    PSXSound *v = SoundEmitter_GetVoice(&self->base);

    if (VOICE_CALL(v, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(v))
        return 0;
    PSXSound_ResetMix(sound);
    VOICE_CALL(sound, SOUND_SLOT_APPLY_MIX, int (*)(PSXSound *, s32))(sound, 0);
    VOICE_CALL(sound, SOUND_SLOT_PLAY, int (*)(PSXSound *, int))(sound, 4);
    Emitter_SetOnce(&self->base);
    return SoundEmitter_SetVoice(&self->base, sound, 0);
}

/* ======================================== the quad's collision sounds */

/* 0x002cd4e0 (268 B) */
QuadzillaCollisionSoundEmitter *QuadzillaCollisionSoundEmitter_ctor(
    QuadzillaCollisionSoundEmitter *volatile self, AuralScape *scape, void *group, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = QCS_VTABLE;
    ContainerList_Sound_ctor(&self->quadToQuad);
    ContainerList_Sound_ctor(&self->wreck);
    self->left = NULL;
    self->right = NULL;
    self->impacts = NULL;
    self->splashes = NULL;
    self->quad = NULL;
    self->scape = scape;
    self->group = group;
    self->leftTire = NULL;
    self->rightTire = NULL;
    self->airborne = 0;
    self->tumbling = 0;
    self->landing = NULL;
    self->splash = NULL;
    ContainerList_Sound_Init(&self->quadToQuad, 1, 0x10);
    self->lastQuadToQuad = -1;
    ContainerList_Sound_Init(&self->wreck, 1, 0x10);
    self->wreckStep = 0;
    return self;
}

/* 0x002cd5f0 (196 B) vtable slot 0: the material emitters released */
QuadzillaCollisionSoundEmitter *QuadzillaCollisionSoundEmitter_dtor(
    QuadzillaCollisionSoundEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = QCS_VTABLE;
        if (self->left != NULL)
            GO_CALL(self->left, GO_SLOT_RELEASE, int (*)(MaterialSoundEmitter *))(self->left);
        if (self->right != NULL)
            GO_CALL(self->right, GO_SLOT_RELEASE, int (*)(MaterialSoundEmitter *))(self->right);
        if (&self->wreck != NULL)
            Mem_FreeUntagged(self->wreck.items);
        if (&self->quadToQuad != NULL)
            Mem_FreeUntagged(self->quadToQuad.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002cd6c0 (716 B) quad's: a material emitter for each side (the
   scene's collision sounds into the left, its drive-on sounds into both),
   the impacts' and splashes' voices (heard 30 to 70 ft), the landing (and
   with water the splash), the quad-to-quad and wreck sounds. self */
QuadzillaCollisionSoundEmitter *QuadzillaCollisionSoundEmitter_Init(
    QuadzillaCollisionSoundEmitter *self, QuadzillaVehicle *quad, void *scene, ImpactSounds *sounds)
{
    SoundEmitterParams params;
    void *p;

    self->quad = quad;
    self->leftTire = quad->base.base.tires[0];
    self->rightTire = quad->base.base.tires[1];
    self->left = AuralScape_CreateMaterialEmitter(self->scape, self->group);
    self->right = AuralScape_CreateMaterialEmitter(self->scape, self->group);
    params.minDistance = 30.0f;
    params.maxDistance = 70.0f;
    p = Mem_New(0x1e0, kFile, 1269);
    if (p != NULL)
        p = (__typeof__(p))SoundEmitter_ctor((SoundEmitter *)p, self->scape, self->group, 10, 1);
    self->impacts = (__typeof__(self->impacts))p;
    SoundEmitter_Setup(self->impacts, &params, &s_origin, &s_origin, 0x42, 0, 0, params.maxDistance,
                       100.0f);
    AuralScape_AddEmitter(self->scape, self->impacts, 1);
    p = Mem_New(0x1e0, kFile, 1274);
    if (p != NULL)
        p = (__typeof__(p))SoundEmitter_ctor((SoundEmitter *)p, self->scape, self->group, 10, 1);
    self->splashes = (__typeof__(self->splashes))p;
    SoundEmitter_Setup(self->splashes, &params, &s_origin, &s_origin, 0x60, 0, 0,
                       params.maxDistance, 100.0f);
    AuralScape_AddEmitter(self->scape, self->splashes, 1);
    p = Mem_New(0x1d0, kFile, 1279);
    if (p != NULL)
        p = (__typeof__(p))PSXSound_ctor((PSXSound *)p, self->scape->audio, (PSXSoundGroup *)self->group, 1);
    self->landing = (__typeof__(self->landing))p;
    VOICE_CALL(self->landing, SOUND_SLOT_LOAD,
               int (*)(PSXSound *, const char *, s32, s32, void *, s32))(
        self->landing, "impact\\landing.vag", 1, 3, NULL, 0);
    if (((BasicScene *)scene)->water != NULL) {
        p = Mem_New(0x1d0, kFile, 1284);
        if (p != NULL)
            p = (__typeof__(p))PSXSound_ctor((PSXSound *)p, self->scape->audio, (PSXSoundGroup *)self->group, 1);
        self->splash = (__typeof__(self->splash))p;
        VOICE_CALL(self->splash, SOUND_SLOT_LOAD,
                   int (*)(PSXSound *, const char *, s32, s32, void *, s32))(
            self->splash, "impact\\h2ohit02.vag", 1, 3, NULL, 0);
    }
    GO_CALL(scene, SCENE_SLOT_CREATE_COLLISION_SOUNDS,
            int (*)(void *, MaterialSoundEmitter *))(scene, self->left);
    GO_CALL(scene, SCENE_SLOT_CREATE_DRIVE_ON_SOUNDS,
            int (*)(void *, MaterialSoundEmitter *))(scene, self->left);
    GO_CALL(scene, SCENE_SLOT_CREATE_DRIVE_ON_SOUNDS,
            int (*)(void *, MaterialSoundEmitter *))(scene, self->right);
    QuadzillaAudio_CreateSounds(&sounds->quadToQuad, &self->quadToQuad, self->group, 1);
    QuadzillaAudio_CreateSounds(&sounds->wreck, &self->wreck, self->group, 1);
    if (self->wreck.count != 0)
        self->wreckStep = 60 / self->wreck.count;
    return self;
}

/* Collision_PlayAt re-reading self->impacts at each use (Splash) */
#define Collision_PlayAtR(self, sound, volume)     do {     BIT_OF((self)->impacts->state, 0, 0) = 0;     (self)->impacts->emitterFlags |= SNDEMIT_ONCE;     SoundEmitter_SetVoice((self)->impacts, (sound), 0);     SE_CALL((self)->impacts, SE_SLOT_SET_MOTION, int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(         (self)->impacts, &(self)->quad->pos, &(self)->quad->base.base.body->velocity);     SoundEmitter_SetVolume((self)->impacts, (volume));     } while (0)

/* the impacts' voice at the quad, played once (inlined) */
#define Collision_PlayAt(self, sound, volume) \
    do { \
    BIT_OF((self)->impacts->state, 0, 0) = 0; \
    (self)->impacts->emitterFlags |= SNDEMIT_ONCE; \
    SoundEmitter_SetVoice((self)->impacts, (sound), 0); \
    SE_CALL((self)->impacts, SE_SLOT_SET_MOTION, int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))( \
        (self)->impacts, &(self)->quad->pos, &(self)->quad->base.base.body->velocity); \
    SoundEmitter_SetVolume((self)->impacts, (volume)); \
    } while (0)

extern int rand(void);

/* rand() scaled to [0, 1) (inlined: the call runs before the expression
   around it is loaded) */
static inline float Rand01(void)
{
    return (float)rand() * 4.656613e-10f;
}

/* 0x002cd990 (316 B) a quad-to-quad hit (another than the last) at 60%,
   unless one is playing (force is not read, as the original). Whether it
   played */
int QuadzillaCollisionSoundEmitter_QuadImpact(QuadzillaCollisionSoundEmitter *self, float force)
{
    s32 count;
    s32 i;

    if (!(SE_CALL(self->impacts, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(self->impacts))) {
        FTOI_STORE_S(i, (float)self->quadToQuad.count * Rand01());
        if (1 < self->quadToQuad.count && i == self->lastQuadToQuad)
            i = (i + 1) % self->quadToQuad.count;
        self->lastQuadToQuad = i;
        BIT_OF(self->impacts->state, 0, 0) = 0;
        self->impacts->emitterFlags |= SNDEMIT_ONCE;
        SoundEmitter_SetVoice(self->impacts, ContainerList_Sound_Get(&self->quadToQuad, i), 0);
        SE_CALL(self->impacts, SE_SLOT_SET_MOTION, int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(
            self->impacts, &self->quad->pos, &self->quad->base.base.body->velocity);
        SoundEmitter_SetVolume(self->impacts, 60);
        return 1;
    }
    return 0;
}

/* 0x002cdad0 (176 B) the splash at full volume, unless an impact is
   playing (volume is not read, as the original). Whether it played */
int QuadzillaCollisionSoundEmitter_Splash(QuadzillaCollisionSoundEmitter *self, float volume)
{
    int busy = SE_CALL(self->impacts, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(self->impacts);

    if (!busy) {
        Collision_PlayAtR(self, self->splash, 100);
        return 1;
    }
    return 0;
}

/* a side's surface loop (or the quad's own n), at speed (inlined) */
#define Collision_Loop(self, e, tire, n, volume, set) \
    do { \
    MSE_CALL((e), MSE_SLOT_PLAY_LOOP, int (*)(MaterialSoundEmitter *, s32, const Vec4 *, s32, s32, s32))( \
        (e), (n), &(tire)->contact, (s32)((self)->quad->base.base.body->speed * FT_S_TO_MPH), (volume), (set)); \
    } while (0)

/* |v| (inlined) */
static inline float CS_Length(const Vec4 *v)
{
    return SQRTF(v->x * v->x + ((const float *)v)[1] * ((const float *)v)[1] + v->z * v->z);
}

/* 0x002cdb80 (1728 B) vtable slot 12: a landing at the impact's speed (10
   ft/s on, airborne before); each side's drive-on loop (an object's
   surface sound, else the ground's), half volume when the sides differ;
   the wreck's tumbles (one a wreckStep of speed) while wrecking, its loops
   stopped after; the body's impact on an object's surface; then the
   object's */
int QuadzillaCollisionSoundEmitter_Tick(QuadzillaCollisionSoundEmitter *self, float dt)
{
    QuadzillaVehicle *q = self->quad;
    CollisionObject *on;
    float impact;
    s32 volume;
    s32 n;

    impact = CS_Length(&q->base.base.peakForce);
    if (impact >= 10.0f && self->quad->wreckState == 0 && self->airborne != 0 &&
        !SE_CALL(self->impacts, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(self->impacts)) {
        Collision_PlayAt(self, self->landing,
                         FTOI_N((FMIN(impact, 60.0f) / 60.0f) * 100.0f));
        self->airborne = 0;
    }
    if (self->quad->airborne != 0)
        self->airborne = 1;
    else
        self->airborne = self->airborne;

    if (!((self->quad->leftOn == NULL || self->quad->leftOn != self->quad->rightOn) &&
        (self->quad->leftOn != NULL || self->quad->rightOn != NULL || self->quad->field_994 != self->quad->field_99c))) {
        /* both on the same: the left plays it at full volume */
        if (self->quad->leftOn != NULL) {
            if ((n = ((CollisionObject *)self->quad->leftOn)->field_85) > 0) {
                Collision_Loop(self, self->left, self->leftTire, n, 100, 1);
                MSE_CALL(self->right, MSE_SLOT_STOP_LOOPS, int (*)(MaterialSoundEmitter *))(self->right);
            }
        } else {
            n = self->quad->field_994 + 1;
            if (!(n <= 1)) {
                Collision_Loop(self, self->left, self->leftTire, n, 100, 0);
                MSE_CALL(self->right, MSE_SLOT_STOP_LOOPS, int (*)(MaterialSoundEmitter *))(self->right);
            } else {
                MSE_CALL(self->left, MSE_SLOT_STOP_LOOPS, int (*)(MaterialSoundEmitter *))(self->left);
                MSE_CALL(self->right, MSE_SLOT_STOP_LOOPS, int (*)(MaterialSoundEmitter *))(self->right);
            }
        }
    } else {
        /* the sides differ: each its own, at half volume */
        if (self->quad->leftOn != NULL) {
            if ((n = ((CollisionObject *)self->quad->leftOn)->field_85) > 0)
                Collision_Loop(self, self->left, self->leftTire, n, 50, 1);
        } else {
            n = self->quad->field_994 + 1;
            if (!(n <= 1))
                Collision_Loop(self, self->left, self->leftTire, n, 50, 0);
            else
                MSE_CALL(self->left, MSE_SLOT_STOP_LOOPS, int (*)(MaterialSoundEmitter *))(self->left);
        }
        if (self->quad->rightOn != NULL) {
            if ((n = ((CollisionObject *)self->quad->rightOn)->field_85) > 0)
                Collision_Loop(self, self->right, self->rightTire, n, 50, 1);
        } else {
            n = self->quad->field_99c + 1;
            if (!(n <= 1))
                Collision_Loop(self, self->right, self->rightTire, n, 50, 0);
            else
                MSE_CALL(self->right, MSE_SLOT_STOP_LOOPS, int (*)(MaterialSoundEmitter *))(
                    self->right);
        }
    }

    if (self->quad->wreckState != 0) {
        if (self->quad->base.base.springs->pointsTouching != 0 && impact >= 10.0f &&
            !SE_CALL(self->impacts, SE_SLOT_IS_PLAYING, int (*)(SoundEmitter *))(self->impacts)) {
            self->tumbling = 1;
            {
                s32 q = FTOI(impact) / self->wreckStep - 1;

                n = Impact_Clamp(q + FTOI(RANDF() * 3.0f), 0, self->wreck.count - 1);
            }
            BIT_OF(self->impacts->state, 0, 0) = 0;
            self->impacts->emitterFlags |= SNDEMIT_ONCE;
            SoundEmitter_SetVoice(self->impacts, ContainerList_Sound_Get(&self->wreck, n), 0);
            SE_CALL(self->impacts, SE_SLOT_SET_MOTION,
                    int (*)(SoundEmitter *, const Vec4 *, const Vec4 *))(
                self->impacts, &self->quad->pos, &self->quad->base.base.body->velocity);
        }
    } else if (self->tumbling != 0) {
        MSE_CALL(self->left, MSE_SLOT_STOP_IMPACTS, int (*)(MaterialSoundEmitter *))(self->left);
        self->tumbling = 0;
    }

    if (self->quad->base.base.springs->onGround != 0 && (on = self->quad->base.base.springs->lastContact) != NULL &&
        on->field_85 > 0) {
        FTOI_STORE(volume, ((impact / 40.0f) * 100.0f));
        {
            s32 v = (volume <= 99) ? volume : 100;

            volume = (v > 0) ? v : 0;
        }
        QuadzillaVehicle *qq = self->quad;
        MSE_CALL(self->left, MSE_SLOT_PLAY_IMPACT,
                 int (*)(MaterialSoundEmitter *, s32, const Vec4 *, s32))(
            self->left, self->quad->base.base.springs->lastContact->field_85, &qq->pos,
            volume);
        self->quad->base.base.springs->lastContact = NULL;
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x002ce240 (112 B) every sound stopped */
void QuadzillaCollisionSoundEmitter_StopAll(QuadzillaCollisionSoundEmitter *self)
{
    SE_CALL(self->left, SE_SLOT_STOP, int (*)(SoundEmitter *))(&self->left->base);
    SE_CALL(self->right, SE_SLOT_STOP, int (*)(SoundEmitter *))(&self->right->base);
    SE_CALL(self->impacts, SE_SLOT_STOP, int (*)(SoundEmitter *))(self->impacts);
    SE_CALL(self->splashes, SE_SLOT_STOP, int (*)(SoundEmitter *))(self->splashes);
}

/* ============================== ContainerList<PSXSound *> (the TU's) */

/* 0x002ce2b0 (92 B) item i replaced by the last. Whether one was */
int ContainerList_Sound_RemoveAt(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    ((PSXSound *)self->items[i]) = ((PSXSound *)self->items[self->count - 1]);
        self->count--;
        return 1;
}

/* 0x002ce310 (96 B) a random item */
PSXSound *ContainerList_Sound_Random(ContainerList *self)
{
    return ((PSXSound *)self->items[FTOI((float)self->count * (4.656613e-10f * (float)rand()))]);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00439180 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00439198 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004391a8 */
static const void *QuadzillaCollisionSoundEmitter_typeinfo_bases[] = { /* 0x004391b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCollisionSoundEmitter_typeinfo[2] = { "QuadzillaCollisionSoundEmitter", QuadzillaCollisionSoundEmitter_typeinfo_bases }; /* 0x004391c8 */
static const void *SoundEmitter_typeinfo_bases[] = {         /* 0x00439210 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SoundEmitter_typeinfo[2] = { "SoundEmitter", SoundEmitter_typeinfo_bases };        /* 0x00439228 */
static const void *QuadzillaRiderImpactSoundEmitter_typeinfo_bases[] = { /* 0x00439230 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRiderImpactSoundEmitter_typeinfo[2] = { "QuadzillaRiderImpactSoundEmitter", QuadzillaRiderImpactSoundEmitter_typeinfo_bases }; /* 0x00439250 */
static const void *QuadzillaRiderSoundEmitter_typeinfo_bases[] = { /* 0x00439280 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRiderSoundEmitter_typeinfo[2] = { "QuadzillaRiderSoundEmitter", QuadzillaRiderSoundEmitter_typeinfo_bases }; /* 0x004392a0 */
static const void *QuadzillaCrowdReactionSoundEmitter_typeinfo_bases[] = { /* 0x004392e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCrowdReactionSoundEmitter_typeinfo[2] = { "QuadzillaCrowdReactionSoundEmitter", QuadzillaCrowdReactionSoundEmitter_typeinfo_bases }; /* 0x00439300 */
static const void *VehicleEmitter_typeinfo_bases[] = {       /* 0x00439340 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, 0, 0,
};
static const void *VehicleEmitter_typeinfo[2] = { "VehicleEmitter", VehicleEmitter_typeinfo_bases };      /* 0x00439360 */
static const void *QuadzillaEngineSoundEmitter_typeinfo_bases[] = { /* 0x00439370 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundEmitter_typeinfo, 0, (void *)VehicleEmitter_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEngineSoundEmitter_typeinfo[2] = { "QuadzillaEngineSoundEmitter", QuadzillaEngineSoundEmitter_typeinfo_bases }; /* 0x00439398 */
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
int SoundEmitter_Apply3D(struct SoundEmitter *, int, int, struct Vec4 const *, int);
int SoundEmitter_Disable(struct SoundEmitter *);
void SoundEmitter_Enable(struct SoundEmitter *);
int SoundEmitter_HasVoice(struct SoundEmitter *);
int SoundEmitter_IsPlaying(struct SoundEmitter *);
void SoundEmitter_SetParams(struct SoundEmitter *, struct SoundEmitterParams const *);
void SoundEmitter_SetPositionVelocity(struct SoundEmitter *, struct Vec4 const *, struct Vec4 const *);
int SoundEmitter_virtual_35(struct SoundEmitter *);
void *QuadzillaCollisionSoundEmitter_vtable[] = { /* 0x0045e190 */
    (void *)QuadzillaCollisionSoundEmitter_typeinfo, 0, (void *)QuadzillaCollisionSoundEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaCollisionSoundEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaRiderImpactSoundEmitter_vtable[] = { /* 0x0045e210 */
    (void *)QuadzillaRiderImpactSoundEmitter_typeinfo, 0, (void *)QuadzillaRiderImpactSoundEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaRiderImpactSoundEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying,
    (void *)SoundEmitter_HasVoice, (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity,
    (void *)SoundEmitter_Enable, (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop,
    (void *)SoundEmitter_Play, (void *)SoundEmitter_virtual_35, (void *)SoundEmitter_Apply3D,
};
void *QuadzillaRiderSoundEmitter_vtable[] = { /* 0x0045e2b0 */
    (void *)QuadzillaRiderSoundEmitter_typeinfo, 0, (void *)QuadzillaRiderSoundEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaRiderSoundEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying,
    (void *)SoundEmitter_HasVoice, (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity,
    (void *)SoundEmitter_Enable, (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop,
    (void *)SoundEmitter_Play, (void *)SoundEmitter_virtual_35, (void *)SoundEmitter_Apply3D,
};
void *QuadzillaCrowdReactionSoundEmitter_vtable[] = { /* 0x0045e350 */
    (void *)QuadzillaCrowdReactionSoundEmitter_typeinfo, 0, (void *)QuadzillaCrowdReactionSoundEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)QuadzillaCrowdReactionSoundEmitter_Setup, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)SoundEmitter_IsPlaying, (void *)SoundEmitter_HasVoice, (void *)SoundEmitter_SetParams,
    (void *)SoundEmitter_SetPositionVelocity, (void *)SoundEmitter_Enable, (void *)SoundEmitter_Disable,
    (void *)SoundEmitter_Stop, (void *)SoundEmitter_Play, (void *)SoundEmitter_virtual_35,
    (void *)SoundEmitter_Apply3D,
};
void *QuadzillaEngineSoundEmitter_vtable[] = { /* 0x0045e3f0 */
    (void *)QuadzillaEngineSoundEmitter_typeinfo, 0, (void *)QuadzillaEngineSoundEmitter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaEngineSoundEmitter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)QuadzillaEngineSoundEmitter_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SoundEmitter_IsPlaying,
    (void *)SoundEmitter_HasVoice, (void *)SoundEmitter_SetParams, (void *)SoundEmitter_SetPositionVelocity,
    (void *)SoundEmitter_Enable, (void *)SoundEmitter_Disable, (void *)SoundEmitter_Stop,
    (void *)QuadzillaEngineSoundEmitter_Play, (void *)SoundEmitter_virtual_35, (void *)SoundEmitter_Apply3D,
};

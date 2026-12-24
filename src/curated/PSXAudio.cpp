/* PSXAudio.cpp - curated reconstruction of TU "PSXAudio.cpp"
 * (0x14d910-0x15231f, asserts at 0x41f068). It holds the PS2 audio classes:
 * PSXSoundInterface (vtable 0x4529f0, the audio system), PSXSound (0x452980),
 * PSXMusic (0x4528d0), PSXDialogue (0x452850), PSXSoundGroup (0x4527c0) and
 * Listener (0x4527a0). MW emits their inline virtuals and the
 * ContainerList/ContainerQueue template copies at the end of the TU.
 *
 * Part 1: the sound group slot table and PSXSoundInterface
 * (0x14d910-0x14dfcf, plus its inlines 0x151930-0x15197f).
 * Part 2: PSXSound (0x14dfd0-0x14f09f, plus its inline 0x151910).
 * Part 3: PSXMusic (0x14f0a0-0x1505bf, plus its inlines 0x1518d0-0x15190f).
 * Part 4: PSXDialogue (0x1505c0-0x1510ff), PSXSoundGroup (0x151100-0x15179f),
 * Listener (0x1517a0-0x1518cf) and the template copies (0x151980-0x15231f).
 * PSXCamera.cpp follows at 0x152320.
 *
 * The readable module PSXSoundInterface.c.gen also holds 0x14d010-0x14d90f:
 * texel format conversions that call Pixtrans_internal_*. They belong to
 * the Pixtrans TU in front of this one.
 *
 * Most PSXSoundInterface slots forward to the RainbowPS2Snd driver embedded
 * at +0xc0 (curated/rainbow_ps2_snd.h), often as tail jumps. Checked
 * against the disassembly; Ghidra dropped the forwarded arguments.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/psx_audio.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/rainbow_ps2_snd.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486600 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486610 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00486620 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00486630 (not used) */

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */

extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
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
extern "C" int   snprintf(char *dst, u32 n, const char *fmt, ...);                  /* FUN_001039d0 */
extern float fabsf(float x);                                                    /* abs.s */

extern void *Mem_AllocTemp(u32 size, const char *file, int line);               /* FUN_00103c20 */
extern void  Mem_Free(void *ptr, const char *file, int line);                   /* FUN_00103df0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */

typedef struct ParameterBlock { u8 opaque[0x440]; } ParameterBlock;
extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* Parameterblocks_internal_00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* Parameterblocks_internal_00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                     /* FUN_00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */

extern void *Mem_Alloc(u32 size, const char *file, int line);                   /* FUN_00103ee0 */
extern void *Mem_Calloc(u32 count, u32 size, const char *file, int line);       /* 0x00103d80 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */

/* GameObject (GameObject.cpp) */
extern void GameObject_OnDeactivate(GameObject *self);                          /* 0x00105c90 */
extern void GameObject_OnActivate(GameObject *self);                            /* 0x00105cf0 */
extern int  GameObject_Pause(GameObject *self, int paused);                     /* 0x00106620 */

/* g_gameConfig (DAT_00404818) +0x120: the game is paused */
extern void *g_gameConfig;
#define GAME_PAUSED()   (*(s32 *)((u8 *)g_gameConfig + 0x120))

/* ContainerList and ContainerQueue copies, emitted at the end of this TU */
ContainerQueue *ContainerQueue_Int_ctor(ContainerQueue *self);                  /* 0x00151980 */
void ContainerQueue_Int_Clear(ContainerQueue *self);                            /* 0x001519a0 */
s32  ContainerQueue_Int_Pop(ContainerQueue *self);                              /* 0x00152040 */
void ContainerQueue_Int_Push(ContainerQueue *self, s32 value);                  /* 0x001520b0 */

ContainerList *ContainerList_Sound_ctor(ContainerList *self);                   /* 0x001519e0 */
int  ContainerList_Sound_Init(ContainerList *self, s32 capacity, s32 growBy);   /* 0x00151a10 */
int  ContainerList_Sound_Add(ContainerList *self, PSXSound *item);              /* 0x00151a90 */
int  ContainerList_Sound_Remove(ContainerList *self, PSXSound *item);           /* 0x00151b10 */
PSXSound *ContainerList_Sound_Get(ContainerList *self, s32 i);                  /* 0x00151b90 */
void ContainerList_Sound_Clear(ContainerList *self);                            /* 0x00151bb0 */
int  ContainerList_Sound_Grow(ContainerList *self, s32 capacity);               /* 0x00152140 */

ContainerList *ContainerList_Float_ctor(ContainerList *self);                   /* 0x00151bf0 */
int  ContainerList_Float_Init(ContainerList *self, s32 capacity, s32 growBy);   /* 0x00151c20 */
int  ContainerList_Float_Add(ContainerList *self, float item);                  /* 0x00151ca0 */
float ContainerList_Float_Get(ContainerList *self, s32 i);                      /* 0x00151d20 */
void ContainerList_Float_Sort(ContainerList *self,
                              int (*compare)(const void *, const void *));      /* 0x00151d40 */
int  ContainerList_Float_Grow(ContainerList *self, s32 capacity);               /* 0x001521e0 */


/* other classes of this TU */
PSXSoundGroup *PSXSoundGroup_ctor(PSXSoundGroup *self, PSXSoundInterface *audio, int active); /* 0x00151100 */
PSXSoundGroup *PSXSoundGroup_AssignSlot(PSXSoundGroup *self, s32 slot);         /* 0x00151250 */
void           PSXSoundGroup_DestroySound(PSXSoundGroup *self, PSXSound *sound); /* 0x00151300 */
PSXSound      *PSXSound_ctor(PSXSound *self, PSXSoundInterface *audio, PSXSoundGroup *group,
                             int active);                                     /* 0x0014dfd0 */
Listener      *Listener_ctor(Listener *self);                                   /* 0x001517a0 */
int            PSXSoundGroup_AddSound(PSXSoundGroup *self, PSXSound *sound);    /* 0x001512f0 */

static const char kFile[] = "PSXAudio.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_soundGroupSlotUsed[SOUND_GROUP_SLOTS];        /* 0x00486640 */
static const char kListFile[] = "ContainerList.h";
static const char kQueueFile[] = "ContainerQueue.h";

/* ======================================================= group slot table */

/* 0x0014d910 (128 B) frees every group slot */
void SoundGroupSlots_Clear(void)
{
    s32 i;

    for (i = 0; i < SOUND_GROUP_SLOTS; i++)
        g_soundGroupSlotUsed[i] = 0;
}

/* 0x0014d990 (76 B) takes the first free slot; -1 when all are used */
s32 SoundGroupSlots_Alloc(void)
{
    s32 i;

    for (i = 0; i < SOUND_GROUP_SLOTS; i++) {
        if (g_soundGroupSlotUsed[i] == 0) {
            g_soundGroupSlotUsed[i] = 1;
            return i;
        }
    }
    return -1;
}

/* 0x0014d9e0 (24 B) */
void SoundGroupSlots_Free(s32 slot)
{
    g_soundGroupSlotUsed[slot] = 0;
}

/* ====================================================== PSXSoundInterface */

/* 0x0014da00 (280 B) PSXSoundInterface::PSXSoundInterface (the group loop is
   unrolled 8 times in the binary) */
PSXSoundInterface *PSXSoundInterface_ctor(PSXSoundInterface *volatile self)
{
    s32 i;

    SoundInterface_ctor(&self->base);
    self->base.vptr = PSXSoundInterface_vtable;
    RainbowPS2Snd_ctor(SND_DRIVER(self));
    BIT_OF(self->base.flags, 0, 0) = 0;
    self->reverseStereo = 0;
    for (i = 0; i < SOUND_GROUP_SLOTS; i++)
        self->groups[i] = NULL;
    self->group0 = NULL;
    self->group1 = NULL;
    return self;
}

/* the interface with its embedded driver as a member (the dtor takes its
   address twice, not kept) */
typedef struct PSXSoundInterfaceView {
    u8 head[0xc0];
    u8 driver[0x10];
} PSXSoundInterfaceView;

/* 0x0014db20 (216 B) PSXSoundInterface::~PSXSoundInterface (vtable slot 0) */
PSXSoundInterface *PSXSoundInterface_dtor(PSXSoundInterface *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXSoundInterface_vtable;
        RainbowPS2Snd_StopAll((RainbowPS2Snd *)((PSXSoundInterfaceView *)self)->driver);
        BIT_OF(self->base.flags, 0, 0) = 0;
        if (self->group0 != NULL)
            if (self->group0 != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->group0, base.base.vptr, 8, void (*)(PSXSoundGroup *, short))(self->group0, 1);
        if (self->group1 != NULL)
            if (self->group1 != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->group1, base.base.vptr, 8, void (*)(PSXSoundGroup *, short))(self->group1, 1);
        RainbowPS2Snd_dtor(SND_DRIVER(self), -1);
        SoundInterface_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0014dc00 (228 B) vtable slot 1: once, starts the driver and makes the
   groups of slots 0 and 1, then selects output mode 1 */
int PSXSoundInterface_Init(PSXSoundInterface *self, s32 capacity)
{
    PSXSoundGroup *g;

    if (!(self->base.flags & 1)) {
        RainbowPS2Snd_Init(SND_DRIVER(self), capacity);
        SoundGroupSlots_Clear();
        g = (PSXSoundGroup *)Mem_New(sizeof(PSXSoundGroup), kFile, 107);
        if (g != NULL)
            g = PSXSoundGroup_ctor(g, self, 1);
        self->group0 = PSXSoundGroup_AssignSlot(g, 0);
        g = (PSXSoundGroup *)Mem_New(sizeof(PSXSoundGroup), kFile, 109);
        if (g != NULL)
            g = PSXSoundGroup_ctor(g, self, 1);
        self->group1 = PSXSoundGroup_AssignSlot(g, 1);
        VIRTUAL_CALL(self, base.vptr, 0x14, void (*)(PSXSoundInterface *, s32))(self, 1);  /* SetOutputMode */
    }
    BIT_OF(self->base.flags, 0, 0) = 1;
    return 0;
}

/* 0x0014dcf0 (128 B) vtable slot 5: volume 0-100 for target; a and b are -1
   or below 0x80. Returns 1 on success. */
int PSXSoundInterface_SetVolume(PSXSoundInterface *self, s32 target, s32 volume, s32 a, s32 b)
{
    if (volume < 0 || volume > 100)
        return 0;
    if (a != -1 && a > 127)
        return 0;
    if (b != -1 && b > 127)
        return 0;
    if (RainbowPS2Snd_SetVolume(SND_DRIVER(self), target, volume, a, b, 0) == 0)
        return 1;
    return 0;
}

/* 0x0014dd70 (44 B) vtable slot 3: mode 2 (reversed stereo) reaches the
   driver as 1, and the voices mirror their pans */
void PSXSoundInterface_SetOutputMode(PSXSoundInterface *self, s32 mode)
{
    if (mode == 2) {
        mode = 1;
        self->reverseStereo = 1;
    } else {
        self->reverseStereo = 0;
    }
    RainbowPS2Snd_SetOutputMode(SND_DRIVER(self), mode);
}

/* 0x0014dda0 (68 B) vtable slot 4 */
s32 PSXSoundInterface_GetOutputMode(PSXSoundInterface *self)
{
    s32 mode = RainbowPS2Snd_GetOutputMode(SND_DRIVER(self));

    if (mode == 1 && self->reverseStereo != 0)
        mode = 2;
    return mode;
}

/* 0x0014ddf0 (8 B, missing from the catalog) vtable slot 2: 48, the SPU2's
   voice count */
s32 PSXSoundInterface_VoiceCount(PSXSoundInterface *self)
{
    return 0x30;
}

/* 0x0014de00 (96 B) a new Listener; NULL before Init */
Listener *PSXAudio_CreateListener(void *audio)
{
    PSXSoundInterface *self = (PSXSoundInterface *)audio;
    Listener          *l;
    void              *mem;

    if (!BIT_OF(self->base.flags, 0, 0))
        return NULL;
    mem = Mem_New(sizeof(Listener), kFile, 259);
    if (mem != NULL)
        mem = (__typeof__(mem))Listener_ctor((Listener *)mem);
    l = (__typeof__(l))mem;
    if (l != NULL)
        return l;
    return NULL;
}

/* 0x0014de60 (264 B) a new voice in group, loaded through PSXSound's
   vtable slot 4. A voice that fails to load is destroyed in its group. */
PSXSound *PSXAudio_CreateSound(void *audio, void *group, const char *name, u32 flags, s32 mode,
                               void *params, s32 unused)
{
    PSXSound *sound;
    void     *mem;

    sound = (__typeof__(sound))Mem_New(sizeof(PSXSound), kFile, 281);
    if (sound != NULL)
        sound = (__typeof__(sound))PSXSound_ctor((PSXSound *)sound, (PSXSoundInterface *)audio, (PSXSoundGroup *)group, 1);
    if (sound == NULL)
        return NULL;
    if (!VIRTUAL_CALL(sound, vptr, 0x18, int (*)(PSXSound *, const char *, u32, s32, void *, s32))(
            sound, name, flags, mode, params, unused)) {
        PSXSoundGroup_DestroySound((PSXSoundGroup *)group, sound);
        return NULL;
    }
    strncpy(sound->name, name, 0x103);
    sound->name[0x103] = '\0';
    return sound;
}

/* 0x0014df70 (8 B, missing from the catalog) vtable slot 7 */
void PSXSoundInterface_virtual_7(PSXSoundInterface *self, void *arg)
{
    RainbowPS2Snd_LoadSoundNames(SND_DRIVER(self), arg);
}

/* 0x0014df80 (8 B, missing from the catalog) vtable slot 8 */
s32 PSXSoundInterface_virtual_8(PSXSoundInterface *self, const char *name)
{
    return RainbowPS2Snd_LoadStreamTable(SND_DRIVER(self), name);
}

/* 0x0014df90 (48 B, missing from the catalog) vtable slot 9 */
void PSXSoundInterface_virtual_9(PSXSoundInterface *self)
{
    RainbowPS2Snd_ClearSounds((RainbowPS2Snd *)&self->driver);
    RainbowPS2Snd_Reset((RainbowPS2Snd *)&self->driver);
}

/* 0x0014dfc0 (8 B, missing from the catalog) vtable slot 6: loads
   audio\audio.res */
s32 PSXSoundInterface_LoadResources(PSXSoundInterface *self)
{
    return RainbowPS2Snd_LoadResources(SND_DRIVER(self));
}

/* =============================================================== PSXSound */

#define DRV(s)  SND_DRIVER((s)->audio)
#define PSXSOUND_PAUSED(s) ((s)->paused != 0 || (s)->group->paused != 0)

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0014dfd0 (404 B) PSXSound::PSXSound: joins group; the fourth argument
   (1 from CreateSound) is not read. Like SoundInterface's ctor, it keeps
   this on the stack. */
PSXSound *PSXSound_ctor(PSXSound *volatile self, PSXSoundInterface *audio, PSXSoundGroup *group, int active)
{
    Sound_ctor((Sound *)self);
    self->vptr = PSXSound_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->listenerOffset);
    self->soundId = -1;
    self->handle = -1;
    self->audio = audio;
    self->group = group;
    { PSXSound * s_ = self; PSXSoundGroup_AddSound(s_->group, s_); }
    self->volume = 100;
    self->pan = 0;
    self->pitch = 0x1000;
    self->mixVolume = 100;
    self->mixPan = 0;
    self->mixPitch = 0x1000;
    self->basePitch = 0x1000;
    self->field_15c = 1.0f;
    self->dopplerPitch = 1.0f;
    self->dopplerFactor = 0.25f;
    self->field_188 = 0;
    self->position = g_vec_00486600;
    self->field_180 = 0;
    self->field_184 = 0;
    self->playing = 0;
    self->paused = 0;
    self->listenerOffset = g_vec_00486600;
    self->stream = 0;
    self->stereo = 0;
    self->loop = 0;
    self->field_1c0 = 0;
    self->playTime = 0.0f;
    self->duration = 0.0f;
    self->streamId = -1;
    self->sampleIndex = -1;
    strcpy(self->name, "");                 /* 0x41f078 */
    return self;
}

/* 0x0014e170 (148 B) PSXSound::~PSXSound (vtable slot 0): a stream (created
   with SOUND_CREATE_STREAM alone) is stopped first */
PSXSound *PSXSound_dtor(PSXSound *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXSound_vtable;
        if (self->createFlags == SOUND_CREATE_STREAM && self->handle >= 0)
            RainbowPS2Snd_StopVoice(DRV(self), self->handle, self->stereo, 0);
        Sound_dtor((Sound *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0014e210 (512 B) vtable slot 4: name becomes audio\<name>.vag (the left
   channel <name>l.vag for stereo) and is registered with the driver, to be
   loaded on first use; a stream is opened at once. mode, params and unused
   are not read on the PS2. */
int PSXSound_Load(PSXSound *self, const char *name, u32 flags, s32 mode, void *params, s32 unused)
{
    char  path[0x80];
    char *dot;

    self->createFlags = flags;
    if (strcmp(name, "") == 0)
        return 0;
    if (flags & SOUND_CREATE_LOOP)
        self->loop = 1;
    if (flags & SOUND_CREATE_STEREO)
        self->stereo = 1;
    if (flags & SOUND_CREATE_STREAM)
        self->stream = 1;
    strcat(self->name, name);
    if (self->stereo == 0) {
        dot = strrchr(self->name, '.');     /* inlined backwards scan */
        if (dot != NULL)
            strcpy(dot, ".vag");
        else
            strcat(self->name, ".vag");
    }
    if (self->stream != 0) {
        if (!RainbowPS2Snd_OpenStream(DRV(self), self->name, &self->streamId))
            return 0;
        self->duration = RainbowPS2Snd_StreamDuration(DRV(self), self->streamId);
        self->basePitch = RainbowPS2Snd_StreamPitch(DRV(self), self->streamId);
        self->pitch = self->basePitch;
    } else {
        snprintf(path, 0x80, "%s%s", "audio\\", self->name);
        if (self->stereo != 0)
            strcat(path, "l.vag");
        self->sampleIndex = RainbowPS2Snd_RegisterSample(DRV(self), path);
        RainbowPS2Snd_AcquireSample(DRV(self), self->sampleIndex);
        RainbowPS2Snd_AttachSample(DRV(self), self->sampleIndex, self);
    }
    return 1;
}

/* 0x0014e410 (268 B) loads the sample into the driver (called by
   RainbowPS2Snd's resource loader). A stereo name loses the character in
   front of its extension (the "l" of "l.vag"); with no extension the
   original writes to address -1. */
int PSXSound_LoadSample(PSXSound *self, const char *name)
{
    char  path[0x80];
    char *dot;

    strcpy(path, name);
    if (self->stereo != 0) {
        dot = strrchr(path, '.');           /* inlined backwards scan */
        strcpy(dot - 1, "");
    }
    self->soundId = RainbowPS2Snd_LoadSample(DRV(self), path, self->group->base.slot, self->loop,
                                             self->stereo, self->stream);
    if ((self->soundId >= 0) != false) {
        self->duration = RainbowPS2Snd_SampleDuration(DRV(self), self->soundId);
        self->basePitch = RainbowPS2Snd_SamplePitch(DRV(self), self->soundId);
        self->mixPitch = self->pitch = self->basePitch;
    }
    return 1;
}

void PSXSound_EnsureLoaded(PSXSound *self);

/* 0x0014e520 (488 B) vtable slot 5: flags bit0 restarts a playing voice,
   bit1 sends a sample's start at once (not queued), bit2 keeps the last 3D
   mix (else the mix restarts from the base volume, pan and pitch) */
int PSXSound_Play(PSXSound *self, u32 flags)
{
    float length;
    u32 now = flags & 2;

    PSXSound_EnsureLoaded(self);
    if (self->soundId < 0 && self->stream == 0)
        return 0;
    if ((flags & 1) && VIRTUAL_CALL(self, vptr, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(self))
        VIRTUAL_CALL(self, vptr, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(self, 0);
    if (self->stream != 0) {
        if (flags & 4) {
            self->handle = RainbowPS2Snd_PlayStream(DRV(self), self->name, &length, self->group->base.slot,
                                                    self->stereo, self->loop, self->mixVolume,
                                                    self->mixPan, self->mixPitch, self->streamId);
        } else {
            self->handle = RainbowPS2Snd_PlayStream(DRV(self), self->name, &length, self->group->base.slot,
                                                    self->stereo, self->loop, self->volume, self->pan,
                                                    self->pitch, self->streamId);
            self->mixPitch = self->pitch;
            self->mixVolume = self->volume;
            self->mixPan = self->pan;
        }
    } else if (flags & 4) {
        self->handle = RainbowPS2Snd_PlaySample(DRV(self), self->soundId, self->stereo, self->stream,
                                                self->loop, self->mixVolume, self->mixPan,
                                                self->mixPitch, now);
    } else {
        self->handle = RainbowPS2Snd_PlaySample(DRV(self), self->soundId, self->stereo, self->stream,
                                                self->loop, self->volume, self->pan,
                                                self->pitch, now);
        self->mixPitch = self->pitch;
        self->mixVolume = self->volume;
        self->mixPan = self->pan;
    }
    if (self->handle < 0)
        return 0;
    self->playTime = 0.0f;
    self->playing = 1;
    return 1;
}

/* 0x0014e710 (208 B) vtable slot 18: Pause(1) pauses a voice that is not
   paused (neither itself nor its group); Pause(0) resumes one that is */
int PSXSound_Pause(PSXSound *self, int pause)
{
    s32 h = self->handle;

    if (h == -1)
        return 0;
    if (pause != 0 && (self->paused != 0 || self->group->paused != 0))
        return 1;
    if (pause == 0 && (self->paused == 0 || self->group->paused == 0))
        return 1;
    if (pause != 0) {
        RainbowPS2Snd_TogglePause(DRV(self), h);
        self->paused = 1;
    } else {
        RainbowPS2Snd_TogglePause(DRV(self), h);
        self->paused = 0;
    }
    return 1;
}

/* 0x0014e7e0 (144 B) vtable slot 6 */
int PSXSound_Stop(PSXSound *self, s32 arg)
{
    if (self->handle == -1)
        return 1;
    if (!VIRTUAL_CALL(self, vptr, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(self)) {
        self->handle = -1;
        return 1;
    }
    RainbowPS2Snd_StopVoice(DRV(self), self->handle, self->stereo, arg);
    self->playTime = 0.0f;
    self->handle = -1;
    self->playing = 0;
    return 1;
}

/* 0x0014e870 (64 B) vtable slot 7 */
int PSXSound_IsPlaying(PSXSound *self)
{
    if (self->handle == -1)
        return 0;
    return RainbowPS2Snd_VoiceState(DRV(self), self->handle) == 1;
}

/* 0x0014e8b0 (160 B) vtable slot 9: the applied volume, sent to a playing
   voice */
int PSXSound_SetMixVolume(PSXSound *self, s32 volume)
{
    if (volume < 0 || volume > 100) {
        volume = (0 > volume) ? 0 : volume;
        volume = (volume < 100) ? volume : 100;
    }
    self->mixVolume = volume;
    if (VIRTUAL_CALL(self, vptr, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(self) && self->handle >= 0)
        RainbowPS2Snd_SetVoiceVolume(DRV(self), self->handle, self->stereo, self->mixVolume, 0, 0);
    return 1;
}

/* 0x0014e950 (72 B) vtable slot 12: the base volume, for the next Play */
int PSXSound_SetVolume(PSXSound *self, s32 volume)
{
    if (volume < 0 || volume > 100) {
        volume = (0 > volume) ? 0 : volume;
        volume = (volume < 100) ? volume : 100;
    }
    self->volume = volume;
    return 1;
}

/* 0x0014e9a0 (116 B) vtable slot 16: the applied volume, reached over
   fadeMs */
int PSXSound_SetMixVolumeFade(PSXSound *self, s32 volume, s32 fadeMs, s32 x)
{
    if (self->handle == -1)
        return 0;
    if (RainbowPS2Snd_SetVoiceVolume(DRV(self), self->handle, self->stereo, volume, x, fadeMs) == 0) {
        self->mixVolume = volume;
        return 1;
    }
    return 0;
}

/* 0x0014ea20 (120 B) vtable slot 10: the applied pan (degrees), mirrored
   for reversed stereo */
int PSXSound_SetMixPan(PSXSound *self, s32 angle)
{
    if (!(self->audio->reverseStereo == 0))
        self->mixPan = 360 - angle;
    else
        self->mixPan = angle;
    if (VIRTUAL_CALL(self, vptr, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(self) && self->handle >= 0)
        RainbowPS2Snd_SetVoicePan(DRV(self), self->handle, self->mixPan);
    return 1;
}

/* 0x0014eaa0 (40 B) vtable slot 13: the base pan, for the next Play */
int PSXSound_SetPan(PSXSound *self, s32 angle)
{
    if (!(self->audio->reverseStereo == 0))
        self->pan = 360 - angle;
    else
        self->pan = angle;
    return 1;
}

/* 0x0014ead0 (168 B) vtable slot 8: the applied pitch (< 0x4000), at once;
   refused while paused */
int PSXSound_SetPitchNow(PSXSound *self, u32 pitch)
{
    if (pitch > 16383)
        return 0;
    if (PSXSOUND_PAUSED(self))
        return 0;
    if (VIRTUAL_CALL(self, vptr, SOUND_SLOT_IS_PLAYING, int (*)(PSXSound *))(self) && self->handle >= 0)
        RainbowPS2Snd_SetVoicePitch(DRV(self), self->handle, pitch, 0, 0);
    self->mixPitch = pitch;
    return 1;
}

/* 0x0014eb80 (36 B) vtable slot 14: the base pitch, for the next Play */
int PSXSound_SetPitch(PSXSound *self, u32 pitch)
{
    if (pitch > 0x3fff)
        return 0;
    self->pitch = pitch;
    return 1;
}

/* 0x0014ebb0 (32 B) the applied mix back to the base values */
int PSXSound_ResetMix(PSXSound *self)
{
    self->mixVolume = self->volume;
    self->mixPan = self->pan;
    self->mixPitch = self->pitch;
    return 1;
}

/* 0x0014ebd0 (364 B) vtable slot 15: the Doppler-shifted pitch (doppler in
   ft/s, 1125 ft/s being the speed of sound), and the offset to the
   listener. The smoothing state it keeps stores the difference instead of
   the pitch when the change is small (original bug), and is not what is
   sent. */
int PSXSound_ApplyDoppler(PSXSound *self, const Vec4 *listenerPos, s32 doppler)
{
    static s32 s_lastPitch = 0;             /* 0x004866a8, set on first use */
    Vec4 d;
    s32 target;

    if (PSXSOUND_PAUSED(self))
        return 0;
    d.x = listenerPos->x - self->position.x;
    d.y = listenerPos->y - self->position.y;
    d.z = listenerPos->z - self->position.z;
    d.w = 1.0f;
    target = (s32)(self->field_15c * ((float)self->pitch * (1.0f + (float)doppler / 1125.0f)));
    if (s_lastPitch < target) {
        if (target - s_lastPitch > 5)
            s_lastPitch += 5;
        else
            s_lastPitch = target - s_lastPitch;
    } else if (target < s_lastPitch) {
        if (target - s_lastPitch < -5)
            s_lastPitch -= 5;
        else
            s_lastPitch = target - s_lastPitch;
    } else {
        s_lastPitch = target;
    }
    RainbowPS2Snd_SetVoicePitch(DRV(self), self->handle, target, 0, 0);
    self->listenerOffset = d;
    return 1;
}

/* the larger and the smaller of two ints (inlined) */
static inline s32 MaxS32(s32 a, s32 b)
{
    return (b > a) ? b : a;
}

static inline s32 MinS32(s32 a, s32 b)
{
    return (a < b) ? a : b;
}

/* 0x0014ed40 (532 B) vtable slot 23: applies Sound3D_Compute's mix: volume
   percent of the base volume, pan from the angle (mirrored for reversed
   stereo), and pitch shifted by doppler (speeds under 0.01 x are dropped) */
int PSXSound_Apply3D(PSXSound *self, s32 volume, s32 angle, const Vec4 *listenerPos, s32 doppler)
{
    V4 d = *(V4 *)listenerPos - *(V4 *)&self->position;
    float shift;
    s32   pitch;

    if (PSXSOUND_PAUSED(self))
        return 0;
    if (volume < 0 || volume > 100)
        volume = MinS32(MaxS32(volume, 0), 100);
    self->mixVolume = self->volume * volume / 100;
    if (self->audio->reverseStereo != 0)
        self->mixPan = 360 - angle;
    else
        self->mixPan = angle;
    if (angle < -360 || angle > 360)
        return 0;
    shift = self->dopplerFactor * ((float)doppler / 1125.0f);
    if (FABSF(shift) < 0.01f)
        shift = 0.0f;
    self->dopplerPitch = shift + 1.0f;
    pitch = (s32)(self->field_15c * ((float)self->mixPitch * self->dopplerPitch));
    *(V4 *)&self->listenerOffset = d;
    if (pitch < -1 || pitch > 0x3fff)
        return 0;
    if (self->handle >= 0)
        return RainbowPS2Snd_SetVoiceMix(DRV(self), self->handle, self->mixVolume, self->mixPan, pitch,
                                         0, 0, 0, 0, 0);
    return 1;
}

/* 0x0014ef60 (8 B, missing from the catalog) vtable slot 22: not on the PS2 */
int PSXSound_SetMinMaxDistance(PSXSound *self, float minDistance, float maxDistance)
{
    return 0;
}

/* 0x0014ef70 (8 B, missing from the catalog) vtable slot 21: not on the PS2 */
int PSXSound_SetVelocity(PSXSound *self, const Vec4 *velocity)
{
    return 0;
}

/* 0x0014ef80 (40 B, missing from the catalog) vtable slot 19 */
int PSXSound_AddPlayTime(PSXSound *self, float dt)
{
    if (self->handle >= 0)
        self->playTime = self->playTime + dt;
    return 1;
}

/* 0x0014efb0 (40 B) vtable slot 11 */
s32 PSXSound_GetVolume(PSXSound *self)
{
    PSXSound_EnsureLoaded(self);
    return self->volume;
}

/* 0x0014efe0 (40 B) vtable slot 17 */
s32 PSXSound_GetBasePitch(PSXSound *self)
{
    PSXSound_EnsureLoaded(self);
    return self->basePitch;
}

/* 0x0014f010 (132 B) resolves the registered sample on first use */
void PSXSound_EnsureLoaded(PSXSound *self)
{
    if (self->soundId < 0 && self->stream == 0) {
        self->soundId = RainbowPS2Snd_SampleSound(DRV(self), self->sampleIndex);
        if (self->soundId >= 0) {
            self->duration = RainbowPS2Snd_SampleDuration(DRV(self), self->soundId);
            self->basePitch = RainbowPS2Snd_SamplePitch(DRV(self), self->soundId);
            self->mixPitch = self->pitch = self->basePitch;
        }
    }
}

/* =============================================================== PSXMusic */

#define MUSIC_CALL(m, slot, T)  VIRTUAL_CALL((m), base.base.vptr, (slot), T)

/* 0x0014f0a0 (444 B) PSXMusic::PSXMusic: idle, no tracks */
PSXMusic *PSXMusic_ctor(PSXMusic *volatile self, PSXSoundInterface *audio, PSXSoundGroup *group, int active)
{
    Music_ctor(&self->base, active);
    self->base.base.vptr = PSXMusic_vtable;
    ContainerList_Int_ctor(&self->history);
    ContainerList_Int_ctor(&self->playlist);
    self->group = group;
    self->audio = audio;
    self->mode = MUSIC_IDLE;
    ContainerList_Int_Init(&self->history, 1, 0x10);
    ContainerList_Int_Init(&self->playlist, 1, 0x10);
    self->tracks = NULL;
    self->handle = -1;
    self->field_74 = -1;
    self->trackLength = 0.0f;
    self->elapsed = 0.0f;
    self->base.currentTrack = 0;
    self->fadeTimer = 0.0f;
    self->fadeTime = 0.0f;
    BIT_OF(self->flags, 0, 0) = 0;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 0;
    BIT_OF(self->flags, 0, 3) = 0;
    BIT_OF(self->flags, 0, 4) = 0;
    BIT_OF(self->flags, 0, 5) = 0;
    BIT_OF(self->flags, 0, 6) = 0;
    self->hardPause = 0;
    return self;
}

/* 0x0014f260 (84 B) a ContainerList deleting destructor, out of line;
   nothing references it */
ContainerList *ContainerList_dtor_0014f260(ContainerList *self, short flag)
{
    if (self != NULL) {
        Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0014f2c0 (200 B) PSXMusic::~PSXMusic (vtable slot 0) */
PSXMusic *PSXMusic_dtor(PSXMusic *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXMusic_vtable;
        if (self->handle >= 0)
            RainbowPS2Snd_StopVoice(SND_DRIVER(self->audio), self->handle, 1, 1);
        if (self->tracks != NULL)
            Mem_Free(self->tracks, kFile, 1258);
        if (&self->playlist != NULL)             /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->playlist.items);
        if (&self->history != NULL)
            Mem_FreeUntagged(self->history.items);
        Music_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0014f390 (228 B) vtable slot 27: songs song01.vag .. song<count>.vag,
   all in the playlist */
PSXMusic *PSXMusic_LoadNumberedTracks(PSXMusic *self, s32 count)
{
    MusicTrack *t;
    s32         i;

    self->base.trackCount = count;
    self->tracks = (MusicTrack *)Mem_AllocTemp(self->base.trackCount * sizeof(MusicTrack), kFile,
                                               1268);
    for (i = 1; i <= self->base.trackCount; i++) {
        snprintf(self->tracks[i - 1].name, 0x104, "song%02d.vag", i);
        t = &self->tracks[i - 1];
        RainbowPS2Snd_OpenStream(SND_DRIVER(self->audio), t->name, &t->streamId);
        ContainerList_Int_Add(&self->playlist, i - 1);
    }
    BIT_OF(self->flags, 0, 0) = 1;
    return self;
}

/* 0x0014f480 (392 B) vtable slot 28: [Songs] NumberOfSongs, then
   [Song <n>] FileName (SampleRate and Size are read but unused); all go in
   the playlist */
PSXMusic *PSXMusic_LoadTrackList(PSXMusic *self, const char *file)
{
    char           section[0x40];
    ParameterBlock pb;
    s32            rate, size, i;
    MusicTrack    *t;

    ParameterBlock_ctor(&pb);
    ParameterBlock_Open(&pb, file, 0);
    if (ParameterBlock_SelectSection(&pb, "Songs")) {
        ParameterBlock_GetInt(&pb, "NumberOfSongs", 0, &self->base.trackCount);
        self->tracks = (MusicTrack *)Mem_AllocTemp(self->base.trackCount * sizeof(MusicTrack),
                                                   kFile, 1293);
        for (i = 1; i <= self->base.trackCount; i++) {
            snprintf(section, 0x32, "Song %d", i);
            ParameterBlock_SelectSection(&pb, section);
            ParameterBlock_GetString(&pb, "FileName", "", self->tracks[i - 1].name, -1);
            ParameterBlock_GetInt(&pb, "SampleRate", 0, &rate);
            ParameterBlock_GetInt(&pb, "Size", 0, &size);
            t = &self->tracks[i - 1];
            RainbowPS2Snd_OpenStream(SND_DRIVER(self->audio), t->name, &t->streamId);
            ContainerList_Int_Add(&self->playlist, i - 1);
        }
    }
    BIT_OF(self->flags, 0, 0) = 1;
    ParameterBlock_dtor(&pb, -1);
    return self;
}

/* 0x0014f610 (264 B) vtable slot 29: songs from descriptors; those with
   flags bit0 go in the playlist */
PSXMusic *PSXMusic_SetTracks(PSXMusic *self, MusicTrackDesc **descs, s32 count)
{
    MusicTrack *t;
    s32         i;

    self->base.trackCount = count;
    self->tracks = (MusicTrack *)Mem_AllocTemp(self->base.trackCount * sizeof(MusicTrack), kFile,
                                               1316);
    for (i = 0; i < self->base.trackCount; i++) {
        strcpy(self->tracks[i].name, descs[i]->name);
        t = &self->tracks[i];
        RainbowPS2Snd_OpenStream(SND_DRIVER(self->audio), t->name, &t->streamId);
        if (descs[i]->flags & 1)
            ContainerList_Int_Add(&self->playlist, i);
    }
    BIT_OF(self->flags, 0, 0) = 1;
    return self;
}

int PSXMusic_CanPlay(PSXMusic *self, s32 track, int force);

/* 0x0014f720 (328 B) starts the stream of track (looping in MUSIC_LOOP)
   unless a song is already playing */
int PSXMusic_StartTrack(PSXMusic *self, s32 track, int force)
{
    if (!(!PSXMusic_CanPlay(self, track, force))) {
        if (track == -1)
            track = self->base.currentTrack;
        if (!(self->handle >= 0)) {
            self->handle = RainbowPS2Snd_PlayStream(SND_DRIVER(self->audio), self->tracks[track].name,
                                                    &self->trackLength, self->group->base.slot, 1,
                                                    self->mode == MUSIC_LOOP ? 1 : 0, -1, -1, -1,
                                                    self->tracks[track].streamId);
            if (self->handle < 0) {
                BIT_OF(self->flags, 0, 3) = 0;
                BIT_OF(self->flags, 0, 1) = 0;
                return 0;
            }
            BIT_OF(self->flags, 0, 3) = 1;
            self->elapsed = 0.0f;
            BIT_OF(self->flags, 0, 1) = 1;
            self->base.currentTrack = track;
            return 1;
        }
    }
    return 0;
}

/* 0x0014f870 (88 B) loaded, idle (or forced) and track in range */
int PSXMusic_CanPlay(PSXMusic *self, s32 track, int force)
{
    if (!(self->flags & MUSICF_LOADED))
        return 0;
    if (self->handle >= 0 && force == 0)
        return 0;
    if (!(track < 0))
        return !(track >= self->base.trackCount) ? 1 : 0;
    return 0;
}

/* 0x0014f8d0 (800 B) vtable slot 33: with no fade time, stops at once and
   goes idle. Otherwise it fades out, over at most what is left of the song
   (or later, once a repeated song has started). */
int PSXMusic_Stop(PSXMusic *self, float fade)
{
    float left;

    if (!BIT_OF(self->flags, 0, 0))
        return 0;
    if (self->handle != -1) {
        if (fade <= 0.0f) {
            RainbowPS2Snd_StopVoice(SND_DRIVER(self->audio), self->handle, 1, 1);
            self->handle = -1;
            BIT_OF(self->flags, 0, 1) = 0;
            BIT_OF(self->flags, 0, 3) = 0;
            BIT_OF(self->flags, 0, 5) = 0;
            BIT_OF(self->flags, 0, 4) = 0;
            self->fadeTimer = 0.0f;
            self->fadeTime = 0.0f;
            self->elapsed = 0.0f;
            self->mode = MUSIC_IDLE;
            return 1;
        }
        if (self->mode == MUSIC_LOOP) {
            BIT_OF(self->flags, 0, 5) = 1;
            self->fadeTimer = 0.35f + fade;
            self->fadeTime = fade;
            MUSIC_CALL(self, MUSIC_SLOT_FADE_VOLUME, int (*)(PSXMusic *, s32, s32, float))(self, 0, 0, fade);
            return 1;
        }
        left = self->trackLength - self->elapsed;
        if (left < fade) {
            if (self->mode == MUSIC_REPEAT) {
                if (self->trackLength < fade) {
                    BIT_OF(self->flags, 0, 4) = 1;
                    self->fadeTimer = 0.9f * self->trackLength;
                    self->fadeTime = 0.8f * self->trackLength;
                    return 1;
                }
                if (left < 0.66f * fade) {
                    BIT_OF(self->flags, 0, 4) = 1;
                    self->fadeTimer = 0.25f + fade;
                    self->fadeTime = fade;
                    return 1;
                }
                BIT_OF(self->flags, 0, 5) = 1;
                self->fadeTimer = 0.9f * left;
                self->fadeTime = 0.8f * left;
                MUSIC_CALL(self, MUSIC_SLOT_FADE_VOLUME, int (*)(PSXMusic *, s32, s32, float))(self, 0, 0, self->fadeTime);
                return 1;
            }
            BIT_OF(self->flags, 0, 5) = 1;
            self->fadeTimer = 0.9f * left;
            self->fadeTime = 0.8f * left;
            MUSIC_CALL(self, MUSIC_SLOT_FADE_VOLUME, int (*)(PSXMusic *, s32, s32, float))(self, 0, 0, self->fadeTime);
            return 1;
        }
        BIT_OF(self->flags, 0, 5) = 1;
        self->fadeTimer = 0.25f + fade;
        self->fadeTime = fade;
        MUSIC_CALL(self, MUSIC_SLOT_FADE_VOLUME, int (*)(PSXMusic *, s32, s32, float))(self, 0, 0, fade);
        return 1;
    }
    return 0;
}

/* 0x0014fbf0 (332 B) vtable slot 18: without a song only the flag changes
   (and 0 is returned) */
int PSXMusic_Pause(PSXMusic *self, int pause)
{
    if (!BIT_OF(self->flags, 0, 0)) {
        BIT_OF(self->flags, 0, 2) = pause;
        return 0;
    }
    if (self->handle == -1) {
        BIT_OF(self->flags, 0, 2) = pause;
        return 0;
    }
    if (pause != 0) {
        if (BIT_OF(self->flags, 0, 2))
            return 1;
        if (self->hardPause != 0)
            RainbowPS2Snd_SetPaused(SND_DRIVER(self->audio), self->handle, pause);
        else
            RainbowPS2Snd_TogglePause(SND_DRIVER(self->audio), self->handle);
        return BIT_OF(self->flags, 0, 2) = 1;
    }
    if (!(BIT_OF(self->flags, 0, 2)))
        return 1;
    if (self->hardPause != 0)
        RainbowPS2Snd_SetPaused(SND_DRIVER(self->audio), self->handle, pause);
    else
        RainbowPS2Snd_TogglePause(SND_DRIVER(self->audio), self->handle);
    BIT_OF(self->flags, 0, 2) = 0;
    return 1;
}

/* 0x0014fd40 (56 B) Pause through the driver's other pause call (game code
   uses it) */
void PSXMusic_PauseHard(PSXMusic *self, int pause)
{
    self->hardPause = 1;
    MUSIC_CALL(self, MUSIC_SLOT_PAUSE, int (*)(PSXMusic *, int))(self, pause);
    self->hardPause = 0;
}

/* 0x0014fd80 (124 B) vtable slot 30 */
int PSXMusic_PlayOnce(PSXMusic *self, s32 track, int stopFirst)
{
    if (stopFirst)
        MUSIC_CALL(self, MUSIC_SLOT_STOP, int (*)(PSXMusic *, float))(self, 0.0f);
    self->mode = MUSIC_ONCE;
    if (!(PSXMusic_StartTrack(self, track, stopFirst) != 0))
        return 0;
    return 1;
}

/* 0x0014fe00 (124 B) vtable slot 31 */
int PSXMusic_PlayRepeat(PSXMusic *self, s32 track, int stopFirst)
{
    if (stopFirst)
        MUSIC_CALL(self, MUSIC_SLOT_STOP, int (*)(PSXMusic *, float))(self, 0.0f);
    self->mode = MUSIC_REPEAT;
    if (!(PSXMusic_StartTrack(self, track, stopFirst) != 0))
        return 0;
    return 1;
}

/* 0x0014fe80 (124 B) vtable slot 32 */
int PSXMusic_PlayLoop(PSXMusic *self, s32 track, int stopFirst)
{
    if (stopFirst)
        MUSIC_CALL(self, MUSIC_SLOT_STOP, int (*)(PSXMusic *, float))(self, 0.0f);
    self->mode = MUSIC_LOOP;
    if (!(PSXMusic_StartTrack(self, track, stopFirst) != 0))
        return 0;
    return 1;
}

/* 0x0014ff00 (496 B) vtable slot 38: shuffle; picks a playlist track that
   is not the current one and has not played since the history was last
   full (then starts it if start). Returns the track. */
s32 PSXMusic_PlayRandom(PSXMusic *self, int start)
{
    s32 n, track, r;

    if (self->playlist.count == 0)
        return 0;
    self->mode = MUSIC_SHUFFLE;
    if (!(self->flags & MUSICF_LOADED))
        return 0;
    n = self->playlist.count - 1;
    SEED_RANDOM_ONCE();
    r = (s32)((float)(n + 1) * (4.656613e-10f * (float)rand()));
    track = ContainerList_Int_Get(&self->playlist, r);
    if (self->playlist.count > 1) {
        if (self->history.count == self->playlist.count)
            ContainerList_Int_Clear(&self->history);
        while (track == self->base.currentTrack || !ContainerList_Int_AddUnique(&self->history, track)) {
            r = (r + 1) % self->playlist.count;
            track = ContainerList_Int_Get(&self->playlist, r);
        }
    }
    if (start != 0 && !PSXMusic_StartTrack(self, track, 1))
        ContainerList_Int_Remove(&self->history, track);
    return track;
}

/* 0x001500f0 (8 B) a jump to the history's Clear */
void PSXMusic_ClearHistory(PSXMusic *self)
{
    ContainerList_Int_Clear(&self->history);
}

/* 0x00150100 (220 B) vtable slot 40: plays track next (now, or on the next
   Tick), then goes on shuffling */
int PSXMusic_QueueTrack(PSXMusic *self, s32 track, int now)
{
    if (self->playlist.count == 0)
        return 0;
    if (!(self->flags & MUSICF_LOADED))
        return 0;
    if (self->history.count > 0)
        ContainerList_Int_Clear(&self->history);
    ContainerList_Int_AddUnique(&self->history, track);
    if (now != 0) {
        if (!MUSIC_CALL(self, MUSIC_SLOT_PLAY_ONCE, int (*)(PSXMusic *, s32, int))(self, track, 1)) {
            self->mode = MUSIC_QUEUED;
            ContainerList_Int_Remove(&self->history, track);
            self->base.currentTrack = track;
        } else {
            self->mode = MUSIC_SHUFFLE;
        }
    } else {
        self->mode = MUSIC_QUEUED;
        self->base.currentTrack = track;
    }
    return 1;
}

/* 0x001501e0 (764 B) vtable slot 12: counts the song time, runs the fades,
   and when a song ends moves on according to the mode */
int PSXMusic_Tick(PSXMusic *self, float dt)
{
    u8 f;

    DIntr();                                /* an empty critical section */
    EIntr();
    if (BIT_OF(self->flags, 0, 1) && !BIT_OF(self->flags, 0, 2))
        self->elapsed = self->elapsed + dt;
    if (BIT_OF(self->flags, 0, 5)) {
        self->fadeTimer = self->fadeTimer - dt;
        if (self->fadeTimer <= 0.0f)
            MUSIC_CALL(self, MUSIC_SLOT_STOP, int (*)(PSXMusic *, float))(self, 0.0f);
    }
    if (BIT_OF(self->flags, 0, 4) && BIT_OF(self->flags, 0, 3)) {
        BIT_OF(self->flags, 0, 5) = 1;
        BIT_OF(self->flags, 0, 4) = 0;
        MUSIC_CALL(self, MUSIC_SLOT_FADE_VOLUME, int (*)(PSXMusic *, s32, s32, float))(
            self, 0, 0, self->fadeTime);
    }
    BIT_OF(self->flags, 0, 3) = 0;
    if (BIT_OF(self->flags, 0, 1) && self->handle >= 0 &&
        RainbowPS2Snd_VoiceState(SND_DRIVER(self->audio), self->handle) == 0) {
        self->elapsed = 0.0f;
        BIT_OF(self->flags, 0, 1) = 0;
        self->handle = -1;
        BIT_OF(self->flags, 0, 3) = 0;
        if (self->mode == MUSIC_SHUFFLE)
            MUSIC_CALL(self, MUSIC_SLOT_PLAY_RANDOM, s32 (*)(PSXMusic *, int))(self, 1);
        if (self->mode == MUSIC_REPEAT)
            MUSIC_CALL(self, MUSIC_SLOT_PLAY_REPEAT, int (*)(PSXMusic *, s32, int))(
                self, self->base.currentTrack, 1);
        if (self->mode == MUSIC_ONCE)
            self->mode = MUSIC_IDLE;
    }
    if (!BIT_OF(self->flags, 0, 1) && self->mode == MUSIC_SHUFFLE) {
        if (!(BIT_OF(self->flags, 0, 5)))
            MUSIC_CALL(self, MUSIC_SLOT_PLAY_RANDOM, s32 (*)(PSXMusic *, int))(self, 1);
        else
            self->mode = MUSIC_ONCE;
    } else if (!BIT_OF(self->flags, 0, 1) && self->mode == MUSIC_QUEUED) {
        if (PSXMusic_StartTrack(self, self->base.currentTrack, 1)) {
            ContainerList_Int_AddUnique(&self->history, self->base.currentTrack);
            self->mode = MUSIC_SHUFFLE;
        }
    } else if (!BIT_OF(self->flags, 0, 1) && self->mode == MUSIC_REPEAT &&
               self->base.currentTrack >= 0) {
        if (!(BIT_OF(self->flags, 0, 5)))
            MUSIC_CALL(self, MUSIC_SLOT_PLAY_REPEAT, int (*)(PSXMusic *, s32, int))(
                self, self->base.currentTrack, 1);
        else
            self->mode = MUSIC_ONCE;
    }
    return 1;
}

/* 0x001504e0 (92 B) vtable slot 36: volume over seconds (sent in ms) */
int PSXMusic_FadeVolume(PSXMusic *self, float seconds, s32 volume, s32 x)
{
    if (self->handle == -1)
        return 0;
    return RainbowPS2Snd_SetVoiceVolume(SND_DRIVER(self->audio), self->handle, 1, volume, x,
                                        (s32)(seconds * 1000.0f)) == 0;
}

/* 0x00150540 (120 B) vtable slot 35: replaces the playlist (and resets the
   history) */
void PSXMusic_SetPlaylist(PSXMusic *self, ContainerList *tracks)
{
    s32 i;

    ContainerList_Int_Clear(&self->playlist);
    PSXMusic_ClearHistory(self);
    for (i = 0; i < tracks->count; i++)
        ContainerList_Int_Add(&self->playlist, ContainerList_Int_Get(tracks, i));
}

/* ============================================================= PSXDialogue */

/* 0x001505c0 (60 B) DialogueLine::DialogueLine */
DialogueLine *DialogueLine_ctor(DialogueLine *volatile self)
{
    ContainerList_Float_ctor(&self->cues);
    ContainerList_Float_Init(&self->cues, 1, 0x10);
    return self;
}

/* 0x00150600 (96 B) DialogueLine::~DialogueLine */
DialogueLine *DialogueLine_dtor(DialogueLine *self, short flag)
{
    if (self != NULL) {
        if (&self->cues != NULL)                            /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->cues.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00150660 (368 B) PSXDialogue::PSXDialogue: no lines until LoadLines */
PSXDialogue *PSXDialogue_ctor(PSXDialogue *volatile self, PSXSoundInterface *audio, PSXSoundGroup *group,
                              int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = PSXDialogue_vtable;
    ContainerQueue_Int_ctor(&self->queue);
    self->group = group;
    self->audio = audio;
    self->lines = NULL;
    self->handle = -1;
    self->lineLength = 0.0f;
    self->elapsed = 0.0f;
    BIT_OF(self->flags, 0, 0) = 0;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 0;
    BIT_OF(self->flags, 0, 3) = 0;
    BIT_OF(self->flags, 0, 4) = 0;
    BIT_OF(self->flags, 0, 5) = 0;
    self->hardPause = 0;
    self->currentLine = -1;
    self->lineCount = 0;
    ContainerQueue_Int_Clear(&self->queue);
    self->cueCallback = NULL;
    self->cueIndex = -1;
    return self;
}

/* 0x001507d0 (260 B) PSXDialogue::~PSXDialogue (vtable slot 0) */
PSXDialogue *PSXDialogue_dtor(PSXDialogue *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = PSXDialogue_vtable;
        if (self->handle >= 0)
            RainbowPS2Snd_StopVoice(SND_DRIVER(self->audio), self->handle, 0, 1);
        if (self->lines != NULL) {
            for (i = 0; i < self->lineCount; i++)
                DialogueLine_dtor(self->lines[i], 1);       /* delete lines[i] */
            Mem_Free(self->lines, kFile, 1894);
        }
        if (&self->queue != NULL)                           /* ~ContainerQueue, inlined */
            ContainerQueue_Int_Clear(&self->queue);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001508e0 (312 B) opens count streams <prefix>lines1\line001.vag ..;
   lines 20 and up are in lines20\ */
PSXDialogue *PSXDialogue_LoadLines(PSXDialogue *self, s32 count, const char *prefix)
{
    DialogueLine *line;
    void         *mem;
    s32           i;

    self->lineCount = count;
    self->lines = (DialogueLine **)Mem_Calloc(self->lineCount, sizeof(DialogueLine *), kFile,
                                              1905);
    for (i = 1; i <= self->lineCount; i++) {
        mem = Mem_New(sizeof(DialogueLine), kFile, 1908);
        if (mem != NULL)
            mem = (__typeof__(mem))DialogueLine_ctor((DialogueLine *)mem);
        self->lines[i - 1] = (__typeof__(self->lines[i - 1]))mem;
        snprintf(self->lines[i - 1]->name, sizeof(self->lines[i - 1]->name), "%s%s\\line%03d.vag",
                 (prefix != NULL) ? prefix : "", (i < 20) ? "lines1" : "lines20", i);
        line = self->lines[i - 1];
        RainbowPS2Snd_OpenStream(SND_DRIVER(self->audio), line->name, &line->streamId);
    }
    BIT_OF(self->flags, 0, 0) = 1;
    return self;
}

int PSXDialogue_CanPlay(PSXDialogue *self, s32 line);

/* 0x00150a20 (360 B) starts line's stream; while another line plays it only
   queues line (when queue is set). The -1 = current line case is dead:
   CanPlay refuses -1 first. */
int PSXDialogue_StartLine(PSXDialogue *self, s32 line, int queue)
{
    DialogueLine *l;

    if (PSXDialogue_CanPlay(self, line)) {
        if (line == -1)
            line = self->currentLine;
        if (!(self->handle >= 0)) {
            l = self->lines[line];
            self->handle = RainbowPS2Snd_PlayStream(SND_DRIVER(self->audio), l->name, &self->lineLength,
                                                    self->group->base.slot, 0, 0, -1, -1, -1, l->streamId);
            if (self->handle < 0) {
                BIT_OF(self->flags, 0, 3) = 0;
                BIT_OF(self->flags, 0, 1) = 0;
                return 0;
            }
            BIT_OF(self->flags, 0, 3) = 1;
            self->elapsed = 0.0f;
            BIT_OF(self->flags, 0, 1) = 1;
            self->currentLine = line;
            if (self->lines[line]->cues.count != 0)
                self->cueIndex = 0;
            return 1;
        }
        if (queue)
            ContainerQueue_Int_Push(&self->queue, line);
    }
    return 0;
}

/* 0x00150b90 (60 B) line is one of the loaded lines */
int PSXDialogue_CanPlay(PSXDialogue *self, s32 line)
{
    if (!(self->flags & DLGF_LOADED))
        return 0;
    if (line < 0 || line >= self->lineCount)
        return 0;
    return 1;
}

/* 0x00150bd0 (240 B) stops the line at once (fade is not used) and drops
   the queue */
int PSXDialogue_Stop(PSXDialogue *self, float fade)
{
    if (!(self->flags & DLGF_LOADED))
        return 0;
    if (self->handle != -1) {
        RainbowPS2Snd_StopVoice(SND_DRIVER(self->audio), self->handle, 0, 1);
        self->handle = -1;
        BIT_OF(self->flags, 0, 1) = 0;
        BIT_OF(self->flags, 0, 2) = 0;
        BIT_OF(self->flags, 0, 3) = 0;
        BIT_OF(self->flags, 0, 5) = 0;
        BIT_OF(self->flags, 0, 4) = 0;
        self->elapsed = 0.0f;
        self->cueIndex = -1;
        ContainerQueue_Int_Clear(&self->queue);
        return 1;
    }
    return 0;
}

/* 0x00150cc0 (56 B) Pause through the driver's other pause call (as
   PSXMusic_PauseHard) */
void PSXDialogue_PauseHard(PSXDialogue *self, int pause)
{
    self->hardPause = 1;
    VIRTUAL_CALL(self, base.vptr, GO_SLOT_PAUSE, int (*)(PSXDialogue *, int))(self, pause);
    self->hardPause = 0;
}

/* 0x00150d00 (288 B) vtable slot 18. Unlike PSXMusic's, without a line it
   changes nothing. GameObject's Pause is not called. */
int PSXDialogue_Pause(PSXDialogue *self, int pause)
{
    if (!BIT_OF(self->flags, 0, 0))
        return 0;
    if (self->handle == -1)
        return 0;
    if (pause != 0) {
        if (BIT_OF(self->flags, 0, 2))
            return 1;
        if (self->hardPause != 0)
            RainbowPS2Snd_SetPaused(SND_DRIVER(self->audio), self->handle, pause);
        else
            RainbowPS2Snd_TogglePause(SND_DRIVER(self->audio), self->handle);
        return BIT_OF(self->flags, 0, 2) = 1;
    }
    if (!(BIT_OF(self->flags, 0, 2)))
        return 1;
    if (self->hardPause != 0)
        RainbowPS2Snd_SetPaused(SND_DRIVER(self->audio), self->handle, pause);
    else
        RainbowPS2Snd_TogglePause(SND_DRIVER(self->audio), self->handle);
    BIT_OF(self->flags, 0, 2) = 0;
    return 1;
}

/* 0x00150e20 (120 B) plays line; stopFirst stops a playing line and drops
   the queue first, queue makes line wait for a playing one */
int PSXDialogue_Play(PSXDialogue *self, s32 line, int queue, int stopFirst)
{
    if (stopFirst && (BIT_OF(self->flags, 0, 1))) {
        PSXDialogue_Stop(self, 0.0f);
        ContainerQueue_Int_Clear(&self->queue);
    }
    return PSXDialogue_StartLine(self, line, queue) != 0;
}

/* 0x00150ea0 (404 B) vtable slot 12: counts the line time and fires at most
   one passed cue per tick; when the stream ends, the next queued line
   starts. The children are not ticked. */
int PSXDialogue_Tick(PSXDialogue *self, float dt)
{
    if (BIT_OF(self->flags, 0, 1)) {
        self->elapsed = self->elapsed + dt;
        if (self->cueCallback != NULL && self->cueIndex >= 0 &&
            self->elapsed > ContainerList_Float_Get(&self->lines[self->currentLine]->cues, self->cueIndex)) {
            self->cueCallback(self->currentLine, self->cueIndex);
            self->cueIndex++;
            if (self->cueIndex >= self->lines[self->currentLine]->cues.count)
                self->cueIndex = -1;
        }
    }
    BIT_OF(self->flags, 0, 3) = 0;
    if (BIT_OF(self->flags, 0, 1) && self->handle >= 0 &&
        RainbowPS2Snd_VoiceState(SND_DRIVER(self->audio), self->handle) == 0) {
        self->elapsed = 0.0f;
        BIT_OF(self->flags, 0, 1) = 0;
        self->handle = -1;
        BIT_OF(self->flags, 0, 3) = 0;
        self->cueIndex = -1;
        if (!Container_IsEmpty(&self->queue))
            PSXDialogue_Play(self, ContainerQueue_Int_Pop(&self->queue), 0, 0);
    }
    return 1;
}

/* 0x00151040 (44 B) qsort order of cue times. It reads the floats as ints
   and converts those (cvt.s.w), which still orders non-negative times;
   equal times give 1. */
int PSXDialogue_CompareCues(const void *a, const void *b)
{
    return ((float)*(const s32 *)a < (float)*(const s32 *)b) ? -1 : 1;
}

/* 0x00151070 (64 B) adds a cue at time seconds into line */
void PSXDialogue_AddCue(PSXDialogue *self, s32 line, float time)
{
    if (line >= 0 && line < self->lineCount)
        ContainerList_Float_Add(&self->lines[line]->cues, time);
}

/* 0x001510b0 (72 B) sorts line's cues by time (Tick expects them sorted) */
void PSXDialogue_SortCues(PSXDialogue *self, s32 line)
{
    if (line >= 0 && line < self->lineCount)
        ContainerList_Float_Sort(&self->lines[line]->cues, PSXDialogue_CompareCues);
}

/* =========================================================== PSXSoundGroup */

#define GROUP_CALL(g, slot, T)  VIRTUAL_CALL((g), base.base.vptr, (slot), T)

/* 0x00151100 (128 B) PSXSoundGroup::PSXSoundGroup; AssignSlot gives it its
   slot */
PSXSoundGroup *PSXSoundGroup_ctor(PSXSoundGroup *volatile self, PSXSoundInterface *audio, int active)
{
    SoundGroup_ctor(&self->base, active);
    self->base.base.vptr = PSXSoundGroup_vtable;
    ContainerList_Sound_ctor(&self->sounds);
    ContainerList_Sound_Init(&self->sounds, 8, 0x10);
    self->audio = audio;
    self->base.slot = 2;
    self->paused = 0;
    return self;
}

/* 0x00151180 (200 B) PSXSoundGroup::~PSXSoundGroup (vtable slot 0): frees
   the slot, releases the voices and lifts the driver's pause */
PSXSoundGroup *PSXSoundGroup_dtor(PSXSoundGroup *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXSoundGroup_vtable;
        SoundGroupSlots_Free(self->base.slot);
        self->audio->groups[self->base.slot] = NULL;
        GROUP_CALL(self, GROUP_SLOT_RELEASE_ALL, void (*)(PSXSoundGroup *))(self);
        if (self->paused != 0) {
            self->paused = 0;
            RainbowPS2Snd_ToggleGroupPause(SND_DRIVER(self->audio), self->base.slot, 1);
        }
        if (&self->sounds != NULL)               /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->sounds.items);
        SoundGroup_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00151250 (152 B) takes slot (any free one when slot < 0) and enters the
   group in the audio system's table at volume 100; NULL when the slot is
   taken */
PSXSoundGroup *PSXSoundGroup_AssignSlot(PSXSoundGroup *self, s32 slot)
{
    if (slot < 0) {
        self->base.slot = SoundGroupSlots_Alloc();
    } else if (g_soundGroupSlotUsed[slot] != 0) {
        self->base.slot = -1;
    } else {
        self->base.slot = slot;
        g_soundGroupSlotUsed[slot] = 1;
    }
    self->base.volume = 100;
    if (self->base.slot == -1)
        return NULL;
    self->audio->groups[self->base.slot] = self;
    return self;
}

/* 0x001512f0 (8 B) */
int PSXSoundGroup_AddSound(PSXSoundGroup *self, PSXSound *sound)
{
    return ContainerList_Sound_Add(&self->sounds, sound);
}

/* 0x00151300 (132 B) stops and releases sound; a sample that was
   registered but never loaded is unregistered first */
void PSXSoundGroup_DestroySound(PSXSoundGroup *self, PSXSound *sound)
{
    if (sound->stream == 0 && sound->soundId == -1)
        RainbowPS2Snd_UnregisterSample(SND_DRIVER(self->audio), sound->name);
    VIRTUAL_CALL(sound, vptr, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(sound, 0);
    BASEOBJECT_RELEASE(sound);
    ContainerList_Sound_Remove(&self->sounds, sound);
}

/* 0x00151390 (224 B) vtable slot 27: stops and releases every voice,
   walking a copy of the list */
void PSXSoundGroup_ReleaseAll(PSXSoundGroup *self)
{
    ContainerList copy;
    PSXSound     *sound;
    s32           i;

    if (self->sounds.count > 0) {
        ContainerList_Sound_ctor(&copy);
        ContainerList_Sound_Init(&copy, self->sounds.count, 0x10);
        for (i = 0; i < self->sounds.count; i++)
            ContainerList_Sound_Add(&copy, ContainerList_Sound_Get(&self->sounds, i));
        for (i = 0; i < copy.count; i++) {
            sound = ContainerList_Sound_Get(&copy, i);
            VIRTUAL_CALL(sound, vptr, SOUND_SLOT_STOP, int (*)(PSXSound *, int))(sound, 0);
            BASEOBJECT_RELEASE(sound);
        }
        Mem_FreeUntagged(copy.items);                       /* ~ContainerList, inlined */
    }
    ContainerList_Sound_Clear(&self->sounds);
}

/* 0x00151470 (40 B) vtable slot 28 */
int PSXSoundGroup_virtual_28(PSXSoundGroup *self)
{
    RainbowPS2Snd_StopGroup(SND_DRIVER(self->audio), self->base.slot);
    return 1;
}

/* 0x001514a0 (8 B, missing from the catalog) vtable slot 29: empty */
void PSXSoundGroup_virtual_29(PSXSoundGroup *self)
{
}

/* 0x001514b0 (24 B, missing from the catalog) vtable slot 30: 0-100 */
s32 PSXSoundGroup_SetVolume(PSXSoundGroup *self, s32 volume)
{
    self->base.volume = volume;
    return RainbowPS2Snd_SetGroupVolume(SND_DRIVER(self->audio), self->base.slot, self->base.volume);
}

/* 0x001514d0 (84 B) steps the volume by delta within 1-100. 1 is the
   floor, so stepping from it counts from 0. */
void PSXSoundGroup_AdjustVolume(PSXSoundGroup *self, s32 delta)
{
    s32 volume;

    if (self->base.volume == 1)
        self->base.volume = 0;
    volume = self->base.volume + delta;
    volume = (volume > 100) ? 100 : volume;
    volume = (volume > 1) ? volume : 1;
    GROUP_CALL(self, GROUP_SLOT_SET_VOLUME, s32 (*)(PSXSoundGroup *, s32))(self, volume);
}

/* 0x00151530 (60 B) vtable slot 4: the voices pause with the group */
void PSXSoundGroup_Deactivate(PSXSoundGroup *self)
{
    GameObject_Deactivate(&self->base.base);
    GROUP_CALL(self, GROUP_SLOT_SET_PAUSED, int (*)(PSXSoundGroup *, int, int))(self, 1, 0);
}

/* 0x00151570 (60 B) vtable slot 6 */
void PSXSoundGroup_Activate(PSXSoundGroup *self)
{
    GameObject_Activate(&self->base.base);
    GROUP_CALL(self, GROUP_SLOT_SET_PAUSED, int (*)(PSXSoundGroup *, int, int))(self, 0, 0);
}

/* 0x001515b0 (100 B) vtable slot 8: toggles the driver's group pause when
   the parent is inactive or the game is paused */
void PSXSoundGroup_OnDeactivate(PSXSoundGroup *self)
{
    GameObject *parent;

    GameObject_OnDeactivate(&self->base.base);
    parent = self->base.base.parent;
    if (parent != NULL && (!(parent->flags & GOFLAG_ACTIVE) || GAME_PAUSED() != 0))
        RainbowPS2Snd_ToggleGroupPause(SND_DRIVER(self->audio), self->base.slot, 1);
}

/* 0x00151620 (100 B) vtable slot 9: toggles the driver's group pause when
   the parent is active or the game is paused */
void PSXSoundGroup_OnActivate(PSXSoundGroup *self)
{
    GameObject *parent;

    GameObject_OnActivate(&self->base.base);
    parent = self->base.base.parent;
    if (parent != NULL && ((parent->flags & GOFLAG_ACTIVE) || GAME_PAUSED() != 0))
        RainbowPS2Snd_ToggleGroupPause(SND_DRIVER(self->audio), self->base.slot, 1);
}

/* 0x00151690 (132 B) vtable slot 31: GameObject's Pause; the driver's group
   pause is toggled only when the state changes */
int PSXSoundGroup_SetPaused(PSXSoundGroup *self, int paused, int now)
{
    GameObject_Pause(&self->base.base, paused);
    if (!((self->paused == 0 || paused == 0)) || !((self->paused != 0 || paused != 0)))
        return 1;
    self->paused = paused;
    RainbowPS2Snd_ToggleGroupPause(SND_DRIVER(self->audio), self->base.slot, now);
    return 1;
}

/* 0x00151720 (124 B) vtable slot 12: advances the voices' play time, then
   ticks the children */
int PSXSoundGroup_Tick(PSXSoundGroup *self, float dt)
{
    PSXSound *sound;
    s32       i;

    for (i = 0; i < self->sounds.count; i++) {
        sound = ContainerList_Sound_Get(&self->sounds, i);
        VIRTUAL_CALL(sound, vptr, SOUND_SLOT_ADD_PLAY_TIME, int (*)(PSXSound *, float))(sound, dt);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* ================================================================ Listener */

/* 0x001517a0 (132 B) Listener::Listener: every vector starts as
   g_vec_00486600 */
Listener *Listener_ctor(Listener *self)
{
    BaseObject_ctor(self);
    self->vptr = Listener_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->front);
    Vec4_Default(&self->top);
    Vec4_Default(&self->velocity);
    self->position = g_vec_00486600;
    self->front = g_vec_00486600;
    self->top = g_vec_00486600;
    self->velocity = g_vec_00486600;
    return self;
}

/* 0x00151830 (96 B) Listener::~Listener (vtable slot 0) */
Listener *Listener_dtor(Listener *self, short flag)
{
    if (self != NULL) {
        self->vptr = Listener_vtable;
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ========================================================= Listener inlines */

/* 0x00151890 (8 B) */
int Listener_CommitDeferred(Listener *l)
{
    return 1;
}

/* 0x001518a0 (8 B) */
int Listener_SetDistanceFactor(Listener *l, float factor, u32 apply)
{
    return 1;
}

/* 0x001518b0 (8 B) */
int Listener_SetDopplerFactor(Listener *l, float factor, u32 apply)
{
    return 1;
}

/* 0x001518c0 (8 B) */
int Listener_SetRolloffFactor(Listener *l, float factor, u32 apply)
{
    return 1;
}

/* ============================================================ PSXMusic inlines */

/* 0x001518d0 (8 B) vtable slot 39 */
s32 PSXMusic_GetCurrentTrack(PSXMusic *self)
{
    return self->base.currentTrack;
}

/* 0x001518e0 (8 B) vtable slot 41 */
s32 PSXMusic_GetTrackCount(PSXMusic *self)
{
    return self->base.trackCount;
}

/* 0x001518f0 (16 B) vtable slot 37 */
int PSXMusic_IsPlaying(PSXMusic *self)
{
    return BIT_OF(self->flags, 0, 1);
}

/* 0x00151900 (16 B) vtable slot 34 */
int PSXMusic_IsPaused(PSXMusic *self)
{
    return BIT_OF(self->flags, 0, 2);
}

/* ============================================================ PSXSound inlines */

/* 0x00151910 (32 B) vtable slot 20 */
int PSXSound_SetPosition(PSXSound *self, const Vec4 *pos)
{
    self->position.x = pos->x;
    self->position.y = pos->y;
    self->position.z = pos->z;
    return 1;
}

/* ================================================= PSXSoundInterface inlines */

/* 0x00151930 (8 B) vtable slot 10: SetVolume without the range checks */
s32 PSXSoundInterface_SetVolumeRaw(PSXSoundInterface *self, s32 target, s32 volume, s32 a, s32 b,
                                   int now)
{
    return RainbowPS2Snd_SetVolume(SND_DRIVER(self), target, volume, a, b, now);
}

/* 0x00151940 (8 B) vtable slot 11 */
s32 PSXSoundInterface_virtual_11(PSXSoundInterface *self)
{
    return RainbowPS2Snd_Poll(SND_DRIVER(self));
}

/* 0x00151950 (8 B) vtable slot 12 */
s32 PSXSoundInterface_virtual_12(PSXSoundInterface *self, float f)
{
    return RainbowPS2Snd_Update(SND_DRIVER(self), f);
}

/* 0x00151960 (8 B) vtable slot 13 */
s32 PSXSoundInterface_virtual_13(PSXSoundInterface *self)
{
    return RainbowPS2Snd_ResetIop(SND_DRIVER(self));
}

/* 0x00151970 (8 B) vtable slot 15 (slot 14 is 0x1054e0, outside this TU) */
void PSXSoundInterface_virtual_15(PSXSoundInterface *self)
{
    RainbowPS2Snd_Reset(SND_DRIVER(self));
}

/* ================================ ContainerList / ContainerQueue templates */

/* MW instantiates the templates per element type and emits the copies at
   the end of the TU: ContainerQueue<int> (PSXDialogue's queue),
   ContainerList<PSXSound *> (the groups' voices), ContainerList<float>
   (dialogue cues) and ContainerList<int> (PSXMusic). The Grow copies come
   last. */

/* 0x00151980 (20 B) ContainerQueue::ContainerQueue */
ContainerQueue *ContainerQueue_Int_ctor(ContainerQueue *self)
{
    self->head = NULL;
    self->tail = NULL;
    self->count = 0;
    return self;
}

/* 0x001519a0 (64 B) pops everything */
void ContainerQueue_Int_Clear(ContainerQueue *self)
{
    while (self->count != 0)
        ContainerQueue_Int_Pop(self);
}

/* 0x001519e0 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Sound_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00151a10 (124 B) allocates capacity slots */
int ContainerList_Sound_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00151a90 (124 B) appends, growing by growBy */
int ContainerList_Sound_Add(ContainerList *self, PSXSound *item)
{
    if (!(self->count < self->capacity || ContainerList_Sound_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00151b10 (124 B) removes item; the last item takes its slot */
int ContainerList_Sound_Remove(ContainerList *self, PSXSound *item)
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

/* 0x00151b90 (20 B) */
PSXSound *ContainerList_Sound_Get(ContainerList *self, s32 i)
{
    return (PSXSound *)self->items[i];
}

/* 0x00151bb0 (56 B) empties (the items are not freed) */
void ContainerList_Sound_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x00151bf0 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Float_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00151c20 (124 B) allocates capacity slots */
int ContainerList_Float_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00151ca0 (124 B) appends, growing by growBy */
int ContainerList_Float_Add(ContainerList *self, float item)
{
    if (!(self->count < self->capacity || ContainerList_Float_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    ((float *)self->items)[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00151d20 (20 B) */
float ContainerList_Float_Get(ContainerList *self, s32 i)
{
    return ((float *)self->items)[i];
}

/* 0x00151d40 (20 B) */
void ContainerList_Float_Sort(ContainerList *self, int (*compare)(const void *, const void *))
{
    qsort(self->items, self->count, 4, compare);
}

/* 0x00151d60 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Int_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00151d90 (124 B) allocates capacity slots */
int ContainerList_Int_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00151e10 (124 B) appends, growing by growBy */
int ContainerList_Int_Add(ContainerList *self, s32 item)
{
    if (!(self->count < self->capacity || ContainerList_Int_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    ((s32 *)self->items)[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00151e90 (196 B) appends unless already present */
int ContainerList_Int_AddUnique(ContainerList *self, s32 item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (((s32 *)self->items)[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity || ContainerList_Int_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    ((s32 *)self->items)[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00151f60 (124 B) removes item; the last item takes its slot */
int ContainerList_Int_Remove(ContainerList *self, s32 item)
{
    s32 i;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        if ((s32)self->items[i] == item) {
            self->items[i] = self->items[self->count - 1];
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* 0x00151fe0 (20 B) */
s32 ContainerList_Int_Get(ContainerList *self, s32 i)
{
    return ((s32 *)self->items)[i];
}

/* 0x00152000 (56 B) empties */
void ContainerList_Int_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x00152040 (104 B) takes the oldest value; the caller checks count.
   The last node stays as head (and tail) after it is freed. */
s32 ContainerQueue_Int_Pop(ContainerQueue *self)
{
    QueueNode *node = self->head;
    s32        value = node->value;

    if (node->next != NULL)
        self->head = node->next;
    self->head->prev = NULL;
    if (node != NULL)
        if (node != NULL)                 /* delete: its own test */
            Mem_Delete(node);                                   /* delete node */
    self->count--;
    return value;
}

/* 0x001520b0 (140 B) appends value */
void ContainerQueue_Int_Push(ContainerQueue *self, s32 value)
{
    QueueNode *node = (QueueNode *)Mem_New(sizeof(QueueNode), kQueueFile, 57);

    if (node != NULL) {
        node->value = value;
        node->prev = NULL;
        node->next = NULL;
    }
    if (self->count == 0) {
        self->head = node;
        self->tail = node;
    } else {
        self->tail->next = node;
        node->prev = self->tail;
        self->tail = node;
    }
    self->count++;
}

/* 0x00152140 (152 B) reallocates to capacity slots */
int ContainerList_Sound_Grow(ContainerList *self, s32 capacity)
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

/* 0x001521e0 (152 B) reallocates to capacity slots */
int ContainerList_Float_Grow(ContainerList *self, s32 capacity)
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

/* 0x00152280 (152 B) reallocates to capacity slots */
int ContainerList_Int_Grow(ContainerList *self, s32 capacity)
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
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041f138 */
static const void *Listener_typeinfo_bases[] = {             /* 0x0041f140 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *Listener_typeinfo[2] = { "Listener", Listener_typeinfo_bases };            /* 0x0041f150 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041f178 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041f188 */
static const void *SoundGroup_typeinfo_bases[] = {           /* 0x0041f1a0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SoundGroup_typeinfo[2] = { "SoundGroup", SoundGroup_typeinfo_bases };          /* 0x0041f1b8 */
static const void *PSXSoundGroup_typeinfo_bases[] = {        /* 0x0041f1c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SoundGroup_typeinfo, 0, 0, 0,
};
static const void *PSXSoundGroup_typeinfo[2] = { "PSXSoundGroup", PSXSoundGroup_typeinfo_bases };       /* 0x0041f1e0 */
static const void *PSXDialogue_typeinfo_bases[] = {          /* 0x0041f200 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PSXDialogue_typeinfo[2] = { "PSXDialogue", PSXDialogue_typeinfo_bases };         /* 0x0041f218 */
static const void *Music_typeinfo_bases[] = {                /* 0x0041f240 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Music_typeinfo[2] = { "Music", Music_typeinfo_bases };               /* 0x0041f258 */
static const void *PSXMusic_typeinfo_bases[] = {             /* 0x0041f260 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)Music_typeinfo, 0, 0, 0,
};
static const void *PSXMusic_typeinfo[2] = { "PSXMusic", PSXMusic_typeinfo_bases };            /* 0x0041f280 */
static const void *Sound_typeinfo_bases[] = {                /* 0x0041f2a0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *Sound_typeinfo[2] = { "Sound", Sound_typeinfo_bases };               /* 0x0041f2b0 */
static const void *PSXSound_typeinfo_bases[] = {             /* 0x0041f2c0 */
    (void *)BaseObject_typeinfo, 0, (void *)Sound_typeinfo, 0, 0, 0,
};
static const void *PSXSound_typeinfo[2] = { "PSXSound", PSXSound_typeinfo_bases };            /* 0x0041f2d8 */
static const void *SoundInterface_typeinfo[2] = { "SoundInterface", 0 };      /* 0x0041f308 */
static const void *PSXSoundInterface_typeinfo_bases[] = {    /* 0x0041f310 */
    (void *)SoundInterface_typeinfo, 0, 0, 0,
};
static const void *PSXSoundInterface_typeinfo[2] = { "PSXSoundInterface", PSXSoundInterface_typeinfo_bases };   /* 0x0041f320 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void Game_Unref_001054e0(void *);
void *Listener_vtable[] = {                   /* 0x004527a0 */
    (void *)Listener_typeinfo, 0, (void *)Listener_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
void *PSXSoundGroup_vtable[] = {              /* 0x004527c0 */
    (void *)PSXSoundGroup_typeinfo, 0, (void *)PSXSoundGroup_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)PSXSoundGroup_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)PSXSoundGroup_Activate, (void *)GameObject_ActivateTree,
    (void *)PSXSoundGroup_OnDeactivate, (void *)PSXSoundGroup_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXSoundGroup_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXSoundGroup_ReleaseAll, (void *)PSXSoundGroup_virtual_28,
    (void *)PSXSoundGroup_virtual_29, (void *)PSXSoundGroup_SetVolume, (void *)PSXSoundGroup_SetPaused,
};
void *PSXDialogue_vtable[] = {                /* 0x00452850 */
    (void *)PSXDialogue_typeinfo, 0, (void *)PSXDialogue_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXDialogue_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)PSXDialogue_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *PSXMusic_vtable[] = {                   /* 0x004528d0 */
    (void *)PSXMusic_typeinfo, 0, (void *)PSXMusic_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXMusic_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)PSXMusic_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXMusic_LoadNumberedTracks, (void *)PSXMusic_LoadTrackList,
    (void *)PSXMusic_SetTracks, (void *)PSXMusic_PlayOnce, (void *)PSXMusic_PlayRepeat,
    (void *)PSXMusic_PlayLoop, (void *)PSXMusic_Stop, (void *)PSXMusic_IsPaused, (void *)PSXMusic_SetPlaylist,
    (void *)PSXMusic_FadeVolume, (void *)PSXMusic_IsPlaying, (void *)PSXMusic_PlayRandom,
    (void *)PSXMusic_GetCurrentTrack, (void *)PSXMusic_QueueTrack, (void *)PSXMusic_GetTrackCount,
};
void *PSXSound_vtable[] = {                   /* 0x00452980 */
    (void *)PSXSound_typeinfo, 0, (void *)PSXSound_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)PSXSound_Load, (void *)PSXSound_Play,
    (void *)PSXSound_Stop, (void *)PSXSound_IsPlaying, (void *)PSXSound_SetPitchNow,
    (void *)PSXSound_SetMixVolume, (void *)PSXSound_SetMixPan, (void *)PSXSound_GetVolume,
    (void *)PSXSound_SetVolume, (void *)PSXSound_SetPan, (void *)PSXSound_SetPitch,
    (void *)PSXSound_ApplyDoppler, (void *)PSXSound_SetMixVolumeFade, (void *)PSXSound_GetBasePitch,
    (void *)PSXSound_Pause, (void *)PSXSound_AddPlayTime, (void *)PSXSound_SetPosition,
    (void *)PSXSound_SetVelocity, (void *)PSXSound_SetMinMaxDistance, (void *)PSXSound_Apply3D,
};
void *PSXSoundInterface_vtable[] = {          /* 0x004529f0 */
    (void *)PSXSoundInterface_typeinfo, 0, (void *)PSXSoundInterface_dtor, (void *)PSXSoundInterface_Init,
    (void *)PSXSoundInterface_VoiceCount, (void *)PSXSoundInterface_SetOutputMode,
    (void *)PSXSoundInterface_GetOutputMode, (void *)PSXSoundInterface_SetVolume,
    (void *)PSXSoundInterface_LoadResources, (void *)PSXSoundInterface_virtual_7,
    (void *)PSXSoundInterface_virtual_8, (void *)PSXSoundInterface_virtual_9,
    (void *)PSXSoundInterface_SetVolumeRaw, (void *)PSXSoundInterface_virtual_11,
    (void *)PSXSoundInterface_virtual_12, (void *)PSXSoundInterface_virtual_13, (void *)Game_Unref_001054e0,
    (void *)PSXSoundInterface_virtual_15,
};

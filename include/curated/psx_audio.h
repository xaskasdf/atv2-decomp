/* psx_audio.h - the audio system classes (TU PSXAudio.cpp and the
 * interface bases it implements) for the curated TUs.
 *
 * PSXSoundInterface is the audio system the game calls "PSXAudio": it holds
 * the sound groups by slot and embeds the RainbowPS2Snd driver (EE side of
 * an IOP sound driver; RainbowPS2Snd.cpp, 0x2efd30-) at +0xc0. The API
 * mirrors DirectSound 3D (see sound_emitters.h).
 */
#ifndef CURATED_PSX_AUDIO_H
#define CURATED_PSX_AUDIO_H

#include "curated/game_object.h"

#ifndef CURATED_VEC4_DEFINED
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#include "curated/vec4_arg.h"
#endif

/* ------------------------------------------------------------- PSXAudio */

/* PSXAudio listener (vtable 0x4527a0 "Listener" : BaseObject, 0x50 B,
   PSXAudio.cpp) */
typedef struct Listener {
    s64     refCount;               /* +0x00 BaseObject */
    void  **vptr;                   /* +0x08 */
    u8      pad0c[4];
    Vec4    position;               /* +0x10 */
    Vec4    front;                  /* +0x20 orientation */
    Vec4    top;                    /* +0x30 */
    Vec4    velocity;               /* +0x40 */
} Listener;

/* Listener methods. On the PS2 the three factor setters and the commit
   only return 1. apply = 1 is DirectSound's DS3D_DEFERRED. */
int Listener_CommitDeferred(Listener *l);                                       /* 0x00151890 */
int Listener_SetDistanceFactor(Listener *l, float factor, u32 apply);           /* 0x001518a0 */
int Listener_SetDopplerFactor(Listener *l, float factor, u32 apply);            /* 0x001518b0 */
int Listener_SetRolloffFactor(Listener *l, float factor, u32 apply);            /* 0x001518c0 */

/* ----------------------------------------------------------------- PSXSound */

struct PSXSoundInterface;
struct PSXSoundGroup;

/* PSXSound (vtable 0x452980 : Sound, 0x1d0 B): a voice. Sound's fields are
   repeated flat so that voice->vptr works everywhere. Volumes are 0-100,
   pitches 0x1000 = the sample's rate, pans in degrees. */
typedef struct PSXSound {
    s64     refCount;               /* +0x000 BaseObject */
    void  **vptr;                   /* +0x008 */
    u8      pad0c[4];
    char    name[0x104];            /* +0x010 Sound */
    u32     createFlags;            /* +0x114 Sound */
    u32     field_118;              /* +0x118 */
    u32     field_11c;              /* +0x11c */
    u32     field_120;              /* +0x120 */
    float   duration;               /* +0x124 */
    float   playTime;               /* +0x128 */
    u8      pad12c[4];
    /* PSXSound */
    s32     soundId;                /* +0x130 driver sound, -1 none */
    s32     handle;                 /* +0x134 playing voice, -1 none */
    struct PSXSoundInterface *audio; /* +0x138 */
    struct PSXSoundGroup *group;    /* +0x13c */
    s32     volume;                 /* +0x140 100 */
    s32     pan;                    /* +0x144 0 */
    s32     pitch;                  /* +0x148 0x1000 */
    s32     mixVolume;              /* +0x14c applied: volume x 3D mix */
    s32     mixPan;                 /* +0x150 */
    s32     mixPitch;               /* +0x154 */
    s32     basePitch;              /* +0x158 0x1000 */
    float   field_15c;              /* +0x15c 1.0 */
    float   dopplerPitch;           /* +0x160 1.0 + Doppler shift */
    u8      pad164[0xc];
    Vec4    position;               /* +0x170 */
    s32     field_180;              /* +0x180 */
    s32     field_184;              /* +0x184 */
    s32     field_188;              /* +0x188 */
    s32     playing;                /* +0x18c set by Play, cleared by Stop */
    s32     paused;                 /* +0x190 Pause(1); no 3D mix while set */
    u8      pad194[0xc];
    Vec4    listenerOffset;         /* +0x1a0 position - listener */
    s32     sampleIndex;            /* +0x1b0 registered sample, -1 none */
    s32     stream;                 /* +0x1b4 nonzero: streamed from disc */
    s32     stereo;                 /* +0x1b8 SOUND_CREATE_STEREO */
    s32     loop;                   /* +0x1bc SOUND_CREATE_LOOP */
    s32     field_1c0;              /* +0x1c0 */
    s32     streamId;               /* +0x1c4 -1 none */
    float   dopplerFactor;          /* +0x1c8 0.25 */
    u8      pad1cc[4];
} PSXSound;

#define SOUND_SLOT_LOAD         0x18    /* 4: Load(name, flags, mode, params, unused) */
#define SOUND_SLOT_PLAY         0x1c    /* 5: Play(int flags): bit0 restart, bit2 keep 3D mix */
#define SOUND_SLOT_STOP         0x20    /* 6: Stop(int) */
#define SOUND_SLOT_IS_PLAYING   0x24    /* 7 */
#define SOUND_SLOT_SET_PITCH_NOW 0x28   /* 8: SetPitch(int < 0x4000), applied at once */
#define SOUND_SLOT_SET_MIX_VOLUME 0x2c  /* 9: SetMixVolume(int 0-100), applied at once */
#define SOUND_SLOT_GET_VOLUME   0x34    /* 11: base volume, 0-100 */
#define SOUND_SLOT_SET_VOLUME   0x38    /* 12: SetVolume(int 0-100) */
#define SOUND_SLOT_SET_PITCH    0x40    /* 14: SetPitch(int < 0x4000) for the next Play */
#define SOUND_SLOT_MIX_FADE     0x48    /* 16: SetMixVolumeFade(volume, ms, x) */
#define SOUND_SLOT_BASE_PITCH   0x4c    /* 17: the sample's own pitch */
#define SOUND_SLOT_ADD_PLAY_TIME 0x54   /* 19: AddPlayTime(float dt) */
#define SOUND_SLOT_SET_POSITION 0x58    /* 20: SetPosition(const Vec4 *) */
#define SOUND_SLOT_SET_VELOCITY 0x5c    /* 21: stub on the PS2 */
#define SOUND_SLOT_SET_DISTANCE 0x60    /* 22: SetMinMaxDistance(float, float), stub */
#define SOUND_SLOT_APPLY_3D     0x64    /* 23: Apply3D(volume %, angle, listener pos,
                                           Doppler speed) */

/* PSXAudio_CreateSound flags */
#define SOUND_CREATE_STATIC     0x01    /* loaded into memory */
#define SOUND_CREATE_STREAM     0x02
#define SOUND_CREATE_08         0x08    /* left out when SNDSTATE_08 is set */
#define SOUND_CREATE_10         0x10    /* SNDEMIT_04 emitters */
#define SOUND_CREATE_STEREO     0x40
#define SOUND_CREATE_LOOP       0x80

/* ------------------------------------------------------ sound interfaces */

/* Sound (vtable 0x451ad0 : BaseObject; slots 4-23 pure virtual): the voice
   interface PSXSound implements */
typedef struct Sound {
    s64     refCount;               /* +0x000 BaseObject */
    void  **vptr;                   /* +0x008 */
    u8      pad0c[4];
    char    name[0x104];            /* +0x010 sound file */
    u32     createFlags;            /* +0x114 SOUND_CREATE_* given to Load */
    u32     field_118;              /* +0x118 */
    u32     field_11c;              /* +0x11c */
    u32     field_120;              /* +0x120 */
    float   duration;               /* +0x124 from the driver */
    float   playTime;               /* +0x128 advanced while playing (slot 19) */
} Sound;

/* SoundGroup (vtable 0x451b90 : GameObject): voices are created in a group */
typedef struct SoundGroup {
    GameObject base;                /* +0x00 */
    u8      flags;                  /* +0x30 bit0 set by the ctor */
    u8      pad31[3];
    s32     volume;                 /* +0x34 0; PSXSoundGroup sets 100 */
    s32     slot;                   /* +0x38 index in the audio system's group table */
} SoundGroup;

/* Music (vtable 0x451a20 : GameObject; Tick is pure virtual) */
typedef struct Music {
    GameObject base;                /* +0x00 */
    s32     currentTrack;           /* +0x30 1 after construction; PSXMusic starts at 0 */
    s32     trackCount;             /* +0x34 */
} Music;

/* SoundInterface (vtable 0x451b40, no base class; only the dtor is not pure
   virtual) */
typedef struct SoundInterface {
    ContainerList list0;            /* +0x00 */
    ContainerList list14;           /* +0x14 */
    u8      flags;                  /* +0x28 bit0 cleared by the ctor */
    u8      pad29[3];
    void  **vptr;                   /* +0x2c */
} SoundInterface;

extern Listener *PSXAudio_CreateListener(void *audio);                          /* PSXAudio_internal_0014de00 */
extern PSXSound *PSXAudio_CreateSound(void *audio, void *group, const char *name, u32 flags,
                                      s32 mode, void *params, s32 unused);      /* PSXAudio_internal_0014de60 */

/* interface bases (SoundGroup.cpp, Sound.cpp, Music.cpp, SoundInterface.cpp) */
SoundGroup     *SoundGroup_ctor(SoundGroup *self, int active);                  /* 0x001070a0 */
SoundGroup     *SoundGroup_dtor(SoundGroup *self, short flag);                  /* 0x00107100 */
SoundInterface *SoundInterface_ctor(SoundInterface *self);                      /* 0x00107160 */
SoundInterface *SoundInterface_dtor(SoundInterface *self, short flag);          /* 0x001071c0 */
Sound          *Sound_ctor(Sound *self);                                        /* 0x00107240 */
Sound          *Sound_dtor(Sound *self, short flag);                            /* 0x001072c0 */
Music          *Music_ctor(Music *self, int active);                            /* 0x00107320 */
Music          *Music_dtor(Music *self, short flag);                            /* 0x00107360 */

/* ------------------------------------------------------- PSXSoundInterface */

typedef struct RainbowPS2Snd RainbowPS2Snd;     /* embedded at PSXSoundInterface+0xc0 */
struct PSXSoundGroup;

/* PSXSoundInterface (vtable 0x4529f0 : SoundInterface, 16 slots) */
typedef struct PSXSoundInterface {
    SoundInterface base;            /* +0x00 base.flags bit0: Init done */
    u32     field_30;               /* +0x30 */
    s32     reverseStereo;          /* +0x34 output mode 2: stereo with the pans mirrored */
    struct PSXSoundGroup *groups[25]; /* +0x38 by slot */
    struct PSXSoundGroup *group0;   /* +0x9c slot 0, made by Init */
    struct PSXSoundGroup *group1;   /* +0xa0 slot 1, made by Init */
    u8      padA4[0x1c];
    struct PSXSoundDriverBody { u8 bytes[0x98c0]; } driver;   /* +0xc0 the RainbowPS2Snd driver
                                       (a member object: `&self->driver` is formed at each
                                       use; the whole object is 0x9980 B) */
} PSXSoundInterface;

#define SND_DRIVER(audio)       ((RainbowPS2Snd *)((u8 *)(audio) + 0xc0))

/* PSXSoundInterface vtable slots (byte offsets from base.vptr) */
#define IFACE_SLOT_DTOR         0x08    /* 0 */
#define IFACE_SLOT_INIT         0x0c    /* 1 Init(capacity, x): 0 */
#define IFACE_SLOT_VOICE_COUNT  0x10    /* 2 48 */
#define IFACE_SLOT_POLL         0x34    /* 11 driver RPC command 0x26; the AuralScape
                                           waits until it returns 0 */
#define IFACE_SLOT_UPDATE       0x38    /* 12 per-frame driver update (float dt) */

/* PSXSoundGroup (vtable 0x4527c0 : SoundGroup, 0x60 B): the voices made in
   it; the driver mixes and pauses them by slot */
typedef struct PSXSoundGroup {
    SoundGroup    base;             /* +0x00 */
    s32           paused;           /* +0x40 last SetPaused state sent to the driver */
    ContainerList sounds;           /* +0x44 PSXSound* */
    PSXSoundInterface *audio;       /* +0x58 */
    u8            pad5c[4];
} PSXSoundGroup;

PSXSoundGroup *PSXSoundGroup_ctor(PSXSoundGroup *self, PSXSoundInterface *audio,
                                  int active);                                  /* 0x00151100 */
PSXSoundGroup *PSXSoundGroup_AssignSlot(PSXSoundGroup *self, s32 slot);         /* 0x00151250 */

/* PSXSoundGroup vtable slots past GameObject's (byte offsets) */
#define GROUP_SLOT_RELEASE_ALL  0x74    /* 27 */
#define GROUP_SLOT_SET_VOLUME   0x80    /* 30 (0-100) */
#define GROUP_SLOT_SET_PAUSED   0x84    /* 31 (int paused, int now) */

#define SOUND_GROUP_SLOTS       25
extern Vec4 g_vec_00486600;                     /* PSXSound's initial position */
extern s32 g_soundGroupSlotUsed[SOUND_GROUP_SLOTS];  /* 0x00486640 */

/* ----------------------------------------------------------------- PSXMusic */

/* one loaded track (0x108 B) */
typedef struct MusicTrack {
    char    name[0x104];            /* +0x000 stream file */
    s32     streamId;               /* +0x104 */
} MusicTrack;

/* a track as SetTracks receives it */
typedef struct MusicTrackDesc {
    const char *name;               /* +0x00 */
    u8      pad04[0x10];
    u8      flags;                  /* +0x14 bit0: goes into the playlist */
} MusicTrackDesc;

/* PSXMusic (vtable 0x4528d0 : Music, 42 slots): streamed songs, played
   once, repeated, looped or shuffled (no song twice until all have played) */
typedef struct PSXMusic {
    Music         base;             /* +0x00 currentTrack, trackCount */
    MusicTrack   *tracks;           /* +0x38 */
    PSXSoundGroup *group;           /* +0x3c */
    PSXSoundInterface *audio;       /* +0x40 */
    s32           mode;             /* +0x44 MUSIC_* */
    ContainerList history;          /* +0x48 tracks shuffled since the last reset (int) */
    ContainerList playlist;         /* +0x5c track indices (int) */
    s32           handle;           /* +0x70 playing stream, -1 none */
    s32           field_74;         /* +0x74 -1 */
    float         trackLength;      /* +0x78 from the driver when the song starts */
    float         elapsed;          /* +0x7c */
    float         fadeTimer;        /* +0x80 Stop when it runs out */
    float         fadeTime;         /* +0x84 */
    s32           hardPause;        /* +0x88 set while PauseHard runs */
    u8            flags;            /* +0x8c MUSICF_* */
    u8            pad8d[3];
} PSXMusic;

#define MUSIC_ONCE              1
#define MUSIC_SHUFFLE           2
#define MUSIC_REPEAT            3
#define MUSIC_LOOP              4       /* the stream itself loops */
#define MUSIC_IDLE              5
#define MUSIC_QUEUED            6       /* QueueTrack: starts on the next Tick */

#define MUSICF_LOADED           0x01
#define MUSICF_PLAYING          0x02
#define MUSICF_PAUSED           0x04
#define MUSICF_STARTED          0x08    /* started since the last Tick */
#define MUSICF_FADE_PENDING     0x10    /* fade once the song has started */
#define MUSICF_FADING           0x20
#define MUSICF_40               0x40

/* PSXMusic vtable slots past GameObject's (byte offsets) */
#define MUSIC_SLOT_PAUSE        0x50    /* 18 */
#define MUSIC_SLOT_SET_TRACKS   0x7c    /* 29 (MusicTrackDesc **, count) */
#define MUSIC_SLOT_PLAY_ONCE    0x80    /* 30 (track, stopFirst) */
#define MUSIC_SLOT_PLAY_REPEAT  0x84    /* 31 (track, stopFirst) */
#define MUSIC_SLOT_PLAY_LOOP    0x88    /* 32 (track, stopFirst) */
#define MUSIC_SLOT_STOP         0x8c    /* 33 (float fade) */
#define MUSIC_SLOT_SET_PLAYLIST 0x94    /* 35 (ContainerList *) */
#define MUSIC_SLOT_FADE_VOLUME  0x98    /* 36 (float seconds, volume, x) */
#define MUSIC_SLOT_IS_PLAYING   0x9c    /* 37 */
#define MUSIC_SLOT_PLAY_RANDOM  0xa0    /* 38 */
#define MUSIC_SLOT_CURRENT_TRACK 0xa4   /* 39 */
#define MUSIC_SLOT_QUEUE        0xa8    /* 40 (track, now) */

void  PSXMusic_ClearHistory(PSXMusic *self);                                     /* 0x001500f0 */

/* -------------------------------------------------------------- PSXDialogue */

/* ContainerQueue (ContainerQueue.h): a FIFO of 0xc B nodes */
typedef struct QueueNode {
    s32     value;                  /* +0x0 */
    struct QueueNode *prev;         /* +0x4 */
    struct QueueNode *next;         /* +0x8 */
} QueueNode;

typedef struct ContainerQueue {
    s32        count;               /* +0x0 */
    QueueNode *head;                /* +0x4 Pop end */
    QueueNode *tail;                /* +0x8 Push end */
} ContainerQueue;

/* one line of speech (0x11c B) */
typedef struct DialogueLine {
    char          name[0x104];      /* +0x000 stream file */
    s32           streamId;         /* +0x104 */
    ContainerList cues;             /* +0x108 cue times in seconds (float) */
} DialogueLine;

/* called once per passed cue */
typedef void (*DialogueCueFn)(s32 line, s32 cue);

/* PSXDialogue (vtable 0x452850 : GameObject, 0x70 B): numbered speech
   streams, one at a time; a line asked for while another plays can wait in
   a queue. Its methods besides Tick and Pause are not virtual. */
typedef struct PSXDialogue {
    GameObject     base;            /* +0x00 */
    DialogueLine **lines;           /* +0x30 */
    PSXSoundGroup *group;           /* +0x34 */
    PSXSoundInterface *audio;       /* +0x38 */
    s32            handle;          /* +0x3c playing stream, -1 none */
    float          lineLength;      /* +0x40 from the driver when the line starts */
    float          elapsed;         /* +0x44 */
    u8             flags;           /* +0x48 DLGF_* */
    u8             pad49[3];
    s32            hardPause;       /* +0x4c set while PauseHard runs */
    s32            currentLine;     /* +0x50 -1 none */
    s32            lineCount;       /* +0x54 */
    ContainerQueue queue;           /* +0x58 lines waiting (int) */
    DialogueCueFn  cueCallback;     /* +0x64 */
    s32            cueIndex;        /* +0x68 next cue of the current line, -1 none */
    u8             pad6c[4];
} PSXDialogue;

#define DLGF_LOADED             0x01
#define DLGF_PLAYING            0x02
#define DLGF_PAUSED             0x04
#define DLGF_STARTED            0x08    /* started since the last Tick */
#define DLGF_10                 0x10    /* only ever cleared */
#define DLGF_20                 0x20    /* only ever cleared */

/* --------------------------------------------------------- random seeding */

/* The random generator is seeded once from the CD clock by an inlined
   helper whose static (and its guard byte at gp-0x7f70) both TUs share.
   Hours count 360 s instead of 3600 (original bug). */
typedef struct sceCdCLOCK {
    u8 stat, second, minute, hour, pad, day, month, year;  /* BCD on the hardware; used raw */
} sceCdCLOCK;
extern int  sceCdReadClock(sceCdCLOCK *clock);                                  /* FUN_00376c30 */
extern void srand(u32 seed);                                                    /* FUN_0036e788 */
extern int  rand(void);                                                         /* FUN_0036e7a0 */
/* the seed (0x00461748), set from the clock the first time (inlined: the
   static and its guard shared by every TU) */
inline void SeedRandomOnce(void)
{
    static s32 seed = 0;

    if (seed == 0) {
        sceCdCLOCK c;
        s32 t;

        sceCdReadClock(&c);
        t = c.second;
        t += c.minute * 60;
        t += c.hour * 360;
        t += c.day * 86400;
        srand(seed = t);
    }
}
/* the older form some users were built with: the seed stored, then read
   back for srand */
inline void SeedRandomOnceReadBack(void)
{
    static s32 seed = 0;

    if (seed == 0) {
        sceCdCLOCK c;
        s32 t;

        sceCdReadClock(&c);
        t = c.second;
        t += c.minute * 60;
        t += c.hour * 360;
        t += c.day * 86400;
        seed = t;
        srand(seed);
    }
}
#define SEED_RANDOM_ONCE()              SeedRandomOnce()
#define SEED_RANDOM_ONCE_READBACK()     SeedRandomOnceReadBack()

/* lo .. hi at random, the generator seeded first (inlined) */
static inline s32 RandomRange(s32 lo, s32 hi)
{
    SEED_RANDOM_ONCE();
    return lo + (s32)((float)(hi - lo + 1) * (4.656613e-10f * (float)rand()));
}

/* the older RandomRange (ExplosionParticleEmitter, the water emitters): the
   seed read back, the range a float kept across rand (inlined) */
static inline s32 RandomRangeReadBack(s32 lo, s32 hi)
{
    float range;

    SEED_RANDOM_ONCE_READBACK();
    range = (float)(hi - lo + 1);
    return lo + (s32)(range * (4.656613e-10f * (float)rand()));
}

void  PSXSoundGroup_DestroySound(PSXSoundGroup *self, PSXSound *sound);         /* 0x00151300 */

#endif /* CURATED_PSX_AUDIO_H */

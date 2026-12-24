/* rainbow_ps2_snd.h - the EE side of the IOP sound driver (TU
 * RainbowPS2Snd.cpp, 0x2efd30-0x2f546f), for the curated TUs:
 * RainbowPS2Snd, embedded in PSXSoundInterface at +0xc0 (curated/
 * psx_audio.h). It loads PS2SOUND.IRX and talks to it over three SIF RPC
 * clients: most requests are queued as commands in one of two buffers
 * (64 each) sent whole; the rest are direct calls. It keeps the samples'
 * and the streams' tables and mirrors the SPU2's 2 x 24 voices to hand out
 * voice handles: a voice's is core | seq << 6 | voice << 1 (16 bits); a
 * sound's (or a pair's) left one << 16 | right one.
 */
#ifndef CURATED_RAINBOW_PS2_SND_H
#define CURATED_RAINBOW_PS2_SND_H

#include "curated/psx_audio.h"          /* PSXSound, RainbowPS2Snd's typedef */

struct NamedTable;

/* libsif's client (sceSifClientData, 0x28 B; as IopRpcClient.cpp's) */
#ifndef CURATED_SIF_CLIENT_DEFINED
#define CURATED_SIF_CLIENT_DEFINED
typedef struct sceSifClientData {
    void       *pktAddr;            /* +0x00 the RPC header */
    u32         rpcId;              /* +0x04 */
    s32         semaId;             /* +0x08 */
    u32         mode;               /* +0x0c */
    u32         command;            /* +0x10 */
    void       *buff;               /* +0x14 */
    void       *cbuff;              /* +0x18 */
    void       *endFunction;        /* +0x1c */
    void       *endParam;           /* +0x20 */
    void       *serve;              /* +0x24 set once bound */
} sceSifClientData;
#endif

#define RS_CORES                2
#define RS_VOICES               24      /* a core's */
#define RS_MAX_SAMPLES          200
#define RS_MAX_COMMANDS         64      /* a buffer's */

/* a voice of the SPU2 as the driver last set it (0x14 B) */
typedef struct RsVoice {
    u8          flags;              /* +0x00 RSV_* */
    u8          pad1[3];
    s32         sound;              /* +0x04 its sample's (or stream's) index */
    s32         group;              /* +0x08 its sound group's slot */
    float       time;               /* +0x0c played (a fade: from -its length) */
    float       idle;               /* +0x10 since it stopped (to 180); a free voice is
                                       taken only past 2.5 */
} RsVoice;

#define RSV_STREAM              0x01
#define RSV_LOOP                0x02
#define RSV_FADING              0x04    /* to silence; stopped half a second after */
#define RSV_PAUSED              0x08

/* a sample's or a stream's (8 B) */
typedef struct RsSound {
    u16         group;              /* +0x0 its sound group's slot */
    u16         pitch;              /* +0x2 its own */
    float       duration;           /* +0x4 s */
} RsSound;

/* a stream table entry's object (8 B, "Song <n>") */
typedef struct RsStreamInfo {
    s32         pitch;              /* +0x0 "Pitch" */
    float       duration;           /* +0x4 "Duration" */
} RsStreamInfo;

/* a sample loaded (8 B): its sound id and its name's index in the sound
   names */
typedef struct RsLoadedSample {
    s32         id;                 /* +0x0 */
    s32         name;               /* +0x4 */
} RsLoadedSample;

/* a command queued (0x114 B) */
typedef struct RsCommand {
    s32         kind;               /* +0x000 RSC_* */
    u32         data[0x44];         /* +0x004 */
} RsCommand;

/* a buffer of commands (0x4508 B), sent whole */
typedef struct RsCommandBuffer {
    s32         count;              /* +0x00 */
    s32         seq;                /* +0x04 */
    RsCommand   cmds[RS_MAX_COMMANDS]; /* +0x08 */
} RsCommandBuffer;

/* a load (the sample's or stream's sectors on the disc; 0x30 B) */
typedef struct RsLoad {
    u32         ids;                /* +0x00 left << 16 | right */
    u8          stream;             /* +0x04 */
    u8          pad5[3];
    u32         group;              /* +0x08 */
    u8          stereo;             /* +0x0c */
    u8          loop;               /* +0x0d */
    u8          pade[2];
    s32         start[2];           /* +0x10 the first sector, left and right */
    s32         end[2];             /* +0x18 the last */
    s32         sectors[2];         /* +0x20 */
    u32         size[2];            /* +0x28 bytes */
} RsLoad;

/* a play (0x20 B) */
typedef struct RsPlay {
    u32         ids;                /* +0x00 the sound's */
    u32         stream;             /* +0x04 */
    s32         voice[2];           /* +0x08 the voices' handles, left and right */
    s32         volume[2];          /* +0x10 0 .. 100 (-1 the sound's) */
    s32         surround;           /* +0x18 0, 0x4c (left behind) or 0x52 (right behind) */
    s32         pitch;              /* +0x1c (-1 the sound's) */
} RsPlay;

/* a voice's change (pan, pitch, fade, mix, stop; 0x24 B) */
typedef struct RsVoiceCmd {
    s32         handle;             /* +0x00 */
    s32         arg;                /* +0x04 */
    s32         fadeMs;             /* +0x08 */
    s32         volume[2];          /* +0x0c */
    s32         surround;           /* +0x14 */
    s32         flag;               /* +0x18 */
    s32         value;              /* +0x1c */
    s32         pitch;              /* +0x20 */
} RsVoiceCmd;

/* the commands (and calls) */
#define RSC_INIT                0x01    /* (the stream count): 0x221 */
#define RSC_VOLUME              0x02    /* a master volume */
#define RSC_LOAD                0x05    /* a sample (a call) */
#define RSC_LOAD_STREAM         0x07
#define RSC_PLAY                0x08
#define RSC_STOP                0x09
#define RSC_PAUSE               0x0a    /* toggled */
#define RSC_STOP_ALL            0x0b
#define RSC_DURATION            0x0f    /* a sample's, ms (a call) */
#define RSC_PITCH               0x10    /* a sample's (a call) */
#define RSC_PAN                 0x11
#define RSC_SET_PITCH           0x12
#define RSC_FADE                0x13
#define RSC_MIX                 0x15
#define RSC_GROUP_VOLUME        0x16
#define RSC_GROUP_PAUSE         0x17    /* toggled */
#define RSC_GROUP_STOP          0x18
#define RSC_PCM_ALLOC           0x1a    /* a PCM stream (the movies') */
#define RSC_PCM_BUFFER          0x1b
#define RSC_PCM_PLAY            0x1c
#define RSC_PCM_STOP            0x1e
#define RSC_PCM_POSITION        0x1f
#define RSC_BUFFER_A            0x20    /* the first command buffer sent */
#define RSC_BUFFER_B            0x21
#define RSC_RESET               0x23
#define RSC_RESET_IOP           0x24
#define RSC_POLL                0x26

/* the errors */
#define RS_ERR_NO_VOICE         (-0x64)
#define RS_ERR_NO_SAMPLE_SLOT   (-0x65)
#define RS_ERR_NO_HANDLE        (-0x69)
#define RS_ERR_NO_SOUND         (-0x6a)
#define RS_ERR_NO_STREAM_SLOT   (-0x6b)
#define RS_ERR_PAN              (-0x6d)
#define RS_ERR_INIT             (-0x6e)
#define RS_ERR_VOLUME           (-0x6f)
#define RS_ERR_STALE_HANDLE     (-0x70)
#define RS_ERR_PITCH            (-0x71)
#define RS_ERR_NO_FILE          (-0x72)
#define RS_ERR_MASTER_VOLUME    (-0x74)

/* RainbowPS2Snd (0x98c0 B) */
struct RainbowPS2Snd {
    sceSifClientData rpcBufA;       /* +0x0000 0x12346: the first command buffer */
    sceSifClientData rpcBufB;       /* +0x0028 0x23456: the second */
    sceSifClientData rpcCall;       /* +0x0050 0x34567: the direct calls */
    s32         curBuffer;          /* +0x0078 1 or 2: the buffer filling */
    s32         seqA;               /* +0x007c the buffers' send counts (from 1) */
    s32         seqB;               /* +0x0080 */
    char        path[0x104];        /* +0x0084 the file being opened */
    u8          pad188[0x38];
    u8          send[0x140];        /* +0x01c0 a call's arguments */
    u8          recv[0x40];         /* +0x0300 its reply */
    u8          voiceUsed[RS_CORES][RS_VOICES]; /* +0x0340 */
    s32         volumes[3];         /* +0x0370 100 */
    u32         streamCount;        /* +0x037c Init's */
    RsSound     samples[RS_MAX_SAMPLES]; /* +0x0380 by sound id (its left half) */
    s32        *streamUsed;         /* +0x09c0 [streamCount] */
    s32         pcmStream;          /* +0x09c4 the PCM stream (-1) */
    float      *streamAge;          /* +0x09c8 [streamCount] since freed (to 180) */
    RsSound    *streams;            /* +0x09cc [streamCount] */
    u16         voiceSeq[RS_CORES][RS_VOICES]; /* +0x09d0 bumped a use (to 500) */
    RsVoice     voices[RS_CORES][RS_VOICES]; /* +0x0a30 */
    u32         sampleCount;        /* +0x0df0 the sample ids handed out */
    s32         outputMode;         /* +0x0df4 0 mono, 1 stereo, 3 surround (1) */
    s32         haveStreams;        /* +0x0df8 the stream table read */
    s32         cmdIndex;           /* +0x0dfc the last command queued (-1) */
    s32         maxCommands;        /* +0x0e00 the most a buffer held */
    u8          pade04[0x3c];
    RsCommandBuffer bufA;           /* +0x0e40 */
    u8          pad5348[0x38];
    RsCommandBuffer bufB;           /* +0x5380 */
    RsCommandBuffer *cur;           /* +0x9888 */
    ContainerList loaded;           /* +0x988c RsLoadedSample * */
    struct NamedTable *streamTable; /* +0x98a0 the streams (RsStreamInfo) */
    struct NamedTable *soundNames;  /* +0x98a4 the sounds' files (PSXSound *, then their
                                       sound ids) */
    s32         sectorBase;         /* +0x98a8 "audio\audio.res"'s first sector */
    u8          pad98ac[0x14];
};

RainbowPS2Snd *RainbowPS2Snd_ctor(RainbowPS2Snd *snd);                          /* 0x002efd30 */
RainbowPS2Snd *RainbowPS2Snd_dtor(RainbowPS2Snd *snd, short flag);              /* 0x002f0020 */
s32   RainbowPS2Snd_Call(RainbowPS2Snd *snd, s32 fno, const void *send, s32 size); /* 0x002f0150 */
s32   RainbowPS2Snd_SendBuffer(RainbowPS2Snd *snd, s32 fno, void *unused, s32 size); /* 0x002f01f0 */
s16   RainbowPS2Snd_NextSample(RainbowPS2Snd *snd);                             /* 0x002f0340 */
s32   RainbowPS2Snd_AllocStream(RainbowPS2Snd *snd);                            /* 0x002f0370 */
s32   RainbowPS2Snd_FindStream(RainbowPS2Snd *snd, const char *name);           /* 0x002f0440 */
void  RainbowPS2Snd_FreeStream(RainbowPS2Snd *snd, s32 stream);                 /* 0x002f0510 */
s32   RainbowPS2Snd_AllocVoice(RainbowPS2Snd *snd, s32 sound, s32 group, s32 stream,
                               s32 loop);                                        /* 0x002f0540 */
int   RainbowPS2Snd_AllocVoicePair(RainbowPS2Snd *snd, s32 soundL, s32 soundR, s32 group,
                                   s32 stream, u8 loop, s32 *left, s32 *right); /* 0x002f08e0 */
void  RainbowPS2Snd_FreeVoice(RainbowPS2Snd *snd, s32 voice);                   /* 0x002f1090 */
void  RainbowPS2Snd_LoadDriver(void);                                           /* 0x002f1120 */
int   RainbowPS2Snd_Init(RainbowPS2Snd *snd, s32 capacity);                     /* 0x002f1130 */
void  RainbowPS2Snd_SetOutputMode(RainbowPS2Snd *snd, s32 mode);                /* 0x002f12c0 */
s32   RainbowPS2Snd_GetOutputMode(RainbowPS2Snd *snd);                          /* 0x002f12d0 */
s32   RainbowPS2Snd_ResetIop(RainbowPS2Snd *snd);                               /* 0x002f12e0 */
s32   RainbowPS2Snd_Flush(RainbowPS2Snd *snd);                                  /* 0x002f1380 */
s32   RainbowPS2Snd_Poll(RainbowPS2Snd *snd);                                   /* 0x002f1450 */
s32   RainbowPS2Snd_Update(RainbowPS2Snd *snd, float dt);                       /* 0x002f1460 */
void  RainbowPS2Snd_Reset(RainbowPS2Snd *snd);                                  /* 0x002f1820 */
int   RainbowPS2Snd_OpenStream(RainbowPS2Snd *snd, const char *name, s32 *streamId); /* 0x002f19d0 */
s32   RainbowPS2Snd_LoadStreamTable(RainbowPS2Snd *snd, const char *name);      /* 0x002f1a20 */
s32   RainbowPS2Snd_LoadSample(RainbowPS2Snd *snd, const char *name, s32 groupSlot, s32 loop,
                               s32 stereo, s32 stream);                         /* 0x002f1ca0 */
s32   RainbowPS2Snd_PlayStream(RainbowPS2Snd *snd, const char *name, float *length, u32 groupSlot,
                               s32 stereo, s32 loop, s32 volume, s32 pan, s32 pitch,
                               s32 streamId);                                   /* 0x002f2720 */
s32   RainbowPS2Snd_SetVolume(RainbowPS2Snd *snd, s32 target, s32 volume, s32 a, s32 b,
                              int now);                                         /* 0x002f2e40 */
float RainbowPS2Snd_GetVoiceTime(RainbowPS2Snd *snd, s32 handle);               /* 0x002f2fa0 */
s32   RainbowPS2Snd_TogglePause(RainbowPS2Snd *snd, s32 handle);                /* 0x002f3040 */
s32   RainbowPS2Snd_SetPaused(RainbowPS2Snd *snd, s32 handle, s32 pause);        /* 0x002f3190 */
s32   RainbowPS2Snd_StopVoice(RainbowPS2Snd *snd, s32 handle, s32 stereo, s32 now); /* 0x002f3280 */
s32   RainbowPS2Snd_PcmAlloc(RainbowPS2Snd *snd);                               /* 0x002f34e0 */
u32   RainbowPS2Snd_PcmBuffer(RainbowPS2Snd *snd, s32 stream);                  /* 0x002f3550 */
s32   RainbowPS2Snd_PcmPlay(RainbowPS2Snd *snd, s32 stream);                    /* 0x002f3590 */
s32   RainbowPS2Snd_PcmStop(RainbowPS2Snd *snd, s32 stream);                    /* 0x002f35d0 */
u32   RainbowPS2Snd_PcmPosition(RainbowPS2Snd *snd, s32 stream);                /* 0x002f3640 */
s32   RainbowPS2Snd_PlaySample(RainbowPS2Snd *snd, s32 soundId, s32 stereo, s32 stream,
                               s32 loop, s32 volume, s32 pan, s32 pitch, int now); /* 0x002f3680 */
s32   RainbowPS2Snd_VoiceState(RainbowPS2Snd *snd, s32 handle);                 /* 0x002f3c10 */
float RainbowPS2Snd_SampleDuration(RainbowPS2Snd *snd, s32 soundId);            /* 0x002f3c90 */
s32   RainbowPS2Snd_SamplePitch(RainbowPS2Snd *snd, s32 soundId);               /* 0x002f3cd0 */
float RainbowPS2Snd_StreamDuration(RainbowPS2Snd *snd, s32 streamId);           /* 0x002f3d00 */
s32   RainbowPS2Snd_StreamPitch(RainbowPS2Snd *snd, s32 streamId);              /* 0x002f3d40 */
s32   RainbowPS2Snd_SetVoicePan(RainbowPS2Snd *snd, s32 handle, s32 pan);       /* 0x002f3d80 */
s32   RainbowPS2Snd_SetVoicePitch(RainbowPS2Snd *snd, s32 handle, s32 pitch, s32 a,
                                  s32 b);                                       /* 0x002f40f0 */
s32   RainbowPS2Snd_SetVoiceVolume(RainbowPS2Snd *snd, u32 handle, s32 stereo, s32 volume,
                                   s32 x, s32 fadeMs);                          /* 0x002f4260 */
s32   RainbowPS2Snd_SetVoiceMix(RainbowPS2Snd *snd, s32 handle, s32 volume, s32 pan, s32 pitch,
                                s32 a, s32 b, s32 c, s32 d, s32 e);             /* 0x002f4500 */
s32   RainbowPS2Snd_StopAll(RainbowPS2Snd *snd);                                /* 0x002f4930 */
s32   RainbowPS2Snd_SetGroupVolume(RainbowPS2Snd *snd, u32 slot, s32 volume);   /* 0x002f4a40 */
s32   RainbowPS2Snd_ToggleGroupPause(RainbowPS2Snd *snd, s32 slot, int now);    /* 0x002f4b40 */
s32   RainbowPS2Snd_StopGroup(RainbowPS2Snd *snd, u32 slot);                    /* 0x002f4c40 */
int   RainbowPS2Snd_VoiceValid(RainbowPS2Snd *snd, s32 handle);                 /* 0x002f4da0 */
void  RainbowPS2Snd_LoadSoundNames(RainbowPS2Snd *snd, void *file);             /* 0x002f4e00 */
void  RainbowPS2Snd_ClearSounds(RainbowPS2Snd *snd);                            /* 0x002f4ea0 */
s32   RainbowPS2Snd_LoadResources(RainbowPS2Snd *snd);                          /* 0x002f4f10 */
s32   RainbowPS2Snd_RegisterSample(RainbowPS2Snd *snd, const char *path);       /* 0x002f5010 */
void  RainbowPS2Snd_AcquireSample(RainbowPS2Snd *snd, s32 index);              /* 0x002f5030 */
void  RainbowPS2Snd_AttachSample(RainbowPS2Snd *snd, s32 index, PSXSound *sound); /* 0x002f5050 */
s32   RainbowPS2Snd_SampleSound(RainbowPS2Snd *snd, s32 index);                 /* 0x002f5070 */
void  RainbowPS2Snd_FreeStreamTable(RainbowPS2Snd *snd);                        /* 0x002f5090 */
int   RainbowPS2Snd_UnregisterSample(RainbowPS2Snd *snd, const char *name);     /* 0x002f5130 */
ContainerList *ContainerList_Loaded_ctor(ContainerList *self);                  /* 0x002f51c0 */
int   ContainerList_Loaded_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002f51f0 */
int   ContainerList_Loaded_Add(ContainerList *self, RsLoadedSample *item);      /* 0x002f5270 */
int   ContainerList_Loaded_Remove(ContainerList *self, RsLoadedSample *item);   /* 0x002f52f0 */
RsLoadedSample *ContainerList_Loaded_Get(ContainerList *self, s32 i);           /* 0x002f5370 */
void  ContainerList_Loaded_Clear(ContainerList *self);                          /* 0x002f5390 */
int   ContainerList_Loaded_Grow(ContainerList *self, s32 capacity);             /* 0x002f53d0 */

#endif /* CURATED_RAINBOW_PS2_SND_H */

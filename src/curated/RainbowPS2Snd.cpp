/* RainbowPS2Snd.cpp - curated reconstruction of TU "RainbowPS2Snd.cpp"
 * (0x2efd30-0x2f546f, its name at 0x43c2f0): RainbowPS2Snd (curated/
 * rainbow_ps2_snd.h), the EE side of the IOP sound driver PS2SOUND.IRX
 * that PSXSoundInterface embeds at +0xc0. It binds three SIF RPC clients;
 * most requests go as commands into one of two buffers (sent whole when
 * full or flushed), loads, the info queries and the PCM streams as calls.
 * It mirrors the SPU2's 2 x 24 voices (which are free, how long they have
 * played or idled) to hand out voice handles, keeps the samples' and
 * streams' tables, the sound names (the PSXSounds registered) and the
 * stream table ("Songs"). Its ContainerList copy ends the TU.
 * QuadzillaOverlayManager.cpp ends before it; QuadzillaUIInfo.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/rainbow_ps2_snd.h"
#include "curated/psx_file_io.h"        /* PSXFile, fopen, fclose */
#include "curated/data_access.h"        /* File_Open, File_Close, File_GetSectors */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, NamedTable */

extern int   sceSifBindRpc(sceSifClientData *cd, u32 id, int mode);              /* 0x0035d058 */
extern int   sceSifCallRpc(sceSifClientData *cd, u32 fno, u32 mode, void *send, int ssize,
                           void *recv, int rsize, void *endFunc, void *endParam); /* 0x0035d228 */
extern int   sceSifCheckStatRpc(sceSifClientData *cd);                          /* 0x0035d418 */
extern int   LoadModule(const char *name);                                      /* 0x00333c80 */
extern NamedTable *NamedTable_ctor(NamedTable *self);                           /* 0x001ae000 */
extern int   PSXSound_LoadSample(PSXSound *self, const char *name);                               /* 0x0014e410 */

extern char  g_audioDir[];                      /* 0x00405590 "audio\" */

static const char kFile[] = "RainbowPS2Snd.cpp";
static const char kListFile[] = "ContainerList.h";

#define RS_BIND_BUF_A           0x12346
#define RS_BIND_BUF_B           0x23456
#define RS_BIND_CALL            0x34567
#define RS_INIT_OK              0x221
#define RS_IDLE_MAX             180.0f
#define RS_IDLE_REUSE           2.5f
#define RS_IDLE_STOPPED         3.0f    /* a stopped sample's: free at once */
#define NT_CALL(t, slot, T)     VIRTUAL_CALL((t), vtbl, (slot), T)
#define NT_SLOT_DTOR            0x08
#define NT_SLOT_RELEASE         0x10

/* a stopped voice: free; a stream's idles from 0, a sample's at once
   (inlined) */
/* a play's and a load's words (see RsVoiceWords) */
struct RsPlayWords { s32 w0, w1, w2, w3, w4, w5, w6, w7; };
struct RsLoadWords { s32 w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11; };
/* RsLoad without the padding members: a struct copy moves the members only */
struct RsLoadM { u32 ids; u8 stream; u32 group; u8 stereo; u8 loop; s32 start[2]; s32 end[2]; s32 sectors[2]; u32 size[2]; };
/* PlayStream's load record (as RsLoadM, its bytes signed: the copy reads them with lb) */
struct RsLoadC { u32 ids; char stream; u32 group; char stereo; char loop; s32 start[2]; s32 end[2]; s32 sectors[2]; u32 size[2]; };
/* PlaySample's play record (as RsPlay, the voices and levels as fields of their own: the original keeps each
   level's address in a register) */
struct RsPlayS { u32 ids; u32 stream; s32 voiceL, voiceR, volL, volR, surround, pitch; };

static inline void RainbowPS2Snd_Release(RainbowPS2Snd *self, s32 core, s32 v)
{
    RsVoice *e;

    self->voiceUsed[core][v] = 0;
    e = &self->voices[core][v];
    if ((e->flags & RSV_STREAM))
        self->voices[core][v].idle = 0.0f;
    else
        self->voices[core][v].idle = RS_IDLE_STOPPED;
}

/* the same with the used table reached through a pointer (the index first
   in the functions compiled without the global optimizer) */
static inline void RainbowPS2Snd_ReleaseP(RainbowPS2Snd *self, s32 core, s32 v)
{
    ((u8 (*)[RS_VOICES])self->voiceUsed)[core][v] = 0;
    if ((self->voices[core][v].flags & RSV_STREAM))
        self->voices[core][v].idle = 0.0f;
    else
        self->voices[core][v].idle = RS_IDLE_STOPPED;
}

/* the next command of the buffer filling (a full one sent first), its kind
   set (inlined) */
/* a command queued without the flush check (the caller checked first) */
static inline void RainbowPS2Snd_Push(RainbowPS2Snd *self, s32 kind)
{
    self->cmdIndex++;
    self->cur->count++;
    self->cur->cmds[self->cmdIndex].kind = kind;
}

static inline void RainbowPS2Snd_Queue(RainbowPS2Snd *self, s32 kind)
{
    if (self->cmdIndex + 1 == RS_MAX_COMMANDS)
        RainbowPS2Snd_Flush(self);
    self->cmdIndex++;
    self->cur->count++;
    self->cur->cmds[self->cmdIndex].kind = kind;
}

/* a voice cleared (inlined) */
static inline void RsVoice_Clear(RsVoice *e)
{
    BIT_OF(e->flags, 0, 0) = 0;
    BIT_OF(e->flags, 0, 1) = 0;
    BIT_OF(e->flags, 0, 2) = 0;
    BIT_OF(e->flags, 0, 3) = 0;
    e->sound = -1;
    e->group = -1;
    e->time = 0.0f;
    e->idle = RS_IDLE_MAX;
}

/* a voice taken for sound (inlined) */
static inline void RsVoice_Take(RsVoice *e, s32 sound, s32 group, s32 stream, u8 loop)
{
    BIT_OF(e->flags, 0, 0) = stream;
    BIT_OF(e->flags, 0, 1) = loop;
    BIT_OF(e->flags, 0, 2) = 0;
    BIT_OF(e->flags, 0, 3) = 0;
    e->sound = sound;
    e->group = group;
    e->time = 0.0f;
    e->idle = 0.0f;
}

/* 0x002efd30 (752 B) the stereo output, every voice free and idle, the
   first buffer filling; nothing bound (Init) */
RainbowPS2Snd *RainbowPS2Snd_ctor(RainbowPS2Snd *volatile self)
{
    s32 core;
    s32 v;

    ContainerList_Loaded_ctor(&self->loaded);
    self->cmdIndex = -1;
    self->sampleCount = 0;
    self->volumes[0] = 100;
    self->volumes[1] = 100;
    self->volumes[2] = 100;
    self->outputMode = 1;
    self->haveStreams = 0;
    self->curBuffer = 1;
    self->seqA = 1;
    self->seqB = 1;
    {
        RainbowPS2Snd *s = self;

        s->cur = &s->bufA;
    }
    self->maxCommands = 0;
    self->streamUsed = NULL;
    self->pcmStream = -1;
    self->streamAge = NULL;
    self->streams = NULL;
    self->streamCount = 0;
    self->path[0] = '\0';
    self->sectorBase = 0;
    ContainerList_Loaded_Init(&self->loaded, 0x10, 0x10);
    for (core = 0; core < RS_CORES; core++) {
        for (v = 0; v < RS_VOICES; v++) {
            self->voiceUsed[core][v] = 0;
            self->voiceSeq[core][v] = 0;
            RsVoice_Clear(&self->voices[core][v]);
        }
    }
    memset(&self->bufA, 0, sizeof(RsCommandBuffer));
    memset(&self->bufB, 0, sizeof(RsCommandBuffer));
    memset(&self->rpcCall, 0, sizeof(sceSifClientData));
    memset(&self->rpcBufA, 0, sizeof(sceSifClientData));
    memset(&self->rpcBufB, 0, sizeof(sceSifClientData));
    self->cur->count = 0;
    self->streamTable = NULL;
    self->soundNames = NULL;
    return self;
}

/* 0x002f0020 (292 B) the stream tables, the samples loaded, the stream
   table and the sound names freed */
RainbowPS2Snd *RainbowPS2Snd_dtor(RainbowPS2Snd *self, short flag)
{
    RsLoadedSample *e;

    if (self != NULL) {
        if (self->streamUsed != NULL)
            Mem_FreeUntagged(self->streamUsed);
        if (self->streamAge != NULL)
            Mem_FreeUntagged(self->streamAge);
        if (self->streams != NULL)
            Mem_FreeUntagged(self->streams);
        while (self->loaded.count > 0) {
            e = ContainerList_Loaded_Get(&self->loaded, 0);
            ContainerList_Loaded_Remove(&self->loaded, e);
            Mem_Delete(e);
        }
        RainbowPS2Snd_FreeStreamTable(self);
        if (self->soundNames != NULL)
            NT_CALL(self->soundNames, NT_SLOT_RELEASE, void (*)(NamedTable *))(self->soundNames);
        if (&self->loaded != NULL)                              /* ~ContainerList (inlined) */
            Mem_FreeUntagged(self->loaded.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002f0150 (152 B) a direct call fno with size bytes of send (rounded
   to 16); the reply's first word */
s32 RainbowPS2Snd_Call(RainbowPS2Snd *self, s32 fno, const void *send, s32 size)
{
    memset(self->send, 0, 0x134);
    memcpy(self->send, send, size);
    sceSifCallRpc(&self->rpcCall, fno, 0, self->send, (size + 0xf) & ~0xf, self->recv, 0x20, NULL,
                  NULL);
    return *(s32 *)self->recv;
}

/* 0x002f01f0 (336 B) the buffer filling sent (once its client is idle)
   with fno, no wait; the other one fills next. 0 */
s32 RainbowPS2Snd_SendBuffer(RainbowPS2Snd *self, s32 fno, void *unused, s32 size)
{
    u32 qwc = (u32)(size + 0xf) >> 4;

    if (self->curBuffer == 1) {
        self->cur->seq = self->seqA;
        self->seqA++;
        while (sceSifCheckStatRpc(&self->rpcBufA) != 0) {
        }
        sceSifCallRpc(&self->rpcBufA, fno, 1, &self->bufA, qwc << 4, self->recv, 0x20, NULL, NULL);
        self->curBuffer = 2;
        self->cur = &self->bufB;
    } else if (self->curBuffer == 2) {
        self->cur->seq = self->seqB;
        self->seqB++;
        while (sceSifCheckStatRpc(&self->rpcBufB) != 0) {
        }
        sceSifCallRpc(&self->rpcBufB, fno, 1, &self->bufB, qwc << 4, self->recv, 0x20, NULL, NULL);
        self->curBuffer = 1;
        self->cur = &self->bufA;
    }
    return 0;
}

/* 0x002f0340 (48 B) the next sample id (from 1); -1 past 200 */
s16 RainbowPS2Snd_NextSample(RainbowPS2Snd *self)
{
    u32 n = self->sampleCount + 1;

    if (n > RS_MAX_SAMPLES)
        return -1;
    self->sampleCount = n;
    return (s16)self->sampleCount;
}

/* 0x002f0370 (204 B) the free stream idle longest, taken; -1 none */
s32 RainbowPS2Snd_AllocStream(RainbowPS2Snd *self)
{
    float best = 0.0f;
    s32 found = -1;
    u32 i;
    float age;

    for (i = 0; i < self->streamCount; i++) {
        if (self->streamUsed[i] == 0) {
            if (best == 0.0f) {
                found = i;
                best = self->streamAge[i];
            } else if ((age = self->streamAge[i]) > best) {
                found = i;
                best = age;
            }
        }
    }
    if (!(found == -1)) {
        self->streamUsed[found] = 1;
        self->streamAge[found] = 0.0f;
        return found;
    }
    return -1;
}

/* 0x002f0440 (208 B) name's index in the stream table (a trailing line
   break cut off name itself, as the original); -1 */
s32 RainbowPS2Snd_FindStream(RainbowPS2Snd *self, const char *name)
{
    char *s = (char *)name;
    s32 n = strlen(s);
    s32 i;

    if (s[n - 1] == '\n' || s[n - 1] == '\r')
        s[n - 1] = '\0';
    if (self->haveStreams != 0) {
        for (i = 0; i < self->streamTable->count; i++) {
            if (stricmp(self->streamTable->entries[i].name, name) == 0)
                return i;
        }
    }
    return -1;
}

/* 0x002f0510 (48 B) */
void RainbowPS2Snd_FreeStream(RainbowPS2Snd *self, s32 stream)
{
    if (stream >= 0 && (u32)stream < self->streamCount)
        self->streamUsed[stream] = 0;
}

/* 0x002f0540 (928 B) a free voice idle longest (past 2.5 s; one past 180
   ends the search) for sound: samples from core 0's first, streams from
   core 1's last. Its handle; -1 none */
s32 RainbowPS2Snd_AllocVoice(RainbowPS2Snd *self, s32 sound, s32 group, s32 stream, s32 loop)
{
    float best;
    float idle;
    s32 h;
    u16 bc, bv;
    s16 core;
    s16 v;
    s32 found;

    found = 0;
    best = 0.0f;
    if (stream == 0) {
        for (core = 0; core < RS_CORES; core++) {
            for (v = 0; v < RS_VOICES; v++) {
                if (self->voiceUsed[core][v] == 0 && (idle = self->voices[core][v].idle) > RS_IDLE_REUSE) {
                    if (best == 0.0f) {
                        best = idle;
                        bc = core;
                        bv = v;
                        found = 1;
                    } else if (idle > best) {
                        best = idle;
                        bc = core;
                        bv = v;
                        found = 1;
                    }
                }
                if (found == 1 && best >= RS_IDLE_MAX)
                    break;
            }
            if (found == 1 && best >= RS_IDLE_MAX)
                break;
        }
    } else {
        for (core = RS_CORES - 1; core >= 0; core--) {
            for (v = RS_VOICES - 1; v >= 0; v--) {
                if (self->voiceUsed[core][v] == 0 && (idle = self->voices[core][v].idle) > RS_IDLE_REUSE) {
                    if (best == 0.0f) {
                        best = idle;
                        bc = core;
                        bv = v;
                        found = 1;
                    } else if (idle > best) {
                        best = idle;
                        bc = core;
                        bv = v;
                        found = 1;
                    }
                }
                if (found == 1 && best >= RS_IDLE_MAX)
                    break;
            }
            if (found == 1 && best >= RS_IDLE_MAX)
                break;
        }
    }
    if (!found)
        return -1;
    self->voiceUsed[bc][bv] = 1;
    self->voiceSeq[bc][bv]++;
    if (self->voiceSeq[bc][bv] > 500)
        self->voiceSeq[bc][bv] = 0;
    h = bc | ((s16)self->voiceSeq[bc][bv] << 6 | bv << 1);
    RsVoice_Take(&self->voices[bc][bv], sound, group, stream, loop);
    return h;
}

/* one voice v of core c looked at for AllocVoicePair: the first two idle past 2.5, each the
   longest idle (a macro over its locals). The voice's idle time is read at each use: kept
   in a local it is coloured after the loop's hoisted constants */
#define RS_PAIR_STEP(c, v)                                                                \
    if (self->voiceUsed[c][v] == 0 && self->voices[c][v].idle > RS_IDLE_REUSE) {          \
        if (!found0) {                                                                    \
            if (best0 == 0.0f) {                                                          \
                best0 = self->voices[c][v].idle;                                          \
                bc0 = c;                                                                  \
                bv0 = v;                                                                  \
                found0 = 1;                                                               \
            } else if (self->voices[c][v].idle > best0) {                                 \
                best0 = self->voices[c][v].idle;                                          \
                bc0 = c;                                                                  \
                bv0 = v;                                                                  \
                found0 = 1;                                                               \
            }                                                                             \
        } else if (!found1) {                                                             \
            if (best1 == 0.0f) {                                                          \
                best1 = self->voices[c][v].idle;                                          \
                bc1 = c;                                                                  \
                bv1 = v;                                                                  \
                found1 = 1;                                                               \
            } else if (self->voices[c][v].idle > best1) {                                 \
                best1 = self->voices[c][v].idle;                                          \
                bc1 = c;                                                                  \
                bv1 = v;                                                                  \
                found1 = 1;                                                               \
            }                                                                             \
        }                                                                                 \
    }
#define RS_PAIR_DONE (found0 == 1 && found1 == 1 && best0 >= RS_IDLE_MAX && best1 >= RS_IDLE_MAX)

/* 0x002f08e0 (1956 B) two free voices on one core for a stereo sound
   (samples: core 0 first, upwards; streams: core 1 first, downwards);
   their handles. 0 none */
int RainbowPS2Snd_AllocVoicePair(RainbowPS2Snd *self, s32 soundL, s32 soundR, s32 group,
                                 s32 stream, s32 loop, s32 *left, s32 *right)
{
    float best0, best1;
    u16 bc0, bc1, bv1, bv0;
    s16 i;
    s32 found0, found1;
    s32 hl, hr;

    found0 = 0;
    *left = -1;
    *right = -1;
    found1 = 0;
    best0 = 0.0f;
    best1 = 0.0f;
    if (stream == 0) {
        for (i = 0; i < RS_VOICES; i++) {
            RS_PAIR_STEP(0, i)
            if (RS_PAIR_DONE)
                break;
        }
        if (!found0 || !found1) {
            found0 = 0;
            found1 = 0;
            best0 = 0.0f;
            best1 = 0.0f;
            for (i = 0; i < RS_VOICES; i++) {
                RS_PAIR_STEP(1, i)
                if (RS_PAIR_DONE)
                    break;
            }
        }
    } else {
        for (i = RS_VOICES - 1; i >= 0; i--) {
            RS_PAIR_STEP(1, i)
            if (RS_PAIR_DONE)
                break;
        }
        if (!found0 || !found1) {
            found0 = 0;
            found1 = 0;
            best1 = best0 = 0.0f;
            for (i = RS_VOICES - 1; i >= 0; i--) {
                RS_PAIR_STEP(0, i)
                if (RS_PAIR_DONE)
                    break;
            }
        }
    }
    if (!found0 || !found1)
        return 0;
    self->voiceUsed[bc0][bv0] = 1;
    self->voiceUsed[bc1][bv1] = 1;
    self->voiceSeq[bc0][bv0]++;
    if (self->voiceSeq[bc0][bv0] > 500)
        self->voiceSeq[bc0][bv0] = 0;
    self->voiceSeq[bc1][bv1]++;
    if (self->voiceSeq[bc1][bv1] > 500)
        self->voiceSeq[bc1][bv1] = 0;
    hl = bc0 | ((s16)self->voiceSeq[bc0][bv0] << 6 | bv0 << 1);
    s32 seq = (s16)self->voiceSeq[bc1][bv1];

    seq <<= 6;
    hr = bc1 | (seq | bv1 << 1);
    *left = hl;
    *right = hr;
    RsVoice_Take(&self->voices[bc0][bv0], soundL, group, stream, loop);
    RsVoice_Take(&self->voices[bc1][bv1], soundR, group, stream, loop);
    return 1;
}

/* 0x002f1090 (140 B) a voice handle's voice freed (if still its) */
#pragma global_optimizer off
void RainbowPS2Snd_FreeVoice(RainbowPS2Snd *self, s32 voice)
{
    if (((voice >> 6) & 0xffff) == ((u16 (*)[RS_VOICES])self->voiceSeq)[voice & 1][(voice >> 1) & 0x1f])
        RainbowPS2Snd_ReleaseP(self, voice & 1, (voice >> 1) & 0x1f);
}
#pragma global_optimizer reset

/* 0x002f1120 (12 B) */
void RainbowPS2Snd_LoadDriver(void)
{
    LoadModule("PS2SOUND.IRX");
}

/* 0x002f1130 (388 B) the driver loaded; capacity streams' tables; the
   three clients bound (a bind's error returned); the driver initialised
   with the stream count: 0, RS_ERR_INIT */
int RainbowPS2Snd_Init(RainbowPS2Snd *self, s32 capacity)
{
    s32 r;
    u32 i;

    RainbowPS2Snd_LoadDriver();
    self->streamCount = capacity;
    self->streamUsed = (s32 *)Mem_Alloc(self->streamCount << 2, kFile, 856);
    self->streamAge = (float *)Mem_Alloc(self->streamCount << 2, kFile, 857);
    self->streams = (RsSound *)Mem_Alloc(self->streamCount << 3, kFile, 858);
    for (i = 0; i < self->streamCount; i++) {
        self->streamUsed[i] = 0;
        self->streamAge[i] = RS_IDLE_MAX;
    }
    do {
        r = sceSifBindRpc(&self->rpcBufA, RS_BIND_BUF_A, 1);
        if (r < 0)
            return r;
        r = sceSifBindRpc(&self->rpcBufB, RS_BIND_BUF_B, 1);
        if (r < 0)
            return r;
        r = sceSifBindRpc(&self->rpcCall, RS_BIND_CALL, 0);
        if (r < 0)
            return r;
    } while (self->rpcBufA.serve == NULL || self->rpcBufB.serve == NULL ||
             self->rpcCall.serve == NULL);
    return (!(RainbowPS2Snd_Call(self, RSC_INIT, &self->streamCount, 4) != RS_INIT_OK)) ? 0
                                                                                   : RS_ERR_INIT;
}

/* 0x002f12c0 (8 B) */
void RainbowPS2Snd_SetOutputMode(RainbowPS2Snd *self, s32 mode)
{
    self->outputMode = mode;
}

/* 0x002f12d0 (8 B) */
s32 RainbowPS2Snd_GetOutputMode(RainbowPS2Snd *self)
{
    return self->outputMode;
}

/* 0x002f12e0 (152 B) the driver told to reset; a loop over the sound
   names doing nothing follows (as the original) */
s32 RainbowPS2Snd_ResetIop(RainbowPS2Snd *self)
{
    s32 r = RainbowPS2Snd_Call(self, RSC_RESET_IOP, NULL, 0);
    s32 i;

    for (i = 0; i < self->soundNames->count; i++) {
    }
    return r;
}

/* 0x002f1380 (192 B) the commands queued sent (the most kept), the buffer
   then cleared. 0 */
s32 RainbowPS2Snd_Flush(RainbowPS2Snd *self)
{
    s32 r;

    if (self->cmdIndex == -1)
        return 0;
    self->maxCommands = (self->maxCommands > self->cur->count) ? self->maxCommands : self->cur->count;
    r = RainbowPS2Snd_SendBuffer(self, (self->curBuffer == 1) ? RSC_BUFFER_A : RSC_BUFFER_B,
                                 &self->cur, sizeof(RsCommandBuffer));
    self->cmdIndex = -1;
    self->cur->count = 0;
    memset(self->cur, 0, sizeof(RsCommandBuffer));
    return r;
}

/* 0x002f1450 (16 B) */
s32 RainbowPS2Snd_Poll(RainbowPS2Snd *self)
{
    return RainbowPS2Snd_Call(self, RSC_POLL, NULL, 0);
}

/* 0x002f1460 (960 B) the voices aged dt: a sound playing is done a
   quarter (a stream half) of a second past its length, a loop half a
   second into its fade; a free one idles on (to 180; a stream voice idle
   past 1 s gives its stream back). Then a stream used by no voice (but
   the PCM one) is freed, a free one ages. The original leaves v0 as it
   is; 0 here */
s32 RainbowPS2Snd_Update(RainbowPS2Snd *self, float dt)
{
    float length;
    s32 core;
    s32 found;
    s32 v;
    u32 i;

    for (core = 0; core < RS_CORES; core++) {
        for (v = 0; v < RS_VOICES; v++) {
            if (self->voiceUsed[core][v] != 0 && !BIT_OF(self->voices[core][v].flags, 0, 1) &&
                !BIT_OF(self->voices[core][v].flags, 0, 3)) {
                self->voices[core][v].time += dt;
                if (!(BIT_OF(self->voices[core][v].flags, 0, 0)))
                    length = self->samples[self->voices[core][v].sound].duration;
                else
                    length = self->streams[self->voices[core][v].sound].duration;
                if (!BIT_OF(self->voices[core][v].flags, 0, 0)) {
                    if (!(self->voices[core][v].time < 0.25f + length)) {
                        self->voiceUsed[core][v] = 0;
                        self->voices[core][v].idle = RS_IDLE_STOPPED;
                    }
                } else if (!(self->voices[core][v].time < 0.5f + length)) {
                    self->voiceUsed[core][v] = 0;
                }
            } else if (self->voiceUsed[core][v] == 0) {
                if (self->streamUsed[self->voices[core][v].sound] != 0 && BIT_OF(self->voices[core][v].flags, 0, 0) &&
                    !(self->voices[core][v].idle <= 1.0f)) {
                    RainbowPS2Snd_FreeStream(self, self->voices[core][v].sound);
                    BIT_OF(self->voices[core][v].flags, 0, 0) = 0;
                }
                if (self->voices[core][v].idle < RS_IDLE_MAX)
                    self->voices[core][v].idle += dt;
            } else if (self->voiceUsed[core][v] != 0 && BIT_OF(self->voices[core][v].flags, 0, 1)) {
                if (BIT_OF(self->voices[core][v].flags, 0, 2))
                    self->voices[core][v].time += dt;
                if (BIT_OF(self->voices[core][v].flags, 0, 2) && !(self->voices[core][v].time < 0.5f)) {
                    BIT_OF(self->voices[core][v].flags, 0, 2) = 0;
                    self->voiceUsed[core][v] = 0;
                    if (!BIT_OF(self->voices[core][v].flags, 0, 0))
                        self->voices[core][v].idle = RS_IDLE_STOPPED;
                }
            }
        }
    }
    for (i = 0; i < self->streamCount; i++) {
        if (self->streamUsed[i] == 0) {
            if (self->streamAge[i] < RS_IDLE_MAX)
                self->streamAge[i] += dt;
        } else if (i != self->pcmStream) {
            found = 0;
            for (core = 0; core < RS_CORES; core++) {
                for (v = 0; v < RS_VOICES; v++) {
                    if (BIT_OF((&self->voices[core][v])->flags, 0, 0) && (u32)(&self->voices[core][v])->sound == i) {
                        found = 1;
                        break;
                    }
                }
            }
            if (!found)
                RainbowPS2Snd_FreeStream(self, i);
        }
    }
    /* no return statement: the original leaves $v0 alone */
}

/* 0x002f1820 (432 B) every sample and voice forgotten, the streams free,
   the samples loaded deleted; the driver told */
void RainbowPS2Snd_Reset(RainbowPS2Snd *self)
{
    s32 core;
    s32 v;
    s32 i;
    u32 k;

    self->sampleCount = 0;
    memset(self->samples, 0, sizeof(self->samples));
    memset(self->voiceUsed, 0, sizeof(self->voiceUsed));
    memset(self->voiceSeq, 0, sizeof(self->voiceSeq));
    for (core = 0; core < RS_CORES; core++) {
        for (v = 0; v < RS_VOICES; v++)
            RsVoice_Clear(&self->voices[core][v]);
    }
    for (k = 0; k < self->streamCount; k++) {
        self->streamUsed[k] = 0;
        self->streamAge[k] = RS_IDLE_MAX;
    }
    for (i = 0; i < self->loaded.count; i++)
        Mem_Delete(ContainerList_Loaded_Get(&self->loaded, i));
    ContainerList_Loaded_Clear(&self->loaded);
    RainbowPS2Snd_Call(self, RSC_RESET, NULL, 0);
}

/* 0x002f19d0 (72 B) name's stream index into streamId. 0 without the
   stream table */
int RainbowPS2Snd_OpenStream(RainbowPS2Snd *self, const char *name, s32 *streamId)
{
    if (self->haveStreams != 0 && streamId != NULL) {
        *streamId = RainbowPS2Snd_FindStream(self, name);
        return 1;
    }
    return 0;
}

/* 0x002f1a20 (632 B) the stream table: its names from name's ".txt", its
   "Songs" ("Song <n>"'s "Duration" and "Pitch") from name. 0 when name
   can't be read */
s32 RainbowPS2Snd_LoadStreamTable(RainbowPS2Snd *self, const char *name)
{
    char key[0x40];
    char path[0x110];
    ParameterBlock pb;
    s32 i;
    RsStreamInfo *info;
    char *dot;
    void *p;
    s32 count;
    s32 pitch;
    float duration;

    ParameterBlock_ctor(&pb);
    snprintf(path, 0x104, name);            /* name as the format (as the original) */
    dot = strrchr(path, '.');
    if (dot != NULL)
        strcpy(dot, ".txt");
    else
        strcat(path, ".txt");
    if (self->streamTable != NULL)
        RainbowPS2Snd_FreeStreamTable(self);
    p = Mem_New(0x28, kFile, 1226);
    if (p != NULL)
        p = (__typeof__(p))NamedTable_ctor((NamedTable *)p);
    self->streamTable = (__typeof__(self->streamTable))p;
    NT_CALL(self->streamTable, NT_SLOT_LOAD_WORDS, void (*)(NamedTable *, const char *))(
        self->streamTable, path);
    if (!ParameterBlock_Open(&pb, name, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    if (ParameterBlock_SelectSection(&pb, "Songs")) {
        ParameterBlock_GetInt(&pb, "NumberOfSongs", 0, &count);
        for (i = 1; i <= count; i++) {
            info = (RsStreamInfo *)Mem_New(8, kFile, 1240);
            snprintf(key, 0x32, "Song %d", i);
            ParameterBlock_SelectSection(&pb, key);
            ParameterBlock_GetFloat(&pb, "Duration", 0.0f, &duration);
            info->duration = duration;
            ParameterBlock_GetInt(&pb, "Pitch", 0, &pitch);
            info->pitch = pitch;
            self->streamTable->entries[i - 1].object = info;
        }
    } else {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    self->haveStreams = 1;
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* 0x002f1ca0 (2688 B) a sample (or a stream) loaded: a sample already
   loaded gives its id; else ids handed out (two for stereo: "<name>L.vag"
   and "R.vag"; a mono one, a stream: "<name>.vag"), the file's sectors sent
   (a sample by a call, a stream queued), the sample's length and pitch
   asked (a stream's from the stream table), the sample listed. Its id
   (left << 16 | right) or an RS_ERR_* */
s32 RainbowPS2Snd_LoadSample(RainbowPS2Snd *self, const char *name, s32 groupSlot, s32 loop,
                             s32 stereo, s32 stream)
{
    char key[0x110];
    u32 query[5];
    char path[0x110];
    char want[0x110];
    RsLoad load;
    char base[0x110];
    RsLoadedSample *e;
    char *dot;
    char *nm = (char *)name;
    s64 fl;
    s32 streamIdx;
    s32 ids;
    s16 left;
    s16 right = 0;

    memset(&load, 0, sizeof(load));
    snprintf(path, 0x104, "%s", name);
    if (stream == 0) {
        s32 i;

        if (nm[strlen(nm) - 1] == '\n' || nm[strlen(nm) - 1] == '\r')
            nm[strlen(nm) - 1] = '\0';
        for (i = 0; i < self->loaded.count; i++) {
            strcpy(key, self->soundNames->entries[(ContainerList_Loaded_Get(&self->loaded, i))->name].name);
            if (stereo != 0)
                snprintf(want, 0x104, "%sl.vag", name);
            else
                strcpy(want, name);
            if (stricmp(key, want) == 0)
                return ContainerList_Loaded_Get(&self->loaded, i)->id;
        }
    } else {
        streamIdx = RainbowPS2Snd_FindStream(self, name);
        if (streamIdx < 0)
            return RS_ERR_NO_SOUND;
    }

    if (stream == 0) {
        left = RainbowPS2Snd_NextSample(self);
        if (left == -1)
            return RS_ERR_NO_SAMPLE_SLOT;
        if (stereo != 0 && (right = RainbowPS2Snd_NextSample(self)) == -1)
            return RS_ERR_NO_SAMPLE_SLOT;
    } else {
        left = (s16)RainbowPS2Snd_AllocStream(self);
        if (left == -1)
            return RS_ERR_NO_STREAM_SLOT;
        if (stereo != 0 && (right = (s16)RainbowPS2Snd_AllocStream(self)) == -1) {
            RainbowPS2Snd_FreeStream(self, left);
            return RS_ERR_NO_STREAM_SLOT;
        }
    }

    if (stream == 0 && stereo != 0) {
        PSXFile fileL;
        PSXFile fileR;
        s64 fr;
        u32 *sl = (u32 *)&fileL, *sr = (u32 *)&fileR;

        strcpy(base, path);
        dot = strrchr(base, '.');
        if (dot != NULL)
            memset(dot, 0, strlen(dot));
        snprintf(self->path, 0x104, "%sL.vag", base);
        PSXFile_ctor(&fileL, -1);
        PSXFile_ctor(&fileR, -1);
        fl = File_Open(g_fileReader, self->path, "r");
        if (fl == -1) {
            self->sampleCount--;
            if (stereo != 0)
                self->sampleCount--;
            return RS_ERR_NO_FILE;
        }
        strcpy(base, path);
        dot = strrchr(base, '.');
        if (dot != NULL)
            memset(dot, 0, strlen(dot));
        snprintf(self->path, 0x104, "%sR.vag", base);
        fr = File_Open(g_fileReader, self->path, "r");
        if (fr == -1) {
            self->sampleCount--;
            if (stereo != 0)
                self->sampleCount--;
            return RS_ERR_NO_FILE;
        }
        File_GetSectors(g_fileReader, fl, sl, self->sectorBase);
        File_GetSectors(g_fileReader, fr, sr, self->sectorBase);
        load.stream = (u8)stream;
        load.group = groupSlot;
        load.stereo = (u8)stereo;
        load.loop = (u8)loop;
        load.ids = (s32)left << 16 | (s32)right;
        load.start[0] = sl[0];
        load.end[0] = sl[0] + sl[1] - 1;
        load.sectors[0] = sl[1];
        load.size[0] = sl[12];
        load.start[1] = sr[0];
        load.end[1] = sr[0] + sr[1] - 1;
        load.sectors[1] = sr[1];
        load.size[1] = sr[12];
        File_Close(g_fileReader, fl);
        File_Close(g_fileReader, fr);
    } else {
        PSXFile file;
        u32 *s1;

        strcpy(self->path, path);
        dot = strrchr(self->path, '.');
        if (dot != NULL)
            strcpy(dot, ".vag");
        else
            strcat(self->path, ".vag");
        PSXFile_ctor(&file, -1);
        s1 = (u32 *)&file;
        fl = File_Open(g_fileReader, self->path, "r");
        if (fl == -1) {
            self->sampleCount--;
            if (stereo != 0)
                self->sampleCount--;
            return RS_ERR_NO_FILE;
        }
        File_GetSectors(g_fileReader, fl, s1, self->sectorBase);
        load.stream = (u8)stream;
        load.group = groupSlot;
        load.stereo = (u8)stereo;
        load.loop = (u8)loop;
        load.ids = (s32)left << 16 | (s32)right;
        load.start[0] = s1[0];
        load.end[0] = s1[0] + s1[1] - 1;
        load.sectors[0] = s1[1];
        load.size[0] = s1[12];
        File_Close(g_fileReader, fl);
    }

    if (stream != 0) {
        RsCommand *cmd;

        RainbowPS2Snd_Queue(self, RSC_LOAD_STREAM);
        cmd = &self->cur->cmds[self->cmdIndex];
        *(RsLoadC *)cmd->data = *(RsLoadC *)&load;
    } else {
        s32 r;

        r = RainbowPS2Snd_Call(self, RSC_LOAD, &load, sizeof(load));
        if (r < 0) {
            self->sampleCount--;
            if (stereo != 0)
                self->sampleCount--;
            return r;
        }
    }

    ids = (s32)left;
    ids = ids << 16 | (s32)right;
    query[0] = ids;
    query[1] = stream;
    query[2] = stereo;
    query[3] = 0;
    query[4] = 0;
    if (stream == 0) {
        self->samples[left].duration = (float)RainbowPS2Snd_Call(self, RSC_DURATION, query, 0x14) /
                                       1000.0f;
        self->samples[left].pitch = (u16)RainbowPS2Snd_Call(self, RSC_PITCH, query, 0x14);
        self->samples[left].group = (u16)groupSlot;
        if (stereo != 0) {
            self->samples[right].duration = self->samples[left].duration;
            self->samples[right].pitch = self->samples[left].pitch;
            self->samples[right].group = (u16)groupSlot;
        }
    } else {
        RsStreamInfo *si;

        si = (RsStreamInfo *)self->streamTable->entries[streamIdx].object;
        self->streams[left].duration = si->duration;
        self->streams[left].pitch = *(u16 *)&si->pitch;
        self->streams[left].group = (u16)groupSlot;
        if (stereo != 0) {
            self->streams[right].duration = self->streams[left].duration;
            self->streams[right].pitch = self->streams[left].pitch;
            self->streams[right].group = (u16)groupSlot;
        }
    }
    static s32 s_once = 0;                  /* 0x004a95f0 (guarded; never read) */

    (void)s_once;
    if (stream == 0) {
        e = (RsLoadedSample *)Mem_New(8, kFile, 1673);
        if (stereo != 0)
            snprintf(want, 0x104, "%sl.vag", name);
        else
            strcpy(want, name);
        e->name = NamedTable_Find(self->soundNames, want, 1);
        e->id = ids;
        ContainerList_Loaded_Add(&self->loaded, e);
    }
    return ids;
}

/* 0x002f2720 (1812 B) a stream played ("audio\<name>"; streamId < 0: by
   name): stream slots and voices taken, its length into *length, its
   sectors queued, then the play (volumes by pan). Its voices' handles
   (left << 16 | right) or an RS_ERR_* */
s32 RainbowPS2Snd_PlayStream(RainbowPS2Snd *self, const char *name, float *length, u32 groupSlot,
                             s32 stereo, s32 loop, s32 volume, s32 pan, s32 pitch, s32 streamId)
{
    s32 unset;                              /* the play's surround: never set (as the original) */
    RsStreamInfo *si;
    RsCommand *cmd;
    PSXFile *f;
    char path[0x110];
    RsLoadC load;
    char *dot;
    s32 hl = 0;
    s32 id;
    s32 vl, vr;
    s32 hr = 0;
    s32 volL;
    s32 result = 0;
    u32 ids;
    s32 group;
    s16 left;
    s16 right = 0;

    memset(&load, 0, sizeof(load));
    snprintf(path, 0x104, "%s%s", g_audioDir, name);
    if (streamId >= 0) {
        id = streamId;
    } else {
        id = RainbowPS2Snd_FindStream(self, name);
        if (id < 0)
            return RS_ERR_NO_SOUND;
    }
    left = (s16)RainbowPS2Snd_AllocStream(self);
    if (left == -1)
        return RS_ERR_NO_STREAM_SLOT;
    if (stereo != 0 && (right = (s16)RainbowPS2Snd_AllocStream(self)) == -1) {
        RainbowPS2Snd_FreeStream(self, left);
        return RS_ERR_NO_STREAM_SLOT;
    }
    *length = RainbowPS2Snd_StreamDuration(self, id);
    strcpy(self->path, path);
    dot = strrchr(self->path, '.');
    if (dot != NULL)
        strcpy(dot, ".vag");
    else
        strcat(self->path, ".vag");
    f = (PSXFile *)fopen(self->path, "r");
    if (f == NULL)
        return RS_ERR_NO_FILE;              /* the slots kept (as the original) */
    ids = (s32)left << 16 | (s32)right;
    load.ids = ids;
    load.stream = 1;
    load.group = groupSlot;
    load.stereo = (u8)stereo;
    load.loop = (u8)loop;
    load.start[0] = f->cdLsn;
    load.end[0] = f->cdLsn + f->cdSize - 1;
    load.sectors[0] = f->cdSize;
    load.size[0] = f->size;
    fclose(f);
    si = (RsStreamInfo *)self->streamTable->entries[id].object;
    self->streams[left].duration = si->duration;
    self->streams[left].pitch = *(u32 *)&si->pitch;
    self->streams[left].group = (u16)groupSlot;
    if (stereo != 0) {
        self->streams[right].duration = self->streams[left].duration;
        self->streams[right].pitch = self->streams[left].pitch;
        self->streams[right].group = (u16)groupSlot;
    }
    group = self->streams[left].group;
    vr = 0;
    if (stereo != 0) {
        if (!RainbowPS2Snd_AllocVoicePair(self, left, right, group, 1, loop, &hl, &hr)) {
            RainbowPS2Snd_FreeStream(self, left);
            RainbowPS2Snd_FreeStream(self, right);
            return RS_ERR_NO_VOICE;
        }
    } else {
        hl = RainbowPS2Snd_AllocVoice(self, left, group, 1, loop);
        if (hl == -1) {
            RainbowPS2Snd_FreeStream(self, left);
            return RS_ERR_NO_VOICE;
        }
    }
    vl = hl;
    if (stereo != 0)
        vr = hr;
    if (self->outputMode == 0 || pan == 0 || pan == 360 || pan == 180)
        pan = -1;
    if (volume < -1 || volume > 100) {
        RainbowPS2Snd_FreeVoice(self, hl);
        RainbowPS2Snd_FreeStream(self, left);
        if (stereo != 0) {
            RainbowPS2Snd_FreeVoice(self, hr);
            RainbowPS2Snd_FreeStream(self, right);
        }
        return RS_ERR_VOLUME;
    }
    if (pan != -1) {
        if (pan < 180)
            volL = (volume * pan) / 180;
        else {
            volL = volume;
            volume = (volume * (pan - 180)) / 180;
        }
    } else
        volL = volume;
    if (pitch < -1 || pitch > 0x3fff) {
        RainbowPS2Snd_FreeVoice(self, hl);
        RainbowPS2Snd_FreeStream(self, left);
        if (stereo != 0) {
            RainbowPS2Snd_FreeVoice(self, hr);
            RainbowPS2Snd_FreeStream(self, right);
        }
        return RS_ERR_PITCH;
    }
    RainbowPS2Snd_Queue(self, RSC_LOAD_STREAM);
    cmd = &self->cur->cmds[self->cmdIndex];
    *(RsLoadC *)cmd->data = load;
    RainbowPS2Snd_Queue(self, RSC_PLAY);
    cmd = &self->cur->cmds[self->cmdIndex];
    {
        RsPlay *pl = (RsPlay *)cmd->data;

        pl->ids = ids;
        pl->stream = 1;
        pl->voice[0] = vl;
        pl->voice[1] = vr;
        pl->volume[0] = volL;
        pl->volume[1] = volume;
        pl->surround = unset;
        pl->pitch = pitch;
    }
    result = hl << 16 | hr;
    return result;
}

/* 0x002f2e40 (344 B) a master volume (target; with a and b when a isn't
   -1), queued or (now) sent. 0, RS_ERR_MASTER_VOLUME */
s32 RainbowPS2Snd_SetVolume(RainbowPS2Snd *self, s32 target, s32 volume, s32 a, s32 b, int now)
{
    RsCommand *cmd;
    s32 args[4];

    if (volume < 0 || volume > 100)
        return RS_ERR_MASTER_VOLUME;
    args[0] = target;
    args[1] = volume;
    args[2] = -1;
    args[3] = -1;
    if (a != -1) {
        args[2] = a;
        args[3] = b;
    }
    if (now != 0) {
        RainbowPS2Snd_Call(self, RSC_VOLUME, args, sizeof(args));
    } else {
        RainbowPS2Snd_Queue(self, RSC_VOLUME);
        cmd = &self->cur->cmds[self->cmdIndex];
        cmd->data[0] = args[0];
        cmd->data[1] = args[1];
        cmd->data[2] = args[2];
        cmd->data[3] = args[3];
    }
    return 0;
}

/* 0x002f2fa0 (156 B) how long handle's (left) voice has played; -105 no
   handle, -112 a stale one */
float RainbowPS2Snd_GetVoiceTime(RainbowPS2Snd *self, s32 handle)
{
    if (handle == -1)
        return -105.0f;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return -112.0f;
    {
        s32 h = handle >> 16;

        return self->voices[h & 1][(h >> 1) & 0x1f].time;
    }
}

/* 0x002f3040 (336 B) handle's pause toggled (its left voice marked) */
s32 RainbowPS2Snd_TogglePause(RainbowPS2Snd *self, s32 handle)
{
    RsVoice *e;
    s32 h;

    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    if (self->cmdIndex + 1 == RS_MAX_COMMANDS)
        RainbowPS2Snd_Flush(self);
    h = handle >> 16;
    e = &self->voices[h & 1][(h >> 1) & 0x1f];
    BIT_OF(e->flags, 0, 3) = !BIT_OF(e->flags, 0, 3);
    RainbowPS2Snd_Push(self, RSC_PAUSE);
    self->cur->cmds[self->cmdIndex].data[0] = handle;
    return 0;
}

/* 0x002f3190 (240 B) both of handle's voices marked paused (or not); the
   driver isn't told */
s32 RainbowPS2Snd_SetPaused(RainbowPS2Snd *self, s32 handle, s32 pause)
{
    RsVoice *l;
    RsVoice *r;
    s32 h, lo;

    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    h = handle >> 16;
    lo = handle & 0xffff;
    l = &self->voices[h & 1][(h >> 1) & 0x1f];
    r = &self->voices[lo & 1][(lo >> 1) & 0x1f];
    BIT_OF(l->flags, 0, 3) = pause;
    BIT_OF(r->flags, 0, 3) = pause;
    return 0;
}

/* a voice command's nine words, copied into the command buffer as a
   struct of ints (the original moves every word through an integer
   register, the floats too) */
struct RsVoiceWords { s32 w0, w1, w2, w3, w4, w5, w6, w7, w8; };

/* 0x002f3280 (596 B) handle's voices freed (both: stereo), the stop
   queued or (now) sent */
s32 RainbowPS2Snd_StopVoice(RainbowPS2Snd *self, s32 handle, s32 stereo, s32 now)
{
    RsVoiceCmd c;
    RsCommand *cmd;
    s32 voice, core, rvoice, rcore;
    s32 h, lo;

    memset(&c, 0, sizeof(c));
    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    h = handle >> 16;
    lo = handle & 0xffff;
    core = h & 1;
    voice = (h >> 1) & 0x1f;
    RainbowPS2Snd_Release(self, core, voice);
    if (stereo != 0) {
        rcore = lo & 1;
        rvoice = (lo >> 1) & 0x1f;
        RainbowPS2Snd_Release(self, rcore, rvoice);
    }
    c.handle = handle;
    if (now != 0) {
        RainbowPS2Snd_Call(self, RSC_STOP, &c, sizeof(c));
    } else {
        RainbowPS2Snd_Queue(self, RSC_STOP);
        cmd = &self->cur->cmds[self->cmdIndex];
        *(RsVoiceWords *)cmd->data = *(RsVoiceWords *)&c;
    }
    return 0;
}

/* 0x002f34e0 (112 B) a stream for PCM (the movies'), the driver told; its
   id << 16, RS_ERR_NO_STREAM_SLOT */
s32 RainbowPS2Snd_PcmAlloc(RainbowPS2Snd *self)
{
    s32 s = RainbowPS2Snd_AllocStream(self);
    s32 arg;

    if (s < 0 || (u32)s >= self->streamCount)
        return RS_ERR_NO_STREAM_SLOT;
    self->pcmStream = s;
    arg = s;
    RainbowPS2Snd_Call(self, RSC_PCM_ALLOC, &arg, 4);
    return s << 16;
}

/* 0x002f3550 (52 B) the PCM stream's IOP buffer */
u32 RainbowPS2Snd_PcmBuffer(RainbowPS2Snd *self, s32 stream)
{
    if (!(stream >= 0))
        return (u32)RS_ERR_NO_SOUND;
    {
        s32 s = stream;

        return (u32)RainbowPS2Snd_Call(self, RSC_PCM_BUFFER, &s, 4);
    }
}

/* 0x002f3590 (56 B) */
s32 RainbowPS2Snd_PcmPlay(RainbowPS2Snd *self, s32 stream)
{
    s32 s;

    if (stream < 0)
        return RS_ERR_NO_SOUND;
    s = stream;
    RainbowPS2Snd_Call(self, RSC_PCM_PLAY, &s, 4);
    return 0;
}

/* 0x002f35d0 (100 B) the PCM stream stopped and freed */
s32 RainbowPS2Snd_PcmStop(RainbowPS2Snd *self, s32 stream)
{
    if (stream < 0)
        return RS_ERR_NO_SOUND;
    {
        s32 s = stream;

        RainbowPS2Snd_Call(self, RSC_PCM_STOP, &s, 4);
    }
    RainbowPS2Snd_FreeStream(self, stream >> 16);
    self->pcmStream = -1;
    return 0;
}

/* 0x002f3640 (60 B) the IOP address the PCM stream plays */
u32 RainbowPS2Snd_PcmPosition(RainbowPS2Snd *self, s32 stream)
{
    if (stream < 0)
        return (u32)RS_ERR_NO_SOUND;
    return (u32)RainbowPS2Snd_Call(self, RSC_PCM_POSITION, &stream, 4);
}

/* 0x002f3680 (1424 B) a sample (or a stream) played: voices taken, the
   volumes by pan (surround: 0x4c / 0x52 for a sound behind), the play
   queued or (now) sent. Its voices' handles (left << 16 | right) or an
   RS_ERR_* */
s32 RainbowPS2Snd_PlaySample(RainbowPS2Snd *self, s32 soundId, s32 stereo, s32 stream,
                             s32 loop, s32 volume, s32 pan, s32 pitch, int now)
{
    RsPlayS play;
    RsCommand *cmd;
    s32 left;
    s32 right;
    s32 hl = 0;
    s32 hr = 0;
    s32 mode;
    s32 group;

    if (soundId == -1)
        return RS_ERR_NO_SOUND;
    play.ids = soundId;
    play.stream = stream;
    play.voiceL = 0;
    play.voiceR = 0;
    play.volL = -1;
    play.volR = -1;
    play.surround = 0;
    play.pitch = -1;
    left = soundId >> 16;
    right = soundId & 0xffff;
    if (stream != 0) {
        group = self->streams[left].group;
    } else {
        group = self->samples[left].group;
    }
    if (stereo != 0) {
        if (!RainbowPS2Snd_AllocVoicePair(self, left, right, group, stream, loop, &hl, &hr)) {
            if (stream != 0) {
                RainbowPS2Snd_FreeStream(self, left);
                RainbowPS2Snd_FreeStream(self, right);
            }
            return RS_ERR_NO_VOICE;
        }
    } else {
        hl = RainbowPS2Snd_AllocVoice(self, left, group, stream, loop);
        if (hl == -1) {
            if (stream != 0)
                RainbowPS2Snd_FreeStream(self, left);
            return RS_ERR_NO_VOICE;
        }
    }
    play.voiceL = hl;
    if (stereo != 0)
        play.voiceR = hr;
    mode = self->outputMode;
    if (mode == 0 || pan == 0 || pan == 360 || pan == 180)
        pan = -1;
    if (volume < -1 || volume > 100) {
        RainbowPS2Snd_FreeVoice(self, hl);
        if (stereo != 0)
            RainbowPS2Snd_FreeVoice(self, hr);
        if (stream != 0) {
            RainbowPS2Snd_FreeStream(self, left);
            if (stereo != 0)
                RainbowPS2Snd_FreeStream(self, right);
        }
        return RS_ERR_VOLUME;
    }
    if (pan != -1) {
        if (pan < 180) {
            if (pan < 91) {
                play.volL = (volume * (90 - pan)) / 90;
                play.volR = volume;
            } else if (mode == 3) {
                play.volL = (volume * (pan - 90)) / 90;
                play.volR = volume;
                play.surround = 0x4c;
            } else {
                play.volL = (volume * (pan - 91)) / 89;
                play.volR = volume;
            }
        } else if (pan > 180) {
            if (pan >= 270) {
                play.volL = volume;
                play.volR = (volume * (pan - 270)) / 90;
            } else if (mode == 3) {
                play.volL = volume;
                play.volR = (volume * (270 - pan)) / 90;
                play.surround = 0x52;
            } else {
                play.volL = volume;
                play.volR = (volume * (269 - pan)) / 89;
            }
        }
    } else {
        play.volL = volume;
        play.volR = volume;
    }
    if (pitch < -1 || pitch > 0x3fff) {
        RainbowPS2Snd_FreeVoice(self, hl);
        if (stereo != 0)
            RainbowPS2Snd_FreeVoice(self, hr);
        if (stream != 0) {
            RainbowPS2Snd_FreeStream(self, left);
            if (stereo != 0)
                RainbowPS2Snd_FreeStream(self, right);
        }
        return RS_ERR_PITCH;
    }
    play.pitch = pitch;
    if (now != 0) {
        RainbowPS2Snd_Call(self, RSC_PLAY, &play, sizeof(play));
    } else {
        RainbowPS2Snd_Queue(self, RSC_PLAY);
        cmd = &self->cur->cmds[self->cmdIndex];
        *(RsPlayS *)cmd->data = play;
    }
    return hl << 16 | hr;
}

/* 0x002f3c10 (124 B) 1 while handle's (left) voice still plays it */
s32 RainbowPS2Snd_VoiceState(RainbowPS2Snd *self, s32 handle)
{
    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    {
        u32 h = handle >> 16;
        u16 seq = h >> 6;
        s32 core = h & 1;
        s32 v = h >> 1;

        v &= 0x1f;
        if (self->voiceUsed[core][v] != 0 && self->voiceSeq[core][v] == seq)
            return 1;
    }
    return 0;
}

/* 0x002f3c90 (52 B) -106 no sound */
float RainbowPS2Snd_SampleDuration(RainbowPS2Snd *self, s32 soundId)
{
    if (soundId == -1)
        return -106.0f;
    return self->samples[soundId >> 16].duration;
}

/* 0x002f3cd0 (44 B) */
s32 RainbowPS2Snd_SamplePitch(RainbowPS2Snd *self, s32 soundId)
{
    if (soundId == -1)
        return RS_ERR_NO_SOUND;
    return self->samples[soundId >> 16].pitch;
}

/* 0x002f3d00 (64 B) -106 no stream */
float RainbowPS2Snd_StreamDuration(RainbowPS2Snd *self, s32 streamId)
{
    if (streamId < 0)
        return -106.0f;
    return ((RsStreamInfo *)self->streamTable->entries[streamId].object)->duration;
}

/* 0x002f3d40 (56 B) */
s32 RainbowPS2Snd_StreamPitch(RainbowPS2Snd *self, s32 streamId)
{
    if (streamId < 0)
        return RS_ERR_NO_SOUND;
    return ((RsStreamInfo *)self->streamTable->entries[streamId].object)->pitch;
}

static inline s32 RainbowPS2Snd_SetVoicePan_In(RainbowPS2Snd *self, s32 handle, s32 pan)
{
    RsVoiceWords w;                         /* w1, w2, w6 .. w8 not set (as the original) */
    s32 surround;
    s32 volL;
    s32 volR;
    RsCommand *cmd;

    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    surround = 0;
    if (self->outputMode == 0)
        return 0;
    {
        if (pan == 0 || pan == 360)
            return RS_ERR_PAN;
        if (self->outputMode == 3)
            surround = 1;
        if (pan < 180) {
            if (pan < 91) {
                volL = ((90 - pan) * 100) / 90;
                volR = 100;
            } else if (surround == 1) {
                volL = ((pan - 90) * 100) / 90;
                volR = 100;
                if (surround == 1)
                    surround = 0x4c;
            } else {
                volL = ((pan - 91) * 100) / 89;
                volR = 100;
            }
        } else {
            if (pan > 180) {
                if (pan >= 270) {
                    volL = 100;
                    volR = ((pan - 270) * 100) / 90;
                } else if (surround == 1) {
                    volL = 100;
                    volR = ((270 - pan) * 100) / 90;
                    if (surround == 1)
                        surround = 0x52;
                } else {
                    volL = 100;
                    volR = ((269 - pan) * 100) / 89;
                }
            } else {
                volL = 100;
                volR = volL;
                if (surround == 1)
                    surround = 0x52;
            }
        }
        w.w0 = handle;
        w.w3 = volL;
        w.w4 = volR;
        w.w5 = surround;
        RainbowPS2Snd_Queue(self, RSC_PAN);
        cmd = &self->cur->cmds[self->cmdIndex];
        *(RsVoiceWords *)cmd->data = w;
    }
    return 0;
}

/* 0x002f3d80 (880 B) handle panned (0 .. 360; 0 and 360 refused): the two
   sides' levels in percent queued; nothing on a mono output */
s32 RainbowPS2Snd_SetVoicePan(RainbowPS2Snd *self, s32 handle, s32 pan)
{
    return RainbowPS2Snd_SetVoicePan_In(self, handle, pan);
}

/* 0x002f40f0 (368 B) handle's pitch (0 .. 0x3fff) queued with a and b */
s32 RainbowPS2Snd_SetVoicePitch(RainbowPS2Snd *self, s32 handle, s32 pitch, s32 a, s32 b)
{
    RsVoiceWords w;                         /* w1 .. w5 not set (as the original) */
    RsCommand *cmd;

    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    if (pitch < 0 || pitch > 0x3fff)
        return RS_ERR_PITCH;
    w.w0 = handle;
    w.w6 = a;
    if (b != 0)
        w.w7 = b;
    else
        w.w7 = 0;
    w.w8 = pitch;
    RainbowPS2Snd_Queue(self, RSC_SET_PITCH);
    cmd = &self->cur->cmds[self->cmdIndex];
    *(RsVoiceWords *)cmd->data = w;
    return 0;
}

/* 0x002f4260 (660 B) handle's volume (0 .. 100) faded to over fadeMs; a
   fade to silence marks its voices (both: stereo) fading from -fadeMs */
s32 RainbowPS2Snd_SetVoiceVolume(RainbowPS2Snd *self, u32 handle, s32 stereo, s32 volume, s32 x,
                                 s32 fadeMs)
{
    RsVoiceCmd c;
    RsCommand *cmd;
    RsVoice *e;
    u32 h, lo;
    u16 core, voice, rcore, rvoice;

    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    memset(&c, 0, sizeof(c));
    h = (s32)handle >> 16;
    lo = handle & 0xffff;
    voice = (h >> 1) & 0x1f;
    core = h & 1;
    if (stereo != 0) {
        rcore = lo & 1;
        rvoice = (lo >> 1) & 0x1f;
    }
    if (volume < 0 || volume > 100)
        return RS_ERR_VOLUME;
    c.handle = handle;
    if (fadeMs != 0) {
        c.arg = x;
        c.fadeMs = fadeMs;
        c.volume[0] = volume;
        c.volume[1] = volume;
        if (volume == 0) {
            e = &self->voices[core][voice];
            BIT_OF(e->flags, 0, 2) = 1;
            e->time = -((float)fadeMs / 1000.0f);
            if (stereo != 0) {
                BIT_OF((&self->voices[rcore][rvoice])->flags, 0, 2) = 1;
                (&self->voices[rcore][rvoice])->time = -((float)fadeMs / 1000.0f);
            }
        }
    } else {
        c.arg = x;
        c.fadeMs = 0;
        c.volume[0] = volume;
        c.volume[1] = volume;
    }
    RainbowPS2Snd_Queue(self, RSC_FADE);
    cmd = &self->cur->cmds[self->cmdIndex];
    *(RsVoiceWords *)cmd->data = *(RsVoiceWords *)&c;
    return 0;
}

/* a mix's command: RsVoiceCmd with the two levels as separate words (the
   original keeps the address of each level, of the surround and of the
   pitch in a register of its own, an array's elements would share one) */
struct RsVoiceCmdS { s32 handle, arg, fadeMs, volL, volR, surround, flag, value, pitch; };

/* 0x002f4500 (1068 B) handle's volume, pan and pitch at once (as
   PlaySample's); -1 leaves one alone. d and e go with a pitch; a, b and
   c are not used */
s32 RainbowPS2Snd_SetVoiceMix(RainbowPS2Snd *self, s32 handle, s32 volume, s32 pan, s32 pitch,
                              s32 a, s32 b, s32 c, s32 d, s32 e)
{
    RsVoiceCmdS m;
    RsCommand *cmd;

    if (handle == -1)
        return RS_ERR_NO_HANDLE;
    memset(&m, 0, sizeof(m));
    if (!RainbowPS2Snd_VoiceValid(self, handle))
        return RS_ERR_STALE_HANDLE;
    if (self->outputMode == 0 || pan == 0 || pan == 360)
        pan = -1;
    if (pitch > 0x3fff)
        return RS_ERR_PITCH;
    if (volume > 100)
        return RS_ERR_VOLUME;
    m.handle = handle;
    m.surround = 0;
    m.volL = -1;
    m.volR = -1;
    if (pan != -1) {
        if (self->outputMode == 3)
            m.surround = 1;
        if (pan < 180) {
            if (pan < 91) {
                m.volL = (volume * (90 - pan)) / 90;
                m.volR = volume;
            } else if (m.surround == 1) {
                m.volL = (volume * (pan - 90)) / 90;
                m.volR = volume;
                m.surround = 0x4c;
            } else {
                m.volL = (volume * (pan - 91)) / 89;
                m.volR = volume;
            }
        } else if (pan > 180) {
            if (!(pan < 270)) {
                m.volL = volume;
                m.volR = (volume * (pan - 270)) / 90;
            } else if (m.surround == 1) {
                m.volL = volume;
                m.volR = (volume * (270 - pan)) / 90;
                m.surround = 0x52;
            } else {
                m.volL = volume;
                m.volR = (volume * (269 - pan)) / 89;
            }
        } else {
            m.volL = volume;
            m.volR = volume;
            if (m.surround == 1)
                m.surround = 0x52;
        }
    } else if (volume != -1) {
        m.volL = volume;
        m.volR = volume;
    }
    m.pitch = -1;
    if (pitch != -1) {
        if (d != 0) {
            m.flag = 1;
            m.pitch = pitch;
        } else {
            m.flag = 0;
            m.pitch = pitch;
        }
        if (e != 0) {
            m.value = e;
            m.pitch = pitch;
        } else
            m.value = 0;
    }
    RainbowPS2Snd_Queue(self, RSC_MIX);
    cmd = &self->cur->cmds[self->cmdIndex];
    *(RsVoiceCmdS *)cmd->data = m;
    return 0;
}

/* 0x002f4930 (264 B) every voice freed; the driver told. 0 */
s32 RainbowPS2Snd_StopAll(RainbowPS2Snd *self)
{
    s32 core;
    s32 v;

    for (core = 0; core < RS_CORES; core++) {
        for (v = 0; v < RS_VOICES; v++)
            RainbowPS2Snd_Release(self, core, v);
    }
    if (self->cmdIndex + 1 == RS_MAX_COMMANDS)
        RainbowPS2Snd_Flush(self);
    self->cmdIndex++;
    self->cur->count++;
    self->cur->cmds[self->cmdIndex].kind = RSC_STOP_ALL;
    return 0;
}

/* 0x002f4a40 (244 B) a sound group's volume (0 .. 100) */
s32 RainbowPS2Snd_SetGroupVolume(RainbowPS2Snd *self, u32 slot, s32 volume)
{
    RsCommand *cmd;
    u32 vol;

    if (volume < 0 || volume > 100)
        return RS_ERR_VOLUME;
    vol = volume;
    RainbowPS2Snd_Queue(self, RSC_GROUP_VOLUME);
    cmd = &self->cur->cmds[self->cmdIndex];
    cmd->data[0] = slot;
    cmd->data[1] = 0;
    cmd->data[2] = vol;
    return 0;
}

/* 0x002f4b40 (244 B) a sound group's pause toggled, queued or (now) sent */
s32 RainbowPS2Snd_ToggleGroupPause(RainbowPS2Snd *self, s32 slot, int now)
{
    s32 args[3];                            /* [1], [2] not set (as the original) */
    RsCommand *cmd;

    args[0] = slot;
    switch (now) {
    default:
        RainbowPS2Snd_Call(self, RSC_GROUP_PAUSE, args, sizeof(args));
        break;
    case 0:
        RainbowPS2Snd_Queue(self, RSC_GROUP_PAUSE);
        cmd = &self->cur->cmds[self->cmdIndex];
        cmd->data[0] = args[0];
        cmd->data[1] = args[1];
        cmd->data[2] = args[2];
        break;
    }
    return 0;
}

/* 0x002f4c40 (348 B) a sound group's voices freed; the driver told. 0 */
s32 RainbowPS2Snd_StopGroup(RainbowPS2Snd *self, u32 slot)
{
    s32 unset;                              /* the words not set (as the original) */
    RsCommand *cmd;
    s32 core;
    s32 v;

    for (core = 0; core < RS_CORES; core++) {
        for (v = 0; v < RS_VOICES; v++) {
            if (self->voices[core][v].group == slot)
                RainbowPS2Snd_Release(self, core, v);
        }
    }
    RainbowPS2Snd_Queue(self, RSC_GROUP_STOP);
    cmd = &self->cur->cmds[self->cmdIndex];
    cmd->data[0] = slot;
    cmd->data[1] = unset;
    cmd->data[2] = unset;
    return 0;
}

/* 0x002f4da0 (88 B) handle's (left) voice still its */
int RainbowPS2Snd_VoiceValid(RainbowPS2Snd *self, s32 handle)
{
    u32 h;

    if (handle == -1)
        return 0;
    h = handle >> 16;
    return ((h >> 6) & 0xffff) == self->voiceSeq[h & 1][(h >> 1) & 0x1f];
}

/* 0x002f4e00 (160 B) the sound names read (from file; the old ones
   deleted) */
void RainbowPS2Snd_LoadSoundNames(RainbowPS2Snd *self, void *file)
{
    void *p;

    if (self->soundNames != NULL && self->soundNames != NULL)
        NT_CALL(self->soundNames, NT_SLOT_DTOR, void (*)(NamedTable *, short))(self->soundNames, 1);
    p = Mem_New(0x28, kFile, 3328);
    if (p != NULL)
        p = (__typeof__(p))NamedTable_ctor((NamedTable *)p);
    self->soundNames = (__typeof__(self->soundNames))p;
    NT_CALL(self->soundNames, NT_SLOT_LOAD_WORDS, void (*)(NamedTable *, void *))(self->soundNames,
                                                                                  file);
}

/* 0x002f4ea0 (112 B) no sound registered */
void RainbowPS2Snd_ClearSounds(RainbowPS2Snd *self)
{
    s32 i;

    if (!(self->soundNames == NULL)) {
        for (i = 0; i < self->soundNames->count; i++) {
        self->soundNames->entries[i].refCount = 0;
        self->soundNames->entries[i].object = NULL;
    }
    }
}

/* 0x002f4f10 (248 B) "audio\audio.res"'s first sector kept; each sound
   registered loaded, its entry then its sound id. The result is what the
   last call left (0 here) */
s32 RainbowPS2Snd_LoadResources(RainbowPS2Snd *self)
{
    PSXFile *f;
    PSXSound *sound;
    NamedEntry *e;
    s32 i;

    f = (PSXFile *)fopen("audio\\audio.res", "r");
    if (f != NULL)
        self->sectorBase = f->lsn;
    fclose(f);
    for (i = 0; i < self->soundNames->count; i++) {
        e = &self->soundNames->entries[i];
        if (e->refCount > 0) {
            sound = (PSXSound *)e->object;
            PSXSound_LoadSample(sound, e->name);
            self->soundNames->entries[i].object = (void *)sound->soundId;
            self->soundNames->entries[i].refCount = 0;
        }
    }
    /* no return: the original falls off the end (v0 left as is) */
}

/* 0x002f5010 (20 B) path's index in the sound names (added) */
s32 RainbowPS2Snd_RegisterSample(RainbowPS2Snd *self, const char *path)
{
    return NamedTable_Find(self->soundNames, path, 1);
}

/* 0x002f5030 (32 B) */
void RainbowPS2Snd_AcquireSample(RainbowPS2Snd *self, s32 index)
{
    NT_CALL(self->soundNames, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(self->soundNames,
                                                                                 index, 0);
}

/* 0x002f5050 (32 B) */
void RainbowPS2Snd_AttachSample(RainbowPS2Snd *self, s32 index, PSXSound *sound)
{
    self->soundNames->entries[index].object = sound;
}

/* 0x002f5070 (32 B) the sound id LoadResources left */
s32 RainbowPS2Snd_SampleSound(RainbowPS2Snd *self, s32 index)
{
    return (s32)self->soundNames->entries[index].object;
}

/* 0x002f5090 (160 B) the stream table's infos and the table deleted */
void RainbowPS2Snd_FreeStreamTable(RainbowPS2Snd *self)
{
    NamedTable *t;
    s32 i;

    if (self->streamTable != NULL) {
        for (i = 0; t = self->streamTable, i < t->count; i++)
            Mem_Delete(t->entries[i].object);
        NT_CALL(t, NT_SLOT_RELEASE, void (*)(NamedTable *))(t);
        self->streamTable = NULL;
    }
}

/* 0x002f5130 (140 B) "audio\<name>" no longer registered; whether it was
   known */
int RainbowPS2Snd_UnregisterSample(RainbowPS2Snd *self, const char *name)
{
    char path[0x80];
    s32 i;

    snprintf(path, 0x80, "%s%s", g_audioDir, name);
    i = NamedTable_Find(self->soundNames, path, 0);
    if (i != -1)
        self->soundNames->entries[i].refCount = 0;
    else
        return 0;
    return 1;
}

/* ---- ContainerList<RsLoadedSample *> (ContainerList.h) ---- */

/* 0x002f51c0 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Loaded_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002f51f0 (124 B) allocates capacity slots */
int ContainerList_Loaded_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002f5270 (124 B) appends, growing by growBy */
int ContainerList_Loaded_Add(ContainerList *self, RsLoadedSample *item)
{
    if (!(self->count < self->capacity || ContainerList_Loaded_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x002f52f0 (124 B) removes item; the last item takes its slot */
int ContainerList_Loaded_Remove(ContainerList *self, RsLoadedSample *item)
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

/* 0x002f5370 (20 B) */
RsLoadedSample *ContainerList_Loaded_Get(ContainerList *self, s32 i)
{
    return (RsLoadedSample *)self->items[i];
}

/* 0x002f5390 (56 B) empties (the items are not freed) */
void ContainerList_Loaded_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x002f53d0 (152 B) the items moved to capacity slots; 0 if not larger
   or out of memory */
int ContainerList_Loaded_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void *old;

    if (capacity <= self->capacity)
        return 0;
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

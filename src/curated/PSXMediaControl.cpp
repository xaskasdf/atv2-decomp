/* PSXMediaControl.cpp - curated reconstruction of TU "PSXMediaControl.cpp"
 * (0x18a260-0x18afdf, asserts at 0x420c00): PSXMediaControl (vtable
 * 0x453670 : MediaControl, 0x208 B; see curated/media_control.h), the
 * movie player over the classes of PSXMpegVideo.cpp (which follows at
 * 0x18afe0). MediaControl ends before it.
 *
 * Checked against the disassembly.
 */
#include "curated/media_control.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_video_card.h"

/* PSXTextureTransfer.cpp */
extern TextureTransfer *TextureTransfer_ctor(TextureTransfer *self);            /* FUN_00185000 */
extern TextureTransfer *TextureTransfer_dtor(TextureTransfer *self, short flag); /* FUN_00185070 */
extern TextureTransfer *TextureTransfer_Init(TextureTransfer *self, s32 size);  /* 0x00185010 */
extern void  TextureTransfer_ShowFrame(void *arg0, void *arg1, s32 width, s32 height, s32 x,
                                       s32 y, s32 arg6, void *upload, u64 *bitbltbuf,
                                       void *draw, u64 *alpha, u64 *xyz0, u64 *xyz1, u8 a, u8 b,
                                       u8 c, u8 d, u8 fix, float scaleX, float scaleY,
                                       float z);                                /* 0x00186930 */

/* PSXMpegVideo.cpp */
extern MpegFile   *MpegFile_ctor(void *self);                                   /* 0x0018afe0 */
extern s32         MpegFile_Open(MpegFile *self, const char *path, s32 arg);    /* 0x0018b010 */
extern void        MpegFile_Rewind(MpegFile *self);                             /* 0x0018b2c0 */
extern void        MpegFile_Close(MpegFile *self);                              /* 0x0018b330 */
extern MpegReader *MpegReader_ctor(void *self, MpegFile *file, MpegVideo *video,
                                   MpegAudio *audio);                           /* 0x0018b450 */
extern MpegReader *MpegReader_dtor(MpegReader *self, short flag);               /* 0x0018b510 */
extern void        MpegReader_Feed(MpegReader *self, sceMpeg *mpeg, s32 arg);   /* 0x0018b950 */
extern void        MpegReader_Start(MpegReader *self);                          /* 0x0018ba80 */
extern void        MpegDecoder_Setup(MpegDecoder *self, s32 x, s32 y, s32 width, s32 height,
                                     s32 height2);                              /* 0x0018c2c0 */
extern void        MpegDecoder_Start(MpegDecoder *self);                        /* 0x0018c380 */
extern MovieFrame *MpegDecoder_GetFrame(MpegDecoder *self);                     /* 0x0018c400 */
extern MpegVideo  *MpegVideo_ctor(void *self, s32 width, s32 height,
                                  void *owner);                      /* 0x0018c450 */
extern MpegVideo  *MpegVideo_dtor(MpegVideo *self, short flag);                 /* 0x0018c540 */
extern void        MpegVideo_Start(MpegVideo *self);                            /* 0x0018c5c0 */
extern void        MpegVideo_Reset(MpegVideo *self);                            /* 0x0018c6a0 */
extern void        MpegVideo_Stop(MpegVideo *self);                             /* 0x0018c6e0 */
extern int         MpegVideo_VideoCallback(void *mp, void *cbdata, void *data); /* 0x0018c780 */
extern int         MpegVideo_PcmCallback(void *mp, void *cbdata, void *data);   /* 0x0018c7a0 */
extern s32         MpegVideo_Decode(MpegVideo *self);                           /* 0x0018c7c0 */
extern MpegAudio  *MpegAudio_ctor(void *self, void *owner);                   /* 0x0018c8c0 */
extern MpegAudio  *MpegAudio_dtor(MpegAudio *self, short flag);                 /* 0x0018c990 */
extern void        MpegAudio_Start(MpegAudio *self);                            /* 0x0018ca20 */
extern void        MpegAudio_Close(MpegAudio *self);                            /* 0x0018cb00 */
extern void        MpegAudio_Stop(MpegAudio *self);                             /* 0x0018cb50 */
extern s32         MpegAudio_Started(MpegAudio *self);                          /* 0x0018cce0 */
extern void        MpegAudio_Update(MpegAudio *self);                           /* 0x0018cff0 */

/* libmpeg */
extern void  sceMpegInit(void);                                                 /* 0x003580b8 */
extern void *sceMpegAddStrCallback(sceMpeg *mp, s32 strType, s32 ch,
                                   int (*cb)(void *, void *, void *), void *data); /* 0x00357850 */

extern void  VideoCard_0016da40(VideoCard *self, s32 both);
extern void  VideoCard_0016da60(VideoCard *self);
extern int   GameObject_RenderPre3D(GameObject *self);                          /* 0x001062e0 */
extern s32   PSXRenderTarget_WaitDma(s32 wait, s32 paths);                      /* 0x00156760 */

extern s32   g_mediaFlag;                       /* 0x00404de8: 1 */

static float s_frameBytes = 0.000151f;          /* 0x00404eb0 */
static s32   s_unused7698;                      /* 0x00497698 */
extern const s32 kMpegStopped;                  /* 0x00420cd0 (1; read from memory) */
extern const s32 kMpegEnd;                      /* 0x00420cd8 (3): MpegVideo_Decode at the end */

static const char kFile[] = "PSXMediaControl.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_mediaFlag = 1;                                /* 0x00404de8 */

#define T1_COUNT                (*(volatile u32 *)0x10000800)   /* the scan lines */
#define SCE_MPEG_STR_M2V        0
#define SCE_MPEG_STR_PCM        2

#define PMC_CALL(o, slot, T)    VIRTUAL_CALL((o), base.base.vptr, (slot), T)
#define PMC_SLOT_STOP           0x90    /* 34 */
#define PMC_SLOT_IS_PLAYING     0x98    /* 36 */

void PSXMediaControl_Rewind(PSXMediaControl *self);
void PSXMediaControl_Close(PSXMediaControl *self);
void PSXMediaControl_Update(PSXMediaControl *self);
s32  PSXMediaControl_OpenFile(PSXMediaControl *self, const char *path, s32 arg);

/* 0x0018a260 (428 B) */
PSXMediaControl *PSXMediaControl_ctor(PSXMediaControl *volatile self, int active)
{
    TextureTransfer *mem;

    MediaControl_ctor(&self->base, active);
    self->base.base.vptr = PSXMediaControl_vtable;
    self->video = NULL;
    self->audio = NULL;
    self->file = NULL;
    self->reader = NULL;
    self->field_64 = 1;
    self->field_68 = 0;
    self->finished = 1;
    self->paused = 0;
    self->ready = 1;
    self->opened = 0;
    g_mediaFlag = 0;
    mem = (TextureTransfer *)Mem_New(4, kFile, 67);
    if (mem != NULL)
        mem = TextureTransfer_ctor(mem);
    self->xfer = TextureTransfer_Init(mem, 0x609);
    self->playing = 0;
    self->audioStarted = 0;
    self->ended = 0;
    self->videoDone = 0;
    self->lastFrame = NULL;
    self->x = 0;
    self->y = 0;
    self->frameWidth = 0;
    self->frameHeight = 0;
    self->hidden = 0;
    self->blend[0] = 0;
    self->blend[1] = 1;
    self->blend[2] = 0;
    self->blend[3] = 1;
    self->blend[4] = 0x80;
    self->firstFrame = 1;
    self->field_f4 = 0;
    self->field_f8 = 0;
    self->base.field_38 = 0;
    self->z = 0.0f;
    self->scaleX = 1.0f;
    self->scaleY = 1.0f;
    self->width = 0;
    self->height = 0;
    self->closePending = 0;
    self->field_cc = 0;
    self->loop = 0;
    return self;
}

/* 0x0018a410 (252 B) vtable slot 0 */
PSXMediaControl *PSXMediaControl_dtor(PSXMediaControl *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXMediaControl_vtable;
        if (self->ready)
            PSXMediaControl_Close(self);
        if (self->video != NULL) {
            MpegVideo_dtor(self->video, 1);
            self->video = NULL;
        }
        if (self->audio != NULL) {
            MpegAudio_dtor(self->audio, 1);
            self->audio = NULL;
        }
        if (self->file != NULL) {
            Mem_Delete(self->file);
            self->file = NULL;
        }
        if (self->reader != NULL) {
            MpegReader_dtor(self->reader, 1);
            self->reader = NULL;
        }
        g_mediaFlag = 0;
        if (self->xfer != NULL) {
            TextureTransfer_dtor(self->xfer, 1);
            self->xfer = NULL;
        }
        self->lastFrame = NULL;
        MediaControl_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0018a510 (568 B) the movie path (not opened yet) shown at x, y,
   width x height (at most 640 x 448, 0: that), the Z buffer cleared to z
   after each frame; new video, audio, file and reader */
PSXMediaControl *PSXMediaControl_Load(PSXMediaControl *self, const char *path, s32 arg, s32 x,
                                      s32 y, s32 width, s32 height, s32 unused8, s32 unused9,
                                      float z)  /* (unused8/9: the callers pass 0) */
{
    void *mem;

    if (path != NULL)
        strcpy(self->path, path);
    else
        self->path[0] = '\0';
    self->ready = 1;
    self->opened = 0;
    width = (width < 640) ? width : 640;
    self->width = width;
    height = (height < 448) ? height : 448;
    self->height = height;
    if (self->width == 0)
        self->width = 640;
    if (self->height == 0)
        self->height = 448;
    self->x = x;
    self->y = y;
    self->hidden = 0;
    self->blend[0] = 0;
    self->blend[1] = 2;
    self->blend[2] = 2;
    self->blend[3] = 2;
    self->blend[4] = 0x80;
    self->firstFrame = 1;
    self->field_f4 = 0;
    self->field_f8 = 0;
    self->base.field_38 = arg;
    self->z = z;
    self->scaleX = 1.0f;
    self->scaleY = 1.0f;
    if (self->video != NULL) {
        MpegVideo_dtor(self->video, 1);
        self->video = NULL;
    }
    mem = Mem_New(0x20, kFile, 196);
    if (mem != NULL)
        mem = (__typeof__(mem))MpegVideo_ctor(mem, self->width, self->height, self);
    self->video = (__typeof__(self->video))mem;
    if (self->audio != NULL) {
        MpegAudio_dtor(self->audio, 1);
        self->audio = NULL;
    }
    mem = Mem_New(0x84, kFile, 202);
    if (mem != NULL)
        mem = (__typeof__(mem))MpegAudio_ctor(mem, self);
    self->audio = (__typeof__(self->audio))mem;
    if (self->file != NULL) {
        Mem_Delete(self->file);
        self->file = NULL;
    }
    mem = Mem_New(0x140, kFile, 209);
    if (mem != NULL)
        mem = (__typeof__(mem))MpegFile_ctor(mem);
    self->file = (__typeof__(self->file))mem;
    mem = Mem_New(0x24, kFile, 212);
    if (mem != NULL)
        mem = (__typeof__(mem))MpegReader_ctor(mem, self->file, self->video, self->audio);
    self->reader = (__typeof__(self->reader))mem;
    self->lastFrame = NULL;
    self->field_cc = 0;
    self->loop = 0;
    return self;
}

/* 0x0018a750 (120 B) vtable slot 12: the end noticed (the audio stopped,
   the file closed when asked) */
int PSXMediaControl_Tick(PSXMediaControl *self, float dt)
{
    GameObject_Tick(&self->base.base, dt);
    if ((!self->finished || self->closePending) && self->ended) {
        MpegAudio_Stop(self->audio);
        if (self->closePending)
            PSXMediaControl_Close(self);
        self->finished = 1;
        self->playing = 0;
        self->closePending = 0;
    }
    return 1;
}

/* 0x0018a7d0 (76 B) back to the start */
void PSXMediaControl_Rewind(PSXMediaControl *self)
{
    MpegFile_Rewind(self->file);
    MpegVideo_Reset(self->video);
    MpegAudio_Stop(self->audio);
    self->audioStarted = 0;
    self->ended = 0;
    self->videoDone = 0;
    self->field_f4 = 0;
    self->closePending = 0;
}

/* 0x0018a820 (124 B) vtable slot 14: decoding started once */
int PSXMediaControl_PrepareGeom(PSXMediaControl *self)
{
    if (!self->finished && !self->paused && !self->playing) {
        MpegDecoder_Start(self->video->decoder);
        MpegReader_Start(self->reader);
        self->playing = 1;
        self->audioStarted = 0;
        if (g_videoCard != NULL)
            VideoCard_0016da40(&g_videoCard->base, 0);
    }
    return 1;
}

/* the frame drawn over the scene (inlined three times) */
static inline void PSXMediaControl_Show(PSXMediaControl *self, MovieFrame *frame)
{
    TextureTransfer_ShowFrame(self->xfer, frame->image, self->frameWidth, self->frameHeight,
                              self->x, self->y, self->frameHeight, frame->upload,
                              frame->bitbltbuf, frame->draw, frame->alpha, frame->xyz0,
                              frame->xyz1, self->blend[0], self->blend[1], self->blend[2],
                              self->blend[3], self->blend[4], self->scaleX, self->scaleY,
                              self->z);
}

/* 0x0018a8a0 (772 B) vtable slot 15: a frame decoded (the first one sizes
   the decoder) and shown, the reader fed till scan line 425; at the end
   the last frame again, then rewound (looping) or ended */
int PSXMediaControl_RenderPre3D(PSXMediaControl *self)
{
    MovieFrame *frame;
    s32         r;

    GameObject_RenderPre3D(&self->base.base);
    if (self->finished)
        return 1;
    if (PSXRenderTarget_WaitDma(0, 3) == 0) {
        if (!self->paused && !self->videoDone) {
            if (self->firstFrame) {
                r = MpegVideo_Decode(self->video);
                self->frameWidth = self->video->mpeg->width;
                self->frameHeight = self->video->mpeg->height;
                self->video->field_18 = (s32)(s_frameBytes * ((float)self->frameWidth *
                                                              (float)self->frameHeight));
                MpegDecoder_Setup(self->video->decoder, self->x, self->y, self->frameWidth,
                                  self->frameHeight, self->frameHeight);
                self->firstFrame = 0;
            } else {
                r = MpegVideo_Decode(self->video);
            }
            if (r == kMpegEnd || r == -1) {
                if (self->loop) {
                    PSXMediaControl_Rewind(self);
                } else {
                    self->videoDone = 1;
                    self->ended = 1;
                    self->finished = 1;
                    self->closePending = 1;
                    self->field_cc = 0;
                }
            }
        }
        frame = MpegDecoder_GetFrame(self->video->decoder);
        if (frame != NULL) {
            if (!self->hidden)
                PSXMediaControl_Show(self, frame);              /* inlined */
            PSXMediaControl_Update(self);
            while (T1_COUNT < 0x1a9)
                MpegReader_Feed(self->reader, self->video->mpeg, 0);
            self->lastFrame = frame;
        } else {
            if (!self->hidden && self->lastFrame != NULL)
                PSXMediaControl_Show(self, self->lastFrame);        /* inlined */
            if (self->loop) {
                PSXMediaControl_Rewind(self);
            } else {
                self->ended = 1;
                self->finished = 1;
                self->closePending = 1;
                PSXMediaControl_Update(self);
            }
        }
    }
    return 1;
}

/* 0x0018abb0 (108 B) vtable slot 33: the movie loaded opened and started */
int PSXMediaControl_Open(PSXMediaControl *self)
{
    if (!self->ready)
        return 0;
    if (PSXMediaControl_OpenFile(self, self->path, self->base.field_38) == 1) {
        self->finished = 0;
        self->opened = 1;
    } else {
        self->finished = 1;
        self->opened = 0;
        return 0;
    }
    return 1;
}

/* 0x0018ac20 (84 B) vtable slot 34 */
void PSXMediaControl_Stop(PSXMediaControl *self)
{
    if (!self->finished) {
        self->video->state = kMpegStopped;
        MpegAudio_Stop(self->audio);
        MpegVideo_Reset(self->video);
        PSXMediaControl_Close(self);
        self->finished = 1;
    }
}

/* 0x0018ac80 (44 B) vtable slot 36 */
int PSXMediaControl_IsPlaying(PSXMediaControl *self)
{
    int playing = 1;

    if (self->finished)
        playing = 0;
    else if (self->paused)
        playing = 0;
    return playing;
}

/* 0x0018acb0 (28 B) vtable slot 18 */
int PSXMediaControl_Pause(PSXMediaControl *self, int paused)
{
    if (paused)
        self->paused = 1;
    else
        self->paused = 0;
    return 0;
}

/* 0x0018acd0 (316 B) path opened (unless already) and the decoders
   started, their stream callbacks set; 1, or 0 when the file does not
   open */
s32 PSXMediaControl_OpenFile(PSXMediaControl *self, const char *path, s32 arg)
{
    if (self->ended && self->closePending) {
        MpegAudio_Stop(self->audio);
        PSXMediaControl_Close(self);
        self->finished = 1;
        self->playing = 0;
        self->closePending = 0;
    }
    self->base.field_38 = arg;
    strcpy(self->path, path);
    if (!self->opened && !MpegFile_Open(self->file, self->path, self->base.field_38))
        return 0;
    sceMpegInit();
    MpegVideo_Start(self->video);
    MpegAudio_Start(self->audio);
    sceMpegAddStrCallback(self->video->mpeg, SCE_MPEG_STR_M2V, 0, MpegVideo_VideoCallback, self);
    sceMpegAddStrCallback(self->video->mpeg, SCE_MPEG_STR_PCM, 0, MpegVideo_PcmCallback, self);
    self->playing = 0;
    self->audioStarted = 0;
    self->ended = 0;
    self->videoDone = 0;
    s_unused7698 = 0;
    self->lastFrame = NULL;
    self->frameWidth = 0;
    self->frameHeight = 0;
    self->firstFrame = 1;
    self->field_f4 = 0;
    self->closePending = 0;
    self->ready = 1;
    self->opened = 1;
    return 1;
}

/* 0x0018ae10 (120 B) the decoders stopped, the file closed */
void PSXMediaControl_Close(PSXMediaControl *self)
{
    if (self->video != NULL)
        MpegVideo_Stop(self->video);
    if (self->audio != NULL)
        MpegAudio_Close(self->audio);
    if (self->file != NULL)
        MpegFile_Close(self->file);
    self->lastFrame = NULL;
    if (g_videoCard != NULL)
        VideoCard_0016da60(&g_videoCard->base);
}

/* 0x0018ae90 (64 B) the audio kept going (started once) */
void PSXMediaControl_Update(PSXMediaControl *self)
{
    MpegAudio_Update(self->audio);
    if (!self->audioStarted)
        self->audioStarted = MpegAudio_Started(self->audio);
}

/* 0x0018aed0 (12 B) vtable slot 28 */
void PSXMediaControl_SetPosition(PSXMediaControl *self, s32 x, s32 y)
{
    self->x = x;
    self->y = y;
}

/* 0x0018aee0 (8 B) vtable slot 30 */
void PSXMediaControl_SetDepth(PSXMediaControl *self, float z)
{
    self->z = z;
}

/* 0x0018aef0 (8 B) vtable slot 31 */
void PSXMediaControl_SetLoop(PSXMediaControl *self, s32 loop)
{
    self->loop = loop;
}

/* 0x0018af00 (8 B) vtable slot 32 */
s32 PSXMediaControl_GetLoop(PSXMediaControl *self)
{
    return self->loop;
}

/* 0x0018af10 (12 B) vtable slot 29 */
void PSXMediaControl_SetScale(PSXMediaControl *self, float scaleX, float scaleY)
{
    self->scaleX = scaleX;
    self->scaleY = scaleY;
}

/* 0x0018af20 (124 B) vtable slot 40: another movie, the one playing
   stopped */
s32 PSXMediaControl_Play(PSXMediaControl *self, const char *path, s32 arg)
{
    if (PMC_CALL(self, PMC_SLOT_IS_PLAYING, int (*)(PSXMediaControl *))(self))
        PMC_CALL(self, PMC_SLOT_STOP, void (*)(PSXMediaControl *))(self);
    self->opened = 0;
    strcpy(self->path, path);
    return PSXMediaControl_OpenFile(self, self->path, arg);
}

/* 0x0018afa0 (8 B) vtable slot 39 */
void PSXMediaControl_Set38(PSXMediaControl *self, s32 value)
{
    self->base.field_38 = value;
}

/* 0x0018afb0 (8 B) vtable slot 35 */
int PSXMediaControl_virtual_35(PSXMediaControl *self)
{
    (void)self;
    return 0;
}

/* 0x0018afc0 (8 B) vtable slot 37 */
int PSXMediaControl_virtual_37(PSXMediaControl *self)
{
    (void)self;
    return 0;
}

/* 0x0018afd0 (8 B) vtable slot 38 */
int PSXMediaControl_virtual_38(PSXMediaControl *self)
{
    (void)self;
    return 0;
}

/* defined after their uses, so MWCC reads them from memory as the original does */
extern const s32 kMpegStopped = 1;
extern const s32 kMpegEnd = 3;

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420c40 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420c58 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420c68 */
static const void *MediaControl_typeinfo_bases[] = {         /* 0x00420c80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *MediaControl_typeinfo[2] = { "MediaControl", MediaControl_typeinfo_bases };        /* 0x00420c98 */
static const void *PSXMediaControl_typeinfo_bases[] = {      /* 0x00420ca0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)MediaControl_typeinfo, 0, 0, 0,
};
static const void *PSXMediaControl_typeinfo[2] = { "PSXMediaControl", PSXMediaControl_typeinfo_bases };     /* 0x00420cc0 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void MediaControl_Activate(struct MediaControl *);
void MediaControl_Deactivate(struct MediaControl *);
int MediaControl_LostFocus(struct MediaControl *);
void MediaControl_OnActivate(struct MediaControl *);
void MediaControl_OnDeactivate(struct MediaControl *);
int MediaControl_Restore(struct MediaControl *);
void *PSXMediaControl_vtable[] = {            /* 0x00453670 */
    (void *)PSXMediaControl_typeinfo, 0, (void *)PSXMediaControl_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)MediaControl_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)MediaControl_Activate, (void *)GameObject_ActivateTree,
    (void *)MediaControl_OnDeactivate, (void *)MediaControl_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PSXMediaControl_Tick, (void *)GameObject_Slot13,
    (void *)PSXMediaControl_PrepareGeom, (void *)PSXMediaControl_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)PSXMediaControl_Pause, (void *)MediaControl_LostFocus,
    (void *)MediaControl_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)MediaControl_Init, (void *)PSXMediaControl_SetPosition,
    (void *)PSXMediaControl_SetScale, (void *)PSXMediaControl_SetDepth, (void *)PSXMediaControl_SetLoop,
    (void *)PSXMediaControl_GetLoop, (void *)PSXMediaControl_Open, (void *)PSXMediaControl_Stop,
    (void *)PSXMediaControl_virtual_35, (void *)PSXMediaControl_IsPlaying, (void *)PSXMediaControl_virtual_37,
    (void *)PSXMediaControl_virtual_38, (void *)PSXMediaControl_Set38, (void *)PSXMediaControl_Play,
};

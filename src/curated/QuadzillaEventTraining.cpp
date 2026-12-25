/* QuadzillaEventTraining.cpp - the training (0x223f80-0x227b9f):
 * TrainingRaceEvent, a QuadzillaEvent on the training track: the
 * instructor's dialogue ("audio\Training\dialogue.aud", its cues driving
 * the demonstrations), six lessons (gas and brake, reverse, steering, jump
 * and land, stunt, preload) each shown first on the jumbotron (a camera
 * projected on its four panes) with a recorded run, then tried from its
 * start by the player, guided by the arrows to its markers; a lesson
 * passed or failed, then the next; the ending's prize. The TU also emitted
 * MarkerLights' destructor.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_event.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/ingame_menus.h"      /* Menu_* */
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController_*, QuadzillaCameraPreRace_* */
#include "curated/psx_camera.h"         /* PSXCamera_* */
#include "curated/psx_audio.h"          /* PSXDialogue, PSXSoundGroup */
#include "curated/vec4_make.h"
#include "curated/psx_control.h"        /* PSXInputDevice, ControlEvent */
#include "curated/simple_vcr.h"         /* SimpleVCR_* */
#include "curated/psx_video_card.h"     /* PSXVideoCard */
#include "curated/renderable_object.h"  /* PSXRenderableObject_dtor */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, g_renderer, g_textureTable */
#include "curated/v4.h"

extern PSXDialogue *PSXDialogue_ctor(PSXDialogue *self, PSXSoundInterface *audio,
                                     PSXSoundGroup *group, int active);         /* 0x00150660 */
extern PSXDialogue *PSXDialogue_LoadLines(PSXDialogue *self, s32 count, const char *prefix); /* 0x001508e0 */
extern int   PSXDialogue_Stop(PSXDialogue *self, float fade);                   /* 0x00150bd0 */
extern int   PSXDialogue_Play(PSXDialogue *self, s32 line, int queue, int stopFirst); /* 0x00150e20 */
extern void  PSXDialogue_AddCue(PSXDialogue *self, s32 line, float time);       /* 0x00151070 */
extern void  PSXDialogue_SortCues(PSXDialogue *self, s32 line);                 /* 0x001510b0 */
extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);      /* 0x0034d060 */
extern ContainerList *ContainerList_dtor_0014f260(ContainerList *self, short flag); /* 0x0014f260 */
extern int   ControlBinding_IsMapped(s32 action, s32 kind, const struct ControlBinding *b,
                                     u32 modifiers);                            /* 0x00121cb0 */
extern struct ProjectedScreen *ProjectedScreen_ctor(struct ProjectedScreen *self, int active); /* 0x00333840 */
extern struct ProjectedScreen *ProjectedScreen_Init(struct ProjectedScreen *self, s32 count); /* 0x00333900 */
extern void  ProjectedScreen_SetRect(struct ProjectedScreen *self, s32 i, PSXTexMap *tex, s32 x,
                                     s32 y);                                    /* 0x00333950 */
extern void  ProjectedScreen_Read(struct ProjectedScreen *self);               /* 0x00333a20 */
extern void  QuadzillaRider_LetGo(void *rider);                                 /* 0x002daa90 */
extern void  ResourcePack_Open(const char *name, s32 a1, s32 a2, s32 a3, s32 a4, s32 a5,
                               s32 a6);                                         /* 0x002ff360 */
extern void  ResourcePack_Close(const char *name, s32 a1, s32 a2, s32 a3);      /* 0x002ff570 */
extern int   Camera_SetScreen(Camera *self, float aspectScale, s32 width, s32 height); /* 0x0011a810 */
extern int   PSXVideoCard_SetDrawFormat(PSXVideoCard *self, s32 width, s32 height,
                                        s32 bytesPerPixel);                     /* 0x00161360 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern float sqrtf(float x);                                                    /* sqrt.s, VU0 */
extern float fabsf(float x);                                                    /* abs.s */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern char  g_trackPath[];                     /* 0x00406360 "tracks\<track>\" */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */

static const char kFile[] = "QuadzillaEventTraining.cpp";

/* the vector header (static initializer, not yet curated) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7720 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7730 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7740 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7750 */

/* a lesson's start and heading (0x4084f0, 0x408540) */
static float s_lessonStart[6][3] = {                    /* 0x004084f0 */
    { 130.0f, 90.75f, 646.54f }, { 87.74f, 90.75f, 433.21f }, { 130.03f, 90.75f, 646.63f },
    { 292.58f, 90.75f, 388.82f }, { 292.58f, 90.75f, 388.82f }, { 340.51f, 90.75f, 596.91f },
};
static float s_lessonDir[6][3] = {                      /* 0x00408540 */
    { -0.203f, 0.0f, -0.979f }, { -0.203f, 0.0f, -0.979f }, { -0.203f, 0.0f, -0.979f },
    { 0.171f, 0.0f, 0.985f }, { 0.171f, 0.0f, 0.985f }, { -0.983f, 0.0f, 0.182f },
};
/* the course's markers: where, how near (0x408590) */
static float s_markers[4][4] = {                        /* 0x00408590 */
    { 89.0f, 90.0f, 433.48f, 18.0f }, { 294.56f, 90.0f, 396.25f, 18.0f },
    { 332.73f, 90.0f, 597.4f, 18.0f }, { 129.7f, 90.0f, 638.0f, 18.0f },
};
/* the jumbotron's panes in its texture (0x4085d0) */
static s32 s_jumboPanes[4][2] = { { 0, 0 }, { 128, 0 }, { 128, 128 }, { 0, 128 } }; /* 0x004085d0 */
static const char *s_lessonNames[6] = {                 /* 0x004085f0 */
    "Gas and Brake", "Reverse", "Steering", "Jump and Land", "Stunt", "Preload",
};

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RO_CALL(o, slot, T)     VIRTUAL_CALL_AT(0x168, (slot), T)
#define GAME_CALL(slot, T)      VIRTUAL_CALL(GAME(), base.base.vptr, (slot), T)
#define SOUND_SLOT_PLAY         0x1c    /* 5 (s32) a PSXSound's */
#define INDEV_CALL(d, slot, T)  VIRTUAL_CALL((d), vptr, (slot), T)
#define INDEV_SLOT_STOP_MOTOR   0x40    /* 14 (motor) */
#define INDEV_SLOT_PRESENT      0x48    /* 16 the pad plugged in */
#define PROFILE_AUTOSAVE(p)     (((QuadzillaUIProfile *)(p))->saved)
#define PROFILE_VOLUME(p)       (((QuadzillaUIProfile *)(p))->sfx)
#define PROFILE_SCHEME(p)       (((QuadzillaUIProfile *)(p))->scheme)
#define PROFILE_TRAINED(p)      (((QuadzillaUIProfile *)(p))->quads[8]) /* the training done */
#define RIDER_STUNT(r)          (*(s32 *)((u8 *)(r) + 0x40c))   /* 0xff none */
#define RIDER_MODEL(r)          (*(SoultreeNode **)((u8 *)(r) + 4))
#define RECF_02                 0x02    /* held out of the race */
#define OVERLAYS_PAD(o)         OVERLAYS_FIELD(o, controller)   /* the pad's diagram */
#define OVERLAYS_INFO_TEXT(o)   OVERLAYS_FIELD(o, infoText)
#define OVERLAYS_SUMMARY(o)     OVERLAYS_FIELD(o, summary)
#define OVERLAYS_CARD(o)        OVERLAYS_FIELD(o, cardMenu)
#define OVERLAYS_END(o)         OVERLAYS_FIELD(o, continueMenu)   /* the training's end menu */
#define MENU_UP(m)              (*((u8 *)(m) + 0x29) & 1)
#define SCREEN_SOURCE(s)        (*(Camera **)((u8 *)(s) + 0x30))


/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the event running (the cue callback's) */
static inline TrainingRaceEvent *Training_Event(void)
{
    return (TrainingRaceEvent *)GAME()->event;
}

/* a line of list at random */
static inline s32 Training_RandomLine(ContainerList *list)
{
    return ContainerList_Int_Get(list, FTOI_N((float)list->count * (4.656613e-10f * (float)rand())));
}

/* the quad back at the lesson's start */
static inline void Training_PlaceQuad(TrainingRaceEvent *self)
{
    self->quad->startPos.x = s_lessonStart[self->lesson][0];
    self->quad->startPos.y = s_lessonStart[self->lesson][1];
    self->quad->startPos.z = s_lessonStart[self->lesson][2];
    self->quad->startDir.x = s_lessonDir[self->lesson][0];
    self->quad->startDir.y = s_lessonDir[self->lesson][1];
    self->quad->startDir.z = s_lessonDir[self->lesson][2];
}

/* the instructor's line said now */
static inline void Training_Say(TrainingRaceEvent *self, s32 line)
{
    PSXDialogue_Play(self->dialogue, line, 0, 1);
    self->talk = TRAIN_TALKING;
}

/* the pad's motors stopped */
static inline void Training_StopMotors(void)
{
    PSXInputDevice *pad = GAME()->base.base.control->base.devices[0];

    INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 0);
    pad = GAME()->base.base.control->base.devices[0];
    INDEV_CALL(pad, INDEV_SLOT_STOP_MOTOR, void (*)(PSXInputDevice *, s32))(pad, 1);
}

/* a lesson's demonstration (its recorded run) played */
static inline void Training_PlayDemo(TrainingRaceEvent *self, char *path, const char *fmt)
{
    snprintf(path, 0x104, fmt, g_trackPath, self->lesson + 1);
    ResourcePack_Open("VCR_tr", 0, 0, 0, 0, 0, 0);
    QuadzillaEvent_PlayReplay(&self->base, path, 0);
    ResourcePack_Close("VCR_tr", 0, 0, 0);
    self->demo = 1;
}

/* the follow camera turned by angle, both ways (the preload demonstration);
   the chained assignment sets the angle before the camera is looked up */
static inline void Training_TurnCamera(float angle)
{
    float pitch, yaw;

    pitch = yaw = angle;
    QuadzillaFollowCamera *follow = ((QuadzillaEvent *)GAME()->event)->controllers[0]->follow;
    
    follow->base.pitchOffset = follow->base.pitchOffset + pitch;
    follow = ((QuadzillaEvent *)GAME()->event)->controllers[0]->follow;
    follow->base.yawOffset = follow->base.yawOffset + yaw;
}

/* the follow camera turned back by angle */
static inline void Training_TurnCameraBack(float angle)
{
    float pitch, yaw;

    pitch = yaw = angle;
    QuadzillaFollowCamera *follow = ((QuadzillaEvent *)GAME()->event)->controllers[0]->follow;
    
    follow->base.pitchOffset = follow->base.pitchOffset - pitch;
    follow = ((QuadzillaEvent *)GAME()->event)->controllers[0]->follow;
    follow->base.yawOffset = follow->base.yawOffset - yaw;
}

/* 0x00223f80 (1232 B) the dialogue's cues: the flyover's next segment
   (line 1), the pad's buttons and sticks shown (lines 10, 15, 28), a
   lesson's demonstration started (line 27), the preload one paused and
   resumed with its sounds and the camera turned (line 28) */
void TrainingRaceEvent_OnDialogueCue(s32 line, s32 cue)
{
    TrainingRaceEvent *self = Training_Event();
    GameObject *pad;
    SimpleVCR *vcr;
    char path[0x104];

    switch (line) {
    case 1:
        switch (cue) {
        case 0:
            QuadzillaCameraPreRace_PlaySegment(self->base.controllers[0]->preRace, 1, NULL);
            self->flyoverDone = 0;
            break;
        }
        break;
    case 10:
        switch (cue) {
        case 0:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_ShowStick(pad, 0, 1);
            break;
        case 1:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_ShowStick(pad, 0, 0);
            break;
        }
        break;
    case 15:
        switch (cue) {
        case 0:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_ShowStick(pad, 2, 1);
            break;
        case 1:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_ShowStick(pad, 2, 0);
            break;
        }
        break;
    case 27:
        switch (cue) {
        case 0:
            Training_PlayDemo(self, path, "%slesson%da.vcr");
            break;
        case 1:
            Training_PlayDemo(self, path, "%slesson%db.vcr");
            break;
        }
        break;
    case 28:
        switch (cue) {
        case 0:
            self->base.replays[0]->playing = 0;
            GO_CALL(self->quad->engineSound, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(
                self->quad->engineSound, 1);
            Training_TurnCameraBack(0.6981316f);
            break;
        case 1:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_ShowStick(pad, 1, 1);
            break;
        case 2:
            GO_CALL(self->preloadA, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->preloadA, 0);
            pad = OVERLAYS_PAD(((QuadzillaEvent *)GAME()->event)->overlays);
            if (pad != NULL)
                QuadzillaControllerOverlay_FreezeStick(pad, 1, 1);
            break;
        case 3:
            vcr = self->base.replays[0];
            vcr->playing = 1;
            SimpleVCR_Play(vcr, 1e-06f);
            GO_CALL(self->quad->engineSound, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(
                self->quad->engineSound, 0);
            break;
        case 4:
            self->base.replays[0]->playing = 0;
            GO_CALL(self->quad->engineSound, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(
                self->quad->engineSound, 1);
            break;
        case 5:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_FreezeStick(pad, 1, 0);
            break;
        case 6:
            vcr = self->base.replays[0];
            vcr->playing = 1;
            SimpleVCR_Play(vcr, 1e-06f);
            GO_CALL(self->quad->engineSound, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(
                self->quad->engineSound, 0);
            GO_CALL(self->preloadB, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->preloadB, 0);
            Training_TurnCamera(0.6981316f);
            break;
        case 7:
            if ((pad = OVERLAYS_PAD(self->base.overlays)) != NULL)
                QuadzillaControllerOverlay_ShowStick(pad, 1, 0);
            break;
        }
        break;
    }
}

/* Init of self->list[i] as the constructor does it (its `this` is read from
   the stack): the element's offset first, then this, then the member's
   offset (three times a turn) */
#define TRAIN_LIST_INIT(self, list, i) \
    { \
        s32 off_ = (i) * (s32)sizeof(ContainerList); \
 \
        ContainerList_Int_Init((ContainerList *)((u8 *)(self) + off_ + \
                                                 OFFSET_OF(TrainingRaceEvent, list)), 1, 0x10); \
    }

/* 0x00224450 (684 B) the dialogue lists empty, nothing loaded; the lesson
   state reset */
TrainingRaceEvent *TrainingRaceEvent_ctor(TrainingRaceEvent *volatile self, int active)
{
    s32 i;

    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = TRAININGRACEEVENT_VTABLE;
    self->base.iface.vptr = TRAININGRACEEVENT_VTABLE2;
    Vec4_Default(&self->takeoff);
    Vec4_Default(&self->jumboTarget);
    __construct_array(self->briefing, (void *)ContainerList_Int_ctor,
                      (void *)ContainerList_dtor_0014f260, sizeof(ContainerList), 6);
    __construct_array(self->chase, (void *)ContainerList_Int_ctor,
                      (void *)ContainerList_dtor_0014f260, sizeof(ContainerList), 6);
    __construct_array(self->special, (void *)ContainerList_Int_ctor,
                      (void *)ContainerList_dtor_0014f260, sizeof(ContainerList), 6);
    ContainerList_Int_ctor(&self->success);
    ContainerList_Int_ctor(&self->tooLong);
    ContainerList_Int_ctor(&self->wreck);
    self->lesson = 0;
    self->quad = NULL;
    self->lessonState = TRAIN_LESSON_BRIEF;
    self->jumbotron = NULL;
    self->jumboMain = 0;
    self->demo = 0;
    self->talk = TRAIN_TALK_IDLE;
    self->jumboCamera = NULL;
    self->fading = 0;
    self->prize = 0;
    self->flyoverDone = 0;
    self->started = 0;
    for (i = 0; i < 2; i++)
        self->arrows[i] = NULL;
    for (i = 0; i < 6; i++) {
        TRAIN_LIST_INIT(self, briefing, i)
        TRAIN_LIST_INIT(self, chase, i)
        TRAIN_LIST_INIT(self, special, i)
    }
    ContainerList_Int_Init(&self->success, 1, 0x10);
    ContainerList_Int_Init(&self->tooLong, 1, 0x10);
    ContainerList_Int_Init(&self->wreck, 1, 0x10);
    self->introLine = 0;
    self->introPrizeLine = 0;
    self->firstEnding = 0;
    self->restEnding = 0;
    self->finalSuccess = 0;
    self->dialogue = NULL;
    self->preloadA = NULL;
    self->preloadB = NULL;
    self->savedVolume = 0;
    self->phase = TRAIN_PHASE_INTRO;
    self->camPitch = 0.0f;
    self->camYaw = 0.0f;
    TrainingRaceEvent_ResetLesson(self);
    return self;
}

/* 0x00224700 (340 B) the jumbotron released, the preload sounds freed, the
   sounds' volume back */
TrainingRaceEvent *TrainingRaceEvent_dtor(TrainingRaceEvent *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = TRAININGRACEEVENT_VTABLE;
        self->base.iface.vptr = TRAININGRACEEVENT_VTABLE2;
        if (self->jumbotron != NULL)
            GO_CALL(self->jumbotron, GO_SLOT_RELEASE, void (*)(struct ProjectedScreen *))(
                self->jumbotron);
        PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->preloadA);
        PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->preloadB);
        GO_CALL(GAME()->sfxGroup, GROUP_SLOT_SET_VOLUME, void (*)(PSXSoundGroup *, s32))(
            GAME()->sfxGroup, self->savedVolume);
        if (&self->wreck != NULL)
            Mem_FreeUntagged(self->wreck.items);
        if (&self->tooLong != NULL)
            Mem_FreeUntagged(self->tooLong.items);
        if (&self->success != NULL)
            Mem_FreeUntagged(self->success.items);
        __destroy_arr(self->special, (void *)ContainerList_dtor_0014f260, sizeof(ContainerList), 6);
        __destroy_arr(self->chase, (void *)ContainerList_dtor_0014f260, sizeof(ContainerList), 6);
        __destroy_arr(self->briefing, (void *)ContainerList_dtor_0014f260, sizeof(ContainerList), 6);
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00224860 (536 B) a lesson's state cleared: the arrows at its marker
   (the preload's second at the first marker), the pad's diagram and the
   info text reset, the chase camera's angles and spin restored */
void TrainingRaceEvent_ResetLesson(TrainingRaceEvent *self)
{
    QuadzillaFollowCamera *follow;
    Vec4 t;
    Vec4 pos;
    Vec4 dir;
    Vec4 pos2;
    Vec4 dir2;
    s32 m;

    self->steps[0] = 0;
    self->steps[1] = 0;
    self->steps[2] = 0;
    self->steps[3] = 0;
    if (self->quad != NULL)
        self->quad->inputBlocked = 0;
    self->resultWait = 0.0f;
    self->reverseTime = 0.0f;
    self->grounded = 1;
    self->field_228 = 0;
    self->lessonFlag = 0;
    self->stuntLanded = 0;
    self->stuntCrashed = 0;
    self->airborne = 0;
    self->nagTime = 24.0f;
    t.x = 0.0f;
    t.y = 0.0f;
    t.z = 0.0f;
    t.w = 0.0f;
    self->takeoff = t;
    self->started = 0;
    if (self->arrows[0] != NULL) {
        m = TrainingRaceEvent_ArrowMarker(self, self->lesson);
        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        dir.w = 1.0f;
        pos.x = s_markers[m][0];
        pos.y = s_markers[m][1] + 25.0f;
        pos.z = s_markers[m][2];
        pos.w = 1.0f;
        MarkerLights_SetTarget(self->arrows[0], &pos, &dir);
        SoultreeObject_UpdateSearch((SoultreeNode *)self->arrows[0]);
    }
    if (self->lesson == 2 && self->arrows[1] != NULL) {
        dir2.y = 0.0f;
        dir2.x = 1.0f;
        dir2.z = 0.0f;
        dir2.w = 1.0f;
        pos2.w = 1.0f;
        pos2.x = s_markers[0][0];
        pos2.y = s_markers[0][1] + 25.0f;
        pos2.z = s_markers[0][2];
        MarkerLights_SetTarget(self->arrows[1], &pos2, &dir2);
        SoultreeObject_UpdateSearch((SoultreeNode *)self->arrows[1]);
    }
    if (self->base.overlays != NULL && OVERLAYS_PAD(self->base.overlays) != NULL)
        QuadzillaControllerOverlay_Reset(OVERLAYS_PAD(self->base.overlays));
    if (self->base.overlays != NULL && OVERLAYS_INFO_TEXT(self->base.overlays) != NULL)
        QuadzillaInfoText_Hide(OVERLAYS_INFO_TEXT(self->base.overlays), 0);
    if (self->base.controllers[0] != NULL) {
        follow = self->base.controllers[0]->follow;
        follow->base.pitchOffset = self->camPitch;
        self->base.controllers[0]->follow->base.yawOffset = self->camYaw;
        self->base.controllers[0]->follow->base.target->worldSpin = s_origin;
    }
}

/* 0x00224a80 (1620 B) vtable slot 10: the riders' quad 4; the preload
   sounds; the event's and the tree's; the player's quad at the lesson's
   start; the jumbotron's camera (256 x 192, at the stands, looking at the
   course) and its four panes ("<textures>jumbotron<n>"); the two arrows;
   the instructor's dialogue ("Training\" lines, the cues); the sounds'
   volume (the profile's), the HUD's training mode, the chase camera's
   angles kept. NULL on a failure */
GameObject *TrainingRaceEvent_Initialize(TrainingRaceEvent *self)
{
    Vec4 eye;
    char name[0x104];
    int failed;
    QuadzillaVehicle *quad;
    void *p;
    void *arrow;
    s32 id;
    s32 i;
    s32 j;

    GAME()->settings->quads[0] = 4;
    failed = 0;
    QuadzillaAudio_LoopSound(&self->preloadA, "Training\\preloada.vag", 1, GAME()->sfxGroup);
    QuadzillaAudio_LoopSound(&self->preloadB, "Training\\preloadb.vag", 1, GAME()->sfxGroup);
    if (QuadzillaEvent_Initialize(&self->base) == NULL)
        failed = 1;
    if (!failed && !GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(TrainingRaceEvent *))(self))
        failed = 1;
    self->quad = RACERS_VEHICLES(self->base.racers)[0];
    Training_PlaceQuad(self);
    quad = self->quad;
    QuadzillaVehicle_Reset(quad, &quad->startPos, &quad->startDir, &quad->startUp, 0);
    p = Mem_New(0x350, kFile, 365);
    if (p != NULL)
        p = (__typeof__(p))PSXCamera_ctor((PSXCamera *)p, 1);
    self->jumboCamera = (__typeof__(self->jumboCamera))p;
    PSXCamera_Init(self->jumboCamera, 256, 192, 1.3333334f);
    Camera_Place((Camera *)self->jumboCamera, self->base.scene->base.visSpaces[0], 2);
    Camera_CopyViewport((Camera *)self->jumboCamera, (Camera *)self->base.cameras[0]);
    {
        Vec4 t_;
        VEC4_SET(&t_, -60.96f, 192.5869f, -41.5956f, 1.0f);
        eye = t_;
    }
    {
        Vec4 t_;
        VEC4_SET(&t_, -61.349f, 192.8339f, -42.4826f, 1.0f);
        self->jumboTarget = t_;
    }
    Camera_SetView((Camera *)self->jumboCamera, &eye, NULL, &s_axisY, NULL, NULL);
    GO_CALL(self->jumboCamera, CAM_SLOT_LOOK_AT, void (*)(PSXCamera *, const Vec4 *))(
        self->jumboCamera, &self->jumboTarget);
    GameObject_InsertBefore((GameObject *)self->jumboCamera, (GameObject *)self->base.cameras[0],
                            (u32)-3);
    GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *,
                                              Camera *))(
        GAME(), (Camera *)self->jumboCamera, (Camera *)self->base.cameras[0], NULL, NULL);
    p = Mem_New(0x40, kFile, 384);
    if (p != NULL)
        p = (__typeof__(p))ProjectedScreen_ctor((struct ProjectedScreen *)p, 1);
    self->jumbotron = (__typeof__(self->jumbotron))p;
    if (ProjectedScreen_Init(self->jumbotron, 4) == NULL) {
        GO_CALL(self->jumbotron, GO_SLOT_RELEASE, void (*)(struct ProjectedScreen *))(
            self->jumbotron);
        self->jumbotron = NULL;
    } else {
        SCREEN_SOURCE(self->jumbotron) = (Camera *)self->jumboCamera;
        for (i = 1; i <= 4; i++) {
            snprintf(name, 0x104, "%sjumbotron%1d", g_texturePath, i);
            id = NamedTable_Find(g_textureTable, name, 1);
            ProjectedScreen_SetRect(self->jumbotron, i, (PSXTexMap *)g_textureTable->entries[id].object,
                                    s_jumboPanes[i - 1][0], s_jumboPanes[i - 1][1]);
        }
    }
    for (j = 0; j < 2; j++) {
        p = Mem_New(0x230, kFile, 408);
        if (p != NULL)
            p = MarkerLights_ctor((MarkerLights *)p, 0);
        arrow = (void *)MarkerLights_Init((MarkerLights *)p, "arrow.slt", self->base.scene->base.terrain, 1, 4.0f);
        self->arrows[j] = (arrow != NULL) ? (u8 *)arrow - 8 : (u8 *)arrow;
        if (self->arrows[j] != NULL) {
            GameObject_AddChild(&self->base.base,
                                (GameObject *)UPCASTV(8, self->arrows[j]), 2);
            SoultreeObject_InsertInSpace((SoultreeNode *)self->arrows[j],
                                         self->base.scene->base.visSpaces[0], 2);
        } else {
            if (self->arrows[j] != NULL)
                RO_CALL(self->arrows[j], ST_SLOT_DTOR, void (*)(void *, s32))(self->arrows[j], 1);
            self->arrows[j] = NULL;
        }
    }
    GO_CALL(GAME()->musicGroup, GROUP_SLOT_SET_PAUSED, void (*)(PSXSoundGroup *, s32, s32))(
        GAME()->musicGroup, 1, 0);
    p = Mem_New(0x70, kFile, 421);
    if (p != NULL)
        p = (__typeof__(p))PSXDialogue_ctor((PSXDialogue *)p, GAME()->base.base.sound->audio, GAME()->soundGroup0, 1);
    self->dialogue = (__typeof__(self->dialogue))p;
    PSXDialogue_LoadLines(self->dialogue, 0x2e, "Training\\");
    self->dialogue->cueCallback = TrainingRaceEvent_OnDialogueCue;
    GameObject_AddChild(&self->base.base, &self->dialogue->base, 2);
    TrainingRaceEvent_LoadDialogue(self);
    self->savedVolume = (GAME()->settings->profiles[0] != NULL) ? PROFILE_VOLUME(GAME()->settings->profiles[0]) : 100;
    GO_CALL(GAME()->sfxGroup, GROUP_SLOT_SET_VOLUME, void (*)(PSXSoundGroup *, s32))(
        GAME()->sfxGroup, 30);
    GO_CALL(self->base.scene->base.soundGroup, GROUP_SLOT_SET_VOLUME,
            void (*)(PSXSoundGroup *, s32))(self->base.scene->base.soundGroup, 30);
    QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 8);
    TrainingRaceEvent_ResetLesson(self);
    GAME()->settings->field_650[0] = 1;
    self->camPitch = ((QuadzillaEvent *)GAME()->event)->controllers[0]->follow->base.pitchOffset;
    self->camYaw = ((QuadzillaEvent *)GAME()->event)->controllers[0]->follow->base.yawOffset;
    QuadzillaSettings_ApplyControls(GAME()->settings, 0, 1);
    if (!(failed))
        return &self->base.base;
    return NULL;
}

/* 0x002250e0 (108 B) MarkerLights::~MarkerLights (the inline's copy) */
void *MarkerLights_dtor(void *self, short flag)
{
    if (self != NULL) {
        *(void ***)((u8 *)self + 0x168) = (void **)MarkerLights_vtable;
        *(void ***)((u8 *)self + 0x10) = MarkerLights_vtable_8;
        PSXRenderableObject_dtor((PSXRenderableObject *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00225150 (176 B) vtable slot 72: the HUD's training mode off; a plain
   exit shows the pending popup first (once), the profile's controls back */
void TrainingRaceEvent_Exit(TrainingRaceEvent *self, s32 how)
{
    void *profile;

    GAME()->settings->field_650[0] = 0;
    if (how != 0) {
        QuadzillaEvent_Exit(&self->base, how);
        return;
    }
    if (self->base.popupPending != 0) {
        if (GO_CALL(self, EVENT_SLOT_SHOW_POPUP, int (*)(TrainingRaceEvent *))(self)) {
            self->base.popupPending = 0;
            return;
        }
        self->base.popupPending = 0;
    }
    profile = GAME()->settings->profiles[0];
    if (profile != NULL)
        QuadzillaSettings_ApplyControls(GAME()->settings, 0, PROFILE_SCHEME(profile));
    QuadzillaEvent_Exit(&self->base, how);   /* how (0 here), as the original */
}

/* 0x00225200 (412 B) vtable slot 23: in a lesson's try, its
   demonstration again (7, once told); the briefing's or the try's talk
   and demonstration skipped (4, after half a second); nothing in the
   intro and the ending. Ignored while a fade runs */
int TrainingRaceEvent_KeyDown(TrainingRaceEvent *self, struct ControlEvent *ev, s32 a2)
{
    if (self->fading != 0)
        return 0;
    switch (self->phase) {
    case TRAIN_PHASE_INTRO:
        return 1;
    case TRAIN_PHASE_ENDING:
        return 1;
        break;
    case TRAIN_PHASE_LESSONS:
        if (ControlBinding_IsMapped(7, 2, (const struct ControlBinding *)ev, 0x80000000)) {
            if (self->lessonState == TRAIN_LESSON_RUN && self->talk == TRAIN_TALK_DONE) {
                self->lesson--;
                self->lessonState = TRAIN_LESSON_PASSED;
                TrainingRaceEvent_NextLesson(self);
            }
        } else if (ControlBinding_IsMapped(4, 2, (const struct ControlBinding *)ev, 0x80000000)) {
            switch (self->lessonState) {
            case TRAIN_LESSON_BRIEF:
            case TRAIN_LESSON_RUN:
                if ((self->talk == TRAIN_TALKING || self->demo == 1) && self->demoTime >= 0.5f) {
                    PSXDialogue_Stop(self->dialogue, 0.0f);
                    self->base.replays[0]->playing = 0;
                    SimpleVCR_Stop(self->base.replays[0]);
                    self->base.replay = 0;
                    self->demo = 2;
                    self->demoTime = 0.0f;
                }
                break;
            }
        }
        break;
    }
    return QuadzillaEvent_KeyDown(&self->base, ev, a2);
}

/* 0x002253a0 (76 B) vtable slot 56: one view, the jumbotron's camera
   first */
void TrainingRaceEvent_SetLayout(TrainingRaceEvent *self, s32 view)
{
    QuadzillaEvent_SetLayout(&self->base, 0);
    GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *,
                                              Camera *))(
        GAME(), (Camera *)self->jumboCamera, (Camera *)self->base.cameras[0], NULL, NULL);
}

/* the view drawn small (the jumbotron's 256 x 192) or full */
#define Training_DrawSmall(cam) \
    do { \
    g_renderer->screenWidth = 0x100; \
    g_renderer->screenHeight = 0xc0; \
    Camera_SetScreen((cam), 1.3333334f, 256, 192); \
    PSXVideoCard_SetDrawFormat(g_videoCard, 0x100, 0xc0, 4); \
    } while (0)

#define Training_DrawFull(self, cam) \
    do { \
    ProjectedScreen_Read((self)->jumbotron); \
    g_renderer->screenWidth = 0x280; \
    g_renderer->screenHeight = 0x1c0; \
    Camera_SetScreen((cam), 1.3333334f, 640, 448); \
    PSXVideoCard_SetDrawFormat(g_videoCard, 0x280, 0x1c0, 4); \
    } while (0)

/* 0x002253f0 (460 B) vtable slot 15: the view being drawn sized - the
   jumbotron's small (then read onto the jumbotron) unless it is the main
   view now */
int TrainingRaceEvent_RenderPre3D(TrainingRaceEvent *self)
{
    if (self->jumboMain) {
        if (((Camera **)GAME()->base.base.cameras)[GAME()->base.base.view] == ((Camera *)self->jumboCamera))
            Training_DrawFull(self, ((Camera *)self->jumboCamera));
        else
            Training_DrawSmall((Camera *)self->base.cameras[0]);
    } else {
        if (((Camera **)GAME()->base.base.cameras)[GAME()->base.base.view] == ((Camera *)self->jumboCamera))
            Training_DrawSmall(((Camera *)self->jumboCamera));
        else
            Training_DrawFull(self, (Camera *)self->base.cameras[0]);
    }
    return GameObject_RenderPre3D(&self->base.base);
}

/* 0x002255c0 (348 B) the jumbotron's camera made the main view (the
   player's on the jumbotron): the cameras' input off, the HUD's modes, the
   engine quiet, the arrows hidden */
void TrainingRaceEvent_ShowJumbotron(TrainingRaceEvent *self)
{
    GameObject *pad;

    if (self->jumboMain == 0) {
        self->jumboMain = 1;
        TrainingRaceEvent_SetCameraInput(self, 1, 1);
        g_renderer->screenWidth = 0x100;
        g_renderer->screenHeight = 0xc0;
        Camera_SetScreen((Camera *)self->base.cameras[0], 1.3333334f, 256, 192);
        SCREEN_SOURCE(self->jumbotron) = (Camera *)self->base.cameras[0];
        g_renderer->screenWidth = 0x280;
        g_renderer->screenHeight = 0x1c0;
        GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *,
                                                  Camera *))(
            GAME(), (Camera *)self->base.cameras[0], (Camera *)self->jumboCamera, NULL, NULL);
        Camera_SetScreen((Camera *)self->jumboCamera, 1.3333334f, 640, 448);
        GO_CALL(self->jumboCamera, CAM_SLOT_LOOK_AT, void (*)(PSXCamera *, const Vec4 *))(
            self->jumboCamera, &self->jumboTarget);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 1);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 4);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 3);
        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.overlays, 8);
        pad = OVERLAYS_PAD(self->base.overlays);
        GO_CALL(pad, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(pad, 0);
        RO_CALL(self->arrows[0], ST_SLOT_DEACTIVATE, void (*)(void *))(self->arrows[0]);
        RO_CALL(self->arrows[1], ST_SLOT_DEACTIVATE, void (*)(void *))(self->arrows[1]);
    }
}

/* 0x00225720 (320 B) back to the player's view (the jumbotron's camera on
   the jumbotron), the arrows shown, the rider holding on again */
void TrainingRaceEvent_HideJumbotron(TrainingRaceEvent *self)
{
    if (self->jumboMain != 0) {
        self->jumboMain = 0;
        TrainingRaceEvent_SetCameraInput(self, 0, 1);
        g_renderer->screenWidth = 0x100;
        g_renderer->screenHeight = 0xc0;
        Camera_SetScreen((Camera *)self->jumboCamera, 1.3333334f, 256, 192);
        SCREEN_SOURCE(self->jumbotron) = (Camera *)self->jumboCamera;
        g_renderer->screenWidth = 0x280;
        g_renderer->screenHeight = 0x1c0;
        GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *,
                                                  Camera *))(
            GAME(), (Camera *)self->jumboCamera, (Camera *)self->base.cameras[0], NULL, NULL);
        Camera_SetScreen((Camera *)self->base.cameras[0], 1.3333334f, 640, 448);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 8);
        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.overlays, 3);
        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.overlays, 1);
        RO_CALL(self->arrows[0], ST_SLOT_ACTIVATE, void (*)(void *))(self->arrows[0]);
        if (self->lesson == 2)
            RO_CALL(self->arrows[1], ST_SLOT_ACTIVATE, void (*)(void *))(self->arrows[1]);
        QuadzillaRider_LetGo(self->quad->rider);
    }
}

/* 0x00225860 (288 B) vtable slot 67: the race status started with the
   racers' rider models and quads off; the player's quad held out of the
   race (bit 1), no start pending */
int TrainingRaceEvent_Start(TrainingRaceEvent *self)
{
    QuadzillaVehicle *quad;
    RecView *rec;

    RaceStatus_Start(self->base.iface.status);
    for (rec = (RecView *)RS_PTR(self->base.iface.status, RS_RECORDS); rec != NULL; rec = rec->next) {
        if (rec->link == NULL || rec->link->link2 == NULL || rec->link->link2->link3 == NULL)
            continue;
        quad = RECV_QUAD(rec);
        RO_CALL(quad->base.base.body->model, ST_SLOT_DEACTIVATE, void (*)(void *))(
            quad->base.base.body->model);
        quad = RECV_QUAD(rec);
        GO_CALL(quad, GO_SLOT_DEACTIVATE, void (*)(QuadzillaVehicle *))(quad);
        quad = RECV_QUAD(rec);
        RO_CALL(RIDER_MODEL(quad->rider), ST_SLOT_DEACTIVATE, void (*)(void *))(
            RIDER_MODEL(quad->rider));
    }
    RaceStatus_Begin(self->base.iface.status);
    REC_FLAGS(self->quad->base.base.driver) |= RECF_02;
    self->base.field_158 = 0;
    self->base.startRequest = 0;
    self->base.netStartSent = 0;
    return 1;
}

/* the lesson's result told, a line said */
#define Training_Fail(self, lines, i) \
    (TrainingRaceEvent_EndLesson((self), 0), Training_Say((self), ContainerList_Int_Get((lines), (i))))

/* a root one or two inlines deeper than its abs (every abs slot before the roots) */
static inline float TR_Sqrt1(float x)
{
    return SQRTF(x);
}

static inline float TR_Sqrt2(float x)
{
    return TR_Sqrt1(x);
}

static inline float TR_Sqrt3(float x)
{
    return TR_Sqrt2(x);
}

static inline float TR_Sqrt4(float x)
{
    return TR_Sqrt3(x);
}

/* the quad's distance from where it left the ground: far enough fails
   the lesson (a jump, not driven off), near counts the takeoff over */
static inline void Training_CheckJump(TrainingRaceEvent *self, int checkGround)
{
    QuadzillaVehicle *quad;
    Vec4 d;

    if (self->grounded != 0) {
        if (self->quad->base.base.arcade->tiresOn == 0) {
            self->grounded = 0;
            self->takeoff = self->quad->pos;
        }
    } else {
        quad = self->quad;
        if (quad->allOnGround != 0) {
            VEC4_SET(&d, quad->pos.x - self->takeoff.x, quad->pos.y - self->takeoff.y,
                     quad->pos.z - self->takeoff.z, 1.0f);
            if (FABSF(TR_Sqrt2(d.x * d.x + d.y * d.y + d.z * d.z)) >= 40.0f) {
                if (self->lessonFlag == 0)
                    Training_Fail(self, &self->special[self->lesson], 0);
            } else {
                self->grounded = 1;
                self->field_228 = 0;
            }
        } else {
            if (checkGround && quad->base.base.body->angles.x <= -0.08726645f)
                self->lessonFlag = 1;
        }
    }
}

/* 0x00225980 (5084 B) vtable slot 12: the training's course - the intro
   (the instructor, then the flyover, the lessons), the lessons (each told
   and shown on the jumbotron, then tried: the lesson's checks, its result
   and the instructor's words; a nag when too long, a wreck's line), the
   ending (the prize unlocked once) and the end menu; then the event's */
int TrainingRaceEvent_Tick(TrainingRaceEvent *self, float dt)
{
    QuadzillaVehicle *quad;
    GameObject *menu;
    GameObject *end;
    s32 i;
    s32 r;
    float speed;

    SoultreeObject_UpdateSearch((SoultreeNode *)self->arrows[0]);
    SoultreeObject_UpdateSearch((SoultreeNode *)self->arrows[1]);
    switch (self->phase) {
    case TRAIN_PHASE_LESSONS:
        /* the lessons: a fade out, or the pad pulled, stops here (the pad's
           menu shown) */
        if (!VideoFXManager_IsFaded(self->base.fx)) {
            PSXInputDevice *pad;

            pad = GAME()->base.base.control->base.devices[0];
            if (!INDEV_CALL(pad, INDEV_SLOT_PRESENT, int (*)(PSXInputDevice *))(pad)) {
                menu = OVERLAYS_FIELD(self->base.overlays, padMenu);
                if (menu == NULL)
                    break;
                if (MENU_UP(menu))
                    break;
                GO_CALL(self, EVENT_SLOT_MENU, void (*)(TrainingRaceEvent *, s32, s32, GameObject *,
                                                        s32))(self, 1, 0, menu, 0);
                break;
            }
        }
        switch (self->lessonState) {
        case TRAIN_LESSON_BRIEF:
            /* the lesson told and shown on the jumbotron */
            self->quad->inputLocked = 1;
            self->demoTime = self->demoTime + dt;
            if (self->base.replay != 0 && self->base.replays[0]->ended) {
                SimpleVCR_Stop(self->base.replays[0]);
                self->base.replay = 0;
                self->demo = 2;
            }
            if (self->talk == TRAIN_TALKING && !BIT_OF(self->dialogue->flags, 0, 1))
                self->talk = TRAIN_TALK_DONE;
            if ((RS_S32(self->base.iface.status, RS_FLAGS) & RSF_RUNNING) && self->demo == 0 &&
                self->talk == TRAIN_TALK_IDLE) {
                TrainingRaceEvent_ShowJumbotron(self);
                if (self->lesson != 5) {
                    char path[0x104];

                    snprintf(path, 0x104, "%slesson%d.vcr", g_trackPath, self->lesson + 1);
                    ResourcePack_Open("VCR_tr", 0, 0, 0, 0, 0, 0);
                    QuadzillaEvent_PlayReplay(&self->base, path, 0);
                    ResourcePack_Close("VCR_tr", 0, 0, 0);
                    self->demo = 1;
                }
                PSXDialogue_Stop(self->dialogue, 0.0f);
                self->demoTime = 0.0f;
                for (i = 0; i < self->briefing[self->lesson].count; i++)
                    PSXDialogue_Play(self->dialogue,
                                     ContainerList_Int_Get(&self->briefing[self->lesson], i), 1, 0);
                self->talk = TRAIN_TALKING;
            }
            if ((RS_S32(self->base.iface.status, RS_FLAGS) & RSF_RUNNING) && self->demo == 2 &&
                self->talk == TRAIN_TALK_DONE) {
                QuadzillaVehicle_Reset(self->quad, &self->quad->startPos, &self->quad->startDir,
                                       &self->quad->startUp, 0);
                REC_FLAGS(RACERS_VEHICLES(self->base.racers)[0]->base.base.driver) &= ~RECF_OUT;
                TrainingRaceEvent_HideJumbotron(self);
                {
                    GameObject *t = OVERLAYS_INFO_TEXT(((QuadzillaEvent *)GAME()->event)->overlays);

                    if (t != NULL)
                        {
                            __typeof__(s_lessonNames[self->lesson]) lessonName = s_lessonNames[self->lesson];

                            QuadzillaInfoText_Show(t, 2.0f, lessonName, 0, 1, -1.0f, -1);
                        }
                }
                self->lessonState = TRAIN_LESSON_RUN;
                self->talk = TRAIN_TALK_IDLE;
                self->base.controllers[0]->follow->base.pitchOffset = self->camPitch;
                self->base.controllers[0]->follow->base.yawOffset = self->camYaw;
                self->quad->steer = 0.0f;
                self->quad->gas = 0.0f;
                GO_CALL(self->quad->engineSound, GO_SLOT_PAUSE, void (*)(GameObject *, s32))(
                    self->quad->engineSound, 0);
            }
            break;
        case TRAIN_LESSON_RUN:
            self->demoTime = self->demoTime + dt;
            if (self->talk == TRAIN_TALK_DONE && !(self->nagTime <= 0.0f)) {
                self->nagTime = self->nagTime - dt;
                if (self->nagTime <= 0.0f) {
                    PSXDialogue_Play(self->dialogue, Training_RandomLine(&self->tooLong), 1, 0);
                    self->talk = TRAIN_TALKING;
                    self->nagTime = 24.0f;
                }
            }
            if (TrainingRaceEvent_AtGoal(self))
                Training_StopMotors();
            if (self->airborne == 0 && self->quad->base.base.arcade->slopeOn != 0)
                self->airborne = 1;
            if (self->talk == TRAIN_TALK_IDLE) {
                PSXDialogue_Stop(self->dialogue, 0.0f);
                self->demoTime = 0.0f;
                for (i = 0; i < self->chase[self->lesson].count; i++)
                    PSXDialogue_Play(self->dialogue, ContainerList_Int_Get(&self->chase[self->lesson], i),
                                     1, 0);
                self->talk = TRAIN_TALKING;
                self->quad->inputBlocked = 1;
            }
            if (self->talk == TRAIN_TALKING && !BIT_OF(self->dialogue->flags, 0, 1)) {
                self->talk = TRAIN_TALK_DONE;
                self->quad->inputBlocked = 0;
                self->quad->inputLocked = 0;
            }
            switch (self->lesson) {
            case 0:
                /* gas and brake: to the start marker, stopped near it */
                if (self->started == 0 && TrainingRaceEvent_AtMarker(self, 3))
                    self->started = 1;
                if (self->quad->groundSpeed <= -0.5f) {
                    self->reverseTime = self->reverseTime + dt;
                    if (self->reverseTime >= 2.0f)
                        Training_Fail(self, &self->special[self->lesson], 0);
                }
                {
                    const Vec4 &v = self->quad->base.base.body->velocity;

                    speed = FABSF(TR_Sqrt3(v.x * v.x + v.y * v.y + v.z * v.z));
                }
                if (speed < 1.0f && self->started != 0 && TrainingRaceEvent_AtMarker(self, 0))
                    TrainingRaceEvent_EndLesson(self, 1);
                break;
            case 1:
                /* reverse: backward into the start marker */
                if (self->quad->groundSpeed >= 0.5f) {
                    self->reverseTime = self->reverseTime + dt;
                    if (self->reverseTime >= 2.0f)
                        Training_Fail(self, &self->special[self->lesson], 0);
                }
                if (TrainingRaceEvent_AtMarker(self, 3))
                    TrainingRaceEvent_EndLesson(self, 1);
                break;
            case 2:
                /* steering: around the first marker and back */
                if (self->started == 0 && TrainingRaceEvent_AtMarker(self, 3))
                    self->started = 1;
                if (self->steps[0] != 0) {
                    if (TrainingRaceEvent_AtMarker(self, 1)) {
                        TrainingRaceEvent_EndLesson(self, 1);
                    }
                } else {
                    if (TrainingRaceEvent_AtMarker(self, 0))
                        self->steps[0] = 1;
                    if (TrainingRaceEvent_AtMarker(self, 1) && self->started != 0)
                        Training_Fail(self, &self->special[self->lesson], 0);
                }
                break;
            case 3:
                /* jump and land: no trick, landed on the wheels */
                if (RIDER_STUNT(self->quad->rider) != 0xff)
                    Training_Fail(self, &self->special[self->lesson], 1);
                if (self->lessonFlag == 0 && self->airborne != 0 && !TrainingRaceEvent_AtMarker(self, 1))
                    Training_CheckJump(self, 1);
                if (TrainingRaceEvent_AtMarker(self, 2) && self->lessonFlag != 0)
                    TrainingRaceEvent_EndLesson(self, 1);
                break;
            case 4:
                /* a stunt landed */
                if (self->started == 0 && TrainingRaceEvent_AtMarker(self, 1))
                    self->started = 1;
                if (!(REC_FLAGS(self->quad->base.base.driver) & 0x20) && TrainingRaceEvent_AtMarker(self, 2) &&
                    self->started != 0) {
                    if (self->stuntLanded != 0)
                        TrainingRaceEvent_EndLesson(self, 1);
                    else
                        Training_Fail(self, &self->special[self->lesson], 0);
                }
                break;
            case 5:
                /* a preloaded jump */
                if (self->started == 0 && TrainingRaceEvent_AtMarker(self, 2))
                    self->started = 1;
                if (self->lessonFlag == 0 && self->airborne != 0 && !TrainingRaceEvent_AtMarker(self, 2)) {
                    Training_CheckJump(self, 0);
                    if (self->quad->base.base.airControl->preload)
                        self->lessonFlag = 1;
                }
                if (TrainingRaceEvent_AtMarker(self, 3) && self->started != 0) {
                    if (self->lessonFlag != 0)
                        TrainingRaceEvent_EndLesson(self, 1);
                    else
                        Training_Fail(self, &self->special[self->lesson], 0);
                }
                break;
            }
            break;
        case TRAIN_LESSON_PASSED:
        case TRAIN_LESSON_FAILED:
            if (self->talk == TRAIN_TALK_IDLE) {
                if (self->lessonState == TRAIN_LESSON_PASSED) {
                    if (self->lesson == 5)
                        PSXDialogue_Play(self->dialogue, self->finalSuccess, 0, 1);
                    else
                        PSXDialogue_Play(self->dialogue, Training_RandomLine(&self->success), 0, 1);
                    self->talk = TRAIN_TALKING;
                } else {
                    self->talk = TRAIN_TALK_DONE;
                }
            }
            if (self->talk == TRAIN_TALKING && !BIT_OF(self->dialogue->flags, 0, 1))
                self->talk = TRAIN_TALK_DONE;
            if (self->talk == TRAIN_TALK_DONE) {
                self->resultWait = self->resultWait - dt;
                if (self->resultWait <= 0.0f && self->quad->wreckState == 0) {
                    self->resultWait = 0.0f;
                    TrainingRaceEvent_NextLesson(self);
                }
            }
            break;
        }
        if (self->jumboMain == 0) {
            Vec4 p;

            Vec4_Default(&p);
            SoultreeObject_GetPositionIn(self->quad->base.base.model, NULL, &p);
            GO_CALL(self->jumboCamera, CAM_SLOT_LOOK_AT, void (*)(PSXCamera *, const Vec4 *))(
                self->jumboCamera, &p);
        }
        r = QuadzillaEvent_Tick(&self->base, dt);
        if (self->lessonState == TRAIN_LESSON_RUN && self->quad->wreckState != 0) {
            TrainingRaceEvent_EndLesson(self, 0);
            if (self->lesson == 4 && self->stuntCrashed != 0)
                Training_Say(self, ContainerList_Int_Get(&self->special[self->lesson], 1));
            else if (self->lesson == 5 && self->lessonFlag != 0)
                Training_Say(self, ContainerList_Int_Get(&self->special[self->lesson], 1));
            else
                Training_Say(self, Training_RandomLine(&self->wreck));
        }
        break;
    case TRAIN_PHASE_INTRO:
        self->quad->inputLocked = 1;
        if (self->talk == TRAIN_TALKING && !(BIT_OF(self->dialogue->flags, 0, 1))) {
            self->talk = TRAIN_TALK_DONE;
        } else {
            if (self->talk == TRAIN_TALK_IDLE) {
                PSXDialogue_Play(self->dialogue, self->introLine, 1, 0);
                QuadzillaCameraPreRace_PlaySegment(self->base.controllers[0]->preRace, 0, NULL);
                self->base.controllers[0]->preRace->base.loop = 0;
                self->flyoverDone = 0;
                if (GAME()->settings->profiles[0] != NULL &&
                    !PROFILE_TRAINED(GAME()->settings->profiles[0]))
                    PSXDialogue_Play(self->dialogue, self->introPrizeLine, 1, 0);
                self->talk = TRAIN_TALKING;
                TrainingRaceEvent_SetCameraInput(self, 1, 0);
                QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 1);
                QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 8);
            }
        }
        if (self->talk == TRAIN_TALK_DONE && self->flyoverDone != 0) {
            self->lessonState = TRAIN_LESSON_BRIEF;
            self->talk = TRAIN_TALK_IDLE;
            self->phase = TRAIN_PHASE_LESSONS;
            TrainingRaceEvent_SetCameraInput(self, 0, 0);
            QuadzillaCameraController_ResetView(self->base.controllers[0]);
            self->base.startRequest = 1;
        }
        Training_StopMotors();
        r = QuadzillaEvent_Tick(&self->base, dt);
        break;
    case TRAIN_PHASE_ENDING:
        self->quad->inputLocked = 1;
        if (self->talk == TRAIN_TALKING && !BIT_OF(self->dialogue->flags, 0, 1))
            self->talk = TRAIN_TALK_DONE;
        if (self->talk == TRAIN_TALK_IDLE) {
            QuadzillaCameraController_SetMode(self->base.controllers[0], QCC_MODE_PRERACE, -1, 0,
                                              0, 1);
            if (GAME()->settings->profiles[0] != NULL &&
                !PROFILE_TRAINED(GAME()->settings->profiles[0])) {
                PSXDialogue_Play(self->dialogue, self->firstEnding, 1, 0);
                QuadzillaCameraPreRace_PlaySegment(self->base.controllers[0]->preRace, 2, NULL);
                self->base.controllers[0]->preRace->base.loop = 0;
                self->flyoverDone = 0;
                self->prize = 1;
            } else {
                PSXDialogue_Play(self->dialogue, self->restEnding, 1, 0);
                QuadzillaCameraPreRace_PlaySegment(self->base.controllers[0]->preRace, 3, NULL);
                self->base.controllers[0]->preRace->base.loop = 0;
                self->flyoverDone = 0;
            }
            QuadzillaSettings_UnlockExtras(GAME()->settings);
            GAME()->settings->field_558 = 1;
            self->talk = TRAIN_TALKING;
            TrainingRaceEvent_SetCameraInput(self, 1, 0);
            QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 1);
            QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.overlays, 8);
        }
        if (self->talk == TRAIN_TALK_DONE) {
            self->lessonState = TRAIN_LESSON_BRIEF;
            self->talk = TRAIN_TALK_IDLE;
            TrainingRaceEvent_SetCameraInput(self, 0, 0);
            if (self->base.overlays != NULL && (end = OVERLAYS_END(self->base.overlays)) != NULL) {
                GO_CALL(end, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(end, 0, -1);
                self->phase = TRAIN_PHASE_DONE;
            } else {
                GO_CALL(self, EVENT_SLOT_EXIT, void (*)(TrainingRaceEvent *, s32))(self, 0);
            }
        }
        Training_StopMotors();
        r = QuadzillaEvent_Tick(&self->base, dt);
        break;
    case TRAIN_PHASE_DONE:
        self->quad->inputLocked = 1;
        break;
    }
    return r;
}

/* 0x00226d60 (460 B) vtable slot 68: back to the first lesson's start,
   the intro again */
int TrainingRaceEvent_Restart(TrainingRaceEvent *self)
{
    QuadzillaVehicle *quad;
    int ok;

    PSXDialogue_Stop(self->dialogue, 0.0f);
    self->base.replays[0]->playing = 0;
    self->lesson = 0;
    Training_PlaceQuad(self);
    quad = self->quad;
    QuadzillaVehicle_Reset(quad, &quad->startPos, &quad->startDir, &quad->startUp, 0);
    self->lessonState = TRAIN_LESSON_BRIEF;
    self->demo = 0;
    self->talk = TRAIN_TALK_IDLE;
    self->phase = TRAIN_PHASE_INTRO;
    TrainingRaceEvent_ResetLesson(self);
    QuadzillaInfoText_Hide(OVERLAYS_INFO_TEXT(self->base.overlays), 0);
    ok = QuadzillaEvent_Restart(&self->base);
    TrainingRaceEvent_HideJumbotron(self);
    QuadzillaCameraController_SetMode(self->base.controllers[0], QCC_MODE_PRERACE, -1, 0, 0, 1);
    self->quad->steer = 0.0f;
    self->quad->gas = 0.0f;
    return ok;
}

/* 0x00226f30 (520 B) after a result: a passed lesson's next (the ending
   after the sixth), a failed one tried again; under a fade the quad back
   at the start, the rider holding on */
void TrainingRaceEvent_NextLesson(TrainingRaceEvent *self)
{
    QuadzillaVehicle *quad;

    if (!(self->phase != TRAIN_PHASE_LESSONS)) {
        if (self->lessonState == TRAIN_LESSON_PASSED) {
            self->lesson++;
            if (self->lesson == 6) {
                self->phase = TRAIN_PHASE_ENDING;
                self->talk = TRAIN_TALK_IDLE;
                return;
            }
            Training_PlaceQuad(self);
            self->lessonState = TRAIN_LESSON_BRIEF;
            self->demo = 0;
            self->talk = TRAIN_TALK_IDLE;
        } else if (self->lessonState == TRAIN_LESSON_FAILED) {
            self->lessonState = TRAIN_LESSON_RUN;
        } else {
            return;
        }
        TrainingRaceEvent_ResetLesson(self);
        if (self->base.fx != NULL) {
            self->fading = 1;
            VideoFXManager_FadeOut(self->base.fx, 250, 0);
        }
        self->quad->steer = 0.0f;
        self->quad->gas = 0.0f;
        self->quad->brake = 0.0f;
        QuadzillaRider_LetGo(self->quad->rider);
        quad = self->quad;
        QuadzillaVehicle_Reset(quad, &quad->startPos, &quad->startDir, &quad->startUp, 0);
        if (self->lessonState == TRAIN_LESSON_BRIEF)
            TrainingRaceEvent_ShowJumbotron(self);
        if (self->base.fx != NULL) {
            VideoFXManager_FadeIn(self->base.fx, 250, 1);
            self->fading = 0;
        }
    }
}

/* 0x00227140 (268 B) the quad (its tires on the ground) at marker m */
int TrainingRaceEvent_AtMarker(TrainingRaceEvent *self, s32 m)
{
    Vec4 d;

    if (self->quad->base.base.arcade->tiresOn == 0)
        return 0;
    d = Vec4Diff(self->quad->pos, Vec4Make(s_markers[m][0], s_markers[m][1], s_markers[m][2], 1.0f));
    if (FABSF_SQRTF(d.x * d.x + d.y * d.y + d.z * d.z) <= s_markers[m][3])
        return 1;
    return 0;
}

/* 0x00227250 (328 B) the quad at the lesson's goal marker */
int TrainingRaceEvent_AtGoal(TrainingRaceEvent *self)
{
    s32 m;
    Vec4 d;

    switch (self->lesson) {
    case 0:
        m = 3;
        break;
    case 1:
        m = 0;
        break;
    case 2:
        m = 3;
        break;
    case 3:
        m = 1;
        break;
    case 4:
        m = 1;
        break;
    case 5:
        m = 2;
        break;
    }
    d = Vec4Diff(self->quad->pos, Vec4Make(s_markers[m][0], s_markers[m][1], s_markers[m][2], 1.0f));
    if (FABSF_SQRTF(d.x * d.x + d.y * d.y + d.z * d.z) <= s_markers[m][3])
        return 1;
    return 0;
}

/* 0x002273a0 (212 B) the lesson passed or failed (shown), a second
   before the next; no input */
void TrainingRaceEvent_EndLesson(TrainingRaceEvent *self, int passed)
{
    GameObject *text;
    float t = 2.0f;

    if (passed != 0) {
        self->lessonState = TRAIN_LESSON_PASSED;
        if ((text = OVERLAYS_INFO_TEXT(((QuadzillaEvent *)GAME()->event)->overlays)) != NULL)
            QuadzillaInfoText_Show(text, t, "Lesson Success", 0, 1, -1.0f, -1);
        self->talk = TRAIN_TALK_IDLE;
    } else {
        self->lessonState = TRAIN_LESSON_FAILED;
        if (!((text = OVERLAYS_INFO_TEXT(((QuadzillaEvent *)GAME()->event)->overlays)) == NULL))
            QuadzillaInfoText_Show(text, t, "Lesson Failed", 0, 1, -1.0f, -1);
        self->talk = TRAIN_TALK_IDLE;
    }
    self->resultWait = 1.0f;
    self->quad->inputBlocked = 1;
}

/* 0x00227480 (152 B) the views' cameras' input off or on (their mode
   reset when asked) */
void TrainingRaceEvent_SetCameraInput(TrainingRaceEvent *self, s32 disabled, s32 reset)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (self->base.controllers[i] != NULL) {
            self->base.controllers[i]->disabled = disabled;
            if (reset)
                QuadzillaCameraController_SetMode(self->base.controllers[i], 0, 0, 0, 0, 1);
        }
    }
}

/* 0x00227520 (32 B) interface slot 12: a stunt landed or crashed (the
   stunt lesson's) */
int TrainingRaceEvent_OnStuntsEnd(TrainingRaceEvent *self, float multiplier, void *rec, s32 landed)
{
    if (!(landed == 0))
        self->stuntLanded = 1;
    else
        self->stuntCrashed = 1;
    return QuadzillaEvent_OnStuntsEnd(&self->base, rec, landed, multiplier);
}

/* 0x00227540 (88 B) the marker a lesson's arrow points at */
s32 TrainingRaceEvent_ArrowMarker(TrainingRaceEvent *self, u32 lesson)
{
    s32 m;

    switch (lesson) {
    case 0:
        m = 0;
        break;
    case 1:
        m = 3;
        break;
    case 2:
        m = 1;
        break;
    case 3:
        m = 2;
        break;
    case 4:
        m = 2;
        break;
    case 5:
        m = 3;
        break;
    }
    return m;
}

/* 0x002275a0 (1336 B) "audio\Training\dialogue.aud"'s "Training Dialogue":
   a lesson's lines ("Lesson<n>": "Jumbo<k>" told with the demonstration,
   "Chase<k>" before its try, "Special<k>" its failures), the intro's and
   ending's, the successes, the nags, the wrecks (all from 1 in the file);
   the "Markers" cues (line, time) */
void TrainingRaceEvent_LoadDialogue(TrainingRaceEvent *self)
{
    ParameterBlock pb;
    char key[0x110];
    char lesson[0x110];
    float cue[4];
    s32 lessons;
    s32 count;
    s32 line;
    s32 marker;
    s32 i;
    s32 k;

    ParameterBlock_ctor(&pb);
    ParameterBlock_Open(&pb, "audio\\Training\\dialogue.aud", 0);
    ParameterBlock_SelectSection(&pb, "Training Dialogue");
    ParameterBlock_GetInt(&pb, "NumLessons", 0, &lessons);
    for (i = 0; i < lessons; i++) {
        snprintf(lesson, 0x104, "Lesson%d", i + 1);
        ParameterBlock_SelectSection(&pb, lesson);
        ParameterBlock_GetInt(&pb, "NumJumbo", 0, &count);
        for (k = 0; k < count; k++) {
            snprintf(key, 0x104, "Jumbo%d", k + 1);
            ParameterBlock_GetInt(&pb, key, 0, &line);
            ContainerList_Int_Add(&self->briefing[i], line - 1);
        }
        ParameterBlock_GetInt(&pb, "NumChase", 0, &count);
        for (k = 0; k < count; k++) {
            snprintf(key, 0x104, "Chase%d", k + 1);
            ParameterBlock_GetInt(&pb, key, 0, &line);
            ContainerList_Int_Add(&self->chase[i], line - 1);
        }
        ParameterBlock_GetInt(&pb, "NumSpecial", 0, &count);
        for (k = 0; k < count; k++) {
            snprintf(key, 0x104, "Special%d", k + 1);
            ParameterBlock_GetInt(&pb, key, 0, &line);
            ContainerList_Int_Add(&self->special[i], line - 1);
        }
    }
    ParameterBlock_SelectSection(&pb, "Introduction");
    ParameterBlock_GetInt(&pb, "Intro", 0, &self->introLine);
    self->introLine--;
    ParameterBlock_GetInt(&pb, "IntroPrize", 0, &self->introPrizeLine);
    self->introPrizeLine--;
    ParameterBlock_SelectSection(&pb, "Ending");
    ParameterBlock_GetInt(&pb, "FirstEnding", 0, &self->firstEnding);
    self->firstEnding--;
    ParameterBlock_GetInt(&pb, "RestEnding", 0, &self->restEnding);
    self->restEnding--;
    ParameterBlock_SelectSection(&pb, "Success");
    ParameterBlock_GetInt(&pb, "NumSuccess", 0, &count);
    for (i = 0; i < count; i++) {
        snprintf(key, 0x104, "Success%d", i + 1);
        ParameterBlock_GetInt(&pb, key, 0, &line);
        ContainerList_Int_Add(&self->success, line - 1);
    }
    ParameterBlock_GetInt(&pb, "FinalSuccess", 0, &self->finalSuccess);
    self->finalSuccess--;
    ParameterBlock_SelectSection(&pb, "TooLong");
    ParameterBlock_GetInt(&pb, "NumTooLong", 0, &count);
    for (i = 0; i < count; i++) {
        snprintf(key, 0x104, "TooLong%d", i + 1);
        ParameterBlock_GetInt(&pb, key, 0, &line);
        ContainerList_Int_Add(&self->tooLong, line - 1);
    }
    ParameterBlock_SelectSection(&pb, "Wreck");
    ParameterBlock_GetInt(&pb, "NumWreck", 0, &count);
    for (i = 0; i < count; i++) {
        snprintf(key, 0x104, "Wreck%d", i + 1);
        ParameterBlock_GetInt(&pb, key, 0, &line);
        ContainerList_Int_Add(&self->wreck, line - 1);
    }
    ParameterBlock_SelectSection(&pb, "Markers");
    ParameterBlock_GetInt(&pb, "NumMarkers", 0, &count);
    for (i = 0; i < count; i++) {
        snprintf(key, 0x104, "Marker%d", i + 1);
        ParameterBlock_GetFloats(&pb, key, cue, 2);
        FTOI_STORE_S(marker, cue[0]);
        marker--;
        PSXDialogue_AddCue(self->dialogue, marker, cue[1]);
        PSXDialogue_SortCues(self->dialogue, marker);
    }
    ParameterBlock_dtor(&pb, -1);
}

/* 0x00227ae0 (8 B) interface slot 24 */
int TrainingRaceEvent_OnAirTime(TrainingRaceEvent *self, struct RaceStatus *status, void *rec)
{
    return 0;
}

/* 0x00227af0 (144 B) vtable slot 75: the card's menu chained when the
   profile autosaves and the prize was won */
int TrainingRaceEvent_ShowPopup(TrainingRaceEvent *self)
{
    void *profile = GAME()->settings->profiles[0];
    GameObject *m;

    if (profile != NULL && PROFILE_AUTOSAVE(profile) && self->base.overlays != NULL &&
        (m = OVERLAYS_CARD(self->base.overlays)) != NULL && self->prize != 0) {
        if (!(self->base.popup == NULL))
        Menu_Append((Menu *)m, (Menu *)self->base.popup);
    else
        self->base.popup = m;
    }
    return QuadzillaEvent_ShowPopup(&self->base);
}

/* 0x00227b80 (8 B) interface slot 24 */
int TrainingRaceEvent_OnAirTimeThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                     void *rec)
{
    return TrainingRaceEvent_OnAirTime((TrainingRaceEvent *)((u8 *)iface - 0x30), status, rec);
}

/* 0x00227b90 (8 B) interface slot 12 */
int TrainingRaceEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                       void *rec, s32 landed)
{
    return TrainingRaceEvent_OnStuntsEnd((TrainingRaceEvent *)((u8 *)iface - 0x30), multiplier,
                                         rec, landed);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0042d5f0 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042d608 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042d620 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042d630 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0042d650 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0042d670 */
static const void *TrainingRaceEvent_typeinfo_bases[] = {    /* 0x0042d680 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *TrainingRaceEvent_typeinfo[2] = { "TrainingRaceEvent", TrainingRaceEvent_typeinfo_bases };   /* 0x0042d6a8 */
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
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnCountdownThunk(struct RaceStatusEventInterface *, float, float, float);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceOverThunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *TrainingRaceEvent_vtable[] = {          /* 0x00457e30 */
    (void *)TrainingRaceEvent_typeinfo, 0, (void *)TrainingRaceEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TrainingRaceEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)TrainingRaceEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)TrainingRaceEvent_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)TrainingRaceEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *TrainingRaceEvent_vtable_30[] = {       /* 0x00457ea4 */
    (void *)TrainingRaceEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaEvent_OnFinishThunk, (void *)QuadzillaEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)TrainingRaceEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)TrainingRaceEvent_OnAirTimeThunk, (void *)QuadzillaEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)TrainingRaceEvent_SetLayout, (void *)QuadzillaEvent_LoadScene,
    (void *)QuadzillaEvent_ReadTrackInfo, (void *)QuadzillaEvent_ReadEventInfo,
    (void *)QuadzillaEvent_LoadRacers, (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)TrainingRaceEvent_Start,
    (void *)TrainingRaceEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)TrainingRaceEvent_Exit, (void *)QuadzillaEvent_ArenaCenter,
    (void *)QuadzillaEvent_CloseMenus, (void *)TrainingRaceEvent_ShowPopup, (void *)QuadzillaEvent_Quit,
    (void *)QuadzillaEvent_Finish, (void *)QuadzillaEvent_End, (void *)QuadzillaEvent_Slot79,
    (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81, (void *)QuadzillaEvent_Scored,
    (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer, (void *)QuadzillaEvent_Iface2,
    (void *)QuadzillaEvent_OnFinish, (void *)QuadzillaEvent_OnRaceOver, (void *)QuadzillaEvent_Iface6,
    (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8, (void *)QuadzillaEvent_OnTrigger,
    (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10, (void *)QuadzillaEvent_Iface11,
    (void *)TrainingRaceEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13, (void *)QuadzillaEvent_OnStunt,
    (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart, (void *)QuadzillaEvent_OnGhostStop,
    (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu, (void *)QuadzillaEvent_OnOutOfTime,
    (void *)QuadzillaEvent_OnCountdown, (void *)TrainingRaceEvent_OnAirTime, (void *)QuadzillaEvent_OnAirTime,
};

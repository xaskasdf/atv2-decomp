/* QuadzillaSettings.cpp - curated reconstruction of TU
 * "QuadzillaSettings.cpp" (0x21add0-0x22014f, asserts at 0x42c150):
 * QuadzillaSettings (see curated/quadzilla_settings.h), the game's
 * settings: the quick-start options read at construction; the profile's
 * memory card calls; the event codes and the tracks' names and paths;
 * the track catalog ("ui\frontend\Tracks.dat"); the racers' count, their
 * riders' textures ("RiderTex.txt") and the computer's riders
 * ("AIRiders.pb"); the network game's peers; the results page. ScreenRain.cpp
 * is before it; QuadzillaEventHillKing.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_settings.h"
#include "curated/vtables.h"
#include "curated/hall_of_fame.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_ui_info.h"  /* QuadInfo, RideInfo */
#include "curated/jukebox.h"          /* Jukebox_EnableSong, Jukebox_DisableSong */
#include "curated/quadzilla_game.h"     /* QuadzillaGame (the quick-start options) */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_control.h"        /* PSXControl_PortState */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_materialTable */
#include "curated/text_overlay.h"       /* ScreenText */
#include "curated/quadzilla_memory_card.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7650 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7660 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7670 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7680 (not used) */

/* QuadzillaMemoryCard.cpp's, QuadzillaUIProfile.cpp's, HallOfFame's (not
   yet curated) */
extern struct QuadzillaCheats *QuadzillaCheats_ctor(struct QuadzillaCheats *self); /* 0x0033e880 */

extern "C" int   atoi(const char *s);                                               /* 0x00369570 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                     /* 0x0036fd20 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern char  g_uiDir[];                 /* 0x00407680 "ui\frontend\" */
extern char  g_trackPath[];                     /* 0x00406360 "tracks\<track>\" */
extern s32   g_aiStunts;                       /* 0x004a7690 "aistunt": the computer's stunts */
extern s32   g_dat_004a97c0;                    /* 0x004a97c0 the packs kept (never set) */

static const char kFile[] = "QuadzillaSettings.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_aiStunts;                                     /* 0x004a7690 */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)

/* the profile's emptiness noted (its card's contents changed) */

/* s's first c (NULL: none), the char read into a local (inlined) */
static inline char *Settings_StrChr(char *s, char c)
{
    char k;

    while ((k = *s) != '\0' && k != c)
        s++;
    return (k == c) ? s : NULL;
}

/* 0x0021add0 (4704 B) the defaults, then the quick-start options:
   startTrack the track; startEvent the event kind ("king", "hock", "tag",
   "thunt", "send", "lend", "sx", "train", "nat", "st", "free"; else an
   objective: "cher", "stunt", "combo"); startRacers "<players>[q<quad>]
   [r<rider>]"; startMode the mode ("duel", "prac...", "single", "ghost";
   "edit" the editor, "aistunt" the computer's stunts); startExtra the
   difficulty ("Hard", "Easy", "norm...") */
QuadzillaSettings *QuadzillaSettings_ctor(QuadzillaSettings *volatile self)
{
    const char *s;
    const char *s2;
    s32 quad;
    s32 male;
    s32 type;
    s32 t;
    s32 i;
    s32 k;

    PSXMemoryCard_ctor(&self->card);
    quad = 0x17;
    male = 1;
    strcpy(self->track, "env01");
    self->eventType = EVENT_NATIONAL;
    self->mode = 1;
    self->objective = -1;
    self->difficulty = 1;
    self->editing = 0;
    self->players = 1;
    self->field_1870 = 0;
    self->category = 0;
    self->profiles[0] = NULL;
    self->padUsed[0] = 0;
    self->profiles[1] = NULL;
    self->padUsed[1] = 0;
    self->profiles[2] = NULL;
    self->padUsed[2] = 0;
    self->profiles[3] = NULL;
    self->padUsed[3] = 0;
    self->padUsed[0] = 1;
    self->memoryCard = NULL;
    self->field_55c = 0;
    self->hallOfFame = NULL;
    if (GAME()->startTrack[0] != '\0')
        strcpy(self->track, GAME()->startTrack);
    if (GAME()->startEvent[0] != '\0') {
        type = (strncasecmp(GAME()->startEvent, "king", 4) == 0) ? EVENT_KING_OF_THE_HILL : (strncasecmp(GAME()->startEvent, "hock", 4) == 0) ? EVENT_HOCKEY : (strncasecmp(GAME()->startEvent, "tag", 3) == 0) ? EVENT_TAG : (strncasecmp(GAME()->startEvent, "thunt", 5) == 0) ? EVENT_TREASURE_HUNT : (strncasecmp(GAME()->startEvent, "send", 4) == 0) ? EVENT_SHORT_ENDURO : (strncasecmp(GAME()->startEvent, "lend", 4) == 0) ? EVENT_LONG_ENDURO : (strncasecmp(GAME()->startEvent, "sx", 2) == 0) ? EVENT_SUPERCROSS : (strncasecmp(GAME()->startEvent, "train", 5) == 0) ? EVENT_TRAINING : (strncasecmp(GAME()->startEvent, "nat", 3) == 0) ? EVENT_NATIONAL : (strncasecmp(GAME()->startEvent, "st", 2) == 0) ? EVENT_STADIUM : (strncasecmp(GAME()->startEvent, "free", 2) == 0) ? EVENT_FREE_RIDE : EVENT_OBJECTIVE;
        self->eventType = type;
        if (self->eventType == EVENT_OBJECTIVE) {
            t = (strncasecmp(GAME()->startEvent, "cher", 4) == 0) ? 0 : (strncasecmp(GAME()->startEvent, "stunt", 5) == 0) ? 1 : (strncasecmp(GAME()->startEvent, "combo", 5) == 0) ? 2 : -1;
            self->objective = t;
        }
    }
    if (GAME()->startRacers[0] != '\0') {
        self->players = atoi(GAME()->startRacers);
        {
            QuadzillaSettings *s_;

            for (i = 0; i < (s_ = self)->players; i++)
                s_->padUsed[i] = 1;
        }
        s = GAME()->startRacers;
        while (*s && *s != 'q')
            s++;
        s = (*s == 'q') ? s : NULL;
        if (s != NULL)
            quad = atoi(s + 1);
        s2 = GAME()->startRacers;
        while (*s2 && *s2 != 'r')
            s2++;
        s2 = (*s2 == 'r') ? s2 : NULL;
        if (s2 != NULL)
            male = atoi(s2 + 1);
    }
    if (GAME()->startMode[0] != '\0') {
        t = (stricmp(GAME()->startMode, "duel") == 0) ? 5 : (strncasecmp(GAME()->startMode, "prac", 4) == 0) ? 1 : (stricmp(GAME()->startMode, "single") == 0) ? 0 : (stricmp(GAME()->startMode, "ghost") == 0) ? 2 : 1;
        self->mode = t;
        if (stricmp(GAME()->startMode, "edit") == 0)
            self->editing = 1;
        if (stricmp(GAME()->startMode, "aistunt") == 0)
            g_aiStunts = 1;
    }
    if (GAME()->startExtra[0] != '\0') {
        t = (stricmp(GAME()->startExtra, "Hard") == 0) ? 3 : (stricmp(GAME()->startExtra, "Easy") == 0) ? 1 : (strncasecmp(GAME()->startExtra, "norm", 4) == 0) ? 2 : -1;
        self->difficulty = t;
    }

    self->laps = 2;
    self->timeLimit = 120.0f;
    self->field_36c = 1;
    self->field_18 = 0;
    self->results[0] = NULL;
    self->results[1] = NULL;
    self->field_1c = -1;
    self->field_24 = 0;
    self->field_28 = 0;
    self->field_20 = 0;
    self->field_2c = 0;
    self->profileSlot = 1;
    self->field_558 = 0;
    self->field_1a14 = 1;
    self->keepResults = 0;
    self->field_36e = 0;
    self->cheats = NULL;
    self->profileChanged = 0;
    for (k = 0; k < 7; k++) {
        self->maleDefault[k] = -1;
        self->femaleDefault[k] = -1;
    }
    self->field_49c = 0x18;
    self->field_4a0 = 0x17;
    self->speedScale = 0.68182f;
    self->field_1a15 = 0xff;
    for (i = 0; i < 5; i++) {
        self->aiRiders[i] = -1;
        for (k = 0; k < 7; k++)
            {
                QuadzillaSettings *s_ = self;

                s_->riderMaterials[i][k] = s_->femaleDefault[k];
            }
        self->quads[i] = quad;
        self->racerNumbers[i] = i + 1;
        self->field_6bc[i] = 0;
        self->tweakTires[i] = 0.0f;
        self->tweakEngine[i] = 0.0f;
        self->tweakSuspension[i] = 0.0f;
        for (k = 0; k < 26; k++) {
            self->stats[0][k][i] = 0;
            self->stats[1][k][i] = 0;
            self->stats[2][k][i] = 0;
        }
        snprintf(self->playerNames[i], 9, "PLAYER%d", i + 1);
    }
    self->aiCount = 0;
    self->vegetation = 1;
    self->field_67a = 1;
    self->wheeliePoints = 0;
    self->stopCam = 0;
    self->allOutAI = 0;
    self->aggressiveAI = 0;
    self->wrecks = 1;
    self->widescreen = 0;
    for (i = 0; i < 4; i++) {
        self->controlScheme[i] = 1;
        QuadzillaSettings_ApplyControls(self, i, 1);
        self->cameraModes[i] = 0;
        self->cameraPresets[i] = 0;
        self->field_650[i] = 0;
        self->vibration[i] = 1;
        {
            QuadzillaSettings *s_ = self;

            s_->teams[i] = (i < s_->players) ? i % 2 : -1;
        }
    }
    self->field_679 = 1;
    self->results[2] = NULL;
    self->wpCount = 0;
    strcpy(self->field_30, "");
    strcpy(self->field_39, "");
    for (i = 0; i < 16; i++) {
        switch (i) {
        case CATEGORY_AM_ENDURO:
            strcpy(self->categories[i].name, "Amateur Enduro");
            break;
        case CATEGORY_PRO_ENDURO:
            strcpy(self->categories[i].name, "Pro Enduro");
            break;
        case CATEGORY_PRO_FREESTYLE:
            strcpy(self->categories[i].name, "Pro Freestyle");
            break;
        case CATEGORY_AM_FREESTYLE:
            strcpy(self->categories[i].name, "Amateur Freestyle");
            break;
        case CATEGORY_PRO_NATIONALS:
            strcpy(self->categories[i].name, "Pro Nationals");
            break;
        case CATEGORY_AM_NATIONALS:
            strcpy(self->categories[i].name, "Amateur Nationals");
            break;
        case CATEGORY_AM_SUPERCROSS:
            strcpy(self->categories[i].name, "Amateur Supercross");
            break;
        case CATEGORY_PRO_SUPERCROSS:
            strcpy(self->categories[i].name, "Pro Supercross");
            break;
        case CATEGORY_TRAINING:
            strcpy(self->categories[i].name, "Training");
            break;
        case CATEGORY_KING_OF_THE_HILL:
            strcpy(self->categories[i].name, "King of the Hills");
            break;
        case CATEGORY_TAG:
            strcpy(self->categories[i].name, "Tag");
            break;
        case CATEGORY_HOCKEY:
            strcpy(self->categories[i].name, "Hockey");
            break;
        case CATEGORY_TREASURE_HUNT:
            strcpy(self->categories[i].name, "Treasure Hunt");
            break;
        case CATEGORY_SHORT_TRACKS:
            strcpy(self->categories[i].name, "Short Tracks");
            break;
        case CATEGORY_USER_ENDURO:
            strcpy(self->categories[i].name, "User Created Enduro");
            break;
        case CATEGORY_WAYPOINT_EDITOR:
            strcpy(self->categories[i].name, "Waypoint Editor");
            break;
        }
    }
    for (i = 0; i < 16; i++) {
        self->categories[i].field_4c = 500;
        switch (i) {
        case CATEGORY_KING_OF_THE_HILL:
        case CATEGORY_TREASURE_HUNT:
            self->categories[i].enabled = 0;
            break;
        default:
            self->categories[i].enabled = 1;
            break;
        }
    }
    for (i = 0; i < 7; i++) {
        switch (i) {
        case 1:
            strcpy(self->modeNames[i], "Practice");
            break;
        case 0:
            strcpy(self->modeNames[i], "Single Race");
            break;
        case 3:
            strcpy(self->modeNames[i], "Objectives");
            break;
        case 4:
            strcpy(self->modeNames[i], "Classic");
            break;
        case 2:
            strcpy(self->modeNames[i], "Lap Attack");
            break;
        case 5:
            strcpy(self->modeNames[i], "Duel");
            break;
        case 6:
            strcpy(self->modeNames[i], "Freeride");
            break;
        }
    }
    for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            strcpy(self->difficultyNames[i], "None");
            break;
        case 1:
            strcpy(self->difficultyNames[i], "Normal");
            break;
        case 2:
            strcpy(self->difficultyNames[i], "Expert");
            break;
        }
    }
    t = 0;
    for (i = 0; i < 5; i++) {
        for (k = 0; k < 7; k++)
            self->riderTextures[i][k] = t;
        t = (t + 1 < 4) ? t + 1 : 4;
        self->male[i] = 1;
    }
    QuadzillaSettings_ResetNetwork(self);
    self->netHost = 0;
    self->field_1934 = 0;
    self->pageCount = 0;
    self->pagesPopped = 0;
    self->backPending = 0;
    self->field_1a08 = 0;
    self->field_1a0c[0] = 0xff;
    self->field_1a0c[2] = 0xff;
    self->field_1a0c[3] = 0xff;
    self->field_1a0c[4] = 0xff;
    self->field_1a0c[5] = 0xff;
    self->field_1a0c[6] = 0xff;
    self->field_1a0c[7] = 0xff;
    self->uiMode = -1;
    self->uiCategory = -1;
    self->trackIndex = -1;
    self->champClass = 0;
    for (i = 0; i < 4; i++)
        self->uiState[i] = -1;
    for (i = 0; i < 4; i++) {
        self->padMale[i] = 1;
        self->padQuad[i] = -1;
        for (k = 0; k < 7; k++)
            self->padRiderTextures[i][k] = -1;
    }
    self->padMale[0] = male;
    return self;
}

/* 0x0021c040 (164 B) the track catalog read; the hall of fame, the memory
   card's and the cheats made */
void QuadzillaSettings_Init(QuadzillaSettings *self)
{
    void *p;

    QuadzillaSettings_LoadTracks(self);
    p = Mem_New(0x1d4, kFile, 463);
    if (p != NULL)
        p = (__typeof__(p))HallOfFame_ctor((HallOfFame *)p);
    self->hallOfFame = (HallOfFame *)p;
    p = Mem_New(0xf44, kFile, 472);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaMemoryCard_ctor((QuadzillaMemoryCard *)p);
    self->memoryCard = (QuadzillaMemoryCard *)p;
    p = Mem_New(1, kFile, 478);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaCheats_ctor((struct QuadzillaCheats *)p);
    self->cheats = (__typeof__(self->cheats))p;
}

/* 0x0021c0f0 (32 B) the saves' version */
s32 QuadzillaSettings_SaveVersion(QuadzillaSettings *self)
{
    float kb = 1312772 / 1024.0f;

    return (s32)kb;
}

/* 0x0021c110 (36 B) port's card's slot */
s32 QuadzillaSettings_CardSlot(QuadzillaSettings *self, s32 port)
{
    s32 slot;

    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    return slot;
}

/* before a save to port's card: with ATV Offroad Fury's save on it, the
   profile marked empty or not */
static inline void QuadzillaSettings_NoteProfile(QuadzillaSettings *self, s32 port)
{
    if (QuadzillaMemoryCard_HasOldSave(self->memoryCard, port))
        self->profiles[0]->oldSave = QuadzillaUIProfile_HasBonusQuad(self->profiles[0]) ? 0 : 1;
}

/* after a load from port's card (ATV Offroad Fury's save on it) */
static inline void QuadzillaSettings_NoteLoaded(QuadzillaSettings *self, s32 port)
{
    if (QuadzillaMemoryCard_HasOldSave(self->memoryCard, port))
        self->profileChanged = 1;
}

/* the memory card's calls on port's card (9 without the memory card) */

/* 0x0021c140 (184 B) */
s32 QuadzillaSettings_CardSaveGhost(QuadzillaSettings *self, s32 a1, s32 port, s32 a3, s32 t0)
{
    s32 slot;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    QuadzillaSettings_NoteProfile(self, port);
    return QuadzillaMemoryCard_SaveGhost(self->memoryCard, slot, port, a3, t0, (const void *)a1);
}

/* 0x0021c200 (172 B) */
s32 QuadzillaSettings_CardLoadGhost(QuadzillaSettings *self, s32 a1, s32 port, s32 a3, s32 t0)
{
    s32 slot;
    s32 r;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    r = QuadzillaMemoryCard_LoadGhost(self->memoryCard, slot, port, a3, t0, (void *)a1);
    QuadzillaSettings_NoteLoaded(self, port);
    return r;
}

/* 0x0021c2b0 (180 B) */
s32 QuadzillaSettings_CardSaveEnduros(QuadzillaSettings *self, s32 port, s32 a2, s32 a3, s32 t0)
{
    s32 slot;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    QuadzillaSettings_NoteProfile(self, port);
    return QuadzillaMemoryCard_SaveEnduros(self->memoryCard, slot, port, a2, a3, t0);
}

/* 0x0021c370 (136 B) */
s32 QuadzillaSettings_CardLoadEnduros(QuadzillaSettings *self, s32 port, s32 a2)
{
    s32 slot;
    s32 r;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    r = QuadzillaMemoryCard_LoadEnduros(self->memoryCard, slot, port, a2);
    QuadzillaSettings_NoteLoaded(self, port);
    return r;
}

/* 0x0021c400 (152 B) */
s32 QuadzillaSettings_CardReadEnduros(QuadzillaSettings *self, s32 port, s32 a2, s32 a3)
{
    s32 slot;
    s32 r;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    r = QuadzillaMemoryCard_ReadEnduros(self->memoryCard, slot, port, a2, (void *)a3);
    QuadzillaSettings_NoteLoaded(self, port);
    return r;
}

/* 0x0021c4a0 (148 B) */
s32 QuadzillaSettings_CardSaveHallOfFame(QuadzillaSettings *self, s32 port, s32 a2)
{
    s32 slot;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    QuadzillaSettings_NoteProfile(self, port);
    return QuadzillaMemoryCard_SaveHallOfFame(self->memoryCard, slot, port, a2);
}

/* 0x0021c540 (120 B) */
s32 QuadzillaSettings_CardLoadHallOfFame(QuadzillaSettings *self, s32 port)
{
    s32 slot;
    s32 r;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    r = QuadzillaMemoryCard_LoadHallOfFame(self->memoryCard, slot, port);
    QuadzillaSettings_NoteLoaded(self, port);
    return r;
}

/* 0x0021c5c0 (148 B) */
s32 QuadzillaSettings_CardSaveProfile(QuadzillaSettings *self, s32 port, s32 a2)
{
    s32 slot;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    QuadzillaSettings_NoteProfile(self, port);
    return QuadzillaMemoryCard_SaveProfile(self->memoryCard, slot, port, a2);
}

/* 0x0021c660 (136 B) */
s32 QuadzillaSettings_CardLoadProfile(QuadzillaSettings *self, s32 port, s32 a2)
{
    s32 slot;
    s32 r;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    r = QuadzillaMemoryCard_LoadProfile(self->memoryCard, slot, port, a2);
    QuadzillaSettings_NoteLoaded(self, port);
    return r;
}

/* 0x0021c6f0 (116 B) */
s32 QuadzillaSettings_CardLoadPadProfile(QuadzillaSettings *self, s32 port, s32 a2, s32 a3)
{
    s32 slot;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &slot);
    return QuadzillaMemoryCard_LoadPadProfile(self->memoryCard, slot, port, a2, a3);
}

/* 0x0021c770 (256 B) from portA's card to portB's */
s32 QuadzillaSettings_CardCopy(QuadzillaSettings *self, s32 portA, s32 a2, s32 portB, s32 t0)
{
    s32 slotA;
    s32 slotB;
    s32 r;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, portA, &slotA);
    QuadzillaMemoryCard_Slot(self->memoryCard, portB, &slotB);
    r = QuadzillaMemoryCard_Copy(self->memoryCard, slotA, slotB, portA, a2, portB, t0);
    QuadzillaSettings_NoteProfile(self, portA);
    QuadzillaSettings_NoteProfile(self, portB);
    return r;
}

/* 0x0021c870 (424 B) a save deleted; the profile's own (with reset) gives
   way to a new "PLAYER1" profile */
s32 QuadzillaSettings_CardDelete(QuadzillaSettings *self, s32 port, s32 slot, s32 reset)
{
    s32 cardSlot;
    s32 r;
    s32 n;
    void *p;

    if (self->memoryCard == NULL)
        return 9;
    QuadzillaMemoryCard_Slot(self->memoryCard, port, &cardSlot);
    r = QuadzillaMemoryCard_Delete(self->memoryCard, cardSlot, port, slot);
    if (port == self->profiles[0]->cardPort && slot == self->profiles[0]->cardSlot && r == 0 &&
        reset != 0) {
        QuadzillaUIProfile_dtor(self->profiles[0], 1);
        p = Mem_New(0x6c8, kFile, 672);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaUIProfile_ctor((QuadzillaUIProfile *)p);
        self->profiles[0] = (__typeof__(self->profiles[0]))p;
        n = strlen("PLAYER1");
        n = (n > 8) ? 8 : n;
        strncpy(self->profiles[0]->name, "PLAYER1", n);
        self->profiles[0]->name[n] = '\0';
        n = strlen("PLAYER1");
        n = (n > 8) ? 8 : n;
        strncpy(self->profiles[0]->saveName, "PLAYER1", n);
        self->profiles[0]->saveName[n] = '\0';
        self->profiles[0]->racerNumber = 1;
        self->profileSlot = 1;
        QuadzillaSettings_ApplyProfile(self);
    }
    QuadzillaSettings_NoteProfile(self, port);
    return r;
}

/* 0x0021ca20 (460 B) the event's code (eventType -1: the settings'):
   "ends", "endl", "ob", "nat", "st", "tr", "kh", "tg", "so", "th", "fr";
   but for the game kinds the profile's flag 0x6c6 set. Whether it is
   known */
int QuadzillaSettings_GetEventCode(QuadzillaSettings *self, char *out, s32 eventType)
{
    if (eventType == -1)
        eventType = self->eventType;
    switch (eventType) {
    case EVENT_KING_OF_THE_HILL:
        strcpy(out, "kh");
        break;
    case EVENT_OBJECTIVE:
        strcpy(out, "ob");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    case EVENT_FREE_RIDE:
        strcpy(out, "fr");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    case EVENT_TREASURE_HUNT:
        strcpy(out, "th");
        break;
    case EVENT_HOCKEY:
        strcpy(out, "so");
        break;
    case EVENT_TAG:
        strcpy(out, "tg");
        break;
    case EVENT_NATIONAL:
    case EVENT_SUPERCROSS:
        strcpy(out, "nat");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    case EVENT_TRAINING:
        strcpy(out, "tr");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    case EVENT_STADIUM:
        strcpy(out, "st");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    case EVENT_SHORT_ENDURO:
        strcpy(out, "ends");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    case EVENT_LONG_ENDURO:
        strcpy(out, "endl");
        if (self->profiles[0] != NULL)
            self->profiles[0]->field_6c6 = 1;
        break;
    default:
        strcpy(out, "invalid");
        return 0;
    }
    return 1;
}

/* 0x0021cbf0 (168 B) the track's short name: its letter, its number
   (two digits) and the event's code ("n01_nat") */
void QuadzillaSettings_GetTrackName(QuadzillaSettings *self, char *out, s32 size)
{
    char code[0x10];
    const char *p;
    char c;

    QuadzillaSettings_GetEventCode(self, code, -1);
    for (p = self->track; (c = *p) != '\0'; p++) {
        if (c >= '0' && c <= '9')
            break;
    }
    snprintf(out, size, "%c%02d_%s", self->track[0], atoi(p), code);
}

/* 0x0021cca0 (3076 B) the track catalog ("ui\frontend\Tracks.dat"): its
   "General" section's track count, picture and race-type mask for each
   category (the race types the mask allows listed); the user's enduros
   race as the amateur ones; each track's section ("<prefix><n>"): its
   "scn", "name", "access", "image", "points" and point objectives (the
   names are copied to the stack by the original) */
void QuadzillaSettings_LoadTracks(QuadzillaSettings *self)
{
    char path[0x110];
    char section[0x110];
    ParameterBlock pb;
    char numKey[0x110];
    char maskKey[0x110];
    char picKey[0x110];
    char prefix[0x110];
    char key[0x40];
    TrackInfo *t;
    s32 i;
    s32 k;

    ParameterBlock_ctor(&pb);
    snprintf(path, 0x104, "%s%s", g_uiDir, "Tracks.dat");
    ParameterBlock_Open(&pb, path, 0);
    ParameterBlock_SelectSection(&pb, "General");
    for (i = 0; i < 16; i++) {
        s32 n;
        u32 bit;

        switch (i) {
        case CATEGORY_AM_ENDURO:
            strcpy(numKey, "NumShortEnduroTracks");
            strcpy(maskKey, "ShortEndRaceTypeMask");
            strcpy(picKey, "ShortEndPictureResName");
            break;
        case CATEGORY_PRO_ENDURO:
            strcpy(numKey, "NumLongEnduroTracks");
            strcpy(maskKey, "LongEndRaceTypeMask");
            strcpy(picKey, "LongEndPictureResName");
            break;
        case CATEGORY_PRO_FREESTYLE:
            strcpy(numKey, "NumSponsoredStuntTracks");
            strcpy(maskKey, "SponsoredStuntRaceTypeMask");
            strcpy(picKey, "SponsoredStuntPictureResName");
            break;
        case CATEGORY_AM_FREESTYLE:
            strcpy(numKey, "NumUnSponsoredStuntTracks");
            strcpy(maskKey, "UnSponsoredStuntRaceTypeMask");
            strcpy(picKey, "UnSponsoredStuntPictureResName");
            break;
        case CATEGORY_PRO_NATIONALS:
            strcpy(numKey, "NumSponsoredNationalTracks");
            strcpy(maskKey, "SponsoredNatRaceTypeMask");
            strcpy(picKey, "SponsoredNatPictureResName");
            break;
        case CATEGORY_AM_NATIONALS:
            strcpy(numKey, "NumUnSponsoredNationalTracks");
            strcpy(maskKey, "UnSponsoredNatRaceTypeMask");
            strcpy(picKey, "UnSponsoredNatPictureResName");
            break;
        case CATEGORY_AM_SUPERCROSS:
            strcpy(numKey, "NumAmateurSuperCrossTracks");
            strcpy(maskKey, "AmateurSXRaceTypeMask");
            strcpy(picKey, "AmateurSXPictureResName");
            break;
        case CATEGORY_PRO_SUPERCROSS:
            strcpy(numKey, "NumProSuperCrossTracks");
            strcpy(maskKey, "ProSXRaceTypeMask");
            strcpy(picKey, "ProSXPictureResName");
            break;
        case CATEGORY_TRAINING:
            strcpy(numKey, "NumTrainingTracks");
            strcpy(maskKey, "TrainRaceTypeMask");
            strcpy(picKey, "TrainPictureResName");
            break;
        case CATEGORY_KING_OF_THE_HILL:
            strcpy(numKey, "NumKingOfTheHillTracks");
            strcpy(maskKey, "KOTHRaceTypeMask");
            strcpy(picKey, "KOTHPictureResName");
            break;
        case CATEGORY_TAG:
            strcpy(numKey, "NumTagTracks");
            strcpy(maskKey, "TagRaceTypeMask");
            strcpy(picKey, "TagPictureResName");
            break;
        case CATEGORY_HOCKEY:
            strcpy(numKey, "NumHockeyTracks");
            strcpy(maskKey, "HocRaceTypeMask");
            strcpy(picKey, "HocPictureResName");
            break;
        case CATEGORY_TREASURE_HUNT:
            strcpy(numKey, "NumTreasureTracks");
            strcpy(maskKey, "THRaceTypeMask");
            strcpy(picKey, "THPictureResName");
            break;
        case CATEGORY_SHORT_TRACKS:
            strcpy(numKey, "NumShortTracks");
            strcpy(maskKey, "STRaceTypeMask");
            strcpy(picKey, "STPictureResName");
            break;
        case CATEGORY_WAYPOINT_EDITOR:
        case CATEGORY_USER_ENDURO:
            strcpy(numKey, "NumWaypointEditorTracks");
            strcpy(maskKey, "WPEditorRaceTypeMask");
            strcpy(picKey, "WPEditorPictureResName");
            break;
        }
        ParameterBlock_GetInt(&pb, numKey, 0, &self->categories[i].trackCount);
        ParameterBlock_GetText(&pb, picKey, self->categories[i].picture, 8);
        if (self->categories[i].trackCount >= 1)
            self->categories[i].tracks = (TrackInfo *)Mem_Alloc(self->categories[i].trackCount * 0xd0, kFile, 876);
        else
            self->categories[i].tracks = NULL;
        ParameterBlock_GetInt(&pb, maskKey, 0, (s32 *)&self->categories[i].raceTypeMask);
        bit = 1;
        n = 0;
        for (k = 0; k < 7; k++, bit <<= 1) {
            if (self->categories[i].raceTypeMask & bit)
                self->categories[i].raceTypes[n++] = k;
        }
        self->categories[i].raceTypeCount = n;
    }
    self->categories[CATEGORY_USER_ENDURO].raceTypeCount =
        self->categories[CATEGORY_AM_ENDURO].raceTypeCount;
    self->categories[CATEGORY_USER_ENDURO].raceTypeMask =
        self->categories[CATEGORY_AM_ENDURO].raceTypeMask;
    for (k = 0; k < 7; k++)
        self->categories[CATEGORY_USER_ENDURO].raceTypes[k] =
            self->categories[CATEGORY_AM_ENDURO].raceTypes[k];

    for (i = 0; i < 16; i++) {

        switch (i) {
        case CATEGORY_AM_ENDURO:
            strcpy(prefix, "send");
            break;
        case CATEGORY_PRO_ENDURO:
            strcpy(prefix, "lend");
            break;
        case CATEGORY_PRO_FREESTYLE:
            strcpy(prefix, "spstunt");
            break;
        case CATEGORY_AM_FREESTYLE:
            strcpy(prefix, "unspstunt");
            break;
        case CATEGORY_PRO_NATIONALS:
            strcpy(prefix, "spnat");
            break;
        case CATEGORY_AM_NATIONALS:
            strcpy(prefix, "unspnat");
            break;
        case CATEGORY_AM_SUPERCROSS:
            strcpy(prefix, "amsx");
            break;
        case CATEGORY_PRO_SUPERCROSS:
            strcpy(prefix, "prosx");
            break;
        case CATEGORY_TRAINING:
            strcpy(prefix, "train");
            break;
        case CATEGORY_KING_OF_THE_HILL:
            strcpy(prefix, "koth");
            break;
        case CATEGORY_TAG:
            strcpy(prefix, "tag");
            break;
        case CATEGORY_HOCKEY:
            strcpy(prefix, "hoc");
            break;
        case CATEGORY_TREASURE_HUNT:
            strcpy(prefix, "th");
            break;
        case CATEGORY_SHORT_TRACKS:
            strcpy(prefix, "st");
            break;
        case CATEGORY_WAYPOINT_EDITOR:
        case CATEGORY_USER_ENDURO:
            strcpy(prefix, "wpe");
            break;
        }
        for (k = 0; k < self->categories[i].trackCount; k++) {
            snprintf(section, 0x104, "%s%d", prefix, k + 1);
            ParameterBlock_SelectSection(&pb, section);
            ParameterBlock_GetText(&pb, "scn", self->categories[i].tracks[k].scn, 0x40);
            ParameterBlock_GetText(&pb, "name", self->categories[i].tracks[k].name, 0x40);
            ParameterBlock_GetInt(&pb, "access", 0, &self->categories[i].tracks[k].access);
            ParameterBlock_GetText(&pb, "image", self->categories[i].tracks[k].image, 0x40);
            ParameterBlock_ReadInt(&pb, "points", &self->categories[i].tracks[k].points);
            ParameterBlock_GetInt(&pb, "numPointObjectives", 0, &self->categories[i].tracks[k].objectiveCount);
            if (self->categories[i].tracks[k].objectiveCount > 0) {
                s32 o;

                self->categories[i].tracks[k].objectivePoints = (s32 *)Mem_Calloc(self->categories[i].tracks[k].objectiveCount, 4, kFile, 974);
                for (o = 0; o < self->categories[i].tracks[k].objectiveCount; o++) {
                    snprintf(key, 0x40, "pointObjective%d", o + 1);
                    ParameterBlock_ReadInt(&pb, key, &self->categories[i].tracks[k].objectivePoints[o]);
                }
            }
        }
    }
    ParameterBlock_dtor(&pb, -1);
}

/* 0x0021d8b0 (316 B) the race's track file (eventType -1: the
   settings'; the last argument not used): "<track path><track><st|nat|ends|endl>E" (the user's
   enduro "invalid") */
void QuadzillaSettings_GetTrackPath(QuadzillaSettings *self, char *out, s32 size, s32 eventType,
                                    s32 unused)
{
    char suffix[8];
    char lang[2];

    if (eventType == -1)
        eventType = self->eventType;
    switch (eventType) {
    case EVENT_SHORT_ENDURO:
        strcpy(suffix, "ends");
        break;
    case EVENT_LONG_ENDURO:
        if (self->category == CATEGORY_USER_ENDURO)
            strcpy(suffix, "invalid");
        else
            strcpy(suffix, "endl");
        break;
    case EVENT_NATIONAL:
    case EVENT_SUPERCROSS:
        strcpy(suffix, "nat");
        break;
    case EVENT_STADIUM:
        strcpy(suffix, "st");
        break;
    default:
        strcpy(suffix, "invalid");
        break;
    }
    strcpy(lang, "E");
    snprintf(out, size, "%s%s%s%s", g_trackPath, self->track, suffix, lang);
}

/* 0x0021d9f0 (192 B) the racers: the players, the network's others and
   the computer's (to five with one or two players; none in split screen,
   a duel, the objectives, the game kinds, the editor's enduros or with the
   packs kept) */
s32 QuadzillaSettings_RacerCount(QuadzillaSettings *self)
{
    s32 t;

    if (self->mode == 2 || self->mode == 5 || (t = self->eventType) == EVENT_OBJECTIVE ||
        (u32)(t - EVENT_TRAINING) <= 5 || g_dat_004a97c0 != 0)
        self->aiCount = 0;
    else
        if (((t == EVENT_SHORT_ENDURO || t == EVENT_LONG_ENDURO) && self->editing != 0) ||
            self->category == CATEGORY_USER_ENDURO)
            self->aiCount = 0;
        else if (!(!self->network))
            self->aiCount = 0;
        else
            self->aiCount = (self->players < 3) ? 5 - self->players : 0;
    return self->field_1870 + (self->players + self->aiCount);
}

/* 0x0021dab0 (68 B) racer i's record flags: a player's (4) or the
   computer's (8); online the local player's or a peer's (0x8000) */
u32 QuadzillaSettings_RacerFlags(QuadzillaSettings *self, s32 i)
{
    if (self->network)
        return (self->local.id == i) ? 4 : 0x8000;
    return (i >= self->players) ? 8 : 4;
}

/* 0x0021db00 (68 B) a professional category's (supercross, nationals,
   freestyle, enduro) */
int QuadzillaSettings_IsPro(QuadzillaSettings *self)
{
    switch (self->category) {
    case CATEGORY_PRO_ENDURO:
    case CATEGORY_PRO_FREESTYLE:
    case CATEGORY_PRO_NATIONALS:
    case CATEGORY_PRO_SUPERCROSS:
        return 1;
    }
    return 0;
}

char g_portNames[10][4] = {                     /* 0x004084b0 the memory card slots */
    "1", "2", "1-A", "1-B", "1-C", "1-D", "2-A", "2-B", "2-C", "2-D" };

/* 0x004084e0: the compiler's initializer of LoadRiderTextures' pool[4] = { 1, 2, 3, 4 } */

/* 0x0021db50 (1204 B) the riders' clothes ("RiderTex.txt"): each part's
   defaults' materials (male, female, hockey's teams'), and each racer's
   texture - a player's its own (shirts numbered by racer), the fifth from
   a pool the computer's racers take theirs out of */
void QuadzillaSettings_LoadRiderTextures(QuadzillaSettings *self)
{
    char value[0x110];
    char name[0x110];
    char key[0x20];
    s32 pool[4] = { 1, 2, 3, 4 };      /* initialised from 0x004084e0 */
    s32 k;
    ParameterBlock *pb;
    void *p;
    s32 poolCount;
    s32 count;
    s32 pick;
    s32 n;
    s32 r;

    poolCount = 4;
    pb = (__typeof__(pb))Mem_New(0x440, kFile, 1146);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    if (!ParameterBlock_Open(pb, "RiderTex.txt", 0))
        return;
    for (r = 0; r < 5; r++) {
        pick = Random_Range(0, poolCount - 1);
        for (k = 0; k < 7; k++) {
            switch (k) {
            /* the original's case order (its jump table: Gloves' block first) */
            case 2:
                ParameterBlock_SelectSection(pb, "Gloves");
                break;
            case 1:
                ParameterBlock_SelectSection(pb, "Shirts");
                break;
            case 6:
                ParameterBlock_SelectSection(pb, "Sleeves");
                break;
            case 5:
                ParameterBlock_SelectSection(pb, "Pants");
                break;
            case 4:
                ParameterBlock_SelectSection(pb, "Goggles");
                break;
            case 3:
                ParameterBlock_SelectSection(pb, "Boots");
                break;
            case 0:
                ParameterBlock_SelectSection(pb, "Helmets");
                break;
            }
            ParameterBlock_GetText(pb, "Male_Default", value, -1);
            self->maleDefault[k] = NamedTable_FindIndex(g_materialTable, value, 1);
            ParameterBlock_GetText(pb, "Female_Default", value, -1);
            self->femaleDefault[k] = NamedTable_FindIndex(g_materialTable, value, 1);
            ParameterBlock_GetText(pb, "Hockey_Red_Default", value, -1);
            self->hockeyRed[k] = NamedTable_FindIndex(g_materialTable, value, 1);
            ParameterBlock_GetText(pb, "Hockey_Blue_Default", value, -1);
            self->hockeyBlue[k] = NamedTable_FindIndex(g_materialTable, value, 1);
            ParameterBlock_GetInt(pb, "NumTextures", 0, &count);
            if (r < 4) {
                s32 c = count;

                n = self->riderTextures[r][k] + 1;
                n = (n > 1) ? n : 1;
                n = (!(n < c)) ? c : n;
            } else {
                n = pool[pick];
                n = (count > pool[pick]) ? n : count;
            }
            snprintf(key, 0x20, "Texture_%d", n);
            ParameterBlock_GetText(pb, key, value, -1);
            if (k == 1) {
                snprintf(name, 0x104, "%s%03d", value, r + 1);
                self->riderMaterials[r][k] = NamedTable_FindIndex(g_materialTable, name, 1);
            } else {
                self->riderMaterials[r][k] = NamedTable_FindIndex(g_materialTable, value, 1);
            }
        }
        if (r >= self->players) {
            pool[pick] = pool[poolCount - 1];
            poolCount--;
        }
    }
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
}

/* 0x0021e010 (84 B) a free peer's index (-1: none) */
s32 QuadzillaSettings_FreePeer(QuadzillaSettings *self)
{
    s32 i;
    s32 found = 0;

    for (i = 0; i < 3; i++) {
        if (self->peers[i].used == 0) {
            found = 1;
            break;
        }
    }
    if (found)
        return i;
    return -1;
}

/* 0x0021e070 (92 B) the peer at an address (NULL: none) */
NetPeer *QuadzillaSettings_FindPeer(QuadzillaSettings *self, s32 addrA, s32 addrB)
{
    s32 i;
    s32 found = 0;

    for (i = 0; i < 3; i++) {
        if (self->peers[i].addrB == addrB && self->peers[i].addrA == addrA) {
            found = 1;
            break;
        }
    }
    if (found)
        return &self->peers[i];
    return NULL;
}

/* 0x0021e0d0 (80 B) the host: this console when it hosts, else the first
   ready peer (NULL: none) */
NetPeer *QuadzillaSettings_Host(QuadzillaSettings *self)
{
    s32 i;

    if (self->local.host != 0)
        return &self->local;
    for (i = 0; i < 3; i++) {
        if (self->peers[i].host != 0)
            return &self->peers[i];
    }
    return NULL;
}

/* 0x0021e120 (184 B) a peer joined (not this console, a free slot): its
   address, name and id; the peers sorted. Whether it was added */
int QuadzillaSettings_AddPeer(QuadzillaSettings *self, s32 addrA, s32 addrB, const char *name)
{
    s32 i;

    i = QuadzillaSettings_FreePeer(self);
    if (addrA == self->local.addrA && addrB == self->local.addrB)
        return 0;
    if (!(i == -1)) {
        self->peers[i].used = 1;
        self->peers[i].id = i + 1;
        self->peers[i].host = 0;
        self->peers[i].field_1c = 0;
        self->peers[i].addrA = addrA;
        self->peers[i].addrB = addrB;
        strcpy(self->peers[i].name, name);
        QuadzillaSettings_SortPeers(self);
        return 1;
    }
    return 0;
}

static inline void NetPeer_Swap(NetPeer *a, NetPeer *b)
{
    NetPeer t;

    t = *a;
    *a = *b;
    *b = t;
}

/* 0x0021e1e0 (1708 B) the peers sorted by address (the empty last) and
   numbered around this console (the host first; a client's racer after
   the peers below it), unless frozen; the pad slots' "used" set from the
   peers and this console */
void QuadzillaSettings_SortPeers(QuadzillaSettings *self)
{
    NetPeer t;
    s32 swapped;
    s32 next;
    s32 placed;
    s32 i;

    if (self->netFrozen == 0) {
        do {
            swapped = 0;
            for (i = 0; i < 2; i++) {
                if (self->peers[i].addrB > self->peers[i + 1].addrB) {
                    t = self->peers[i];
                    self->peers[i] = self->peers[i + 1];
                    self->peers[i + 1] = t;
                    swapped = 1;
                }
            }
        } while (swapped);
        do {
            swapped = 0;
            for (i = 0; i < 2; i++) {
                if (self->peers[i].addrB == -1 && self->peers[i + 1].addrB != -1) {
                    t = self->peers[i];
                    self->peers[i] = self->peers[i + 1];
                    self->peers[i + 1] = t;
                    swapped = 1;
                }
            }
        } while (swapped);
        if (self->local.host != 0) {
            self->peers[0].id = 1;
            self->peers[1].id = 2;
            self->peers[2].id = 3;
            self->local.id = 0;
        } else {
            next = 1;
            placed = 0;
            for (i = 0; i < 3; i++) {
                if (self->peers[i].addrB == -1)
                    continue;
                if (self->peers[i].host != 0) {
                    self->peers[i].id = 0;
                } else if (!(self->peers[i].addrB <= self->local.addrB || placed)) {
                    self->local.id = next;
                    self->peers[i].id = next + 1;
                    next += 2;
                    placed = 1;
                } else {
                    self->peers[i].id = next;
                    next++;
                }
            }
            if (!placed)
                self->local.id = next;
        }
    }
    self->padUsed[0] = 0;
    self->padUsed[1] = 0;
    self->padUsed[2] = 0;
    self->padUsed[3] = 0;
    for (i = 0; i < 3; i++) {
        if (self->peers[i].used != 0)
            self->padUsed[self->peers[i].id] = 1;
    }
    self->padUsed[self->local.id] = 1;
}

/* 0x0021e890 (196 B) a peer gone (its tag copied out): its slot freed.
   Whether it was there */
int QuadzillaSettings_RemovePeer(QuadzillaSettings *self, s32 addrA, s32 addrB, char *tag)
{
    NetPeer *p;

    p = QuadzillaSettings_FindPeer(self, addrA, addrB);
    if (p != NULL) {
        if (!self->padUsed[p->id])
            return 0;
        if (tag != NULL)
            strncpy(tag, p->tag, 9);
        self->padUsed[p->id] = 0;
        p->used = 0;
        p->addrB = -1;
        p->addrA = -1;
        p->id = 0;
        p->host = 0;
        p->field_1c = 0;
        p->name[0] = '\0';
        p->tag[0] = '\0';
        if (self->field_1870 > 0)
            self->field_1870--;
        return 1;
    }
    return 0;
}

/* 0x0021e960 (244 B) no network game: this console and the peers
   cleared ("Unknown") */
void QuadzillaSettings_ResetNetwork(QuadzillaSettings *self)
{
    s32 i;

    self->network = 0;
    self->netFrozen = 0;
    self->field_7c4 = 0;
    self->field_7d4 = 0;
    self->field_7db = 0;
    self->local.name[0] = '\0';
    strncpy(self->local.tag, "Unknown", 9);
    self->local.id = 0;
    self->local.used = 0;
    self->local.host = 0;
    self->local.field_1c = 0;
    self->local.ping = 0;
    self->local.field_20 = 0;
    self->local.addrA = -1;
    self->local.addrB = -1;
    self->field_1870 = 0;
    for (i = 0; i < 3; i++) {
        memset(&self->peers[i], 0, 0x40);
        self->peers[i].name[0] = '\0';
        self->peers[i].addrA = -1;
        self->peers[i].addrB = -1;
        strncpy(self->peers[i].tag, "Unknown", 9);
        self->peers[i].id = 0;
        self->peers[i].used = 0;
        self->peers[i].host = 0;
        self->peers[i].field_1c = 0;
        self->peers[i].ping = 0;
        self->peers[i].field_20 = 0;
    }
}

/* 0x0021ea60 (64 B) the peers in a network game */
s32 QuadzillaSettings_PeerCount(QuadzillaSettings *self)
{
    s32 n;
    s32 i;

    n = 0;
    if (self->network) {
        for (i = 0; i < 3; i++) {
            if (self->peers[i].used != 0)
                n++;
        }
    }
    return n;
}

/* 0x0021eaa0 (40 B) the peer at an address flagged */
void QuadzillaSettings_FlagPeer(QuadzillaSettings *self, s32 addrA, s32 addrB)
{
    NetPeer *p;

    p = QuadzillaSettings_FindPeer(self, addrA, addrB);
    if (p != NULL)
        p->field_1c = 1;
}

/* 0x0021ead0 (20 B) every peer's and this console's flag cleared */
void QuadzillaSettings_ClearPeerFlags(QuadzillaSettings *self)
{
    self->peers[0].field_1c = 0;
    self->peers[1].field_1c = 0;
    self->peers[2].field_1c = 0;
    self->local.field_1c = 0;
}

/* 0x0021eaf0 (68 B) every peer flagged (and this console) */
u32 QuadzillaSettings_AllPeersFlagged(QuadzillaSettings *self)
{
    u32 all;
    s32 i;

    all = 1;
    for (i = 0; i < 3; i++) {
        if (self->peers[i].used != 0)
            all &= self->peers[i].field_1c;
    }
    all &= self->local.field_1c;
    return all;
}

/* 0x0021eb40 (8 B) */
int QuadzillaSettings_NetworkReady(QuadzillaSettings *self)
{
    return 1;
}

/* ---- the front end's page stack (ten pages) ---- */

/* a page entry copied whole (id, page and three words) */
typedef struct PageCopy {
    s32         w[5];
} PageCopy;

/* 0x0021eb50 (140 B) a page pushed (ten at most) */
void QuadzillaSettings_PushPage(QuadzillaSettings *self, const PageEntry *page)
{
    PageEntry e;

    *(PageCopy *)&e = *(const PageCopy *)page;
    self->pagesPopped = 0;
    if (self->pageCount < 10) {
        memcpy(&self->pages[self->pageCount], &e, 0x14);
        self->pageCount++;
    }
}

/* 0x0021ebe0 (76 B) how far down the stack page id is (-1: not there) */
s32 QuadzillaSettings_FindPage(QuadzillaSettings *self, s32 id)
{
    s32 i;

    for (i = self->pageCount - 1; i >= 0; i--) {
        if (self->pages[i].id == id)
            return self->pageCount - i;
    }
    return -1;
}

/* 0x0021ec30 (44 B) n pages popped */
void QuadzillaSettings_PopPages(QuadzillaSettings *self, s32 n)
{
    self->pageCount -= n;
    if (!(self->pageCount < 0))
        self->pagesPopped = 1;
    else
        self->pageCount = 0;
}

/* 0x0021ec60 (8 B) */
void QuadzillaSettings_ClearPages(QuadzillaSettings *self)
{
    self->pageCount = 0;
}

/* 0x0021ec70 (64 B) the entry past the top (the last popped) */
PageEntry QuadzillaSettings_PoppedPage(QuadzillaSettings *self)
{
    return self->pages[self->pageCount];
}

/* 0x0021ecb0 (168 B) the page to go back to and its argument: none (5,
   1), the top popped, or the one popped already */
void QuadzillaSettings_BackPage(QuadzillaSettings *self, s32 *page, s32 *arg)
{
    PageEntry e;
    PageEntry f;

    if (self->pageCount == 0) {
        *page = 5;
        *arg = 1;
    } else if (self->backPending != 0) {
        e = QuadzillaSettings_PoppedPage(self);
        *page = e.page;
        *arg = e.id;
        self->backPending = 0;
    } else {
        QuadzillaSettings_PopPages(self, 1);
        f = QuadzillaSettings_PoppedPage(self);
        *page = f.page;
        *arg = f.id;
    }
}

/* 0x0021ed60 (444 B) back to page id: the online lobby (0x36) rebuilds
   the stack to it; pages popped until it. Whether it was found */
int QuadzillaSettings_SetResultsPage(QuadzillaSettings *self, s32 id)
{
    PageEntry e;
    PageEntry top;
    int found;

    found = 0;
    if (id == 0x36) {
        self->pageCount = 0;
        found = 1;
        e.id = 1;
        e.page = 5;
        e.field_8 = 1;
        e.field_c = 1;
        e.field_10 = 4;
        QuadzillaSettings_PushPage(self, &e);
        e.id = 0x13;
        e.page = 5;
        e.field_8 = 1;
        e.field_c = 1;
        e.field_10 = 4;
        QuadzillaSettings_PushPage(self, &e);
        e.id = 0x18;
        e.page = 5;
        e.field_8 = 1;
        e.field_c = 1;
        e.field_10 = 2;
        QuadzillaSettings_PushPage(self, &e);
        e.id = 0x1a;
        e.page = 5;
        e.field_8 = 1;
        e.field_c = 1;
        e.field_10 = 1;
        QuadzillaSettings_PushPage(self, &e);
        e.id = 0x36;
        e.page = 5;
        e.field_8 = 0;
        e.field_c = 1;
        e.field_10 = 1;
        QuadzillaSettings_PushPage(self, &e);
        self->field_1a0c[2] = 1;
        self->field_1a0c[7] = 2;
        QuadzillaSettings_PopPages(self, 1);
    }
    while (self->pageCount > 0 && !found) {
        QuadzillaSettings_PopPages(self, 1);
        top = QuadzillaSettings_PoppedPage(self);
        if (top.id == id)
            found = 1;
    }
    self->backPending = 1;
    return found;
}

/* 0x0021ef20 (112 B) a pad slot's index past the multitaps: 2 more
   with port 0's multitap, 5 more (past the first) with port 1's */
s32 QuadzillaSettings_PadIndex(QuadzillaSettings *self, s32 pad)
{
    if (PSXControl_PortState(GAME()->base.base.control, 0))
        return pad + 2;
    if (PSXControl_PortState(GAME()->base.base.control, 1) && pad > 0)
        return pad + 5;
    return pad;
}

/* 0x0021ef90 (1188 B) pad's controls mapped for scheme 1 .. 4 (the
   control map's (button, action) codes, -1 ending them) */
void QuadzillaSettings_ApplyControls(QuadzillaSettings *self, s32 pad, s32 scheme)
{
    switch (scheme) {
    case 1:
        ControlMap_Set(*(ControlMap **)((u8 *)GAME()->base.base.control + 0xcdc), 2, pad, 15, 13, 12, 14, 2, 0, 9, 8, 2, 3, 4, 5, 1, 0, 4, 4, 5, 6, 8, 7,
                       10, 7, 1, 3, 4, 5, 6, 7, 2, 0, 10, 0, 3, 0, 1, 15, 13, 12, 14, 3, 1, 0, 2,
                       4, 6, 11, 5, 7, 10, 8, 9, -1);
        break;
    case 2:
        ControlMap_Set(*(ControlMap **)((u8 *)GAME()->base.base.control + 0xcdc), 2, pad, 15, 13, 12, 14, 2, 0, 9, 8, 1, 0, 4, 5, 3, 2, 4, 4, 5, 6, 8, 7,
                       10, 7, 1, 3, 4, 5, 6, 7, 2, 0, 10, 0, 3, 0, 1, 15, 13, 12, 14, 3, 1, 0, 2,
                       4, 6, 11, 5, 7, 10, 8, 9, -1);
        break;
    case 3:
        ControlMap_Set(*(ControlMap **)((u8 *)GAME()->base.base.control + 0xcdc), 2, pad, 15, 13, 12, 14, 2, 0, 9, 8, 2, 1, 4, 5, 3, 0, 6, 6, 7, 4, 8, 5,
                       10, 7, 1, 3, 4, 5, 6, 7, 2, 0, 10, 0, 3, 0, 1, 15, 13, 12, 14, 3, 1, 0, 2,
                       4, 6, 11, 5, 7, 10, 8, 9, -1);
        break;
    case 4:
        ControlMap_Set(*(ControlMap **)((u8 *)GAME()->base.base.control + 0xcdc), 2, pad, 15, 13, 12, 14, 2, 0, 9, 8, 5, 4, 6, 7, 1, 0, 6, 6, 7, 2, 8, 3,
                       10, 7, 1, 3, 4, 5, 6, 7, 2, 0, 10, 0, 3, 0, 1, 15, 13, 12, 14, 3, 1, 0, 2,
                       4, 6, 11, 5, 7, 10, 8, 9, -1);
        break;
    }
}

/* 0x0021f440 (344 B) the profile's extras unlocked: quads 8 .. 11 and
   gear (kinds 0, 1, 5, 6; items 0x12 .. 0x16) */
void QuadzillaSettings_UnlockExtras(QuadzillaSettings *self)
{
    if (self->profiles[0] != NULL) {
        Profile_UnlockQuad(self->profiles[0], 8);
        Profile_UnlockQuad(self->profiles[0], 9);
        Profile_UnlockQuad(self->profiles[0], 10);
        Profile_UnlockQuad(self->profiles[0], 11);
        Profile_UnlockGear(self->profiles[0], 0, 0x13);
        Profile_UnlockGear(self->profiles[0], 0, 0x14);
        Profile_UnlockGear(self->profiles[0], 0, 0x15);
        Profile_UnlockGear(self->profiles[0], 0, 0x16);
        Profile_UnlockGear(self->profiles[0], 1, 0x12);
        Profile_UnlockGear(self->profiles[0], 6, 0x12);
        Profile_UnlockGear(self->profiles[0], 5, 0x12);
        Profile_UnlockGear(self->profiles[0], 1, 0x13);
        Profile_UnlockGear(self->profiles[0], 6, 0x13);
        Profile_UnlockGear(self->profiles[0], 5, 0x13);
        Profile_UnlockGear(self->profiles[0], 1, 0x14);
        Profile_UnlockGear(self->profiles[0], 6, 0x14);
        Profile_UnlockGear(self->profiles[0], 5, 0x14);
        Profile_UnlockGear(self->profiles[0], 1, 0x15);
        Profile_UnlockGear(self->profiles[0], 6, 0x15);
        Profile_UnlockGear(self->profiles[0], 5, 0x15);
    }
}

/* 0x0021f5a0 (220 B) the freestyle track whose scene is scn: the
   amateur's (category 3), else the pro's (2), with its index */
void QuadzillaSettings_FindFreestyleTrack(QuadzillaSettings *self, const char *scn)
{
    s32 i;

    for (i = 0; i < self->categories[CATEGORY_AM_FREESTYLE].trackCount; i++) {
        if (stricmp(scn, self->categories[CATEGORY_AM_FREESTYLE].tracks[i].scn) == 0) {
            self->category = CATEGORY_AM_FREESTYLE;
            self->trackIndex = i;
            return;
        }
    }
    for (i = 0; i < self->categories[CATEGORY_PRO_FREESTYLE].trackCount; i++) {
        if (stricmp(scn, self->categories[CATEGORY_PRO_FREESTYLE].tracks[i].scn) == 0) {
            self->category = CATEGORY_PRO_FREESTYLE;
            self->trackIndex = i;
            return;
        }
    }
}

/* the riders a quad's computer racer may be ("Quad<n>": "NumMaleAI",
   "NumFemaleAI", "Male<n>", "Female<n>"): counts, then pairs */
typedef struct AIRiderTable {
    s32         count[2];           /* +0x00 the male, the female (-1: not read) */
    s32         riders[30][2];      /* +0x08 */
} AIRiderTable;

/* whether rider is one of used's */
#define QuadzillaSettings_Used(dup, used, rider, i)                             do {                                                                            (dup) = 0;                                                                  for ((i) = 0; (i) < (used)->count; (i)++) {                                     if ((rider) == ContainerList_Int_Get((used), (i))) {                            (dup) = 1;                                                                  break;                                                                  }                                                                       }                                                                       } while (0)

/* 0x0021f680 (2208 B) the computer's riders ("AIRiders.pb"): each racer
   past the players (and the network's) a rider of its quad's, of its
   gender, at random and not taken (a championship's kept in the profile
   by category and difficulty); its clothes ("AI<n>": the parts' materials,
   "NONE" by default), name and number */
void QuadzillaSettings_PickOpponents(QuadzillaSettings *self)
{
    int dup;
    AIRiderTable *t;
    char value[0x110];
    char section[0x20];
    ContainerList used;
    AIRiderTable tables[26];
    ParameterBlock *pb;
    void *p;
    s32 *list;
    s32 first;
    s32 count;
    s32 pick;
    s32 tries;
    s32 r;
    s32 i;

    ContainerList_Int_ctor(&used);
    ContainerList_Int_Init(&used, 4, 1);
    pb = (__typeof__(pb))Mem_New(0x440, kFile, 2170);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    ParameterBlock_Open(pb, "AIRiders.pb", 0);
    /* r counts here too: the riders' loop below is then its second range, a compiler object
       numbered below the optimizer's temporaries (its spill slot is the highest) */
    for (r = 0; r < 26; r++)
        tables[r].count[0] = -1;
    first = self->players + self->field_1870;
    for (r = first; r < 5; r++) {
        u8 *saved;
        s32 gender;
        int fresh;

        fresh = 1;
        self->aiRiders[r] = 1;
        gender = (u8)((self->male[r] != 0) ^ 1);
        saved = NULL;
        if (self->keepResults && self->profiles[0] != NULL) {
            if (self->difficulty == 2) {
                saved = (u8 *)self->profiles[0] + self->category * 0x3c + (r - first) + 0x1f6;
                if (*saved != 0xff) {
                    self->aiRiders[r] = *saved;
                    fresh = 0;
                }
            } else {
                saved = (u8 *)self->profiles[0] + self->category * 0x3c + (r - first) + 0x1f2;
                if (*saved != 0xff) {
                    self->aiRiders[r] = *saved;
                    fresh = 0;
                }
            }
        }
        if (fresh) {
            snprintf(section, 0x20, "Quad%d", self->quads[r]);
            if (!ParameterBlock_SelectSection(pb, section))
                continue;
            t = &tables[self->quads[r] - 1];
            if (t->count[0] == -1) {
                ParameterBlock_GetInt(pb, "NumMaleAI", 0, &t->count[0]);
                ParameterBlock_GetInt(pb, "NumFemaleAI", 0, &t->count[1]);
                for (i = 1; i <= t->count[0]; i++) {
                    snprintf(section, 0x20, "Male%d", i);
                    ParameterBlock_GetInt(pb, section, 1, &t->riders[i - 1][0]);
                }
                for (i = 1; i <= t->count[1]; i++) {
                    snprintf(section, 0x20, "Female%d", i);
                    ParameterBlock_GetInt(pb, section, 1, &t->riders[i - 1][1]);
                }
            }
            list = &t->count[gender];
            if (*list < 1)
                continue;
            pick = Random_Range(0, *list - 1);
            QuadzillaSettings_Used(dup, &used, t->riders[pick][gender], i);
            for (tries = 0; (dup || list[pick * 2 + 2] == -1) && tries < *list;) {
                pick = (pick + 1) % *list;
                tries++;
                QuadzillaSettings_Used(dup, &used, list[pick * 2 + 2], i);
            }
            if (!(tries < *list))
                continue;
            self->aiRiders[r] = t->riders[pick][gender];
            ContainerList_Int_Add(&used, self->aiRiders[r]);
        } else {
            self->male[r] = self->aiRiders[r] < 0x16;
        }
        snprintf(section, 0x20, "AI%d", self->aiRiders[r]);
        if (!ParameterBlock_SelectSection(pb, section))
            continue;
        for (i = 0; i < 7; i++) {
            switch (i) {
            /* the original's case order (its jump table: the gloves' block first) */
            case 2:
                ParameterBlock_GetString(pb, "Glove", "NONE", value, -1);
                break;
            case 1:
                ParameterBlock_GetString(pb, "Shirt", "NONE", value, -1);
                break;
            case 6:
                ParameterBlock_GetString(pb, "Sleeve", "NONE", value, -1);
                break;
            case 5:
                ParameterBlock_GetString(pb, "Pant", "NONE", value, -1);
                break;
            case 4:
                ParameterBlock_GetString(pb, "Goggle", "NONE", value, -1);
                break;
            case 3:
                ParameterBlock_GetString(pb, "Boot", "NONE", value, -1);
                break;
            case 0:
                ParameterBlock_GetString(pb, "Helmet", "NONE", value, -1);
                break;
            }
            self->riderMaterials[r][i] = NamedTable_FindIndex(g_materialTable, value, 1);
        }
        ParameterBlock_GetString(pb, "Name", "", self->playerNames[r], -1);
        ParameterBlock_GetInt(pb, "Number", 99, &self->racerNumbers[r]);
        if (self->keepResults && self->profiles[0] != NULL) {
            if (self->difficulty == 2)
                *((u8 *)self->profiles[0] + self->category * 0x3c + (r - first) + 0x1f6) = (u8)self->aiRiders[r];
            else
                *((u8 *)self->profiles[0] + self->category * 0x3c + (r - first) + 0x1f2) = (u8)self->aiRiders[r];
        }
    }
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
    Mem_FreeUntagged(used.items);
}

/* 0x0021ff20 (140 B) the jukebox's songs on or off by mask (the last
   song bit 0) */
void QuadzillaSettings_SetSongs(QuadzillaSettings *self, u32 mask)
{
    s32 i;

    for (i = GAME()->jukebox->songCount - 1; i >= 0; i--) {
        if (!(!(mask & 1)))
            Jukebox_EnableSong(GAME()->jukebox, i);
        else
            Jukebox_DisableSong(GAME()->jukebox, i);
        mask >>= 1;
    }
}

/* 0x0021ffb0 (216 B) the four pads' quad info reset and their ride
   choices settled (stepped until valid, each of the seven reapplied) */
void QuadzillaSettings_ApplyProfile(QuadzillaSettings *self)
{
    s32 pad;
    s32 k;

    for (pad = 0; pad < 4; pad++) {
        QuadInfo_Select(GAME()->quadInfo, pad, 0);
        while (RideInfo_IsMale(GAME()->rideInfo, pad) != 1)
            RideInfo_ToggleMale(GAME()->rideInfo, pad);
        for (k = 0; k < 7; k++)
            RideInfo_Set(GAME()->rideInfo, pad, k, RideInfo_Default(GAME()->rideInfo, pad, k));
    }
}

/* 0x00220090 (28 B) ScreenText::ScreenText (the inline's copy) */
ScreenText *ScreenText_ctor(ScreenText *self)
{
    self->vptr = ScreenText_vtable;
    self->field_4 = 0;
    self->field_0 = 0;
    return self;
}

/* 0x002200b0 (76 B) ScreenText::~ScreenText (the inline's copy; vtable
   slot 0) */
ScreenText *ScreenText_dtor(ScreenText *self, short flag)
{
    if (self != NULL) {
        self->vptr = ScreenText_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00220100 (68 B) qsort's comparison of two racers by the event's
   scores (+0x1d0), the higher first */
int QuadzillaSettings_CompareScores(const void *a, const void *b)
{
    u8 *ev = (u8 *)GAME()->event;

    return (((s32 *)(ev + 0x1d0))[*(const s32 *)a] > ((s32 *)(ev + 0x1d0))[*(const s32 *)b]) ? -1 : 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ScreenText_typeinfo[2] = { "ScreenText", 0 };          /* 0x0042ca70 */
void *ScreenText_vtable[] = {                 /* 0x00457830 */
    (void *)ScreenText_typeinfo, 0, (void *)ScreenText_dtor,
};

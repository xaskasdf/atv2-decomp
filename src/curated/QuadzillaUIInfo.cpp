/* QuadzillaUIInfo.cpp - curated reconstruction of TU "QuadzillaUIInfo.cpp"
 * (0x2f5470-0x2f864f, its name at 0x43c3a0): the front end's selections
 * (curated/quadzilla_ui_info.h) - QuadzillaUIInfo, the event picked
 * through eight lists of categories (the category, track, race type,
 * laps, time limit and championship class, what each race type allows),
 * the user courses, the selection packed for the network; QuadInfo, the
 * quads of "ui\frontend\uiQuad.txt" with their pictures and each pad's
 * pick; RideInfo, the rider's seven gear parts of "ui\frontend\uiRider.txt"
 * with their icons and each pad's picks. Their selections are saved into
 * the settings around an event.
 * RainbowPS2Snd.cpp ends before it; Quaternion.cpp (Quat_Slerp) follows.
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_ui_info.h"
#include "curated/quadzilla_game.h"     /* QuadzillaGame (g_gameConfig) */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_materialTable */

extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern s32   g_texSwizzle8;                     /* 0x00404868 */
extern u32   g_dat_00408360;                    /* the data the tables' entries take */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368 */

static const char kFile[] = "QuadzillaUIInfo.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)

/* each mode's categories (the settings' EventCategory indices; 0x00408950 ..) */

/* a file name's extension cut (inlined) */
static inline void CutExtension(char *path)
{
    char *p = path;

    p = strrchr(path, '.');
    if (p != NULL)
        memset(p, 0, strlen(p));
}

/* the char after path's last '\' (1 when it has none, as the original;
   inlined) */
static inline char *FilePart(char *path)
{
    return strrchr(path, '\\') + 1;
}

/* ---- QuadzillaUIInfo ---- */

/* 0x002f5470 (132 B) nothing picked; 2 laps, a 2 minute limit, class 1;
   no courses */
QuadzillaUIInfo *QuadzillaUIInfo_ctor(QuadzillaUIInfo *self)
{
    s32 i;

    for (i = 0; i < UIINFO_MODES; i++)
        self->lists[i] = NULL;
    self->mode = -1;
    self->category = -1;
    self->track = -1;
    self->raceType = -1;
    self->settings = NULL;
    self->laps = 2;
    self->limit = 2;
    self->fixedLimit = 2;
    self->champClass = 1;
    memset(self->courses, 0, sizeof(self->courses));
    return self;
}

/* 0x002f5500 (128 B) */
QuadzillaUIInfo *QuadzillaUIInfo_dtor(QuadzillaUIInfo *self, short flag)
{
    s32 i;

    if (self != NULL) {
        for (i = 0; i < UIINFO_MODES; i++)
            Mem_FreeUntagged(self->lists[i]);
        self->settings = NULL;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002f5580 (836 B) the eight lists made from the tables */
void QuadzillaUIInfo_Build(QuadzillaUIInfo *self, QuadzillaSettings *settings)
{
    s32 i;

    self->settings = settings;
    s32 mode0[9] = { 5, 4, 6, 7, 0, 1, 3, 2, 8 };          /* (initialisers at 0x00408950 on) */
    s32 mode1[7] = { 5, 4, 6, 7, 0, 1, 8 };
    s32 mode7[8] = { 5, 4, 6, 7, 0, 1, 0xf, 8 };
    s32 mode2[2] = { 3, 2 };
    s32 mode3[4] = { 0xa, 0xb, 9, 0xc };
    s32 mode4[8] = { 5, 4, 6, 7, 0, 1, 3, 2 };
    s32 mode5[1] = { 0xd };
    s32 mode6[1] = { 0xe };

    for (i = 0; i < UIINFO_MODES; i++) {
        switch (i) {
        case 0:
            self->counts[i] = 9;
            self->lists[i] = (s32 *)Mem_Alloc(0x24, kFile, 126);
            memcpy(self->lists[i], mode0, 0x24);
            break;
        case 1:
            self->counts[i] = 7;
            self->lists[i] = (s32 *)Mem_Alloc(0x1c, kFile, 131);
            memcpy(self->lists[i], mode1, 0x1c);
            break;
        case 2:
            self->counts[i] = 2;
            self->lists[i] = (s32 *)Mem_Alloc(8, kFile, 136);
            memcpy(self->lists[i], mode2, 8);
            break;
        case 3:
            self->counts[i] = 4;
            self->lists[i] = (s32 *)Mem_Alloc(0x10, kFile, 141);
            memcpy(self->lists[i], mode3, 0x10);
            break;
        case 4:
            self->counts[i] = 8;
            self->lists[i] = (s32 *)Mem_Alloc(0x20, kFile, 146);
            memcpy(self->lists[i], mode4, 0x20);
            break;
        case 5:
            self->counts[i] = 1;
            self->lists[i] = (s32 *)Mem_Alloc(4, kFile, 151);
            memcpy(self->lists[i], mode5, 4);
            break;
        case 6:
            self->counts[i] = 1;
            self->lists[i] = (s32 *)Mem_Alloc(4, kFile, 156);
            memcpy(self->lists[i], mode6, 4);
            break;
        case 7:
            self->counts[i] = 8;
            self->lists[i] = (s32 *)Mem_Alloc(0x20, kFile, 161);
            memcpy(self->lists[i], mode7, 0x20);
            break;
        }
    }
}

/* 0x002f58d0 (172 B) mode's list (force: again): its first category with
   tracks, its first track and race type (online the second in mode 2),
   2 laps, a 2 minute limit, class 1 */
void QuadzillaUIInfo_SetMode(QuadzillaUIInfo *self, s32 mode, s32 force)
{

    if (!(!force && self->mode == mode)) {
        self->mode = mode;
        self->category = 0;
        if (QuadzillaUIInfo_GetCategory(self).trackCount == 0)
            QuadzillaUIInfo_NextCategory(self);
        self->track = 0;
        self->raceType = 0;
        if (GAME()->settings->network && mode == 2)
            self->raceType = 1;
        self->laps = 2;
        self->limit = 2;
        self->fixedLimit = 2;
        self->champClass = 1;
    }
}

/* 0x002f5980 (96 B) the category picked */
EventCategory QuadzillaUIInfo_GetCategory(QuadzillaUIInfo *self)
{
    return self->settings->categories[self->lists[self->mode][self->category]];
}

/* 0x002f59e0 (8 B) */
s32 QuadzillaUIInfo_CategoryIndex(QuadzillaUIInfo *self)
{
    return self->category;
}

/* 0x002f59f0 (112 B) category picked from the list (past its end when
   not in it); the first track and race type */
void QuadzillaUIInfo_SetCategory(QuadzillaUIInfo *self, s32 category)
{
    s32 i = 0;
    s32 found = 0;

    while (!found && i < self->counts[self->mode]) {
        if (category == self->lists[self->mode][i])
            found = 1;
        else
            i++;
    }
    self->category = i;
    self->track = 0;
    self->raceType = 0;
}

/* 0x002f5a60 (140 B) the next category with tracks */
void QuadzillaUIInfo_NextCategory(QuadzillaUIInfo *self)
{
    s32 start = self->category;

    do {
        self->category++;
        if (self->category == self->counts[self->mode])
            self->category = 0;
    } while (QuadzillaUIInfo_GetCategory(self).trackCount == 0 && self->category != start);
    self->track = 0;
    self->raceType = 0;
}

/* 0x002f5af0 (148 B) the previous category with tracks */
void QuadzillaUIInfo_PrevCategory(QuadzillaUIInfo *self)
{
    s32 start = self->category;

    do {
        self->category--;
        if (self->category < 0)
            self->category = self->counts[self->mode] - 1;
    } while (QuadzillaUIInfo_GetCategory(self).trackCount == 0 && self->category != start);
    self->track = 0;
    self->raceType = 0;
}

/* 0x002f5b90 (120 B) the track picked */
TrackInfo QuadzillaUIInfo_GetTrack(QuadzillaUIInfo *self)
{
    return QuadzillaUIInfo_GetCategory(self).tracks[self->track];
}

/* 0x002f5c10 (8 B) */
s32 QuadzillaUIInfo_TrackIndex(QuadzillaUIInfo *self)
{
    return self->track;
}

/* 0x002f5c20 (8 B) */
void QuadzillaUIInfo_SetTrackIndex(QuadzillaUIInfo *self, s32 i)
{
    self->track = i;
}

/* 0x002f5c30 (84 B) */
void QuadzillaUIInfo_NextTrack(QuadzillaUIInfo *self)
{
    s32 track;

    self->track++;
    track = self->track;
    if (track == QuadzillaUIInfo_GetCategory(self).trackCount)
        self->track = 0;
}

/* 0x002f5c90 (76 B) */
void QuadzillaUIInfo_PrevTrack(QuadzillaUIInfo *self)
{

    self->track--;
    if (self->track < 0) {
        self->track = QuadzillaUIInfo_GetCategory(self).trackCount - 1;
    }
}

/* 0x002f5ce0 (60 B) the race type picked */
s32 QuadzillaUIInfo_RaceType(QuadzillaUIInfo *self)
{

    return QuadzillaUIInfo_GetCategory(self).raceTypes[self->raceType];
}

/* 0x002f5d20 (132 B) type picked if the category has it */
void QuadzillaUIInfo_SetRaceType(QuadzillaUIInfo *self, s32 type)
{
    s32 start;
    s32 found;

    if (!(type == QuadzillaUIInfo_RaceType(self))) {
        start = self->raceType;
    found = 0;
    do {
        QuadzillaUIInfo_NextRaceType(self);
        if (type == QuadzillaUIInfo_RaceType(self))
            found = 1;
    } while (!found && self->raceType != start);
    }
}

/* 0x002f5db0 (84 B) */
void QuadzillaUIInfo_NextRaceType(QuadzillaUIInfo *self)
{
    s32 type;

    self->raceType++;
    type = self->raceType;
    if (type == QuadzillaUIInfo_GetCategory(self).raceTypeCount)
        self->raceType = 0;
}

/* 0x002f5e10 (76 B) */
void QuadzillaUIInfo_PrevRaceType(QuadzillaUIInfo *self)
{

    self->raceType--;
    if (self->raceType < 0) {
        self->raceType = QuadzillaUIInfo_GetCategory(self).raceTypeCount - 1;
    }
}

/* 0x002f5e60 (160 B) the laps, 0 where they don't count (the freestyle,
   the games, race types 1, 2 and 6) */
s32 QuadzillaUIInfo_Laps(QuadzillaUIInfo *self)
{
    s32 has = 1;
    s32 type;

    switch (QuadzillaUIInfo_Category(self)) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 0xf:
        switch (QuadzillaUIInfo_RaceType(self)) {
        case 2:
        case 1:
        case 6:
            has = 0;
            break;
        }
        break;
    case 2:
    case 3:
    case 9:
    case 0xa:
    case 0xb:
    case 0xc:
    case 0xd:
    case 0xe:
        has = 0;
        break;
    }
    return has ? self->laps : 0;
}

/* 0x002f5f00 (100 B) laps (2 .. 20) where they count */
void QuadzillaUIInfo_SetLaps(QuadzillaUIInfo *self, s32 laps)
{
    if (QuadzillaUIInfo_Laps(self) != 0) {
        self->laps = laps;
        if (20 < self->laps)
            self->laps = 20;
        if (self->laps < 2)
            self->laps = 2;
    }
}

/* 0x002f5f70 (76 B) */
void QuadzillaUIInfo_NextLaps(QuadzillaUIInfo *self)
{
    if (QuadzillaUIInfo_Laps(self) != 0) {
        self->laps++;
        if (20 < self->laps)
            self->laps = 2;
    }
}

/* 0x002f5fc0 (76 B) */
void QuadzillaUIInfo_PrevLaps(QuadzillaUIInfo *self)
{
    if (QuadzillaUIInfo_Laps(self) != 0) {
        self->laps--;
        if (self->laps < 2)
            self->laps = 20;
    }
}

/* 0x002f6010 (80 B) the time limit picked, else the race type's, else 0 */
s32 QuadzillaUIInfo_Limit(QuadzillaUIInfo *self)
{
    if (QuadzillaUIInfo_HasLimit(self))
        return self->limit;
    if (QuadzillaUIInfo_HasFixedLimit(self))
        return self->fixedLimit;
    return 0;
}

/* 0x002f6060 (68 B) */
void QuadzillaUIInfo_SetLimit(QuadzillaUIInfo *self, s32 limit)
{
    if (QuadzillaUIInfo_HasLimit(self))
        self->limit = limit;
    else
        self->fixedLimit = limit;
}

/* 0x002f60b0 (224 B) 2 .. 20 minutes; the freestyle's race type 3 only
   2 or none (-1) */
void QuadzillaUIInfo_NextLimit(QuadzillaUIInfo *self)
{
    s32 category;
    s32 type;

    if (!(!QuadzillaUIInfo_HasLimit(self))) {
        category = QuadzillaUIInfo_Category(self);
        switch (category) {
        case 2:
        case 3:
                type = QuadzillaUIInfo_RaceType(self);
                switch (type) {
                case 3:
                    if (self->limit == 2)
                        self->limit = -1;
                    else
                        self->limit = 2;
                    break;
                case 4:
                    self->limit++;
                    if (20 < self->limit)
                        self->limit = 2;
                    break;
                }
            break;
        default:
                self->limit++;
                if (20 < self->limit)
                    self->limit = 2;
            break;
        }
    }
}

/* 0x002f6190 (224 B) */
void QuadzillaUIInfo_PrevLimit(QuadzillaUIInfo *self)
{
    s32 category;
    s32 type;

    if (!(!QuadzillaUIInfo_HasLimit(self))) {
        category = QuadzillaUIInfo_Category(self);
        switch (category) {
        case 2:
        case 3:
                type = QuadzillaUIInfo_RaceType(self);
                switch (type) {
                case 3:
                    if (self->limit == 2)
                        self->limit = -1;
                    else
                        self->limit = 2;
                    break;
                case 4:
                    self->limit--;
                    if (self->limit < 2)
                        self->limit = 20;
                    break;
                }
            break;
        default:
                self->limit--;
                if (self->limit < 2)
                    self->limit = 20;
            break;
        }
    }
}

/* 0x002f6270 (172 B) the games (categories 9 .. 0xc) and the freestyle's
   race types 3 and 4 have a limit picked */
int QuadzillaUIInfo_HasLimit(QuadzillaUIInfo *self)
{
    s32 r = 0;
    s32 category = QuadzillaUIInfo_Category(self);

    switch (category) {
    case 2:
    case 3:
        switch (QuadzillaUIInfo_RaceType(self)) {
        case 3:
        case 4:
            r = 1;
            break;
        }
        break;
    case 0xc:
    case 9:
    case 0xa:
    case 0xb:
        r = 1;
        break;
    }
    return r;
}

/* 0x002f6320 (148 B) category 0xc (2) and the freestyle's race type 6
   (-2) set the limit themselves */
int QuadzillaUIInfo_HasFixedLimit(QuadzillaUIInfo *self)
{
    int r = 0;

    switch (QuadzillaUIInfo_Category(self)) {
    case 2:
    case 3:
        switch (QuadzillaUIInfo_RaceType(self)) {
        case 6:
            r = 1;
            self->fixedLimit = -2;
            break;
        }
        break;
    case 0xc:
        r = 1;
        self->fixedLimit = 2;
        break;
    }
    return r;
}

/* 0x002f63c0 (224 B) the class picked, for the races (categories 0 .. 8,
   0xf, race types 0, 1, 3); else 0 */
s32 QuadzillaUIInfo_ChampClass(QuadzillaUIInfo *self)
{
    int r = 0;

    switch (QuadzillaUIInfo_Category(self)) {
    case 0:
    case 1:
    case 4:
    case 5:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 0xf:
        switch (QuadzillaUIInfo_RaceType(self)) {
        case 0:
        case 1:
        case 3:
            r = 1;
            break;
        }
        break;
    }
    return r ? self->champClass : 0;
}

/* 0x002f64a0 (76 B) class 2 is the hard difficulty (3), else normal (2;
   another class leaves a register's value, as the original) */
s32 QuadzillaUIInfo_Difficulty(QuadzillaUIInfo *self)
{
    s32 d;

    switch (QuadzillaUIInfo_ChampClass(self)) {
    case 0:
        d = 2;
        break;
    case 1:
        d = 2;
        break;
    case 2:
        d = 3;
        break;
    }
    return d;
}

/* 0x002f64f0 (88 B) */
void QuadzillaUIInfo_ToggleClass(QuadzillaUIInfo *self)
{
    s32 c = QuadzillaUIInfo_ChampClass(self);

    switch (c) {
    case 0:
        break;
    case 1:
        self->champClass = 2;
        break;
    case 2:
        self->champClass = 1;
        break;
    }
}

/* 0x002f6550 (88 B) the same */
void QuadzillaUIInfo_ToggleClass2(QuadzillaUIInfo *self)
{
    s32 c = QuadzillaUIInfo_ChampClass(self);

    switch (c) {
    case 0:
        break;
    case 1:
        self->champClass = 2;
        break;
    case 2:
        self->champClass = 1;
        break;
    }
}

/* 0x002f65b0 (36 B) the category picked (the settings' index) */
s32 QuadzillaUIInfo_Category(QuadzillaUIInfo *self)
{
    return self->lists[self->mode][self->category];
}

/* 0x002f65e0 (236 B) the category's event (EVENT_*) and objective kind
   (the freestyle's 1, else -1) */
void QuadzillaUIInfo_GetEventType(QuadzillaUIInfo *self, s32 *eventType, s32 *objective)
{
    *objective = -1;
    switch (QuadzillaUIInfo_Category(self)) {
    case 0:
        *eventType = EVENT_SHORT_ENDURO;
        break;
    case 1:
        *eventType = EVENT_LONG_ENDURO;
        break;
    case 4:
    case 5:
        *eventType = EVENT_NATIONAL;
        break;
    case 8:
        *eventType = EVENT_STADIUM;
        break;
    case 6:
    case 7:
        *eventType = EVENT_SUPERCROSS;
        break;
    case 0xd:
        *eventType = EVENT_TRAINING;
        break;
    case 9:
        *eventType = EVENT_KING_OF_THE_HILL;
        break;
    case 0xa:
        *eventType = EVENT_TAG;
        break;
    case 0xb:
        *eventType = EVENT_HOCKEY;
        break;
    case 0xc:
        *eventType = EVENT_TREASURE_HUNT;
        break;
    case 0xe:
    case 0xf:
        *eventType = EVENT_LONG_ENDURO;
        break;
    case 2:
    case 3:
        *eventType = EVENT_OBJECTIVE;
        *objective = 1;
        break;
    }
}

/* 0x002f66d0 (72 B) the courses saved for track */
s32 QuadzillaUIInfo_SavedCourses(QuadzillaUIInfo *self, s32 track)
{
    s32 n = 0;
    s32 i;

    for (i = 0; i < UIINFO_COURSES; i++) {
        if (self->courses[track][i].used > 0)
            n++;
    }
    return n;
}

/* 0x002f6720 (36 B) */
int QuadzillaUIInfo_HasCourse(QuadzillaUIInfo *self, s32 track, s32 i)
{
    return 0 < self->courses[track][i].used;
}

/* 0x002f6750 (280 B) the picks kept in the settings (an event's memory),
   with the category's and the track's names */
void QuadzillaUIInfo_SaveSelection(QuadzillaUIInfo *self)
{

    self->settings->uiMode = self->mode;
    self->settings->uiCategory = self->category;
    self->settings->trackIndex = self->track;
    self->settings->uiState[UISTATE_RACE_TYPE] = self->raceType;
    self->settings->uiState[UISTATE_LAPS] = self->laps;
    self->settings->champClass = self->champClass;
    self->settings->uiState[UISTATE_LIMIT] = self->limit;
    self->settings->uiState[UISTATE_FIXED_LIMIT] = self->fixedLimit;
    self->settings->results[0] = Mem_AllocTemp(strlen(QuadzillaUIInfo_GetCategory(self).name) + 1, kFile, 759);
    strcpy((char *)self->settings->results[0], QuadzillaUIInfo_GetCategory(self).name);
    self->settings->results[1] = Mem_AllocTemp(strlen(QuadzillaUIInfo_GetTrack(self).name) + 1, kFile, 762);
    strcpy((char *)self->settings->results[1], QuadzillaUIInfo_GetTrack(self).name);
}

/* 0x002f6870 (100 B) the picks back from the settings */
void QuadzillaUIInfo_RestoreSelection(QuadzillaUIInfo *self)
{
    self->mode = self->settings->uiMode;
    self->category = self->settings->uiCategory;
    self->track = self->settings->trackIndex;
    self->raceType = self->settings->uiState[UISTATE_RACE_TYPE];
    self->laps = self->settings->uiState[UISTATE_LAPS];
    self->champClass = self->settings->champClass;
    self->limit = self->settings->uiState[UISTATE_LIMIT];
    self->fixedLimit = self->settings->uiState[UISTATE_FIXED_LIMIT];
}

/* the network's packed selection (8 B): a word of bit fields, then the
   two limits */
struct NetSelection {
    u32 ranking : 5;            /* bits 0-4 */
    u32 category : 5;           /* bits 5-9 */
    u32 track : 5;              /* bits 10-14 */
    u32 raceType : 5;           /* bits 15-19 */
    u32 laps : 5;               /* bits 20-24 */
    u32 champClass : 2;         /* bits 25-26 */
    u32 locked : 1;             /* bit 27: the host's track not open */
    u16 limit;              /* +4 */
    u16 fixedLimit;         /* +6 */
};

/* 0x002f68e0 (224 B) a peer's packed selection taken; whether anything
   changed */
int QuadzillaUIInfo_ReadSelection(QuadzillaUIInfo *self, const u8 *in)
{
    const NetSelection *sel = (const NetSelection *)in;
    int changed = 0;

    if (sel != NULL) {
        if (self->category != sel->category) {
            self->category = sel->category;
            changed = 1;
        }
        if (self->track != sel->track) {
            self->track = sel->track;
            changed = 1;
        }
        if (self->raceType != sel->raceType) {
            self->raceType = sel->raceType;
            changed = 1;
        }
        if (self->laps != sel->laps) {
            self->laps = sel->laps;
            changed = 1;
        }
        if (self->champClass != sel->champClass) {
            self->champClass = sel->champClass;
            changed = 1;
        }
        if (self->limit != sel->limit) {
            self->limit = sel->limit;
            changed = 1;
        }
        if (self->fixedLimit != sel->fixedLimit) {
            self->fixedLimit = sel->fixedLimit;
            changed = 1;
        }
    }
    return changed;
}

/* 0x002f69c0 (428 B) the selection packed for the peers, with the
   results page's kind and whether the first profile has the track (or its
   category) still locked */
void QuadzillaUIInfo_WriteSelection(QuadzillaUIInfo *self, u8 *out)
{
    QuadzillaGame *game;
    NetSelection *sel = (NetSelection *)out;

    if (sel != NULL) {
        sel->ranking = QS_RANKING(self->settings);
        sel->category = self->category;
        sel->track = self->track;
        sel->raceType = self->raceType;
        sel->laps = self->laps;
        sel->champClass = self->champClass;
        sel->limit = self->limit;
        sel->fixedLimit = self->fixedLimit;
        /* the game is read once after the category and kept for the two
           info reads that follow */
        sel->locked =
            !(game = GAME())->settings->profiles[0]
                 ->events[QuadzillaUIInfo_Category(GAME()->uiInfo)]
                 .tracks[QuadzillaUIInfo_TrackIndex(game->uiInfo)] ||
            !GAME()->settings->profiles[0]->events[QuadzillaUIInfo_Category(game->uiInfo)].open;
    }
}

/* ---- QuadInfo ---- */

/* 0x002f6b70 (36 B) */
QuadInfo *QuadInfo_ctor(QuadInfo *self)
{
    s32 i;

    for (i = 0; i < 4; i++)
        self->selection[i] = 0;
    self->entries = NULL;
    self->count = 0;
    self->settings = NULL;
    return self;
}

/* 0x002f6ba0 (108 B) */
QuadInfo *QuadInfo_dtor(QuadInfo *self, short flag)
{
    if (self != NULL) {
        QuadInfo_ReleaseTextures(self);
        if (self->entries != NULL) {
            Mem_FreeUntagged(self->entries);
            self->entries = NULL;
        }
        self->settings = NULL;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002f6c10 (8 B) */
void QuadInfo_Load(QuadInfo *self, QuadzillaSettings *settings)
{
    self->settings = settings;
    QuadInfo_Parse(self);
}

/* 0x002f6c20 (52 B) */
void QuadInfo_Next(QuadInfo *self, s32 pad)
{
    self->selection[pad]++;
    if (self->selection[pad] == self->count)
        self->selection[pad] = 0;
}

/* 0x002f6c60 (52 B) */
void QuadInfo_Prev(QuadInfo *self, s32 pad)
{
    self->selection[pad]--;
    if (self->selection[pad] < 0)
        self->selection[pad] = self->count - 1;
}

/* 0x002f6ca0 (80 B) pad's quad */
QuadEntry QuadInfo_GetEntry(QuadInfo *self, s32 pad)
{
    return self->entries[self->selection[pad]];
}

/* 0x002f6cf0 (24 B) pad's quad set; how far it moved */
s32 QuadInfo_Select(QuadInfo *self, s32 pad, s32 quad)
{
    s32 d = quad - self->selection[pad];

    self->selection[pad] = quad;
    return d;
}

/* 0x002f6d10 (56 B) the pro quads are the two before the last */
int QuadInfo_IsPro(QuadInfo *self, s32 pad)
{
    return self->selection[pad] == self->count - 2 || self->selection[pad] == self->count - 3;
}

/* 0x002f6d50 (32 B) */
int QuadInfo_IsLast(QuadInfo *self, s32 pad)
{
    return self->selection[pad] == self->count - 1;
}

/* 0x002f6d70 (16 B) */
s32 QuadInfo_Selection(QuadInfo *self, s32 pad)
{
    return self->selection[pad];
}

/* 0x002f6d80 (80 B) the entry of the settings' quad (its "IngameID"); -1 */
s32 QuadInfo_IndexOf(QuadInfo *self, s32 quad)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->entries[i].index == quad)
            return i;
    }
    return -1;
}

/* 0x002f6dd0 (748 B) "ui\frontend\uiQuad.txt": "General"'s "NumQuads"
   and "DefaultQuad_P<n>", then each "Quad<n>" */
void QuadInfo_Parse(QuadInfo *self)
{
    char key[0x20];
    char section[0x28];
    s32 v;
    float f;
    void *p;
    s32 i;
    ParameterBlock *pb;

    pb = (__typeof__(pb))Mem_New(0x440, kFile, 960);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    ParameterBlock_Open(pb, "ui\\frontend\\uiQuad.txt", 0);
    ParameterBlock_SelectSection(pb, "General");
    ParameterBlock_GetInt(pb, "NumQuads", 0, &self->count);
    self->entries = (QuadEntry *)Mem_Alloc(self->count * sizeof(QuadEntry), kFile, 969);
    for (i = 0; i < 4; i++) {
        snprintf(key, 0x20, "DefaultQuad_P%d", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &v);
        self->selection[i] = v - 1;
    }
    for (i = 0; i < self->count; i++) {
        snprintf(section, 0x20, "Quad%d", i + 1);
        ParameterBlock_SelectSection(pb, section);
        ParameterBlock_GetText(pb, "SLT", self->entries[i].name, 0x40);
        ParameterBlock_GetText(pb, "MpSLT", self->entries[i].mpName, 0x40);
        ParameterBlock_GetText(pb, "Name", self->entries[i].title, 0x40);
        ParameterBlock_GetText(pb, "Image", self->entries[i].image, 0x40);
        ParameterBlock_GetInt(pb, "Access", 0, &v);
        self->entries[i].access = v;
        ParameterBlock_GetInt(pb, "IngameID", 1, &v);
        self->entries[i].index = (s8)v;
        ParameterBlock_GetFloat(pb, "Engine_Range", 1.0f, &f);
        self->entries[i].offsets[0] = f;
        ParameterBlock_GetFloat(pb, "Traction_Range", 1.0f, &f);
        self->entries[i].offsets[1] = f;
        ParameterBlock_GetFloat(pb, "Suspension_Range", 1.0f, &f);
        self->entries[i].offsets[2] = f;
        ParameterBlock_GetInt(pb, "Points", 0, &v);
        self->entries[i].price = v;
    }
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
}

/* 0x002f70c0 (512 B) each quad's picture ("ui\frontend\textures\<image>"),
   its small one ("<image>_m", not held) and its label ("multi_<SLT>"
   without the extension) */
void QuadInfo_LoadTextures(QuadInfo *self)
{
    char name[0x110];
    s32 i;

    for (i = 0; i < self->count; i++) {
        snprintf(name, 0x104, "ui\\frontend\\textures\\%s", self->entries[i].image);
        self->entries[i].material = NamedTable_FindIndex(g_materialTable, name, 1);
        NAMEDTABLE_ACQUIRE_P(g_materialTable, self->entries[i].material, g_defaultShaderParams);
        snprintf(name, 0x104, "ui\\frontend\\textures\\%s_m", self->entries[i].image);
        self->entries[i].smallMaterial = NamedTable_FindIndex(g_materialTable, name, 1);
        snprintf(name, 0x104, "ui\\frontend\\textures\\multi_%s", self->entries[i].name);
        CutExtension(name);
        self->entries[i].labelMaterial = NamedTable_FindIndex(g_materialTable, name, 1);
        NAMEDTABLE_ACQUIRE_P(g_materialTable, self->entries[i].labelMaterial, g_defaultShaderParams);
    }
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
}

/* 0x002f72c0 (136 B) the pictures and labels let go */
void QuadInfo_ReleaseTextures(QuadInfo *self)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        NamedTable_Release(g_materialTable, self->entries[i].labelMaterial);
        NamedTable_Release(g_materialTable, self->entries[i].material);
    }
}

/* 0x002f7350 (52 B) the pads' picks kept in the settings */
void QuadInfo_SaveSelection(QuadInfo *self)
{
    s32 i;

    for (i = 0; i < 4; i++)
        self->settings->padQuad[i] = self->selection[i];
}

/* 0x002f7390 (52 B) */
void QuadInfo_RestoreSelection(QuadInfo *self)
{
    s32 i;

    for (i = 0; i < 4; i++)
        self->selection[i] = self->settings->padQuad[i];
}

/* 0x002f73d0 (72 B) quads 8 .. 0xb are rewards (never sold) */
int QuadInfo_IsReward(QuadInfo *self, s32 pad)
{
    s32 s = self->selection[pad];

    if (s == 8 || (u32)(s - 9) <= 1 || s == 0xb)
        return 1;
    return 0;
}

/* ---- RideInfo ---- */

/* 0x002f7420 (220 B) nothing read; men riders */
RideInfo *RideInfo_ctor(RideInfo *self)
{
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++) {
        for (k = 0; k < RIDE_PARTS; k++) {
            self->pads[i].selection[k] = 0;
            self->pads[i].defaults[k] = 0;
            self->pads[i].changed[k] = 0;
        }
        self->pads[i].male = 1;
        self->pads[i].field_60 = 0;
        self->pads[i].field_64 = 0;
    }
    for (k = 0; k < RIDE_PARTS; k++) {
        self->parts[k].count = 0;
        self->parts[k].items = NULL;
    }
    for (k = 0; k < RIDE_PARTS; k++)
        self->materials[k] = NULL;
    return self;
}

/* 0x002f7500 (164 B) */
RideInfo *RideInfo_dtor(RideInfo *self, short flag)
{
    s32 k;

    if (self != NULL) {
        RideInfo_ReleaseTextures(self);
        for (k = 0; k < RIDE_PARTS; k++) {
            if (self->parts[k].items != NULL) {
                Mem_FreeUntagged(self->parts[k].items);
                self->parts[k].items = NULL;
            }
        }
        self->settings = NULL;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002f75b0 (8 B) */
void RideInfo_Load(RideInfo *self, QuadzillaSettings *settings)
{
    self->settings = settings;
    RideInfo_Parse(self);
}

/* 0x002f75c0 (100 B) */
void RideInfo_NextItem(RideInfo *self, s32 pad, s32 part)
{

    self->pads[pad].changed[part] = 1;
    self->pads[pad].selection[part]++;
    if (self->pads[pad].selection[part] >= self->parts[part].count)
        self->pads[pad].selection[part] = 0;
}

/* 0x002f7630 (100 B) */
void RideInfo_PrevItem(RideInfo *self, s32 pad, s32 part)
{

    self->pads[pad].changed[part] = 1;
    self->pads[pad].selection[part]--;
    if (self->pads[pad].selection[part] < 0)
        self->pads[pad].selection[part] = self->parts[part].count - 1;
}

/* 0x002f76a0 (64 B) */
void RideInfo_Set(RideInfo *self, s32 pad, s32 part, s32 item)
{

    if (item != self->pads[pad].selection[part]) {
        self->pads[pad].changed[part] = 1;
        self->pads[pad].selection[part] = item;
    }
}

/* 0x002f76e0 (124 B) pad's item of part */
RideItem RideInfo_GetItem(RideInfo *self, s32 pad, s32 part)
{
    return self->parts[part].items[self->pads[pad].selection[part]];
}

/* 0x002f7760 (40 B) */
s32 RideInfo_Selection(RideInfo *self, s32 pad, s32 part)
{
    return self->pads[pad].selection[part];
}

/* 0x002f7790 (40 B) */
s32 RideInfo_Default(RideInfo *self, s32 pad, s32 part)
{
    return self->pads[pad].defaults[part];
}

/* 0x002f77c0 (40 B) */
s32 RideInfo_Changed(RideInfo *self, s32 pad, s32 part)
{
    return self->pads[pad].changed[part];
}

/* 0x002f77f0 (40 B) */
void RideInfo_ClearChanged(RideInfo *self, s32 pad, s32 part)
{
    self->pads[pad].changed[part] = 0;
}

/* 0x002f7820 (48 B) */
void RideInfo_ToggleMale(RideInfo *self, s32 pad)
{
    self->pads[pad].male = !self->pads[pad].male;
}

/* 0x002f7850 (32 B) */
s32 RideInfo_IsMale(RideInfo *self, s32 pad)
{
    return self->pads[pad].male;
}

/* the parts' sections, in RideInfo's order */
static const char *const s_partSections[RIDE_PARTS] = {
    "Helmets", "Shirts", "Gloves", "Boots", "Goggles", "Pants", "Sleeves",
};

/* 0x002f7870 (1356 B) "ui\frontend\uiRider.txt": each part's "NumItems"
   items ("Texture_<n>", "Name_<n>", "Access_<n>", "Flags_<n>",
   "Image_<n>", "Points_<n>"; the different images counted) and the pads'
   "DefaultItem_P<n>" */
void RideInfo_Parse(RideInfo *self)
{
    char texture[0x110];
    char key[0x20];
    char section[0x20];
    char lastIcon[0x4c];
    s32 k;
    s32 idx;
    s32 icons;
    s32 j;
    s32 i;
    s32 found;
    ParameterBlock *pb;
    s32 v;

    pb = (__typeof__(pb))Mem_New(0x440, kFile, 1224);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    ParameterBlock_Open(pb, "ui\\frontend\\uiRider.txt", 0);
    for (k = 0; k < RIDE_PARTS; k++) {
        switch (k) {
        case 2:
            snprintf(section, 0x20, "%s", "Gloves");
            idx = 2;
            break;
        case 1:
            snprintf(section, 0x20, "%s", "Shirts");
            idx = 1;
            break;
        case 6:
            snprintf(section, 0x20, "%s", "Sleeves");
            idx = 6;
            break;
        case 5:
            snprintf(section, 0x20, "%s", "Pants");
            idx = 5;
            break;
        case 4:
            snprintf(section, 0x20, "%s", "Goggles");
            idx = 4;
            break;
        case 3:
            snprintf(section, 0x20, "%s", "Boots");
            idx = 3;
            break;
        case 0:
            snprintf(section, 0x20, "%s", "Helmets");
            idx = 0;
            break;
        }
        ParameterBlock_SelectSection(pb, section);
        ParameterBlock_GetInt(pb, "NumItems", 0, &self->parts[idx].count);
        self->parts[idx].items = (RideItem *)Mem_Alloc(self->parts[idx].count * sizeof(RideItem), kFile, 1267);
        icons = 0;
        strcpy(lastIcon, "");
        for (i = 0; i < self->parts[idx].count; i++) {
            snprintf(key, 0x20, "Texture_%d", i + 1);
            ParameterBlock_GetText(pb, key, texture, -1);
            self->parts[idx].items[i].material = NamedTable_FindIndex(g_materialTable, texture, 1);
            strcpy(self->parts[idx].items[i].name, texture);
            snprintf(key, 0x20, "Name_%d", i + 1);
            ParameterBlock_GetText(pb, key, self->parts[idx].items[i].title, -1);
            snprintf(key, 0x20, "Access_%d", i + 1);
            ParameterBlock_GetInt(pb, key, 0, &self->parts[idx].items[i].access);
            snprintf(key, 0x20, "Flags_%d", i + 1);
            ParameterBlock_GetInt(pb, key, 0, (s32 *)&self->parts[idx].items[i].dark);
            snprintf(key, 0x20, "Image_%d", i + 1);
            ParameterBlock_GetText(pb, key, self->parts[idx].items[i].icon, -1);
            if (stricmp(self->parts[idx].items[i].icon, lastIcon) != 0) {
                found = 0;
                for (j = i - 1; j >= 0; j--) {
                    if (stricmp(self->parts[idx].items[i].icon, self->parts[idx].items[j].icon) == 0) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    icons++;
                    strcpy(lastIcon, self->parts[idx].items[i].icon);
                }
            }
            snprintf(key, 0x20, "Points_%d", i + 1);
            ParameterBlock_GetInt(pb, key, 0, &self->parts[idx].items[i].price);
        }
        self->parts[idx].iconCount = icons;
        for (i = 0; i < 4; i++) {
            snprintf(key, 0x20, "DefaultItem_P%d", i + 1);
            ParameterBlock_GetInt(pb, key, 1, &v);
            self->pads[i].defaults[idx] = v - 1;
            self->pads[i].selection[idx] = self->pads[i].defaults[idx];
            self->pads[i].changed[idx] = 1;
        }
    }
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
}

/* 0x002f7dc0 (1276 B) once: each part's items' materials, and its
   different icons' ("<the texture's directory><image>", held) with their
   small ones ("..._m"); the items of one image share them */
void RideInfo_LoadTextures(RideInfo *self)
{
    char saved[0x110];
    char lastIcon[0x40];
    char path[0x110];
    s32 k;
    s32 swizzle;
    s32 prevIcon;
    s32 prevSmall;
    s32 icons;
    s32 j;
    s32 found;
    s32 i;

    if (self->materials[0] != NULL)
        return;
    strcpy(saved, g_texturePath);
    strcpy(g_texturePath, "");
    swizzle = g_texSwizzle8;
    g_texSwizzle8 = 0;
    for (k = 0; k < RIDE_PARTS; k++) {
        self->materials[k] = (s32 *)Mem_Alloc((self->parts[k].count + self->parts[k].iconCount) * 4, kFile, 1348);
        for (i = 0; i < self->parts[k].count; i++) {
            self->materials[k][i] = NamedTable_FindIndex(g_materialTable, self->parts[k].items[i].name, 1);
            NAMEDTABLE_ACQUIRE(g_materialTable, self->materials[k][i], g_dat_00408360);
        }
        prevIcon = -1;
        prevSmall = -1;
        icons = 0;
        strcpy(lastIcon, "");
        for (i = 0; i < self->parts[k].count; i++) {
            if (stricmp(self->parts[k].items[i].icon, lastIcon) != 0) {
                found = 0;
                for (j = i - 1; j >= 0; j--) {
                    if (stricmp(self->parts[k].items[i].icon, self->parts[k].items[j].icon) == 0) {
                        found = 1;
                        self->parts[k].items[i].iconMaterial = self->parts[k].items[j].iconMaterial;
                        self->parts[k].items[i].smallIcon = self->parts[k].items[j].smallIcon;
                        break;
                    }
                }
                if (found)
                    continue;
                icons++;
                strcpy(lastIcon, self->parts[k].items[i].icon);
                strcpy(path, self->parts[k].items[i].name);
                strcpy(FilePart(path), lastIcon);
                self->materials[k][self->parts[k].count - 1 + icons] = NamedTable_FindIndex(g_materialTable, path, 1);
                self->parts[k].items[i].iconMaterial = self->materials[k][self->parts[k].count - 1 + icons];
                prevIcon = self->parts[k].items[i].iconMaterial;
                NAMEDTABLE_ACQUIRE_P(g_materialTable, self->materials[k][self->parts[k].count - 1 + icons], g_defaultShaderParams);
                strcpy(path, self->parts[k].items[i].name);
                strcpy(FilePart(path), lastIcon);
                strcat(path, "_m");
                self->parts[k].items[i].smallIcon = NamedTable_FindIndex(g_materialTable, path, 1);
                prevSmall = self->parts[k].items[i].smallIcon;
            } else {
                self->parts[k].items[i].iconMaterial = prevIcon;
                self->parts[k].items[i].smallIcon = prevSmall;
            }
        }
    }
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    g_texSwizzle8 = swizzle;
    strcpy(g_texturePath, saved);
}

/* 0x002f82c0 (208 B) the items' and icons' materials let go (the id
   tables freed, not cleared, as the original) */
void RideInfo_ReleaseTextures(RideInfo *self)
{
    s32 k;
    s32 i;

    for (k = 0; k < RIDE_PARTS; k++) {
        for (i = 0; i < self->parts[k].count + self->parts[k].iconCount; i++)
            NamedTable_Release(g_materialTable, self->materials[k][i]);
        if (self->materials[k] != NULL)
            Mem_FreeUntagged(self->materials[k]);
    }
}

/* 0x002f8390 (180 B) the pads' picks kept in the settings */
void RideInfo_SaveSelection(RideInfo *self)
{
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++) {
        self->settings->padMale[i] = self->pads[i].male;
        for (k = 0; k < RIDE_PARTS; k++)
            self->settings->padRiderTextures[i][k] = self->pads[i].selection[k];
    }
}

/* 0x002f8450 (180 B) */
void RideInfo_RestoreSelection(RideInfo *self)
{
    s32 i;
    s32 k;

    for (i = 0; i < 4; i++) {
        self->pads[i].male = self->settings->padMale[i];
        for (k = 0; k < RIDE_PARTS; k++)
            self->pads[i].selection[k] = self->settings->padRiderTextures[i][k];
    }
}

/* 0x002f8510 (228 B) the reward gear (never sold): the shirts', pants'
   and sleeves' items 0x12 .. 0x15, the helmets' 0x13 .. 0x16 */
int RideInfo_IsReward(RideInfo *self, s32 pad, s32 part)
{
    s32 s;

    if (part == 1 || part == 6 || part == 5) {
        s = self->pads[pad].selection[part] + 1;
        if (s == 0x13 || (u32)(s - 0x14) <= 1 || s == 0x16)
            return 1;
    }
    if (part == 0) {
        s = self->pads[pad].selection[part] + 1;
        if (s == 0x14 || (u32)(s - 0x15) <= 1 || s == 0x17)
            return 1;
    }
    return 0;
}

/* 0x002f8600 (72 B) */
int RideInfo_IsLast(RideInfo *self, s32 pad, s32 part)
{
    return self->parts[part].count - 1 == self->pads[pad].selection[part];
}

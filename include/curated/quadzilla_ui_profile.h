/* quadzilla_ui_profile.h - a player's profile (TU QuadzillaUIProfile.cpp,
 * 0x320d80-0x32576f), for the curated TUs: QuadzillaUIProfile, what a
 * memory card save holds - the name and pad, the totals, each event
 * category's track records and championships (the five racers' points,
 * the round, the quads, the medals), the gear, quads and tracks opened, the
 * options; the points earned and spent; the personal bests announced.
 */
#ifndef CURATED_QUADZILLA_UI_PROFILE_H
#define CURATED_QUADZILLA_UI_PROFILE_H

#include "curated/game_object.h"        /* ContainerList */

struct GhostSlot;

#define PROFILE_QUADS           0x1a    /* the quads a profile counts */
#define PROFILE_CATEGORIES      0x10
#define PROFILE_RIDE_PARTS      7
#define PROFILE_RACERS          5       /* a championship's */

/* a race track's record (0x94 B; a category's records, two a track: the
   amateur's then the pro's) */
typedef struct ProfileRaceRecord {
    s32         races;              /* +0x00 */
    s32         wins;               /* +0x04 */
    s32         byQuad[PROFILE_QUADS]; /* +0x08 the quad it was won on (1) */
    float       bestLaps[3];        /* +0x70 the three best laps (FLT_MAX) */
    float       bestRaces[3];       /* +0x7c the three best races */
    float       bestAir;            /* +0x88 the longest jump (ft) */
    s32         bestCombo;          /* +0x8c */
    s32         bestStunt;          /* +0x90 */
} ProfileRaceRecord;

/* an objective track's record (0x28 B; the freestyle categories') */
typedef struct ProfileObjectiveRecord {
    u32         done;               /* +0x00 the objectives met (bits) */
    float       bestAir;            /* +0x04 */
    s32         quad;               /* +0x08 the best score's */
    s32         bestScores[3];      /* +0x0c */
    s32         bestCombo;          /* +0x18 */
    s32         bestStunts[3];      /* +0x1c */
} ProfileObjectiveRecord;

/* an event category's championships and records (0x3c B) */
typedef struct ProfileCategory {
    ContainerList records;          /* +0x00 ProfileRaceRecord / ProfileObjectiveRecord * */
    u8          objectivesDone;     /* +0x14 the objectives met (the freestyle medals:
                                       18/24/30, the amateur's 24/30/36) */
    u8          pad15[3];
    u8         *points[2];          /* +0x18 the amateur's and the pro's championship:
                                       the five racers' points (the player first) */
    u8          round[2];           /* +0x20 the championship's round */
    u8          field_22[4];        /* +0x22 1 */
    u8          field_26[4];        /* +0x26 0xff */
    u8          field_2a[4];        /* +0x2a 0xff */
    u8          quads[2][PROFILE_RACERS]; /* +0x2e a racer's quad in the championship
                                             (0xff) */
    u8          medals[2];          /* +0x38 the best medal won (bits: 1 gold, 2 silver,
                                       4 bronze) */
    u8          pad3a[2];
} ProfileCategory;

/* the items of a ride part owned (8 B) */
typedef struct ProfileGear {
    u8          count;              /* +0x0 */
    u8          pad1[3];
    u8         *owned;              /* +0x4 [count] */
} ProfileGear;

/* an event category opened (0xc B) */
typedef struct ProfileEvent {
    u8          trackCount;         /* +0x0 */
    u8          open;               /* +0x1 */
    u8          pad2[2];
    u8         *tracks;             /* +0x4 [trackCount] a track open */
    u8          champOpen[2];       /* +0x8 the amateur's and the pro's championship */
    u8          pad0a[2];
} ProfileEvent;

/* QuadzillaUIProfile (0x6c8 B): settings->profiles[pad] */
typedef struct QuadzillaUIProfile {
    char        saveName[9];        /* +0x000 the save's */
    char        name[9];            /* +0x009 shown ("PLAYER<n>") */
    u8          racerNumber;        /* +0x012 the number on the quad (from 1) */
    u8          rideVariant;        /* +0x013 (1) */
    s32         races;              /* +0x014 */
    s32         wins;               /* +0x018 */
    float       bestAir;            /* +0x01c the longest jump */
    s32         bestObjective;      /* +0x020 */
    u8          bestCombo;          /* +0x024 */
    u8          pad25[3];
    s32         bestStunt;          /* +0x028 */
    s32         winsByQuad[PROFILE_QUADS]; /* +0x02c */
    s32         field_94[PROFILE_QUADS]; /* +0x094 */
    s32         field_fc[PROFILE_QUADS]; /* +0x0fc */
    s32         field_164[PROFILE_QUADS]; /* +0x164 */
    ProfileCategory categories[PROFILE_CATEGORIES]; /* +0x1cc */
    ProfileGear gear[PROFILE_RIDE_PARTS]; /* +0x58c a ride part's items owned */
    u8          quadCount;          /* +0x5c4 */
    u8          pad5c5[3];
    u8         *quads;              /* +0x5c8 [quadCount] a quad owned (the last: the old
                                       save's bonus) */
    ProfileEvent events[PROFILE_CATEGORIES]; /* +0x5cc */
    u8          ride[PROFILE_RIDE_PARTS]; /* +0x68c the gear worn */
    u8          quad;               /* +0x693 */
    s32         scheme;             /* +0x694 the control scheme (1) */
    s32         cameraMode;         /* +0x698 */
    s32         cameraPreset;       /* +0x69c */
    u8          cameraLock;         /* +0x6a0 */
    u8          vibration;          /* +0x6a1 (1) */
    u8          field_6a2;          /* +0x6a2 (1) */
    u8          pad6a3;
    s32         music;              /* +0x6a4 the volume (70) */
    s32         sfx;                /* +0x6a8 (90) */
    s32         soundMode;          /* +0x6ac (1) */
    u8          feet;               /* +0x6b0 (1; else metric) */
    u8          vegetation;         /* +0x6b1 (1) the records kept */
    u8          pad6b2[2];
    u32         songs;              /* +0x6b4 the jukebox's songs on (bits, the first
                                       highest) */
    s32         pointsEarned;       /* +0x6b8 */
    s32         points;             /* +0x6bc to spend */
    u8          unlockTotal;        /* +0x6c0 (201) */
    u8          unlocked;           /* +0x6c1 */
    u8          oldSave;            /* +0x6c2 an ATV Offroad Fury save found */
    u8          cardPort;           /* +0x6c3 the card it was saved to */
    u8          cardSlot;           /* +0x6c4 */
    u8          saved;              /* +0x6c5 (autosave) */
    u8          field_6c6;          /* +0x6c6 */
    u8          noOnline;           /* +0x6c7 (1) not saved or loaded yet */
} QuadzillaUIProfile;

#define PROFILE_AM              1       /* a championship class */
#define PROFILE_PRO             2
#define PROFILE_MEDAL_GOLD      1
#define PROFILE_MEDAL_SILVER    2
#define PROFILE_MEDAL_BRONZE    4
#define PROFILE_MEDAL_NONE      8

extern s32   g_champPoints[PROFILE_CATEGORIES][6]; /* 0x0040ff70 a category's medals' points: the
                                           amateur's gold, silver, bronze, the pro's */
extern s32   g_champRounds[PROFILE_CATEGORIES][2]; /* 0x004100f0 a category's rounds: the amateur's,
                                           the pro's */

u8    Ghost_Encode(s32 track, s32 category);                                    /* 0x00320d80 */
void  Ghost_Decode(s32 id, s32 *track, s32 *category);                          /* 0x00320d90 */
QuadzillaUIProfile *QuadzillaUIProfile_ctor(QuadzillaUIProfile *self);          /* 0x00320db0 */
ProfileCategory *ProfileCategory_dtor(ProfileCategory *self, short flag);       /* 0x00321b70 */
ProfileCategory *ProfileCategory_ctor(ProfileCategory *self);                   /* 0x00321bd0 */
QuadzillaUIProfile *QuadzillaUIProfile_dtor(QuadzillaUIProfile *self, short flag); /* 0x00321c00 */
void  Profile_AddRecord(QuadzillaUIProfile *self, s32 category, s32 track, s32 kind); /* 0x00321e80 */
s32  *Profile_FindRecord(QuadzillaUIProfile *self, s32 category, s32 track,
                         s32 champClass);                                       /* 0x00321ff0 */
void  Profile_SaveRecord(QuadzillaUIProfile *self, s32 kind, s32 won, s32 finished,
                         s32 *record, s32 quad);                                /* 0x00322080 */
void  Profile_SetRide(QuadzillaUIProfile *self, u8 part, u8 item);              /* 0x00322290 */
void  Profile_SetQuad(QuadzillaUIProfile *self, u8 quad);                       /* 0x003222a0 */
void  Profile_AddChampPoints(QuadzillaUIProfile *self, s32 category, s32 champClass,
                             s32 *points);                                      /* 0x003222b0 */
u8    Profile_ChampMedal(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322440 */
void  Profile_AwardMedal(QuadzillaUIProfile *self, s32 medal, s32 category,
                         s32 champClass);                                       /* 0x00322650 */
u8    Profile_ChampRound(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322be0 */
u8    Profile_ChampRounds(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322c20 */
u8    Profile_ChampResult(QuadzillaUIProfile *self, s32 category, s32 champClass,
                          s32 *points);                                         /* 0x00322c60 */
u8   *Profile_ChampPoints(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322d40 */
s32   Profile_ChampPlaceNeeded(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322d80 */
s32   Profile_ChampPointsNeeded(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322e00 */
s32   Profile_ChampPointsTarget(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322ed0 */
void  Profile_ResetChamp(QuadzillaUIProfile *self, s32 category, s32 champClass); /* 0x00322f70 */
void  Profile_ResetRounds(QuadzillaUIProfile *self, s32 category);              /* 0x00323010 */
u8    Profile_ObjectiveMedal(QuadzillaUIProfile *self, s32 category, u32 mask); /* 0x003230f0 */
void  Profile_AddPoints(QuadzillaUIProfile *self, s32 points, s32 quad);        /* 0x00323440 */
int   Profile_SpendPoints(QuadzillaUIProfile *self, s32 points);                /* 0x00323480 */
int   Profile_SetChampQuad(QuadzillaUIProfile *self, s32 category, s32 champClass, s32 racer,
                           s32 quad);                                           /* 0x003234b0 */
u32   Profile_GetChampQuad(QuadzillaUIProfile *self, s32 category, s32 champClass,
                           s32 racer);                                          /* 0x00323530 */
void  Profile_UnlockGear(QuadzillaUIProfile *self, s32 part, s32 item);         /* 0x00323580 */
void  Profile_UnlockQuad(QuadzillaUIProfile *self, s32 quad);                   /* 0x003235e0 */
void  Profile_UnlockTrack(QuadzillaUIProfile *self, s32 event, s32 track);      /* 0x00323640 */
void  Profile_UnlockEvent(QuadzillaUIProfile *self, s32 event);                 /* 0x00323850 */
void  Profile_WinCup(QuadzillaUIProfile *self, s32 event, s32 cup);             /* 0x003238a0 */
void  QuadzillaUIProfile_OldSaveFound(QuadzillaUIProfile *self);                /* 0x003238f0 */
void  Profile_AddUnlocked(QuadzillaUIProfile *self, s8 n);                      /* 0x00323a00 */
float Profile_Completion(QuadzillaUIProfile *self);                             /* 0x00323a20 */
int   QuadzillaUIProfile_HasBonusQuad(QuadzillaUIProfile *self);                     /* 0x00323aa0 */
u8    Profile_BonusTrackOpen(QuadzillaUIProfile *self);                             /* 0x00323ac0 */
void  Profile_Write(QuadzillaUIProfile *self, u8 *out, s32 a2, s32 *size);      /* 0x00323ae0 */
void  Profile_Read(QuadzillaUIProfile *self, const u8 *in, s32 size);                 /* 0x00324130 */
int   Profile_GetGhosts(QuadzillaUIProfile *self, struct GhostSlot *out);       /* 0x00324860 */
s32   Profile_FavoriteQuad(QuadzillaUIProfile *self);                           /* 0x00324970 */
int   Profile_CheckLap(QuadzillaUIProfile *self, float time, s32 *record,
                       s32 quad, s32 announce, s32 racer);                      /* 0x003249c0 */
int   Profile_CheckRace(QuadzillaUIProfile *self, float time, s32 *record,
                        s32 quad, s32 announce, s32 racer);                     /* 0x00324b40 */
int   Profile_CheckAir(QuadzillaUIProfile *self, float air, s32 *record,
                       s32 quad, s32 announce, s32 racer);                      /* 0x00324cc0 */
int   Profile_CheckCombo(QuadzillaUIProfile *self, ProfileRaceRecord *rec, s32 combo,
                         s32 quad, s32 announce, s32 racer);                    /* 0x00324e60 */
int   Profile_CheckStunt(QuadzillaUIProfile *self, ProfileRaceRecord *rec, s32 points,
                         s32 quad, s32 announce, s32 racer);                    /* 0x00324f50 */
int   Profile_CheckObjPoints(QuadzillaUIProfile *self, ProfileObjectiveRecord *rec,
                             s32 points, s32 quad, u8 announce, s32 racer);    /* 0x00325030 */
int   Profile_CheckObjAir(QuadzillaUIProfile *self, float air, s32 *record,
                          s32 quad, s32 announce, s32 racer);                   /* 0x003251b0 */
int   Profile_CheckObjCombo(QuadzillaUIProfile *self, ProfileObjectiveRecord *rec,
                            s32 combo, s32 quad, s32 announce, s32 racer);      /* 0x00325330 */
int   Profile_CheckObjStunt(QuadzillaUIProfile *self, ProfileObjectiveRecord *rec,
                            s32 points, s32 quad, s32 announce, s32 racer);     /* 0x00325410 */
ContainerList *ContainerList_Record_ctor(ContainerList *self);                  /* 0x00325580 */
int   ContainerList_Record_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x003255b0 */
int   ContainerList_Record_Add(ContainerList *self, void *item);                /* 0x00325630 */
void *ContainerList_Record_Get(ContainerList *self, s32 i);                     /* 0x003256b0 */
int   ContainerList_Record_Grow(ContainerList *self, s32 capacity);             /* 0x003256d0 */

#endif /* CURATED_QUADZILLA_UI_PROFILE_H */

/* quadzilla_ui_info.h - the front end's selections (TU QuadzillaUIInfo.cpp,
 * 0x2f5470-0x2f864f), for the curated TUs: QuadzillaUIInfo (the event
 * category, track, race type, laps, time limit and class picked, and the
 * user courses), QuadInfo (the quads of "ui\frontend\uiQuad.txt" and each
 * pad's pick) and RideInfo (the rider's gear of "ui\frontend\uiRider.txt"
 * and each pad's picks). The game keeps one of each (QuadzillaGame's
 * uiInfo, quadInfo, rideInfo); the settings keep a copy across an event.
 */
#ifndef CURATED_QUADZILLA_UI_INFO_H
#define CURATED_QUADZILLA_UI_INFO_H

#include "curated/quadzilla_settings.h" /* QuadzillaSettings, EventCategory, TrackInfo */

/* ---- QuadzillaUIInfo ---- */

/* a track's user course (0x33c B; the enduro editor's) */
typedef struct UICourse {
    u8          pad0[0x18];
    s32         used;               /* +0x18 > 0: a course saved */
    u8          data[0x320];        /* +0x1c */
} UICourse;

#define UIINFO_MODES            8
#define UIINFO_COURSE_TRACKS    8
#define UIINFO_COURSES          3

/* QuadzillaUIInfo (0x4e04 B): mode picks a list of categories (the
   settings' EventCategory indices) */
typedef struct QuadzillaUIInfo {
    s32         mode;               /* +0x00 the list in use (-1) */
    s32         category;           /* +0x04 its index in the list (-1) */
    s32         track;              /* +0x08 the category's (-1) */
    s32         raceType;           /* +0x0c an index into the category's raceTypes (-1) */
    QuadzillaSettings *settings;    /* +0x10 Build's */
    s32         laps;               /* +0x14 2 .. 20 (2) */
    s32         champClass;         /* +0x18 1 or 2 (1) */
    s32         limit;              /* +0x1c minutes, 2 .. 20 or -1 none (2) */
    s32         fixedLimit;         /* +0x20 a limit the race type sets (2; -2) */
    s32        *lists[UIINFO_MODES]; /* +0x24 each mode's categories */
    s32         counts[UIINFO_MODES]; /* +0x44 */
    UICourse    courses[UIINFO_COURSE_TRACKS][UIINFO_COURSES]; /* +0x64 */
} QuadzillaUIInfo;

QuadzillaUIInfo *QuadzillaUIInfo_ctor(QuadzillaUIInfo *self);                   /* 0x002f5470 */
QuadzillaUIInfo *QuadzillaUIInfo_dtor(QuadzillaUIInfo *self, short flag);       /* 0x002f5500 */
void  QuadzillaUIInfo_Build(QuadzillaUIInfo *self, QuadzillaSettings *settings); /* 0x002f5580 */
void  QuadzillaUIInfo_SetMode(QuadzillaUIInfo *self, s32 mode, s32 force);      /* 0x002f58d0 */
EventCategory QuadzillaUIInfo_GetCategory(QuadzillaUIInfo *self);   /* 0x002f5980 */
s32   QuadzillaUIInfo_CategoryIndex(QuadzillaUIInfo *self);                     /* 0x002f59e0 */
void  QuadzillaUIInfo_SetCategory(QuadzillaUIInfo *self, s32 category);         /* 0x002f59f0 */
void  QuadzillaUIInfo_NextCategory(QuadzillaUIInfo *self);                      /* 0x002f5a60 */
void  QuadzillaUIInfo_PrevCategory(QuadzillaUIInfo *self);                      /* 0x002f5af0 */
TrackInfo QuadzillaUIInfo_GetTrack(QuadzillaUIInfo *self);          /* 0x002f5b90 */
s32   QuadzillaUIInfo_TrackIndex(QuadzillaUIInfo *self);                        /* 0x002f5c10 */
void  QuadzillaUIInfo_SetTrackIndex(QuadzillaUIInfo *self, s32 i);              /* 0x002f5c20 */
void  QuadzillaUIInfo_NextTrack(QuadzillaUIInfo *self);                         /* 0x002f5c30 */
void  QuadzillaUIInfo_PrevTrack(QuadzillaUIInfo *self);                         /* 0x002f5c90 */
s32   QuadzillaUIInfo_RaceType(QuadzillaUIInfo *self);                          /* 0x002f5ce0 */
void  QuadzillaUIInfo_SetRaceType(QuadzillaUIInfo *self, s32 type);             /* 0x002f5d20 */
void  QuadzillaUIInfo_NextRaceType(QuadzillaUIInfo *self);                      /* 0x002f5db0 */
void  QuadzillaUIInfo_PrevRaceType(QuadzillaUIInfo *self);                      /* 0x002f5e10 */
s32   QuadzillaUIInfo_Laps(QuadzillaUIInfo *self);                              /* 0x002f5e60 */
void  QuadzillaUIInfo_SetLaps(QuadzillaUIInfo *self, s32 laps);                 /* 0x002f5f00 */
void  QuadzillaUIInfo_NextLaps(QuadzillaUIInfo *self);                          /* 0x002f5f70 */
void  QuadzillaUIInfo_PrevLaps(QuadzillaUIInfo *self);                          /* 0x002f5fc0 */
s32   QuadzillaUIInfo_Limit(QuadzillaUIInfo *self);                             /* 0x002f6010 */
void  QuadzillaUIInfo_SetLimit(QuadzillaUIInfo *self, s32 limit);               /* 0x002f6060 */
void  QuadzillaUIInfo_NextLimit(QuadzillaUIInfo *self);                         /* 0x002f60b0 */
void  QuadzillaUIInfo_PrevLimit(QuadzillaUIInfo *self);                         /* 0x002f6190 */
int   QuadzillaUIInfo_HasLimit(QuadzillaUIInfo *self);                          /* 0x002f6270 */
int   QuadzillaUIInfo_HasFixedLimit(QuadzillaUIInfo *self);                     /* 0x002f6320 */
s32   QuadzillaUIInfo_ChampClass(QuadzillaUIInfo *self);                        /* 0x002f63c0 */
s32   QuadzillaUIInfo_Difficulty(QuadzillaUIInfo *self);                        /* 0x002f64a0 */
void  QuadzillaUIInfo_ToggleClass(QuadzillaUIInfo *self);                       /* 0x002f64f0 */
void  QuadzillaUIInfo_ToggleClass2(QuadzillaUIInfo *self);                      /* 0x002f6550 */
s32   QuadzillaUIInfo_Category(QuadzillaUIInfo *self);                          /* 0x002f65b0 */
void  QuadzillaUIInfo_GetEventType(QuadzillaUIInfo *self, s32 *eventType, s32 *objective); /* 0x002f65e0 */
s32   QuadzillaUIInfo_SavedCourses(QuadzillaUIInfo *self, s32 track);           /* 0x002f66d0 */
int   QuadzillaUIInfo_HasCourse(QuadzillaUIInfo *self, s32 track, s32 i);       /* 0x002f6720 */
void  QuadzillaUIInfo_SaveSelection(QuadzillaUIInfo *self);                     /* 0x002f6750 */
void  QuadzillaUIInfo_RestoreSelection(QuadzillaUIInfo *self);                  /* 0x002f6870 */
int   QuadzillaUIInfo_ReadSelection(QuadzillaUIInfo *self, const u8 *in);       /* 0x002f68e0 */
void  QuadzillaUIInfo_WriteSelection(QuadzillaUIInfo *self, u8 *out);           /* 0x002f69c0 */

/* ---- QuadInfo ---- */

/* a quad (0x124 B; "Quad<n>" of uiQuad.txt; QuadInfo_GetEntry's copy) */
typedef struct QuadEntry {
    char        name[0x40];         /* +0x000 "SLT": its pack in "ui\Resource\quad\" */
    char        mpName[0x40];       /* +0x040 "MpSLT": the multiplayer pack */
    char        title[0x40];        /* +0x080 "Name": shown */
    char        image[0x40];        /* +0x0c0 "Image": its picture */
    s32         access;             /* +0x100 "Access" */
    s8          index;              /* +0x104 "IngameID": the settings' quad, its profile
                                       slots' (the tuning's) */
    u8          pad105[3];
    float       offsets[3];         /* +0x108 "Engine_Range", "Traction_Range",
                                       "Suspension_Range": its sliders' places (x 75 pixels) */
    s32         price;              /* +0x114 "Points": the store's */
    s32         material;           /* +0x118 its picture's ("ui\frontend\textures\<image>") */
    s32         smallMaterial;      /* +0x11c "<image>_m" (the multi page's) */
    s32         labelMaterial;      /* +0x120 "multi_<SLT>" (the multi page's labels) */
} QuadEntry;

/* QuadInfo (0x1c B) */
typedef struct QuadInfo {
    s32         count;              /* +0x00 "NumQuads" */
    QuadEntry  *entries;            /* +0x04 [count] */
    s32         selection[4];       /* +0x08 a pad's ("DefaultQuad_P<n>" - 1) */
    QuadzillaSettings *settings;    /* +0x18 Load's */
} QuadInfo;

QuadInfo *QuadInfo_ctor(QuadInfo *self);                                        /* 0x002f6b70 */
QuadInfo *QuadInfo_dtor(QuadInfo *self, short flag);                            /* 0x002f6ba0 */
void  QuadInfo_Load(QuadInfo *self, QuadzillaSettings *settings);               /* 0x002f6c10 */
void  QuadInfo_Next(QuadInfo *self, s32 pad);                                   /* 0x002f6c20 */
void  QuadInfo_Prev(QuadInfo *self, s32 pad);                                   /* 0x002f6c60 */
QuadEntry QuadInfo_GetEntry(QuadInfo *self, s32 pad);               /* 0x002f6ca0 */
s32   QuadInfo_Select(QuadInfo *self, s32 pad, s32 quad);                       /* 0x002f6cf0 */
int   QuadInfo_IsPro(QuadInfo *self, s32 pad);                                  /* 0x002f6d10 */
int   QuadInfo_IsLast(QuadInfo *self, s32 pad);                                 /* 0x002f6d50 */
s32   QuadInfo_Selection(QuadInfo *self, s32 pad);                              /* 0x002f6d70 */
s32   QuadInfo_IndexOf(QuadInfo *self, s32 quad);                               /* 0x002f6d80 */
void  QuadInfo_Parse(QuadInfo *self);                                           /* 0x002f6dd0 */
void  QuadInfo_LoadTextures(QuadInfo *self);                                    /* 0x002f70c0 */
void  QuadInfo_ReleaseTextures(QuadInfo *self);                                 /* 0x002f72c0 */
void  QuadInfo_SaveSelection(QuadInfo *self);                                   /* 0x002f7350 */
void  QuadInfo_RestoreSelection(QuadInfo *self);                                /* 0x002f7390 */
int   QuadInfo_IsReward(QuadInfo *self, s32 pad);                               /* 0x002f73d0 */

/* ---- RideInfo ---- */

#define RIDE_PARTS              7       /* helmets, shirts, gloves, boots, goggles, pants,
                                           sleeves */

/* a part's item (0xd8 B; RideInfo_GetItem's copy) */
typedef struct RideItem {
    char        name[0x40];         /* +0x00 "Texture_<n>": its material */
    char        title[0x40];        /* +0x40 "Name_<n>": shown */
    s32         access;             /* +0x80 "Access_<n>" */
    s32         material;           /* +0x84 the riders' part's */
    s32         iconMaterial;       /* +0x88 its icon's (shared by the items of one image) */
    s32         smallIcon;          /* +0x8c the multi page's icon's ("<image>_m"; -1 none) */
    union {                         /* +0x90 "Flags_<n>": an int (copied as a word), */
        s32     flags;
        s8      dark;               /* its low byte: the jersey's black name and number */
    };
    char        icon[0x40];         /* +0x94 "Image_<n>": the icon's texture */
    s32         price;              /* +0xd4 "Points_<n>": the store's */
} RideItem;

/* a pad's picks (0x68 B) */
typedef struct RidePad {
    s32         defaults[RIDE_PARTS]; /* +0x00 "DefaultItem_P<n>" - 1 */
    s32         selection[RIDE_PARTS]; /* +0x1c */
    s32         changed[RIDE_PARTS]; /* +0x38 */
    s32         male;               /* +0x54 the rider a man (1) */
    u8          pad58[8];
    u8          field_60;           /* +0x60 */
    u8          pad61[3];
    s32         field_64;           /* +0x64 */
} RidePad;

/* a part's items (0xc B) */
typedef struct RidePart {
    s32         count;              /* +0x0 "NumItems" */
    s32         iconCount;          /* +0x4 the different icons */
    RideItem   *items;              /* +0x8 [count] */
} RidePart;

/* RideInfo (0x214 B) */
typedef struct RideInfo {
    RidePad     pads[4];            /* +0x000 */
    QuadzillaSettings *settings;    /* +0x1a0 Load's */
    s32        *materials[RIDE_PARTS]; /* +0x1a4 a part's items' then its icons' ids
                                       (LoadTextures) */
    RidePart    parts[RIDE_PARTS];  /* +0x1c0 */
} RideInfo;

RideInfo *RideInfo_ctor(RideInfo *self);                                        /* 0x002f7420 */
RideInfo *RideInfo_dtor(RideInfo *self, short flag);                            /* 0x002f7500 */
void  RideInfo_Load(RideInfo *self, QuadzillaSettings *settings);               /* 0x002f75b0 */
void  RideInfo_NextItem(RideInfo *self, s32 pad, s32 part);                     /* 0x002f75c0 */
void  RideInfo_PrevItem(RideInfo *self, s32 pad, s32 part);                     /* 0x002f7630 */
void  RideInfo_Set(RideInfo *self, s32 pad, s32 part, s32 item);                /* 0x002f76a0 */
RideItem RideInfo_GetItem(RideInfo *self, s32 pad, s32 part);       /* 0x002f76e0 */
s32   RideInfo_Selection(RideInfo *self, s32 pad, s32 part);                    /* 0x002f7760 */
s32   RideInfo_Default(RideInfo *self, s32 pad, s32 part);                      /* 0x002f7790 */
s32   RideInfo_Changed(RideInfo *self, s32 pad, s32 part);                      /* 0x002f77c0 */
void  RideInfo_ClearChanged(RideInfo *self, s32 pad, s32 part);                 /* 0x002f77f0 */
void  RideInfo_ToggleMale(RideInfo *self, s32 pad);                             /* 0x002f7820 */
s32   RideInfo_IsMale(RideInfo *self, s32 pad);                                 /* 0x002f7850 */
void  RideInfo_Parse(RideInfo *self);                                           /* 0x002f7870 */
void  RideInfo_LoadTextures(RideInfo *self);                                    /* 0x002f7dc0 */
void  RideInfo_ReleaseTextures(RideInfo *self);                                 /* 0x002f82c0 */
void  RideInfo_SaveSelection(RideInfo *self);                                   /* 0x002f8390 */
void  RideInfo_RestoreSelection(RideInfo *self);                                /* 0x002f8450 */
int   RideInfo_IsReward(RideInfo *self, s32 pad, s32 part);                     /* 0x002f8510 */
int   RideInfo_IsLast(RideInfo *self, s32 pad, s32 part);                       /* 0x002f8600 */

/* the views the UI pages use */
#define QUADINFO_COUNT(qi)      (((QuadInfo *)(qi))->count)
#define QUADINFO_NAME(qi, i)    (((QuadInfo *)(qi))->entries[i].name)
#define RIDEINFO_COUNT(ri, part) (((RideInfo *)(ri))->parts[part].count)
#define RIDEINFO_ITEMS(ri, part) (((RideInfo *)(ri))->parts[part].items)

#endif /* CURATED_QUADZILLA_UI_INFO_H */

/* quadzilla_settings.h - the game's settings (TU QuadzillaSettings.cpp,
 * 0x21add0-0x22014f), for the curated TUs: QuadzillaSettings, what the
 * front end chose and the event reads - the event kind and its category,
 * the players and their pads, the racers' quads and riders, the tracks
 * (from "ui\frontend\Tracks.dat"), the profile and the memory card, the
 * network game's peers, the options. The one instance is QuadzillaGame's
 * settings (+0x298).
 */
#ifndef CURATED_QUADZILLA_SETTINGS_H
#define CURATED_QUADZILLA_SETTINGS_H

#include "curated/memory_card.h"        /* PSXMemoryCard */
#include "curated/quadzilla_ui_profile.h" /* QuadzillaUIProfile */
#include "curated/psx_render.h"         /* types */

/* a track of a category (0xd0 B; "<prefix><n>" in Tracks.dat) */
typedef struct TrackInfo {
    s32         points;             /* +0x00 "points" */
    s32         objectiveCount;     /* +0x04 "numPointObjectives" */
    s32        *objectivePoints;    /* +0x08 "pointObjective<n>" */
    char        scn[0x40];          /* +0x0c "scn" */
    char        name[0x40];         /* +0x4c "name" */
    s32         access;             /* +0x8c "access" */
    char        image[0x40];        /* +0x90 "image" */
} TrackInfo;

/* an event category (0x7c B): its tracks and race types */
typedef struct EventCategory {
    char        name[0x40];         /* +0x00 "Amateur Enduro", ... */
    char        picture[9];         /* +0x40 "...PictureResName" */
    u8          enabled;            /* +0x49 (not king of the hill, treasure hunt) */
    s32         field_4c;           /* +0x4c 500 */
    s32         trackCount;         /* +0x50 "Num...Tracks" */
    TrackInfo  *tracks;             /* +0x54 [trackCount] */
    s32         raceTypes[7];       /* +0x58 the race types its mask allows */
    s32         raceTypeCount;      /* +0x74 */
    u32         raceTypeMask;       /* +0x78 "...RaceTypeMask" */
} EventCategory;

#define CATEGORY_AM_ENDURO      0       /* "send" */
#define CATEGORY_PRO_ENDURO     1       /* "lend" */
#define CATEGORY_PRO_FREESTYLE  2       /* "spstunt" */
#define CATEGORY_AM_FREESTYLE   3       /* "unspstunt" */
#define CATEGORY_PRO_NATIONALS  4       /* "spnat" */
#define CATEGORY_AM_NATIONALS   5       /* "unspnat" */
#define CATEGORY_AM_SUPERCROSS  6       /* "amsx" */
#define CATEGORY_PRO_SUPERCROSS 7       /* "prosx" */
#define CATEGORY_SHORT_TRACKS   8       /* "st" */
#define CATEGORY_KING_OF_THE_HILL 9     /* "koth" */
#define CATEGORY_TAG            10      /* "tag" */
#define CATEGORY_HOCKEY         11      /* "hoc" */
#define CATEGORY_TREASURE_HUNT  12      /* "th" */
#define CATEGORY_TRAINING       13      /* "train" */
#define CATEGORY_WAYPOINT_EDITOR 14     /* "wpe" */
#define CATEGORY_USER_ENDURO    15      /* "wpe": the editor's tracks */

/* a network game's player (0x40 B) */
typedef struct NetPeer {
    s32         addrA;              /* +0x00 */
    s32         addrB;              /* +0x04 sorted by */
    s32         id;                 /* +0x08 its racer (the host 0) */
    s32         racerNumber;        /* +0x0c its profile's racer number */
    s32         ping;               /* +0x10 ms (NetCallback_PeerPing) */
    s32         used;               /* +0x14 */
    s32         host;               /* +0x18 it hosts */
    s32         field_1c;           /* +0x1c a flag every peer must have */
    s32         field_20;           /* +0x20 */
    char        name[0x10];         /* +0x24 */
    char        tag[9];             /* +0x34 "Unknown" (then 3 bytes of padding, not a member: a copy skips them) */
} NetPeer;

/* a front end page on the stack (0x14 B) */
typedef struct PageEntry {
    s32         id;                 /* +0x00 */
    s32         page;               /* +0x04 */
    s32         field_8;            /* +0x08 */
    s32         field_c;            /* +0x0c */
    s32         field_10;           /* +0x10 */
} PageEntry;

/* QuadzillaSettings (0x1de8 B) */
typedef struct QuadzillaSettings {
    s32         mode;               /* +0x000 0, 5 a race; 1 practice; 2 split screen */
    s32         eventType;          /* +0x004 EVENT_* */
    s32         category;           /* +0x008 CATEGORY_* */
    s32         objective;          /* +0x00c -1 none chosen */
    s32         players;            /* +0x010 the local players */
    s32         editing;            /* +0x014 the waypoint editor ("edit"): no race */
    u8          field_18;           /* +0x018 */
    u8          pad19[3];
    s32         field_1c;           /* +0x01c -1 */
    s32         field_20;           /* +0x020 */
    s32         field_24;           /* +0x024 */
    s32         field_28;           /* +0x028 */
    s32         field_2c;           /* +0x02c */
    char        field_30[9];        /* +0x030 "" */
    char        field_39[0xf];      /* +0x039 "" */
    s32         wpCount;            /* +0x048 the user enduro's waypoints (".way"'s header
                                       is +0x30 .. +0x4b) */
    float       waypoints[50][4];   /* +0x04c x, z, the heading's x, z */
    u8          field_36c;          /* +0x36c 1 */
    u8          keepResults;        /* +0x36d a championship's results kept past an event */
    u8          field_36e;          /* +0x36e */
    u8          pad36f;
    s32         aiRiders[5];        /* +0x370 a computer racer's rider ("AI<n>"; -1) */
    s32         riderTextures[5][7]; /* +0x384 a racer's: each part's texture */
    s32         riderMaterials[5][7]; /* +0x410 a racer's: each part's material */
    s32         field_49c;          /* +0x49c 0x18 */
    s32         field_4a0;          /* +0x4a0 0x17 */
    s32         hockeyRed[7];       /* +0x4a4 "Hockey_Red_Default" materials */
    s32         hockeyBlue[7];      /* +0x4c0 "Hockey_Blue_Default" */
    s32         maleDefault[7];     /* +0x4dc "Male_Default" */
    s32         femaleDefault[7];   /* +0x4f8 "Female_Default" */
    s32         quads[5];           /* +0x514 a racer's quad */
    s32         male[5];            /* +0x528 a racer's rider is a man (1) */
    s32         profileSlot;        /* +0x53c 1: the profile's (profiles[1]) */
    struct QuadzillaMemoryCard *memoryCard; /* +0x540 (0xf44 B; curated/quadzilla_memory_card.h) */
    struct QuadzillaUIProfile *profiles[4]; /* +0x544 a pad's QuadzillaUIProfile (0x6c8 B; [0] the
                                       main one) */
    u8          padUsed[4];         /* +0x554 a pad slot plays */
    u8          field_558;          /* +0x558 */
    u8          profileChanged;     /* +0x559 a card load changed it */
    u8          pad55a[2];
    s32         field_55c;          /* +0x55c */
    struct HallOfFame *hallOfFame;  /* +0x560 (0x1d4 B; curated/hall_of_fame.h) */
    float       speedScale;         /* +0x564 0.68 (1.08 with the profile's metric) */
    s32         teams[4];           /* +0x568 a pad's team (-1 none) */
    s32         laps;               /* +0x578 2 */
    float       timeLimit;          /* +0x57c 120 */
    s32         aiCount;            /* +0x580 the computer's racers (RacerCount) */
    char        track[0x80];        /* +0x584 "env01" */
    void       *results[3];         /* +0x604 [0] the category's name, [1] the track's
                                       (QuadzillaUIInfo_SaveSelection), [2] the
                                       championship's rounds */
    s32         difficulty;         /* +0x610 1 easy, 2 normal, 3 hard (-1) */
    s32         wrecks;             /* +0x614 the quads can wreck */
    s32         aggressiveAI;       /* +0x618 */
    s32         widescreen;         /* +0x61c 16:9 */
    s32         controlScheme[4];   /* +0x620 a pad's (1) */
    s32         cameraModes[4];     /* +0x630 a player's camera */
    s32         cameraPresets[4];   /* +0x640 */
    u8          field_650[4];       /* +0x650 */
    u8          vibration[4];       /* +0x654 a pad's */
    u8          pad658[0x1c];
    s32         vegetation;         /* +0x674 0: the quads ignore it */
    u8          pad678;
    u8          field_679;          /* +0x679 1 */
    u8          field_67a;          /* +0x67a 1 */
    char        playerNames[5][9];  /* +0x67b "PLAYER<n>" */
    s32         racerNumbers[5];    /* +0x6a8 from 1 */
    s8          field_6bc[5];       /* +0x6bc */
    u8          pad6c1[3];
    NetPeer     peers[3];           /* +0x6c4 the others in a network game */
    NetPeer     local;              /* +0x784 this console */
    u8          field_7c4;          /* +0x7c4 */
    u8          pad7c5[0xf];
    s32         field_7d4;          /* +0x7d4 */
    u8          network;            /* +0x7d8 a network game */
    u8          netFrozen;          /* +0x7d9 the peers' order kept */
    u8          netHost;            /* +0x7da */
    u8          field_7db;          /* +0x7db */
    float       tweakTires[5];      /* +0x7dc a racer's tweak levels */
    float       tweakEngine[5];     /* +0x7f0 */
    float       tweakSuspension[5]; /* +0x804 */
    s32         stats[3][26][5];    /* +0x818 */
    EventCategory categories[16];   /* +0xe30 */
    char        modeNames[7][0x40]; /* +0x15f0 "Single Race", ... */
    char        difficultyNames[3][0x40]; /* +0x17b0 "None", "Normal", "Expert" */
    s32         field_1870;         /* +0x1870 more racers (the network's) */
    struct QuadzillaCheats *cheats; /* +0x1874 (1 B) */
    s32         wheeliePoints;      /* +0x1878 wheelies score */
    s32         stopCam;            /* +0x187c the stop action replay camera */
    s32         allOutAI;           /* +0x1880 */
    s32         uiMode;             /* +0x1884 the front end's picks kept across an event
                                       (QuadzillaUIInfo_SaveSelection; -1) */
    s32         uiCategory;         /* +0x1888 (-1) */
    s32         trackIndex;         /* +0x188c the category's track (-1) */
    s32         champClass;         /* +0x1890 the championship's class */
    s32         uiState[4];         /* +0x1894 UISTATE_* (-1) */
    s32         padQuad[4];         /* +0x18a4 a pad's quad pick (QuadInfo's; -1) */
    s32         padRiderTextures[4][7]; /* +0x18b4 a pad's gear picks (RideInfo's; -1) */
    s32         padMale[4];         /* +0x1924 a pad's profile's rider is a man */
    u8          field_1934;         /* +0x1934 */
    u8          pad1935[3];
    PageEntry   pages[10];          /* +0x1938 the front end's way back */
    s32         pageCount;          /* +0x1a00 */
    u8          pagesPopped;        /* +0x1a04 */
    u8          backPending;        /* +0x1a05 the page to go back to popped already */
    u8          pad1a06[2];
    s32         field_1a08;         /* +0x1a08 */
    u8          field_1a0c[8];      /* +0x1a0c 0xff */
    u8          field_1a14;         /* +0x1a14 1 */
    u8          field_1a15;         /* +0x1a15 0xff */
    u8          pad1a16[2];
    PSXMemoryCard card;             /* +0x1a18 */
} QuadzillaSettings;

/* QuadzillaSettings.uiState */
#define UISTATE_LIMIT           0
#define UISTATE_FIXED_LIMIT     1
#define UISTATE_RACE_TYPE       2
#define UISTATE_LAPS            3

#define QS_RANKING(s)           ((s)->field_1a0c[5])    /* +0x1a11 the results page's kind */


QuadzillaSettings *QuadzillaSettings_ctor(QuadzillaSettings *self);             /* 0x0021add0 */
void  QuadzillaSettings_Init(QuadzillaSettings *self);                         /* 0x0021c040 */
s32   QuadzillaSettings_SaveVersion(QuadzillaSettings *self);                   /* 0x0021c0f0 */
s32   QuadzillaSettings_CardSlot(QuadzillaSettings *self, s32 port);           /* 0x0021c110 */
s32   QuadzillaSettings_CardSaveGhost(QuadzillaSettings *self, s32 a1, s32 port, s32 a3,
                                        s32 t0);                                /* 0x0021c140 */
s32   QuadzillaSettings_CardLoadGhost(QuadzillaSettings *self, s32 a1, s32 port, s32 a3,
                                        s32 t0);                                /* 0x0021c200 */
s32   QuadzillaSettings_CardSaveEnduros(QuadzillaSettings *self, s32 port, s32 a2, s32 a3, s32 t0); /* 0x0021c2b0 */
s32   QuadzillaSettings_CardLoadEnduros(QuadzillaSettings *self, s32 port, s32 a2);  /* 0x0021c370 */
s32   QuadzillaSettings_CardReadEnduros(QuadzillaSettings *self, s32 port, s32 a2, s32 a3); /* 0x0021c400 */
s32   QuadzillaSettings_CardSaveHallOfFame(QuadzillaSettings *self, s32 port, s32 a2); /* 0x0021c4a0 */
s32   QuadzillaSettings_CardLoadHallOfFame(QuadzillaSettings *self, s32 port);  /* 0x0021c540 */
s32   QuadzillaSettings_CardSaveProfile(QuadzillaSettings *self, s32 port, s32 a2);  /* 0x0021c5c0 */
s32   QuadzillaSettings_CardLoadProfile(QuadzillaSettings *self, s32 port, s32 a2);  /* 0x0021c660 */
s32   QuadzillaSettings_CardLoadPadProfile(QuadzillaSettings *self, s32 port, s32 a2, s32 a3); /* 0x0021c6f0 */
s32   QuadzillaSettings_CardCopy(QuadzillaSettings *self, s32 portA, s32 a2, s32 portB,
                                 s32 t0);                                       /* 0x0021c770 */
s32   QuadzillaSettings_CardDelete(QuadzillaSettings *self, s32 port, s32 slot, s32 reset); /* 0x0021c870 */
int   QuadzillaSettings_GetEventCode(QuadzillaSettings *self, char *out, s32 eventType); /* 0x0021ca20 */
void  QuadzillaSettings_GetTrackName(QuadzillaSettings *self, char *out, s32 size); /* 0x0021cbf0 */
void  QuadzillaSettings_LoadTracks(QuadzillaSettings *self);                   /* 0x0021cca0 */
void  QuadzillaSettings_GetTrackPath(QuadzillaSettings *self, char *out, s32 size,
                                     s32 eventType, s32 unused);                /* 0x0021d8b0 */
s32   QuadzillaSettings_RacerCount(QuadzillaSettings *self);                   /* 0x0021d9f0 */
u32   QuadzillaSettings_RacerFlags(QuadzillaSettings *self, s32 i);            /* 0x0021dab0 */
int   QuadzillaSettings_IsPro(QuadzillaSettings *self);                        /* 0x0021db00 */
void  QuadzillaSettings_LoadRiderTextures(QuadzillaSettings *self);            /* 0x0021db50 */
s32   QuadzillaSettings_FreePeer(QuadzillaSettings *self);                     /* 0x0021e010 */
NetPeer *QuadzillaSettings_FindPeer(QuadzillaSettings *self, s32 addrA, s32 addrB); /* 0x0021e070 */
NetPeer *QuadzillaSettings_Host(QuadzillaSettings *self);                      /* 0x0021e0d0 */
int   QuadzillaSettings_AddPeer(QuadzillaSettings *self, s32 addrA, s32 addrB, const char *name); /* 0x0021e120 */
void  QuadzillaSettings_SortPeers(QuadzillaSettings *self);                    /* 0x0021e1e0 */
int   QuadzillaSettings_RemovePeer(QuadzillaSettings *self, s32 addrA, s32 addrB, char *tag); /* 0x0021e890 */
void  QuadzillaSettings_ResetNetwork(QuadzillaSettings *self);                 /* 0x0021e960 */
s32   QuadzillaSettings_PeerCount(QuadzillaSettings *self);                    /* 0x0021ea60 */
void  QuadzillaSettings_FlagPeer(QuadzillaSettings *self, s32 addrA, s32 addrB); /* 0x0021eaa0 */
void  QuadzillaSettings_ClearPeerFlags(QuadzillaSettings *self);               /* 0x0021ead0 */
u32   QuadzillaSettings_AllPeersFlagged(QuadzillaSettings *self);              /* 0x0021eaf0 */
int   QuadzillaSettings_NetworkReady(QuadzillaSettings *self);                 /* 0x0021eb40 */
void  QuadzillaSettings_PushPage(QuadzillaSettings *self, const PageEntry *page); /* 0x0021eb50 */
s32   QuadzillaSettings_FindPage(QuadzillaSettings *self, s32 id);             /* 0x0021ebe0 */
void  QuadzillaSettings_PopPages(QuadzillaSettings *self, s32 n);              /* 0x0021ec30 */
void  QuadzillaSettings_ClearPages(QuadzillaSettings *self);                   /* 0x0021ec60 */
PageEntry QuadzillaSettings_PoppedPage(QuadzillaSettings *self); /* 0x0021ec70 */
void  QuadzillaSettings_BackPage(QuadzillaSettings *self, s32 *page, s32 *arg); /* 0x0021ecb0 */
int   QuadzillaSettings_SetResultsPage(QuadzillaSettings *self, s32 id);       /* 0x0021ed60 */
s32   QuadzillaSettings_PadIndex(QuadzillaSettings *self, s32 pad);            /* 0x0021ef20 */
void  QuadzillaSettings_ApplyControls(QuadzillaSettings *self, s32 pad, s32 scheme); /* 0x0021ef90 */
void  QuadzillaSettings_UnlockExtras(QuadzillaSettings *self);                 /* 0x0021f440 */
void  QuadzillaSettings_FindFreestyleTrack(QuadzillaSettings *self, const char *scn); /* 0x0021f5a0 */
void  QuadzillaSettings_PickOpponents(QuadzillaSettings *self);                /* 0x0021f680 */
void  QuadzillaSettings_SetSongs(QuadzillaSettings *self, u32 mask);           /* 0x0021ff20 */
void  QuadzillaSettings_ApplyProfile(QuadzillaSettings *self);                 /* 0x0021ffb0 */
int   QuadzillaSettings_CompareScores(const void *a, const void *b);           /* 0x00220100 */

#endif /* CURATED_QUADZILLA_SETTINGS_H */

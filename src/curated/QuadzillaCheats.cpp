/* QuadzillaCheats.cpp - curated reconstruction of the cheat codes' TU
 * (0x33e880-0x33f3cf, no asserts; the TU and class names are ours):
 * QuadzillaCheats, an empty object the settings keep (+0x1874) to try
 * the codes typed in the options: each unlocks part of the profile
 * (QuadzillaUIProfile) or toggles a setting, with a message.
 * CollisionList.cpp ends before it; PSXFileIO.cpp follows at 0x33f3d0.
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_game.h"     /* QuadzillaGame */
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_settings.h" /* Profile_Unlock* */
#include "curated/psx_video_card.h"     /* PSXVideoCard */
#include "curated/psx_render.h"         /* g_videoCard, g_gameConfig */

extern "C" int   stricmp(const char *a, const char *b);                             /* 0x0036f6b0 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern void  VideoCard_0016da40(VideoCard *self, s32 both);

/* QuadzillaUIProfile.cpp (the profile of the settings, +0x544) */

typedef struct QuadzillaCheats QuadzillaCheats; /* (1 B, no fields) */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define QS_S32(off)             (*(s32 *)((u8 *)GAME()->settings + (off)))
#define QS_PROFILE()            (GAME()->settings->profiles[0])
#define QS_WRECKS               0x614   /* the quads can wreck */
#define QS_AGGRESSIVE_AI        0x618
#define QS_WIDESCREEN           0x61c   /* the aspect ratio */
#define QS_WHEELIE_POINTS       0x1878  /* wheelies score */
#define QS_STOP_CAM             0x187c  /* the stop action replay camera */
#define QS_ALL_OUT_AI           0x1880
#define QS_TRACKS(event)        (*(s32 *)((u8 *)GAME()->settings + 0xe80 + (event) * 0x7c))  /* each event type's tracks
                                                                   (the last San Jacinto Isles) */
#define QUAD_COUNT()            (*(s32 *)GAME()->quadInfo)
#define GEAR_COUNT(type)        (*(s32 *)((u8 *)GAME()->rideInfo + 0x1c0 + (type) * 0xc))

#define EVENT_TYPES             0x10
#define GEAR_TYPES              7

/* the event types whose last track (San Jacinto Isles) is unlocked apart */
static inline int Cheats_HasIsle(s32 e)
{
    if (!(e == 15 || e == 14 || e == 12 || !(e != 10) || e == 9 || e == 8 || e == 3 || e == 1 ||
           e == 0 || e == 5))
        return 0;
    return 1;
}

/* 0x0033e880 (8 B) */
QuadzillaCheats *QuadzillaCheats_ctor(QuadzillaCheats *self)
{
    return self;
}

static void Cheats_UnlockQuads(QuadzillaCheats *self);
static void Cheats_UnlockTracks(QuadzillaCheats *self);
static void Cheats_UnlockGear(QuadzillaCheats *self);
static void Cheats_UnlockGames(QuadzillaCheats *self);
static void Cheats_WinCups(QuadzillaCheats *self);

/* 0x0033e890 (68 B) IGIVEUP: everything but the isles */
static void Cheats_UnlockAll(QuadzillaCheats *self)
{
    Cheats_UnlockQuads(self);
    Cheats_UnlockTracks(self);
    Cheats_UnlockGear(self);
    Cheats_UnlockGames(self);
    Cheats_WinCups(self);
}

/* 0x0033e8e0 (28 B) GIMMEPTS */
static void Cheats_AddPoints(QuadzillaCheats *self)
{
    (void)self;
    Profile_AddPoints(QS_PROFILE(), 1000, 0);
}

/* 0x0033e900 (116 B) SHOWROOM: the quads but the last */
static void Cheats_UnlockQuads(QuadzillaCheats *self)
{
    s32 n = QUAD_COUNT();
    s32 i;

    (void)self;
    for (i = 0; i < n - 1; i++)
        Profile_UnlockQuad(QS_PROFILE(), i);
}

/* the event types from first to end (exclusive): each one, and its tracks
   but the isles where it has them (inlined twice) */
static inline void Cheats_UnlockEvents(s32 first, s32 end)
{
    s32 t, e, n;

    for (e = first; e < end; e++) {
        n = QS_TRACKS(e);
        Profile_UnlockEvent(QS_PROFILE(), e);
        if (Cheats_HasIsle(e)) {
            for (t = 0; t < n - 1; t++)
                Profile_UnlockTrack(QS_PROFILE(), e, t);
        } else {
            for (t = 0; t < n; t++)
                Profile_UnlockTrack(QS_PROFILE(), e, t);
        }
    }
}

/* 0x0033e980 (300 B) TRLBLAZR: the racing event types (0-8) */
static void Cheats_UnlockTracks(QuadzillaCheats *self)
{
    s32 n, e, t;

    (void)self;
    for (e = 0; e <= 8; e++) {
        n = QS_TRACKS(e);
        Profile_UnlockEvent(QS_PROFILE(), e);
        switch (e) {
        case 5:
        case 0:
        case 1:
        case 3:
        case 8:
            for (t = 0; t < n - 1; t++)
                Profile_UnlockTrack(QS_PROFILE(), e, t);
            break;
        default:
            for (t = 0; t < n; t++)
                Profile_UnlockTrack(QS_PROFILE(), e, t);
            break;
        }
    }
}

/* 0x0033eab0 (164 B) THREADS: each type's gear but the last */
static void Cheats_UnlockGear(QuadzillaCheats *self)
{
    s32 n, type, i;

    (void)self;
    for (type = 0; type < GEAR_TYPES; type++) {
        n = GEAR_COUNT(type);
        for (i = 0; i < n - 1; i++)
            Profile_UnlockGear(QS_PROFILE(), type, i);
    }
}

/* 0x0033eb60 (316 B) GAMEON: the games (event types 9-12) */
static void Cheats_UnlockGames(QuadzillaCheats *self)
{
    s32 n, e, t;

    (void)self;
    for (e = 9; e <= 12; e++) {
        n = QS_TRACKS(e);
        Profile_UnlockEvent(QS_PROFILE(), e);
        switch (e) {
        case 9:
        case 0xa:
        case 0xc:
        case 0xe:
        case 0xf:
            for (t = 0; t < n - 1; t++)
                Profile_UnlockTrack(QS_PROFILE(), e, t);
            break;
        default:
            for (t = 0; t < n; t++)
                Profile_UnlockTrack(QS_PROFILE(), e, t);
            break;
        }
    }
}

/* 0x0033eca0 (104 B) GOLDCUPS: both cups of every event type */
static void Cheats_WinCups(QuadzillaCheats *self)
{
    s32 e;

    (void)self;
    for (e = 0; e < EVENT_TYPES; e++) {
        Profile_WinCup(QS_PROFILE(), e, 2);
        Profile_WinCup(QS_PROFILE(), e, 1);
    }
}

/* 0x0033ed10 (204 B) GABRIEL: the isles */
void Cheats_UnlockIsles(QuadzillaCheats *self)
{
    s32 e;
    s32 n;

    (void)self;
    for (e = 0; e < EVENT_TYPES; e++) {
        n = QS_TRACKS(e);
        switch (e) {
        case 5:
        case 0:
        case 1:
        case 3:
        case 8:
        case 9:
        case 10:
        case 12:
        case 14:
        case 15:
            Profile_UnlockTrack(QS_PROFILE(), e, n - 1);
            break;
        }
    }
}

/* a setting toggled, the message by its new state (inlined five times) */
static inline void Cheats_Toggle(s32 off, const char *on, const char *off_, char *msg, s32 size)
{
    if (QS_S32(off) != 0) {
        if (msg != NULL)
            strncpy(msg, off_, size);
    } else if (msg != NULL) {
        strncpy(msg, on, size);
    }
    QS_S32(off) = !(QS_S32(off) != 0);
}

/* the message, when wanted (inlined) */
static inline void Cheats_Say(const char *text, char *msg, s32 size)
{
    if (msg != NULL)
        strncpy(msg, text, size);
}

/* 0x0033ede0 (1520 B) the code (any case) applied, its message into msg
   (size chars at most) when given: 1, or 0 for no code */
int QuadzillaCheats_Enter(QuadzillaCheats *self, const char *code, char *msg, s32 size)
{
    if (stricmp(code, "GIMMEPTS") == 0) {
        Cheats_Say("Added 1,000 Profile Points!", msg, size);
        Cheats_AddPoints(self);
        return 1;
    }
    if (stricmp(code, "IGIVEUP") == 0) {
        Cheats_Say("Unlocked Everything!", msg, size);
        Cheats_UnlockAll(self);
        return 1;
    }
    if (stricmp(code, "SHOWROOM") == 0) {
        Cheats_Say("Unlocked All ATVs!", msg, size);
        Cheats_UnlockQuads(self);
        return 1;
    }
    if (stricmp(code, "TRLBLAZR") == 0) {
        Cheats_Say("Unlocked All Tracks!", msg, size);
        Cheats_UnlockTracks(self);
        return 1;
    }
    if (stricmp(code, "THREADS") == 0) {
        Cheats_Say("Unlocked All Equipment!", msg, size);
        Cheats_UnlockGear(self);
        return 1;
    }
    if (stricmp(code, "GAMEON") == 0) {
        Cheats_Say("Unlocked All Games!", msg, size);
        Cheats_UnlockGames(self);
        return 1;
    }
    if (stricmp(code, "GOLDCUPS") == 0) {
        Cheats_Say("Unlocked All Championship Events!", msg, size);
        Cheats_WinCups(self);
        return 1;
    }
    if (stricmp(code, "GABRIEL") == 0) {
        Cheats_Say("Unlocked San Jacinto Isles!", msg, size);
        Cheats_UnlockIsles(self);
        return 1;
    }
    if (stricmp(code, "WIDESCRN") == 0) {
        Cheats_Say("Switched Aspect Ratio!", msg, size);
        QS_S32(QS_WIDESCREEN) = !(QS_S32(QS_WIDESCREEN) != 0);
        return 1;
    }
    if (stricmp(code, "FLYPAPER") == 0) {
        Cheats_Toggle(QS_WRECKS, "Wrecks Enabled!", "Wrecks Disabled!", msg, size);
        return 1;
    }
    if (stricmp(code, "EATDIRT") == 0) {
        Cheats_Toggle(QS_AGGRESSIVE_AI, "Aggressive AI Enabled!", "Aggressive AI Disabled!",
                      msg, size);
        return 1;
    }
    if (stricmp(code, "BRINGIT") == 0) {
        Cheats_Toggle(QS_ALL_OUT_AI, "All Out AI Enabled!", "All Out AI Disabled!", msg, size);
        return 1;
    }
    if (stricmp(code, "GETONUP") == 0) {
        Cheats_Toggle(QS_WHEELIE_POINTS, "Wheelie For Points Enabled!",
                      "Wheelie For Points Disabled!", msg, size);
        return 1;
    }
    if (stricmp(code, "STOPCAM") == 0) {
        Cheats_Toggle(QS_STOP_CAM, "Stop Action Replay Cam Enabled!",
                      "Stop Action Replay Cam Disabled!", msg, size);
        return 1;
    }
    if (stricmp(code, "SYNC30HZ") == 0) {
        Cheats_Say("Frame Rate Locked To 30Hz!", msg, size);
        VideoCard_0016da40(&g_videoCard->base, 0);
        return 1;
    }
    return 0;
}

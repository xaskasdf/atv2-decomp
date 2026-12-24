/* QuadzillaUIText.cpp - curated reconstruction of the assert-less TU
 * 0x2db1d0-0x2e02df (the name is ours; curated/quadzilla_ui_text.h): the
 * value texts the in-game menus and the overlays show. A MenuValueText (a
 * MenuItem's first 0x30 bytes, its vptr at +0x2c) shows the string its
 * formatter makes of its value; SetValue picks the formatter by kind and
 * hooks the text into its overlay's slot in the overlay manager (refreshed
 * there). The formatters read the racers' race records, the settings, the
 * profile and the event the overlays show, and all write one static
 * buffer. OverlayPicture is the same for a ScreenObject.
 * PhysicsAnimatedBody.cpp ends before it; QuadzillaOverlays.cpp follows
 * (its text-and-picture list's ctor at 0x2e02e0).
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_ui_text.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/ingame_menus.h"       /* MenuItem, Menu, Menu_ListSelectables */
#include "curated/quadzilla_event.h"   /* (QuadzillaOverlayManager, g_overlayEvent) */
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_racers.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_rider.h"    /* QuadzillaRider: the trick points */
#include "curated/race_status.h"        /* RaceRecord, RaceStatus_Find */
#include "curated/text_overlay.h"       /* ScreenText, ScreenObject, STEXT_SLOT_* */
#include "curated/psx_audio.h"          /* PSXSoundGroup */
#include "curated/jukebox.h"          /* Jukebox, UISoundList */
#include "curated/psx_render.h"         /* snprintf, strcpy, Mem_Delete */

/* the profile's championships (QuadzillaUIProfile.cpp), the overlays
   (QuadzillaOverlays.cpp); not yet curated */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 g_overlayEvent
#define EV_S32(off)             (*(s32 *)((u8 *)EVENT() + (off)))
#define EV_F32(off)             (*(float *)((u8 *)EVENT() + (off)))
#define EV_PTR(off)             (*(u8 **)((u8 *)EVENT() + (off)))
#define VEHICLE(i)              (RACERS_VEHICLES(EVENT()->racers)[i])
#define REC(i)                  ((RaceRecord *)VEHICLE(i)->base.base.driver)
#define PLAYER_NAME(i)          (SETTINGS()->playerNames[i])
#define STEXT_SLOT_SET_PIVOT    0x4c    /* 17 (this, x, y) */
#define STEXT_DO(t, slot, T)    VIRTUAL_CALL(((GameObject *)(t)), vptr, (slot), T)

/* the objective event's (QuadzillaEventObjective.cpp, not yet curated) */
#define OBJ_EVENT_RESULT(o)     (*(s32 *)((o) + 0xa4))  /* 0 won/completed, 1 tied, 2 failed */
#define OBJ_EVENT_COMBOS(o)     (*(s32 *)((o) + 0xa8))
#define OBJ_EVENT_TARGETS(o, i) (*(s32 *)((o) + 0xac + (i) * 4))
#define OBJ_EVENT_TOTAL(o)      (*(s32 *)((o) + 0xc0))
#define OBJ_EVENT_WINNER(o, i)  (*(s32 *)((o) + 0x4c + (i) * 4))
#define OBJ_EVENT_CHAMP(o)      (*(s32 *)((o) + 0x5c))

/* the owner overlay's (QuadzillaOverlays.cpp): its player, its live texts
   (refreshed each frame) and the manager's per-player slots */
typedef struct OverlayLiveList {
    u8          pad0[0x18];
    struct MenuItem **items;        /* +0x18 */
    s32         count;              /* +0x1c */
} OverlayLiveList;

#define OWNER_PLAYER(o)         ((s32 *)((u8 *)(o) + 0x38))
#define OWNER_LIVE(o)           (*(OverlayLiveList **)((u8 *)(o) + 0x3c))
#define OWNER_MANAGER(o)        (*(QuadzillaOverlayManager **)((u8 *)(o) + 0x40))
#define OWNER_SLOT(o, f)        (OWNER_MANAGER(o)->f[*OWNER_PLAYER(o)])
#define OWNER_ONE(o, f)         (OWNER_MANAGER(o)->f)

static char s_text[0x90];                       /* 0x004a9550 every formatter's */

/* t as "m:ss.cc" ("--:--.--" for 0; clamped to +-99:99.99) (inlined) */

static inline const char *FormatTime(float t)
{
    char *p = s_text;
    s32 cs;

    if (t == 0.0f) {
        strcpy(p, "--:--.--");
    } else if (t > 5999.99f) {
        strcpy(p, "99:99.99");
    } else if (t < -5999.99f) {
        strcpy(p, "-99:99.99");
    } else {
        FTOI_STORE(cs, t * 100.0f + 0.5f);
        if (cs < 0) {
            *p++ = '-';
            cs = (cs < 0) ? -cs : cs;
        }
        p[0] = (cs / 60000) + '0';
        p[1] = ((cs / 6000) % 10) + '0';
        p[2] = ':';
        p[3] = (((cs / 100) % 60) / 10) + '0';
        p[4] = ((cs / 100) % 10) + '0';
        p[5] = '.';
        p[6] = ((cs % 100) / 10) + '0';
        p[7] = (cs % 10) + '0';
        p[8] = '\0';
    }
    return s_text;
}

/* "%d" (inlined) */
static inline const char *FormatInt(s32 v)
{
    snprintf(s_text, 0x40, "%d", v);
    return s_text;
}

/* a championship's line kept off for a pro's or no championship: the
   item disabled, the menu's selectables listed again, greyed (inlined) */
static inline void Item_GreyOut(MenuItem *item)
{
    BIT_OF(item->flags, 0, 0) = 0;
    Menu_ListSelectables(item->menu);
    BIT_OF(item->flags, 0, 5) = 1;
    item->alpha = 0x78;
}

/* 0x002db1d0 (160 B) kind 0: a racer's points, rounded */
const char *QuadzillaUI_ObjScore(s32 *racer)
{
    if (racer == NULL) {
        strcpy(s_text, "");
        return s_text;
    }
    {
        s32 n;

        FTOI_STORE_S(n, REC(*racer)->points + 0.5f);
        return FormatInt(n);
    }
}

/* 0x002db270 (124 B) kind 7: the targets a racer collected (an objective) */
const char *QuadzillaUI_ObjTargets(s32 *racer)
{
    if (!(EV_PTR(0x1cc) == NULL || racer == NULL))
        FormatInt(OBJ_EVENT_TARGETS(EV_PTR(0x1cc), *racer));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002db2f0 (108 B) kind 8: an objective's targets */
const char *QuadzillaUI_ObjTargetTotal(s32 *value)
{
    if (EV_PTR(0x1cc) != NULL)
        FormatInt(OBJ_EVENT_TOTAL(EV_PTR(0x1cc)));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002db360 (112 B) kind 9: the treasures a racer found */
const char *QuadzillaUI_TreasuresFound(s32 *racer)
{
    TreasureEvent *e = (TreasureEvent *)EVENT();

    if (racer != NULL)
        FormatInt(e->found[*racer]);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002db3d0 (64 B) kind 10: the treasures not found yet */
const char *QuadzillaUI_TreasuresLeft(s32 *value)
{
    return FormatInt(((TreasureEvent *)EVENT())->remaining);
}

/* 0x002db410 (64 B) kind 0x1b: the treasures to find */
const char *QuadzillaUI_TreasureCount(s32 *value)
{
    return FormatInt(((TreasureEvent *)EVENT())->targetCount);
}

/* 0x002db450 (204 B) kind 0x3b: the profile points earned - for the first
   racer of a one-player offline game on a quad but 1 or 0x15; else "-" */
const char *QuadzillaUI_ObjPoints(s32 *racer)
{
    QuadzillaSettings *s;

    if (racer != NULL) {
        if (!(*racer == 0 && (s = SETTINGS())->players < 2 && !s->network && s->quads[0] != 0x15 && s->quads[0] != 1))
            strcpy(s_text, "-");
        else
            snprintf(s_text, 0x40, "%d", EVENT()->earned);
    } else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002db520 (676 B) kind 0xb: a racer's time left (not below 0) */
const char *QuadzillaUI_TimeLeftClamped(s32 *racer)
{
    float t = REC(*racer)->timeLeft;

    t = FMAX(t, 0.0f);
    return FormatTime(t);
}

/* 0x002db7d0 (140 B) kind 0xc: the combos a racer made (an objective) */
const char *QuadzillaUI_ObjCombos(s32 *racer)
{
    if (!(EV_PTR(0x1cc) == NULL || racer == NULL))
        FormatInt(*(s32 *)(EV_PTR(0x1cc) + *racer * 0x6c + 0xa8));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002db860 (232 B) kind 1: a racer's lap - split screen its runs, a race
   "lap / laps"; otherwise the lap alone */
const char *QuadzillaUI_Lap(s32 *racer)
{
    s32 mode = SETTINGS()->mode;
    RaceRecord *rec = REC(*racer);
    s32 lap = rec->lap + 1;

    switch (mode) {
    case 5:
    case 0:
        lap = (lap < SETTINGS()->laps) ? lap : SETTINGS()->laps;
        snprintf(s_text, 0x40, "%d / %d", lap, SETTINGS()->laps);
        break;
    case 2:
        snprintf(s_text, 0x40, "%d", rec->runs + 1);
        break;
    default:
        snprintf(s_text, 0x40, "%d", lap);
        break;
    }
    return s_text;
}

/* 0x002db950 (656 B) kind 2: a racer's lap time */
const char *QuadzillaUI_LapTime(s32 *racer)
{
    return FormatTime(REC(*racer)->lapTime);
}

/* 0x002dbbe0 (696 B) kind 3: a racer's race time */
const char *QuadzillaUI_RaceTime(s32 *racer)
{
    if (racer != NULL)
        FormatTime(REC(*racer)->raceTime);
    else
        strcpy(s_text, "--:--.--");
    return s_text;
}

/* 0x002dbea0 (660 B) kind 4: a racer's time behind the leader (as a
   gain) */
const char *QuadzillaUI_Behind(s32 *racer)
{
    return FormatTime(-REC(*racer)->behind);
}

/* 0x002dc140 (112 B) kind 0xf: the hills a racer holds */
const char *QuadzillaUI_HillScore(s32 *racer)
{
    KingOfTheHillEvent *e = (KingOfTheHillEvent *)EVENT();

    if (racer != NULL)
        FormatInt(e->scores[*racer]);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002dc1b0 (100 B) kind 0x1c: capture[0] took hill capture[1] */
const char *QuadzillaUI_HillCaptured(s32 *capture)
{
    if (capture != NULL)
        snprintf(s_text, 0x40, "ATV %d captured hill %d", capture[0], capture[1]);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002dc220 (64 B) kind 0xd: King of the Hill's hills */
const char *QuadzillaUI_HillCount(s32 *value)
{
    return FormatInt(((KingOfTheHillEvent *)EVENT())->hillCount);
}

/* 0x002dc260 (656 B) kind 5: a racer's time left */
const char *QuadzillaUI_TimeLeft(s32 *racer)
{
    return FormatTime(REC(*racer)->timeLeft);
}

/* 0x002dc4f0 (644 B) kind 0x10: the first racer's time left */
const char *QuadzillaUI_FirstTimeLeft(s32 *value)
{
    return FormatTime(REC(0)->timeLeft);
}

/* 0x002dc780 (672 B) kind 0x11: the time a racer carried the ball */
const char *QuadzillaUI_TagTime(s32 *racer)
{
    TagEvent *ev = (TagEvent *)EVENT();

    if (racer != NULL)
        FormatTime(ev->stats[*racer].total);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002dca20 (64 B) kind 0x12: hockey's first team's score */
const char *QuadzillaUI_Team1Score(s32 *value)
{
    return FormatInt(((HockeyEvent *)EVENT())->teams[0].score);
}

/* 0x002dca60 (64 B) kind 0x13: hockey's second team's score */
const char *QuadzillaUI_Team2Score(s32 *value)
{
    return FormatInt(((HockeyEvent *)EVENT())->teams[1].score);
}

/* 0x002dcaa0 (628 B) kind 0x39: hockey's clock */
const char *QuadzillaUI_HockeyClock(s32 *value)
{
    return FormatTime(((HockeyEvent *)EVENT())->timeLeft);
}

/* 0x002dcd20 (232 B) kind 6: "position/racers" ("---" before one) */
const char *QuadzillaUI_Position(s32 *racer)
{
    s32 position = REC(*racer)->position;
    s32 count;

    if (!SETTINGS()->network)
        count = QuadzillaSettings_RacerCount(SETTINGS());
    else
        count = EVENT()->iface.status->racerCount;
    if (position != 0)
        snprintf(s_text, 0x40, "%d/%d", REC(*racer)->position, count);
    else
        strcpy(s_text, "---");
    return s_text;
}

/* 0x002dce10 (140 B) kind 0x19: the first quad's place (debug) */
const char *QuadzillaUI_QuadPosition(s32 *value)
{
    const Vec4 *p = &RACERS_VEHICLES(((QuadzillaEvent *)GAME()->event)->racers)[0]->pos;

    snprintf(s_text, 0x40, "%4.2f, %4.2f, %4.2f", p->x, p->y, p->z);
    return s_text;
}

/* 0x002dcea0 (160 B) kind 0x14: "Music Track: <the song playing>" */
const char *QuadzillaUI_SongName(s32 *value)
{
    Jukebox *jukebox = GAME()->jukebox;

    if (jukebox->playlist.count != 0) {
        Jukebox_SyncCurrent(jukebox);
        snprintf(s_text, 0x40, "Music Track: %s",
                 Jukebox_TrackName(GAME()->jukebox, GAME()->jukebox->current));
    } else {
        strcpy(s_text, "Playlist Empty");
    }
    return s_text;
}

/* 0x002dcf40 (112 B) kind 0x15: a song's title ("" for -1) */
const char *QuadzillaUI_SongTitle(s32 *index)
{
    if (!(*index < 0))
        strcpy(s_text, GAME()->jukebox->songs[*index]->title);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002dcfb0 (148 B) kind 0x17: the name of the event's object *index
   (its list at +0x1c8) */
const char *QuadzillaUI_ObjectName(s32 *index)
{
    s32 i;

    if (index == NULL)
        return strcpy(s_text, "");
    {
        QuadzillaEvent *ev = EVENT();

        i = *(s16 *)index;
        if (i >= 0 && *(u8 **)((u8 *)ev + 0x1c8) != NULL)
            strcpy(s_text, (const char *)(((u8 **)*(u8 **)((u8 *)ev + 0x1c8))[i] + 0x60));
        else
            strcpy(s_text, "");
    }
    return s_text;
}

/* 0x002dd050 (168 B) kind 0x2c: the name of the racer in place *place */
const char *QuadzillaUI_PlaceName(s32 *place)
{
    RaceRecord *rec;

    if (place == NULL) {
        strcpy(s_text, "");
        return s_text;
    }
    rec = RaceStatus_Find(EVENT()->iface.status, 1, *place);
    if (rec != NULL)
        strcpy(s_text, PLAYER_NAME(rec->index));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002dd100 (772 B) kind 0x1d: racer racerLap[0]'s split of lap
   racerLap[1] ("Lap %d not found") */
const char *QuadzillaUI_SplitTime(s32 *racerLap)
{
    RaceSplit *s = REC(*racerLap)->splits;
    s32 lap;

    if (s == NULL) {
        strcpy(s_text, "--:--.--");
        return s_text;
    }
    goto test;
next:
    s = s->next;
    if (s == NULL) {
        snprintf(s_text, 0x40, "Lap %d not found", lap);
        return s_text;
    }
test:
    if (s->lap != (lap = racerLap[1]))
        goto next;
    return FormatTime(s->lapTime);
}

/* 0x002dd410 (156 B) the speedometer: the quad's speed in the settings'
   unit, two digits */
const char *QuadzillaUI_Speed(s32 *racer)
{
    s32 speed;

    FTOI_STORE_S(speed, SETTINGS()->speedScale * VEHICLE(*racer)->base.base.body->speed);
    speed = (0 > speed) ? 0 : speed;
    snprintf(s_text, 0x40, "%02d", speed);
    return s_text;
}

/* 0x002dd4b0 (264 B) kind 0x1f: a held wheelie's score, or the trick
   points (x the combo, unless mid-trick) - "" for none */
const char *QuadzillaUI_TrickScore(s32 *racer)
{
    QuadzillaVehicle *v = VEHICLE(*racer);
    s32 combo;
    QuadzillaRider *rider = (QuadzillaRider *)v->rider;
    s32 tricks = (s32)((RaceRecord *)v->base.base.driver)->flags & RECF_TRICKS;
    s32 points;

    combo = rider->remoteCombo;

    if (v->wheelieScored) {
        snprintf(s_text, 0x40, "%d", FTOI(v->wheelieScore));
        return s_text;
    }
    FTOI_STORE(points, rider->remoteTrickPoints);
    if (points != 0) {
        if (tricks)
            snprintf(s_text, 0x40, "%d", points);
        else
            snprintf(s_text, 0x40, "%d", points * combo);
    } else {
        snprintf(s_text, 0x40, "");
    }
    return s_text;
}

/* 0x002dd5c0 (696 B) kind 0x20: a racer's best lap */
const char *QuadzillaUI_BestLap(s32 *racer)
{
    if (racer != NULL)
        FormatTime(REC(*racer)->bestLap);
    else
        strcpy(s_text, "--:--.--");
    return s_text;
}

/* 0x002dd880 (68 B) kind 0x21: the race's laps */
const char *QuadzillaUI_Laps(s32 *value)
{
    return FormatInt(SETTINGS()->laps);
}

/* 0x002dd8d0 (72 B) kinds 0x22/0x23: a sound group's volume ("%d%%"; 1
   shown as 0) */
const char *QuadzillaUI_Volume(s32 *group)
{
    s32 v = *(s32 *)((u8 *)group + 0x34);

    if (v == 1)
        v = 0;
    snprintf(s_text, 0x40, "%d%%", v);
    return s_text;
}

/* 0x002dd920 (160 B) kind 0x24: an overlay selector's first overlay on
   or off ("--" for none) */
const char *QuadzillaUI_OverlayOnOff(s32 *value)
{
    void *o;

    if (value == NULL) {
        strcpy(s_text, "");
        return s_text;
    }
    if (value[5] == 0) {
        strcpy(s_text, "--");
        return s_text;
    }
    o = ContainerList_MenuOverlay_Get((ContainerList *)&value[5], 0);
    strcpy(s_text, (*((u8 *)o + 0x4c) & 1) ? "On" : "Off");
    return s_text;
}

/* 0x002dd9c0 (140 B) kind 0x25: a pad's vibration ("" for -1) */
const char *QuadzillaUI_Vibration(s32 *pad)
{
    if ((*pad == -1)) {
        strcpy(s_text, "");
        return s_text;
    }
    if (SETTINGS()->field_650[*pad] != 0)
        strcpy(s_text, "Off");
    else
        strcpy(s_text, "On");
    return s_text;
}

/* 0x002dda50 (156 B) kind 0x26: the seconds before an off-course racer is
   put back ("" once below) */
const char *QuadzillaUI_OffCourse(s32 *racer)
{
    snprintf(s_text, 0x40, "%d",
             FTOI(EVENT()->iface.status->respawnDelay - REC(*racer)->offCourseTime) + 1);
    if (s_text[0] == '-')
        strcpy(s_text, "");
    return s_text;
}

/* 0x002ddaf0 (84 B) kind 0x3a: the seconds before the next treasures */
const char *QuadzillaUI_NextGroupIn(s32 *value)
{
    return FormatInt(FTOI(((TreasureEvent *)EVENT())->nextGroup + 1.0f));
}

/* 0x002ddb50 (108 B) kind 0x27: "IT" over the ball's carrier */
const char *QuadzillaUI_TagIt(s32 *racer)
{
    TagEvent *tag = (TagEvent *)EVENT();

    if (tag->carrier != NULL && tag->it == *racer)
        strcpy(s_text, "IT");
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002ddbc0 (140 B) kind 0x28: the seconds before a drowned quad is put
   back ("" once below) */
const char *QuadzillaUI_RespawnIn(s32 *racer)
{
    snprintf(s_text, 0x40, "%d", FTOI_N(VEHICLE(*racer)->respawnTime) + 1);
    if (s_text[0] == '-')
        strcpy(s_text, "");
    return s_text;
}

/* 0x002ddc50 (332 B) kind 0x29: an objective's greeting - "Sorry", the
   winners' "Congratulations" */
const char *QuadzillaUI_ObjGreeting(s32 *value)
{
    s32 i;

    if (EV_PTR(0x1cc) != NULL) {
        switch (OBJ_EVENT_RESULT(EV_PTR(0x1cc))) {
        case 0:
            for (i = 0; i < 4; i++) {
                if (OBJ_EVENT_WINNER(EV_PTR(0x1cc), i) != 0) {
                    snprintf(s_text, 0x40, "Congratulations, %s", PLAYER_NAME(i));
                    break;
                }
            }
            break;
        case 1:
            strcpy(s_text, "Congratulations");
            break;
        case 2:
            if (SETTINGS()->players > 1)
                strcpy(s_text, "Sorry");
            else
                snprintf(s_text, 0x40, "Sorry, %s", PLAYER_NAME(0));
            break;
        }
    } else {
        strcpy(s_text, "");
    }
    return s_text;
}

/* 0x002ddda0 (312 B) kind 0x2a: the objective's result */
const char *QuadzillaUI_ObjResult(s32 *value)
{
    u8 *obj = EV_PTR(0x1cc);

    if (obj != NULL) {
        switch (OBJ_EVENT_RESULT(obj)) {
        case 0:
            if (SETTINGS()->players > 1)
                strcpy(s_text, "You have won the objective!");
            else
                strcpy(s_text, "You have completed the objective!");
            break;
        case 1:
            strcpy(s_text, "You have tied the objective!");
            break;
        case 2:
            strcpy(s_text, "You have failed the objective.");
            break;
        }
    } else {
        strcpy(s_text, "");
    }
    return s_text;
}

/* 0x002ddee0 (388 B) kind 0x34: in a championship's objective, the trophy
   won or the objectives done (of 36 in category 3, else 30) */
const char *QuadzillaUI_ObjTrophy(s32 *value)
{
    QuadzillaSettings *s;
    s32 done;

    if (!(EV_PTR(0x1cc) == NULL || OBJ_EVENT_CHAMP(EV_PTR(0x1cc)) == 0 ||
        (s = SETTINGS(), s->keepResults == 0))) {
        switch (EV_S32(0x1f0)) {
        case 4:
            strcpy(s_text, "You have won a bronze trophy!");
            break;
        case 2:
            strcpy(s_text, "You have won a silver trophy!");
            break;
        case 1:
            strcpy(s_text, "You have won a gold trophy!");
            break;
        default:
            done = ((u8 (*)[0x3c])((u8 *)s->profiles[0] + 0x1e0))[s->category][0];
            if (s->category == 3)
                snprintf(s_text, 0x40, "You have completed %d/36 objectives.", done);
            else
                snprintf(s_text, 0x40, "You have completed %d/30 objectives.", done);
            break;
        }
    } else {
        strcpy(s_text, "");
    }
    return s_text;
}

/* 0x002de070 (108 B) kind 0x2b: the objective's combos */
const char *QuadzillaUI_ObjCombosTotal(s32 *value)
{
    if (EV_PTR(0x1cc) != NULL)
        FormatInt(OBJ_EVENT_COMBOS(EV_PTR(0x1cc)));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002de0e0 (188 B) kind 0x18: a place's championship points (with this
   event's, before the championship is over) */
const char *QuadzillaUI_ChampPoints(s32 *place)
{
    QuadzillaSettings *s;
    u32 n;

    if (place != NULL) {
        s = SETTINGS();
        n = Profile_ChampPoints(s->profiles[0], s->category, s->champClass)[*place];
        if (SETTINGS()->field_36e == 0)
            n += ((QuadzillaRaceEvent *)EVENT())->points[*place];
        snprintf(s_text, 0x40, "%d", n);
    } else {
        strcpy(s_text, "0");
    }
    return s_text;
}

/* 0x002de1a0 (116 B) kind 0x2d: a place's points from this event */
const char *QuadzillaUI_EventPoints(s32 *place)
{
    if (place != NULL)
        FormatInt(((QuadzillaRaceEvent *)EVENT())->points[*place]);
    else
        strcpy(s_text, "0");
    return s_text;
}

/* 0x002de220 (224 B) kind 0x2e: the first place's points still needed to
   advance (the class below once over) - "-" for the others */
const char *QuadzillaUI_PointsNeeded(s32 *value)
{
    QuadzillaSettings *s;

    if (value != NULL) {
        if (*value != 0) {
            strcpy(s_text, "-");
        } else {
            s = SETTINGS();
            if (s->field_36e != 0)
                snprintf(s_text, 0x40, "%d",
                         Profile_ChampPointsTarget(s->profiles[0], s->category, s->champClass - 4));
            else
                snprintf(s_text, 0x40, "%d",
                         Profile_ChampPointsTarget(s->profiles[0], s->category, s->champClass));
        }
    } else {
        strcpy(s_text, "");
    }
    return s_text;
}

/* 0x002de300 (252 B) kind 0x2f: the championship's title */
const char *QuadzillaUI_ChampTitle(s32 *value)
{
    QuadzillaSettings *s = SETTINGS();
    u8 over = s->field_36e;
    s32 medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);

    if (over) {
        if (medal != 0) {
            if (medal != 8)
                snprintf(s_text, 0x40, "Congratulations %s", PLAYER_NAME(0));
            else
                strcpy(s_text, "Championship Over");
        } else {
            snprintf(s_text, 0x40, "Congratulations %s", PLAYER_NAME(0));
        }
    } else {
        strcpy(s_text, "Championship Over");
    }
    return s_text;
}

/* 0x002de400 (404 B) kind 0x30: the championship's first line - enough
   points or not, the trophy (other medals keep the last text) */
const char *QuadzillaUI_ChampLine1(s32 *value)
{
    QuadzillaSettings *s = SETTINGS();
    u8 over = s->field_36e;
    s32 medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);

    if (over) {
        switch (medal) {
        case 4:
            strcpy(s_text, "You have won a bronze trophy!");
            break;
        case 2:
            strcpy(s_text, "You have won a silver trophy!");
            break;
        case 1:
            strcpy(s_text, "You have won a gold trophy!");
            break;
        case 8:
            strcpy(s_text, "You didn't score enough championship points to earn");
            break;
        case 0:
            strcpy(s_text, "You have earned enough Championship");
            break;
        }
    } else {
        strcpy(s_text, "You have not earned enough Championship");
    }
    return s_text;
}

/* 0x002de5a0 (236 B) kind 0x31: its second line */
const char *QuadzillaUI_ChampLine2(s32 *value)
{
    QuadzillaSettings *s = SETTINGS();
    s32 medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);

    if (SETTINGS()->field_36e != 0 && medal != 0) {
        if (medal == 8)
            strcpy(s_text, "a trophy. Better luck next time!");
        else
            strcpy(s_text, "Championship over.");
    } else {
        strcpy(s_text, "Points to advance to the next course.");
    }
    return s_text;
}

/* 0x002de690 (416 B) kind 0x32: "Restart" and the event's kind */
const char *QuadzillaUI_RestartLabel(s32 *item)
{
    QuadzillaSettings *s = SETTINGS();

    switch (s->eventType) {
    case EVENT_TRAINING:
        strcpy(s_text, "Restart Training");
        break;
    case EVENT_OBJECTIVE:
        strcpy(s_text, "Restart Objective");
        break;
    case EVENT_KING_OF_THE_HILL:
    case EVENT_TAG:
    case EVENT_HOCKEY:
    case EVENT_TREASURE_HUNT:
        strcpy(s_text, "Restart Game");
        break;
    case EVENT_FREE_RIDE:
        if (s->mode == 1)
            strcpy(s_text, "Restart Freeride");
        else
            strcpy(s_text, "Restart Freestyle");
        break;
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        if (s->editing != 0)
            strcpy(s_text, "Restart Editor");
        else
            strcpy(s_text, "Restart Race");
        break;
    default:
        strcpy(s_text, "Restart Race");
        break;
    }
    return s_text;
}

/* 0x002de830 (368 B) kind 0x3d: "Resume" and the event's kind */
const char *QuadzillaUI_ResumeLabel(s32 *item)
{
    QuadzillaSettings *s = SETTINGS();

    switch (s->eventType) {
    case EVENT_TRAINING:
        strcpy(s_text, "Resume Training");
        break;
    case EVENT_OBJECTIVE:
        strcpy(s_text, "Resume Objective");
        break;
    case EVENT_KING_OF_THE_HILL:
    case EVENT_TAG:
    case EVENT_HOCKEY:
    case EVENT_TREASURE_HUNT:
        strcpy(s_text, "Resume Game");
        break;
    case EVENT_FREE_RIDE:
        if (s->mode == 1)
            strcpy(s_text, "Resume Freeride");
        else
            strcpy(s_text, "Resume Freestyle");
        break;
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        if (s->editing != 0)
            strcpy(s_text, "Resume Editor");
        else
            strcpy(s_text, "Resume Race");
        break;
    default:
        strcpy(s_text, "Resume Race");
        break;
    }
    return s_text;
}

/* 0x002de9a0 (300 B) kind 0x33: "Continue"; in a championship (not an
   objective's) "Restart Race" or, once over, "Continue Championship" -
   greyed out if a trophy came of it */
const char *QuadzillaUI_ContinueLabel(s32 *value)
{
    MenuItem *item = (MenuItem *)value;
    QuadzillaSettings *s = SETTINGS();
    s32 over;
    s32 medal;

    if (s->keepResults != 0 && s->eventType != EVENT_OBJECTIVE) {
        over = s->field_36e;
        medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
        if (over != 0) {
            strcpy(s_text, "Continue Championship");
            if (medal != 0)
                Item_GreyOut(item);
        } else {
            strcpy(s_text, "Restart Race");
        }
    } else {
        strcpy(s_text, "Continue");
    }
    return s_text;
}

/* 0x002dead0 (96 B) kind 0x1a: "Player <the menu's player + 1>" */
const char *QuadzillaUI_PlayerNumber(s32 *menu)
{
    if (menu != NULL)
        snprintf(s_text, 0x40, "Player %d", *(s32 *)((u8 *)menu + 0x88) + 1);
    else
        strcpy(s_text, "0");
    return s_text;
}

/* 0x002deb30 (148 B) kind 0xe: a racer's player name ("" past 4) */
const char *QuadzillaUI_RacerName(s32 *racer)
{
    s32 i;

    if (racer == NULL) {
        strcpy(s_text, "");
        return s_text;
    }
    i = *racer;
    if (i < 5 && i >= 0)
        strcpy(s_text, PLAYER_NAME(i));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002debd0 (348 B) kind 0x35: the card operation's state (others keep
   the last text) */
const char *QuadzillaUI_Busy(s32 *busy)
{
    if (busy != NULL) {
        switch (*busy) {
        case 9:
            strcpy(s_text, "Save Successful!");
            break;
        case 10:
            strcpy(s_text, "Save Failed.");
            break;
        case 1:
            strcpy(s_text, "Saving...");
            break;
        case 0xc:
            strcpy(s_text, "Load Successful!");
            break;
        case 0xe:
            strcpy(s_text, "Load Failed.");
            break;
        case 0xb:
            strcpy(s_text, "Loading...");
            break;
        case 0:
            strcpy(s_text, "");
            break;
        }
    }
    return s_text;
}

/* 0x002ded30 (236 B) kind 0x36: "Change ATV and Rider" - greyed out once
   the championship is won */
const char *QuadzillaUI_ChangeRiderLabel(s32 *value)
{
    MenuItem *item = (MenuItem *)value;
    QuadzillaSettings *s;
    s32 over;
    u32 medal;

    strcpy(s_text, "Change ATV and Rider");
    s = SETTINGS();
    if (s->keepResults != 0 && s->eventType != EVENT_OBJECTIVE) {
        over = s->field_36e;
        medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
        if (over != 0 && medal != 0) {
            if (medal > 0)
                Item_GreyOut(item);
        }
    }
    return s_text;
}

/* 0x002dee20 (236 B) kind 0x3c: "Quit to Championship Menu" - the same */
const char *QuadzillaUI_QuitChampLabel(s32 *value)
{
    MenuItem *item = (MenuItem *)value;
    QuadzillaSettings *s;
    s32 over;
    u32 medal;

    strcpy(s_text, "Quit to Championship Menu");
    s = SETTINGS();
    if (s->keepResults != 0 && s->eventType != EVENT_OBJECTIVE) {
        over = s->field_36e;
        medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
        if (over != 0 && medal != 0) {
            if (medal > 0)
                Item_GreyOut(item);
        }
    }
    return s_text;
}

/* 0x002def10 (200 B) kind 0x3e: "Quit to Main Menu", or with a trophy
   (not the "no trophy" result) "Trophy Presentation" (the item's +0x48
   set) */
const char *QuadzillaUI_QuitMainLabel(s32 *value)
{
    MenuItem *item = (MenuItem *)value;
    QuadzillaSettings *s;
    s32 over;
    u32 medal;

    strcpy(s_text, "Quit to Main Menu");
    s = SETTINGS();
    if (s->keepResults != 0 && s->eventType != EVENT_OBJECTIVE) {
        over = s->field_36e;
        medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
        if (over != 0 && medal != 0) {
            if (medal != 8) {
                strcpy(s_text, "Trophy Presentation");
                item->field_48 = 1;
            }
        }
    }
    return s_text;
}

/* 0x002defe0 (92 B) kind 0x37: the value */
const char *QuadzillaUI_Int(s32 *value)
{
    if (value != NULL)
        FormatInt(*value);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002df040 (100 B) kind 0x38: the float value, whole */
const char *QuadzillaUI_Float(s32 *value)
{
    if (value != NULL)
        FormatInt(FTOI(*(float *)value));
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002df0b0 (112 B) kind 0x16: "<gate> of <gates>" */
const char *QuadzillaUI_PlaceOf(s32 *racer)
{
    snprintf(s_text, 0x40, "%d of %d", REC(*racer)->gateIndex + 1,
             *(s32 *)((u8 *)GAME()->event + 0x1d4));
    return s_text;
}

/* 0x002df120 (200 B) kind 0x3f: the overlay manager's sort (+0x128): "Off",
   "Name", "Place" ("--" with nothing at value's +0x14) */
const char *QuadzillaUI_SortColumn(s32 *value)
{
    if (value[5] != 0) {
        switch (*(s32 *)((u8 *)EVENT()->overlays + 0x128)) {
        case 0:
            strcpy(s_text, "Off");
            break;
        case 1:
            strcpy(s_text, "Name");
            break;
        case 2:
            strcpy(s_text, "Place");
            break;
        }
    } else {
        strcpy(s_text, "--");
    }
    return s_text;
}

/* 0x002df1f0 (128 B) kind 0x40: the championship's save note */
const char *QuadzillaUI_ChampSaveNote(s32 *value)
{
    if (SETTINGS()->keepResults)
        strcpy(s_text, "(Your Championship Progress Will Be Saved)");
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002df270 (96 B) kind 0x41: the first profile's name */
const char *QuadzillaUI_ProfileName(s32 *value)
{
    u8 *profile = (u8 *)SETTINGS()->profiles[0];

    if (profile != NULL)
        strcpy(s_text, (const char *)profile + 9);
    else
        strcpy(s_text, "");
    return s_text;
}

/* 0x002df2d0 (128 B) no text, value or formatter yet; the overlay owning
   it (or NULL) */
MenuItem *MenuValueText_ctor(MenuItem *self, GameObject *owner)
{
    self->vptr = QuadzillaOverlayTextItem_vtable;
    Vec2_ctor((Vec2 *)&self->offsetX);
    Vec2_ctor((Vec2 *)&self->pivotX);
    self->text = NULL;
    self->valueFn = NULL;
    self->valuePtr = NULL;
    self->owner = owner;
    self->offsetX = 0.0f;
    self->offsetY = 0.0f;
    self->pivotX = 0.0f;
    self->pivotY = 0.0f;
    self->value = -1;
    self->field_24 = 0xff;
    self->field_28 = 0;
    return self;
}

/* 0x002df350 (124 B) its text deleted */
MenuItem *MenuValueText_dtor(MenuItem *self, short flag)
{
    ScreenText *t;

    if (self != NULL) {
        self->vptr = QuadzillaOverlayTextItem_vtable;
        t = self->text;
        if (t != NULL && t != NULL)
            STEXT_DO(t, STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(t, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002df3d0 (84 B) vtable slot 0 (MENUITEM_SLOT_REFRESH): the text set to
   value's string (NULL: its own value's) */
void MenuValueText_Refresh(MenuItem *self, s32 *value)
{
    const char *s = self->valueFn(value != NULL ? value : self->valuePtr);

    STEXT_DO(self->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(self->text, s);
}

#define REFRESH(self)           VIRTUAL_CALL((self), vptr, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32 *))( \
                                    self, NULL)
#define LIVE_ADD(self)          do { OverlayLiveList *l_ = OWNER_LIVE((self)->owner); \
                                     l_->items[l_->count++] = (self); } while (0)

/* 0x002df430 (3208 B) the formatter of kind; with an owner overlay, the
   player's racer as the value and the text hooked into the overlay
   manager's slot for that player (or the overlay's live list, refreshed
   each frame); most shown at once */
void MenuValueText_SetValue(MenuItem *self, s32 kind)
{
    GameObject *o;

    switch (kind) {
    case UIVAL_SCORE:
        self->valueFn = QuadzillaUI_ObjScore;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, scoreTexts) = self;
        }
        REFRESH(self);
        return;
    case UIVAL_LAP:
        self->valueFn = QuadzillaUI_Lap;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, lapTexts) = self;
        }
        REFRESH(self);
        break;
    case UIVAL_LAP_TIME:
        self->valueFn = QuadzillaUI_LapTime;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            LIVE_ADD(self);
        }
        break;
    case UIVAL_RACE_TIME:
        self->valueFn = QuadzillaUI_RaceTime;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            if (self->owner != NULL)
                LIVE_ADD(self);
        }
        break;
    case UIVAL_BEHIND:
        self->valueFn = QuadzillaUI_Behind;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            LIVE_ADD(self);
            OWNER_SLOT(self->owner, behindTexts) = self;
        }
        break;
    case UIVAL_TIME_LEFT:
        self->valueFn = QuadzillaUI_TimeLeft;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            LIVE_ADD(self);
        }
        break;
    case UIVAL_POSITION:
        self->valueFn = QuadzillaUI_Position;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, positionTexts) = self;
        }
        REFRESH(self);
        break;
    case 7:
        self->valueFn = QuadzillaUI_ObjTargets;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, targetTexts) = self;
        }
        REFRESH(self);
        break;
    case 0x3f:
        self->valueFn = QuadzillaUI_SortColumn;
        break;
    case 0x40:
        self->valueFn = QuadzillaUI_ChampSaveNote;
        break;
    case 0x41:
        self->valueFn = QuadzillaUI_ProfileName;
        break;
    case 0x16:
        self->valueFn = QuadzillaUI_PlaceOf;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, placeTexts) = self;
        }
        REFRESH(self);
        break;
    case 8:
        self->valueFn = QuadzillaUI_ObjTargetTotal;
        if (self->owner != NULL)
            OWNER_SLOT(self->owner, targetTotalTexts) = self;
        REFRESH(self);
        break;
    case 9:
        self->valueFn = QuadzillaUI_TreasuresFound;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, foundTexts) = self;
        }
        REFRESH(self);
        break;
    case 10:
        self->valueFn = QuadzillaUI_TreasuresLeft;
        if (self->owner != NULL)
            OWNER_SLOT(self->owner, leftTexts) = self;
        REFRESH(self);
        break;
    case 0x1b:
        self->valueFn = QuadzillaUI_TreasureCount;
        REFRESH(self);
        break;
    case 0xb:
        self->valueFn = QuadzillaUI_TimeLeftClamped;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            LIVE_ADD(self);
        }
        break;
    case 0xc:
        self->valueFn = QuadzillaUI_ObjCombos;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, comboTexts) = self;
        }
        REFRESH(self);
        break;
    case 0xf:
        self->valueFn = QuadzillaUI_HillScore;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, hillScoreTexts) = self;
        }
        REFRESH(self);
        break;
    case 0x1c:
        self->valueFn = QuadzillaUI_HillCaptured;
        if (self->owner != NULL)
            OWNER_SLOT(self->owner, hillCapturedTexts) = self;
        REFRESH(self);
        break;
    case 0x10:
        self->valueFn = QuadzillaUI_FirstTimeLeft;
        if (self->owner != NULL)
            LIVE_ADD(self);
        break;
    case 0x11:
        self->valueFn = QuadzillaUI_TagTime;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            LIVE_ADD(self);
        }
        break;
    case 0x12:
        self->valueFn = QuadzillaUI_Team1Score;
        if (self->owner != NULL)
            OWNER_ONE(self->owner, team1ScoreText) = self;
        REFRESH(self);
        break;
    case 0x13:
        self->valueFn = QuadzillaUI_Team2Score;
        if (self->owner != NULL)
            OWNER_ONE(self->owner, team2ScoreText) = self;
        REFRESH(self);
        break;
    case 0x39:
        self->valueFn = QuadzillaUI_HockeyClock;
        if (self->owner != NULL)
            LIVE_ADD(self);
        break;
    case UIVAL_SONG:
        self->valueFn = QuadzillaUI_SongName;
        REFRESH(self);
        break;
    case UIVAL_PLACES:
        self->valueFn = QuadzillaUI_PlaceName;
        if (self->owner != NULL)
            ContainerList_PlaceText_AddUnique(&OWNER_MANAGER(self->owner)->places, self);
        REFRESH(self);
        break;
    case UIVAL_SPLIT:
        self->valueFn = QuadzillaUI_SplitTime;
        break;
    case 0x1f:
        self->valueFn = QuadzillaUI_TrickScore;
        if (self->owner != NULL)
            self->valuePtr = OWNER_PLAYER(self->owner);
        break;
    case 0x20:
        self->valueFn = QuadzillaUI_BestLap;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, bestLapTexts) = self;
        }
        REFRESH(self);
        break;
    case 0x21:
        self->valueFn = QuadzillaUI_Laps;
        REFRESH(self);
        break;
    case 0x26:
        self->valueFn = QuadzillaUI_OffCourse;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, offCourseTexts) = self;
            GO_VCALL0(self->owner, GO_SLOT_DEACTIVATE);
        }
        REFRESH(self);
        break;
    case 0x3a:
        self->valueFn = QuadzillaUI_NextGroupIn;
        if (self->owner != NULL) {
            OWNER_SLOT(self->owner, nextGroupTexts) = self;
            GO_VCALL0(self->owner, GO_SLOT_DEACTIVATE);
        }
        REFRESH(self);
        break;
    case 0x27:
        self->valueFn = QuadzillaUI_TagIt;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, tagItTexts) = self;
        }
        REFRESH(self);
        break;
    case 0x28:
        self->valueFn = QuadzillaUI_RespawnIn;
        if (self->owner != NULL) {
            self->valuePtr = OWNER_PLAYER(self->owner);
            OWNER_SLOT(self->owner, respawnTexts) = self;
            GO_VCALL0(self->owner, GO_SLOT_DEACTIVATE);
        }
        REFRESH(self);
        break;
    case 0x2b:
        self->valueFn = QuadzillaUI_ObjCombosTotal;
        if (self->owner != NULL)
            OWNER_SLOT(self->owner, comboTotalTexts) = self;
        REFRESH(self);
        break;
    case 0xd:
        self->valueFn = QuadzillaUI_HillCount;
        REFRESH(self);
        break;
    case UIVAL_SONG_TITLE:
        self->valueFn = QuadzillaUI_SongTitle;
        self->valuePtr = (s32 *)((u8 *)self->menu + 0x100);
        REFRESH(self);
        break;
    case 0x17:
        self->valueFn = QuadzillaUI_ObjectName;
        REFRESH(self);
        break;
    case 0x22:
        self->valueFn = QuadzillaUI_Volume;
        self->valuePtr = (s32 *)GAME()->musicGroup;
        REFRESH(self);
        break;
    case 0x23:
        self->valueFn = QuadzillaUI_Volume;
        self->valuePtr = (s32 *)GAME()->sfxGroup;
        REFRESH(self);
        break;
    case 0x24:
        self->valueFn = QuadzillaUI_OverlayOnOff;
        REFRESH(self);
        break;
    case 0x25:
        self->valueFn = QuadzillaUI_Vibration;
        *(MenuItem **)((u8 *)self->menu + 0x110) = self;
        break;
    case 0x29:
        self->valueFn = QuadzillaUI_ObjGreeting;
        break;
    case 0x2a:
        self->valueFn = QuadzillaUI_ObjResult;
        break;
    case 0x2d:
        self->valueFn = QuadzillaUI_EventPoints;
        break;
    case 0x19:
        self->valueFn = QuadzillaUI_QuadPosition;
        LIVE_ADD(self);
        break;
    case 0x18:
        self->valueFn = QuadzillaUI_ChampPoints;
        break;
    case 0x2e:
        self->valueFn = QuadzillaUI_PointsNeeded;
        break;
    case 0x2f:
        self->valueFn = QuadzillaUI_ChampTitle;
        break;
    case 0x30:
        self->valueFn = QuadzillaUI_ChampLine1;
        break;
    case 0x31:
        self->valueFn = QuadzillaUI_ChampLine2;
        break;
    case 0x32:
        self->valueFn = QuadzillaUI_RestartLabel;
        self->valuePtr = (s32 *)self;
        break;
    case 0x3d:
        self->valueFn = QuadzillaUI_ResumeLabel;
        self->valuePtr = (s32 *)self;
        break;
    case 0x37:
        self->valueFn = QuadzillaUI_Int;
        break;
    case 0x38:
        self->valueFn = QuadzillaUI_Float;
        break;
    case 0x33:
        self->valueFn = QuadzillaUI_ContinueLabel;
        self->valuePtr = (s32 *)self;
        break;
    case 0x34:
        self->valueFn = QuadzillaUI_ObjTrophy;
        break;
    case 0x1a:
        self->valueFn = QuadzillaUI_PlayerNumber;
        self->valuePtr = (s32 *)self->menu;
        break;
    case 0xe:
        self->valueFn = QuadzillaUI_RacerName;
        REFRESH(self);
        break;
    case UIVAL_BUSY:
        self->valueFn = QuadzillaUI_Busy;
        self->valuePtr = (s32 *)((u8 *)self->menu + 0x15c);
        break;
    case 0x36:
        self->valueFn = QuadzillaUI_ChangeRiderLabel;
        self->valuePtr = (s32 *)self;
        break;
    case 0x3c:
        self->valueFn = QuadzillaUI_QuitChampLabel;
        self->valuePtr = (s32 *)self;
        break;
    case 0x3e:
        self->valueFn = QuadzillaUI_QuitMainLabel;
        self->valuePtr = (s32 *)self;
        break;
    case 0x3b:
        self->valueFn = QuadzillaUI_ObjPoints;
        break;
    }
}

/* 0x002e00c0 (196 B) the text at (x, y) plus its offset; its pivot too
   when it has one */
void MenuValueText_Place(MenuItem *self, s32 x, s32 y)
{
    STEXT_DO(self->text, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
        self->text, (float)x + self->offsetX, (float)y + self->offsetY);
    if (self->pivotX || self->pivotY)
        STEXT_DO(self->text, STEXT_SLOT_SET_PIVOT, void (*)(ScreenText *, float, float))(
            self->text, (float)x + self->pivotX, (float)y + self->pivotY);
}

/* 0x002e0190 (84 B) */
OverlayPicture *OverlayPicture_ctor(OverlayPicture *self)
{
    Vec2_ctor((Vec2 *)&self->offsetX);
    Vec2_ctor((Vec2 *)&self->pivotX);
    self->object = NULL;
    self->offsetX = 0.0f;
    self->offsetY = 0.0f;
    self->pivotX = 0.0f;
    self->pivotY = 0.0f;
    self->alpha = 0xff;
    self->field_18 = 0;
    return self;
}

/* 0x002e01f0 (96 B) its object deleted */
OverlayPicture *OverlayPicture_dtor(OverlayPicture *self, short flag)
{
    if (self != NULL) {
        if (self->object != NULL)
            ScreenObject_dtor(self->object, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

static inline void ScreenObject_SetXY(ScreenObject *o, float x, float y)
{
    o->x = x;
    o->y = y;
}

static inline void ScreenObject_SetPivot(ScreenObject *o, float x, float y)
{
    o->pivotX = x;
    o->pivotY = y;
}

/* 0x002e0250 (140 B) the object at (x, y) plus the offset; its pivot too
   when it has one */
void OverlayPicture_Place(OverlayPicture *self, s32 x, s32 y)
{
    ScreenObject_SetXY(self->object, (float)x + self->offsetX, (float)y + self->offsetY);
    if (self->pivotX || self->pivotY)
        ScreenObject_SetPivot(self->object, (float)x + self->pivotX, (float)y + self->pivotY);
}

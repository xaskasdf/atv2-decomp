/* quadzilla_ui_text.h - the menus' and overlays' value texts (TU
 * QuadzillaUIText.cpp, 0x2db1d0-0x2e02df; the name is ours): the
 * formatters a MenuValueText (a MenuItem's first 0x30 bytes, its vptr at
 * +0x2c) shows - each turns its value (a racer, a pad, the item itself)
 * into a string in one shared buffer - SetValue, which picks one by kind
 * and hooks the text into its overlay's slot, and OverlayPicture, its
 * picture sibling.
 */
#ifndef CURATED_QUADZILLA_UI_TEXT_H
#define CURATED_QUADZILLA_UI_TEXT_H

#include "curated/game_object.h"

struct MenuItem;
struct ScreenObject;

/* a value text's formatter: the string for *value (one static buffer) */
typedef const char *(*UIValueFn)(s32 *value);

/* OverlayPicture (0x1c B): a ScreenObject placed at an offset */
typedef struct OverlayPicture {
    struct ScreenObject *object;    /* +0x00 */
    float       offsetX;            /* +0x04 */
    float       offsetY;            /* +0x08 */
    float       pivotX;             /* +0x0c the pivot's offset (0, 0: none) */
    float       pivotY;             /* +0x10 */
    s32         alpha;              /* +0x14 0xff */
    s32         field_18;           /* +0x18 */
} OverlayPicture;

/* MenuValueText_SetValue's kinds */
#define UIVAL_SCORE             0x00
#define UIVAL_LAP               0x01
#define UIVAL_LAP_TIME          0x02
#define UIVAL_RACE_TIME         0x03
#define UIVAL_BEHIND            0x04
#define UIVAL_TIME_LEFT         0x05
#define UIVAL_POSITION          0x06
#define UIVAL_SONG              0x14
#define UIVAL_SONG_TITLE        0x15
#define UIVAL_SPLIT             0x1d
#define UIVAL_PLACES            0x2c
#define UIVAL_BUSY              0x35

const char *QuadzillaUI_ObjScore(s32 *racer);                                   /* 0x002db1d0 */
const char *QuadzillaUI_ObjTargets(s32 *racer);                                 /* 0x002db270 */
const char *QuadzillaUI_ObjTargetTotal(s32 *value);                             /* 0x002db2f0 */
const char *QuadzillaUI_TreasuresFound(s32 *racer);                             /* 0x002db360 */
const char *QuadzillaUI_TreasuresLeft(s32 *value);                              /* 0x002db3d0 */
const char *QuadzillaUI_TreasureCount(s32 *value);                              /* 0x002db410 */
const char *QuadzillaUI_ObjPoints(s32 *racer);                                  /* 0x002db450 */
const char *QuadzillaUI_TimeLeftClamped(s32 *racer);                            /* 0x002db520 */
const char *QuadzillaUI_ObjCombos(s32 *racer);                                  /* 0x002db7d0 */
const char *QuadzillaUI_Lap(s32 *racer);                                        /* 0x002db860 */
const char *QuadzillaUI_LapTime(s32 *racer);                                    /* 0x002db950 */
const char *QuadzillaUI_RaceTime(s32 *racer);                                   /* 0x002dbbe0 */
const char *QuadzillaUI_Behind(s32 *racer);                                     /* 0x002dbea0 */
const char *QuadzillaUI_HillScore(s32 *racer);                                  /* 0x002dc140 */
const char *QuadzillaUI_HillCaptured(s32 *capture);                             /* 0x002dc1b0 */
const char *QuadzillaUI_HillCount(s32 *value);                                 /* 0x002dc220 */
const char *QuadzillaUI_TimeLeft(s32 *racer);                                   /* 0x002dc260 */
const char *QuadzillaUI_FirstTimeLeft(s32 *value);                              /* 0x002dc4f0 */
const char *QuadzillaUI_TagTime(s32 *racer);                                    /* 0x002dc780 */
const char *QuadzillaUI_Team1Score(s32 *value);                                   /* 0x002dca20 */
const char *QuadzillaUI_Team2Score(s32 *value);                                   /* 0x002dca60 */
const char *QuadzillaUI_HockeyClock(s32 *value);                                 /* 0x002dcaa0 */
const char *QuadzillaUI_Position(s32 *racer);                                   /* 0x002dcd20 */
const char *QuadzillaUI_QuadPosition(s32 *value);                               /* 0x002dce10 */
const char *QuadzillaUI_SongName(s32 *value);                                   /* 0x002dcea0 */
const char *QuadzillaUI_SongTitle(s32 *index);                                  /* 0x002dcf40 */
const char *QuadzillaUI_ObjectName(s32 *index);                                 /* 0x002dcfb0 */
const char *QuadzillaUI_PlaceName(s32 *place);                                  /* 0x002dd050 */
const char *QuadzillaUI_SplitTime(s32 *racerLap);                               /* 0x002dd100 */
const char *QuadzillaUI_Speed(s32 *racer);                                      /* 0x002dd410 */
const char *QuadzillaUI_TrickScore(s32 *racer);                                 /* 0x002dd4b0 */
const char *QuadzillaUI_BestLap(s32 *racer);                                    /* 0x002dd5c0 */
const char *QuadzillaUI_Laps(s32 *value);                                       /* 0x002dd880 */
const char *QuadzillaUI_Volume(s32 *group);                                     /* 0x002dd8d0 */
const char *QuadzillaUI_OverlayOnOff(s32 *value);                               /* 0x002dd920 */
const char *QuadzillaUI_Vibration(s32 *pad);                                    /* 0x002dd9c0 */
const char *QuadzillaUI_OffCourse(s32 *racer);                                  /* 0x002dda50 */
const char *QuadzillaUI_NextGroupIn(s32 *value);                                /* 0x002ddaf0 */
const char *QuadzillaUI_TagIt(s32 *racer);                                      /* 0x002ddb50 */
const char *QuadzillaUI_RespawnIn(s32 *racer);                                  /* 0x002ddbc0 */
const char *QuadzillaUI_ObjGreeting(s32 *value);                                /* 0x002ddc50 */
const char *QuadzillaUI_ObjResult(s32 *value);                                  /* 0x002ddda0 */
const char *QuadzillaUI_ObjTrophy(s32 *value);                                  /* 0x002ddee0 */
const char *QuadzillaUI_ObjCombosTotal(s32 *value);                             /* 0x002de070 */
const char *QuadzillaUI_ChampPoints(s32 *place);                                /* 0x002de0e0 */
const char *QuadzillaUI_EventPoints(s32 *place);                                /* 0x002de1a0 */
const char *QuadzillaUI_PointsNeeded(s32 *value);                               /* 0x002de220 */
const char *QuadzillaUI_ChampTitle(s32 *value);                                 /* 0x002de300 */
const char *QuadzillaUI_ChampLine1(s32 *value);                                 /* 0x002de400 */
const char *QuadzillaUI_ChampLine2(s32 *value);                                 /* 0x002de5a0 */
const char *QuadzillaUI_RestartLabel(s32 *item);                                /* 0x002de690 */
const char *QuadzillaUI_ResumeLabel(s32 *item);                                 /* 0x002de830 */
const char *QuadzillaUI_ContinueLabel(s32 *item);                               /* 0x002de9a0 */
const char *QuadzillaUI_PlayerNumber(s32 *menu);                                /* 0x002dead0 */
const char *QuadzillaUI_RacerName(s32 *racer);                                  /* 0x002deb30 */
const char *QuadzillaUI_Busy(s32 *busy);                                        /* 0x002debd0 */
const char *QuadzillaUI_ChangeRiderLabel(s32 *item);                            /* 0x002ded30 */
const char *QuadzillaUI_QuitChampLabel(s32 *item);                              /* 0x002dee20 */
const char *QuadzillaUI_QuitMainLabel(s32 *item);                               /* 0x002def10 */
const char *QuadzillaUI_Int(s32 *value);                                        /* 0x002defe0 */
const char *QuadzillaUI_Float(s32 *value);                                      /* 0x002df040 */
const char *QuadzillaUI_PlaceOf(s32 *racer);                                    /* 0x002df0b0 */
const char *QuadzillaUI_SortColumn(s32 *value);                                 /* 0x002df120 */
const char *QuadzillaUI_ChampSaveNote(s32 *value);                              /* 0x002df1f0 */
const char *QuadzillaUI_ProfileName(s32 *value);                                /* 0x002df270 */
struct MenuItem *MenuValueText_ctor(struct MenuItem *self, GameObject *owner);  /* 0x002df2d0 */
struct MenuItem *MenuValueText_dtor(struct MenuItem *self, short flag);         /* 0x002df350 */
void  MenuValueText_Refresh(struct MenuItem *self, s32 *value);                 /* 0x002df3d0 */
void  MenuValueText_SetValue(struct MenuItem *self, s32 kind);                  /* 0x002df430 */
void  MenuValueText_Place(struct MenuItem *self, s32 x, s32 y);                 /* 0x002e00c0 */
OverlayPicture *OverlayPicture_ctor(OverlayPicture *self);                      /* 0x002e0190 */
OverlayPicture *OverlayPicture_dtor(OverlayPicture *self, short flag);          /* 0x002e01f0 */
void  OverlayPicture_Place(OverlayPicture *self, s32 x, s32 y);                 /* 0x002e0250 */

#endif /* CURATED_QUADZILLA_UI_TEXT_H */

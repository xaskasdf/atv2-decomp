/* jukebox.h - curated declarations of TU "Jukebox.cpp" (0x2f87c0-0x2fa0cf,
 * its name at 0x43c6a0): the Jukebox, the race music of "audio\music.pb"
 * (songs, artists, genres) streamed by a PSXMusic through the player's
 * playlist, and UISoundList, the front end's music tracks, all started
 * together and faded in or out as a page asks.
 */
#ifndef CURATED_JUKEBOX_H
#define CURATED_JUKEBOX_H

#include "curated/game_object.h"        /* GameObject, ContainerList */
#include "curated/psx_audio.h"          /* PSXMusic, PSXSound, PSXSoundGroup */

/* a song of "audio\music.pb" (0x18 B, Mem_New'd); PSXMusic_SetTracks
   reads it as a MusicTrackDesc */
typedef struct JukeboxSong {
    char   *file;                   /* +0x00 "Filename" (the stream) */
    char   *title;                  /* +0x04 "Title" */
    s32     artist;                 /* +0x08 "Artist": the jukebox's artists[] index */
    s32     genre;                  /* +0x0c "Genre": genres[] index */
    u8      pad10[4];
    u8      flags;                  /* +0x14 JBSONG_* */
    u8      pad15[3];
} JukeboxSong;

#define JBSONG_PLAYLIST         0x01    /* in the playlist (MusicTrackDesc's bit0) */
#define JBSONG_LOCKED           0x02    /* "Locked": left out until unlocked */

/* Jukebox (vtable 0x45f390 : GameObject, 0x80 B; only the dtor is its
   own): g_jukebox while it lives */
typedef struct Jukebox {
    GameObject    base;             /* +0x00 */
    ContainerList playlist;         /* +0x30 the songs played, in order (int song indices) */
    PSXMusic     *music;            /* +0x44 a child; NULL without songs */
    ContainerList all;              /* +0x48 every song (int indices) */
    JukeboxSong **songs;            /* +0x5c [songCount] */
    s32           current;          /* +0x60 the playlist's entry playing */
    s32           songCount;        /* +0x64 "NumberOfSongs" */
    s32           genreCount;       /* +0x68 */
    s32           artistCount;      /* +0x6c */
    char        **genres;           /* +0x70 [genreCount] */
    char        **artists;          /* +0x74 [artistCount] */
    PSXSoundGroup *group;           /* +0x78 the music's */
    u8            pad7c[4];
} Jukebox;

extern Jukebox *g_jukebox;                                                      /* 0x004a96a0 */

Jukebox *Jukebox_ctor(Jukebox *self, int active);                               /* 0x002f87c0 */
Jukebox *Jukebox_dtor(Jukebox *self, short flag);                               /* 0x002f8880 */
Jukebox *Jukebox_SetGroup(Jukebox *self, PSXSoundGroup *group);                 /* 0x002f8920 */
void  Jukebox_DisableSong(Jukebox *self, s32 song);                             /* 0x002f8940 */
void  Jukebox_EnableSong(Jukebox *self, s32 song);                              /* 0x002f89d0 */
const char *Jukebox_SongName(Jukebox *self, s32 song);                          /* 0x002f8a60 */
const char *Jukebox_SongArtist(Jukebox *self, s32 song);                        /* 0x002f8a80 */
int   Jukebox_Load(Jukebox *self, const char *path);                            /* 0x002f8ab0 */
void  Jukebox_Clear(Jukebox *self);                                             /* 0x002f93a0 */
s32   Jukebox_FindCurrent(Jukebox *self);                                       /* 0x002f9540 */
void  Jukebox_Skip(Jukebox *self, int next, int stop);                          /* 0x002f9600 */
void  Jukebox_Resume(Jukebox *self, int queue);                                 /* 0x002f9790 */
void  Jukebox_SyncCurrent(Jukebox *self);                                       /* 0x002f9810 */
const char *Jukebox_TrackName(Jukebox *self, s32 entry);                        /* 0x002f9860 */

/* ------------------------------------------------------------ UISoundList */

/* a track of the list (8 B, Mem_New'd) */
typedef struct UISound {
    PSXSound *sound;                /* +0x0 */
    s32       playing;              /* +0x4 faded in */
} UISound;

/* the front end's music tracks (0x20 B, Mem_New'd by
   QuadzillaUIGlobalManager; a ContainerList of UISound * with its sound
   interface): every track plays at once, a page's own heard */
typedef struct UISoundList {
    ContainerList sounds;           /* +0x00 UISound * */
    PSXSoundInterface *audio;       /* +0x14 */
    PSXSoundGroup *group;           /* +0x18 the sounds' */
    s32           owned;            /* +0x1c the dtor destroys the sounds */
} UISoundList;

UISoundList *UISoundList_ctor(UISoundList *self, PSXSoundInterface *audio,
                              PSXSoundGroup *group, int owned);                 /* 0x002f98a0 */
UISoundList *UISoundList_dtor(UISoundList *self, short flag);                   /* 0x002f9910 */
s32   UISoundList_Add(UISoundList *self, const char *name, int stereo);         /* 0x002f99d0 */
void  UISoundList_StartAll(UISoundList *self);                                  /* 0x002f9b00 */
void  UISoundList_FadeIn(UISoundList *self, float seconds, s32 i);              /* 0x002f9ba0 */
void  UISoundList_FadeOut(UISoundList *self, float seconds, s32 i);             /* 0x002f9c20 */
void  UISoundList_Silence(UISoundList *self);                                   /* 0x002f9ca0 */
void  UISoundList_Select(UISoundList *self, float seconds, ContainerList *tracks); /* 0x002f9d20 */

/* the TU's ContainerList copies */
ContainerList *ContainerList_UISound_ctor(ContainerList *self);                 /* 0x002f9de0 */
int   ContainerList_UISound_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002f9e10 */
int   ContainerList_UISound_Add(ContainerList *self, UISound *item);            /* 0x002f9e90 */
int   ContainerList_UISound_RemoveAt(ContainerList *self, s32 i);               /* 0x002f9f10 */
UISound *ContainerList_UISound_Get(ContainerList *self, s32 i);                 /* 0x002f9f70 */
int   ContainerList_Song_Remove(ContainerList *self, s32 song);                 /* 0x002f9f90 */
int   ContainerList_UISound_Grow(ContainerList *self, s32 capacity);            /* 0x002fa030 */

#endif /* CURATED_JUKEBOX_H */

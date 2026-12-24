/* Jukebox.cpp - curated reconstruction of TU "Jukebox.cpp"
 * (0x2f87c0-0x2fa0cf, its name at 0x43c6a0; curated/jukebox.h):
 * the Jukebox, the race music read from "audio\music.pb" - its songs
 * (stream, title, artist, genre, locked), streamed by a PSXMusic child
 * through the player's playlist, stepped back and forth by the in-game
 * menus - and UISoundList, the front end's music tracks, started together
 * at an inaudible volume and faded in or out as each page asks. The TU's
 * ContainerList copies close it.
 * Quaternion.cpp ends before it; QuadzillaObjectives.cpp follows at
 * 0x2fa0d0.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/jukebox.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"     /* QuadzillaGame (g_gameConfig) */
#include "curated/sound_emitters.h"     /* AuralScape (the game's audio) */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, strlen */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9660 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9670 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a9680 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a9690 (not used) */

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern "C" void *memmove(void *dst, const void *src, u32 n);                        /* 0x0036ca18 */
/* QuadzillaUIPages.cpp's ContainerList copy */
extern s32   ContainerList_Int_Find(ContainerList *self, s32 value);            /* 0x002ac5b0 */
/* PSXAudio.cpp's (no header prototypes) */
extern PSXSound *PSXSound_ctor(PSXSound *self, PSXSoundInterface *audio, PSXSoundGroup *group,
                               int active);                                     /* 0x0014dfd0 */
extern PSXMusic *PSXMusic_ctor(PSXMusic *self, PSXSoundInterface *audio, PSXSoundGroup *group,
                               int active);                                     /* 0x0014f0a0 */

static const char kFile[] = "Jukebox.cpp";
static const char kListFile[] = "ContainerList.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define MUSIC_CALL(m, slot, T)  VIRTUAL_CALL((m), base.base.vptr, (slot), T)
#define SOUND_CALL(s, slot, T)  VIRTUAL_CALL((s), vptr, (slot), T)

Jukebox *g_jukebox;                             /* 0x004a96a0 */

/* ================================================================ Jukebox */

/* 0x002f87c0 (188 B) Jukebox::Jukebox: no songs yet */
Jukebox *Jukebox_ctor(Jukebox *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = Jukebox_vtable;
    ContainerList_Int_ctor(&self->playlist);
    ContainerList_Int_ctor(&self->all);
    ContainerList_Int_Init(&self->playlist, 1, 0x10);
    ContainerList_Int_Init(&self->all, 1, 0x10);
    self->music = NULL;
    self->songs = NULL;
    self->genres = NULL;
    self->artists = NULL;
    self->artistCount = 0;
    self->genreCount = 0;
    self->songCount = 0;
    self->group = NULL;
    self->current = 0;
    return self;
}

/* 0x002f8880 (148 B) Jukebox::~Jukebox (vtable slot 0): the songs freed
   (the music goes with the children) */
Jukebox *Jukebox_dtor(Jukebox *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = Jukebox_vtable;
        Jukebox_Clear(self);
        g_jukebox = NULL;
        if (&self->all != NULL)                  /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->all.items);
        if (&self->playlist != NULL)
            Mem_FreeUntagged(self->playlist.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002f8920 (20 B) the music's group; the jukebox becomes g_jukebox */
Jukebox *Jukebox_SetGroup(Jukebox *self, PSXSoundGroup *group)
{
    self->group = group;
    g_jukebox = self;
    return self;
}

/* 0x002f8940 (144 B) song out of the playlist; the playlist restarts */
void Jukebox_DisableSong(Jukebox *self, s32 song)
{
    if (self->songs[song]->flags & JBSONG_PLAYLIST) {
        ContainerList_Song_Remove(&self->playlist, song);
        BIT_OF(self->songs[song]->flags, 0, 0) = 0;
    }
    self->current = 0;
    if (self->music != NULL)
        MUSIC_CALL(self->music, MUSIC_SLOT_SET_PLAYLIST, void (*)(PSXMusic *, ContainerList *))(
            self->music, &self->playlist);
}

/* 0x002f89d0 (144 B) song appended to the playlist; the playlist restarts */
void Jukebox_EnableSong(Jukebox *self, s32 song)
{
    if (!(self->songs[song]->flags & JBSONG_PLAYLIST)) {
        ContainerList_Int_Add(&self->playlist, song);
        BIT_OF(self->songs[song]->flags, 0, 0) = 1;
    }
    self->current = 0;
    if (self->music != NULL)
        MUSIC_CALL(self->music, MUSIC_SLOT_SET_PLAYLIST, void (*)(PSXMusic *, ContainerList *))(
            self->music, &self->playlist);
}

/* 0x002f8a60 (24 B) */
const char *Jukebox_SongName(Jukebox *self, s32 song)
{
    return self->songs[song]->title;
}

/* 0x002f8a80 (40 B) */
const char *Jukebox_SongArtist(Jukebox *self, s32 song)
{
    return self->artists[self->songs[song]->artist];
}

/* 0x002f8ab0 (2284 B) [Songs] NumberOfSongs, Ordered; ordered files list
   [Artists] and [Genres] (NumberOf.., Artist<n>/Genre<n>) and give each
   song's as a number from 1, others name them and the tables are built
   from the names met. Each [Song <n>]: Filename, Title, Artist, Genre,
   Locked; the unlocked ones go into the playlist. Then the music is made
   from the songs (a child; dropped when it takes none). 1 */
int Jukebox_Load(Jukebox *self, const char *path)
{
    ParameterBlock pb;
    char section[0x110];
    char key[0x110];
    char value[0x108];
    u32 locked;
    s32 ordered;
    s32 i, j;
    s32 k;
    int found;
    int found2;
    PSXMusic *music;

    ParameterBlock_ctor(&pb);
    if (ParameterBlock_Open(&pb, path, 0) && ParameterBlock_SelectSection(&pb, "Songs")) {
        ParameterBlock_GetInt(&pb, "NumberOfSongs", 0, &self->songCount);
        self->songs = (JukeboxSong **)Mem_AllocTemp(self->songCount << 2, kFile, 260);
        ParameterBlock_GetInt(&pb, "Ordered", 0, &ordered);
        if (ordered) {
            ParameterBlock_SelectSection(&pb, "Artists");
            ParameterBlock_GetInt(&pb, "NumberOfArtists", 0, &self->artistCount);
            self->artists = (char **)Mem_AllocTemp(self->artistCount << 2, kFile, 267);
            for (i = 1; i <= self->artistCount; i++) {
                snprintf(key, 0x104, "Artist%d", i);
                ParameterBlock_GetString(&pb, key, "", value, -1);
                self->artists[i - 1] = (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 271);
                strcpy(self->artists[i - 1], value);
            }
            ParameterBlock_SelectSection(&pb, "Genres");
            ParameterBlock_GetInt(&pb, "NumberOfGenres", 0, &self->genreCount);
            self->genres = (char **)Mem_AllocTemp(self->genreCount << 2, kFile, 277);
            for (i = 1; i <= self->genreCount; i++) {
                snprintf(key, 0x104, "Genre%d", i);
                ParameterBlock_GetString(&pb, key, "", value, -1);
                self->genres[i - 1] = (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 281);
                strcpy(self->genres[i - 1], value);
            }
        }
        for (i = 1; i <= self->songCount; i++) {
            self->songs[i - 1] = (JukeboxSong *)Mem_New(0x18, kFile, 287);
            snprintf(section, 0x104, "Song %d", i);
            ParameterBlock_SelectSection(&pb, section);
            ParameterBlock_GetString(&pb, "Filename", "", value, -1);
            self->songs[i - 1]->file = (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 293);
            strcpy(self->songs[i - 1]->file, value);
            ParameterBlock_GetString(&pb, "Title", "", value, -1);
            self->songs[i - 1]->title = (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 297);
            strcpy(self->songs[i - 1]->title, value);

            if (ordered) {
                ParameterBlock_GetInt(&pb, "Artist", 1, &self->songs[i - 1]->artist);
                self->songs[i - 1]->artist--;
            } else {
                ParameterBlock_GetString(&pb, "Artist", "", value, -1);
                if (self->artists == NULL) {
                    self->artists = (char **)Mem_AllocTemp(4, kFile, 306);
                    self->artists[self->artistCount] =
                        (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 307);
                    strcpy(self->artists[self->artistCount], value);
                    self->songs[i - 1]->artist = self->artistCount;
                    self->artistCount++;
                } else {
                    found = 0;
                    for (j = 0; j < self->artistCount; j++) {
                        if (strcmp(value, self->artists[j]) == 0) {
                            found = 1;
                            break;
                        }
                    }
                    if (found) {
                        self->songs[i - 1]->artist = j;
                    } else {
                        self->artists = (char **)Mem_Realloc(self->artists,
                                                             (self->artistCount + 1) * 4, kFile, 326);
                        self->artists[self->artistCount] =
                            (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 330);
                        strcpy(self->artists[self->artistCount], value);
                        self->songs[i - 1]->artist = self->artistCount;
                        self->artistCount++;
                    }
                }
            }

            if (ordered) {
                ParameterBlock_GetInt(&pb, "Genre", 1, &self->songs[i - 1]->genre);
                self->songs[i - 1]->genre--;
            } else {
                ParameterBlock_GetString(&pb, "Genre", "", value, -1);
                if (self->genres == NULL) {
                    self->genres = (char **)Mem_AllocTemp(4, kFile, 345);
                    self->genres[self->genreCount] =
                        (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 346);
                    strcpy(self->genres[self->genreCount], value);
                    self->songs[i - 1]->genre = self->genreCount;
                    self->genreCount++;
                } else {
                    found2 = 0;
                    for (k = 0; k < self->genreCount; k++) {
                        if (strcmp(value, self->genres[k]) == 0) {
                            found2 = 1;
                            break;
                        }
                    }
                    if (found2) {
                        self->songs[i - 1]->genre = k;
                    } else {
                        self->genres = (char **)Mem_Realloc(self->genres,
                                                            (self->genreCount + 1) * 4, kFile, 365);
                        self->genres[self->genreCount] =
                            (char *)Mem_AllocTemp(strlen(value) << 1, kFile, 369);
                        strcpy(self->genres[self->genreCount], value);
                        self->songs[i - 1]->genre = self->genreCount;
                        self->genreCount++;
                    }
                }
            }

            ParameterBlock_GetInt(&pb, "Locked", 0, (s32 *)&locked);
            BIT_OF(self->songs[i - 1]->flags, 0, 1) = locked;
            BIT_OF(self->songs[i - 1]->flags, 0, 0) = 0;
            if (!BIT_OF(self->songs[i - 1]->flags, 0, 1))
                Jukebox_EnableSong(self, i - 1);
            ContainerList_Int_Add(&self->all, i - 1);
        }
    }

    music = (PSXMusic *)Mem_New(0x90, kFile, 391);
    if (music != NULL)
        music = (__typeof__(music))PSXMusic_ctor(music, GAME()->base.base.sound->audio, self->group, 1);
    self->music = (__typeof__(self->music))music;
    if (MUSIC_CALL(self->music, MUSIC_SLOT_SET_TRACKS,
                   PSXMusic *(*)(PSXMusic *, MusicTrackDesc **, s32))(
            self->music, (MusicTrackDesc **)self->songs, self->songCount) == NULL) {
        if (self->music != NULL) {
            if (self->music != NULL)
                MUSIC_CALL(self->music, GO_SLOT_DTOR, void (*)(PSXMusic *, short))(self->music, 1);
            self->music = NULL;
        }
    } else {
        GameObject_AddChild(&self->base, &self->music->base.base, GOEVENT_ALL);
    }
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* 0x002f93a0 (404 B) the songs, genres and artists freed, the lists
   emptied */
void Jukebox_Clear(Jukebox *self)
{
    s32 i;

    for (i = 0; i < self->songCount; i++) {
        Mem_Free(self->songs[i]->title, kFile, 409);
        Mem_Free(self->songs[i]->file, kFile, 410);
        Mem_Delete(self->songs[i]);
    }
    Mem_Free(self->songs, kFile, 414);
    for (i = 0; i < self->genreCount; i++)
        Mem_Free(self->genres[i], kFile, 417);
    Mem_Free(self->genres, kFile, 420);
    for (i = 0; i < self->artistCount; i++)
        Mem_Free(self->artists[i], kFile, 423);
    Mem_Free(self->artists, kFile, 426);
    ContainerList_Int_Clear(&self->playlist);
    ContainerList_Int_Clear(&self->all);
    self->songs = NULL;
    self->genres = NULL;
    self->artists = NULL;
    self->artistCount = 0;
    self->genreCount = 0;
    self->songCount = 0;
}

/* the call made on the object itself, without VIRTUAL_CALL's forwarder: the
   result stays inside the index expression, so the index is computed before
   the list's address */
#define MUSIC_CURRENT_TRACK(m) \
    (((VCall0<OFFSET_OF(PSXMusic, base.base.vptr), (MUSIC_SLOT_CURRENT_TRACK - 8) / 4, s32> *)(m))->call())

/* 0x002f9540 (180 B) the playlist's entry whose song the music is on
   (by stream name; -1: none) */
s32 Jukebox_FindCurrent(Jukebox *self)
{
    s32 i;
    const char *name = self->music->tracks[MUSIC_CURRENT_TRACK(self->music)].name;

    for (i = 0; i < self->playlist.count; i++) {
        if (strcmp(name, self->songs[ContainerList_Int_Get(&self->playlist, i)]->file) == 0)
            return i;
    }
    return -1;
}

/* 0x002f9600 (392 B) the playlist's next (or previous) song, wrapping;
   with stop the music only stops, else the song starts the way the music
   plays (shuffle and queued: queued) */
void Jukebox_Skip(Jukebox *self, int next, int stop)
{
    s32 song;

    Jukebox_SyncCurrent(self);
    if (next) {
        self->current = (self->current + 1) % self->playlist.count;
    } else {
        self->current--;
        if (self->current < 0)
            self->current = self->playlist.count - 1;
    }
    if (stop) {
        MUSIC_CALL(self->music, MUSIC_SLOT_STOP, void (*)(PSXMusic *, float))(self->music, 0.0f);
        return;
    }
    switch (self->music->mode) {
    case MUSIC_ONCE:
    case MUSIC_IDLE:
        song = ContainerList_Int_Get(&self->playlist, self->current);
        MUSIC_CALL(self->music, MUSIC_SLOT_PLAY_ONCE, int (*)(PSXMusic *, s32, int))(
            self->music, song, 1);
        break;
    case MUSIC_SHUFFLE:
    case MUSIC_QUEUED:
        song = ContainerList_Int_Get(&self->playlist, self->current);
        MUSIC_CALL(self->music, MUSIC_SLOT_QUEUE, int (*)(PSXMusic *, s32, int))(
            self->music, song, 1);
        break;
    case MUSIC_REPEAT:
        song = ContainerList_Int_Get(&self->playlist, self->current);
        MUSIC_CALL(self->music, MUSIC_SLOT_PLAY_REPEAT, int (*)(PSXMusic *, s32, int))(
            self->music, song, 1);
        break;
    case MUSIC_LOOP:
        song = ContainerList_Int_Get(&self->playlist, self->current);
        MUSIC_CALL(self->music, MUSIC_SLOT_PLAY_LOOP, int (*)(PSXMusic *, s32, int))(
            self->music, song, 1);
        break;
    }
}

/* 0x002f9790 (116 B) the current song played now, or (queue) queued */
void Jukebox_Resume(Jukebox *self, int queue)
{
    s32 song;

    if (queue)
        {
        song = ContainerList_Int_Get(&self->playlist, self->current);
        MUSIC_CALL(self->music, MUSIC_SLOT_QUEUE, int (*)(PSXMusic *, s32, int))(
            self->music, song, 1);
    }
    else
        {
        song = ContainerList_Int_Get(&self->playlist, self->current);
        MUSIC_CALL(self->music, MUSIC_SLOT_PLAY_ONCE, int (*)(PSXMusic *, s32, int))(
            self->music, song, 1);
    }
}

/* 0x002f9810 (80 B) current follows the song playing (the music may have
   moved on by itself) */
void Jukebox_SyncCurrent(Jukebox *self)
{
    s32 i;

    if (MUSIC_CALL(self->music, MUSIC_SLOT_IS_PLAYING, int (*)(PSXMusic *))(self->music)
        && (i = Jukebox_FindCurrent(self)) >= 0)
        self->current = i;
}

/* 0x002f9860 (60 B) the title of the playlist's entry */
const char *Jukebox_TrackName(Jukebox *self, s32 entry)
{
    return self->songs[ContainerList_Int_Get(&self->playlist, entry)]->title;
}

/* ============================================================ UISoundList */

/* 0x002f98a0 (112 B) */
UISoundList *UISoundList_ctor(UISoundList *volatile self, PSXSoundInterface *audio, PSXSoundGroup *group,
                              int owned)
{
    ContainerList_UISound_ctor(&self->sounds);
    self->audio = audio;
    self->group = group;
    self->owned = owned;
    ContainerList_UISound_Init(&self->sounds, 1, 0x10);
    return self;
}

/* 0x002f9910 (184 B) the tracks deleted (their sounds destroyed when
   owned) */
UISoundList *UISoundList_dtor(UISoundList *self, short flag)
{
    UISound *s;

    if (self != NULL) {
        while (self->sounds.count != 0) {
            s = ContainerList_UISound_Get(&self->sounds, 0);
            ContainerList_UISound_RemoveAt(&self->sounds, 0);
            if (self->owned) {
                PSXSoundGroup_DestroySound(self->group, s->sound);
                s->sound = NULL;
            }
            Mem_Delete(s);
        }
        if (&self->sounds != NULL)               /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->sounds.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002f99d0 (304 B) a looping static track (stereo: two channels) loaded
   silent; its index (-1: failed) */
s32 UISoundList_Add(UISoundList *self, const char *name, int stereo)
{
    UISound *s;
    u32 flags;
    PSXSound *sound;

    flags = SOUND_CREATE_LOOP | SOUND_CREATE_STATIC;
    if (stereo)
        flags |= SOUND_CREATE_STEREO;
    s = (UISound *)Mem_New(8, kFile, 540);
    sound = (PSXSound *)Mem_New(0x1d0, kFile, 541);
    if (sound != NULL)
        sound = (__typeof__(sound))PSXSound_ctor(sound, self->audio, self->group, 1);
    s->sound = (__typeof__(s->sound))sound;
    if (!SOUND_CALL(s->sound, SOUND_SLOT_LOAD,
                    int (*)(PSXSound *, const char *, u32, s32, void *, s32))(
            s->sound, name, flags, 3, NULL, 0)) {
        if (s->sound != NULL)
            if (s->sound != NULL)                 /* delete: its own test */
                SOUND_CALL(s->sound, GO_SLOT_DTOR, void (*)(PSXSound *, short))(s->sound, 1);
        Mem_Delete(s);
        return -1;
    }
    SOUND_CALL(s->sound, SOUND_SLOT_SET_MIX_VOLUME, int (*)(PSXSound *, s32))(s->sound, 0);
    s->playing = 0;
    if (!ContainerList_UISound_Add(&self->sounds, s))
        return -1;
    return self->sounds.count - 1;
}

/* 0x002f9b00 (148 B) every track (re)started at volume 1, none faded in */
void UISoundList_StartAll(UISoundList *self)
{
    PSXSound *sound;
    s32 i;

    for (i = 0; i < self->sounds.count; i++) {
        sound = ContainerList_UISound_Get(&self->sounds, i)->sound;
        SOUND_CALL(sound, SOUND_SLOT_SET_VOLUME, int (*)(PSXSound *, s32))(sound, 1);
        sound = ContainerList_UISound_Get(&self->sounds, i)->sound;
        SOUND_CALL(sound, SOUND_SLOT_PLAY, int (*)(PSXSound *, u32))(sound, 0);
        ContainerList_UISound_Get(&self->sounds, i)->playing = 0;
    }
}

/* 0x002f9ba0 (128 B) track i up to full volume over seconds */
void UISoundList_FadeIn(UISoundList *self, float seconds, s32 i)
{
    s32 ms = FTOI(seconds * 1000.0f);
    PSXSound *sound = ContainerList_UISound_Get(&self->sounds, i)->sound;

    SOUND_CALL(sound, SOUND_SLOT_MIX_FADE, int (*)(PSXSound *, s32, s32, s32))(sound, 100, ms, 0);
    ContainerList_UISound_Get(&self->sounds, i)->playing = 1;
}

/* 0x002f9c20 (124 B) track i down to volume 1 over seconds */
void UISoundList_FadeOut(UISoundList *self, float seconds, s32 i)
{
    s32 ms = FTOI(seconds * 1000.0f);
    PSXSound *sound = ContainerList_UISound_Get(&self->sounds, i)->sound;

    SOUND_CALL(sound, SOUND_SLOT_MIX_FADE, int (*)(PSXSound *, s32, s32, s32))(sound, 1, ms, 0);
    ContainerList_UISound_Get(&self->sounds, i)->playing = 0;
}

/* 0x002f9ca0 (116 B) every track stopped */
void UISoundList_Silence(UISoundList *self)
{
    PSXSound *sound;
    s32 i;

    for (i = 0; i < self->sounds.count; i++) {
        sound = ContainerList_UISound_Get(&self->sounds, i)->sound;
        SOUND_CALL(sound, SOUND_SLOT_STOP, int (*)(PSXSound *, s32))(sound, 0);
        ContainerList_UISound_Get(&self->sounds, i)->playing = 0;
    }
}

/* 0x002f9d20 (188 B) the tracks listed faded in, the others out, over
   seconds */
void UISoundList_Select(UISoundList *self, float seconds, ContainerList *tracks)
{
    s32 i;

    for (i = 0; i < self->sounds.count; i++) {
        if (ContainerList_UISound_Get(&self->sounds, i)->playing != 0) {
            if (ContainerList_Int_Find(tracks, i) == -1)
                UISoundList_FadeOut(self, seconds, i);
        } else if (ContainerList_Int_Find(tracks, i) >= 0) {
            UISoundList_FadeIn(self, seconds, i);
        }
    }
}

/* ===================================================== ContainerList copies */

/* 0x002f9de0 (48 B) */
ContainerList *ContainerList_UISound_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002f9e10 (124 B) room for capacity, growing by growBy */
int ContainerList_UISound_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002f9e90 (124 B) item added (grown first when full) */
int ContainerList_UISound_Add(ContainerList *self, UISound *item)
{
    if (self->count >= self->capacity
        && ContainerList_UISound_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = item;
    self->count++;
    return 1;
}

/* 0x002f9f10 (92 B) the last item moved into i */
int ContainerList_UISound_RemoveAt(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    self->items[i] = self->items[self->count - 1];
        self->count--;
        return 1;
}

/* 0x002f9f70 (20 B) */
UISound *ContainerList_UISound_Get(ContainerList *self, s32 i)
{
    return (UISound *)self->items[i];
}

/* 0x002f9f90 (156 B) the first song entry dropped, the rest moved up (the
   order kept) */
int ContainerList_Song_Remove(ContainerList *self, s32 song)
{
    s32 i;
    s32 *items;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        items = (s32 *)self->items;
        if (song == items[i]) {
            memmove(&items[i], &items[i + 1], (self->count - i - 1) * 4);
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* 0x002fa030 (152 B) room for capacity items (never shrinks; 0 when it
   need not grow) */
int ContainerList_UISound_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x4d);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043c778 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043c790 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043c7a0 */
static const void *Jukebox_typeinfo_bases[] = {              /* 0x0043c7b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Jukebox_typeinfo[2] = { "Jukebox", Jukebox_typeinfo_bases };             /* 0x0043c7c8 */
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
void *Jukebox_vtable[] = {                    /* 0x0045f390 */
    (void *)Jukebox_typeinfo, 0, (void *)Jukebox_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

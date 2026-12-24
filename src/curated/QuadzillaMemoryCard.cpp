/* QuadzillaMemoryCard.cpp - curated reconstruction of TU
 * "QuadzillaMemoryCard.cpp" (0x338f60-0x33b4ef, its name at 0x4469a0):
 * QuadzillaMemoryCard (curated/quadzilla_memory_card.h), the game's saves
 * on the four cards - a profile ("P<n>", 0x55f4 B) with its user enduros
 * ("W<n>") in "BASCUS-97211ATVFury2", the hall of fame in
 * "BASCUS-97211ATVORFH2", the lap ghosts ("G<profile><n>") in
 * "BASCUS-97211ATVORFG2", each directory made with its icon and title on
 * the first save; the room a save needs counted first; ATV Offroad Fury's
 * save looked for. Every operation takes the card's status (Slot's) and
 * answers a QMC_* code.
 * QuadzillaCameraHockey.cpp ends before it; QuadzillaUIObjects.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_memory_card.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_ui_profile.h" /* Profile_Write, Profile_Read */
#include "curated/hall_of_fame.h"       /* HallOfFame_Write, HallOfFame_Read */
#include "curated/psx_control.h"        /* PSXControl_PortState, PSXInputDevice */
#include "curated/psx_render.h"         /* Mem_*, snprintf, memcpy, memset, strlen */

extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */
extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */

static const char kFile[] = "QuadzillaMemoryCard.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define CONTROL()               ((PSXControl *)GAME()->base.base.control)

static const char s_profileDir[] = "BASCUS-97211ATVFury2";        /* 0x00446880 */
static const char s_oldGameDir[] = "BASCUS-97104ATVFury";         /* 0x004468a0 */
static const char s_hofDir[] = "BASCUS-97211ATVORFH2";            /* 0x004468f0 the file's
                                                                     name too */
static const char s_ghostDir[] = "BASCUS-97211ATVORFG2";          /* 0x00446940 */

/* the saves' backgrounds: four corners (r, g, b, a) */
static const u32 s_profileColors[4][4] = {                        /* 0x00410180 */
    { 0xce, 0xa5, 0x0a, 0xff }, { 0x6c, 0x05, 0x05, 0xff },
    { 0x8b, 0x37, 0x07, 0xff }, { 0x20, 0x01, 0x01, 0xff },
};
static const u32 s_hofColors[4][4] = {                            /* 0x004101c0 */
    { 0xce, 0xa5, 0x0a, 0xff }, { 0x6c, 0x05, 0x05, 0xff },
    { 0x8b, 0x37, 0x07, 0xff }, { 0x20, 0x01, 0x01, 0xff },
};
static const u32 s_ghostColors[4][4] = {                          /* 0x00410200 */
    { 0xce, 0xa5, 0x0a, 0xff }, { 0x6c, 0x05, 0x05, 0xff },
    { 0x8b, 0x37, 0x07, 0xff }, { 0x20, 0x01, 0x01, 0xff },
};

/* the same checks, returning straight from the operation */
#define QMC_CHECK_STATUS(status)                             do {                                                         if ((status) == 0)                                           return QMC_NO_CARD;                                  if ((status) == 2)                                           return QMC_STATUS_2;                                 if ((status) == MC_STATUS_UNFORMATTED_ERROR)                 return QMC_CARD_ERROR;                           } while (0)

/* a directory entry's modification time as one signed 64-bit number: year (16 bits),
   then month .. second a byte each, shifted and or'ed into the caller's variable one
   statement at a time (the accumulator keeps its register) */
#define QMC_MODIFIED(t, e)     {         const u8 *m_ = (const u8 *)&(e)->modify;         (t) = *(const u16 *)(m_ + 6);         (t) <<= 8; (t) |= (s64)m_[5];         (t) <<= 8; (t) |= (s64)m_[4];         (t) <<= 8; (t) |= (s64)m_[3];         (t) <<= 8; (t) |= (s64)m_[2];         (t) <<= 8; (t) |= (s64)m_[1];     }

/* a save's directory made with its icon, title and background (inlined
   three times) */
typedef unsigned int QmcQ __attribute__((mode(TI)));

/* a save's four background colours, copied whole */
typedef struct QmcColors {
    QmcQ q[4];
} QmcColors;

static inline int QuadzillaMemoryCard_MakeDir(PSXMemoryCard *card, const char *dir, const char *icon,
                                       const char *title, const u32 colors[4][4], int create)
{
    QmcColors c;
    MemoryCardSave save;

    MemoryCardSave_ctor(&save);
    MemoryCardSave_SetDir(&save, dir);
    if (PSXMemoryCard_ListSave(card, &save))
        return 1;
    if (create) {
        MemoryCardSave_SetSource(&save, "");
        MemoryCardSave_SetIcons(&save, 1, icon, NULL, NULL);
        MemoryCardSave_SetTitle(&save, title, 0xb);
        c = *(const QmcColors *)colors;
        MemoryCardSave_SetColors(&save, (u32 *)&c.q[0], (u32 *)&c.q[1], (u32 *)&c.q[2], (u32 *)&c.q[3]);
        if (PSXMemoryCard_Save(card, &save) != 0)
            return 1;
    }
    return 0;
}

/* the same, returning straight from the operation (the readers that
   return its result) */
#define QMC_READ_TOUCH(card, dir, name, out, size, checkSize)                        \
    do {                                                                             \
        MemoryCardSave save_;                                                        \
        s32 r_;                                                                      \
                                                                                     \
        MemoryCardSave_ctor(&save_);                                                 \
        MemoryCardSave_SetDir(&save_, (dir));                                        \
        if (PSXMemoryCard_ListSave((card), &save_)) {                                \
            r_ = PSXMemoryCard_ReadFile((card), (dir), (name), (out), (size), (checkSize)); \
            if (r_ == -1)                                                            \
                return QMC_READ_ERROR;                                               \
            if (r_ == 0)                                                             \
                return QMC_BAD_FILE;                                                 \
            PSXMemoryCard_Touch((card), (dir), (name));                              \
            return QMC_OK;                                                           \
        }                                                                            \
        return QMC_NO_SAVE;                                                          \
    } while (0)

#define QMC_READ(card, dir, name, out, size, checkSize)                              \
    do {                                                                             \
        MemoryCardSave save_;                                                        \
        s32 r_;                                                                      \
                                                                                     \
        MemoryCardSave_ctor(&save_);                                                 \
        MemoryCardSave_SetDir(&save_, (dir));                                        \
        if (PSXMemoryCard_ListSave((card), &save_)) {                                \
            r_ = PSXMemoryCard_ReadFile((card), (dir), (name), (out), (size), (checkSize)); \
            if (r_ == -1)                                                            \
                return QMC_READ_ERROR;                                               \
            return (r_ == 0) ? QMC_BAD_FILE : QMC_OK;                                \
        }                                                                            \
        return QMC_NO_SAVE;                                                          \
    } while (0)


/* 0x00338f60 (72 B) four cards, nothing counted */
QuadzillaMemoryCard *QuadzillaMemoryCard_ctor(QuadzillaMemoryCard *self)
{
    __construct_array(self->cards, (void *)PSXMemoryCard_ctor, (void *)PSXMemoryCard_dtor,
                      sizeof(PSXMemoryCard), 4);
    self->saveSize = 0;
    return self;
}

/* 0x00338fb0 (8 B) */
s32 QuadzillaMemoryCard_SaveSize(QuadzillaMemoryCard *self)
{
    return self->saveSize;
}

/* 0x00338fc0 (312 B) the KB a profile save on port needs: the profile (and
   its directory and icons), the hall of fame's directory, the enduros -
   what is missing */
void QuadzillaMemoryCard_ComputeSize(QuadzillaMemoryCard *self, s32 port, s32 index)
{
    MemoryCardSave save;
    float bytes = 0.0f;

    if (!QuadzillaMemoryCard_HasProfile(self, port, index)) {
        MemoryCardSave_ctor(&save);
        MemoryCardSave_SetDir(&save, s_profileDir);
        if (PSXMemoryCard_ListSave(&self->cards[port], &save))
            bytes += 33264.0f;
        else
            bytes += 111088.0f;
    }
    if (!QuadzillaMemoryCard_MakeHofDir(self, port, 0))
        bytes += 109088.0f;
    if (!QuadzillaMemoryCard_HasEnduros(self, port, index))
        bytes += 19872.0f;
    self->saveSize = (s32)(bytes / 1024.0f + 0.5f);
}

/* 0x00339100 (560 B) the profile saved last on any card (its port and
   index). 0 for none */
int QuadzillaMemoryCard_FindProfile(QuadzillaMemoryCard *self, s32 *port, s32 *index)
{
    sceMcTblGetDir table[99];
    MemoryCardSave save;
    int found = 0;
    s64 best;
    s64 t;
    s32 count;
    s32 n;
    s32 i;
    s32 e;

    n = CONTROL()->mapped;
    n = (3 >= n) ? n : 4;
    MemoryCardSave_ctor(&save);
    MemoryCardSave_SetDir(&save, s_profileDir);
    best = 0;
    for (i = 0; i < n; i++) {
        if (!QuadzillaMemoryCard_Slot(self, i, NULL) ||
            !PSXMemoryCard_GetDir(&self->cards[i], &save, 99, table, &count))
            continue;
        for (e = 0; e < count; e++) {
            if (table[e].entryName[0] != 'P')
                continue;
            QMC_MODIFIED(t, &table[e]);
            if (!(best < t))
                continue;
            switch (table[e].entryName[1]) {
            case '0':
                found = 1;
                *index = 0;
                best = t;
                *port = i;
                break;
            case '1':
                found = 1;
                *index = 1;
                best = t;
                *port = i;
                break;
            case '2':
                found = 1;
                *index = 2;
                best = t;
                *port = i;
                break;
            case '3':
                found = 1;
                *index = 3;
                best = t;
                *port = i;
                break;
            }
        }
    }
    return found;
}

/* 0x00339330 (152 B) the card of port chosen (a multitap's slots on port 0;
   else 0 is port 0, the others port 1's): whether there is one (status:
   PSXMemoryCard_Status's) */
int QuadzillaMemoryCard_Slot(QuadzillaMemoryCard *self, s32 port, s32 *status)
{
    s32 mcPort;
    s32 mcSlot;

    if (PSXControl_PortState(CONTROL(), 0) != 0) {
        mcPort = 0;
        mcSlot = port;
    } else if (port < 1) {
        mcPort = 0;
        mcSlot = 0;
    } else {
        mcPort = 1;
        mcSlot = port - 1;
    }
    return PSXMemoryCard_Select(&self->cards[port], mcPort, mcSlot, status);
}

/* 0x003393d0 (372 B) a card in any pad's slot: room says one has size KB
   free (or is unformatted), other that one holds the profiles */
int QuadzillaMemoryCard_AnyCard(QuadzillaMemoryCard *self, s32 size, s32 *room, s32 *other)
{
    PSXInputDevice *dev;
    s32 free;
    s32 n;
    s32 i;
    int found = 0;

    if (room != NULL)
        *room = 0;
    if (other != NULL)
        *other = 0;
    n = 4;
    n = (!(PSXControl_PortState(CONTROL(), 0) != 0)) ? 2 : n;
    for (i = 0; i < n; i++) {
        dev = CONTROL()->base.devices[i];
        if (!PSXMemoryCard_Select(&self->cards[i], dev->port, dev->slot, NULL))
            continue;
        found = 1;
        if (QuadzillaMemoryCard_IsFormatted(self, i, &free))
        {
            if (room != NULL && free >= size)
                *room = 1;
            if (other != NULL && QuadzillaMemoryCard_MakeProfileDir(self, i, 0))
                *other = 1;
        }
    else
        {
            if (room != NULL)
                *room = 1;
        }
    }
    return found;
}

/* 0x00339550 (136 B) whether the chosen card of port is formatted (its free
   KB) */
int QuadzillaMemoryCard_IsFormatted(QuadzillaMemoryCard *self, s32 port, s32 *freeKB)
{
    s32 st;
    PSXMemoryCard *card = &self->cards[port];

    st = PSXMemoryCard_GetStatus(card);
    PSXMemoryCard_GetSpace(card, freeKB, NULL, NULL);
    if (st == MC_STATUS_UNFORMATTED || st == MC_STATUS_UNFORMATTED_ERROR)
        return 0;
    return 1;
}

/* 0x003395e0 (108 B) an unformatted card formatted */
s32 QuadzillaMemoryCard_Format(QuadzillaMemoryCard *self, s32 port)
{
    PSXMemoryCard *card = &self->cards[port];
    s32 st = PSXMemoryCard_GetStatus(card);

    if (st == MC_STATUS_UNFORMATTED || st == MC_STATUS_UNFORMATTED_ERROR)
        return PSXMemoryCard_Format(card);
    return 0;
}

/* 0x00339650 (108 B) ATV Offroad Fury's save on the card */
int QuadzillaMemoryCard_HasOldSave(QuadzillaMemoryCard *self, s32 port)
{
    MemoryCardSave save;

    MemoryCardSave_ctor(&save);
    MemoryCardSave_SetDir(&save, s_oldGameDir);
    return PSXMemoryCard_ListSave(&self->cards[port], &save) != 0;
}

/* 0x003396c0 (304 B) the profiles' directory (made when asked) */
int QuadzillaMemoryCard_MakeProfileDir(QuadzillaMemoryCard *self, s32 port, int create)
{
    return QuadzillaMemoryCard_MakeDir(&self->cards[port], s_profileDir, "profile.ico",
                                       "ATV OffroadFury 2 Profiles", s_profileColors, create);
}

/* 0x003397f0 (304 B) the hall of fame's directory (made when asked) */
int QuadzillaMemoryCard_MakeHofDir(QuadzillaMemoryCard *self, s32 port, int create)
{
    return QuadzillaMemoryCard_MakeDir(&self->cards[port], s_hofDir, "hof.ico",
                                       "ATV OffroadFury 2 Records", s_hofColors, create);
}

/* 0x00339920 (116 B) profile index ("P<n>") on the card */
s32 QuadzillaMemoryCard_HasProfile(QuadzillaMemoryCard *self, s32 port, s32 index)
{
    char name[0x110];

    snprintf(name, 0x104, "P%d", index);
    return PSXMemoryCard_Exists(&self->cards[port], s_profileDir, name) != 0;
}

/* 0x003399a0 (220 B) a profile on any card */
int QuadzillaMemoryCard_AnySave(QuadzillaMemoryCard *self)
{
    char name[0x110];
    s32 n;
    s32 i;
    s32 k;

    if (PSXControl_PortState(CONTROL(), 0) != 0)
        n = 4;
    else
        n = 2;
    for (i = 0; i < n; i++) {
        for (k = 0; k < 4; k++) {
            snprintf(name, 0x104, "P%d", k);
            if (PSXMemoryCard_Exists(&self->cards[i], s_profileDir, name))
                return 1;
        }
    }
    return 0;
}

/* 0x00339a80 (304 B) the ghosts' directory (made when asked; index and i
   not used) */
int QuadzillaMemoryCard_MakeGhostDir(QuadzillaMemoryCard *self, s32 port, s32 index, s32 i,
                                     int create)
{
    return QuadzillaMemoryCard_MakeDir(&self->cards[port], s_ghostDir, "lapatk.ico",
                                       "ATV OffroadFury 2 Laps", s_ghostColors, create);
}

/* 0x00339bb0 (116 B) profile index's enduros ("W<n>") on the card */
int QuadzillaMemoryCard_HasEnduros(QuadzillaMemoryCard *self, s32 port, s32 index)
{
    char name[0x110];

    snprintf(name, 0x104, "W%d", index);
    return PSXMemoryCard_Exists(&self->cards[port], s_profileDir, name) != 0;
}

/* 0x00339c30 (344 B) profile index deleted with its ghosts and enduros */
s32 QuadzillaMemoryCard_Delete(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index)
{
    char name[0x110];
    s32 i;

    QMC_CHECK_STATUS(status);
    if (QuadzillaMemoryCard_HasProfile(self, port, index)) {
        for (i = 0; i < 3; i++) {
            snprintf(name, 0x104, "G%d%d", index, i);
            PSXMemoryCard_Delete(&self->cards[port], s_ghostDir, name);
        }
        snprintf(name, 0x104, "W%d", index);
        PSXMemoryCard_Delete(&self->cards[port], s_profileDir, name);
        snprintf(name, 0x104, "P%d", index);
        if (PSXMemoryCard_Delete(&self->cards[port], s_profileDir, name))
            return QMC_OK;
        return QMC_DELETE_FAILED;
    }
    return QMC_NOT_FOUND;
}

/* 0x00339d90 (380 B) a packed profile written as "P<index>" (the room
   checked, the directory made, the old file deleted) */
s32 QuadzillaMemoryCard_WriteProfile(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                     const void *data)
{
    PSXMemoryCard *card;
    char name[0x10c];
    s32 free;

    QMC_CHECK_STATUS(status);
    free = 0;
    if (!QuadzillaMemoryCard_IsFormatted(self, port, &free))
        return QMC_UNFORMATTED;
    QuadzillaMemoryCard_ComputeSize(self, port, index);
    if (free < self->saveSize)
        return QMC_FULL;
    if (!QuadzillaMemoryCard_MakeProfileDir(self, port, 1))
        return QMC_WRITE_FAILED;
    snprintf(name, 0x104, "P%d", index);
    card = &self->cards[port];
    if (PSXMemoryCard_Exists(card, s_profileDir, name) &&
        !PSXMemoryCard_Delete(card, s_profileDir, name))
        return QMC_DELETE_FAILED;
    if (!PSXMemoryCard_WriteFile(card, s_profileDir, name, data, QMC_PROFILE_SIZE, 1))
        return QMC_WRITE_FAILED;
    return QMC_OK;
}

/* 0x00339f10 (124 B) the first profile packed and saved as index */
s32 QuadzillaMemoryCard_SaveProfile(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index)
{
    struct {
        s32 size;
        u8  data[22012];
    } buf;

    Profile_Write(SETTINGS()->profiles[0], buf.data, 22000, &buf.size);
    return QuadzillaMemoryCard_WriteProfile(self, status, port, index, &buf);
}

/* 0x00339f90 (284 B) "P<index>" read (and touched) */
s32 QuadzillaMemoryCard_ReadProfile(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                    void *out)
{
    char name[0x110];

    QMC_CHECK_STATUS(status);
    snprintf(name, 0x104, "P%d", index);
    QMC_READ_TOUCH(&self->cards[port], s_profileDir, name, out, QMC_PROFILE_SIZE, 1);
}

/* 0x0033a0b0 (164 B) profile index read into the first profile; its old
   save mark from the settings' (unless its bonus quad is owned) */
s32 QuadzillaMemoryCard_LoadProfile(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index)
{
    struct {
        s32 size;
        u8  data[22012];
    } buf;
    QuadzillaSettings *s;
    s32 r;

    r = QuadzillaMemoryCard_ReadProfile(self, status, port, index, &buf);
    if (r == QMC_OK) {
        Profile_Read(SETTINGS()->profiles[0], buf.data, buf.size);
        SETTINGS()->profiles[0]->oldSave = QuadzillaUIProfile_HasBonusQuad(SETTINGS()->profiles[0]) ? 0 : SETTINGS()->profileChanged;
        SETTINGS()->profileChanged = 0;
    }
    return r;
}

/* 0x0033a160 (1444 B) profile index's name, pad, stats and options read
   into pad's (its controls applied) */
s32 QuadzillaMemoryCard_LoadPadProfile(QuadzillaMemoryCard *self, s32 status, s32 port,
                                       s32 index, s32 pad)
{
    char name[0x110];
    struct {
        s32 size;
        u8  data[22012];
    } buf;
    QuadzillaUIProfile *prof;
    void *p;
    s32 len;
    MemoryCardSave save;
    s32 r;
    s32 k;

    QMC_CHECK_STATUS(status);
    snprintf(name, 0x104, "P%d", index);
    MemoryCardSave_ctor(&save);
    MemoryCardSave_SetDir(&save, s_profileDir);
    if (PSXMemoryCard_ListSave(&self->cards[port], &save)) {
        r = PSXMemoryCard_ReadFile(&self->cards[port], s_profileDir, name, &buf, QMC_PROFILE_SIZE, 1);
        if (r == -1)
            return QMC_READ_ERROR;
        if (r == 0)
            return QMC_BAD_FILE;
        prof = (__typeof__(prof))Mem_New(0x6c8, kFile, 648);
        if (prof != NULL)
            prof = (__typeof__(prof))QuadzillaUIProfile_ctor((QuadzillaUIProfile *)prof);
        Profile_Read(prof, buf.data, buf.size);
        len = strlen(prof->saveName);
        len = (8 < len) ? 8 : len;
        strncpy(((__typeof__(SETTINGS()->profiles[0]) *)SETTINGS()->profiles)[pad]->saveName, prof->saveName, len);
        SETTINGS()->profiles[pad]->saveName[len] = '\0';
        SETTINGS()->profiles[pad]->racerNumber = prof->racerNumber;
        for (k = 0; k < PROFILE_QUADS; k++) {
            SETTINGS()->stats[0][k][pad] = prof->field_94[k];
            SETTINGS()->stats[1][k][pad] = prof->field_fc[k];
            SETTINGS()->stats[2][k][pad] = prof->field_164[k];
        }
        SETTINGS()->controlScheme[pad] = prof->scheme;
        SETTINGS()->vibration[pad] = prof->vibration;
        QuadzillaSettings_ApplyControls(SETTINGS(), pad, prof->scheme);
        SETTINGS()->cameraModes[pad] = prof->cameraMode;
        SETTINGS()->cameraPresets[pad] = prof->cameraPreset;
        SETTINGS()->field_650[pad] = prof->cameraLock;
        QuadzillaUIProfile_dtor(prof, 1);
        return QMC_OK;
    }
    return QMC_NO_SAVE;
}

/* 0x0033a710 (256 B) "P<index>"'s first 0x18 bytes (the names) */
s32 QuadzillaMemoryCard_ReadProfileName(QuadzillaMemoryCard *self, s32 status, s32 port,
                                        s32 index, void *out)
{
    char name[0x110];

    QMC_CHECK_STATUS(status);
    snprintf(name, 0x104, "P%d", index);
    QMC_READ(&self->cards[port], s_profileDir, name, out, 0x18, 0);
}

/* 0x0033a810 (260 B) profile indexA of portA copied to indexB of portB,
   with its enduros */
s32 QuadzillaMemoryCard_Copy(QuadzillaMemoryCard *self, s32 statusA, s32 statusB, s32 portA,
                             s32 indexA, s32 portB, s32 indexB)
{
    u8 profile[0x5600];
    u8 enduros[QMC_ENDUROS_SIZE];
    s32 r;

    r = QuadzillaMemoryCard_ReadProfile(self, statusA, portA, indexA, profile);
    if (r != QMC_OK)
        return r;
    r = QuadzillaMemoryCard_WriteProfile(self, statusB, portB, indexB, profile);
    if (r != QMC_OK)
        return r;
    r = QuadzillaMemoryCard_ReadEnduros(self, statusA, portA, indexA, enduros);
    if (r != QMC_OK)
        return r;
    r = QuadzillaMemoryCard_WriteEnduros(self, statusB, portB, indexB, enduros);
    if (r != QMC_OK)
        return r;
    return QMC_OK;
}

/* 0x0033a920 (380 B) the enduros written as "W<index>" */
s32 QuadzillaMemoryCard_WriteEnduros(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                     const void *data)
{
    PSXMemoryCard *card;
    char name[0x10c];
    s32 free;

    QMC_CHECK_STATUS(status);
    free = 0;
    if (!QuadzillaMemoryCard_IsFormatted(self, port, &free))
        return QMC_UNFORMATTED;
    QuadzillaMemoryCard_ComputeSize(self, port, index);
    if (free < self->saveSize)
        return QMC_FULL;
    if (!QuadzillaMemoryCard_MakeProfileDir(self, port, 1))
        return QMC_WRITE_FAILED;
    snprintf(name, 0x104, "W%d", index);
    card = &self->cards[port];
    if (PSXMemoryCard_Exists(card, s_profileDir, name) &&
        !PSXMemoryCard_Delete(card, s_profileDir, name))
        return QMC_DELETE_FAILED;
    if (!PSXMemoryCard_WriteFile(card, s_profileDir, name, data, QMC_ENDUROS_SIZE, 1))
        return QMC_WRITE_FAILED;
    return QMC_OK;
}

/* 0x0033aaa0 (560 B) the enduros saved as "W<index>": the saved ones
   (none when fresh), with the edited one put in its slot when asked */
s32 QuadzillaMemoryCard_SaveEnduros(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                    s32 addCurrent, s32 fresh)
{
    QuadzillaSettings *s;
    PSXMemoryCard *card;
    u8 buf[QMC_ENDUROS_SIZE];
    char name[0x10c];
    s32 free;
    s32 r;

    QMC_CHECK_STATUS(status);
    free = 0;
    if (!QuadzillaMemoryCard_IsFormatted(self, port, &free))
        return QMC_UNFORMATTED;
    QuadzillaMemoryCard_ComputeSize(self, port, index);
    if (free < self->saveSize)
        return QMC_FULL;
    if (!QuadzillaMemoryCard_MakeProfileDir(self, port, 1))
        return QMC_WRITE_FAILED;
    snprintf(name, 0x104, "W%d", index);
    card = &self->cards[port];
    if (PSXMemoryCard_Exists(card, s_profileDir, name)) {
        if (!fresh) {
            r = PSXMemoryCard_ReadFile(card, s_profileDir, name, buf, QMC_ENDUROS_SIZE, 1);
            if (r == -1)
                return QMC_READ_ERROR;
            if (r == 0)
                return QMC_BAD_FILE;
            if (!PSXMemoryCard_Delete(card, s_profileDir, name))
                return QMC_DELETE_FAILED;
        } else {
            memset(buf, 0, QMC_ENDUROS_SIZE);           /* (the old file kept, as the original) */
        }
    } else {
        memset(buf, 0, QMC_ENDUROS_SIZE);
    }
    if (addCurrent) {
        memcpy(buf + SETTINGS()->field_24 * 0x9b4 + SETTINGS()->field_28 * 0x33c, SETTINGS()->field_30, 0x33c);
    }
    if (!PSXMemoryCard_WriteFile(card, s_profileDir, name, buf, QMC_ENDUROS_SIZE, 1))
        return QMC_WRITE_FAILED;
    return QMC_OK;
}

/* 0x0033acd0 (256 B) "W<index>" read */
s32 QuadzillaMemoryCard_ReadEnduros(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                    void *out)
{
    char name[0x110];

    QMC_CHECK_STATUS(status);
    snprintf(name, 0x104, "W%d", index);
    QMC_READ(&self->cards[port], s_profileDir, name, out, QMC_ENDUROS_SIZE, 1);
}

/* 0x0033add0 (76 B) "W<index>" read into the UI info's enduros */
s32 QuadzillaMemoryCard_LoadEnduros(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index)
{
    u8 buf[QMC_ENDUROS_SIZE];
    s32 r;

    r = QuadzillaMemoryCard_ReadEnduros(self, status, port, index, buf);
    if (r == QMC_OK)
        memcpy((u8 *)GAME()->uiInfo + 100, buf, QMC_ENDUROS_SIZE);
    return r;
}

/* 0x0033ae20 (380 B) the hall of fame packed and saved (the room counted
   for profile index) */
s32 QuadzillaMemoryCard_SaveHallOfFame(QuadzillaMemoryCard *self, s32 status, s32 port,
                                       s32 index)
{
    struct {
        s32 size;
        u8  data[20008];
    } buf;
    PSXMemoryCard *card;
    s32 free;

    QMC_CHECK_STATUS(status);
    free = 0;
    if (!QuadzillaMemoryCard_IsFormatted(self, port, &free))
        return QMC_UNFORMATTED;
    QuadzillaMemoryCard_ComputeSize(self, port, index);
    if (free < self->saveSize)
        return QMC_FULL;
    if (!QuadzillaMemoryCard_MakeHofDir(self, port, 1))
        return QMC_WRITE_FAILED;
    card = &self->cards[port];
    if (PSXMemoryCard_Exists(card, s_hofDir, s_hofDir) &&
        !PSXMemoryCard_Delete(card, s_hofDir, s_hofDir))
        return QMC_DELETE_FAILED;
    HallOfFame_Write(SETTINGS()->hallOfFame, buf.data, 20000, &buf.size);
    if (!PSXMemoryCard_WriteFile(card, s_hofDir, s_hofDir, &buf, QMC_HOF_SIZE, 1))
        return QMC_WRITE_FAILED;
    return QMC_OK;
}

/* 0x0033afa0 (264 B) the hall of fame read back */
s32 QuadzillaMemoryCard_LoadHallOfFame(QuadzillaMemoryCard *self, s32 status, s32 port)
{
    struct {
        s32 size;
        u8  data[20012];
    } buf;
    MemoryCardSave save;
    s32 r;

    QMC_CHECK_STATUS(status);
    MemoryCardSave_ctor(&save);
    MemoryCardSave_SetDir(&save, s_hofDir);
    if (PSXMemoryCard_ListSave(&self->cards[port], &save)) {
        r = PSXMemoryCard_ReadFile(&self->cards[port], s_hofDir, s_hofDir, &buf, QMC_HOF_SIZE, 1);
        if (r == -1)
            return QMC_READ_ERROR;
        if (r == 0)
            return QMC_BAD_FILE;
        HallOfFame_Read(SETTINGS()->hallOfFame, buf.data, buf.size);
        return QMC_OK;
    }
    return QMC_NO_SAVE;
}

/* 0x0033b0b0 (548 B) profile index's ghost i saved ("G<index><i>"; the
   room counted with the ghosts' directory's) */
s32 QuadzillaMemoryCard_SaveGhost(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                  s32 i, const void *data)
{
    PSXMemoryCard *card;
    char name[0x10c];
    s32 free;

    QMC_CHECK_STATUS(status);
    free = 0;
    if (!QuadzillaMemoryCard_IsFormatted(self, port, &free))
        return QMC_UNFORMATTED;
    QuadzillaMemoryCard_ComputeSize(self, port, index);
    if (QuadzillaMemoryCard_MakeGhostDir(self, port, index, i, 0)) {
        {
            float kb = 339484 / 1024.0f;

            self->saveSize += (s32)kb;
        }
        if (free < self->saveSize)
            return QMC_FULL;
    } else {
        {
            float kb = 417308 / 1024.0f;

            self->saveSize += (s32)kb;
        }
        if (free < self->saveSize)
            return QMC_FULL;
    }
    if (!QuadzillaMemoryCard_MakeGhostDir(self, port, index, i, 1))
        return QMC_WRITE_FAILED;
    snprintf(name, 0x104, "G%d%d", index, i);
    card = &self->cards[port];
    if (PSXMemoryCard_Exists(card, s_ghostDir, name) &&
        !PSXMemoryCard_Delete(card, s_ghostDir, name))
        return QMC_DELETE_FAILED;
    if (!PSXMemoryCard_WriteFile(card, s_ghostDir, name, data, QMC_GHOST_SIZE, 1))
        return QMC_WRITE_FAILED;
    return QMC_OK;
}

/* 0x0033b2e0 (260 B) ghost i of profile index read */
s32 QuadzillaMemoryCard_LoadGhost(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                  s32 i, void *out)
{
    char name[0x110];

    QMC_CHECK_STATUS(status);
    snprintf(name, 0x104, "G%d%d", index, i);
    QMC_READ(&self->cards[port], s_ghostDir, name, out, QMC_GHOST_SIZE, 1);
}

/* 0x0033b3f0 (256 B) ghost i's first 8 bytes (its track and time) */
s32 QuadzillaMemoryCard_ReadGhost(QuadzillaMemoryCard *self, s32 status, s32 port, s32 index,
                                  s32 i, struct GhostSlot *out)
{
    char name[0x110];

    QMC_CHECK_STATUS(status);
    snprintf(name, 0x104, "G%d%d", index, i);
    QMC_READ(&self->cards[port], s_ghostDir, name, out, 8, 0);
}

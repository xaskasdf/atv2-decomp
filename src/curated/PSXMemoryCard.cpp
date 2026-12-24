/* PSXMemoryCard.cpp - curated reconstruction of TU "PSXMemoryCard.cpp"
 * (0x1a3850-0x1a4eaf, asserts at 0x4220c0): the memory card (see
 * curated/memory_card.h): PSXMemoryCard (on its MemoryCard base, no
 * vtable, 0x3d0 B) and the MemoryCardSave descriptor. SearchNode.cpp ends
 * before it; SearchPlacement.cpp follows at 0x1a4eb0.
 *
 * A card is chosen by port and slot (Select); it is ready while it is a
 * formatted PS2 card (Status). Files live in the save's directory (each
 * call changes into it); Save makes the directory with the save's data
 * stamp, its icon.sys and its icon files read from the disc.
 *
 * Checked against the disassembly.
 */
#include "curated/memory_card.h"
#include "curated/psx_audio.h"                  /* sceCdCLOCK, sceCdReadClock */
#include "curated/data_access.h"                /* File_* */
#include "curated/psx_render.h"                 /* g_fileReader, Stream_Read, Mem_*, str*, mem* */

/* libmc */
extern int sceMcGetSlotMax(int port);                                           /* 0x00378d50 */
extern int sceMcGetInfo(int port, int slot, int *type, int *free, int *format); /* 0x003795d0 */
extern int sceMcSync(int mode, int *cmd, int *result);                          /* 0x00379498 */
extern int sceMcOpen(int port, int slot, const char *name, int mode);           /* 0x00378e18 */
extern int sceMcClose(int fd);                                                  /* 0x00378f78 */
extern int sceMcSeek(int fd, int offset, int mode);                             /* 0x00379030 */
extern int sceMcRead(int fd, void *buf, int size);                              /* 0x00379198 */
extern int sceMcWrite(int fd, const void *buf, int size);                       /* 0x003792b0 */
extern int sceMcMkdir(int port, int slot, const char *name);                    /* 0x00378f40 */
extern int sceMcChdir(int port, int slot, const char *dir, char *cur);          /* 0x00379990 */
extern int sceMcGetDir(int port, int slot, const char *name, unsigned mode, int maxent,
                       sceMcTblGetDir *table);                                  /* 0x003797c0 */
extern int sceMcDelete(int port, int slot, const char *name);                   /* 0x00379ba0 */
extern int sceMcFormat(int port, int slot);                                     /* 0x00379ad0 */
extern int sceMcSetFileInfo(int port, int slot, const char *name, const sceMcTblGetDir *info,
                            unsigned valid);                                    /* 0x00379d70 */

extern void *MemoryCard_ctor(void *self);                                       /* 0x0019a360 */
extern void *MemoryCard_dtor(void *self, short flag);                           /* 0x0019a370 */
extern void  AsciiToSjis(const char *src, char *dst);                           /* 0x002ce4d0 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */

static const char kFile[] = "PSXMemoryCard.cpp";

#define MC_TYPE_PS1             1
#define MC_TYPE_PS2             2
#define MC_TYPE_PDA             3
#define MC_RDONLY               0x0001
#define MC_WRONLY               0x0002
#define MC_RDWR                 0x0003
#define MC_CREAT                0x0200
#define MC_FILEINFO_MODIFY      0x02

#define BCD_TO_BIN(b)           ((b) / 16 * 10 + (b) % 16)

/* the icon.sys light (initialized arrays) */

/* 0x001a3850 (368 B) the CD clock's BCD fields to binary (not the
   status) */
void Clock_BcdToBin(sceCdCLOCK *c)
{
    s32 hi, lo;

    hi = c->hour / 16;
    lo = c->hour % 16;
    c->hour = hi * 10 + lo;
    hi = c->minute / 16;
    lo = c->minute % 16;
    c->minute = hi * 10 + lo;
    hi = c->second / 16;
    lo = c->second % 16;
    c->second = hi * 10 + lo;
    hi = c->year / 16;
    lo = c->year % 16;
    c->year = hi * 10 + lo;
    hi = c->month / 16;
    c->month = hi * 10 + c->month % 16;
    hi = c->day / 16;
    lo = c->day % 16;
    c->day = hi * 10 + lo;
}

/* ======================================================== MemoryCardSave */

/* 0x001a39c0 (84 B) */
MemoryCardSave *MemoryCardSave_ctor(MemoryCardSave *self)
{
    self->dir[0] = '\0';
    self->iconCount = 0;
    self->source[0] = '\0';
    self->icons[0][0] = '\0';
    self->icons[1][0] = '\0';
    self->icons[2][0] = '\0';
    self->title[0] = '\0';
    self->titleBreak = 0;
    memset(self->bgColor, 0, sizeof(self->bgColor));
    return self;
}

/* 0x001a3a20 (44 B) */
void MemoryCardSave_SetDir(MemoryCardSave *self, const char *dir)
{
    strncpy(self->dir, dir, 0x1e);
    self->dir[0x1e] = '\0';
}

/* 0x001a3a50 (48 B) */
void MemoryCardSave_SetSource(MemoryCardSave *self, const char *source)
{
    strncpy(self->source, source, 0x1e);
    self->source[0x1e] = '\0';
}

/* 0x001a3a80 (212 B) count icon files: the list icon, then copy and
   delete (the list one standing in for those not given) */
void MemoryCardSave_SetIcons(MemoryCardSave *self, s32 count, const char *list,
                             const char *copy, const char *del)
{
    self->iconCount = count;
    if (self->iconCount > 0) {
        strncpy(self->icons[0], list, 0x1e);
        self->icons[0][0x1e] = '\0';
    }
    if (self->iconCount > 1) {
        strncpy(self->icons[1], copy, 0x1e);
        self->icons[1][0x1e] = '\0';
    } else {
        strncpy(self->icons[1], list, 0x1e);
        self->icons[1][0x1e] = '\0';
    }
    if (self->iconCount > 2) {
        strncpy(self->icons[2], del, 0x1e);
        self->icons[2][0x1e] = '\0';
    } else {
        strncpy(self->icons[2], list, 0x1e);
        self->icons[2][0x1e] = '\0';
    }
}

/* 0x001a3b60 (128 B) the background's four corners */
void MemoryCardSave_SetColors(MemoryCardSave *self, const void *c0, const void *c1,
                              const void *c2, const void *c3)
{
    memcpy(self->bgColor[0], c0, 0x10);
    memcpy(self->bgColor[1], c1, 0x10);
    memcpy(self->bgColor[2], c2, 0x10);
    memcpy(self->bgColor[3], c3, 0x10);
}

/* 0x001a3be0 (8 B) */
s32 MemoryCardSave_GetIconCount(MemoryCardSave *self)
{
    return self->iconCount;
}

/* 0x001a3bf0 (64 B) the title in SJIS, its second line starting at
   character lineBreak */
void MemoryCardSave_SetTitle(MemoryCardSave *self, const char *ascii, s32 lineBreak)
{
    AsciiToSjis(ascii, self->title);
    self->titleBreak = lineBreak * 2;
}

/* 0x001a3c30 (8 B) */
const char *MemoryCardSave_GetDir(MemoryCardSave *self)
{
    return self->dir;
}

/* 0x001a3c40 (8 B) */
const char *MemoryCardSave_GetSource(MemoryCardSave *self)
{
    return self->source;
}

/* 0x001a3c50 (60 B) icon file i (0 .. 2), else NULL */
const char *MemoryCardSave_GetIcon(MemoryCardSave *self, s32 i)
{
    switch (i) {
    case 0:
        return self->icons[0];
    case 1:
        return self->icons[1];
    case 2:
        return self->icons[2];
    }
    return NULL;
}

/* 0x001a3c90 (8 B) */
const char *MemoryCardSave_GetTitle(MemoryCardSave *self)
{
    return self->title;
}

/* 0x001a3ca0 (8 B) */
s32 MemoryCardSave_GetTitleBreak(MemoryCardSave *self)
{
    return self->titleBreak;
}

/* 0x001a3cb0 (16 B) background corner i */
u8 *MemoryCardSave_GetColor(MemoryCardSave *self, s32 i)
{
    return self->bgColor[i];
}

/* ========================================================= PSXMemoryCard */

/* 0x001a3cc0 (56 B) */
PSXMemoryCard *PSXMemoryCard_ctor(PSXMemoryCard *self)
{
    MemoryCard_ctor(self);
    self->port = MC_NO_PORT;
    self->slot = 0;
    self->seen = 0;
    return self;
}

/* 0x001a3d00 (84 B) */
PSXMemoryCard *PSXMemoryCard_dtor(PSXMemoryCard *self, short flag)
{
    if (self != NULL) {
        MemoryCard_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a3d60 (12 B) the chosen card's Status (a tail call) */
s32 PSXMemoryCard_GetStatus(PSXMemoryCard *self)
{
    return PSXMemoryCard_Status(self, self->port, self->slot);
}

/* 0x001a3d70 (296 B) the card in port/slot: MC_STATUS_NONE (none, a PS1
   or PDA one), MC_STATUS_UNFORMATTED(_ERROR), MC_STATUS_OK, or libmc's
   negative result for a formatted card changed since one was seen */
s32 PSXMemoryCard_Status(PSXMemoryCard *self, s32 port, s32 slot)
{
    int max, type, free, format, result;

    max = sceMcGetSlotMax(port);
    if (max < 0 || max - 1 < slot)
        return MC_STATUS_NONE;
    sceMcGetInfo(port, slot, &type, &free, &format);
    sceMcSync(0, NULL, &result);
    switch (type) {
    case MC_TYPE_PS1:
        return MC_STATUS_NONE;
    case MC_TYPE_PS2:
        if (format == 0)
            return (result < 0) ? MC_STATUS_UNFORMATTED_ERROR : MC_STATUS_UNFORMATTED;
        if (result < 0 && self->seen != 0)
            return 2;
        if (result == 0 || self->seen == 0) {
            self->seen = 1;
            return MC_STATUS_OK;
        }
        return MC_STATUS_OK;
    case MC_TYPE_PDA:
        return MC_STATUS_NONE;
    }
    return MC_STATUS_NONE;
}

/* 0x001a3ea0 (184 B) the chosen card's free space in KB (twice) and its
   size (8000); 0 unless a formatted PS2 card */
s32 PSXMemoryCard_GetSpace(PSXMemoryCard *self, s32 *free, s32 *total, s32 *free2)
{
    int type, kb, format, result;

    sceMcGetInfo(self->port, self->slot, &type, &kb, &format);
    sceMcSync(0, NULL, &result);
    if (!(type != MC_TYPE_PS2)) {
        if (format != 0) {
            if (free != NULL)
                *free = kb;
            if (total != NULL)
                *total = 8000;
            if (free2 != NULL)
                *free2 = kb;
            return 1;
        }
    }
    return 0;
}

/* 0x001a3f60 (116 B) chooses port/slot when a card is there (status:
   its Status) */
s32 PSXMemoryCard_Select(PSXMemoryCard *self, s32 port, s32 slot, s32 *status)
{
    s32 r = PSXMemoryCard_Status(self, port, slot);

    if (status != NULL)
        *status = r;
    if (r != 0) {
        self->port = port;
        self->slot = slot;
    } else
        return 0;
    return 1;
}

/* 0x001a3fe0 (120 B) */
s32 PSXMemoryCard_Format(PSXMemoryCard *self)
{
    int r, result;

    if (!(!PSXMemoryCard_IsReady(self))) {
        r = sceMcFormat(self->port, self->slot);
        sceMcSync(0, NULL, &result);
        if (r == 0)
            if (result == 0)
                return 1;
            return 0;
        return 0;
    }
    return 0;
}


/* 0x001a4060 (36 B) the save's directory is listed (into a local table) */
s32 PSXMemoryCard_ListSave(PSXMemoryCard *self, MemoryCardSave *save)
{
    sceMcTblGetDir table[99];
    s32 count;

    return PSXMemoryCard_GetDir(self, save, 99, table, &count);
}

/* 0x001a4090 (444 B) the entries of the save's directory (count: how
   many) */
s32 PSXMemoryCard_GetDir(PSXMemoryCard *self, MemoryCardSave *save, s32 maxent,
                         sceMcTblGetDir *table, s32 *count)
{
    char path[0x20];
    int result, i;

    *count = 0;
    if (PSXMemoryCard_IsReady(self)) {
        strcpy(path, "/");
        strcat(path, MemoryCardSave_GetDir(save));
        sceMcChdir(self->port, self->slot, path, NULL);
        sceMcSync(0, NULL, &result);
        if (result <= -10)
            return 0;
        if (result == 0) {
            char pattern[0x1f] = "*";                       /* (its initializer at 0x405010) */

            sceMcGetDir(self->port, self->slot, pattern, 0, maxent, table);
            sceMcSync(0, NULL, &result);
            if (result < -9)
                return 0;
            if (!(result < 0)) {
                *count = result;
                for (i = 0; i < result; i++)
                    ;                                       /* (a listing, compiled out) */
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

/* 0x001a4250 (1388 B): the save: its directory (failing if it exists), a
   data file named as it, icon.sys and the icon files read from source.
   1 when written. */
s32 PSXMemoryCard_Save(PSXMemoryCard *self, MemoryCardSave *save)
{
    char path[0x110];
    const char *pd, *pc;
    const u8 *bg;
    int made;
    u32 stamp;                      /* (the original writes 4 uninitialized bytes) */
    s64 size;
    s32 i;
    void *buf;
    s64 file;
    int fd, lastFd, result;         /* (lastFd: not set before the first file, as the original) */

    if (PSXMemoryCard_IsReady(self)) {
        strcpy(path, "/");
        strcat(path, MemoryCardSave_GetDir(save));
        sceMcMkdir(self->port, self->slot, path);
        sceMcSync(0, NULL, &made);
        if (made == 0) {

            bg = MemoryCardSave_GetColor(save, 0);
            MemoryCardSave_GetColor(save, 1);
            MemoryCardSave_GetColor(save, 2);
            MemoryCardSave_GetColor(save, 3);
            float lightDir[3][4] = {                    /* (initialisers from 0x00405030 on) */
                { 0.5f, 0.5f, 0.5f, 0.0f }, { 0.0f, -0.4f, -0.1f, 0.0f }, { -0.5f, -0.5f, 0.5f, 0.0f },
            };
            float lightColor[3][4] = {
                { 0.48f, 0.48f, 0.03f, 0.0f }, { 0.5f, 0.33f, 0.2f, 0.0f }, { 0.14f, 0.14f, 0.38f, 0.0f },
            };
            float ambient[4] = { 0.5f, 0.5f, 0.5f, 0.0f };
            char list[0x20], copy[0x20], del[0x20];
            char src[0x108];

            strcpy(list, MemoryCardSave_GetIcon(save, 0));
            strcpy(copy, MemoryCardSave_GetIcon(save, 1));
            strcpy(del, MemoryCardSave_GetIcon(save, 2));
            if (list[0] == '\0' || (pc = copy) == NULL || (pd = del) == NULL)
                return 0;
            const char *icons[3] = { list, copy, del };

            /* the data stamp: dir/dir */
            if (!PSXMemoryCard_WriteFile(self, MemoryCardSave_GetDir(save), MemoryCardSave_GetDir(save),
                                         &stamp, 4, 1))
                PSXMemoryCard_Delete(self, MemoryCardSave_GetDir(save), MemoryCardSave_GetDir(save));

            /* icon.sys */
            memset(&self->iconSys, 0, sizeof(sceMcIconSys));
            strcpy(self->iconSys.head, "PS2D");
            if (MemoryCardSave_GetTitle(save) == NULL)
                return 0;
            strcpy(self->iconSys.titleName, MemoryCardSave_GetTitle(save));
            self->iconSys.offsLF = (u16)MemoryCardSave_GetTitleBreak(save);
            self->iconSys.transRate = 0x60;
            memcpy(self->iconSys.bgColor, bg, 0x40);
            memcpy(self->iconSys.lightDir, lightDir, 0x30);
            memcpy(self->iconSys.lightColor, lightColor, 0x30);
            memcpy(self->iconSys.ambient, ambient, 0x10);
            strcpy(self->iconSys.fnameView, icons[0]);
            strcpy(self->iconSys.fnameCopy, icons[1]);
            strcpy(self->iconSys.fnameDel, icons[2]);
            if (!PSXMemoryCard_WriteFile(self, MemoryCardSave_GetDir(save), "icon.sys", &self->iconSys,
                                         sizeof(sceMcIconSys), 0))
                return 0;

            /* the icons, from the disc into the directory (WriteFile changed to it) */
            for (i = 0; i < MemoryCardSave_GetIconCount(save); i++) {
                snprintf(src, 0x104, "%s%s", MemoryCardSave_GetSource(save), icons[i]);
                file = File_Open(g_fileReader, src, "r");
                if (file == -1)
                    return 0;
                File_Seek(g_fileReader, file, 0, 2);
                size = File_Tell(g_fileReader, file);
                buf = Mem_Alloc(size, kFile, 579);
                File_Seek(g_fileReader, file, 0, 0);
                Stream_Read(g_fileReader, file, buf, size, 1);
                File_Close(g_fileReader, file);
                sceMcOpen(self->port, self->slot, icons[i], MC_CREAT | MC_RDWR);
                sceMcSync(0, NULL, &result);
                fd = result;
                if (fd < 0) {
                    if (buf != NULL)
                        Mem_FreeUntagged(buf);
                    sceMcClose(lastFd);                         /* (the last file's, as the original) */
                    sceMcSync(0, NULL, &result);
                    return 0;
                }
                lastFd = fd;
                sceMcWrite(fd, buf, size);
                sceMcSync(0, NULL, &result);
                if (result < 0) {
                    if (buf != NULL)
                        Mem_FreeUntagged(buf);
                    sceMcClose(fd);
                    sceMcSync(0, NULL, &result);
                    return 0;
                }
                if (buf != NULL)
                    Mem_FreeUntagged(buf);
                sceMcClose(fd);
                sceMcSync(0, NULL, &result);
                if (result < 0)
                    break;
            }
            return 1;
        }
    }
    return 0;
}

/* 0x001a47c0 (164 B) into the directory dir */
s32 PSXMemoryCard_Chdir(PSXMemoryCard *self, const char *dir)
{
    char path[0x2c];
    int result;

    if (!(!PSXMemoryCard_IsReady(self))) {
        strcpy(path, "/");
        strcat(path, dir);
        sceMcChdir(self->port, self->slot, path, NULL);
        sceMcSync(0, NULL, &result);
        if (result < -9)
            return 0;
        if (result == 0)
            return 1;
    }
    return 0;
}

/* 0x001a4870 (356 B) dir/name made of size bytes of buf (and, with
   appendSize, the size after them) */
s32 PSXMemoryCard_WriteFile(PSXMemoryCard *self, const char *dir, const char *name,
                            const void *buf, s32 size, s32 appendSize)
{
    int r, fd, result;
    s32 sizeCopy = size;

    if (PSXMemoryCard_IsReady(self)) {
        if (!PSXMemoryCard_Chdir(self, dir))
            return 0;
        r = sceMcOpen(self->port, self->slot, name, MC_CREAT | MC_WRONLY);
        sceMcSync(0, NULL, &fd);
        if (r != 0)
            return 0;
        if (!(fd < 0)) {
            sceMcWrite(fd, buf, size);
            sceMcSync(0, NULL, &result);
            if (appendSize != 0) {
                sceMcWrite(fd, &sizeCopy, 4);
                sceMcSync(0, NULL, &result);
            }
            if (!(result > 0)) {
                sceMcClose(fd);
                sceMcSync(0, NULL, &result);
                return 0;
            }
            sceMcClose(fd);
            sceMcSync(0, NULL, &result);
            return (result != 0) ^ 1;
        }
    }
    return 0;
}

/* 0x001a49e0 (188 B) dir/name can be opened */
s32 PSXMemoryCard_Exists(PSXMemoryCard *self, const char *dir, const char *name)
{
    int fd, result;

    if (!(!PSXMemoryCard_IsReady(self) || !PSXMemoryCard_Chdir(self, dir))) {
        if (sceMcOpen(self->port, self->slot, name, MC_RDONLY) != 0)
            return 0;
        sceMcSync(0, NULL, &fd);
        if (!(fd < 0)) {
            sceMcClose(fd);
            sceMcSync(0, NULL, &result);
            return (result != 0) ^ 1;
        }
    }
    return 0;
}

/* 0x001a4aa0 (428 B) size bytes of dir/name into buf; with checkSize,
   the size stored after them must match (-1 if not) */
s32 PSXMemoryCard_ReadFile(PSXMemoryCard *self, const char *dir, const char *name,
                           void *buf, s32 size, s32 checkSize)
{
    int fd, result;
    s32 stored = 0;

    if (PSXMemoryCard_IsReady(self)) {
        if (!PSXMemoryCard_Chdir(self, dir))
            return 0;
        if (sceMcOpen(self->port, self->slot, name, MC_RDONLY) != 0)
            return 0;
        sceMcSync(0, NULL, &fd);
        if (!(fd < 0)) {
            if (checkSize != 0) {
                sceMcSeek(fd, size, 0);
                sceMcSync(0, NULL, &result);
                sceMcRead(fd, &stored, 4);
                sceMcSync(0, NULL, &result);
                if (stored != size) {
                    sceMcClose(fd);
                    sceMcSync(0, NULL, &result);
                    return -1;
                }
                sceMcSeek(fd, 0, 0);
                sceMcSync(0, NULL, &result);
            }
            sceMcRead(fd, buf, size);
            sceMcSync(0, NULL, &result);
            if (!(result > 0))
                return 0;                                           /* (left open, as the original) */
            sceMcClose(fd);
            sceMcSync(0, NULL, &result);
            return (result != 0) ^ 1;
        }
    }
    return 0;
}

/* 0x001a4c50 (84 B) a card is chosen and ready (or unformatted) */
s32 PSXMemoryCard_IsReady(PSXMemoryCard *self)
{
    s32 r;

    if (self->port == MC_NO_PORT)
        return 0;
    r = PSXMemoryCard_Status(self, self->port, self->slot);
    switch (r) {
    case MC_STATUS_UNFORMATTED:
    case MC_STATUS_OK:
        return 1;
    }
    return 0;
}

/* 0x001a4cb0 (364 B) dir/name's modification time set to the CD clock's */
s32 PSXMemoryCard_Touch(PSXMemoryCard *self, const char *dir, const char *name)
{
    sceMcTblGetDir entry;
    sceCdCLOCK clock;
    u32 tries;
    int result;

    if (!(!PSXMemoryCard_IsReady(self))) {
        PSXMemoryCard_Chdir(self, dir);
        sceMcGetDir(self->port, self->slot, name, 0, 1, &entry);
        if (!(sceMcSync(0, NULL, &result) > 0))
            return 0;
        for (tries = 0; sceCdReadClock(&clock) == 0 && tries < 1000000; tries++)
            ;
        if (tries > 1000000)
            return 0;
        if (clock.stat != 0)
            return 0;
        Clock_BcdToBin(&clock);
        {
            sceMcStDateTime *t = &entry.modify;

            t->sec = clock.second;
            t->min = clock.minute;
            t->hour = clock.hour;
            t->day = clock.day;
            t->month = clock.month;
            t->year = clock.year + 2000;
        }
        sceMcSetFileInfo(self->port, self->slot, name, &entry, MC_FILEINFO_MODIFY);
        if (sceMcSync(0, NULL, &result) == 0)
            return 1;
    }
    return 0;
}

/* 0x001a4e20 (132 B) dir/name deleted */
s32 PSXMemoryCard_Delete(PSXMemoryCard *self, const char *dir, const char *name)
{
    int result;

    if (!(!PSXMemoryCard_IsReady(self))) {
        PSXMemoryCard_Chdir(self, dir);
        sceMcDelete(self->port, self->slot, name);
        sceMcSync(0, NULL, &result);
        if (!(result != 0))
            return 1;
    }
    return 0;
}

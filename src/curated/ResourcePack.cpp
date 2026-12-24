/* ResourcePack.cpp - curated reconstruction of the TU at 0x2ff360-0x2ff81f
 * (no asserts; the name is ours): the resource packs. A stage (the front
 * end, an event, a track) opens a pack named after it, the name's
 * extension made ".res": an archive mounted on g_fileReader whose files
 * are then read from it. With build set and the pack absent, the reader
 * is reset and keeps every file opened, and Close writes those into the
 * pack (when its mask is in g_resPackFlags). Suspend and Resume stop and
 * restart the keeping around reads that do not belong in the pack.
 * PSXEcoSystem.cpp ends before it; QuadzillaUIEventHandler.cpp follows
 * at 0x2ff820 (its file name string follows ".res").
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/quadzilla_game.h"
#include "curated/data_access.h"
#include "curated/psx_render.h"         /* g_fileReader */
#include "curated/vu0.h"
#include "curated/v4.h"

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_dat_004a97c0;                                 /* 0x004a97c0 */

extern int   DataAccess_Init(DataAccess *self, s32 archiveCount, s32 handleCount, s32 cacheSize,
                             s32 bufferCount);                                  /* 0x0017ea40 */
extern int   DataAccess_WriteArchive(DataAccess *self, const char *path, s32 hdr, s32 table,
                                     s32 encrypt, s32 version, const void *extra, s32 extraSize,
                                     s32 clearKeep);                            /* 0x00182290 */
extern void  DataAccess_SetKeepOpen(DataAccess *self, s32 keep);                /* 0x00182c90 */
extern s32   DataAccess_SetDiscOnly(DataAccess *self, s32 discOnly);           /* 0x00182eb0 */
extern "C" char *strcpy(char *dst, const char *src);                                /* 0x0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* 0x0036f788 */

/* the vector header (static initializer 0x004504f0; not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9770 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9780 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9790 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a97a0 */

s32   g_resPacksOn = 1;                         /* 0x00408a40 0: Open does nothing */
static char s_packPath[0x100] = "";             /* 0x00408a50 the pack's name, ".res" (initialised data) */
u32   g_resPackFlags;                           /* 0x004a97b0 the masks whose packs Close
                                                   builds (set by the front end) */
static s32 s_discOnly;                          /* 0x004a97b8 never set: Open, Suspend and
                                                   Resume take discOnly when set */
s32   g_resPackMounted;                         /* 0x004a97c8 a pack is being built (the
                                                   reader keeps the files opened) */

#define RESPACK_READER          ((DataAccess *)g_fileReader)

/* the name's extension made ".res" (one added when it has none) */
static inline void ResourcePack_SetPath(const char *name)
{
    char *p;

    strcpy(s_packPath, name);
    p = s_packPath;
    p = strrchr(s_packPath, '.');
    if (p != NULL)
        strcpy(p, ".res");
    else
        strcat(s_packPath, ".res");
}

/* 0x002ff360 (524 B) the pack of name mounted (start, data: where its
   bytes are), the reader then disc-only with discOnly; with build the
   reader instead reset to keep the files opened, the pack to be written
   by Close. reset: the reader reset first */
void ResourcePack_Open(const char *name, s32 mask, s32 build, s32 start, s32 discOnly,
                       s32 reset, s32 data)
{
    (void)mask;
    if (g_resPackMounted != 0 || g_resPacksOn == 0 || name == NULL)
        return;
    if (build != 0 && g_resPackMounted != 0)
        return;
    if (reset != 0 && g_resPackMounted == 0)
        DataAccess_Init(RESPACK_READER, 1, 10, 0x100000, 8);
    if (s_discOnly != 0)
        discOnly = 1;
    ResourcePack_SetPath(name);
    if (build != 0 && g_resPackMounted == 0) {
        DataAccess_Init(RESPACK_READER, 1, 10, 0x100000, 8);
        DataAccess_SetKeepOpen(RESPACK_READER, 1);
        g_resPackMounted = 1;
    } else if (DataAccess_Mount(RESPACK_READER, s_packPath, start, (const u8 *)data, 0, 0, NULL,
                                0, NULL, 0)) {
        DataAccess_SetDiscOnly(RESPACK_READER, discOnly);
    }
}

/* 0x002ff570 (448 B) the pack of name unmounted (the reader then
   disc-only with discOnly); one being built (build, mask in
   g_resPackFlags) written from the files kept instead, the reader reset.
   Mask 0x10 builds a pack not on the disc */
void ResourcePack_Close(const char *name, s32 mask, s32 build, s32 discOnly)
{
    if (name != NULL) {
        ResourcePack_SetPath(name);
        if (mask == 0x10 && !File_Exists(g_fileReader, s_packPath))
            build = 1;
        if (build != 0 && (mask & g_resPackFlags) != 0 && g_resPackMounted != 0) {
            DataAccess_SetKeepOpen(RESPACK_READER, 0);
            DataAccess_WriteArchive(RESPACK_READER, s_packPath, 1, 1, 0, 0, NULL, 0, 1);
            DataAccess_Init(RESPACK_READER, 1, 10, 0x100000, 8);
            g_resPackMounted = 0;
        } else if (DataAccess_UnmountByName(RESPACK_READER, s_packPath, 1)) {
            DataAccess_SetDiscOnly(RESPACK_READER, discOnly);
        }
    }
}

/* 0x002ff730 (8 B) nothing */
void ResourcePack_Mark(s32 mask, void *owner)
{
    (void)mask;
    (void)owner;
}

/* 0x002ff740 (108 B) the files opened no longer kept (keepClosed, a pack
   being built); disc-only with discOnly (and s_discOnly) */
void ResourcePack_Suspend(int keepClosed, int discOnly)
{
    if (g_resPackMounted != 0 && keepClosed != 0)
        DataAccess_SetKeepOpen(RESPACK_READER, 0);
    DataAccess_SetDiscOnly(RESPACK_READER, discOnly != 0 && s_discOnly != 0);
}

/* 0x002ff7b0 (108 B) the files opened kept again */
void ResourcePack_Resume(int keepClosed, int discOnly)
{
    if (g_resPackMounted != 0 && keepClosed != 0)
        DataAccess_SetKeepOpen(RESPACK_READER, 1);
    DataAccess_SetDiscOnly(RESPACK_READER, discOnly != 0 && s_discOnly != 0);
}

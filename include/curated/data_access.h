/* data_access.h - DataAccess (TU DataAccess.cpp), the game's file layer
 * g_fileReader: archives (packed files on disc, read in 0x6000-byte
 * blocks, optionally through a table of block sizes, with a CD stream
 * cache) and host files, opened by name into handles. For the curated
 * TUs.
 */
#ifndef CURATED_DATA_ACCESS_H
#define CURATED_DATA_ACCESS_H

#include "curated/game_object.h"              /* BaseObject */

#define DATA_BLOCK              0x6000

/* an archive (0x28 B) */
typedef struct DataArchive {
    s32         index;              /* +0x00 its slot */
    char       *path;               /* +0x04 */
    s32         pos;                /* +0x08 the read position in its data */
    u32         flags;              /* +0x0c DATAARC_* */
    void       *file;               /* +0x10 the host file (fopen) */
    s32         size;               /* +0x14 */
    s32         dataOffset;         /* +0x18 where its blocks start in the file */
    s32         tableOffset;        /* +0x1c the block size table's place in the file */
    u32         tableSize;          /* +0x20 */
    u8          key;                /* +0x24 DATAARC_XOR */
    u8          pad25[3];
} DataArchive;

#define DATAARC_FREE            0x001
#define DATAARC_PACK            0x002   /* mounted (Mount) */
#define DATAARC_FILE            0x004   /* a host file (OpenHostFile) */
#define DATAARC_WRITE           0x010   /* opened to write: kept open, its size read back */
#define DATAARC_CLOSING         0x020   /* being unmounted */
#define DATAARC_TABLE           0x040   /* blocks sized by the table (compressed) */
#define DATAARC_80              0x080
#define DATAARC_STREAM          0x100   /* read through the CD stream cache */
#define DATAARC_BLOCKHDR        0x200   /* a block takes one byte more */
#define DATAARC_XOR             0x400   /* with DATAARC_80: blocks xored by a running key */

/* an open file of an archive (0x20 B) */
typedef struct DataHandle {
    s32         archive;            /* +0x00 */
    s32         buffer;             /* +0x04 its read buffer, -1 */
    char       *name;               /* +0x08 */
    s32         offset;             /* +0x0c in the archive */
    s32         pos;                /* +0x10 */
    s32         size;               /* +0x14 */
    u32         flags;              /* +0x18 DATAHANDLE_* */
    void       *owner;              /* +0x1c the object sharing it (File_OpenShared) */
} DataHandle;

#define DATAHANDLE_FREE         0x1
#define DATAHANDLE_OPEN         0x4
#define DATAHANDLE_KEEP         0x8     /* not freed on close */

/* a read buffer (0x18 B) */
typedef struct DataBuffer {
    u8         *data;               /* +0x00 0x6000 B */
    u8          pad04[4];
    s64         handle;             /* +0x08 its handle; -1 free, -2 not allocated */
    s32         pos;                /* +0x10 the archive position its data starts at */
    u8          pad14[4];
} DataBuffer;

/* the CD stream cache (0x18 B) */
typedef struct DataCache {
    u8        **chunks;             /* +0x00 chunkCount chunks */
    s32        *chunkSizes;         /* +0x04 */
    s32         archive;            /* +0x08 the archive streamed, -1 */
    s32         size;               /* +0x0c the chunks' bytes */
    s32         firstBlock;         /* +0x10 the blocks held, -1 */
    s32         lastBlock;          /* +0x14 */
} DataCache;

/* DataAccess (vtable 0x4534a0 : BaseObject, 0x148 B) */
typedef struct DataAccess {
    BaseObject  base;               /* +0x000 */
    s32         freeArchive;        /* +0x010 a free archive slot, -1 */
    DataArchive *archives;          /* +0x014 */
    s32         archiveCount;       /* +0x018 */
    s32         open[4];            /* +0x01c the archives whose files are open, the latest
                                       first, -1 */
    s32        *openFirst;          /* +0x02c &open[0] */
    s32        *openLast;           /* +0x030 &open[3] */
    DataCache   cache;              /* +0x034 */
    u16        *blockSizes;         /* +0x04c the streamed archive's table */
    DataBuffer  buffers[8];         /* +0x050 */
    s32         freeBuffer;         /* +0x110 -1 */
    s32         chunkCount;         /* +0x114 8 */
    s32         freeHandle;         /* +0x118 -1 */
    DataHandle *handles;            /* +0x11c */
    s32         handleCount;        /* +0x120 */
    s32         keepOpen;           /* +0x124 handles opened now get DATAHANDLE_KEEP */
    s64         field_128;          /* +0x128 the handle File_OpenShared opened last, -1 */
    s64         lastFound;          /* +0x130 the handle FindHandle found last */
    s32         hostFiles;          /* +0x138 1: names not in an archive are host files */
    s32         streaming;          /* +0x13c the cache is filling */
    s32         field_140;          /* +0x140 an asynchronous CD read runs */
} DataAccess;

/* archives (an .lsi, a pack) */
int   DataAccess_Mount(DataAccess *self, const char *name, s32 start, const u8 *data, s32 decrypt,
                       s32 unused, void *extra, s32 extraMax, s32 *extraRead,
                       s32 noCheck);                                            /* 0x0017ecf0 */
int   DataAccess_UnmountByName(DataAccess *self, const char *name, s32 force);  /* 0x0017f890 */

/* the file functions (g_fileReader is the reader; a file is a handle) */
s64   File_Open(void *reader, const char *path, const char *mode);              /* 0x00181c00 */
int   File_OpenShared(struct DataAccess *self, const char *path, const char *mode, s64 *file,
                      struct TextureMap **owner, s32 handle);                   /* 0x00182d30 */
int   File_Close(struct DataAccess *self, s64 file);                                       /* 0x00181ac0 */
int   File_Exists(void *reader, const char *path);                              /* 0x00182210 */
int   File_Eof(void *reader, s64 file);                                         /* 0x001803b0 */
s64   File_Tell(void *reader, s64 file);                                        /* 0x001803f0 */
int   File_Seek(void *reader, s64 file, s64 offset, s32 whence);                /* 0x00180410 */
s32   File_ReadBytes(struct DataAccess *self, s64 file, void *dst, u32 n);                 /* 0x00180930 */
char *File_Gets(struct DataAccess *self, s64 file, char *buf, s32 max);                    /* 0x0017ff20 */
s32   File_Write(struct DataAccess *self, s64 file, const void *data, s32 size, s32 count); /* 0x00180460 */
void  File_GetSectors(struct DataAccess *self, s64 file, u32 *info, s32 base);             /* 0x00184f50 */

#endif /* CURATED_DATA_ACCESS_H */

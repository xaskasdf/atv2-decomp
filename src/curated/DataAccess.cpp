/* DataAccess.cpp - curated reconstruction of TU "DataAccess.cpp"
 * (0x17e630-0x184fff, asserts at 0x420910): DataAccess (vtable 0x4534a0 :
 * BaseObject), the game's file layer g_fileReader (0x4975b0). See
 * curated/data_access.h. Track.cpp ends before it; PSXTextureTransfer.cpp
 * follows at 0x185000.
 *
 * Part 1 (0x17e630-0x17fcbf): setup (ctor, dtor, Reset, Init), mounting
 * archives and opening host files, the handles' table, unmounting, and
 * UseArchive (the archive's file made the latest open one: at most four
 * stay open).
 * Part 2 (0x17fcc0-0x180f5f): freeing handles and archive slots, the file
 * functions (Gets, Flush, Eof, Tell, Seek, Write, Stream_Read, ReadBytes)
 * and filling the stream cache from a block (StartBlock, StartMemory).
 * The file functions take the reader and the handle as the other curated
 * TUs declare them (void *, s64 of which only the low word is used).
 * Part 3 (0x180f60-0x18228f): ReadAt (plain, buffered and streamed reads),
 * File_Close, File_Open, OpenHandle, FindHandle, ClearOpen, Clear and
 * File_Exists.
 * Part 4 (0x182290-0x183c5f): WriteArchive (a development packer), the
 * owners of shared handles, File_OpenShared, the read buffers' count, the
 * stream cache (chunks: fill, copy, inflate) and the CD read helpers.
 * Part 5 (0x183c60-0x184fff): the archive header parsers (from memory and
 * from the file) and File_GetSectors.
 *
 * Checked against the disassembly. Handles are s64 indices (File_Open's
 * result); the open-list update UseArchive does is inlined in the read
 * functions.
 */
#include "curated/data_access.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"                /* Mem_*, string functions */
#include "curated/psx_file_io.h"       /* the file layer */

/* inlined in the binary */
extern "C" inline char *strchr(const char *s, int c)
{
    char ch;
    const char *p = s;

    while ((ch = *p) != 0 && ch != c)
        p++;
    return (ch == c) ? (char *)p : 0;
}

/* later in the TU */
void DataAccess_Reset(DataAccess *self);
int  DataAccess_Init(DataAccess *self, s32 archiveCount, s32 handleCount, s32 cacheSize,
                    s32 bufferCount);
void DataAccess_ClearOpen(DataAccess *self);
void DataAccess_FreeArchive(DataAccess *self, DataArchive *arc);
void DataAccess_FreeHandle(DataAccess *self, s64 handle);
int  DataAccess_UnmountAll(DataAccess *self, s32 force);
int  DataAccess_Unmount(DataAccess *self, DataArchive *arc, s32 force);
int  DataAccess_AddHandle(DataAccess *self, const char *name, s32 archive, s32 offset, s32 size,
                          s64 *out, s32 growBy);
int  DataAccess_UseArchive(DataAccess *self, DataArchive *arc, s32 pos);
void DataAccess_StartBlock(DataAccess *self, DataArchive *arc, s32 block);
void DataAccess_StartMemory(DataAccess *self, DataArchive *arc, const u8 *data);
void DataAccess_SetBufferCount(DataAccess *self, s32 count);
void DataAccess_SetStreamArchive(DataAccess *self, s32 archive);
int  DataAccess_CacheInit(DataAccess *self, DataCache *cache, s32 size);
void DataAccess_CacheRelease(DataAccess *self, DataCache *cache);
int  DataAccess_ParseMemory(DataAccess *self, const void *data, const char *name, u32 *flags,
                            s32 left, s32 decrypt, u8 *key, s32 *tableSize, s32 *tableOffset,
                            s32 extraMax, void *extra, s32 *extraRead, s32 *dataOffset,
                            s32 buffer, s32 archive, s32 *size);
int  DataAccess_ParseFile(DataAccess *self, const char *name, u32 *flags, s32 left,
                          s32 decrypt, u8 *key, s32 *tableSize, s32 *tableOffset, s32 extraMax,
                          void *extra, s32 *extraRead, s32 *dataOffset, s32 buffer, s32 archive,
                          s32 *size);

static const char kFile[] = "DataAccess.cpp";


/* --------------------------------------------------------------- part 1 */

/* 0x0017e630 (456 B) DataAccess::DataAccess: one archive slot, ten
   handles, a 1 MB stream cache, eight read buffers */
DataAccess *DataAccess_ctor(DataAccess *volatile self)
{
    s32 i;

    BaseObject_ctor(self);
    self->base.vptr = DataAccess_vtable;
    self->keepOpen = 0;
    self->freeArchive = -1;
    self->archiveCount = 0;
    self->archives = NULL;
    self->freeHandle = -1;
    self->handleCount = 0;
    self->handles = NULL;
    self->field_128 = -1;
    self->lastFound = -1;
    { DataAccess * s_ = self; s_->openFirst = &s_->open[0]; }
    { DataAccess * s_ = self; s_->openLast = &s_->open[3]; }
    self->freeBuffer = -1;
    self->hostFiles = 1;
    self->chunkCount = 8;
    self->cache.chunks = NULL;
    self->cache.size = 0;
    self->cache.archive = -1;
    self->cache.firstBlock = -1;
    self->cache.lastBlock = -1;
    self->blockSizes = NULL;
    self->cache.chunkSizes = NULL;
    for (i = 0; i < 8; i++) {
        self->buffers[i].data = NULL;
        self->buffers[i].handle = -2;
        self->buffers[i].pos = -DATA_BLOCK;
    }
    DataAccess_Init(self, 1, 10, 0x100000, 8);
    return self;
}

/* 0x0017e800 (104 B) DataAccess::~DataAccess (vtable slot 0) */
DataAccess *DataAccess_dtor(DataAccess *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = DataAccess_vtable;
        DataAccess_Reset(self);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0017e870 (456 B) everything unmounted and freed: archives, handles,
   the stream (stopped), the cache and the read buffers */
void DataAccess_Reset(DataAccess *self)
{
    s32 i;

    if (self->archives != NULL && self->handles != NULL)
        DataAccess_UnmountAll(self, 1);
    if (self->open != NULL)
        DataAccess_ClearOpen(self);
    if (self->archives != NULL) {
        for (i = 0; i < self->archiveCount; i++)
            DataAccess_FreeArchive(self, &self->archives[i]);
        Mem_Free(self->archives, kFile, 125);
        self->archives = NULL;
    }
    if (self->handles != NULL) {
        for (i = 0; i < self->handleCount; i++)
            DataAccess_FreeHandle(self, i);
        Mem_Free(self->handles, kFile, 136);
        self->handles = NULL;
    }
    if (self->cache.archive != -1 && self->archives[self->cache.archive].file != NULL)
        Cd_Stop();
    DataAccess_CacheRelease(self, &self->cache);
    if (self->blockSizes != NULL) {
        Mem_Free(self->blockSizes, kFile, 155);
        self->blockSizes = NULL;
    }
    for (i = 0; i < 8; i++) {
        if (self->buffers[i].data != NULL) {
            Mem_Free(self->buffers[i].data, kFile, 164);
            self->buffers[i].data = NULL;
        }
        self->buffers[i].handle = -2;
        self->buffers[i].pos = -DATA_BLOCK;
    }
}

/* 0x0017ea40 (680 B) the tables made anew: archiveCount archive slots and
   handleCount handles (one each when the memory is short), the cache of
   cacheSize bytes and bufferCount read buffers; the cache's result */
int DataAccess_Init(DataAccess *self, s32 archiveCount, s32 handleCount, s32 cacheSize,
                    s32 bufferCount)
{
    s32          i, r;

    DataAccess_Reset(self);
    self->archiveCount = archiveCount;
    self->archives = (DataArchive *)Mem_AllocTemp(self->archiveCount * sizeof(DataArchive), kFile,
                                                  198);
    self->freeArchive = 0;
    self->streaming = 0;
    self->field_140 = 0;
    if (self->archives == NULL) {
        self->archiveCount = 1;
        self->archives = (DataArchive *)Mem_AllocTemp(self->archiveCount * sizeof(DataArchive),
                                                      kFile, 209);
    }
    if (self->archives == NULL) {
        self->archiveCount = 0;
        self->freeArchive = -1;
    } else {
        for (i = 0; i < self->archiveCount; i++) {
            self->archives[i].flags = DATAARC_FREE;
            self->archives[i].path = NULL;
            self->archives[i].pos = 0;
            self->archives[i].size = 0;
            self->archives[i].file = NULL;
            self->archives[i].index = i;
            self->archives[i].dataOffset = 0;
            self->archives[i].tableSize = 0;
            self->archives[i].tableOffset = 0;
            self->archives[i].key = 0;
        }
    }
    self->handleCount = handleCount;
    self->handles = (DataHandle *)Mem_AllocTemp(self->handleCount << 5, kFile, 243);
    self->freeHandle = 0;
    if (self->handles == NULL) {
        self->handleCount = 1;
        self->handles = (DataHandle *)Mem_AllocTemp(self->handleCount << 5, kFile, 252);
    }
    if (self->handles == NULL) {
        self->handleCount = 0;
        self->freeHandle = -1;
    } else {
        for (i = 0; i < self->handleCount; i++) {
            self->handles[i].flags = DATAHANDLE_FREE;
            self->handles[i].name = NULL;
            self->handles[i].archive = 0;
            self->handles[i].offset = 0;
            self->handles[i].pos = 0;
            self->handles[i].size = 0;
            self->handles[i].buffer = 0;
            self->handles[i].owner = NULL;
        }
    }
    self->field_128 = -1;
    self->lastFound = -1;
    r = DataAccess_CacheInit(self, &self->cache, cacheSize);
    DataAccess_SetBufferCount(self, bufferCount);
    DataAccess_ClearOpen(self);
    return r;
}

/* 0x0017ecf0 (1224 B) mounts the archive name (a file, or the image at
   data): unless noCheck an archive of that name is unmounted first when
   it is closing (else it is mounted already: 1). The header is parsed
   (ParseMemory / ParseFile, given a free read buffer; decrypt asks for
   the key, up to extraMax bytes of extra data go to extra) into a new
   archive slot; with data, or with start, the archive is made the open one and
   its first block read. The parser's result, 0 when it failed */
int DataAccess_Mount(DataAccess *self, const char *name, s32 start, const u8 *data, s32 decrypt,
                     s32 unused, void *extra, s32 extraMax, s32 *extraRead, s32 noCheck)
{
    DataArchive *arc;
    s32          buffer = -1, idx, found, i, r;
    DataArchive *last;
    s32          size = 0;
    u32          flags = 0;
    s32          dataOffset = 0, tableSize = 0, tableOffset = 0;
    u8           key = 0;

    if (noCheck == 0 && 1 < self->archiveCount) {
        arc = self->archives;
        last = &self->archives[self->archiveCount - 1];
        do {
            if (arc->path != NULL && !stricmp(arc->path, name)) {
                if (arc->flags & DATAARC_CLOSING) {
                    DataAccess_Unmount(self, arc, 1);
                    arc = last;
                } else {
                    return 1;
                }
            }
            arc++;
        } while (arc != last);
    }

    /* a read buffer for the parser */
    if (self->freeBuffer != -1) {
        buffer = self->freeBuffer;
        self->buffers[self->freeBuffer].handle = -1;
        self->buffers[self->freeBuffer].pos = -DATA_BLOCK;
        self->freeBuffer = -1;
    } else {
        found = 0;
        i = 0;
        do {
            __typeof__(&self->buffers[0]) b = &self->buffers[i];

            if (b->handle != -2 &&
                (b->handle == -1 || !(self->handles[(s32)b->handle].flags & DATAHANDLE_OPEN))) {
                b->pos = -DATA_BLOCK;
                b->handle = -1;
                buffer = i;
                found = 1;
            }
            i++;
        } while (i < 8 && !found);
        if (!found)
            buffer = -1;
    }

    idx = self->freeArchive;
    if (idx == -1) {
        self->archiveCount++;
        self->archives = (DataArchive *)Mem_Realloc(self->archives,
                                                    self->archiveCount * sizeof(DataArchive),
                                                    kFile, 412);
        if (self->archives == NULL)
            return 0;
        idx = self->archiveCount - 1;
        self->freeArchive = -1;
        arc = &self->archives[idx];
        arc->flags = DATAARC_FREE;
        arc->file = NULL;
        arc->index = idx;
        arc->path = NULL;
        arc->pos = 0;
        arc->size = 0;
        arc->key = 0;
    } else {
        self->freeArchive = -1;
        if (1 < self->archiveCount) {
            s32 j, more;

            j = idx;
            more = 1;
            do {
                j++;
                if (!(j < self->archiveCount))
                    j = 0;
                if (j == idx) {
                    more = 0;
                } else if (self->archives[j].flags & DATAARC_FREE) {
                    self->freeArchive = j;
                    more = 0;
                }
            } while (more);
        }
    }
    if (data != NULL)
        r = DataAccess_ParseMemory(self, data, name, &flags, unused, decrypt, &key, &tableSize,
                                   &tableOffset, extraMax, extra, extraRead, &dataOffset, buffer,
                                   idx, &size);
    else
        r = DataAccess_ParseFile(self, name, &flags, unused, decrypt, &key, &tableSize,
                                 &tableOffset, extraMax, extra, extraRead, &dataOffset, buffer,
                                 idx, &size);
    self->freeBuffer = buffer;
    if (r != 0) {
        arc = &self->archives[idx];
        arc->flags = flags | DATAARC_PACK;
        arc->file = NULL;
        arc->path = (char *)Mem_AllocTemp(strlen(name) + 1, kFile, 517);
        strcpy(arc->path, name);
        arc->pos = 0;
        arc->size = size;
        arc->dataOffset = dataOffset;
        arc->tableSize = tableSize;
        arc->tableOffset = tableOffset;
        arc->key = key;
        if (data != NULL) {
            DataAccess_UseArchive(self, arc, 0);
            DataAccess_StartMemory(self, arc, data);
        } else {
            if (start) {
                DataAccess_UseArchive(self, arc, 0);
                DataAccess_StartBlock(self, arc, 0);
            }
        }
    } else {
        DataAccess_FreeArchive(self, &self->archives[idx]);
        self->freeArchive = idx;
    }
    return r;
}

/* 0x0017f1c0 (1012 B) a host file opened as an archive of its own (mode
   given "b"; DATAARC_WRITE for "w", "a" or "+") with one handle for it in
   out; 0 when it cannot be opened */
int DataAccess_OpenHostFile(DataAccess *self, const char *path, const char *mode, s64 *out)
{
    DataArchive *arc;
    char         m[16];
    s32          ok = 1;
    s32          size = 0;
    void        *file;
    s32          idx;
    s32          i, more;

    idx = self->freeArchive;
    if (idx == -1) {
        self->archiveCount++;
        self->archives = (DataArchive *)Mem_Realloc(self->archives,
                                                    self->archiveCount * sizeof(DataArchive),
                                                    kFile, 580);
        if (self->archives == NULL)
            return 0;
        idx = self->archiveCount - 1;
        self->freeArchive = -1;
        arc = &self->archives[idx];
        arc->flags = DATAARC_FREE;
        arc->file = NULL;
        arc->index = idx;
        arc->path = NULL;
        arc->pos = 0;
        arc->size = 0;
        arc->key = 0;
    } else {
        self->freeArchive = -1;
        if (1 < self->archiveCount) {
            i = idx;
            more = 1;
            do {
                i++;
                if (!(i < self->archiveCount))
                    i = 0;
                if (i == idx) {
                    more = 0;
                } else if (self->archives[i].flags & DATAARC_FREE) {
                    self->freeArchive = i;
                    more = 0;
                }
            } while (more);
        }
    }
    {
        strcpy(m, mode);
        if (strchr(m, 'b') == NULL)
            strcat(m, "b");
        file = fopen(path, m);
        if (file == NULL) {
            ok = 0;
        } else {
            fseek(file, 0, 2);
            size = ftell(file);
            if (!DataAccess_AddHandle(self, path, idx, 0, size, out, 5)) {
                ok = 0;
                fclose(file);
            }
        }
        if (ok != 0) {
            arc = &self->archives[idx];
            arc->flags = DATAARC_FILE;
            arc->file = file;
            arc->pos = 0;
            arc->size = size;
            arc->path = (char *)Mem_AllocTemp(strlen(path) + 1, kFile, 669);
            strcpy(arc->path, path);
            if (strchr(mode, 'w') != NULL || strchr(mode, 'a') != NULL || strchr(mode, '+') != NULL)
                arc->flags |= DATAARC_WRITE;
            arc->dataOffset = 0;
            arc->tableSize = 0;
            arc->tableOffset = 0;
            arc->key = 0;
            arc->index = idx;
        } else {
            DataAccess_FreeArchive(self, &self->archives[idx]);
            self->freeArchive = idx;
        }
        return ok;
    }
}

/* 0x0017f5c0 (720 B) a handle for the file name of archive (offset, size)
   into out; none new when one of that name exists. The table grows by
   growBy (at least one) when full. 0 when it cannot grow */
int DataAccess_AddHandle(DataAccess *self, const char *name, s32 archive, s32 offset, s32 size,
                         s64 *out, s32 growBy)
{
    DataHandle *h;
    s32         i, n, idx, j, more;

    for (i = 0; i < self->handleCount; i++) {
        if (self->handles[i].name != NULL && !stricmp(name, self->handles[i].name))
            return 1;
    }
    if (self->freeHandle == -1) {
        growBy = (growBy > 1) ? growBy : 1;
        n = self->handleCount + growBy;
        self->handles = (DataHandle *)Mem_Realloc(self->handles, n << 5, kFile, 727);
        if (self->handles == NULL)
            return 0;
        self->freeHandle = self->handleCount;
        do {
            self->handles[self->handleCount].flags = DATAHANDLE_FREE;
            self->handles[self->handleCount].name = NULL;
            self->handles[self->handleCount].archive = 0;
            self->handles[self->handleCount].offset = 0;
            self->handles[self->handleCount].pos = 0;
            self->handles[self->handleCount].size = 0;
            self->handles[self->handleCount].buffer = 0;
            self->handles[self->handleCount].owner = NULL;
            self->handleCount++;
        } while (self->handleCount != n);
    }
    idx = self->freeHandle;
    self->freeHandle = -1;
    if (1 < self->handleCount) {
        j = idx + 1;
        if (j == self->handleCount)
            j = 0;
        more = 1;
        do {
            if (self->handles[j].flags & DATAHANDLE_FREE) {
                self->freeHandle = j;
                more = 0;
            } else {
                j++;
                if (j == self->handleCount)
                    j = 0;
                if (j == idx)
                    more = 0;
            }
        } while (more);
    }
    h = &self->handles[idx];
    h->flags = 0;
    h->name = (char *)Mem_AllocTemp(strlen(name) + 1, kFile, 782);
    strcpy(h->name, name);
    h->archive = archive;
    h->offset = offset;
    h->pos = 0;
    h->size = size;
    h->buffer = 0;
    h->owner = NULL;
    if (out != NULL)
        *out = idx;
    return 1;
}

/* 0x0017f890 (236 B) the archive name unmounted (see Unmount); 0 when
   there is none */
int DataAccess_UnmountByName(DataAccess *self, const char *name, s32 force)
{
    DataArchive *arc = self->archives, *last;

    if (arc == NULL)
        return 0;
    last = &arc[self->archiveCount - 1];
    if (1 < self->archiveCount) {
        do {
            if (arc->path != NULL && !stricmp(arc->path, name))
                return DataAccess_Unmount(self, arc, force);
            arc++;
        } while (arc != last);
    }
    if (arc->path != NULL && !stricmp(arc->path, name))
        return DataAccess_Unmount(self, arc, force);
    return 0;
}

/* 0x0017f980 (252 B) an archive marked closing and its handles freed;
   unless force, an open or used handle keeps the archive itself mounted.
   1 */
int DataAccess_Unmount(DataAccess *self, DataArchive *arc, s32 force)
{
    DataHandle *h;
    s32         done = 1, i;

    arc->flags |= DATAARC_CLOSING;
    i = 0;
    do {
        h = &self->handles[i];
        if (h->archive == arc->index) {
            if (force)
                DataAccess_FreeHandle(self, i);
            else if (h->owner != NULL || (h->flags & DATAHANDLE_OPEN))
                done = 0;
            else
                DataAccess_FreeHandle(self, i);
        }
        i++;
    } while (i < self->handleCount);
    if (done)
        DataAccess_FreeArchive(self, arc);
    return 1;
}

/* 0x0017fa80 (192 B) every archive unmounted, the open list emptied; 1 */
int DataAccess_UnmountAll(DataAccess *self, s32 force)
{
    DataArchive *arc = self->archives, *last = &self->archives[self->archiveCount - 1];
    s32          ok = 1;

    if (1 < self->archiveCount) {
        do {
            if (!DataAccess_Unmount(self, arc, force))
                ok = 0;
            arc++;
        } while (arc != last);
    }
    if (!DataAccess_Unmount(self, arc, force))
        ok = 0;
    DataAccess_ClearOpen(self);
    return ok;
}

/* 0x0017fb40 (384 B) arc made the latest open archive (the oldest of four
   closed when it was not among them, unless it writes; the stream follows
   a DATAARC_STREAM one), its file opened when closed, its position set to
   pos. 0 when the file cannot be opened (inlined in the read functions) */
int DataAccess_UseArchive(DataAccess *self, DataArchive *arc, s32 pos)
{
    DataArchive *old;
    s32         *p, found;

    if (*self->openFirst != arc->index) {
        found = 0;
        p = self->openFirst;
        do {
            p++;
            if (*p == arc->index) {
                do {
                    *p = p[-1];
                    p--;
                } while (p > self->openFirst);
                found = 1;
                *self->openFirst = arc->index;
                p = self->openLast;
            }
        } while (p != self->openLast);
        if (!found) {
            if (*self->openLast != -1) {
                old = &self->archives[*self->openLast];
                if (!(old->flags & DATAARC_WRITE) && old->file != NULL) {
                    fclose(old->file);
                    old->file = NULL;
                }
            }
            p = self->openLast;
            do {
                *p = p[-1];
                p--;
            } while (p > self->openFirst);
            *self->openFirst = arc->index;
        }
        if (arc->flags & DATAARC_STREAM)
            DataAccess_SetStreamArchive(self, arc->index);
    }
    if (arc->file == NULL) {
        arc->file = fopen(arc->path, "rb");
        if (arc->file == NULL)
            return 0;
    }
    arc->pos = pos;
    return 1;
}

/* DataAccess_UseArchive inlined (File_Gets, File_Write, Stream_Read, File_ReadBytes) */
static inline int DataAccess_UseArchive_In(DataAccess *self, DataArchive *arc, s32 pos)
{
    DataArchive *old;
    s32         *p, found;

    if (*self->openFirst != arc->index) {
        found = 0;
        p = self->openFirst;
        do {
            p++;
            if (*p == arc->index) {
                do {
                    *p = p[-1];
                    p--;
                } while (p > self->openFirst);
                found = 1;
                *self->openFirst = arc->index;
                p = self->openLast;
            }
        } while (p != self->openLast);
        if (!found) {
            if (*self->openLast != -1) {
                old = &self->archives[*self->openLast];
                if (!(old->flags & DATAARC_WRITE) && old->file != NULL) {
                    fclose(old->file);
                    old->file = NULL;
                }
            }
            p = self->openLast;
            do {
                *p = p[-1];
                p--;
            } while (p > self->openFirst);
            *self->openFirst = arc->index;
        }
        if (arc->flags & DATAARC_STREAM)
            DataAccess_SetStreamArchive(self, arc->index);
    }
    if (arc->file == NULL) {
        arc->file = fopen(arc->path, "rb");
        if (arc->file == NULL)
            return 0;
    }
    arc->pos = pos;
    return 1;
}

/* --------------------------------------------------------------- part 2 */

extern s64   __divdi3(s64 a, s64 b);                                            /* FUN_003b2ba0 */

s64  DataAccess_ReadAt(DataAccess *self, DataArchive *arc, s32 buffer, void *dst, u32 n);
void DataAccess_CacheClear(DataAccess *self, DataCache *cache);
s32  DataAccess_CacheFill(DataAccess *self, DataCache *cache, s32 n, void *file);
s32  DataAccess_CacheFillMemory(DataAccess *self, DataCache *cache, s32 n, const u8 *data);

#define READER(r)               ((DataAccess *)(r))
#define HANDLE(self, f)         (&(self)->handles[(s32)(f)])

/* 0x0017fcc0 (192 B) a handle freed (its name too); its read buffer is
   let go (marked free, and made the next free one when it was this
   handle's) */
void DataAccess_FreeHandle(DataAccess *self, s64 handle)
{
    DataHandle *h = &self->handles[(s32)handle];
    s64 *bh;

    if (h->buffer != -1) {
        bh = (s64 *)(h->buffer * sizeof(DataBuffer) + (u8 *)self->buffers + 8);
        if (*bh == handle) {
            *bh = -1;
            self->freeBuffer = h->buffer;
        }
    }
    if (h->name != NULL) {
        Mem_Free(h->name, kFile, 1052);
        h->name = NULL;
    }
    h->buffer = 0;
    h->pos = 0;
    h->archive = 0;
    h->flags = DATAHANDLE_FREE;
    h->owner = NULL;
    h->size = 0;
    h->offset = 0;
    self->freeHandle = (s32)handle;
}

/* 0x0017fd80 (308 B) an archive slot freed: off the open list (the last
   open one moved into its place), off the stream, its file closed */
void DataAccess_FreeArchive(DataAccess *self, DataArchive *arc)
{
    s32  v;
    s32  found = 0;
    s32 *p = self->openFirst, *q;

    do {
        if (*p == arc->index) {
            q = self->openLast;
            v = *q;
            if (v != -1) {
                *p = v;
                found = 1;
                *self->openLast = -1;
            } else {
                do {
                    q--;
                    v = *q;
                    if (v != -1) {
                        *p = v;
                        found = 1;
                        *q = -1;
                    }
                } while (q != p && !found);
            }
        }
        p++;
    } while (p <= self->openLast && !found);
    if (arc->index == self->cache.archive)
        DataAccess_SetStreamArchive(self, -1);
    self->freeArchive = arc->index;
    if (arc->file != NULL) {
        fclose(arc->file);
        arc->file = NULL;
    }
    if (arc->path != NULL) {
        Mem_Free(arc->path, kFile, 1134);
        arc->path = NULL;
    }
    arc->flags = DATAARC_FREE;
    arc->pos = 0;
    arc->size = 0;
    arc->dataOffset = 0;
    arc->tableSize = 0;
    arc->tableOffset = 0;
    arc->key = 0;
}

/* 0x0017fec0 (84 B) the file's size (zero extended) in size and 0 in pos;
   -1 with neither */
int File_GetPosSize(void *reader, s64 file, s64 *pos, s64 *size)
{
    if (pos == NULL && size == NULL)
        return -1;
    if (pos != NULL)
        *pos = 0;
    if (size != NULL)
        *size = (u32)HANDLE(READER(reader), file)->size;
    return 0;
}

/* the first c in s, or NULL (inlined twice in File_Gets) */
static inline char *Gets_Chr(char *s, char c)
{
    char ch;

    while ((ch = *s) != 0 && ch != c)
        s++;
    return (ch == c) ? s : NULL;
}

/* 0x0017ff20 (1064 B) a line of the file into buf (at most max - 2
   characters, read up to the block's end and once more past it when no
   newline came; "\r\n" becomes "\n"); buf, NULL at the end or on a
   failed read (buf emptied) */
char *File_Gets(DataAccess *self, s64 file, char *buf, s32 max)
{
    DataHandle  *h = HANDLE(self, file);
    s32          pos = h->pos;
    s32          left;
    DataArchive *arc;
    s64          n;
    char        *end;
    s64          toEnd, total;
    s32          k;
    char        *nl;

    left = h->size - pos;
    if (left <= 0) {
        *buf = '\0';
        return NULL;
    }
    arc = &self->archives[h->archive];
    if (DataAccess_UseArchive_In(self, arc, h->offset + pos)) {   /* inlined */
        toEnd = (h->pos / DATA_BLOCK + 1) * DATA_BLOCK - h->pos;
        k = max - 2;
        k = (left < k) ? left : k;
        k = ((s32)toEnd < k) ? (s32)toEnd : k;
        n = k;
        total = n;
        if (!DataAccess_ReadAt(self, arc, h->buffer, buf, n)) {
            *buf = '\0';
            return NULL;
        }
        end = buf + n;
        *end = '\0';
        nl = Gets_Chr(buf, '\n');
        if (nl == NULL && n != left) {
            left = (left < max - 2) ? left : max - 2;
            n = left - toEnd;
            if (!DataAccess_ReadAt(self, arc, h->buffer, end, n)) {
                *buf = '\0';
                return NULL;
            }
            end[n] = '\0';
            n += total;
            nl = Gets_Chr(buf, '\n');
        }
        if (nl != NULL) {
            n = nl - buf + 1;
            if (buf < nl && nl[-1] == '\r') {
                nl--;
                *nl = '\n';
            }
            nl[1] = '\0';
        }
        h->pos += n;
        return buf;
    }
    return NULL;
}

/* 0x00180350 (84 B) fflush of the archive's file (a stub: 0) */
int File_Flush(void *reader, s64 file)
{
    DataAccess *self = READER(reader);
    if (self->archives[HANDLE(self, file)->archive].file != NULL)
        return fflush(self->archives[HANDLE(self, file)->archive].file);
    return 0;
}

/* 0x001803b0 (52 B) -1 at the end of the file, else 0 */
int File_Eof(void *reader, s64 file)
{
    DataHandle *h = HANDLE(READER(reader), file);

    if (!((u32)h->pos >= (u32)h->size))
        return 0;
    return -1;
}

/* 0x001803f0 (28 B) */
s64 File_Tell(void *reader, s64 file)
{
    return HANDLE(READER(reader), file)->pos;
}

/* 0x00180410 (72 B) whence 0 from the start, 2 from the end, else from
   here; 0 */
int File_Seek(void *reader, s64 file, s64 offset, s32 whence)
{
    DataHandle *h = HANDLE(READER(reader), file);

    if (whence == 0)
        h->pos = 0;
    else if (whence == 2)
        h->pos = h->size;
    h->pos += (s32)offset;
    return 0;
}

/* 0x00180460 (596 B) fwrite to the archive's file (a stub writing none);
   the count written */
s32 File_Write(DataAccess *self, s64 file, const void *data, s32 size, s32 count)
{
    DataHandle  *h = HANDLE(self, file);
    DataArchive *arc = &self->archives[h->archive];
    s32          n;
    u64          bytes;

    if (DataAccess_UseArchive_In(self, arc, h->offset + h->pos)) {   /* inlined */
        if (arc->pos != ftell(arc->file))
            fseek(arc->file, arc->pos, 0);
        n = fwrite(data, size, count, arc->file);
        bytes = (u32)(n * size);
        h->pos += (s32)((s64)(bytes << 32) >> 32);   /* the count re-sign-extended from its low word */
        arc->pos += bytes;
        return n;
    }
    return 0;
}

/* 0x001806c0 (624 B) count items of size bytes read from the file stream
   (a handle) into dst, no further than its end: count, 0, or for a short
   read the bytes asked divided by the bytes read (as written) */
int Stream_Read(DataAccess *self, s64 stream, void *dst, u32 size, s32 count)
{
    DataHandle  *h = HANDLE(self, (s32)stream);
    DataArchive *arc = &self->archives[h->archive];
    s32          n;
    s64          cnt, r;

    if (DataAccess_UseArchive_In(self, arc, h->offset + h->pos)) {   /* inlined */
        n = size * count;
        n = (n < (s32)(h->size - h->pos)) ? n : h->size - h->pos;
        cnt = n;
        if (cnt <= 0)
            return 0;
        r = DataAccess_ReadAt(self, arc, h->buffer, dst, cnt);
        h->pos += r;
        if (r != cnt) {
            if (r != 0)
                return (s32)(cnt / r);
        } else {
            return count;
        }
    }
    return 0;
}

/* 0x00180930 (568 B) n bytes (no further than the end) read into dst; the
   bytes read */
s32 File_ReadBytes(DataAccess *self, s64 file, void *dst, u32 n)
{
    DataHandle  *h = HANDLE(self, file);
    DataArchive *arc = &self->archives[h->archive];
    s64          r;
    s64          cnt;

    if (DataAccess_UseArchive_In(self, arc, h->offset + h->pos)) {   /* inlined */
        n = ((s32)n < (s32)(h->size - h->pos)) ? n : h->size - h->pos;
        cnt = (s32)n;
        if (cnt <= 0)
            return 0;
        r = DataAccess_ReadAt(self, arc, h->buffer, dst, cnt);
        h->pos += r;
        return r;
    }
    return 0;
}

/* the blocks the cache holds from firstBlock on, n bytes of them */
static inline void CacheBlocks(DataAccess *self, s32 n, s32 table, s32 hdr)
{
    u16 *p;

    if (table) {
        self->cache.lastBlock = self->cache.firstBlock;
        p = &self->blockSizes[self->cache.firstBlock];
        do {
            n -= *p + hdr;
            p++;
            if (*p < n)
                self->cache.lastBlock++;
        } while (n > 0);
    } else {
        self->cache.lastBlock = self->cache.firstBlock + n / (hdr + DATA_BLOCK);
        if (n % (hdr + DATA_BLOCK) != 0)
            self->cache.lastBlock--;
    }
}

/* 0x00180b70 (568 B) the stream cache filled from the archive's file at
   block (the CD stopped first; the block table read in when the cache is
   empty; with DATAARC_BLOCKHDR the cache cleared and streamed). Inlined
   twice in ReadAt */
void DataAccess_StartBlock(DataAccess *self, DataArchive *arc, s32 block)
{
    u16 *p;
    s32 table, hdr, off, i, n;

    Cd_Stop();
    self->field_140 = 0;
    table = arc->flags & DATAARC_TABLE;
    hdr = 0;
    if (arc->flags & DATAARC_BLOCKHDR)
        hdr = 1;
    if (self->cache.firstBlock == -1 && table) {
        if (self->blockSizes != NULL)
            Mem_Free(self->blockSizes, kFile, 1541);
        self->blockSizes = (u16 *)Mem_AllocTemp(arc->tableSize, kFile, 1543);
        fseek(arc->file, arc->tableOffset, 0);
        File_ReadRaw(self->blockSizes, arc->tableSize, arc->file);
    }
    if (hdr)
        DataAccess_CacheClear(self, &self->cache);
    off = arc->dataOffset;
    if (table) {
        if (block > 0) {
            p = self->blockSizes;
            i = 0;
            do {
                off += *p + hdr;
                i++;
                p++;
            } while (i != block);
        }
    } else {
        off += block * (hdr + DATA_BLOCK);
    }
    fseek(arc->file, off, 0);
    n = arc->size - off;
    n = (!(n < self->cache.size)) ? self->cache.size : n;
    if (hdr) {
        self->streaming = 1;
        n = DataAccess_CacheFill(self, &self->cache, n, arc->file);
    } else {
        n = DataAccess_CacheFill(self, &self->cache, n, arc->file);
    }
    self->cache.firstBlock = block;
    CacheBlocks(self, n, table, hdr);
}

/* 0x00180db0 (424 B) the cache filled from an archive image in memory
   (Mount with data), from its first block */
void DataAccess_StartMemory(DataAccess *self, DataArchive *arc, const u8 *data)
{
    const u8 *p = data;
    s32 table, hdr, n;
    const u8 *src;

    table = arc->flags & DATAARC_TABLE;
    hdr = 0;
    if (arc->flags & DATAARC_BLOCKHDR)
        hdr = 1;
    if (self->cache.firstBlock == -1 && table) {
        if (self->blockSizes != NULL)
            Mem_Free(self->blockSizes, kFile, 1652);
        self->blockSizes = (u16 *)Mem_AllocTemp(arc->tableSize, kFile, 1654);
        p += arc->tableOffset;
        memcpy(self->blockSizes, p, arc->tableSize);
    }
    if (hdr)
        DataAccess_CacheClear(self, &self->cache);
    src = data + arc->dataOffset;
    n = arc->size - arc->dataOffset;
    n = (!(n < self->cache.size)) ? self->cache.size : n;
    n = DataAccess_CacheFillMemory(self, &self->cache, n, src);
    self->cache.firstBlock = 0;
    CacheBlocks(self, n, table, hdr);
}

/* --------------------------------------------------------------- part 3 */


void DataAccess_CacheTake(DataAccess *self, DataCache *cache, s32 pos, s32 len);  /* 0x00183990 */
void DataAccess_CacheCopy(DataAccess *self, DataCache *cache, u8 *dst, s32 pos);   /* 0x001837e0 */
void DataAccess_CacheInflate(DataAccess *self, DataCache *cache, u8 *dst, s32 len,
                             s32 pos);                                           /* 0x00183620 */
void DataAccess_OpenHandle(DataAccess *self, s64 handle);
s64  DataAccess_FindHandle(DataAccess *self, const char *name);

/* StartBlock, inlined twice in ReadAt */
static inline void DataAccess_StartBlock_In(DataAccess *self, DataArchive *arc, s32 block)
{
    u16 *p;
    s32 table, hdr, off, i, n;

    Cd_Stop();
    self->field_140 = 0;
    table = arc->flags & DATAARC_TABLE;
    hdr = 0;
    if (arc->flags & DATAARC_BLOCKHDR)
        hdr = 1;
    if (self->cache.firstBlock == -1 && table) {
        if (self->blockSizes != NULL)
            Mem_Free(self->blockSizes, kFile, 1541);
        self->blockSizes = (u16 *)Mem_AllocTemp(arc->tableSize, kFile, 1543);
        fseek(arc->file, arc->tableOffset, 0);
        File_ReadRaw(self->blockSizes, arc->tableSize, arc->file);
    }
    if (hdr)
        DataAccess_CacheClear(self, &self->cache);
    off = arc->dataOffset;
    if (table) {
        if (block > 0) {
            p = self->blockSizes;
            i = 0;
            do {
                off += *p + hdr;
                i++;
                p++;
            } while (i != block);
        }
    } else {
        off += block * (hdr + DATA_BLOCK);
    }
    fseek(arc->file, off, 0);
    n = arc->size - off;
    n = (!(n < self->cache.size)) ? self->cache.size : n;
    if (hdr) {
        self->streaming = 1;
        n = DataAccess_CacheFill(self, &self->cache, n, arc->file);
    } else {
        n = DataAccess_CacheFill(self, &self->cache, n, arc->file);
    }
    self->cache.firstBlock = block;
    CacheBlocks(self, n, table, hdr);
}

/* the smaller of a and b (inlined) */
static inline s32 DA_Min(s32 a, s32 b)
{
    return a < b ? a : b;
}

/* 0x00180f60 (2904 B) n bytes of the archive from its position into dst.
   A plain archive is read through the handle's buffer (whole 0x6000-byte
   windows), or directly without one or for n of a block or more; a failed
   read gives 0 (the bytes so far for the second window). A streamed one
   goes through the cache block by block: a block not held restarts the
   stream there (StartBlock, inlined), with DATAARC_BLOCKHDR the CD is
   waited for (and the stream restarted while it reports an error), then
   the block is copied or inflated into the buffer (a temporary one
   without a handle) and with DATAARC_80 | DATAARC_XOR unxored. The bytes
   read */
s64 DataAccess_ReadAt(DataAccess *self, DataArchive *arc, s32 buffer, void *dst, u32 n)
{
    u8         *out = (u8 *)dst, *end, *q;
    s64         c;
    DataBuffer *b;
    u16        *p, *pe;
    s32         at, block, rel, pos, hdr, i, err;
    u32         done;
    s64         off;
    s64 len;
    u16         blockLen;
    u32         got, k, next;

    if (self->field_140 != 0) {
        Cd_Stop();
        self->field_140 = 0;
    }
    if (!(arc->flags & DATAARC_STREAM)) {
        if (buffer == -1 || !((u32)n < DATA_BLOCK)) {
            fseek(arc->file, arc->dataOffset + arc->pos, 0);
            /* through out: the parameter itself is not read after a call, so it stays in a3 and the
               spilled variable is the local (its slot comes last, below n's and done's) */
            if (n != File_ReadRaw(out, n, arc->file))
                return 0;
            arc->pos += n;
            return n;
        }
        b = &self->buffers[buffer];
        off = arc->pos - b->pos;
        if (off < 0 || !(off < DATA_BLOCK)) {
            b->pos = arc->pos;
            at = arc->dataOffset + arc->pos;
            len = DA_Min(DATA_BLOCK, arc->size - at);
            fseek(arc->file, at, 0);
            if ((s32)len != File_ReadRaw(b->data, len, arc->file))
                return 0;
            off = 0;
        }
        c = DA_Min(n, DATA_BLOCK - off);
        memcpy(out, b->data + off, c);
        arc->pos += c;
        if ((u32)c == n)
            return n;
        out += c;
        b->pos = arc->pos;
        at = arc->dataOffset + arc->pos;
        len = DA_Min(DATA_BLOCK, arc->size - at);
        fseek(arc->file, at, 0);
        if ((s32)len != File_ReadRaw(b->data, len, arc->file))
            return c;
        memcpy(out, b->data, n - c);
        arc->pos += n - c;
        return n;
    }

    if (buffer < 0) {
        b = (DataBuffer *)Mem_AllocAligned(0x40, sizeof(DataBuffer), kFile, 1830);
        if (b == NULL)
            return 0;
        b->handle = -2;
        b->pos = -DATA_BLOCK;
        b->data = (u8 *)Mem_AllocTemp(DATA_BLOCK, kFile, 1837);
        if (b->data == NULL) {
            Mem_Free(b, kFile, 1839);
            return 0;
        }
    } else {
        b = &self->buffers[buffer];
    }
    done = 0;
    do {
        off = arc->pos - b->pos;
        if (off < 0 || !(off < DATA_BLOCK)) {
            block = arc->pos / DATA_BLOCK;
            if (block < self->cache.firstBlock || self->cache.lastBlock < block)
                DataAccess_StartBlock_In(self, arc, block);    /* inlined */

            /* the block's place in the cache and its length */
            pos = 0;
            rel = block - self->cache.firstBlock;
            if (arc->flags & DATAARC_TABLE) {
                hdr = 0;
                if (arc->flags & DATAARC_BLOCKHDR)
                    hdr = 1;
                p = &self->blockSizes[self->cache.firstBlock];
                pe = p + rel;
                if (rel > 0) {
                    do {
                        pos += *p + hdr;
                        p++;
                    } while (p != pe);
                }
                blockLen = *p;
            } else {
                if (arc->flags & DATAARC_BLOCKHDR)
                    pos += rel * (DATA_BLOCK + 1);
                else
                    pos += rel * DATA_BLOCK;
                blockLen = DATA_BLOCK;
            }

            /* wait for the CD; restart while it errs */
            if (arc->flags & DATAARC_BLOCKHDR) {
                err = 0;
                got = 0;
                if (self->streaming) {
                    while (self->streaming && got < (u32)(pos + blockLen))
                        self->streaming = Cd_Poll(&got, &err, 0);
                }
                if (err) {
                    do {
                        i = 1;
                        DataAccess_StartBlock_In(self, arc, block);    /* inlined */
                        got = 0;
                        pos = 0;
                        self->streaming = Cd_Poll(&got, &err, 0);
                        if (self->streaming) {
                            while (self->streaming && got < blockLen)
                                self->streaming = Cd_Poll(&got, &err, 0);
                        }
                        if (err)
                            i = 0;
                    } while (!i);
                }
                DataAccess_CacheTake(self, &self->cache, pos, blockLen);
            }

            b->pos = block * DATA_BLOCK;
            if (arc->flags & DATAARC_TABLE) {
                if (blockLen != DATA_BLOCK)
                    DataAccess_CacheInflate(self, &self->cache, b->data, blockLen, pos);
                else
                    DataAccess_CacheCopy(self, &self->cache, b->data, pos);
            } else {
                DataAccess_CacheCopy(self, &self->cache, b->data, pos);
            }
            if ((arc->flags & DATAARC_80) && (arc->flags & DATAARC_XOR)) {
                q = b->data;
                end = q + DATA_BLOCK - 1;
                k = (u8)((arc->key + block) % 0xffu);
                do {
                    next = *q;
                    *q = (s8)next ^ (s8)k;
                    q++;
                    k = (u8)(k + next);
                } while (q != end);
                *q = (s8)*q ^ (s8)k;
            }
            off = arc->pos - b->pos;
        }
        c = DA_Min(n - done, DATA_BLOCK - off);
        memcpy(out, b->data + off, c);
        arc->pos += c;
        done += c;
        out += c;
    } while (done != n);
    if (b->handle == -2) {
        Mem_Free(b->data, kFile, 2012);
        Mem_Free(b, kFile, 2013);
    }
    return done;
}

/* 0x00181ac0 (316 B) a handle closed; its buffer becomes the next free one
   (whoever's it is: the store sits in a delay slot). A host file is
   closed (a written one's size read back first) and, unless used or
   kept, its slot and handle freed. 0 when it was not open */
int File_Close(DataAccess *self, s64 file)
{
    DataHandle  *h = HANDLE(self, file);
    DataArchive *arc;

    if (!(h->flags & DATAHANDLE_OPEN))
        return 0;
    h->pos = 0;
    h->flags &= ~DATAHANDLE_OPEN;
    if (self->buffers[h->buffer].handle == file)
        self->freeBuffer = h->buffer;
    arc = &self->archives[h->archive];
    if (!(arc->flags & DATAARC_PACK)) {
        if (arc->file != NULL) {
            if (arc->flags & DATAARC_WRITE) {
                fseek(arc->file, 0, 2);
                h->size = ftell(arc->file);
                arc->size = h->size;
            }
            fclose(arc->file);
            arc->file = NULL;
        }
        if (h->owner == NULL && !(h->flags & DATAHANDLE_KEEP)) {
            DataAccess_FreeArchive(self, arc);
            DataAccess_FreeHandle(self, file);
        }
    }
    return 1;
}

/* 0x00181c00 (148 B) the file path opened: a handle of a mounted archive,
   or (hostFiles) the host file opened with mode; -1 */
s64 File_Open(void *reader, const char *path, const char *mode)
{
    s64         h;

    h = DataAccess_FindHandle(READER(reader), path);
    if (h == -1) {
        if (READER(reader)->hostFiles != 0) {
            if (!DataAccess_OpenHostFile(READER(reader), path, mode, &h))
                return -1;
        } else {
            return -1;
        }
    }
    DataAccess_OpenHandle(READER(reader), h);
    return h;
}

/* 0x00181ca0 (328 B) a handle opened at its start with a read buffer: its
   own when still its, else the next free one, else one of a closed
   handle; DATAHANDLE_KEEP while keepOpen */
void DataAccess_OpenHandle(DataAccess *self, s64 handle)
{
    DataHandle *h = &self->handles[(s32)handle];
    s32 found;
    s32 i;
    DataBuffer *b;

    h->flags |= DATAHANDLE_OPEN;
    h->pos = 0;
    if (self->buffers[h->buffer].handle != handle) {
        if (self->freeBuffer != -1) {
            h->buffer = self->freeBuffer;
            self->buffers[self->freeBuffer].handle = handle;
            self->buffers[self->freeBuffer].pos = -DATA_BLOCK;
            self->freeBuffer = -1;
        } else {
            found = 0;
            i = 0;
            do {
                b = &self->buffers[i];
                if (b->handle != -2 &&
                    (b->handle == -1 ||
                     !(self->handles[(s32)b->handle].flags & DATAHANDLE_OPEN))) {
                    h->buffer = i;
                    b->pos = -DATA_BLOCK;
                    found = 1;
                    b->handle = handle;
                }
                i++;
            } while (i < 8 && !found);
            if (!found)
                h->buffer = -1;
        }
    } else {
        if (self->freeBuffer == h->buffer)
            self->freeBuffer = -1;
    }
    if (self->keepOpen)
        h->flags |= DATAHANDLE_KEEP;
}

/* 0x00181df0 (180 B) the handle named name, searched from the one after
   the last found (which it becomes); -1 */
s64 DataAccess_FindHandle(DataAccess *self, const char *name)
{
    s32 start, i;

    start = (s32)self->lastFound + 1;
    if (!(start < self->handleCount))
        start = 0;
    i = start;
    do {
        if (self->handles[i].name != NULL && !stricmp(name, self->handles[i].name)) {
            self->lastFound = i;
            return i;
        }
        i++;
        if (!(i < self->handleCount))
            i = 0;
    } while (i != start);
    return -1;
}

/* 0x00181eb0 (48 B) no archive file open */
void DataAccess_ClearOpen(DataAccess *self)
{
    s32 *p = self->openFirst;

    do {
        *p = -1;
        p++;
    } while (p <= self->openLast);
}

/* 0x00181ee0 (816 B) everything unmounted and freed, then one archive slot
   and one handle (the cache and buffers kept); 0 when either cannot be
   allocated */
int DataAccess_Clear(DataAccess *self)
{
    s32          i, ok = 1;

    if (self->archives != NULL && self->handles != NULL)
        DataAccess_UnmountAll(self, 1);
    if (self->open != NULL)
        DataAccess_ClearOpen(self);
    if (self->archives != NULL) {
        for (i = 0; i < self->archiveCount; i++)
            DataAccess_FreeArchive(self, &self->archives[i]);
        Mem_Free(self->archives, kFile, 2295);
        self->archives = NULL;
    }
    if (self->handles != NULL) {
        for (i = 0; i < self->handleCount; i++)
            DataAccess_FreeHandle(self, i);
        Mem_Free(self->handles, kFile, 2306);
        self->handles = NULL;
    }
    if (self->cache.archive != -1 && self->archives[self->cache.archive].file != NULL)
        Cd_Stop();
    if (self->archives == NULL) {
        self->archiveCount = 1;
        self->archives = (DataArchive *)Mem_AllocTemp(self->archiveCount * sizeof(DataArchive),
                                                      kFile, 2324);
        self->freeArchive = 0;
    }
    if (self->archives == NULL) {
        self->archiveCount = 0;
        self->freeArchive = -1;
        ok = 0;
    } else {
        for (i = 0; i < self->archiveCount; i++) {
            self->archives[i].flags = DATAARC_FREE;
            self->archives[i].path = NULL;
            self->archives[i].pos = 0;
            self->archives[i].size = 0;
            self->archives[i].file = NULL;
            self->archives[i].index = i;
            self->archives[i].dataOffset = 0;
            self->archives[i].tableSize = 0;
            self->archives[i].tableOffset = 0;
            self->archives[i].key = 0;
        }
    }
    if (self->handles == NULL) {
        self->handleCount = 1;
        self->handles = (DataHandle *)Mem_AllocTemp(self->handleCount << 5, kFile, 2360);
        self->freeHandle = 0;
    }
    if (self->handles == NULL) {
        self->handleCount = 0;
        self->freeHandle = -1;
        ok = 0;
    } else {
        for (i = 0; i < self->handleCount; i++) {
            self->handles[i].flags = DATAHANDLE_FREE;
            self->handles[i].name = NULL;
            self->handles[i].archive = 0;
            self->handles[i].offset = 0;
            self->handles[i].pos = 0;
            self->handles[i].size = 0;
            self->handles[i].buffer = 0;
            self->handles[i].owner = NULL;
        }
    }
    self->field_128 = -1;
    self->lastFound = -1;
    self->streaming = 0;
    return ok;
}

/* 0x00182210 (128 B) a handle of that name exists, or (hostFiles) the host
   file opens */
int File_Exists(void *reader, const char *path)
{
    void       *f;

    if (DataAccess_FindHandle(READER(reader), path) != -1)
        return 1;
    if (READER(reader)->hostFiles != 0) {
        f = fopen(path, "rb");
        if (f == NULL)
            return 0;
        fclose(f);
    } else {
        return 0;
    }
    return 1;
}


/* --------------------------------------------------------------- part 4 */

extern s32   ZLib_Compress(const void *src, void *dst, s32 n);                  /* FUN_001878c0 */
extern void  ZLib_Uncompress(void *dst, const void *src, s32 dstSize);          /* FUN_00187970 */

void DataAccess_ShrinkBuffers(DataAccess *self, s32 n);

/* an archive's key: a hash of its file name and extension (inlined in
   WriteArchive and both parsers) */
static inline u8 HashName(const char *path)
{
    char drive[4], dir[0x100], name[0x110], ext[0x100];
    u8  *s;
    u8   key;
    s32  len, i;
    u8   x;

    SplitPath(path, drive, dir, name, ext);
    strcat(name, ext);
    s = (u8 *)name;
    key = 0xfa;
    len = strlen(name);
    for (i = 0; i < len; i++) {
        x = *s++;
        x ^= (u8)((s8)key + 3);
        key += x;
    }
    return key;
}

/* a name or a block xored for an archive: each byte xored by the running key,
   which adds the xored byte (DecryptName's inverse; inlined twice in
   WriteArchive) */
static inline void EncryptName(u8 *p, u8 k, u32 len)
{
    u8 *end = p + (len - 1), c;

    if (len > 1) {
        do {
            c = (u32)*p ^ (u32)k;
            *p = c;
            p++;
            k += c;
        } while (p != end);
    }
    *p ^= k;
}

/* 0x00182290 (2548 B) a development tool: the handles marked KEEP packed
   into a new archive at path (fwrite is a stub on the disc build). Header
   (3, header size, flags, version, the block size table with table,
   extra), the directory (names xored with a key hashed from the file
   name with encrypt) and the files in 0x6000-byte blocks: compressed with
   table, xored with encrypt, followed by a 0xff byte with hdr. clearKeep
   drops the KEEP marks. 0 for bad arguments or a failed read */
int DataAccess_WriteArchive(DataAccess *self, const char *path, s32 hdr, s32 table, s32 encrypt,
                            s32 version, const void *extra, s32 extraSize, s32 clearKeep)
{
    char        entry[0x110];
    void       *f;
    u8         *block, *out;
    u8          ff;
    u16         zero, packed;
    DataHandle *h;
    s32         i;
    u32         flags;
    s32         n, left, blocks, kept, tableBytes, headerSize, len, size, offset, dirSize;
    s32 i2;
    s32 j = 0;
    s32         isHdr, any, blockIndex, tablePos;
    s64         file;

    u8 key = HashName(path);
    if (extra == NULL) {
        if (extraSize != 0)
            return 0;
    } else {
        if (extraSize == 0)
            return 0;
        if (version == 0)
            return 0;
    }
    f = fopen(path, "wb");
    if (f == NULL)
        return 0;
    i = 3;
    fwrite(&i, 4, 1, f);

    /* the flags */
    {
        flags = 0;
        isHdr = 0;
        any = 0;
        if (hdr) {
            isHdr = 1;
            any = isHdr;
            flags |= DATAARC_BLOCKHDR | DATAARC_STREAM;
        }
        if (table) {
            flags |= DATAARC_STREAM | DATAARC_TABLE;
            any = 1;
        }
        if (encrypt) {
            any = 1;
            flags |= DATAARC_XOR | DATAARC_STREAM | DATAARC_80;
        }

        /* the kept files and their blocks */
        kept = 0;
        blocks = 0;
        do {
            if (self->handles[j].flags & DATAHANDLE_KEEP) {
                blocks += (u32)self->handles[j].size / DATA_BLOCK;
                if ((u32)self->handles[j].size % DATA_BLOCK != 0)
                    blocks++;
                kept++;
            }
            j++;
        } while (j < self->handleCount);
        tableBytes = (blocks + 1) * 2;
        headerSize = extraSize + 8;
        if (table)
            headerSize += tableBytes + 4;
        fwrite(&headerSize, 4, 1, f);
        fwrite(&flags, 4, 1, f);
        fwrite(&version, 4, 1, f);
    }
    tablePos = 0;
    if (table) {
        fwrite(&tableBytes, 4, 1, f);
        tablePos = ftell(f);
        for (i2 = 0; !(blocks < i2); i2++) {
            zero = 0;
            fwrite(&zero, 2, 1, f);
        }
    }
    if (extraSize != 0)
        fwrite(extra, extraSize, 1, f);
    fwrite(&kept, 4, 1, f);

    /* the directory */
    len = 0;
    size = 0;
    offset = 0;
    dirSize = 0;
    j = 0;
    do {
        h = &self->handles[j];
        if (h->flags & DATAHANDLE_KEEP) {
            len = strlen(h->name);
            dirSize += 4;
            dirSize += len;
            dirSize += 8;
        }
        j++;
    } while (j < self->handleCount);
    fwrite(&dirSize, 4, 1, f);
    offset = 0;
    j = 0;
    do {
        h = &self->handles[j];
        if (!(h->flags & DATAHANDLE_KEEP))
            continue;
        strcpy(entry, h->name);
        len = strlen(self->handles[j].name);
        size = self->handles[j].size;
        if (encrypt)
            EncryptName((u8 *)entry, key, len);
        fwrite(&len, 4, 1, f);
        fwrite(entry, len, 1, f);
        fwrite(&offset, 4, 1, f);
        fwrite(&size, 4, 1, f);
        if (any) {
            n = (u32)self->handles[j].size / DATA_BLOCK;
            if ((u32)self->handles[j].size % DATA_BLOCK != 0)
                n++;
            offset += n * DATA_BLOCK;
        } else {
            offset += (n = size);
        }
    } while (++j < self->handleCount);

    /* the files */
    blockIndex = 0;
    j = 0;
    block = (u8 *)Mem_AllocTemp(DATA_BLOCK, kFile, 2657);
    out = (u8 *)Mem_AllocTemp(2 * DATA_BLOCK, kFile, 2658);
    do {
        if (!(self->handles[j].flags & DATAHANDLE_KEEP))
            continue;
        packed = 0;
        File_Close(self, j);
        {
            s64 fd = File_Open(self, self->handles[j].name, "rb");
            s32 cur;
            left = self->handles[j].size;
            do {
                memset(block, 0, DATA_BLOCK);
                n = left;
                if (left > DATA_BLOCK)
                    n = DATA_BLOCK;
                if (n != File_ReadBytes(self, fd, block, n)) {
                    File_Close(self, fd);
                    fclose(f);
                    return 0;
                }
                if (encrypt)
                    EncryptName(block, (key + blockIndex) % 0xffu, DATA_BLOCK);
                if (table) {
                    packed = ZLib_Compress(block, out, DATA_BLOCK);
                    if (!(packed < DATA_BLOCK)) {
                        packed = DATA_BLOCK;
                        memcpy(out, block, DATA_BLOCK);
                    }
                } else {
                    memcpy(out, block, DATA_BLOCK);
                    packed = DATA_BLOCK;
                }
                if (table) {
                    cur = ftell(f);
                    fseek(f, tablePos, 0);
                    fwrite(&packed, 2, 1, f);
                    tablePos = ftell(f);
                    fseek(f, (u32)cur, 0);
                }
                if (any)
                    fwrite(out, packed, 1, f);
                else
                    fwrite(out, n, 1, f);
                blockIndex++;
                if (isHdr) {
                    ff = 0xff;
                    fwrite(&ff, 1, 1, f);
                }
                left -= n;
            } while (left != 0);
            File_Close(self, fd);
        }
        if (clearKeep)
            self->handles[j].flags &= ~DATAHANDLE_KEEP;
    } while (++j < self->handleCount);
    Mem_Free(block, kFile, 2797);
    Mem_Free(out, kFile, 2798);
    fclose(f);
    return 1;
}

/* 0x00182c90 (8 B) handles opened from now on are kept (KEEP) or not */
void DataAccess_SetKeepOpen(DataAccess *self, s32 keep)
{
    self->keepOpen = keep;
}

/* 0x00182ca0 (32 B) the object sharing a handle; 1 */
int DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner)
{
    __typeof__(&self->handles[0]) h = &self->handles[(s32)handle];

    h->owner = owner;
    return 1;
}

/* 0x00182cc0 (104 B) the first handle owner shares is let go (nothing
   happens while the next free handle is the first, as written) */
void DataAccess_DropOwner(DataAccess *self, void *owner)
{
    DataHandle *h, *last;

    if (self->freeHandle == 0 || self->handleCount <= 0)
        return;
    h = self->handles;
    last = &self->handles[self->handleCount - 1];
    do {                            /* as the original: with one handle it runs past the last */
        if (h->owner == owner) {
            h->owner = NULL;
            return;
        }
        h++;
    } while (h != last);
    if (h->owner == owner)
        h->owner = NULL;
}

/* 0x00182d30 (376 B) path opened, sharing: the handle opened last when its
   name matches, else found (or a host file opened). When an owner holds
   it already the handle goes to *file only with handle (else -1) and the
   owner to *owner; otherwise it is opened and *owner is NULL. 0 when the
   file does not exist */
int File_OpenShared(DataAccess *self, const char *path, const char *mode, s64 *file,
                    TextureMap **owner, s32 handle)
{
    DataHandle *h;
    s32         same = 0;

    if (self->field_128 != -1 && self->handles[(s32)self->field_128].name != NULL &&
        !stricmp(self->handles[(s32)self->field_128].name, path))
        same = 1;
    if (!same) {
        self->field_128 = DataAccess_FindHandle(self, path);
        if (self->field_128 == -1) {
            if (self->hostFiles != 0) {
                if (!DataAccess_OpenHostFile(self, path, mode, &self->field_128))
                    return 0;
            } else {
                return 0;
            }
        }
    }
    h = &self->handles[(s32)self->field_128];
    if (h->owner != NULL) {
        if (handle)
            *file = self->field_128;
        else
            *file = -1;
        *owner = (TextureMap *)h->owner;
        if (self->keepOpen)
            h->flags |= DATAHANDLE_KEEP;
    } else {
        DataAccess_OpenHandle(self, self->field_128);
        *file = self->field_128;
        *owner = NULL;
    }
    return 1;
}

/* 0x00182eb0 (24 B) names not in an archive are not opened as host files
   with discOnly; the setting before */
s32 DataAccess_SetDiscOnly(DataAccess *self, s32 discOnly)
{
    s32 old = self->hostFiles;

    self->hostFiles = !discOnly;
    return old;
}

/* 0x00182ed0 (292 B) the read buffers not in use freed down to n (one
   counted per buffer looked at, freed or not) */
void DataAccess_ShrinkBuffers(DataAccess *self, s32 n)
{
    s32         free, excess;
    DataBuffer *b, *last;

    if (self->freeBuffer != -1) {
        self->buffers[self->freeBuffer].handle = -1;
        self->buffers[self->freeBuffer].pos = -DATA_BLOCK;
    }
    self->freeBuffer = -1;
    free = 0;
    b = self->buffers;
    last = &self->buffers[7];
    do {
        if (b->handle != -2 &&
            (b->handle == -1 ||
             (!(b->handle < 0) && !(self->handles[(s32)b->handle].flags & DATAHANDLE_OPEN)))) {
            b->pos = -DATA_BLOCK;
            b->handle = -1;
            free++;
        }
        b++;
    } while (b <= last);
    excess = free - n;
    for (b = self->buffers; 0 < excess; b++) {
        if (b->handle == -1) {
            b->handle = -2;
            Mem_Free(b->data, kFile, 3123);
            b->data = NULL;
        }
        excess--;
    }
}

/* 0x00183000 (288 B) count read buffers kept allocated */
void DataAccess_SetBufferCount(DataAccess *self, s32 count)
{
    s32         have = 0, i;

    for (i = 0; i < 8; i++) {
        if (self->buffers[i].handle != -2)
            have++;
    }
    if (have == count)
        return;
    if (count < have) {
        DataAccess_ShrinkBuffers(self, count);
        return;
    }
    for (i = 0; ; ) {
        if (self->buffers[i].handle == -2) {
            self->buffers[i].data = (u8 *)Mem_AllocAligned(0x40, DATA_BLOCK, kFile, 3178);
            if (self->buffers[i].data != NULL) {
                have++;
                self->buffers[i].handle = -1;
                self->freeBuffer = i;
            }
            self->buffers[i].pos = -DATA_BLOCK;
        }
        if (!(have < count))
            break;
        i++;
        if (!(i < 8))
            break;
    }
}

/* 0x00183120 (132 B) the archive the cache streams (the CD stopped when
   the old one's file is open and no read runs) */
void DataAccess_SetStreamArchive(DataAccess *self, s32 archive)
{
    s32 old = self->cache.archive;

    if (old == archive)
        return;
    if (old != -1 && self->archives[old].file != NULL && self->field_140 == 0)
        Cd_Stop();
    self->cache.firstBlock = -1;
    self->cache.lastBlock = -1;
    self->cache.archive = archive;
}

/* 0x001831b0 (336 B) the cache made of chunkCount chunks of size /
   chunkCount bytes; 0 when the first cannot be had */
int DataAccess_CacheInit(DataAccess *self, DataCache *cache, s32 size)
{
    u32 chunk = (u32)size / self->chunkCount;
    s32 ok = 1, i;

    cache->size = 0;
    if (cache->chunks == NULL)
        cache->chunks = (u8 **)Mem_Alloc(self->chunkCount << 2, kFile, 3353);
    if (cache->chunkSizes == NULL)
        cache->chunkSizes = (s32 *)Mem_Alloc(self->chunkCount << 2, kFile, 3357);
    for (i = 0; i < self->chunkCount; i++) {
        cache->chunks[i] = (u8 *)Mem_AllocAligned(0x40, chunk, kFile, 3362);
        if (i == 0 && cache->chunks[i] == NULL) {
            ok = 0;
            cache->chunkSizes[i] = chunk;
        }
        if (self->cache.chunks[i] != NULL) {
            cache->size += chunk;
            cache->chunkSizes[i] = chunk;
        }
    }
    return ok;
}

/* 0x00183300 (164 B) the chunks freed (their sizes kept) */
void DataAccess_CacheRelease(DataAccess *self, DataCache *cache)
{
    s32 i;

    if (cache->chunks != NULL) {
        for (i = 0; i < self->chunkCount; i++) {
            if (cache->chunks[i] != NULL) {
                Mem_Free(cache->chunks[i], kFile, 3387);
                cache->chunks[i] = NULL;
            }
        }
        Mem_FreeUntagged(cache->chunks);
        cache->chunks = NULL;
        cache->size = 0;
    }
}

/* 0x001833b0 (156 B) the chunks zeroed */
void DataAccess_CacheClear(DataAccess *self, DataCache *cache)
{
    s32 i;

    if (!(cache->chunks == NULL || cache->chunkSizes == NULL)) {
        for (i = 0; i < self->chunkCount; i++) {
        if (cache->chunks[i] != NULL)
            memset(cache->chunks[i], 0, cache->chunkSizes[i]);
    }
    }
}

/* 0x00183450 (224 B) n bytes of the file read into the chunks; the bytes
   read */
s32 DataAccess_CacheFill(DataAccess *self, DataCache *cache, s32 n, void *file)
{
    s32 i, total = 0, m, cs;

    if (self->field_140 != 0) {
        Cd_Stop();
        self->field_140 = 0;
    }
    for (i = 0; i < self->chunkCount; i++) {
        if (cache->chunks[i] != NULL) {
            cs = cache->chunkSizes[i];
            m = cs;
            if (n < cs)
                m = n;
            n -= cs;
            if (m > 0)
                total += File_ReadRaw(cache->chunks[i], m, file);
        }
    }
    return total;
}

/* 0x00183530 (228 B) n bytes from memory copied into the chunks; n */
s32 DataAccess_CacheFillMemory(DataAccess *self, DataCache *cache, s32 n, const u8 *data)
{
    s32 total = n, i, m, cs;
    const u8 *p = data;

    for (i = 0; i < self->chunkCount; i++) {
        if (cache->chunks[i] != NULL) {
            cs = cache->chunkSizes[i];
            m = cs;
            m = (m > n) ? n : m;
            n -= cs;
            if (m > 0) {
                memcpy(cache->chunks[i], p, m);
                p += m;
            }
        }
    }
    return total;
}

/* 0x00183620 (440 B) the compressed block of len bytes at pos in the cache
   inflated into dst (gathered first when it spans chunks) */
void DataAccess_CacheInflate(DataAccess *self, DataCache *cache, u8 *dst, s32 len, s32 pos)
{
    u8  tmp[DATA_BLOCK], *p;
    s32 i;
    s32 idx;
    s32 c;

    idx = (u32)pos / (u32)cache->chunkSizes[0];
    for (i = 0; i < idx; i++)
        pos -= cache->chunkSizes[i];
    if ((u32)(pos + len) > (u32)cache->chunkSizes[idx]) {
        p = tmp;
        for (; len > 0; len -= c) {
            c = cache->chunkSizes[idx] - pos;
            c = (c < len) ? c : len;
            memcpy(p, cache->chunks[idx] + pos, c);
            p += c;
            idx++;
            pos = 0;
        }
        ZLib_Uncompress(dst, tmp, DATA_BLOCK);
    } else {
        ZLib_Uncompress(dst, cache->chunks[idx] + pos, DATA_BLOCK);
    }
}

/* 0x001837e0 (432 B) the 0x6000 bytes at pos in the cache copied into dst
   (gathered first when they span chunks) */
void DataAccess_CacheCopy(DataAccess *self, DataCache *cache, u8 *dst, s32 pos)
{
    u8  tmp[DATA_BLOCK], *p;
    s32 left, c, i, idx;

    idx = (u32)pos / (u32)cache->chunkSizes[0];
    for (i = 0; i < idx; i++)
        pos -= cache->chunkSizes[i];
    if ((u32)(pos + DATA_BLOCK) > (u32)cache->chunkSizes[idx]) {
        p = tmp;
        left = DATA_BLOCK;
        do {
            c = cache->chunkSizes[idx] - pos;
            c = (c < left) ? c : left;
            memcpy(p, cache->chunks[idx] + pos, c);
            left -= c;
            p += c;
            idx++;
            pos = 0;
        } while (left > 0);
        memcpy(dst, tmp, DATA_BLOCK);
    } else {
        memcpy(dst, cache->chunks[idx] + pos, DATA_BLOCK);
    }
}

/* 0x00183990 (192 B) the chunk a streamed block ends in, worked out and
   not used (the rest compiled out) */
void DataAccess_CacheTake(DataAccess *self, DataCache *cache, s32 pos, s32 len)
{
    s32 idx;
    s32 i;
    u32 size;
    u32 n;      /* the first chunk's size, then what is left of the end */

    n = cache->chunkSizes[0];
    size = n;
    n = pos + len;
    idx = n / size;
    for (i = 0; i < idx; i++)
        n -= cache->chunkSizes[i];
}

/* 0x00183a50 (216 B) the cache remade of count chunks (the stream stopped
   and dropped, the open list emptied); 0 when it cannot be had (size 0) */
int DataAccess_SetChunkCount(DataAccess *self, s32 count)
{
    s32 old, size;

    if (!(self->chunkCount == count)) {
        old = self->cache.archive;
        size = self->cache.size;
        if (old != -1) {
            if (old != -1 && self->archives[old].file != NULL && self->field_140 == 0)
                Cd_Stop();
            self->cache.firstBlock = -1;
            self->cache.lastBlock = -1;
            self->cache.archive = -1;
        }
        DataAccess_ClearOpen(self);
        DataAccess_CacheRelease(self, &self->cache);
        self->chunkCount = count;
        if (!DataAccess_CacheInit(self, &self->cache, size)) {
            self->cache.size = 0;
            return 0;
        }
    }
    return 1;
}

/* 0x00183b30 (116 B) an asynchronous read of n bytes (no more than the
   file's) into dst started; field_140 set unless it ended at once (6) */
int DataAccess_CdRead(DataAccess *self, void *file, void *dst, s32 n)
{
    s32 r = 0, err, m;

    if (file != NULL) {
        err = -1;
        m = *(s32 *)((u8 *)file + 0x30);
        m = (m < n) ? m : n;
        r = File_ReadAsync(dst, m, n, (PSXFile *)file, 0, &err);
        if (err != 6)
            self->field_140 = 1;
    }
    return r != 0;
}

/* 0x00183bb0 (48 B) the CD stopped (field_140 cleared once it is):
   whether it is */
int DataAccess_CdStop(DataAccess *self)
{
    int stopped = Cd_Stop();

    if (stopped)
        self->field_140 = 0;
    return stopped;
}

/* 0x00183be0 (76 B) the CD polled: 1 when idle (field_140 cleared) */
int DataAccess_CdPoll(DataAccess *self, u32 *read, s32 *error, s32 wait)
{
    if (Cd_Poll(read, error, wait) != 0) {
        self->field_140 = 1;
    return 0;
    }
    self->field_140 = 0;
        return 1;
}

/* 0x00183c30 (48 B) the CD is still reading */
int DataAccess_CdBusy(DataAccess *self)
{
    s32 error;
    u32 read;

    return !DataAccess_CdPoll(self, &read, &error, 0);
}

/* --------------------------------------------------------------- part 5 */


/* a directory name unxored: each byte xored by the running key, which
   adds the byte as stored (the byte read once, unsigned add, signed xor) */
static inline void DecryptName(u8 *p, u32 len, u8 k)
{
    u8 *end = p + (len - 1), c;

    if (len > 1) {
        do {
            c = *p;
            *p = (s8)c ^ (s8)k;
            p++;
            k += c;
        } while (p != end);
    }
    *p = (s8)*p ^ (s8)k;
}

/* 0x00183c60 (2392 B) ParseFile for an archive image in memory (the
   offsets made relative to the image); the archive's file is still opened
   on the disc to read its size. Parameters as ParseFile's. The fifth
   argument's value is never read: the parameter is the count of header
   bytes left, set from the header (the allocator numbers it with the
   parameters, below every local). The image comes as a void pointer:
   the cast keeps the walking pointer `at` a register of its own from the
   first test on */
int DataAccess_ParseMemory(DataAccess *self, const void *data, const char *name, u32 *flags,
                           s32 left, s32 decrypt, u8 *key, s32 *tableSize, s32 *tableOffset,
                           s32 extraMax, void *extra, s32 *extraRead, s32 *dataOffset,
                           s32 buffer, s32 archive, s32 *size)
{
    char        entry[0x110];
    const u8   *at;
    void       *f;
    s32         head[2], word[2], dir[2];
    s32 k;
    u32         len, offset, fsize, dirLeft;
    /* result, ok, version in this order: their spill slots go version, ok, result from high to low */
    s32         n, m, fill, result = 1, ok;
    u32 version;
    u8         *buf, *end, *p;
    s32 count;
    u32 dl;
    u8 *q;
    s32 j;
    s32 i;

    at = (const u8 *)data;
    if (at == NULL) {
        result = 0;
    } else {
        memcpy(head, at, 8);
        left = head[1];
        at += 8;
        version = head[0];
        if (version < 2 || version > 3) {
            result = 0;
        } else {
            *flags = 0;
            if (version != 2) {
                memcpy(word, at, 8);
                at += 8;
                left -= 8;
                *flags = word[0];
            }
            if (decrypt) {
                if (!(*flags & DATAARC_80))
                    result = 0;
                else if (*flags & DATAARC_XOR)
                    *key = HashName(name);
                else
                    result = 0;
            }
            if (result) {
                if (*flags & DATAARC_TABLE) {
                    memcpy(tableSize, at, 4);
                    at += 4;
                    *tableOffset = at - (const u8 *)data;
                    left -= 4;
                    at += *tableSize;
                    left -= *tableSize;
                }
                if (extraMax != 0) {
                    extraMax = ((extraMax < left)) ? extraMax : left;
                    if (extraMax > 0) {
                        memcpy(extra, at, extraMax);
                        *extraRead = extraMax;
                        at += extraMax;
                    } else {
                        *extraRead = 0;
                    }
                    left -= extraMax;
                }
                if (left != 0)
                    at += left;
                memcpy(dir, at, 8);
                dl = dir[1];
                at += 8;
                count = dir[0];
                *dataOffset = dl + (at - (const u8 *)data);
                len = 0;
                offset = 0;
                fsize = 0;
                if (buffer != -1) {
                    if (dl < DATA_BLOCK) {
                        p = self->buffers[buffer].data;
                        memcpy(p, at, dl);
                        ok = 1;
                        i = 0;
                        do {
                            memcpy(&len, p, 4);
                            p += 4;
                            memcpy(entry, p, len);
                            entry[len] = '\0';
                            p += len;
                            if (*flags & DATAARC_XOR)
                                DecryptName((u8 *)entry, len, *key);
                            memcpy(&offset, q = p, 4);
                            memcpy(&fsize, q + 4, 4);
                            p += 8;
                            if (!DataAccess_AddHandle(self, entry, archive, offset, fsize, NULL, count - i))
                                ok = 0;
                            i++;
                        } while (i != count);
                    } else {
                        /* the directory through the buffer in windows */
                        dirLeft = dl;
                        ok = 1;
                        j = 0;
                        fill = 0;
                        buf = self->buffers[buffer].data;
                        {
                            u8 *blockEnd = buf + DATA_BLOCK;
                            u8 *wp, *e;
                            s32 more;

                            do {
                                m = DATA_BLOCK - (fill + 1);
                                m = ((s32)dirLeft < m) ? (s32)dirLeft : m;
                                dirLeft -= m;
                                wp = buf;
                                memcpy(buf + fill, at, m);
                                at += m;
                                more = 1;
                                do {
                                    e = wp;
                                    if (blockEnd - wp > 4) {
                                        memcpy(&len, wp, 4);
                                        wp += 4;
                                        if (blockEnd - wp > (s32)(len + 8)) {
                                            memcpy(entry, wp, len);
                                            entry[len] = '\0';
                                            wp += len;
                                            if (*flags & DATAARC_XOR)
                                                DecryptName((u8 *)entry, len, *key);
                                            memcpy(&offset, wp, 4);
                                            memcpy(&fsize, wp + 4, 4);
                                            wp += 8;
                                            if (!DataAccess_AddHandle(self, entry, archive, offset, fsize,
                                                                      NULL, count - j))
                                                ok = 0;
                                            j++;
                                        } else {
                                            more = 0;
                                        }
                                    } else {
                                        more = 0;
                                    }
                                } while (more && j != count);
                                fill = (blockEnd - e) - 1;
                                memcpy(buf, e, fill);
                            } while (j != count);
                        }
                    }
                } else {
                    ok = 1;
                    i = 0;
                    do {
                        memcpy(&len, at, 4);
                        at += 4;
                        memcpy(entry, at, len);
                        entry[len] = '\0';
                        at += len;
                        if (*flags & DATAARC_XOR)
                            DecryptName((u8 *)entry, len, *key);
                        memcpy(&offset, at, 4);
                        memcpy(&fsize, at + 4, 4);
                        at += 8;
                        if (!DataAccess_AddHandle(self, entry, archive, offset, fsize, NULL, count - i))
                            ok = 0;
                        i++;
                    } while (i != count);
                }
                if (!ok) {
                    result = 0;
                    for (n = 0; n < self->handleCount; n++) {
                        if (archive == self->handles[n].archive)
                            DataAccess_FreeHandle(self, n);
                    }
                }
                if (version == 2) {
                    for (k = 0; k < self->handleCount; k++) {
                        if (archive == self->handles[k].archive)
                            self->handles[k].offset -= *dataOffset;
                    }
                }
            }
        }
        f = fopen(name, "rb");
        if (f == NULL) {
            result = 0;
        } else {
            fseek(f, 0, 2);
            *size = ftell(f);
            fclose(f);
        }
    }
    return result;
}

/* 0x001845c0 (2444 B) an archive's header read from its file: version 2
   or 3 (3 adds flags), with decrypt the key (the flags must have
   DATAARC_80 and DATAARC_XOR), the block table's place, up to extraMax
   bytes of extra data, then the directory, a handle per file: read entry
   by entry without a buffer, else through the buffer (in windows when it
   is a block or more). A failed handle frees the archive's handles (0);
   version 2's offsets are made relative to the data. The file's size in
   size; 0 for a bad file. The fourth argument's value is never read: the
   parameter is the count of header bytes left, set from the header (as in
   ParseMemory) */
int DataAccess_ParseFile(DataAccess *self, const char *name, u32 *flags, s32 left,
                         s32 decrypt, u8 *key, s32 *tableSize, s32 *tableOffset, s32 extraMax,
                         void *extra, s32 *extraRead, s32 *dataOffset, s32 buffer, s32 archive,
                         s32 *size)
{
    char        entry[0x110];
    s32         head[2], word[2], dir[2];
    u32         len, offset, fsize;
    s32         result = 1;
    void       *f;
    s32         ok;
    u32         version;
    u8         *buf;
    u32         dirLeft;
    s32         n, m, fill;
    s32         k;
    u8         *p;
    s32         count;
    s32         j;
    s32         i;

    f = fopen(name, "rb");
    if (f == NULL) {
        result = 0;
    } else {
        fseek(f, 0, 0);
        if (self->field_140 != 0) {
            Cd_Stop();
            self->field_140 = 0;
        }
        if (File_ReadRaw(head, 8, f) != 8) {
            result = 0;
        } else {
            version = head[0];
            left = head[1];
            if (version < 2 || version > 3) {
                result = 0;
            } else {
                *flags = 0;
                if (version != 2) {
                    File_ReadRaw(word, 8, f);
                    left -= 8;
                    *flags = word[0];
                }
                if (decrypt) {
                    if (!(*flags & DATAARC_80))
                        result = 0;
                    else if (*flags & DATAARC_XOR)
                        *key = HashName(name);
                    else
                        result = 0;
                }
                if (result) {
                    if (*flags & DATAARC_TABLE) {
                        File_ReadRaw(tableSize, 4, f);
                        left -= 4;
                        *tableOffset = ftell(f);
                        fseek(f, (u32)*tableSize, 1);
                        left -= *tableSize;
                    }
                    n = extraMax;
                    if (n != 0) {
                        n = (!(!(n < left))) ? n : left;
                        if (!(n <= 0)) {
                            File_ReadRaw(extra, n, f);
                            *extraRead = n;
                        } else {
                            *extraRead = 0;
                        }
                        left -= n;
                    }
                    if (left != 0)
                        fseek(f, (u32)left, 1);
                    File_ReadRaw(dir, 8, f);
                    dirLeft = dir[1];
                    count = dir[0];
                    *dataOffset = (u32)dirLeft + ftell(f);
                    len = 0;
                    offset = 0;
                    fsize = 0;
                    if (buffer != -1) {
                        if (dirLeft < DATA_BLOCK) {
                            p = self->buffers[buffer].data;
                            File_ReadRaw(p, dirLeft, f);
                            ok = 1;
                            i = 0;
                            do {
                                memcpy(&len, p, 4);
                                p += 4;
                                memcpy(entry, p, len);
                                entry[len] = '\0';
                                p += len;
                                if (*flags & DATAARC_XOR)
                                    DecryptName((u8 *)entry, len, *key);
                                memcpy(&offset, p, 4);
                                memcpy(&fsize, p + 4, 4);
                                p += 8;
                                if (!DataAccess_AddHandle(self, entry, archive, offset, fsize, NULL, count - i))
                                    ok = 0;
                                i++;
                            } while (i != count);
                        } else {
                            /* the directory through the buffer in windows */
                            ok = 1;
                            j = 0;
                            fill = 0;
                            buf = self->buffers[buffer].data;
                            {
                                u8 *blockEnd = buf + DATA_BLOCK;
                                u8 *wp, *e;
                                s32 more;

                                do {
                                    m = DATA_BLOCK - (fill + 1);
                                    m = ((s32)dirLeft < m) ? (s32)dirLeft : m;
                                    dirLeft -= m;
                                    wp = buf;
                                    File_ReadRaw(buf + fill, m, f);
                                    more = 1;
                                    do {
                                        e = wp;
                                        if (blockEnd - wp > 4) {
                                            memcpy(&len, wp, 4);
                                            wp += 4;
                                            if (blockEnd - wp > (s32)(len + 8)) {
                                                memcpy(entry, wp, len);
                                                entry[len] = '\0';
                                                wp += len;
                                                if (*flags & DATAARC_XOR)
                                                    DecryptName((u8 *)entry, len, *key);
                                                memcpy(&offset, wp, 4);
                                                memcpy(&fsize, wp + 4, 4);
                                                wp += 8;
                                                if (!DataAccess_AddHandle(self, entry, archive, offset, fsize,
                                                                          NULL, count - j))
                                                    ok = 0;
                                                j++;
                                            } else {
                                                more = 0;
                                            }
                                        } else {
                                            more = 0;
                                        }
                                    } while (more && j != count);
                                    fill = (blockEnd - e) - 1;
                                    memcpy(buf, e, fill);
                                } while (j != count);
                            }
                        }
                    } else {
                        ok = 1;
                        i = 0;
                        do {
                            File_ReadRaw(&len, 4, f);
                            File_ReadRaw(entry, len, f);
                            entry[len] = '\0';
                            if (*flags & DATAARC_XOR)
                                DecryptName((u8 *)entry, len, *key);
                            File_ReadRaw(&offset, 4, f);
                            File_ReadRaw(&fsize, 4, f);
                            if (!DataAccess_AddHandle(self, entry, archive, offset, fsize, NULL, count - i))
                                ok = 0;
                            i++;
                        } while (i != count);
                    }
                    if (!ok) {
                        result = 0;
                        for (n = 0; n < self->handleCount; n++) {
                            if (archive == self->handles[n].archive)
                                DataAccess_FreeHandle(self, n);
                        }
                    }
                    if (version == 2) {
                        for (k = 0; k < self->handleCount; k++) {
                            if (archive == self->handles[k].archive)
                                self->handles[k].offset -= *dataOffset;
                        }
                    }
                }
            }
        }
        fseek(f, 0, 2);
        *size = ftell(f);
        fclose(f);
    }
    return result;
}

/* 0x00184f50 (164 B) a file's place on the disc for streaming (2048-byte
   sectors from base: the archive's data, the file's offset; their count
   and its size) into info words 9, 10, 12, 0 and 1 (RainbowPS2Snd's) */
void File_GetSectors(DataAccess *self, s64 file, u32 *info, s32 base)
{
    DataArchive *arc = &self->archives[HANDLE(self, file)->archive];

    info[9] = base + arc->dataOffset / 0x800 + HANDLE(self, file)->offset / 0x800;
    info[10] = ((u32)HANDLE(self, file)->size >> 11) + ((HANDLE(self, file)->size & 0x7ff) ? 1 : 0);
    info[12] = HANDLE(self, file)->size;
    info[0] = info[9];
    info[1] = info[10];
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420958 */
static const void *DataAccess_typeinfo_bases[] = {           /* 0x00420960 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *DataAccess_typeinfo[2] = { "DataAccess", DataAccess_typeinfo_bases };          /* 0x00420970 */
s64 BaseObject_RefCount(struct BaseObject *);
void *DataAccess_vtable[] = {                 /* 0x004534a0 */
    (void *)DataAccess_typeinfo, 0, (void *)DataAccess_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};

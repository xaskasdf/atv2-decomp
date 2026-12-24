/* StringTable.cpp - curated reconstruction of TU "StringTable.cpp"
 * (0x1ae000-0x1ae90f, asserts at 0x423090): StringTable (vtable 0x4546e0
 * : BaseObject, 0x28 B; NamedTable in curated/psx_render.h), a table of
 * names, each with a value, data and a reference count, and
 * DynamicStringTable (vtable 0x4546b0), which keeps its own copies of
 * the names. The microprogram tables end before it; the cut-scene camera
 * follows at 0x1ae910.
 *
 * LoadWords fills the table from a text file of words (split at spaces
 * and line ends), each taking a default's value when one matches.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"                 /* NamedTable, Mem_*, g_fileReader, str* */
#include "curated/vtables.h"
#include "curated/data_access.h"                /* File_Open, File_Close */

extern int   File_GetPosSize(void *reader, s64 file, s64 *pos, s64 *size);      /* 0x0017fec0 */
extern char *strlwr(char *s);                                                   /* 0x0036fcd0 */

static const char kFile[] = "StringTable.cpp";

/* 0x001ae000 (76 B) StringTable::StringTable */
NamedTable *NamedTable_ctor(NamedTable *self)
{
    BaseObject_ctor(self);
    self->vtbl = StringTable_vtable;
    self->count = 0;
    self->capacity = 0;
    self->text = NULL;
    self->entries = NULL;
    self->defaults = NULL;
    self->defaultCount = 0;
    return self;
}

/* 0x001ae050 (252 B) vtable slot 0: the defaults' names and list, the
   entries (untagged) and the text freed */
NamedTable *NamedTable_dtor(NamedTable *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vtbl = StringTable_vtable;
        if (self->defaults != NULL) {
            for (i = 0; i < self->defaultCount; i++)
                Mem_Free((void *)self->defaults[i].name, kFile, 24);
            Mem_Free(self->defaults, kFile, 26);
        }
        if (self->entries != NULL)
            Mem_FreeUntagged(self->entries);
        if (self->text != NULL)
            Mem_Free(self->text, kFile, 29);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

struct NamedEntryRec { const char *name; u32 v[2]; s32 refCount; };

/* 0x001ae150 (872 B) vtable slot 4: the entries become the words of file
   (its name lower-cased; the text too), each overwritten by a default of
   the same name. The word count, 0 without the file. */
s32 NamedTable_LoadWords(NamedTable *self, const char *file)
{
    char path[0x110];
    char *p;
    s64 f, size, pos;
    s32 i, inWord, n, k, j;

    if (self->entries != NULL)
        Mem_FreeUntagged(self->entries);
    if (self->text != NULL)
        Mem_Free(self->text, kFile, 47);
    strcpy(path, file);
    for (p = path; *p != '\0'; p++)
        *p = (char)tolower(*p);
    f = File_Open(g_fileReader, path, "rb");
    if (f == -1)
        return 0;
    File_GetPosSize(g_fileReader, f, &pos, &size);
    self->text = (char *)Mem_AllocTemp((s32)(size + 1), kFile, 76);
    self->text[(s32)size] = '\0';
    Stream_Read(g_fileReader, f, self->text, (s32)size, 1);
    File_Close(g_fileReader, f);
    strlwr(self->text);

    /* the words, ended in place */
    self->count = 0;
    inWord = 0;
    for (i = 0; i < size; i++) {
        if (self->text[i] == '\r') {
            self->text[i] = '\0';
            inWord = 0;
        } else if (self->text[i] == '\n') {
            self->text[i] = '\0';
            inWord = 0;
        } else if (self->text[i] == ' ') {
            self->text[i] = '\0';
            inWord = 0;
        } else if (!inWord) {
            inWord = 1;
            self->count++;
        }
    }
    if (self->count > 0) {
        self->entries = (NamedEntry *)Mem_Alloc(self->count * 16, kFile, 121);
        k = 0;
        n = 0;
        inWord = 0;
        for (i = 0; i < size; i++) {
            if (self->text[i] == '\0') {
                inWord = 0;
            } else if (!inWord) {
                inWord = 1;
                k++;
                self->entries[n].object = NULL;
                self->entries[n].data = 0;
                self->entries[n].name = &self->text[i];
                self->entries[n].refCount = 0;
                n++;
            }
        }
    }
    self->capacity = self->count;

    /* the defaults over the words they name */
    for (n = 0; n < self->defaultCount; n++) {
        for (i = 0; i < self->count; i++) {
            if (stricmp(self->entries[i].name, self->defaults[n].name) == 0)
                {
                    NamedEntryRec *dst = (NamedEntryRec *)&self->entries[i];

                    *dst = *(NamedEntryRec *)&self->defaults[n];
                }
        }
    }
    return self->count;
}

/* 0x001ae4c0 (300 B) vtable slot 7 (NAMEDTABLE_LOAD): name (not copied)
   added with its value; the list grows 16 at a time. Its id. */
s32 NamedTable_Add(NamedTable *self, const char *name, void *value)
{
    NamedEntry *e;

    if (self->entries == NULL) {
        self->entries = (NamedEntry *)Mem_Alloc(0x100, kFile, 176);
        self->capacity = 16;
        self->count = 0;
    } else if (!(self->count < self->capacity)) {
        e = (NamedEntry *)Mem_Alloc((self->capacity + 16) * 16, kFile, 189);
        memcpy(e, self->entries, self->capacity * 16);
        Mem_FreeUntagged(self->entries);
        self->entries = e;
        self->capacity += 16;
    }
    self->entries[self->count].name = name;
    self->entries[self->count].object = value;
    self->entries[self->count].data = 0;
    self->entries[self->count].refCount = 0;
    self->count++;
    return self->count - 1;
}

/* 0x001ae5f0 (40 B) vtable slot 5 (NAMEDTABLE_ACQUIRE): a reference to
   entry id, which takes data */
void NamedTable_Acquire(NamedTable *self, s32 id, u32 data)
{
    self->entries[id].refCount++;
    self->entries[id].data = data;
}

/* 0x001ae620 (28 B) vtable slot 6: a reference to entry id */
void NamedTable_AddRef(NamedTable *self, s32 id)
{
    self->entries[id].refCount++;
}

/* 0x001ae640 (28 B) a reference to entry id dropped */
void NamedTable_DropRef(NamedTable *self, s32 id)
{
    self->entries[id].refCount--;
}

/* 0x001ae660 (132 B) the id of name (any case), -1 when missing (flag not
   read) */
int NamedTable_Find(NamedTable *t, const char *name, int flag)
{
    s32 i;

    (void)flag;
    for (i = 0; i < t->count; i++) {
        if (stricmp(name, t->entries[i].name) == 0)
            return i;
    }
    return -1;
}

/* ======================================================= DynamicStringTable */

/* 0x001ae6f0 (52 B) */
NamedTable *DynamicStringTable_ctor(NamedTable *self)
{
    NamedTable_ctor(self);
    self->vtbl = DynamicStringTable_vtable;
    return self;
}

/* 0x001ae730 (184 B) vtable slot 0: the names it copied freed */
NamedTable *DynamicStringTable_dtor(NamedTable *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vtbl = DynamicStringTable_vtable;
        for (i = 0; i < self->count; i++) {
            if (self->entries[i].name != NULL)
                Mem_Free((void *)self->entries[i].name, kFile, 286);
        }
        NamedTable_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ae7f0 (8 B) vtable slot 4: no file (0) */
s32 DynamicStringTable_LoadWords(NamedTable *self, const char *file)
{
    (void)self;
    (void)file;
    return 0;
}

/* 0x001ae800 (260 B) vtable slot 7: the id of name, its value set when it
   had none; a new entry (a copy of name) when missing */
s32 DynamicStringTable_Add(NamedTable *self, const char *name, void *value)
{
    char *copy;
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (stricmp(name, self->entries[i].name) == 0) {
            if (self->entries[i].object == NULL)
                self->entries[i].object = value;
            return i;
        }
    }
    i = NamedTable_Add(self, name, value);
    copy = (char *)Mem_AllocTemp(strlen(name) + 1, kFile, 330);
    self->entries[i].name = copy;
    strcpy((char *)self->entries[i].name, name);
    return i;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004230d8 */
static const void *StringTable_typeinfo_bases[] = {          /* 0x004230f0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *StringTable_typeinfo[2] = { "StringTable", StringTable_typeinfo_bases };         /* 0x00423100 */
static const void *DynamicStringTable_typeinfo_bases[] = {   /* 0x00423110 */
    (void *)BaseObject_typeinfo, 0, (void *)StringTable_typeinfo, 0, 0, 0,
};
static const void *DynamicStringTable_typeinfo[2] = { "DynamicStringTable", DynamicStringTable_typeinfo_bases };  /* 0x00423128 */
s64 BaseObject_RefCount(struct BaseObject *);
void *DynamicStringTable_vtable[] = {         /* 0x004546b0 */
    (void *)DynamicStringTable_typeinfo, 0, (void *)DynamicStringTable_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)DynamicStringTable_LoadWords,
    (void *)NamedTable_Acquire, (void *)NamedTable_AddRef, (void *)DynamicStringTable_Add,
};
void *StringTable_vtable[] = {                /* 0x004546e0 */
    (void *)StringTable_typeinfo, 0, (void *)NamedTable_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)NamedTable_LoadWords,
    (void *)NamedTable_Acquire, (void *)NamedTable_AddRef, (void *)NamedTable_Add,
};

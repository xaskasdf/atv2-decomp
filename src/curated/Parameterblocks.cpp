/* Parameterblocks.cpp - curated reconstruction of TU "Parameterblocks.cpp"
 * (0x1412c0-0x14330f, asserts at 0x41ece0): ParameterBlock, the reader of
 * the configuration files (see curated/parameter_block.h): Open loads a
 * file whole or indexes it for streaming, SelectSection picks a section,
 * and the getters read a key's value as text, an integer (T/F, ON/OFF and
 * Y/N too), a float, a vector, a float list or a colour. Keys and section
 * names compare without case. The code before it (to 0x1412bf) is not
 * curated; Particles.cpp follows at 0x143310.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/parameter_block.h"
#include "curated/tokenizer.h"
#include "curated/psx_render.h"         /* Mem_*, strcpy, strlen */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486460 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486470 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00486480 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00486490 (not used) */

extern int   File_Flush(void *reader, s64 file);                                /* 0x00180350 */
extern char *File_Gets(struct DataAccess *reader, s64 file, char *buf, s32 max);             /* 0x0017ff20 */
extern s64   File_Tell(void *reader, s64 file);                                 /* 0x001803f0 */
extern void  File_Seek(void *reader, s64 file, s64 offset, s32 whence);         /* 0x00180410 */
extern void  File_Close(struct DataAccess *reader, s64 file);                                /* 0x00181ac0 */
extern s64   File_Open(void *reader, const char *path, const char *mode);       /* 0x00181c00 */
extern "C" int   stricmp(const char *a, const char *b);                             /* 0x0036f6b0 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                      /* 0x0036fd20 */
extern u32   strcspn(const char *s, const char *reject);                        /* 0x0036fb18 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern char *strtok(char *s, const char *delims);                               /* 0x00371398 */
extern "C" s64   strtol(const char *s, char **end, int base);                       /* 0x003716b8 */
extern "C" double atof(const char *s);                                              /* 0x00369558 */
extern "C" int   atoi(const char *s);                                               /* 0x00369570 */

extern struct DataAccess *g_fileReader;                    /* 0x004975b0 */



void  ParameterBlock_Free(ParameterBlock *pb);
void  ParameterBlock_ClearLines(ParameterBlock *pb);
void  ParameterBlock_AllocLines(ParameterBlock *pb, s32 n);
s32   ParameterBlock_FindSection(ParameterBlock *pb, const char *name);
void  ParameterBlock_Clean(ParameterBlock *pb, const char *src, char *dst);
s32   ParameterBlock_SplitIndex(ParameterBlock *pb, char *s);
s32   ParameterBlock_ReadLine(ParameterBlock *pb, char *line, s32 *len);
void  ParameterBlock_AddSection(ParameterBlock *pb, char *line, s32 len);
void  ParameterBlock_AddKey(ParameterBlock *pb, const char *line, s32 len);

/* 0x001412c0 (68 B) */
ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb)
{
    pb->strings = NULL;
    pb->sections = NULL;
    pb->stringCapacity = 0;
    pb->sectionCount = 0;
    pb->keyCapacity = 0;
    pb->current = -1;
    pb->file = -1;
    pb->indexed = 0;
    pb->streamCount = 0;
    pb->streamCapacity = 0;
    pb->streams = NULL;
    pb->lineCount = 0;
    pb->lines = NULL;
    pb->sectionName[0] = 0;
    return pb;
}

/* 0x00141310 (184 B) the tables freed, the file closed */
ParameterBlock *ParameterBlock_dtor(ParameterBlock *pb, short flag)
{
    if (pb != NULL) {
        ParameterBlock_Free(pb);
        if (pb->file != -1) {
            File_Flush(g_fileReader, pb->file);
            File_Close(g_fileReader, pb->file);
            pb->file = -1;
        }
        ParameterBlock_ClearLines(pb);
        if (pb->streams != NULL) {
            Mem_Free(pb->streams, __FILE__, 0x3b);
            pb->streams = NULL;
            pb->streamCount = 0;
        }
        if (flag > 0)
            Mem_Delete(pb);
    }
    return pb;
}

/* 0x001413d0 (600 B) PB_MODE_STREAM: each new section's header found in
   the file, its position and line count recorded */
void ParameterBlock_IndexSections(ParameterBlock *pb, s64 file)
{
    char clean[0x400], line[0x400], name[0x400];
    PBStreamSection *s;
    s32 lineNo, n;

    lineNo = 0;
    while (File_Gets(g_fileReader, file, line, 0x400) != NULL) {
        ParameterBlock_Clean(pb, line, clean);
        if (clean[0] == '[') {
            n = strcspn(clean + 1, "]\n\r");
            strncpy(name, clean + 1, n);
            name[n] = 0;
            if (ParameterBlock_FindSection(pb, name) == -1) {
                if (pb->streams != NULL) {
                    if (pb->streamCount >= pb->streamCapacity) {
                        pb->streamCapacity = pb->streamCapacity + 10;
                        pb->streams = (PBStreamSection *)Mem_Realloc(pb->streams, pb->streamCapacity *
                                                                     sizeof(PBStreamSection),
                                                                     __FILE__, 0x5c);
                    }
                } else {
                    pb->streams = (PBStreamSection *)Mem_AllocTemp(10 * sizeof(PBStreamSection),
                                                                   __FILE__, 0x5f);
                    pb->streamCapacity = 10;
                }
                strcpy(pb->streams[pb->streamCount].name, name);
                pb->streams[pb->streamCount].pos = File_Tell(g_fileReader, file);
                pb->streams[pb->streamCount].lines = lineNo;
                if (pb->streamCount > 0) {
                    (&pb->streams[pb->streamCount - 1])->lines = lineNo - (&pb->streams[pb->streamCount - 1])->lines - 1;
                }
                pb->streamCount++;
            }
        }
        lineNo++;
    }
    if (pb->streamCount > 0) {
        (&pb->streams[pb->streamCount - 1])->lines = lineNo - (&pb->streams[pb->streamCount - 1])->lines - 1;
    }
}

/* 0x00141630 (452 B) path in mode (PB_MODE_*); 1 when opened */
#pragma opt_propagation off
int ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode)
{
    char line[0x40c];
    s32 len, r;

    pb->mode = mode;
    switch (pb->mode) {
    case PB_MODE_LOAD:
        if (pb->strings != NULL || pb->sections != NULL)
            ParameterBlock_Free(pb);
        pb->file = File_Open(g_fileReader, path, "rb");
        if (pb->file == -1)
            return 0;
        r = -1;
        while (r != -2) {
            r = ParameterBlock_ReadLine(pb, line, &len);
            if (r == 0)
                ParameterBlock_AddSection(pb, line, len);
            else if (r == 1)
                ParameterBlock_AddKey(pb, line, len);
        }
        File_Close(g_fileReader, pb->file);
        pb->file = -1;
        return 1;
    case PB_MODE_STREAM:
        if (pb->streams != NULL) {
            Mem_Free(pb->streams, __FILE__, 0xaf);
            pb->streams = NULL;
            pb->streamCount = 0;
        }
        if (pb->file != -1) {
            File_Close(g_fileReader, pb->file);
            pb->file = -1;
        }
        pb->file = File_Open(g_fileReader, path, "rb");
        if (pb->file == -1)
            return 0;
        pb->indexed = 1;
        ParameterBlock_IndexSections(pb, pb->file);
        return 1;
    }
    return 0;
}
#pragma opt_propagation reset

/* 0x00141800 (16 B) the selected section's name */
void ParameterBlock_GetSectionName(ParameterBlock *pb, char *out)
{
    strcpy(out, pb->sectionName);
}

/* 0x00141810 (604 B) the section name selected (streamed: its lines read,
   the empty ones and comments left out); 1 when it is there */
int ParameterBlock_SelectSection(ParameterBlock *pb, const char *name)
{
    char line[0x400], clean[0x400];
    s32 n, i, j, len, idx;

    switch (pb->mode) {
    case PB_MODE_LOAD:
        pb->current = ParameterBlock_FindSection(pb, name);
        if (pb->current == -1) {
            pb->sectionName[0] = 0;
            return 0;
        }
        strcpy(pb->sectionName, name);
        return 1;
    case PB_MODE_STREAM:
        if (!pb->indexed)
            return 0;
        idx = ParameterBlock_FindSection(pb, name);
        if (idx == -1)
            return 0;
        File_Seek(g_fileReader, pb->file, pb->streams[idx].pos, 0);
        if (pb->lines != NULL)
            ParameterBlock_ClearLines(pb);
        n = pb->streams[idx].lines;
        len = strlen(name);
        len = (len > 0x3ff) ? 0x3ff : len;
        strncpy(pb->sectionName, name, len);
        pb->sectionName[len] = 0;
        for (i = 0; i < n; i++) {
            File_Gets(g_fileReader, pb->file, line, 0x400);
            ParameterBlock_Clean(pb, line, clean);
            if (clean[0] != 0 && clean[0] != ';')
                pb->lineCount++;
        }
        File_Seek(g_fileReader, pb->file, pb->streams[idx].pos, 0);
        ParameterBlock_AllocLines(pb, pb->lineCount);
        for (i = 0, j = 0; i < n; i++) {
            File_Gets(g_fileReader, pb->file, line, 0x400);
            ParameterBlock_Clean(pb, line, clean);
            if (clean[0] != 0 && clean[0] != ';') {
                strcpy(pb->lines[j], clean);
                j++;
            }
        }
        return 1;
    }
    return 0;
}

/* 0x00141a70 (292 B) the section's number, -1 when absent (loaded: by
   name and trailing index) */
s32 ParameterBlock_FindSection(ParameterBlock *pb, const char *name)
{
    char buf[0x400];
    s32 i;
    s32 index;

    if (pb->mode != PB_MODE_STREAM) {
        if (pb->mode != PB_MODE_LOAD)
            return -1;
        strcpy(buf, name);
        index = ParameterBlock_SplitIndex(pb, buf);
        for (i = 0; i < pb->sectionCount; i++) {
            if (index == pb->sections[i].index &&
                stricmp(buf, pb->strings[pb->sections[i].name]) == 0)
                return i;
        }
        return -1;
    }
    {
        s32 j;

        for (j = 0; j < pb->streamCount; j++) {
            if (stricmp(name, pb->streams[j].name) == 0)
                return j;
        }
    }
    return -1;
}

/* 0x00141ba0 (92 B) */
void ParameterBlock_ClearLines(ParameterBlock *pb)
{
    if (pb->lines != NULL) {
        if (pb->lines[0] != NULL)
            Mem_Free(pb->lines[0], __FILE__, 0x14f);
        Mem_Free(pb->lines, __FILE__, 0x151);
    }
    pb->lineCount = 0;
    pb->lines = NULL;
}

/* 0x00141c00 (160 B) n lines of 0x400 B in one block */
void ParameterBlock_AllocLines(ParameterBlock *pb, s32 n)
{
    s32 i;

    pb->lineCount = n;
    if (pb->lineCount > 0) {
        pb->lines = (char **)Mem_AllocTemp(pb->lineCount * 4, __FILE__, 0x15f);
        pb->lines[0] = (char *)Mem_AllocTemp(pb->lineCount << 10, __FILE__, 0x161);
        for (i = 1; i < pb->lineCount; i++)
            pb->lines[i] = pb->lines[i - 1] + 0x400;
    }
}

/* 0x00141ca0 (796 B) key's value in the selected section into out (max
   characters, -1: no limit; a streamed value loses its quotes; a loaded
   one ignores max); "" and 0 without it */
int ParameterBlock_GetText(ParameterBlock *pb, const char *key, char *out, s32 max)
{
    char line[0x400], name[0x400];
    Tokenizer tok;
    s32 i, len;
    char *k, *v;
    s32 n;
    char **lines;

    switch (pb->mode) {
    case PB_MODE_LOAD:
        if (pb->current == -1)
            return 0;
        if (pb->sections[pb->current].keyCount == -1)
            return 0;
        for (i = 0; i < pb->sections[pb->current].keyCount; i++) {
            if (stricmp(key, pb->strings[pb->sections[pb->current].keys[i].name]) == 0)
                break;
        }
        if (!(i < pb->sections[pb->current].keyCount)) {
            strcpy(out, "");
            return 0;
        }
        strcpy(out, pb->sections[pb->current].keys[i].value);
        strlen(out);
        return 1;
        return 0;
    case PB_MODE_STREAM:
        n = pb->lineCount;
        lines = pb->lines;
        {
            s32 j;

            for (j = 0; j < n; j++) {
                len = strlen(lines[j]);
                len = (len > 0x3ff) ? 0x3ff : len;
                strncpy(line, lines[j], len);
                line[len] = 0;
                Tokenizer_Set(&tok, line);
                k = Tokenizer_Next(&tok, "=\n");
                len = strlen(k);
                len = (len > 0x3ff) ? 0x3ff : len;
                strncpy(name, k, len);
                name[len] = 0;
                v = Tokenizer_Next(&tok, "\n");
                if (v != NULL && stricmp(name, key) == 0) {
                    v = (*v == '"') ? v + 1 : v;
                    len = strlen(v) - 1;
                    if (len >= 0 && v[len] == '"')
                        v[len] = 0;
                    if (max != -1) {
                        strncpy(out, v, max);
                        len = strlen(v);
                        {
                            s32 vlen = len;

                            if (max - 1 < len)
                                vlen = max - 1;
                            out[vlen] = 0;
                        }
                    } else {
                        strcpy(out, v);
                    }
                    return 1;
                }
        }
        }
        strcpy(out, "");
        return 0;
    default:
        return 0;
    }
}

/* 0x00141fc0 (296 B) key as an integer: T.., F.., ON, OFF, Y.., N.. as 1
   or 0, else strtol's (any base); 0 without it */
int ParameterBlock_ReadInt(ParameterBlock *pb, const char *key, s32 *out)
{
    char buf[0x40c];
    char *end;

    if (ParameterBlock_GetText(pb, key, buf, -1)) {
        if (strncasecmp(buf, "T", 1) == 0) {
            *out = 1;
            return 1;
        }
        if (strncasecmp(buf, "F", 1) == 0) {
            *out = 0;
            return 1;
        }
        if (stricmp(buf, "ON") == 0) {
            *out = 1;
            return 1;
        }
        if (stricmp(buf, "OFF") == 0) {
            *out = 0;
            return 1;
        }
        if (strncasecmp(buf, "Y", 1) == 0) {
            *out = 1;
            return 1;
        }
        if (strncasecmp(buf, "N", 1) == 0) {
            *out = 0;
            return 1;
        }
        *out = strtol(buf, &end, 0);
        return 1;
    }
    return 0;
}

/* 0x001420f0 (84 B) key as a float; 0 without it */
int ParameterBlock_ReadFloat(ParameterBlock *pb, const char *key, float *out)
{
    char buf[0x400];

    if (ParameterBlock_GetText(pb, key, buf, -1)) {
        *out = (float)atof(buf);
        return 1;
    }
    return 0;
}

/* 0x00142150 (84 B) key's text, else def */
int ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def, char *out,
                             s32 max)
{
    if (ParameterBlock_GetText(pb, key, out, max))
        return 1;
    strcpy(out, def);
    return 0;
}

/* 0x001421b0 (76 B) key as an integer, else def */
int ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out)
{
    if (ParameterBlock_ReadInt(pb, key, out))
        return 1;
    *out = def;
    return 0;
}

/* 0x00142200 (72 B) key as a float, else def */
int ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out)
{
    if (ParameterBlock_ReadFloat(pb, key, out))
        return 1;
    *out = def;
    return 0;
}

/* 0x00142250 (212 B) key as "x,y,z", else def */
int ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def, float *out)
{
    char buf[0x190];

    if (ParameterBlock_GetString(pb, key, "", buf, 0x184)) {
        out[0] = (float)atof(strtok(buf, ","));
        out[1] = (float)atof(strtok(NULL, ","));
        out[2] = (float)atof(strtok(NULL, "\n"));
        return 1;
    }
    out[0] = def[0];
    out[1] = def[1];
    out[2] = def[2];
    return 0;
}

/* 0x00142330 (304 B) key as count comma-separated floats (count under 2:
   the first taken from strtok's last string, as the original); 0 without
   it */
int ParameterBlock_GetFloats(ParameterBlock *pb, const char *key, void *out, s32 count)
{
    char buf[0x190];
    float *f;
    s32 i;

    if (ParameterBlock_GetString(pb, key, "", buf, 0x184)) {
        f = (float *)out;
        if (count > 1) {
            f[0] = (float)atof(strtok(buf, ","));
            for (i = 1; i < count - 1; i++)
                f[i] = (float)atof(strtok(NULL, ","));
            f[count - 1] = (float)atof(strtok(NULL, ","));
        } else {
            f[0] = (float)atof(strtok(NULL, ","));
        }
        return 1;
    }
    return 0;
}

/* 0x00142460 (224 B) key as four comma-separated integers, the second and
   third stored swapped (as the original); else def */
int ParameterBlock_GetColor(ParameterBlock *pb, const char *key, const s32 *def, s32 *out)
{
    char buf[0x190];

    if (ParameterBlock_GetString(pb, key, "", buf, 0x80)) {
        out[0] = atoi(strtok(buf, ","));
        out[2] = atoi(strtok(NULL, ","));
        out[1] = atoi(strtok(NULL, ","));
        out[3] = atoi(strtok(NULL, "\n"));
        return 1;
    }
    out[0] = def[0];
    out[2] = def[2];
    out[1] = def[1];
    out[3] = def[3];
    return 0;
}

/* 0x00142540 (320 B) src without the whitespace outside brackets and
   quotes (loaded: without the quotes too) */
void ParameterBlock_Clean(ParameterBlock *pb, const char *src, char *dst)
{
    s32 j;
    s32 i;
    s32 len;
    s32 quoted;
    s32 keep;
    char c;
    s32 depth;

    quoted = 0;
    depth = 0;
    len = strlen(src);
    *dst = 0;
    j = 0;
    if (len != 0) {
        for (i = 0; i < len; i++) {
            c = src[i];
            keep = 1;
            switch (c) {
            case '[':
                depth++;
                break;
            case '"':
                quoted = 1 - quoted;
                if (pb->mode == PB_MODE_LOAD)
                    keep = 0;
                break;
            case ']':
                depth--;
                break;
            case ' ':
            case '\t':
            case '\n':
            case '\r':
                if (depth < 1 && quoted == 0)
                    keep = 0;
                break;
            }
            if (keep)
                dst[j++] = c;
        }
    }
    dst[j] = 0;
}

/* 0x00142680 (324 B) the number s ends in (cut off s), -1 for none */
s32 ParameterBlock_SplitIndex(ParameterBlock *pb, char *s)
{
    char num[8];
    char *p;
    s32 i, n;

    num[0] = 0;
    n = 0;
    for (p = s + (strlen(s) - 1); *p < ':' && *p > '/'; p--)
        n++;
    if (n == 0)
        return -1;
    p++;
    for (i = 0; i < n; i++) {
        num[i] = *p;
        *p = 0;
        p++;
    }
    num[i] = 0;
    return atoi(num);
}

/* 0x001427d0 (436 B) s's index in the string pool (added when new; the
   pool grows by 64) */
s32 ParameterBlock_AddString(ParameterBlock *pb, const char *s)
{
    s32 i, len, off, cap;

    if (pb->strings == NULL) {
        pb->stringCapacity = 0x40;
        pb->strings = (char **)Mem_AllocTemp(pb->stringCapacity * 4, __FILE__, 0x3b0);
        for (i = 0; i < pb->stringCapacity; i++)
            pb->strings[i] = NULL;
    }
    i = 0;
    off = 0;
    goto test;
next:
    if (*(char **)((u8 *)pb->strings + off) == NULL)
        goto out;
    if (stricmp(*(char **)((u8 *)pb->strings + off), s) == 0)
        return i;
    off += 4;
    i++;
test:
    cap = pb->stringCapacity;
    if (i < cap)
        goto next;
out:
    if (!(i < cap)) {
        pb->stringCapacity += 0x40;
        pb->strings = (char **)Mem_Realloc(pb->strings, pb->stringCapacity * 4, __FILE__, 0x3c4);
        for (; cap < pb->stringCapacity; cap++)
            pb->strings[cap] = NULL;
    }
    len = strlen(s) + 1;
    pb->strings[i] = (char *)Mem_Alloc(len, __FILE__, 0x3ca);
    strcpy(pb->strings[i], s);
    pb->strings[i][len - 1] = 0;
    return i;
}

static inline char *PB_FindChar(char *s, char c)
{
    while (*s && *s != c)
        s++;
    return (*s == c) ? s : NULL;
}

/* 0x00142990 (516 B) PB_MODE_LOAD: the next line, cleaned in place (len:
   its length before): 0 a section header, 1 a key (an empty quoted value
   kept as ""), -1 anything else, -2 at the end (the sections then trimmed
   to those read) */
s32 ParameterBlock_ReadLine(ParameterBlock *pb, char *line, s32 *len)
{
    char raw[0x400];
    char *p, *eq;
    s32 emptyQuoted;

    emptyQuoted = 0;
    if (File_Gets(g_fileReader, pb->file, line, 0x400) == NULL) {
        if (pb->current != -1 && pb->current < pb->sectionCount) {
            pb->sectionCount = pb->current + 1;
            pb->sections = (PBSection *)Mem_Realloc(pb->sections, pb->sectionCount *
                                                    sizeof(PBSection), __FILE__, 0x3df);
        }
        return -2;
    }
    *len = strlen(line);
    strcpy(raw, line);
    p = PB_FindChar(line, '"');
    if (p != NULL && *++p == '"')
        emptyQuoted = 1;
    ParameterBlock_Clean(pb, raw, line);
    eq = PB_FindChar(line, '=');
    if (line[0] == '[')
        return 0;
    if (line[0] == ';')
        return -1;
    if (eq != NULL) {
        if (!(*eq != '=')) {
            if (emptyQuoted && *++eq == 0)
                strcpy(eq, "\"\"");
            return 1;
        }
    }
    return -1;
}

/* 0x00142ba0 (628 B) a "[name<index>]" line: the last section's keys
   trimmed, a new section (the table grows by 32) */
void ParameterBlock_AddSection(ParameterBlock *pb, char *line, s32 len)
{
    char *name, *p;
    s32 index;
    s32 i, n;

    name = line + 1;
    for (p = name; *p != ']' && *p != 0; p++)
        ;
    *p = 0;
    index = ParameterBlock_SplitIndex(pb, name);
    if (pb->current != -1) {
        n = pb->sections[pb->current].keyCount;
        if (n != 0 && n < pb->keyCapacity)
            pb->sections[pb->current].keys = (PBKey *)Mem_Realloc(pb->sections[pb->current].keys, n * sizeof(PBKey),
                                                                  __FILE__, 0x424);
    }
    pb->current++;
    if (pb->sections == NULL) {
        pb->sectionCount = 0x20;
        pb->sections = (PBSection *)Mem_AllocTemp(pb->sectionCount * sizeof(PBSection),
                                                  __FILE__, 0x42c);
        for (i = 0; i < pb->sectionCount; i++) {
            pb->sections[i].index = -1;
            pb->sections[i].keys = NULL;
            pb->sections[i].keyCount = 0;
        }
    } else {
        if (pb->current >= pb->sectionCount) {
            i = pb->sectionCount;
            pb->sectionCount = i + 0x20;
            pb->sections = (PBSection *)Mem_Realloc(pb->sections, pb->sectionCount *
                                                    sizeof(PBSection), __FILE__, 0x437);
            for (; i < pb->sectionCount; i++) {
                pb->sections[i].index = -1;
                pb->sections[i].keys = NULL;
                pb->sections[i].keyCount = 0;
            }
        }
    }
    pb->sections[pb->current].index = index;
    pb->sections[pb->current].name = ParameterBlock_AddString(pb, name);
    pb->sections[pb->current].keyCount = 0;
}

/* 0x00142e20 (900 B) a "key=value" line (of len characters) into the
   current section (its keys grow by 16); quotes dropped from the value */
void ParameterBlock_AddKey(ParameterBlock *pb, const char *line, s32 len)
{
    char buf[0x400];
    s32 i, j, k, keyName;

    j = 0;
    i = 0;
    while (i < len) {
        if (line[i] == '=') {
            buf[j] = 0;
            break;
        }
        buf[j++] = line[i++];
    }
    if (line[i] != '=' || line[i + 1] == 0)
        return;
    keyName = ParameterBlock_AddString(pb, buf);
    j = 0;
    while (++i < len) {
        if (line[i] == '"')
            buf[j] = 0;
        else
            buf[j++] = line[i];
    }
    buf[j] = 0;
    if (pb->sections[pb->current].keys == NULL) {
        pb->keyCapacity = 0x10;
        pb->sections[pb->current].keys = (PBKey *)Mem_AllocTemp(pb->keyCapacity * sizeof(PBKey),
                                                                __FILE__, 0x477);
        for (i = 0; i < pb->keyCapacity; i++)
            pb->sections[pb->current].keys[i].value = NULL;
    } else {
        k = pb->keyCapacity;
        if (pb->sections[pb->current].keyCount >= k) {
            pb->keyCapacity = k + 0x10;
            pb->sections[pb->current].keys =
                (PBKey *)Mem_Realloc(pb->sections[pb->current].keys,
                                     pb->keyCapacity * sizeof(PBKey), __FILE__, 0x47e);
            for (; k < pb->keyCapacity; k++)
                pb->sections[pb->current].keys[k].value = NULL;
        }
    }
    if (pb->sections[pb->current].keys[pb->sections[pb->current].keyCount].value == NULL) {
        pb->sections[pb->current].keys[pb->sections[pb->current].keyCount].value =
            (char *)Mem_Alloc(j + 1, __FILE__, 0x484);
    }
    strcpy(pb->sections[pb->current].keys[pb->sections[pb->current].keyCount].value, buf);
    pb->sections[pb->current].keys[pb->sections[pb->current].keyCount].name = keyName;
    pb->sections[pb->current].keyCount++;
}

/* 0x001431b0 (340 B) the loaded tables freed */
void ParameterBlock_Free(ParameterBlock *pb)
{
    s32 i, k;

    if (pb->strings != NULL) {
        for (i = 0; i < pb->stringCapacity; i++)
            Mem_FreeUntagged(pb->strings[i]);
        Mem_Free(pb->strings, __FILE__, 0x497);
        pb->strings = NULL;
    }
    if (pb->sections != NULL) {
        for (i = 0; i < pb->sectionCount; i++) {
            if (pb->sections[i].keys != NULL) {
                for (k = 0; k < pb->sections[i].keyCount; k++)
                    Mem_FreeUntagged(pb->sections[i].keys[k].value);
                Mem_Free(pb->sections[i].keys, __FILE__, 0x4a0);
            }
        }
        Mem_Free(pb->sections, __FILE__, 0x4a3);
        pb->sections = NULL;
    }
    pb->stringCapacity = 0;
    pb->sectionCount = 0;
    pb->keyCapacity = 0;
    pb->current = -1;
}

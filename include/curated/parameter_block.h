/* parameter_block.h - curated: ParameterBlock (TU Parameterblocks.cpp,
 * 0x1412c0-0x14330f), the reader of the game's .ini-like configuration
 * files: "[Section]" headers (a trailing number is the section's index:
 * "Group12") and "Key=Value" lines; ';' starts a comment; outside brackets
 * and quotes whitespace is dropped.
 *
 * Two modes: PB_MODE_LOAD reads the whole file into a table of sections
 * and keys (names kept once in a string pool); PB_MODE_STREAM keeps the
 * file open, indexes the sections' file positions and reads a selected
 * section's lines on demand.
 *
 * Other curated TUs still complete ParameterBlock as an opaque 0x440 B
 * block with their own externs (same names and signatures).
 */
#ifndef CURATED_PARAMETER_BLOCK_H
#define CURATED_PARAMETER_BLOCK_H

#include "types.h"

#define PB_MODE_LOAD            0
#define PB_MODE_STREAM          1

/* a key of a loaded section (8 B) */
typedef struct PBKey {
    s32         name;               /* +0x0 the string pool's index */
    char       *value;              /* +0x4 */
} PBKey;

/* a loaded section (0xc B) */
typedef struct PBSection {
    s32         name;               /* +0x0 the string pool's index (without the index digits) */
    s16         index;              /* +0x4 its trailing number, -1 for none */
    s16         keyCount;           /* +0x6 */
    PBKey      *keys;               /* +0x8 */
} PBSection;

/* a section of a streamed file (0x418 B) */
typedef struct PBStreamSection {
    s64         pos;                /* +0x000 the file position after its header line */
    s32         lines;              /* +0x008 the lines up to the next header (while indexing:
                                       the header's line number) */
    char        name[0x40c];        /* +0x00c */
} PBStreamSection;

typedef struct ParameterBlock {
    s32         mode;               /* +0x000 PB_MODE_* */
    char      **strings;            /* +0x004 [stringCapacity] the section and key names */
    PBSection  *sections;           /* +0x008 */
    s32         stringCapacity;     /* +0x00c */
    s32         sectionCount;       /* +0x010 (the capacity while loading) */
    s32         keyCapacity;        /* +0x014 the loading section's keys' */
    s32         current;            /* +0x018 the selected (or loading) section, -1 */
    u8          pad1c[4];
    s64         file;               /* +0x020 -1: none */
    s32         indexed;            /* +0x028 PB_MODE_STREAM: the sections are indexed */
    s32         streamCount;        /* +0x02c */
    s32         streamCapacity;     /* +0x030 */
    PBStreamSection *streams;       /* +0x034 */
    s32         lineCount;          /* +0x038 the selected section's lines (streamed) */
    char      **lines;              /* +0x03c [lineCount] of 0x400 B, one block */
    char        sectionName[0x400]; /* +0x040 the selected section's */
} ParameterBlock;

ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                        /* 0x001412c0 */
ParameterBlock *ParameterBlock_dtor(ParameterBlock *pb, short flag);            /* 0x00141310 */
int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode);     /* 0x00141630 */
void  ParameterBlock_GetSectionName(ParameterBlock *pb, char *out);            /* 0x00141800 */
int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name);      /* 0x00141810 */
int   ParameterBlock_GetText(ParameterBlock *pb, const char *key, char *out,
                             s32 max);                                          /* 0x00141ca0 */
int   ParameterBlock_ReadInt(ParameterBlock *pb, const char *key, s32 *out);   /* 0x00141fc0 */
int   ParameterBlock_ReadFloat(ParameterBlock *pb, const char *key, float *out); /* 0x001420f0 */
int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                               char *out, s32 max);                             /* 0x00142150 */
int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* 0x001421b0 */
int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                              float *out);                                      /* 0x00142200 */
int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                               float *out);                                     /* 0x00142250 */
int   ParameterBlock_GetFloats(ParameterBlock *pb, const char *key, void *out,
                               s32 count);                                      /* 0x00142330 */
int   ParameterBlock_GetColor(ParameterBlock *pb, const char *key, const s32 *def,
                              s32 *out);                                        /* 0x00142460 */

#endif

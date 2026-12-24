/* Lzw.cpp - curated reconstruction of the code at 0x13b620-0x13baff (no
 * asserts; our name): an LZW decompressor (the collision data and others
 * use it). Codes start 9 bits wide; 0x100 ends the stream, 0x101 widens
 * the codes by a bit, 0x102 clears the dictionary; new codes from 0x103.
 * The dictionary (35023 entries) lives on the stack. LightEmitter.cpp ends
 * before it; the math utilities follow at 0x13bb00.
 *
 * Checked against the disassembly.
 */
#include "curated/bit_string.h"         /* GR_BitString, the reader */

#define LZW_END                 0x100
#define LZW_WIDEN               0x101
#define LZW_CLEAR               0x102
#define LZW_FIRST               0x103
#define LZW_ENTRIES             0x88cf

/* a dictionary entry (12 B) */
typedef struct LzwEntry {
    s32         used;               /* +0x0 -1 after a clear (not read) */
    u32         prefix;             /* +0x4 the code it extends */
    s8          ch;                 /* +0x8 the byte it adds */
    u8          pad9[3];
} LzwEntry;

static s32 s_nextCode;                          /* 0x00486040 */
static s32 s_codeBits;                          /* 0x00486048 */
static s32 s_maxCode;                           /* 0x00486050 (set, not read) */
static s8  s_decoded[0x1000];                   /* 0x0047d770 a code's bytes, last first */

/* 0x0013b620 (544 B) the dictionary cleared, 9-bit codes again */
void Lzw_Reset(LzwEntry *table)
{
    u32 i;

    for (i = 0; i < (s64)LZW_ENTRIES; i++)
        ((LzwEntry (*)[256])table)[i >> 8][i & 0xff].used = -1;
    s_nextCode = LZW_FIRST;
    s_codeBits = 9;
    s_maxCode = 0x1ff;
}

/* the bytes of code into s_decoded, last first; their count (inlined) */
static inline s32 Lzw_Unwind(const LzwEntry (*table)[256], s32 n, u32 code)
{
    while (code > 0xff) {
        s_decoded[n++] = table[code >> 8][code & 0xff].ch;
        code = table[code >> 8][code & 0xff].prefix;
    }
    s_decoded[n] = (s8)code;
    return n + 1;
}

/* 0x0013b840 (696 B) srcBytes of src (after a 32-bit header) decoded into
   dst */
void Lzw_Decompress(u8 *dst, const u8 *src, s32 srcBytes)
{
    u8 *out = dst;
    LzwEntry table[0x89][256];
    GR_BitString bits;
    u32 code, prev;
    s32 n;
    s32 ch;

    GR_BitString_ctor(&bits, (u32 *)src, srcBytes << 3, 0);
    GR_BitString_Read(&bits, 0x20);
    for (;;) {
        Lzw_Reset(table[0]);
        prev = GR_BitString_Read(&bits, s_codeBits);
        if (prev == LZW_END) {
            GR_BitString_dtor(&bits, -1);
            return;
        }
        *out++ = (u8)prev;
        ch = prev;
        for (;;) {
            code = GR_BitString_Read(&bits, s_codeBits);
            if (code == LZW_END) {
                GR_BitString_dtor(&bits, -1);
                return;
            }
            if (code == LZW_CLEAR)
                break;
            if (code == LZW_WIDEN) {
                s_codeBits++;
                continue;
            }
            if (!(code < (u32)s_nextCode)) {
                /* the code being defined: the previous string and its
                   first byte */
                s_decoded[0] = ch;
                n = Lzw_Unwind(table, 1, prev);
            } else {
                n = Lzw_Unwind(table, 0, code);
            }
            ch = s_decoded[n - 1];
            while (n != 0) {
                n--;
                *out++ = s_decoded[n];
            }
            table[(u32)s_nextCode >> 8][s_nextCode & 0xff].prefix = prev;
            table[(u32)s_nextCode >> 8][s_nextCode & 0xff].ch = ch;
            prev = code;
            s_nextCode++;
        }
    }
}

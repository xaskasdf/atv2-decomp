// cc: 2.96 -O2 -G0 -fdata-sections
/* libmpeg and libipu */
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef struct McBlock McBlock;
typedef struct {
    u_long id;
    u_long mask;
} StreamType;

extern void _rix_000(McBlock *); /* 0x00352bf8 */
extern void _ri0_000(McBlock *); /* 0x00352c70 */
extern void _rix_001(McBlock *); /* 0x00352d08 */
extern void _ri0_001(McBlock *); /* 0x00352dc0 */
extern void _rix_010(McBlock *); /* 0x00352e90 */
extern void _ri0_010(McBlock *); /* 0x00352f40 */
extern void _rix_011(McBlock *); /* 0x00352ff8 */
extern void _ri0_011(McBlock *); /* 0x003530f0 */
extern void _rix_100(McBlock *); /* 0x003531f0 */
extern void _ri0_100(McBlock *); /* 0x00353290 */
extern void _rix_101(McBlock *); /* 0x00353340 */
extern void _ri0_101(McBlock *); /* 0x00353420 */
extern void _rix_110(McBlock *); /* 0x00353508 */
extern void _ri0_110(McBlock *); /* 0x003535e0 */
extern void _rix_111(McBlock *); /* 0x003536b0 */
extern void _ri0_111(McBlock *); /* 0x003537d0 */

/* by average * 4 + halfX * 2 + halfY */
void (*s_lumaFunc[8])(McBlock *) = {
    _rix_000, _rix_001, _rix_010, _rix_011,
    _rix_100, _rix_101, _rix_110, _rix_111,
}; /* 0x00410870 */
void (*s_chromaFunc[8])(McBlock *) = {
    _ri0_000, _ri0_001, _ri0_010, _ri0_011,
    _ri0_100, _ri0_101, _ri0_110, _ri0_111,
}; /* 0x00410890 */
/* by command (the top 4 bits): 1: it consumes bits of the stream, so the copy of the next bits is old */
int s_ipuTakesBits[16] = {
    1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 2, 0, 2, 0, 2, 3,
}; /* 0x004108b0 */
/* how many fields a picture lasts, by progressive_sequence * 8 + progressive_frame * 4 + top_field_first * 2 + repeat_first_field */
u_int s_fieldsOfPicture[16] = {
    2, 0, 2, 0, 2, 3, 2, 3,
    0, 0, 0, 0, 2, 4, 0, 6,
}; /* 0x004108d8 */
/* stream id and substream bytes of each type of stream, and which of their bits count */
StreamType s_streamType[10] = {
    { 0xe000000000, 0xff00000000 },    /* 0: video */
    { 0xbdffc00000, 0xffffffffff },    /* 1: private stream 1, ff c0 */
    { 0xbdffa00000, 0xffffffffff },    /* 2: private stream 1, ff a0 */
    { 0xbdffa10000, 0xffffffffff },    /* 3: private stream 1, ff a1 */
    { 0xbdff900000, 0xffffffffff },    /* 4: private stream 1, ff 90 */
    { 0xc000000000, 0xff00000000 },    /* 5: MPEG audio */
    { 0xbd80000000, 0xffff000000 },    /* 6 to 9: private stream 1 with the substreams of a DVD */
    { 0xbda0000000, 0xffff000000 },
    { 0xbd88000000, 0xffff000000 },
    { 0xbd90000000, 0xffff000000 },
}; /* 0x00410918 */
/* the default matrices of MPEG-2 (ISO 13818-2, 6.3.11), in zigzag order */
u_char s_intraQM[64] = {
    8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83,
}; /* 0x004109c0 */
u_char s_nonIntraQM[64] = {
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
}; /* 0x00410a00 */
char s_libipuVersion[16] = "PsIIlibipu  2500"; /* 0x00410a40 */
/* the intra matrix, and a quarter of the non intra one, for the FIFO of the IPU */
u_char s_quant[80] __attribute__((aligned(16))) = {
    8, 16, 16, 19, 16, 19, 22, 22, 22, 22, 22, 22, 26, 24, 26, 27,
    27, 27, 26, 26, 26, 26, 27, 27, 27, 29, 29, 29, 34, 34, 34, 29,
    29, 29, 27, 27, 29, 29, 32, 32, 34, 34, 37, 38, 37, 35, 35, 34,
    35, 38, 38, 40, 40, 40, 48, 48, 46, 46, 56, 56, 58, 69, 69, 83,
    16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
}; /* 0x00410a50 */
/* the 16 colours (5 bits each of red, green and blue) of vector quantization */
#define RGB(r, g, b) ((b) << 10 | (g) << 5 | (r))
u_short s_vqClut[16] __attribute__((aligned(16))) = {
    RGB(0, 0, 0), RGB(1, 1, 1), RGB(2, 2, 2), RGB(0, 31, 0),
    RGB(4, 4, 4), RGB(5, 5, 5), RGB(6, 6, 6), RGB(7, 7, 7),
    RGB(31, 0, 0), RGB(9, 9, 9), RGB(10, 10, 10), RGB(0, 0, 31),
    RGB(12, 12, 12), RGB(13, 13, 13), RGB(31, 31, 31), RGB(14, 14, 14),
}; /* 0x00410aa0 */

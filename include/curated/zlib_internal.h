/* zlib_internal.h - zlib's private headers (zutil.h, deflate.h,
 * infblock.h, infcodes.h, inftrees.h, infutil.h, inffast.h) for the curated
 * copies of its modules (see curated/zlib.h). ulg and long are 64 bits
 * here; the state enums are byte-sized.
 */
#ifndef CURATED_ZLIB_INTERNAL_H
#define CURATED_ZLIB_INTERNAL_H

#include "curated/zlib.h"

typedef unsigned char  uch;
typedef uch            uchf;
typedef unsigned short ush;
typedef ush            ushf;
typedef u64            ulg;

/* ---- zutil.h ---- */

extern const char *z_errmsg[10];                /* 0x00410770 indexed by 2 - err */
#define ERR_MSG(err)            z_errmsg[Z_NEED_DICT - (err)]
#define ERR_RETURN(strm, err)   return (strm->msg = (char *)ERR_MSG(err), (err))

#define DEF_WBITS               15
#define DEF_MEM_LEVEL           8
#define STORED_BLOCK            0
#define STATIC_TREES            1
#define DYN_TREES               2
#define MIN_MATCH               3
#define MAX_MATCH               258
#define PRESET_DICT             0x20

#define zmemcpy                 memcpy
#define zmemzero(d, n)          memset(d, 0, n)
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */

void *zcalloc(void *opaque, u32 items, u32 size);                               /* 0x0034cfa0 */
void  zcfree(void *opaque, void *ptr);                                          /* 0x0034cfb0 */
#define ZALLOC(strm, items, size) (*((strm)->zalloc))((strm)->opaque, (items), (size))
#define ZFREE(strm, addr)       (*((strm)->zfree))((strm)->opaque, (void *)(addr))
#define TRY_FREE(s, p)          { if (p) ZFREE(s, p); }

typedef u64 (*check_func)(u64 check, const u8 *buf, u32 len);

/* ---- deflate.h ---- */

#define LENGTH_CODES            29
#define LITERALS                256
#define L_CODES                 (LITERALS + 1 + LENGTH_CODES)
#define D_CODES                 30
#define BL_CODES                19
#define HEAP_SIZE               (2 * L_CODES + 1)
#define MAX_BITS                15

#define INIT_STATE              42
#define BUSY_STATE              113
#define FINISH_STATE            666

/* a tree's node (4 B) */
typedef struct ct_data_s {
    union {
        ush freq;                   /* frequency count */
        ush code;                   /* bit string */
    } fc;
    union {
        ush dad;                    /* father node in the Huffman tree */
        ush len;                    /* length of the bit string */
    } dl;
} ct_data;

#define Freq fc.freq
#define Code fc.code
#define Dad  dl.dad
#define Len  dl.len

typedef struct static_tree_desc_s static_tree_desc;

/* a tree's description (0xc B) */
typedef struct tree_desc_s {
    ct_data    *dyn_tree;           /* +0x0 the dynamic tree */
    int         max_code;           /* +0x4 largest code with non zero frequency */
    static_tree_desc *stat_desc;    /* +0x8 the corresponding static tree */
} tree_desc;

typedef ush Pos;
typedef Pos Posf;
typedef unsigned IPos;

/* deflate's state (0x16d0 B) */
typedef struct deflate_state_s {
    z_stream   *strm;               /* +0x000 */
    int         status;             /* +0x004 INIT_STATE / BUSY_STATE / FINISH_STATE */
    Bytef      *pending_buf;        /* +0x008 output still pending */
    Bytef      *pending_out;        /* +0x00c next pending byte to output */
    int         pending;            /* +0x010 bytes in pending_buf */
    int         noheader;           /* +0x014 no zlib header and adler32 */
    Byte        data_type;          /* +0x018 Z_UNKNOWN / Z_BINARY / Z_ASCII */
    Byte        method;             /* +0x019 Z_DEFLATED */
    u8          pad1a[2];
    int         last_flush;         /* +0x01c the previous call's flush */
    uInt        w_size;             /* +0x020 LZ77 window size (32K) */
    uInt        w_bits;             /* +0x024 log2(w_size) */
    uInt        w_mask;             /* +0x028 w_size - 1 */
    Bytef      *window;             /* +0x02c 2 * w_size bytes */
    ulg         window_size;        /* +0x030 2 * w_size */
    Posf       *prev;               /* +0x038 the previous match in the chain */
    Posf       *head;               /* +0x03c the hash chains' heads */
    uInt        ins_h;              /* +0x040 the string to insert's hash */
    uInt        hash_size;          /* +0x044 */
    uInt        hash_bits;          /* +0x048 */
    uInt        hash_mask;          /* +0x04c */
    uInt        hash_shift;         /* +0x050 */
    u8          pad54[4];
    s64         block_start;        /* +0x058 the window offset of the current block */
    uInt        match_length;       /* +0x060 the best match's */
    IPos        prev_match;         /* +0x064 */
    int         match_available;    /* +0x068 */
    uInt        strstart;           /* +0x06c the string to insert */
    uInt        match_start;        /* +0x070 the matching string */
    uInt        lookahead;          /* +0x074 valid bytes ahead in the window */
    uInt        prev_length;        /* +0x078 the previous step's best match */
    uInt        max_chain_length;   /* +0x07c */
    uInt        max_lazy_match;     /* +0x080 (max_insert_length for deflate_fast) */
    int         level;              /* +0x084 1 .. 9 */
    int         strategy;           /* +0x088 */
    uInt        good_match;         /* +0x08c */
    int         nice_match;         /* +0x090 */
    ct_data     dyn_ltree[HEAP_SIZE]; /* +0x094 literal and length tree */
    ct_data     dyn_dtree[2 * D_CODES + 1]; /* +0x988 distance tree */
    ct_data     bl_tree[2 * BL_CODES + 1]; /* +0xa7c bit length tree */
    tree_desc   l_desc;             /* +0xb18 */
    tree_desc   d_desc;             /* +0xb24 */
    tree_desc   bl_desc;            /* +0xb30 */
    ush         bl_count[MAX_BITS + 1]; /* +0xb3c */
    int         heap[2 * L_CODES + 1]; /* +0xb5c */
    int         heap_len;           /* +0x1450 */
    int         heap_max;           /* +0x1454 */
    uch         depth[2 * L_CODES + 1]; /* +0x1458 */
    u8          pad1695[3];
    uchf       *l_buf;              /* +0x1698 literals or lengths */
    uInt        lit_bufsize;        /* +0x169c 16K */
    uInt        last_lit;           /* +0x16a0 index in l_buf */
    ushf       *d_buf;              /* +0x16a4 distances */
    ulg         opt_len;            /* +0x16a8 the block's bits with optimal trees */
    ulg         static_len;         /* +0x16b0 with the static trees */
    ulg         compressed_len;     /* +0x16b8 total bits so far */
    uInt        matches;            /* +0x16c0 string matches in the block */
    int         last_eob_len;       /* +0x16c4 bits of the last block's EOB code */
    ush         bi_buf;             /* +0x16c8 output bits not yet written */
    u8          pad16ca[2];
    int         bi_valid;           /* +0x16cc bits in bi_buf */
} deflate_state;

#define put_byte(s, c)          { s->pending_buf[s->pending++] = (c); }
#define MIN_LOOKAHEAD           (MAX_MATCH + MIN_MATCH + 1)
#define MAX_DIST(s)             ((s)->w_size - MIN_LOOKAHEAD)

void  _tr_init(deflate_state *s);                                               /* 0x0034aac0 */
void  _tr_stored_block(deflate_state *s, charf *buf, ulg stored_len, int eof);  /* 0x0034be70 */
void  _tr_align(deflate_state *s);                                              /* 0x0034bf50 */
ulg   _tr_flush_block(deflate_state *s, charf *buf, ulg stored_len, int eof);   /* 0x0034c290 */
int   _tr_tally(deflate_state *s, unsigned dist, unsigned lc);                  /* 0x0034c590 */

/* ---- inftrees.h ---- */

/* a Huffman table's entry (8 B) */
typedef struct inflate_huft_s inflate_huft;
struct inflate_huft_s {
    Byte        exop;               /* +0x0 extra bits or operation */
    Byte        bits;               /* +0x1 bits in this code or subcode */
    u8          pad2[2];
    union {
        uInt          base;         /* +0x4 literal, length base or distance base */
        inflate_huft *next;         /* pointer to the next level's table */
    } more;
};

int   inflate_trees_bits(uIntf *c, uIntf *bb, inflate_huft **tb, z_stream *z);  /* 0x0034a140 */
int   inflate_trees_dynamic(uInt nl, uInt nd, uIntf *c, uIntf *bl, uIntf *bd,
                            inflate_huft **tl, inflate_huft **td,
                            z_stream *z);                                       /* 0x0034a1d0 */
int   inflate_trees_fixed(uIntf *bl, uIntf *bd, inflate_huft **tl,
                          inflate_huft **td);                                   /* 0x0034a370 */
int   inflate_trees_free(inflate_huft *t, z_stream *z);                         /* 0x0034a570 */

/* ---- infblock.h, infcodes.h ---- */

typedef struct inflate_codes_state_s inflate_codes_statef;

/* the block decoder's modes */
enum {
    BLK_TYPE,                       /* get type bits (3, including end bit) */
    BLK_LENS,                       /* get lengths for stored */
    BLK_STORED,                     /* processing stored block */
    BLK_TABLE,                      /* get table lengths */
    BLK_BTREE,                      /* get bit lengths tree for a dynamic block */
    BLK_DTREE,                      /* get length, distance trees for a dynamic block */
    BLK_CODES,                      /* processing fixed or dynamic block */
    BLK_DRY,                        /* output remaining window bytes */
    BLK_DONE,                       /* finished last block, done */
    BLK_BAD                         /* got a data error--stuck here */
};

/* the block decoder (0x48 B) */
typedef struct inflate_blocks_state_s {
    u8          mode;               /* +0x00 BLK_* */
    u8          pad1[3];
    union {
        uInt left;                  /* +0x04 STORED: bytes left to copy */
        struct {
            uInt table;             /* +0x04 table lengths (14 bits) */
            uInt index;             /* +0x08 index into blens (or border) */
            uIntf *blens;           /* +0x0c bit lengths of codes */
            uInt bb;                /* +0x10 bit length tree depth */
            inflate_huft *tb;       /* +0x14 bit length decoding tree */
        } trees;                    /* DTREE */
        struct {
            inflate_huft *tl;       /* +0x04 */
            inflate_huft *td;       /* +0x08 trees to free */
            inflate_codes_statef *codes; /* +0x0c */
        } decode;                   /* CODES */
    } sub;
    uInt        last;               /* +0x18 this block is the last */
    uInt        bitk;               /* +0x1c bits in the bit buffer */
    uLong       bitb;               /* +0x20 bit buffer */
    Bytef      *window;             /* +0x28 sliding window */
    Bytef      *end;                /* +0x2c one byte after it */
    Bytef      *read;               /* +0x30 window read pointer */
    Bytef      *write;              /* +0x34 window write pointer */
    check_func  checkfn;            /* +0x38 check function (NULL: none) */
    uLong       check;              /* +0x40 check on output */
} inflate_blocks_statef;

inflate_blocks_statef *inflate_blocks_new(z_stream *z, check_func c, uInt w);   /* 0x003473e0 */
int   inflate_blocks(inflate_blocks_statef *s, z_stream *z, int r);             /* 0x003474a0 */
void  inflate_blocks_reset(inflate_blocks_statef *s, z_stream *z, uLongf *c);   /* 0x00347310 */
int   inflate_blocks_free(inflate_blocks_statef *s, z_stream *z, uLongf *c);    /* 0x003483e0 */

/* the codes decoder's modes */
enum {
    COD_START,                      /* x: set up for LEN */
    COD_LEN,                        /* i: get length/literal/eob next */
    COD_LENEXT,                     /* i: getting length extra (have base) */
    COD_DIST,                       /* i: get distance next */
    COD_DISTEXT,                    /* i: getting distance extra */
    COD_COPY,                       /* o: copying bytes in window, waiting for space */
    COD_LIT,                        /* o: got literal, waiting for output space */
    COD_WASH,                       /* o: got eob, possibly still output waiting */
    COD_END,                        /* x: got eob and all data flushed */
    COD_BADCODE                     /* x: got error */
};

/* the codes decoder (0x1c B) */
struct inflate_codes_state_s {
    u8          mode;               /* +0x00 COD_* */
    u8          pad1[3];
    uInt        len;                /* +0x04 */
    union {
        struct {
            inflate_huft *tree;     /* +0x08 pointer into tree */
            uInt need;              /* +0x0c bits needed */
        } code;                     /* LEN, DIST */
        uInt lit;                   /* +0x08 LIT: the literal */
        struct {
            uInt get;               /* +0x08 bits to get for extra */
            uInt dist;              /* +0x0c distance back to copy from */
        } copy;                     /* EXT, COPY */
    } sub;
    Byte        lbits;              /* +0x10 ltree bits decoded per branch */
    Byte        dbits;              /* +0x11 dtree bits decoded per branch */
    u8          pad12[2];
    inflate_huft *ltree;            /* +0x14 literal/length/eob tree */
    inflate_huft *dtree;            /* +0x18 distance tree */
};

inflate_codes_statef *inflate_codes_new(uInt bl, uInt bd, inflate_huft *tl,
                                        inflate_huft *td, z_stream *z);         /* 0x00348440 */
int   inflate_codes(inflate_blocks_statef *s, z_stream *z, int r);              /* 0x003484c0 */
void  inflate_codes_free(inflate_codes_statef *c, z_stream *z);                 /* 0x00348ea0 */
int   inflate_fast(uInt bl, uInt bd, inflate_huft *tl, inflate_huft *td,
                   inflate_blocks_statef *s, z_stream *z);                      /* 0x00348ec0 */

/* ---- infutil.h ---- */

extern uInt inflate_mask[17];                   /* 0x00410550 */
int   inflate_flush(inflate_blocks_statef *s, z_stream *z, int r);              /* 0x0034a5f0 */

/* the block and codes decoders' locals and their updates */
#define UPDBITS                 { s->bitb = b; s->bitk = k; }
#define UPDIN                   { z->avail_in = n; z->total_in += p - z->next_in; z->next_in = p; }
#define UPDOUT                  { s->write = q; }
#define UPDATE                  { UPDBITS UPDIN UPDOUT }
#define LEAVE                   { UPDATE return inflate_flush(s, z, r); }
#define LOADIN                  { p = (Bytef *)z->next_in; n = z->avail_in; b = s->bitb; k = s->bitk; }
#define NEEDBYTE                { if (n) r = Z_OK; else LEAVE }
#define NEXTBYTE                (n--, *p++)
#define NEEDBITS(j)             { while (k < (j)) { NEEDBYTE; b |= ((uLong)NEXTBYTE) << k; k += 8; } }
#define DUMPBITS(j)             { b >>= (j); k -= (j); }
#define WAVAIL                  (uInt)(q < s->read ? s->read - q - 1 : s->end - q)
#define LOADOUT                 { q = s->write; m = (uInt)WAVAIL; }
#define WRAP                    { if (q == s->end && s->read != s->window) { q = s->window; \
                                      m = (uInt)WAVAIL; } }
#define FLUSH                   { UPDOUT r = inflate_flush(s, z, r); LOADOUT }
#define NEEDOUT                 { if (m == 0) { WRAP if (m == 0) { FLUSH WRAP \
                                      if (m == 0) LEAVE } } r = Z_OK; }
#define OUTBYTE(a)              { *q++ = (Byte)(a); m--; }
#define LOAD                    { LOADIN LOADOUT }

/* ---- inflate.c's state ---- */

enum {
    INF_METHOD,                     /* waiting for method byte */
    INF_FLAG,                       /* waiting for flag byte */
    INF_DICT4,                      /* four dictionary check bytes to go */
    INF_DICT3,
    INF_DICT2,
    INF_DICT1,
    INF_DICT0,                      /* waiting for inflateSetDictionary */
    INF_BLOCKS,                     /* decompressing blocks */
    INF_CHECK4,                     /* four check bytes to go */
    INF_CHECK3,
    INF_CHECK2,
    INF_CHECK1,
    INF_DONE,                       /* finished check, done */
    INF_BAD                         /* got an error--stay here */
};

/* inflate's state (0x28 B) */
typedef struct inflate_state_s {
    u8          mode;               /* +0x00 INF_* */
    u8          pad1[7];
    union {
        uInt method;                /* +0x08 FLAG: the method byte */
        struct {
            uLong was;              /* +0x08 computed check value */
            uLong need;             /* +0x10 stream check value */
        } check;                    /* CHECK */
        uInt marker;                /* +0x08 BAD: inflateSync's marker bytes count */
    } sub;
    int         nowrap;             /* +0x18 no zlib wrapper */
    uInt        wbits;              /* +0x1c log2(window size) (8..15) */
    inflate_blocks_statef *blocks;  /* +0x20 */
} inflate_state;

#endif /* CURATED_ZLIB_INTERNAL_H */

// cc: 2.96 -O1 -G0 -ftrapv
/* libmpeg: the interpolation kernels of the motion compensation.
   They work with the 128-bit registers (MMI): every instruction of that kind is an operation of mmi.h. This is
   assembly in the form of C, nearly instruction by instruction. Variables with REG(n) are bound to the original's
   register; every one of them is needed (taken away one by one, in groups, and exchanged two for one: the code changes). Written as
   one template in natural C with inline functions no compiler here gives one of the kernels: registers were given out by hand.
   With SDK_PORTABLE every kernel is plain C, which is easier to read.
   The flag -ftrapv is chosen by us: with it the compiler counts signed counters with `addi`, as the original does. It is not known
   to be a flag of the original, whose kernels were most probably written in assembly.

   The name says what a kernel does: _rix_ luma (16 pixels a row), _ri0_ chroma (8 pixels, Cb and then Cr); then three digits:
   average with the destination, half a pixel to the right, half a pixel down.
   The reference is 2x2 macroblocks: `left` and `right` are its two columns, each a macroblock and the one below it. A row starts
   `offset` bytes into the left column. The rows below are not contiguous with the first ones, so every kernel has two runs of rows.
   The result has 16 bits a pixel, for the residual to be added. */
#include "mpeg.h"
#include "../include/mmi.h"

#define LUMA_BELOW      (384 - 256)     /* from the row after the luma to the luma of the macroblock below */
#define CHROMA_BELOW    (384 - 64)      /* the same for a plane of chroma */

#ifndef SDK_PORTABLE
#define REG(n)      __asm__ ("$" #n)                /* a variable lives in register n */
#define QUAD_AT(a)  (*(Quad *)(a))
#define LONG_AT(a)  (*(long *)(a))
#define PIXEL_MASK  "$pixelMask"                    /* 0x00ff in every halfword: it lies in the code of _copyRefImage */
extern const Quad pixelMask __asm__ (PIXEL_MASK);
#endif

#ifdef SDK_PORTABLE

typedef struct {
    const u_char *left, *right;
    int offset;
} Row;

/* pixel x of a row that goes from the left column into the right one */
static int pixel(const Row *row, int width, int x)
{
    x += row->offset;
    return x < width ? row->left[x] : row->right[x - width];
}

/* the row, or the sum of every pixel and the next one */
static void readRow(const Row *row, int width, int halfX, int *sum)
{
    int x;

    for (x = 0; x < width; x++)
        sum[x] = halfX ? pixel(row, width, x) + pixel(row, width, x + 1) : pixel(row, width, x);
}

/* a block of width x (rows + rowsBelow) pixels */
static void interpolate(const McBlock *block, int width, u_long left, u_long right, u_short *dst, int below,
                        int average, int halfX, int halfY)
{
    int shift = halfX + halfY;
    int round = shift ? 1 << (shift - 1) : 0;
    int first[16], second[16];
    int run, n, x;
    Row row;

    row.left = (const u_char *)left;
    row.right = (const u_char *)right;
    row.offset = block->x;
    if (halfY)
        readRow(&row, width, halfX, first);
    for (run = 0; run < 2; run++) {
        n = run == 0 ? block->rows : block->rowsBelow;
        if (run == 0 && !halfY && n == 0)
            n = 1;                      /* the loop is tested at its end; _getRef0 never asks for this */
        while (n-- > 0) {
            if (halfY) {                /* the row above is kept from the time before */
                row.left += block->stride;
                row.right += block->stride;
                readRow(&row, width, halfX, second);
            } else {
                readRow(&row, width, halfX, first);
                row.left += block->stride;
                row.right += block->stride;
            }
            for (x = 0; x < width; x++) {
                int v = first[x];
                if (halfY) {
                    v += second[x];
                    first[x] = second[x];
                }
                v = (v + round) >> shift;
                dst[x] = average ? (dst[x] + v + 1) >> 1 : v;
            }
            if (width == 16 && average && shift == 2)
                round = 1;              /* so does _rix_111: a slip, its loop puts 1 in the register of the constant */
            dst += block->stride;       /* a row of the result has twice the bytes */
        }
        row.left += below;
        row.right += below;
    }
}

static void interpolateLuma(McBlock *block, int average, int halfX, int halfY)
{
    interpolate(block, 16, (u_long)block->left, (u_long)block->right, (u_short *)(u_long)block->dst, LUMA_BELOW,
                average, halfX, halfY);
}

static void interpolateChroma(McBlock *block, int average, int halfX, int halfY)
{
    int plane;

    for (plane = 0; plane < 2; plane++)
        interpolate(block, 8, (u_long)block->left + plane * 64, (u_long)block->right + plane * 64,
                    (u_short *)(u_long)block->dst + plane * 64, CHROMA_BELOW, average, halfX, halfY);
}

static int saturate(int v)
{
    return v < 0 ? 0 : v > 255 ? 255 : v;
}

#endif

/* 0x00352bf8 (120 B) instruction by instruction: luma, the pixels as they are */
void _rix_000(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 0, 0, 0);
#else
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(11);
    register int rows REG(7), offset REG(13), again REG(15), test REG(10);
    register Quad pixL REG(8), pixR REG(9), win REG(10), lo REG(8), hi REG(9);

    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    rowStep = stride << 1;
    again = -1;
    mtsab(offset, 0);
    do {
        do {
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL = QUAD_AT(left);
            rows--;
            pixR = QUAD_AT(right);
            left += stride;
            qfsrv(win, pixR, pixL);
            pextlb(lo, 0, win);
            pextub(hi, 0, win);
            QUAD_AT(dst) = lo;
            right += stride;
            QUAD_AT(dst + 16) = hi;
            dst += rowStep;
        } while (rows > 0);
        left += 128;
        right += 128;
        /* then once more for the rows in the macroblocks below, if there are any */
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x00352c70 (152 B) instruction by instruction: chroma, the pixels as they are */
void _ri0_000(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 0, 0, 0);
#else
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(11), planes REG(24);
    register int offset REG(13), rows REG(7), again REG(15), test REG(10);
    register long pixL REG(8), pixR REG(9);
    Quad pix;
    register Quad win REG(9), cur16 REG(8);

    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    rowStep = stride << 1;
    mtsab(offset, 0);
    planes = -1;
    for (;; planes = 0) {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        again = -1;
        do {
            do {
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                QUAD_AT(dst) = cur16;
                rows--;
                left += stride;
                dst += rowStep;
                right += stride;
            } while (rows > 0);
            left += 320;
            right += 320;
            /* then once more for the rows in the macroblocks below, if there are any */
            rows = block->rowsBelow;
            test = again & rows;
            again = 0;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        keepOrder();
        if (planes == 0) break;
    }
#endif
}

/* 0x00352d08 (184 B) instruction by instruction: luma, mean of two rows */
void _rix_001(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 0, 0, 1);
#else
    register Quad round REG(25), pixL REG(8), pixR REG(9), win REG(10), prev REG(8), pixL2 REG(10), pixR2 REG(15);
    register Quad win2 REG(2), lo REG(10), hi REG(15);
    Quad mean, meanHi, prevHi, sumHi, sum;
    register u_int left REG(5), right REG(6), rowStep REG(12);
    u_int dst, stride;
    int rows;
    register int offset REG(13), again REG(11), test REG(10);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    /* the first row: read ahead, each result needs two */
    pixL = QUAD_AT(left);
    rowStep = stride << 1;
    pixR = QUAD_AT(right);
    mtsab(offset, 0);
    qfsrv(win, pixR, pixL);
    pextlb(prev, 0, win);
    again = -1;
    pextub(prevHi, 0, win);
    if (rows == 0) goto below;
    do {
        do {
            left += stride;
            right += stride;
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL2 = QUAD_AT(left);
            pixR2 = QUAD_AT(right);
            qfsrv(win2, pixR2, pixL2);
            pextlb(lo, 0, win2);
            rows--;
            pextub(hi, 0, win2);
            paddh(sum, prev, lo);
            paddh(sumHi, prevHi, hi);
            por(prev, lo, 0);
            por(prevHi, hi, 0);
            /* round and halve */
            paddh(sum, sum, round);
            paddh(sumHi, sumHi, round);
            psrlh(mean, sum, 1);
            psrlh(meanHi, sumHi, 1);
            QUAD_AT(dst) = mean;
            QUAD_AT(dst + 16) = meanHi;
            dst += rowStep;
        } while (rows > 0);
below:
        keepOrder();
        /* then once more for the rows in the macroblocks below, if there are any */
        left += 128;
        right += 128;
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x00352dc0 (208 B) instruction by instruction: chroma, mean of two rows */
void _ri0_001(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 0, 0, 1);
#else
    register Quad round REG(25), pix REG(8), win REG(8), prev REG(15), cur16 REG(10), sum REG(9), sum2 REG(10);
    Quad mean;
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(24);
    register int offset REG(13), flags REG(11), rows REG(7), test REG(10);
    register long pixL REG(8), pixR REG(9);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    flags = 1;
    rowStep = stride << 1;
    mtsab(offset, 0);
    do {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        /* the first row: read ahead, each result needs two */
        pixL = LONG_AT(left);
        pixR = LONG_AT(right);
        pcpyld(pix, pixR, pixL);
        qfsrv(win, pix, pix);
        flags |= 0x8000;
        pextlb(prev, 0, win);
        if (rows == 0) goto below;
        do {
            do {
                left += stride;
                right += stride;
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                paddh(sum, cur16, prev);
                por(prev, cur16, 0);
                /* round and halve */
                paddh(sum2, sum, round);
                psrlh(mean, sum2, 1);
                QUAD_AT(dst) = mean;
                dst += rowStep;
            } while (rows > 0);
below:
            /* then once more for the rows in the macroblocks below, if there are any */
            psrah(test, flags, 15);
            left += 320;
            rows = block->rowsBelow;
            right += 320;
            test &= rows;
            flags &= 0x7fff;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        test = flags & 0x1;
        flags &= 0xfffe;
    } while (test != 0);
#endif
}

/* 0x00352e90 (176 B) instruction by instruction: luma, mean of two columns */
void _rix_010(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 0, 1, 0);
#else
    register Quad round REG(25), pixL REG(10), pixR REG(15), nextLo REG(2), sum REG(10), sumHi REG(15);
    register Quad sumHi2 REG(3), mean REG(2);
    Quad rest, next, hi, lo, sum2, win, nextHi, meanHi;
    register u_int left REG(5), right REG(6), dst REG(14), rowStep REG(8);
    u_int stride;
    int rows, one, offset;
    register int again REG(11), test REG(12);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    one = 1;
    stride = block->stride;
    rowStep = stride << 1;
    again = -1;
    do {
        do {
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL = QUAD_AT(left);
            pixR = QUAD_AT(right);
            mtsab(offset, 0);
            qfsrv(win, pixR, pixL);
            qfsrv(rest, pixL, pixR);
            pextlb(lo, 0, win);
            rows--;
            pextub(hi, 0, win);
            mtsab(one, 0);
            qfsrv(next, rest, win);
            pextlb(nextLo, 0, next);
            pextub(nextHi, 0, next);
            paddh(sum, lo, nextLo);
            paddh(sumHi, hi, nextHi);
            /* round and halve */
            paddh(sum2, sum, round);
            paddh(sumHi2, sumHi, round);
            psrlh(mean, sum2, 1);
            psrlh(meanHi, sumHi2, 1);
            QUAD_AT(dst) = mean;
            QUAD_AT(dst + 16) = meanHi;
            left += stride;
            right += stride;
            dst += rowStep;
        } while (rows > 0);
        left += 128;
        right += 128;
        /* then once more for the rows in the macroblocks below, if there are any */
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x00352f40 (184 B) instruction by instruction: chroma, mean of two columns */
void _ri0_010(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 0, 1, 0);
#else
    register Quad round REG(25), cur16 REG(9), next REG(10), next16 REG(8), sum REG(10);
    Quad win, pix, mean;
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(3), rowStep REG(2);
    u_int planes;
    register int offset REG(13), one REG(24), test REG(10);
    int again, rows;
    register long pixL REG(8), pixR REG(9);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    one = 1;
    planes = -1;
    stride = block->stride;
    rowStep = stride << 1;
    for (;; planes = 0) {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        again = -1;
        do {
            do {
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                mtsab(offset, 0);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                left += stride;
                right += stride;
                mtsab(one, 0);
                qfsrv(next, 0, win);
                pextlb(next16, 0, next);
                paddh(sum, cur16, next16);
                /* round and halve */
                paddh(sum, sum, round);
                psrlh(mean, sum, 1);
                QUAD_AT(dst) = mean;
                dst += rowStep;
            } while (rows > 0);
            left += 320;
            right += 320;
            /* then once more for the rows in the macroblocks below, if there are any */
            rows = block->rowsBelow;
            test = again & rows;
            again = 0;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        keepOrder();
        if (planes == 0) break;
    }
#endif
}

/* 0x00352ff8 (248 B) instruction by instruction: luma, mean of 2x2 pixels */
void _rix_011(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 0, 1, 1);
#else
    register Quad round REG(25), pixL REG(8), pixR REG(9), win REG(10), hi REG(9), nextLo REG(10), nextHi REG(15);
    register Quad prev REG(8), pixL2 REG(10), pixR2 REG(15), nextLo2 REG(2), sum REG(10), sumHi REG(15);
    Quad lo2, rest2, win2, sumHi2, nextHi2, rest, next, lo, prevHi, next2, meanHi, hi2, mean, sum2;
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(10);
    int rows, one, offset;
    register int again REG(11), test REG(10);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    psllh(round, round, 1);
    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    one = 1;
    /* the first row: read ahead, each result needs two */
    pixL = QUAD_AT(left);
    pixR = QUAD_AT(right);
    mtsab(offset, 0);
    qfsrv(win, pixR, pixL);
    qfsrv(rest, pixL, pixR);
    pextlb(lo, 0, win);
    pextub(hi, 0, win);
    again = -1;
    mtsab(one, 0);
    qfsrv(next, rest, win);
    pextlb(nextLo, 0, next);
    pextub(nextHi, 0, next);
    paddh(prev, lo, nextLo);
    paddh(prevHi, hi, nextHi);
    if (rows == 0) goto below;
    do {
        do {
            left += stride;
            right += stride;
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL2 = QUAD_AT(left);
            pixR2 = QUAD_AT(right);
            mtsab(offset, 0);
            qfsrv(win2, pixR2, pixL2);
            qfsrv(rest2, pixL2, pixR2);
            pextlb(lo2, 0, win2);
            rows--;
            pextub(hi2, 0, win2);
            mtsab(one, 0);
            qfsrv(next2, rest2, win2);
            pextlb(nextLo2, 0, next2);
            pextub(nextHi2, 0, next2);
            paddh(sum, lo2, nextLo2);
            paddh(sumHi, hi2, nextHi2);
            paddh(sum2, prev, sum);
            paddh(sumHi2, prevHi, sumHi);
            por(prev, sum, 0);
            por(prevHi, sumHi, 0);
            /* round and divide by four */
            paddh(sum2, sum2, round);
            paddh(sumHi2, sumHi2, round);
            psrlh(mean, sum2, 2);
            psrlh(meanHi, sumHi2, 2);
            QUAD_AT(dst) = mean;
            rowStep = stride << 1;
            QUAD_AT(dst + 16) = meanHi;
            dst += rowStep;
        } while (rows > 0);
below:
        keepOrder();
        /* then once more for the rows in the macroblocks below, if there are any */
        left += 128;
        right += 128;
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x003530f0 (256 B) instruction by instruction: chroma, mean of 2x2 pixels */
void _ri0_011(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 0, 1, 1);
#else
    register Quad round REG(25), pix REG(8), win REG(8), cur16 REG(9), next REG(10), next16 REG(8), prev REG(15);
    register Quad sum REG(10), sum2 REG(9);
    Quad mean;
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(8);
    register int offset REG(13), one REG(24), flags REG(11), rows REG(7), test REG(10);
    register long pixL REG(8), pixR REG(9);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    psllh(round, round, 1);
    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    one = 1;
    flags = 1;
    do {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        /* the first row: read ahead, each result needs two */
        pixL = LONG_AT(left);
        pixR = LONG_AT(right);
        pcpyld(pix, pixR, pixL);
        mtsab(offset, 0);
        qfsrv(win, pix, pix);
        pextlb(cur16, 0, win);
        left += stride;
        flags |= 0x8000;
        mtsab(one, 0);
        qfsrv(next, 0, win);
        pextlb(next16, 0, next);
        paddh(prev, cur16, next16);
        if (rows == 0) goto below;
        do {
            do {
                right += stride;
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                mtsab(offset, 0);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                left += stride;
                mtsab(one, 0);
                qfsrv(next, 0, win);
                pextlb(next16, 0, next);
                paddh(sum, cur16, next16);
                paddh(sum2, sum, prev);
                por(prev, sum, 0);
                /* round and divide by four */
                paddh(sum, sum2, round);
                rowStep = stride << 1;
                psrlh(mean, sum, 2);
                QUAD_AT(dst) = mean;
                dst += rowStep;
            } while (rows > 0);
below:
            /* then once more for the rows in the macroblocks below, if there are any */
            psrah(test, flags, 15);
            left += 320;
            rows = block->rowsBelow;
            right += 320;
            test &= rows;
            flags &= 0x7fff;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        test = flags & 0x1;
        flags &= 0xfffe;
    } while (test != 0);
#endif
}

/* 0x003531f0 (160 B) instruction by instruction: luma, the pixels as they are, averaged with the destination */
void _rix_100(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 1, 0, 0);
#else
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(9);
    u_int rowStep;
    int rows, again;
    register int offset REG(13), test REG(12);
    register Quad pixL REG(10), pixR REG(15), win REG(2), lo REG(10), hi REG(15), round REG(25), avg REG(10);
    register Quad avgHi REG(10), outHi REG(3);
    Quad old, acc, out, oldHi, accHi;

    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    rowStep = stride << 1;
    again = -1;
    mtsab(offset, 0);
    do {
        do {
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL = QUAD_AT(left);
            pixR = QUAD_AT(right);
            qfsrv(win, pixR, pixL);
            pextlb(lo, 0, win);
            pextub(hi, 0, win);
            /* average with what is there */
            old = QUAD_AT(dst);
            oldHi = QUAD_AT(dst + 16);
            paddh(acc, old, lo);
            paddh(accHi, oldHi, hi);
            /* the rounding constant, in every halfword */
            pnor(round, 0, 0);
            psrlh(round, round, 15);
            /* round and halve */
            paddh(avg, acc, round);
            psrlh(out, avg, 1);
            paddh(avgHi, accHi, round);
            psrlh(outHi, avgHi, 1);
            QUAD_AT(dst) = out;
            QUAD_AT(dst + 16) = outHi;
            rows--;
            left += stride;
            dst += rowStep;
            right += stride;
        } while (rows > 0);
        left += 128;
        right += 128;
        /* then once more for the rows in the macroblocks below, if there are any */
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x00353290 (176 B) instruction by instruction: chroma, the pixels as they are, averaged with the destination */
void _ri0_100(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 1, 0, 0);
#else
    u_int left, planes;
    register u_int right REG(6), dst REG(14), stride REG(3), rowStep REG(2);
    register int offset REG(13), rows REG(7), test REG(10);
    int again;
    long pixL;
    register long pixR REG(9);
    register Quad pix REG(8), cur16 REG(9), old REG(8), acc REG(10), pos REG(9), avg REG(10);
    Quad win, out;

    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    planes = -1;
    stride = block->stride;
    rowStep = stride << 1;
    mtsab(offset, 0);
    for (;; planes = 0) {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        again = -1;
        do {
            do {
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                left += stride;
                right += stride;
                /* average with what is there */
                old = QUAD_AT(dst);
                paddh(acc, cur16, old);
                /* round up, unless the sum is 0 */
                pcgth(pos, acc, 0);
                psrlh(pos, pos, 15);
                paddh(avg, acc, pos);
                psrlh(out, avg, 1);
                QUAD_AT(dst) = out;
                dst += rowStep;
            } while (rows > 0);
            left += 320;
            right += 320;
            /* then once more for the rows in the macroblocks below, if there are any */
            rows = block->rowsBelow;
            test = again & rows;
            again = 0;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        keepOrder();
        if (planes == 0) break;
    }
#endif
}

/* 0x00353340 (224 B) instruction by instruction: luma, mean of two rows, averaged with the destination */
void _rix_101(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 1, 0, 1);
#else
    register Quad round REG(25), pixL REG(8), pixR REG(9), win REG(10), prev REG(8), pixL2 REG(10), pixR2 REG(15);
    register Quad win2 REG(2), lo REG(10), hi REG(15), old REG(10), oldHi REG(15), avg REG(10), avgHi REG(10);
    register Quad outHi REG(3);
    Quad pos, sumHi, out, acc, accHi, prevHi, mean, meanHi, sum;
    register u_int left REG(5), right REG(6), stride REG(12), rowStep REG(24);
    u_int dst;
    int rows;
    register int offset REG(13), again REG(11), test REG(10);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    /* the first row: read ahead, each result needs two */
    pixL = QUAD_AT(left);
    pixR = QUAD_AT(right);
    mtsab(offset, 0);
    qfsrv(win, pixR, pixL);
    rowStep = stride << 1;
    pextlb(prev, 0, win);
    again = -1;
    pextub(prevHi, 0, win);
    if (rows == 0) goto below;
    do {
        do {
            left += stride;
            right += stride;
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL2 = QUAD_AT(left);
            pixR2 = QUAD_AT(right);
            qfsrv(win2, pixR2, pixL2);
            pextlb(lo, 0, win2);
            rows--;
            pextub(hi, 0, win2);
            paddh(sum, prev, lo);
            paddh(sumHi, prevHi, hi);
            por(prev, lo, 0);
            por(prevHi, hi, 0);
            /* round and halve */
            paddh(sum, sum, round);
            paddh(sumHi, sumHi, round);
            psrlh(mean, sum, 1);
            psrlh(meanHi, sumHi, 1);
            /* average with what is there */
            old = QUAD_AT(dst);
            oldHi = QUAD_AT(dst + 16);
            paddh(acc, mean, old);
            paddh(accHi, meanHi, oldHi);
            /* round and halve */
            paddh(avg, acc, round);
            psrlh(out, avg, 1);
            /* round up, unless the sum is 0 */
            pcgth(pos, accHi, 0);
            psrlh(pos, pos, 15);
            paddh(avgHi, accHi, pos);
            psrlh(outHi, avgHi, 1);
            QUAD_AT(dst) = out;
            QUAD_AT(dst + 16) = outHi;
            dst += rowStep;
        } while (rows > 0);
below:
        keepOrder();
        /* then once more for the rows in the macroblocks below, if there are any */
        left += 128;
        right += 128;
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x00353420 (232 B) instruction by instruction: chroma, mean of two rows, averaged with the destination */
void _ri0_101(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 1, 0, 1);
#else
    register Quad round REG(25), pix REG(8), win REG(8), prev REG(15), cur16 REG(10), sum REG(9), sum2 REG(10);
    register Quad old REG(8), pos REG(9);
    Quad avg, acc, out, mean;
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(24);
    register int offset REG(13), flags REG(11), rows REG(7), test REG(10);
    register long pixL REG(8), pixR REG(9);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    flags = 1;
    rowStep = stride << 1;
    mtsab(offset, 0);
    do {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        /* the first row: read ahead, each result needs two */
        pixL = LONG_AT(left);
        pixR = LONG_AT(right);
        pcpyld(pix, pixR, pixL);
        qfsrv(win, pix, pix);
        flags |= 0x8000;
        pextlb(prev, 0, win);
        if (rows == 0) goto below;
        do {
            do {
                left += stride;
                right += stride;
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                paddh(sum, cur16, prev);
                por(prev, cur16, 0);
                /* round and halve */
                paddh(sum2, sum, round);
                psrlh(mean, sum2, 1);
                /* average with what is there */
                old = QUAD_AT(dst);
                paddh(acc, mean, old);
                /* round up, unless the sum is 0 */
                pcgth(pos, acc, 0);
                psrlh(pos, pos, 15);
                paddh(avg, acc, pos);
                psrlh(out, avg, 1);
                QUAD_AT(dst) = out;
                dst += rowStep;
            } while (rows > 0);
below:
            /* then once more for the rows in the macroblocks below, if there are any */
            psrah(test, flags, 15);
            left += 320;
            rows = block->rowsBelow;
            right += 320;
            test &= rows;
            flags &= 0x7fff;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        test = flags & 0x1;
        flags &= 0xfffe;
    } while (test != 0);
#endif
}

/* 0x00353508 (216 B) instruction by instruction: luma, mean of two columns, averaged with the destination */
void _rix_110(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 1, 1, 0);
#else
    register Quad round REG(25), pixL REG(10), pixR REG(15), nextLo REG(2), sum REG(10), sumHi REG(15);
    register Quad mean REG(2), old REG(10), oldHi REG(15), avg REG(10), avgHi REG(10), outHi REG(3);
    Quad rest, acc, pos, sum2, next, win, hi, out, lo, meanHi, sumHi2, accHi, nextHi;
    register u_int left REG(5), dst REG(14), rowStep REG(8);
    u_int stride, right;
    register int rows REG(7), again REG(11), test REG(12);
    int offset, one;

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    one = 1;
    stride = block->stride;
    rowStep = stride << 1;
    again = -1;
    do {
        do {
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL = QUAD_AT(left);
            pixR = QUAD_AT(right);
            mtsab(offset, 0);
            qfsrv(win, pixR, pixL);
            qfsrv(rest, pixL, pixR);
            pextlb(lo, 0, win);
            rows--;
            pextub(hi, 0, win);
            mtsab(one, 0);
            qfsrv(next, rest, win);
            pextlb(nextLo, 0, next);
            pextub(nextHi, 0, next);
            paddh(sum, lo, nextLo);
            paddh(sumHi, hi, nextHi);
            /* round and halve */
            paddh(sum2, sum, round);
            paddh(sumHi2, sumHi, round);
            psrlh(mean, sum2, 1);
            psrlh(meanHi, sumHi2, 1);
            /* average with what is there */
            old = QUAD_AT(dst);
            oldHi = QUAD_AT(dst + 16);
            paddh(acc, mean, old);
            paddh(accHi, meanHi, oldHi);
            /* round and halve */
            paddh(avg, acc, round);
            psrlh(out, avg, 1);
            /* round up, unless the sum is 0 */
            pcgth(pos, accHi, 0);
            psrlh(pos, pos, 15);
            paddh(avgHi, accHi, pos);
            psrlh(outHi, avgHi, 1);
            QUAD_AT(dst) = out;
            QUAD_AT(dst + 16) = outHi;
            left += stride;
            right += stride;
            dst += rowStep;
        } while (rows > 0);
        left += 128;
        right += 128;
        /* then once more for the rows in the macroblocks below, if there are any */
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x003535e0 (208 B) instruction by instruction: chroma, mean of two columns, averaged with the destination */
void _ri0_110(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 1, 1, 0);
#else
    register Quad round REG(25), pix REG(8), cur16 REG(9), next REG(10), next16 REG(8), sum REG(10), old REG(8);
    register Quad pos REG(9);
    Quad out, avg, acc, mean, win;
    register u_int left REG(5), right REG(6), dst REG(14), rowStep REG(2);
    u_int planes, stride;
    register int offset REG(13), one REG(24), rows REG(7), test REG(10);
    int again;
    long pixL;
    register long pixR REG(9);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    one = 1;
    planes = -1;
    stride = block->stride;
    rowStep = stride << 1;
    for (;; planes = 0) {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        again = -1;
        do {
            do {
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                mtsab(offset, 0);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                left += stride;
                right += stride;
                mtsab(one, 0);
                qfsrv(next, 0, win);
                pextlb(next16, 0, next);
                paddh(sum, cur16, next16);
                /* round and halve */
                paddh(sum, sum, round);
                psrlh(mean, sum, 1);
                /* average with what is there */
                old = QUAD_AT(dst);
                paddh(acc, mean, old);
                /* round up, unless the sum is 0 */
                pcgth(pos, acc, 0);
                psrlh(pos, pos, 15);
                paddh(avg, acc, pos);
                psrlh(out, avg, 1);
                QUAD_AT(dst) = out;
                dst += rowStep;
            } while (rows > 0);
            left += 320;
            right += 320;
            /* then once more for the rows in the macroblocks below, if there are any */
            rows = block->rowsBelow;
            test = again & rows;
            again = 0;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        keepOrder();
        if (planes == 0) break;
    }
#endif
}

/* 0x003536b0 (288 B) instruction by instruction: luma, mean of 2x2 pixels, averaged with the destination */
void _rix_111(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateLuma(block, 1, 1, 1);
#else
    register Quad round REG(25), pixL REG(8), pixR REG(9), win REG(10), hi REG(9), nextLo REG(10), nextHi REG(15);
    register Quad prev REG(8), pixL2 REG(10), pixR2 REG(15), rest2 REG(3), lo2 REG(10), sumHi REG(15), old REG(10);
    register Quad oldHi REG(15), avg REG(10), avgHi REG(10);
    Quad sumHi2, lo, sum2, mean, meanHi, rest, acc, sum, out, nextHi2, next2, next, outHi, win2, prevHi, hi2;
    Quad nextLo2, accHi;
    register u_int left REG(5), right REG(6), stride REG(24), rowStep REG(10);
    u_int dst;
    int rows;
    register int offset REG(13), one REG(12), again REG(11), test REG(10);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    psllh(round, round, 1);
    /* the parameters */
    left = block->left;
    right = block->right;
    rows = block->rows;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    one = 1;
    /* the first row: read ahead, each result needs two */
    pixL = QUAD_AT(left);
    pixR = QUAD_AT(right);
    mtsab(offset, 0);
    qfsrv(win, pixR, pixL);
    qfsrv(rest, pixL, pixR);
    pextlb(lo, 0, win);
    pextub(hi, 0, win);
    again = -1;
    mtsab(one, 0);
    qfsrv(next, rest, win);
    pextlb(nextLo, 0, next);
    pextub(nextHi, 0, next);
    paddh(prev, lo, nextLo);
    paddh(prevHi, hi, nextHi);
    if (rows == 0) goto below;
    do {
        do {
            left += stride;
            right += stride;
            /* a row of the two columns, 16 pixels from byte `offset` on */
            pixL2 = QUAD_AT(left);
            pixR2 = QUAD_AT(right);
            mtsab(offset, 0);
            qfsrv(win2, pixR2, pixL2);
            qfsrv(rest2, pixL2, pixR2);
            pextlb(lo2, 0, win2);
            rows--;
            pextub(hi2, 0, win2);
            mtsab(one, 0);
            qfsrv(next2, rest2, win2);
            pextlb(nextLo2, 0, next2);
            pextub(nextHi2, 0, next2);
            paddh(sum, lo2, nextLo2);
            paddh(sumHi, hi2, nextHi2);
            paddh(sum2, prev, sum);
            paddh(sumHi2, prevHi, sumHi);
            por(prev, sum, 0);
            por(prevHi, sumHi, 0);
            /* round and divide by four */
            paddh(sum2, sum2, round);
            paddh(sumHi2, sumHi2, round);
            psrlh(mean, sum2, 2);
            psrlh(meanHi, sumHi2, 2);
            /* average with what is there */
            old = QUAD_AT(dst);
            oldHi = QUAD_AT(dst + 16);
            paddh(acc, mean, old);
            paddh(accHi, meanHi, oldHi);
            /* 1 for this average. The register is the one of the mean of four: from the second row on that rounds with 1, not 2 */
            pnor(round, 0, 0);
            psrlh(round, round, 15);
            /* round and halve */
            paddh(avg, acc, round);
            psrlh(out, avg, 1);
            paddh(avgHi, accHi, round);
            psrlh(outHi, avgHi, 1);
            QUAD_AT(dst) = out;
            rowStep = stride << 1;
            QUAD_AT(dst + 16) = outHi;
            dst += rowStep;
        } while (rows > 0);
below:
        keepOrder();
        /* then once more for the rows in the macroblocks below, if there are any */
        left += 128;
        right += 128;
        rows = block->rowsBelow;
        test = again & rows;
        again = 0;
    } while (test != 0);
#endif
}

/* 0x003537d0 (280 B) instruction by instruction: chroma, mean of 2x2 pixels, averaged with the destination */
void _ri0_111(McBlock *block)
{
#ifdef SDK_PORTABLE
    interpolateChroma(block, 1, 1, 1);
#else
    register Quad round REG(25), pix REG(8), win REG(8), cur16 REG(9), next REG(10), next16 REG(8), prev REG(15);
    register Quad sum REG(10), sum2 REG(9), old REG(8), pos REG(9);
    Quad out, avg, acc, mean;
    register u_int left REG(5), right REG(6), dst REG(14), stride REG(12), rowStep REG(8);
    register int offset REG(13), one REG(24), flags REG(11), rows REG(7), test REG(10);
    register long pixL REG(8), pixR REG(9);

    /* the rounding constant, in every halfword */
    pnor(round, 0, 0);
    psrlh(round, round, 15);
    psllh(round, round, 1);
    /* the parameters */
    left = block->left;
    right = block->right;
    dst = block->dst;
    offset = block->x;
    stride = block->stride;
    one = 1;
    flags = 1;
    do {
        /* one plane: Cb, then Cr */
        rows = block->rows;
        /* the first row: read ahead, each result needs two */
        pixL = LONG_AT(left);
        pixR = LONG_AT(right);
        pcpyld(pix, pixR, pixL);
        mtsab(offset, 0);
        qfsrv(win, pix, pix);
        pextlb(cur16, 0, win);
        left += stride;
        flags |= 0x8000;
        mtsab(one, 0);
        qfsrv(next, 0, win);
        pextlb(next16, 0, next);
        paddh(prev, cur16, next16);
        if (rows == 0) goto below;
        do {
            do {
                right += stride;
                /* a row of the two columns, 8 pixels from byte `offset` on */
                pixL = LONG_AT(left);
                pixR = LONG_AT(right);
                pcpyld(pix, pixR, pixL);
                mtsab(offset, 0);
                qfsrv(win, pix, pix);
                pextlb(cur16, 0, win);
                rows--;
                left += stride;
                mtsab(one, 0);
                qfsrv(next, 0, win);
                pextlb(next16, 0, next);
                paddh(sum, cur16, next16);
                paddh(sum2, sum, prev);
                por(prev, sum, 0);
                /* round and divide by four */
                paddh(sum, sum2, round);
                psrlh(mean, sum, 2);
                /* average with what is there */
                old = QUAD_AT(dst);
                paddh(acc, mean, old);
                /* round up, unless the sum is 0 */
                pcgth(pos, acc, 0);
                psrlh(pos, pos, 15);
                paddh(avg, acc, pos);
                rowStep = stride << 1;
                psrlh(out, avg, 1);
                QUAD_AT(dst) = out;
                dst += rowStep;
            } while (rows > 0);
below:
            /* then once more for the rows in the macroblocks below, if there are any */
            psrah(test, flags, 15);
            left += 320;
            rows = block->rowsBelow;
            right += 320;
            test &= rows;
            flags &= 0x7fff;
        } while (test != 0);
        /* the other plane */
        left = block->left;
        right = block->right;
        dst = block->dst;
        left += 64;
        right += 64;
        dst += 128;
        test = flags & 0x1;
        flags &= 0xfffe;
    } while (test != 0);
#endif
}

/* 0x003538e8 (96 B) instruction by instruction: image = prediction + residual, saturated to 0..255: the 384 bytes of a macroblock */
void _copyAddRefImage(u_int image, u_int prediction, u_int residual)
{
#ifdef SDK_PORTABLE
    u_char *out = (u_char *)(u_long)image;
    const short *p = (const short *)(u_long)prediction;
    const short *r = (const short *)(u_long)residual;
    int i;

    for (i = 0; i < 384; i++)
        out[i] = saturate((short)(p[i] + r[i]));
#else
    register int count REG(12);
    register const Quad *mask REG(10);
    register Quad max REG(11), sum REG(8), sumHi REG(9), rest REG(13), pixels REG(10);
    Quad restHi;

    count = 24;
    mask = &pixelMask;
    max = *mask;
    do {
        /* 16 pixels: the two sums, between 0 and max */
        sum = QUAD_AT(prediction);
        count--;
        rest = QUAD_AT(residual);
        image += 16;
        sumHi = QUAD_AT(prediction + 16);
        paddh(sum, sum, rest);
        restHi = QUAD_AT(residual + 16);
        pminh(sum, sum, max);
        paddh(sumHi, sumHi, restHi);
        pmaxh(sum, sum, 0);
        pminh(sumHi, sumHi, max);
        prediction += 32;
        pmaxh(sumHi, sumHi, 0);
        residual += 32;
        /* back to bytes */
        ppacb(pixels, sumHi, sum);
        QUAD_AT(image - 16) = pixels;
    } while (count != 0);
#endif
}

/* 0x00353948 (96 B) instruction by instruction: image = residual, saturated to 0..255. The mask 0x00ff of the pixels lies before the return: as
   instructions its four words do nothing (dsra32 of a register into $0) */
void _copyRefImage(u_int image, u_int residual)
{
#ifdef SDK_PORTABLE
    u_char *out = (u_char *)(u_long)image;
    const short *r = (const short *)(u_long)residual;
    int i;

    for (i = 0; i < 384; i++)
        out[i] = saturate(r[i]);
#else
    register int count REG(12);
    register const Quad *mask REG(10);
    register Quad max REG(11), value REG(8), valueHi REG(9), pixels REG(10);

    count = 24;
    mask = &pixelMask;
    max = *mask;
    do {
        /* 16 pixels, between 0 and max */
        value = QUAD_AT(residual);
        count--;
        pminh(value, value, max);
        valueHi = QUAD_AT(residual + 16);
        pmaxh(value, value, 0);
        pminh(valueHi, valueHi, max);
        residual += 32;
        pmaxh(valueHi, valueHi, 0);
        image += 16;
        /* back to bytes */
        ppacb(pixels, valueHi, value);
        QUAD_AT(image - 16) = pixels;
    } while (count != 0);
    QUAD_IN_CODE(PIXEL_MASK, 0x00ff00ff);
#endif
}

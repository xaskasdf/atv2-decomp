/* Tgafile.cpp - curated reconstruction of TU "Tgafile.cpp"
 * (0x16bf10-0x16d58f, asserts at 0x420398): reading TGA images
 * (truecolor, raw or RLE, 16/24/32 bits; flipped to top-down, BGR swapped
 * to RGB) from a stream, and writing them. TextureMapManager.cpp ends
 * before it; Tokenizer.cpp (no asserts) follows at 0x16d590.
 *
 * Checked against the disassembly; the byte-swap loops the compiler
 * unrolled by eight are written plainly.
 */
#include "curated/psx_render.h"                /* TgaImage, Stream_Read, g_fileReader, Mem_*,
                                                   memcpy */
#include "curated/psx_file_io.h"               /* fopen, fwrite, fclose */


int Tga_Read24(TgaImage *img, s64 stream);
int Tga_Read32(TgaImage *img, s64 stream);
int Tga_Read16(TgaImage *img, s64 stream);
TgaImage *Tga_ReadHeader(s64 stream, TgaImage *img);
int Tga_Write(TgaImage *img, s32 stride, s32 mode, u8 descriptor);

static const char kFile[] = "Tgafile.cpp";

/* the pixel buffer for size bytes, kept when big enough (inlined) */
static inline int EnsurePixels(TgaImage *img, u32 size, int freeLine, int allocLine)
{
    if (size > img->pixelsSize) {
        if (img->pixels != NULL)
            Mem_Free(img->pixels, kFile, freeLine);
        img->pixels = NULL;
        img->pixelsSize = 0;
    }
    if (img->pixels == NULL) {
        img->pixels = (u8 *)Mem_AllocTemp(size, kFile, allocLine);
        if (img->pixels == NULL)
            return 0;
        img->pixelsSize = size;
    }
    return 1;
}

/* a bottom-up image is turned top-down, rows swapped through rowBuf
   (inlined) */
static inline int FlipRows(TgaImage *img, s32 pixelSize, int freeLine, int allocLine)
{
    s32 i;
    u8 *buf, *bot, *top;

    if (!(img->descriptor & 0x20)) {
        top = img->pixels;
        bot = top + img->width * (img->height - 1) * pixelSize;
        if (img->rowBuf != NULL && img->rowBufSize < (u32)(img->width * pixelSize)) {
            Mem_Free(img->rowBuf, kFile, freeLine);
            img->rowBufSize = 0;
            img->rowBuf = NULL;
        }
        if (img->rowBuf == NULL) {
            if ((img->rowBuf = (u8 *)Mem_AllocTemp(img->width * pixelSize, kFile, allocLine)) == NULL)
                return 0;
            img->rowBufSize = img->width * pixelSize;
        }
        buf = img->rowBuf;
        for (i = 0; i < img->height / 2; i++) {
            memcpy(buf, top, img->width * pixelSize);
            memcpy(top, bot, img->width * pixelSize);
            memcpy(bot, buf, img->width * pixelSize);
            top += img->width * pixelSize;
            bot -= img->width * pixelSize;
        }
        img->descriptor |= 0x20;
    }
    return 1;
}

/* swaps bytes 0 and 2 of n pixels of size bytes (BGR <-> RGB) */
static inline void SwapRB(u8 *p, s32 n, s32 size)
{
    u8  t;
    s32 i;

    for (i = 0; i < n; i++) {
        u8 *q = &p[i * size];

        t = q[0];
        q[0] = q[2];
        q[2] = t;
    }
}

/* the swap written out with the caller's own i and t (Tga_Read24: its counter and
   temporary are the function's, not an inline's) */
#define SWAP_RB_LOOP(p, n, size) \
    for (i = 0; i < (n); i++) { \
        u8 *q = &(p)[i * (size)]; \
 \
        t = q[0]; \
        q[0] = q[2]; \
        q[2] = t; \
    }

/* the same swap, kept a loop (Tga_Write) */
static inline void SwapRB_Rows(u8 *p, s32 n, s32 size)
{
    u8  t;
    s32 i;

    for (i = 0; i < n; i++, p += size) {
        t = p[0];
        p[0] = p[2];
        p[2] = t;
    }
}

static inline int Tga_ShortRead(s64 stream, void *p, s32 size, s32 n)
{
    return Stream_Read(g_fileReader, stream, p, size, n) != n;
}

/* 0x0016bf10 (1348 B) the 24-bit pixels */
int Tga_Read24(TgaImage *img, s64 stream)
{
    u8 *top;
    u8 *p, hdr, px[3];
    u8 *end;
    u8 *bot;
    s32 n = img->width * img->height;
    u8 *buf;
    s32 fi;
    u32 count;
    u32 size = n * 3u;
    s32 run;
    u8 t;
    s32 i;

    if (size > img->pixelsSize) {
        if (img->pixels != NULL)
            Mem_Free(img->pixels, kFile, 41);
        img->pixels = NULL;
        img->pixelsSize = 0;
    }
    if (img->pixels == NULL) {
        if ((img->pixels = (u8 *)Mem_AllocTemp(size, kFile, 50)) == NULL)
            return 0;
        img->pixelsSize = size;
    }
    p = img->pixels;
    end = p + n * 3;
    if (img->imageType == 2) {
        if (Stream_Read(g_fileReader, stream, p, 3, n) != n)
            return 0;
        SWAP_RB_LOOP(p, n, 3);
    } else {
        while (p < end) {
            Stream_Read(g_fileReader, stream, &hdr, 1, 1);
            count = hdr;
            if (hdr & 0x80) {
                count &= 0x7f;
                if (Stream_Read(g_fileReader, stream, px, 3, 1) != 1)
                    return 0;
                t = px[0];
                px[0] = px[2];
                px[2] = t;
                do {
                    u8 *q = p;

                    p += 3;
                    q[0] = px[0];
                    q[1] = px[1];
                    q[2] = px[2];
                } while (count-- != 0);
            } else {
                if (Tga_ShortRead(stream, p, 3, count + 1))
                    return 0;
                run = (s32)count;
                SWAP_RB_LOOP(p, run + 1, 3);
                p += (count + 1) * 3;
            }
        }
    }
    if (!(img->descriptor & 0x20)) {
        top = img->pixels;
        bot = top + img->width * (img->height - 1) * 3;
        if (img->rowBuf != NULL && img->rowBufSize < (u32)(img->width * 3)) {
            Mem_Free(img->rowBuf, kFile, 104);
            img->rowBufSize = 0;
            img->rowBuf = NULL;
        }
        if (img->rowBuf == NULL) {
            if ((img->rowBuf = (u8 *)Mem_AllocTemp(img->width * 3, kFile, 109)) == NULL)
                return 0;
            img->rowBufSize = img->width * 3;
        }
        buf = img->rowBuf;
        for (fi = 0; fi < img->height / 2; fi++) {
            memcpy(buf, top, img->width * 3);
            memcpy(top, bot, img->width * 3);
            memcpy(bot, buf, img->width * 3);
            top += img->width * 3;
            bot -= img->width * 3;
        }
        img->descriptor |= 0x20;
    }
    return 1;
}

/* 0x0016c460 (1056 B) the 32-bit pixels */
int Tga_Read32(TgaImage *img, s64 stream)
{
    u8 *p, *end;
    s32 n = img->width * img->height;
    u8 hdr, px[4];
    u32 size = n * 4u;
    s32 i;
    u8 t;
    u32 count;

    if (size > img->pixelsSize) {
        if (img->pixels != NULL)
            Mem_Free(img->pixels, kFile, 146);
        img->pixels = NULL;
        img->pixelsSize = 0;
    }
    if (img->pixels == NULL) {
        if ((img->pixels = (u8 *)Mem_AllocTemp(size, kFile, 155)) == NULL)
            return 0;
        img->pixelsSize = size;
    }
    p = img->pixels;
    end = p + n * 4;
    if (img->imageType == 2) {
        if (Stream_Read(g_fileReader, stream, p, 4, n) != n)
            return 0;
        SWAP_RB_LOOP(p, n, 4);
    } else {
        while (p < end) {
            Stream_Read(g_fileReader, stream, &hdr, 1, 1);
            count = hdr;
            if (hdr & 0x80) {
                {
                    count &= 0x7f;
                    if (Stream_Read(g_fileReader, stream, px, 4, 1) != 1)
                        return 0;
                    t = px[0];
                    px[0] = px[2];
                    px[2] = t;
                    do {
                        u8 *q = p;

                        p += 4;
                        q[0] = px[0];
                        q[1] = px[1];
                        q[2] = px[2];
                        q[3] = px[3];
                    } while (count-- != 0);
                }
            } else {
                {
                    count++;
                    do {
                        if (Stream_Read(g_fileReader, stream, p, 4, 1) != 1)
                            return 0;
                        t = p[0];
                        p[0] = p[2];
                        p[2] = t;
                        p += 4;
                    } while (--count != 0);
                }
            }
        }
    }
    return FlipRows(img, 4, 209, 214);
}

/* 0x0016c880 (836 B) the 16-bit pixels (kept as they are) */
int Tga_Read16(TgaImage *img, s64 stream)
{
    s32  n = img->width * img->height, y;
    u16 *end;
    u8  *buf;
    u16 *p;
    u8  *top;
    u32  count;
    u8  *bot;
    s32  i;
    u16  px;
    u8   hdr;
    u32  size = n * 2u;

    if (size > img->pixelsSize) {
        if (img->pixels != NULL)
            Mem_Free(img->pixels, kFile, 258);
        img->pixels = NULL;
        img->pixelsSize = 0;
    }
    if (img->pixels == NULL) {
        if ((img->pixels = (u8 *)Mem_AllocTemp(size, kFile, 267)) == NULL)
            return 0;
        img->pixelsSize = size;
    }
    p = (u16 *)img->pixels;
    end = p + n;
    if (img->imageType == 2) {
        for (y = 0; y < img->height; y++) {
            s32 w = img->width;

            if (Stream_Read(g_fileReader, stream, p, 2, w) != w)
                return 0;
            p += (s16)w;
        }
    } else {
        while (p < end) {
            Stream_Read(g_fileReader, stream, &hdr, 1, 1);
            count = hdr;
            if (hdr & 0x80) {
                count &= 0x7f;
                if (Stream_Read(g_fileReader, stream, &px, 2, 1) != 1)
                    return 0;
                do
                    *p++ = px;
                while (count-- != 0);
            } else {
                if (Tga_ShortRead(stream, p, 2, count + 1))
                    return 0;
                p += count + 1;
            }
        }
    }
    if (!(img->descriptor & 0x20)) {
        top = img->pixels;
        bot = top + img->width * (img->height - 1) * 2;
        if (img->rowBuf != NULL && img->rowBufSize < (u32)(img->width * 2)) {
            Mem_Free(img->rowBuf, kFile, 319);
            img->rowBufSize = 0;
            img->rowBuf = NULL;
        }
        if (img->rowBuf == NULL) {
            if ((img->rowBuf = (u8 *)Mem_AllocTemp(img->width * 2, kFile, 324)) == NULL)
                return 0;
            img->rowBufSize = img->width * 2;
        }
        buf = img->rowBuf;
        for (i = 0; i < img->height / 2; i++) {
            memcpy(buf, top, img->width * 2);
            memcpy(top, bot, img->width * 2);
            memcpy(bot, buf, img->width * 2);
            top += img->width * 2;
            bot -= img->width * 2;
        }
        img->descriptor |= 0x20;
    }
    return 1;
}

/* 0x0016cbd0 (648 B) reads the header into img (NULL: a new one); NULL
   for an unreadable header, other depths than 16/24/32 or other types
   than raw/RLE truecolor (img is freed then, even a given one) */
TgaImage *Tga_ReadHeader(s64 stream, TgaImage *img)
{
    TgaImage *h;

    if (img != NULL)
        {
        h = img;
    }
    else
        {
        if ((h = (TgaImage *)Mem_AllocTemp(sizeof(TgaImage), kFile, 361)) == NULL)
            goto fail;
    }
    if (img == NULL) {
        h->pixels = NULL;
        h->pixelsSize = 0;
        h->rowBuf = NULL;
        h->rowBufSize = 0;
    }
    h->name[0] = '\0';
    if (Stream_Read(g_fileReader, stream, &h->idLength, 1, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->colorMapType, 1, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->imageType, 1, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->colorMapStart, 2, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->colorMapLength, 2, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->colorMapDepth, 1, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->xOrigin, 2, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->yOrigin, 2, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->width, 2, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->height, 2, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->bpp, 1, 1) != 1 ||
        Stream_Read(g_fileReader, stream, &h->descriptor, 1, 1) != 1)
        goto fail;
    if (h->bpp != 16 && h->bpp != 24 && h->bpp != 32)
        goto fail;
    if (h->imageType != 2 && h->imageType != 10)
        goto fail;
    return h;

fail:
    if (h != NULL) {
        if (h->pixels != NULL)
            Mem_Free(h->pixels, kFile, 413);
        Mem_Free(h, kFile, 414);
    }
    return NULL;
}

/* 0x0016ce60 (240 B) a TGA from stream into img (NULL: a new one) */
TgaImage *Tga_Load(s64 stream, TgaImage *img)
{
    TgaImage *h;

    if ((h = Tga_ReadHeader(stream, img)) == NULL)
        return NULL;
    if (h->bpp == 24) {
        if (!Tga_Read24(h, stream))
            goto fail;
    } else if (h->bpp == 32) {
        if (!Tga_Read32(h, stream))
            goto fail;
    } else {
        if (!Tga_Read16(h, stream))
            goto fail;
    }
    strcpy(h->name, "");                                /* 0x004203a8 */
    return h;
fail:
    if (h != NULL) {
        if (h->pixels != NULL)
            Mem_Free(h->pixels, kFile, 553);
        Mem_Free(h, kFile, 554);
    }
    return NULL;
}

/* 0x0016cf50 (64 B) a 32-bit raw header over pixels */
static void Tga_InitHeader(TgaImage *img, u8 *pixels, s16 width, s16 height)
{
    img->idLength = 0;
    img->colorMapType = 0;
    img->imageType = 2;
    img->colorMapStart = 0;
    img->colorMapLength = 0;
    img->colorMapDepth = 0;
    img->xOrigin = 0;
    img->yOrigin = 0;
    img->width = width;
    img->height = height;
    img->bpp = 32;
    img->descriptor = 0;
    img->pixels = pixels;
}

/* 0x0016cf90 (104 B) writes 32-bit pixels to path */
void Tga_Save(u8 *pixels, s16 width, s16 height, s32 stride, const char *path, u8 descriptor)
{
    TgaImage img;

    Tga_InitHeader(&img, pixels, width, height);
    strcpy(img.name, path);
    Tga_Write(&img, stride, 0, descriptor);
}

/* a row of 32-bit pixels written; nonzero when it came short */
static inline s32 RowFailed(void *row, s32 w, void *f)
{
    return w != (s32)fwrite(row, 4, w, f);
}

/* 0x0016d000 (1304 B) writes img to the file img->name: the header, then
   the rows (stride bytes apart, 0: packed), RGB swapped back to BGR in
   place; 16-bit pixels go as 555 unless mode is 0x3e0. A failed 16-bit
   write leaves the file open (as in the original). */
int Tga_Write(TgaImage *img, s32 stride, s32 mode, u8 descriptor)
{
    TgaImage *const im = img;
    s32 w;
    void *f;
    s32 i;
    u8 *row;
    s32 k;
    u8 *p;
    u16 *pp;
    u16 v;
    s32 n;
    s32 x;
    s32 y;
    s32 y_2;

    if ((f = fopen(im->name, "wb")) == NULL)
        return 0;
    im->descriptor = descriptor;
    im->imageType = 2;
    if (fwrite(&im->idLength, 1, 1, f) != 1 ||
        fwrite(&im->colorMapType, 1, 1, f) != 1 ||
        fwrite(&im->imageType, 1, 1, f) != 1 ||
        fwrite(&im->colorMapStart, 2, 1, f) != 1 ||
        fwrite(&im->colorMapLength, 2, 1, f) != 1 ||
        fwrite(&im->colorMapDepth, 1, 1, f) != 1 ||
        fwrite(&im->xOrigin, 2, 1, f) != 1 ||
        fwrite(&im->yOrigin, 2, 1, f) != 1 ||
        fwrite(&im->width, 2, 1, f) != 1 ||
        fwrite(&im->height, 2, 1, f) != 1 ||
        fwrite(&im->bpp, 1, 1, f) != 1 ||
        fwrite(&im->descriptor, 1, 1, f) != 1)
        goto fail;
    if (im->bpp == 24) {
        if (stride == 0)
            stride = im->width * 3;
        for (i = 0; i < im->height; i++) {
            row = im->pixels + i * (stride / 3) * 3;
            for (x = 0; x < im->width; x++) {
                u8 *q = row + x * 3;
                u8 t = q[0];

                q[0] = q[2];
                q[2] = t;
            }
            if ((s32)fwrite(row, 3, im->width, f) != im->width)
                goto fail;
        }
    } else if (im->bpp == 32) {
        w = im->width;
        n = w * im->height;
        p = im->pixels;

        for (k = 0; k < n; k += w) {
            for (x = 0; x < w; x++) {
                u8 *q = p + x * 4;
                u8 t = q[0];

                q[0] = q[2];
                q[2] = t;
            }
            if (RowFailed(p, w, f))
                goto fail;
            p += w * 4;
        }
    } else {
        if (stride == 0)
            stride = im->width * 2;
        if (mode == 0x3e0) {
            for (y = 0; y < im->height; y++) {
                if (fwrite(im->pixels + y * (stride / 2) * 2, 2, im->width, f) !=
                    im->width)
                    return 0;
            }
        } else {
            for (y_2 = 0; y_2 < im->height; y_2++) {
                pp = (u16 *)(im->pixels + y_2 * (stride / 2) * 2);
                for (x = 0; x < im->width; x++) {
                    v = (*pp & 0x1f) | (((*pp & 0xffe0) >> 1) & 0x7fe0);   /* 565 -> 555 */
                    if (fwrite(&v, 2, 1, f) != 1)
                        return 0;
                    pp++;
                }
            }
        }
    }
    fclose(f);
    return 1;

fail:
    if (f != NULL)
        fclose(f);
    return 0;
}

/* 0x0016d520 (112 B) frees an image and its buffers */
void Tga_Free(TgaImage *img)
{
    if (img != NULL) {
        if (img->pixels != NULL)
            Mem_Free(img->pixels, kFile, 876);
        if (img->rowBuf != NULL)
            Mem_Free(img->rowBuf, kFile, 877);
        Mem_Free(img, kFile, 878);
    }
}

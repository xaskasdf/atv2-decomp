/* Pixtrans.cpp - curated reconstruction of TU "Pixtrans.cpp"
 * (0x147b40-0x14d90f, asserts at 0x41f058): the pixel conversions (see
 * curated/pixtrans.h) - the layouts named by their decimal codes (8: 8-bit
 * palette, 555, 565, 1555, 4444 (ARGB), 888, 8888), each pair converted by
 * its own function (Pixtrans_Convert dispatches), the 2x2 halvings that
 * make the mip levels (Pixtrans_Reduce), and a Floyd-Steinberg dither to 5
 * bits a channel (to 16-bit, or to 8-bit through a ColorMapper). The
 * physics rigid body TU ends before it; PSXAudio.cpp follows at 0x14d910.
 * Pitches are in pixels. The compiler unrolled most pixel loops by 8.
 *
 * Checked against the disassembly.
 */
#include "curated/pixtrans.h"
#include "curated/psx_render.h"         /* Mem_*, memcpy */

extern s32   Tex_LayoutBits(s32 layout);                                        /* 0x0016bdc0 */

#define PIX_MIN(a, b)           ((a) < (b) ? (a) : (b))
#define PIX_MAX(a, b)           ((a) > (b) ? (a) : (b))
#define PIX_ABS(a)              ((a) < 0 ? -(a) : (a))

/* 0x00147b40 (60 B) n 888 pixels as 16.16 triples (n at least 1) */
static void Pixtrans_Expand888(const u8 *src, s32 *dst, s32 n)
{
    do {
        dst[0] = src[0] << 16;
        dst[1] = src[1] << 16;
        dst[2] = src[2] << 16;
        src += 3;
        dst += 3;
    } while (--n != 0);
}

/* 0x00147b80 (72 B) n 565 pixels as 16.16 triples */
static void Pixtrans_Expand565(const u16 *src, s32 *dst, s32 n)
{
    do {
        dst[0] = (*src & 0xf800) << 8;
        dst[1] = (*src & 0x7e0) << 13;
        dst[2] = (*src & 0x1f) << 19;
        src++;
        dst += 3;
    } while (--n != 0);
}

/* 0x00147bd0 (72 B) n 555 pixels as 16.16 triples */
static void Pixtrans_Expand555(const u16 *src, s32 *dst, s32 n)
{
    do {
        dst[0] = (*src & 0x7c00) << 9;
        dst[1] = (*src & 0x3e0) << 14;
        dst[2] = (*src & 0x1f) << 19;
        src++;
        dst += 3;
    } while (--n != 0);
}

/* 0x00147c20 (248 B) 888 halved: each pixel the mean of a 2x2 block */
int Pixtrans_Halve888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch)
{
    s32 y, x;
    const u8 *s;
    u8 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            d[0] = (s[0] + s[3] + s[srcPitch * 3 + 0] + s[srcPitch * 3 + 3]) >> 2;
            d[1] = (s[1] + s[4] + s[srcPitch * 3 + 1] + s[srcPitch * 3 + 4]) >> 2;
            d[2] = (s[2] + s[5] + s[srcPitch * 3 + 2] + s[srcPitch * 3 + 5]) >> 2;
            s += 6;
            d += 3;
        }
        src += (srcPitch + srcPitch) * 3;
        dst += dstPitch * 3;
    }
    return 1;
}

/* 0x00147d20 (672 B) 8888 halved: the mean of the block's pixels with an
   alpha (the fourth adds the third's alpha, as the original); none: clear */
int Pixtrans_Halve8888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch)
{
    s32 y, x;
    const u8 *s;
    u8 *d;
    s32 n, r, g, b, a;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            a = b = g = r = n = 0;
            if (s[3] != 0) {
                a += s[3] & 0xff;
                n++;
                r += s[0];
                g += s[1];
                b += s[2];
            }
            if (s[7] != 0) {
                a += s[7] & 0xff;
                n++;
                r += s[4];
                g += s[5];
                b += s[6];
            }
            if (s[srcPitch * 4 + 3] != 0) {
                r += s[srcPitch * 4 + 0];
                a += s[srcPitch * 4 + 3] & 0xff;
                n++;
                g += s[srcPitch * 4 + 1];
                b += s[srcPitch * 4 + 2];
            }
            if (s[srcPitch * 4 + 7] != 0) {
                r += s[srcPitch * 4 + 4];
                a += s[srcPitch * 4 + 3] & 0xff;
                n++;
                g += s[srcPitch * 4 + 5];
                b += s[srcPitch * 4 + 6];
            }
            switch (n) {
            case 0:
                d[0] = 0;
                d[1] = 0;
                d[2] = 0;
                d[3] = 0;
                break;
            case 1:
                d[0] = r;
                d[1] = g;
                d[2] = b;
                d[3] = a;
                break;
            case 2:
                d[0] = r >> 1;
                d[1] = g >> 1;
                d[2] = b >> 1;
                d[3] = a >> 1;
                break;
            case 3:
                d[0] = r / 3;
                d[1] = g / 3;
                d[2] = b / 3;
                d[3] = a / 3;
                break;
            case 4:
                d[0] = r >> 2;
                d[1] = g >> 2;
                d[2] = b >> 2;
                d[3] = a >> 2;
                break;
            }
            d += 4;
            s += 8;
        }
        src += (srcPitch + srcPitch) * 4;
        dst += dstPitch * 4;
    }
    return 1;
}

/* a 4444 or 555 pixel's channels spread apart for a packed sum (inlined) */
#define SPREAD4444(x)           ((((x) & 0xf0f0) << 12) | ((x) & 0x0f0f))
#define SPREAD555(x)            ((((x) & 0x3e0) << 15) | ((x) & 0x7c1f))

static inline s32 Pixtrans_Spread4444(u32 x)
{
    return ((x & 0xf0f0) << 12) | (x & 0x0f0f);
}

/* 0x00147fc0 (660 B) 4444 halved: flags bit 0 the packed mean (rounding
   down), else each channel rounded */
int Pixtrans_Halve4444(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 flags)
{
    const u16 *s, *s2;
    u16 *d;
    s32 y, n;
    s32 p, q, r, t, v;
    u16 *row;

    if (flags & 1) {
        row = dst;
        for (y = 0; y < height; y++) {
            dst = row;
            n = height;
            while (n-- != 0) {
                p = src[0];
                q = src[1];
                r = src[srcPitch];
                t = src[srcPitch + 1];
                v = Pixtrans_Spread4444(p);
                v += Pixtrans_Spread4444(q);
                v += Pixtrans_Spread4444(r);
                v += Pixtrans_Spread4444(t);
                v >>= 2;
                *dst++ = ((v & 0x0f0f0000) >> 12) | (v & 0x0f0f);
            }
            src += srcPitch + srcPitch;
            row += dstPitch;
        }
    } else {
        for (y = 0; y < height; y++) {
            s = src;
            d = dst;
            for (n = 0; n < width; n++) {
                r = s[srcPitch];
                q = s[1];
                p = s[0];
                t = s[srcPitch + 1];
                *d++ = (((((p & 0xf000) >> 10) + ((q & 0xf000) >> 10) + ((r & 0xf000) >> 10) + ((t & 0xf000) >> 10) + 2) >> 4) << 12) |
                       (((((p & 0xf00) >> 6) + ((q & 0xf00) >> 6) + ((r & 0xf00) >> 6) + ((t & 0xf00) >> 6) + 2) >> 4) << 8) |
                       ((((p & 0xf0) >> 2) + ((q & 0xf0) >> 2) + ((r & 0xf0) >> 2) + ((t & 0xf0) >> 2) + 2) & ~0xf) |
                       (((((p & 0xf) + (q & 0xf) + (r & 0xf) + (t & 0xf)) << 2) + 2) >> 4);
                s += 2;
            }
            src += srcPitch + srcPitch;
            dst += dstPitch;
        }
    }
    return 1;
}

/* a 1555 or 555 pixel's channels summed as 8-bit values (inlined) */
#define ADD555(x, n, r, g, b)   ((r) += ((x) & 0x7c00) >> 7, (g) += ((x) & 0x3e0) >> 2, \
                                 (n)++, (b) += ((x) & 0x1f) << 3)

/* 0x00148260 (540 B) 1555 halved: the rounded mean of the block's opaque
   pixels; fewer than two: clear */
int Pixtrans_Halve1555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch)
{
    const u16 *s;
    u16 *d;
    u16 p0, p1, p2, p3;
    s32 r, g, b, y, n, x;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            p1 = s[1];
            p2 = s[srcPitch];
            p0 = s[0];
            p3 = s[srcPitch + 1];
            r = g = b = n = 0;
            if (p0 & 0x8000)
                ADD555(p0, n, r, g, b);
            if (p1 & 0x8000)
                ADD555(p1, n, r, g, b);
            if (p2 & 0x8000)
                ADD555(p2, n, r, g, b);
            if (p3 & 0x8000)
                ADD555(p3, n, r, g, b);
            if (!(n < 2)) {
                r = (r + n * 4) / n;
                g = (g + n * 4) / n;
                b = (b + n * 4) / n;
                *d++ = (u16)(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)) | 0x8000;
            } else {
                *d++ = 0;
            }
            s += 2;
        }
        src += srcPitch + srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x00148480 (1024 B) 555 halved: flags bit 0 the packed mean; bit 1 the
   rounded mean of the pixels other than key (all key: key); else each
   channel rounded */
int Pixtrans_Halve555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, u32 flags, u32 key)
{
    const u16 *s;
    u16 *d;
    u16 p0, p1, p2, p3;
    s32 r, g, b, y, n, x;
    s32 j, cnt;
    s32 q0, q1, q2, q3, v;
    u16 *row;
    s32 ty, tx;
    const u16 *ts;
    u16 *td;
    s32 tr, tg, tb;

    if (flags & 1) {
        row = dst;
        for (j = 0; j < height; j++) {
            dst = row;
            cnt = height;
            while (cnt-- != 0) {
                q0 = src[0];
                q1 = src[1];
                q2 = src[srcPitch];
                q3 = src[srcPitch + 1];
                v = SPREAD555(q0);
                v += SPREAD555(q1);
                v += SPREAD555(q2);
                v += SPREAD555(q3);
                v >>= 2;
                *dst++ = ((v & 0x01f00000) >> 15) | (v & 0x7c1f);
            }
            src += srcPitch + srcPitch;
            row += dstPitch;
        }
    } else if (flags & 2) {
        for (y = 0; y < height; y++) {
            s = src;
            d = dst;
            for (x = 0; x < width; x++) {
                p1 = s[1];
                p2 = s[srcPitch];
                p0 = s[0];
                p3 = s[srcPitch + 1];
                r = g = b = n = 0;
                if (p0 != (key & 0xffff))
                    ADD555(p0, n, r, g, b);
                if (p1 != (key & 0xffff))
                    ADD555(p1, n, r, g, b);
                if (p2 != (key & 0xffff))
                    ADD555(p2, n, r, g, b);
                if (p3 != (key & 0xffff))
                    ADD555(p3, n, r, g, b);
                if (n > 0) {
                    r = (r + n * 4) / n;
                    g = (g + n * 4) / n;
                    b = (b + n * 4) / n;
                    *d++ = ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
                } else {
                    *d++ = key;
                }
                s += 2;
            }
            src += srcPitch + srcPitch;
            dst += dstPitch;
        }
    } else {
        for (ty = 0; ty < height; ty++) {
            ts = src;
            td = dst;
            for (tx = 0; tx < width; tx++) {
                q2 = ts[srcPitch];
                q0 = ts[0];
                q1 = ts[1];
                q3 = ts[srcPitch + 1];
                tr = ((q0 & 0x7c00) >> 7) + ((q1 & 0x7c00) >> 7) + ((q2 & 0x7c00) >> 7) + ((q3 & 0x7c00) >> 7);
                r = (tr + 2) >> 5;
                tg = ((q0 & 0x3e0) >> 2) + ((q1 & 0x3e0) >> 2) + ((q2 & 0x3e0) >> 2) + ((q3 & 0x3e0) >> 2);
                tb = (q0 & 0x1f) + (q1 & 0x1f) + (q2 & 0x1f) + (q3 & 0x1f);
                *td++ = (r << 10) | ((tg + 2) & ~0x1f) | (((tb << 3) + 2) >> 5);
                ts += 2;
            }
            src += srcPitch + srcPitch;
            dst += dstPitch;
        }
    }
    return 1;
}

#define SPREAD565(x)            ((((x) & 0x7e0) << 15) | ((x) & 0xf81f))

static inline s32 Pixtrans_Spread565(u32 x)
{
    return ((x & 0x7e0) << 15) | (x & 0xf81f);
}

/* 0x00148880 (1032 B) 565 halved, as 555 */
int Pixtrans_Halve565(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, u32 flags, u32 key)
{
    const u16 *s;
    u16 *d;
    u16 p0, p1, p2, p3;
    s32 r, g, b, y, n, x;
    s32 ty, tx;
    const u16 *ts;
    u16 *td;
    s32 tr, tg, tb;
    s32 j, cnt;
    s32 q0, q1, q2, q3, v;
    u16 *row;

    if (flags & 1) {
        row = dst;
        for (j = 0; j < height; j++) {
            dst = row;
            cnt = height;
            while (cnt-- != 0) {
                q0 = src[0];
                q1 = src[1];
                q2 = src[srcPitch];
                q3 = src[srcPitch + 1];
                v = Pixtrans_Spread565(q0);
                v += Pixtrans_Spread565(q1);
                v += Pixtrans_Spread565(q2);
                v += Pixtrans_Spread565(q3);
                v >>= 2;
                *dst++ = ((v & 0x03f00000) >> 15) | (v & 0xf81f);
            }
            src += srcPitch + srcPitch;
            row += dstPitch;
        }
    } else if (flags & 2) {
        for (y = 0; y < height; y++) {
            s = src;
            d = dst;
            for (x = 0; x < width; x++) {
                p1 = s[1];
                p2 = s[srcPitch];
                p0 = s[0];
                p3 = s[srcPitch + 1];
                r = g = b = n = 0;
                if (p0 != (key & 0xffff)) {
                    r += (p0 & 0xf800) >> 8;
                    g += (p0 & 0x7e0) >> 3;
                    n++;
                    b += (p0 & 0x1f) << 3;
                }
                if (p1 != (key & 0xffff)) {
                    r += (p1 & 0xf800) >> 8;
                    g += (p1 & 0x7e0) >> 3;
                    n++;
                    b += (p1 & 0x1f) << 3;
                }
                if (p2 != (key & 0xffff)) {
                    r += (p2 & 0xf800) >> 8;
                    g += (p2 & 0x7e0) >> 3;
                    n++;
                    b += (p2 & 0x1f) << 3;
                }
                if (p3 != (key & 0xffff)) {
                    r += (p3 & 0xf800) >> 8;
                    g += (p3 & 0x7e0) >> 3;
                    n++;
                    b += (p3 & 0x1f) << 3;
                }
                if (n > 0) {
                    r = (r + n * 4) / n;
                    g = (g + n * 2) / n;
                    b = (b + n * 4) / n;
                    *d++ = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
                } else {
                    *d++ = key;
                }
                s += 2;
            }
            src += srcPitch + srcPitch;
            dst += dstPitch;
        }
    } else {
        for (ty = 0; ty < height; ty++) {
            ts = src;
            td = dst;
            for (tx = 0; tx < width; tx++) {
                q2 = ts[srcPitch];
                q0 = ts[0];
                q1 = ts[1];
                q3 = ts[srcPitch + 1];
                tr = ((q0 & 0xf800) >> 8) + ((q1 & 0xf800) >> 8) + ((q2 & 0xf800) >> 8) + ((q3 & 0xf800) >> 8);
                r = (tr + 8) >> 5;
                tg = ((q0 & 0x7e0) >> 3) + ((q1 & 0x7e0) >> 3) + ((q2 & 0x7e0) >> 3) + ((q3 & 0x7e0) >> 3);
                tb = (q0 & 0x1f) + (q1 & 0x1f) + (q2 & 0x1f) + (q3 & 0x1f);
                *td++ = (r << 11) | (((tg + 4) >> 4) << 5) | (((tb << 3) + 8) >> 5);
                ts += 2;
            }
            src += srcPitch + srcPitch;
            dst += dstPitch;
        }
    }
    return 1;
}

/* 0x00148c90 (1140 B) 8-bit (palette) halved through the mapper's
 * palette and inverse table; the palette's first magenta entry is the
 * colour key (kept where fewer than two of the four are other colours) */
int Pixtrans_Halve8(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, ColorMapper *mapper)
{
    const u8 *srcRow = src;
    u8 *dstRow = dst;
    s32 x;
    const u8 *s;
    u8 *d;
    const u8 *inverse, *pal;
    const u8 *c0, *c1, *c2, *c3;
    u32 px[4];
    s32 i, r, g, b, n, key;
    s32 ty;
    const u8 *ts;
    u8 *td;
    s32 tx;
    s32 tr, tg, tb;

    key = -1;
    if (mapper == NULL || (inverse = ColorMapper_Inverse(mapper)) == NULL ||
        (pal = ColorMapper_Palette(mapper)) == NULL)
        return 0;
    {
        for (i = 0; i < 256; i++) {
            if (pal[i * 3] == 0xff && pal[i * 3 + 1] == 0 && pal[i * 3 + 2] == 0xff) {
                key = i;
                break;
            }
        }
        if (key != -1) {
            for (i = 0; i < height; i++) {
                s = srcRow;
                d = dstRow;
                for (x = 0; x < width; x++) {
                    px[0] = s[0];
                    px[1] = s[1];
                    px[2] = s[srcPitch];
                    px[3] = s[srcPitch + 1];
                    u8 r0 = pal[px[0] * 3], g0 = pal[px[0] * 3 + 1], b0 = pal[px[0] * 3 + 2];
                    u8 r1 = pal[px[1] * 3], g1 = pal[px[1] * 3 + 1], b1 = pal[px[1] * 3 + 2];
                    u8 r2 = pal[px[2] * 3], g2 = pal[px[2] * 3 + 1], b2 = pal[px[2] * 3 + 2];
                    u8 r3 = pal[px[3] * 3], g3 = pal[px[3] * 3 + 1], b3 = pal[px[3] * 3 + 2];

                    r = g = b = n = 0;
                    if (px[0] != key) {
                        n++;
                        r += r0;
                        g += g0;
                        b += b0;
                    }
                    if ((u8)px[1] != key) {
                        n++;
                        r += r1;
                        g += g1;
                        b += b1;
                    }
                    if (key != (u8)px[2]) {
                        n++;
                        r += r2;
                        g += g2;
                        b += b2;
                    }
                    if (key != (u8)px[3]) {
                        n++;
                        r += r3;
                        g += g3;
                        b += b3;
                    }
                    if (!(n < 2)) {
                        r = (r + n * 4) / n;
                        g = (g + n * 4) / n;
                        b = (b + n * 4) / n;
                        *d++ = inverse[((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3)];
                    } else {
                        *d++ = key;
                    }
                    s += 2;
                }
                srcRow += srcPitch + srcPitch;
                dstRow += dstPitch;
            }
        } else {
            for (ty = 0; ty < height; ty++) {
                ts = srcRow;
                td = dstRow;
                for (tx = 0; tx < width; tx++) {
                    c0 = pal + ts[0] * 3;
                    c1 = pal + ts[1] * 3;
                    c2 = pal + ts[srcPitch] * 3;
                    c3 = pal + ts[srcPitch + 1] * 3;
                    tr = c0[0] + c1[0] + c2[0] + c3[0];
                    tg = c0[1] + c1[1] + c2[1] + c3[1];
                    tb = c0[2] + c1[2] + c2[2] + c3[2];
                    *td++ = inverse[(((tr + 16) >> 5) << 10) | ((tg + 16) & ~0x1f) | ((tb + 16) >> 5)];
                    ts += 2;
                }
                srcRow += srcPitch + srcPitch;
                dstRow += dstPitch;
            }
        }
    }
    return 1;
}

/* 0x00149110 (256 B) 8-bit shrunk by the whole factor srcPitch / width,
 * point sampled */
int Pixtrans_Shrink8(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                     s32 srcPitch)
{
    s32 y;
    s32 x;
    const u8 *s;
    u8 *d;
    s32 step;

    step = srcPitch / width;
    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d++ = *s;
            s += step;
        }
        src += srcPitch * step;
        dst += dstPitch;
    }
    return 1;
}

static s32 *s_ditherRows[2] = { NULL, NULL };   /* 0x00404850: this row's and the next's errors */
static s32  s_ditherWidth;                      /* 0x004865f8: their capacity in pixels */

/* a 16.16 channel to 5 bits (rounded, kept as 16.16), clamped */
static inline void Pixtrans_Quantize5(s32 &q, s32 v)
{
    if (v < 0)
        q = 0;
    else if (v >= 0x1000000)
        q = 0xffffff;
    else {
        q = (v / 0x80000) << 19;
        if (v - q > 0x40000)
            q += 0x80000;
    }
}

#define Pixtrans_ExpandRow(src, layout, dst, n) \
    do { \
    if ((layout) == 555) \
        Pixtrans_Expand555((const u16 *)(src), (dst), (n)); \
    else if ((layout) == 565) \
        Pixtrans_Expand565((const u16 *)(src), (dst), (n)); \
    else \
        Pixtrans_Expand888((const u8 *)(src), (dst), (n)); \
    } while (0)

/* the dither's clamps and |e| (as its source wrote them) */
#define DITH_MIN(a, b)          ((a) >= (b) + 1 ? (b) : (a))
#define DITH_MAX(a, b)          ((a) < (b) ? (b) : (a))
#define DITH_ABS(a)             __abs(a)

/* 0x00149210 (2196 B) a 555, 565 or 888 image (layout) dithered
 * (Floyd-Steinberg, 5 bits a channel) into any of 888, 565, 555 and,
 * through the mapper (palette and inverse table), 8-bit; a pixel the
 * mapper's colour matches exactly takes that colour */
int Pixtrans_Dither(const u8 *src, s32 layout, s32 width, s32 height, s32 srcPitch,
                    s32 dstPitch, u8 *dst888, u16 *dst565, u16 *dst555, u8 *dst8,
                    ColorMapper *mapper)
{
    const u8 *inverse, *pal, *c;          /* (no initialisers in the original: without a mapper
                                             idx below is stored uninitialised, as there) */
    s32 x;
    s32 *next;
    u8 *d888;
    u16 *d565, *d555;
    u8 *d8;
    s32 rowBytes, y, er, eg, eb, r, g, b, bits;
    s32 idx;                            /* (the mapper's entry; not set without one) */
    s32 *cur;

    bits = Tex_LayoutBits(layout);
    if (mapper != NULL) {
        inverse = ColorMapper_Inverse(mapper);
        pal = ColorMapper_Palette(mapper);
    }
    if (s_ditherWidth < width) {
        if (s_ditherRows[0] != NULL)
            Mem_Free(s_ditherRows[0], __FILE__, 0x44d);
        s_ditherWidth = 0;
        if ((s_ditherRows[0] = (s32 *)Mem_AllocTemp(width * 2 * (3 * sizeof(s32)), __FILE__, 0x450)) == NULL)
            return 0;
        s_ditherWidth = width;
        s_ditherRows[1] = s_ditherRows[0] + width * 3;
    }
    Pixtrans_ExpandRow(src, layout, s_ditherRows[0], width);
    for (y = 0; y < height; y++) {
        cur = s_ditherRows[y % 2];
        next = s_ditherRows[1 - y % 2];
        rowBytes = (srcPitch * bits) >> 3;
        d888 = dst888 + y * dstPitch * 3;
        d565 = dst565 + y * dstPitch;
        d555 = dst555 + y * dstPitch;
        d8 = dst8 + y * dstPitch;
        {
            const u8 *nextSrc = src + rowBytes;

            if (y != height - 1)
                Pixtrans_ExpandRow(nextSrc, layout, next, width);
        }
        for (x = 0; x < width; x++) {
            Pixtrans_Quantize5(r, cur[0]);
            Pixtrans_Quantize5(g, cur[1]);
            Pixtrans_Quantize5(b, cur[2]);
            if (mapper != NULL) {
                idx = inverse[(u16)(((DITH_MIN(r, 0xffffff) >> 19) << 10) |
                              ((DITH_MIN(g, 0xffffff) >> 19) << 5) |
                              (DITH_MIN(b, 0xffffff) >> 19))];
                c = pal + idx * 3;
                {
                    s32 pr = c[0] << 16;
                    s32 pg = c[1] << 16;
                    s32 pb = c[2] << 16;

                    eg = cur[1] - pg;
                    eb = cur[2] - pb;
                    if (DITH_ABS(cur[0] - pr) <= 0 && DITH_ABS(eg) <= 0 && DITH_ABS(eb) <= 0) {
                        r = pr;
                        g = pg;
                        b = pb;
                    }
                }
            }
            er = cur[0] - r;
            eg = cur[1] - g;
            eb = cur[2] - b;
            cur[0] = DITH_MIN(r, 0xffffff);
            cur[1] = DITH_MIN(g, 0xffffff);
            cur[2] = DITH_MIN(b, 0xffffff);
            cur[0] = DITH_MAX(cur[0], 0);
            cur[1] = DITH_MAX(cur[1], 0);
            cur[2] = DITH_MAX(cur[2], 0);
            if (dst888 != NULL) {
                d888[0] = cur[0] >> 16;
                d888[1] = cur[1] >> 16;
                d888[2] = cur[2] >> 16;
                d888 += 3;
            }
            if (dst565 != NULL)
                *d565++ = ((cur[0] >> 19) << 11) | ((cur[1] >> 18) << 5) | (cur[2] >> 19);
            if (dst555 != NULL)
                *d555++ = ((cur[0] >> 19) << 10) | ((cur[1] >> 19) << 5) | (cur[2] >> 19);
            if (dst8 != NULL)
                *d8++ = idx;
            if (x < width - 1) {
                cur[3] += er * 7 / 16;
                next[3] += er - (er * 7 / 16 + er * 3 / 16 + er * 5 / 16);
                cur[4] += eg * 7 / 16;
                next[4] += eg - (eg * 7 / 16 + eg * 3 / 16 + eg * 5 / 16);
                cur[5] += eb * 7 / 16;
                next[5] += eb - (eb * 7 / 16 + eb * 3 / 16 + eb * 5 / 16);
            }
            next[0] += er * 5 / 16;
            next[1] += eg * 5 / 16;
            next[2] += eb * 5 / 16;
            if (x > 0) {
                next[-3] += er * 3 / 16;
                next[-2] += eg * 3 / 16;
                next[-1] += eb * 3 / 16;
            }
            cur += 3;
            next += 3;
        }
        src += rowBytes;
    }
    return 1;
}

/* 0x00149ab0 (592 B) 565 to 888 */
int Pixtrans_565To888(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch)
{
    const u16 *s;
    u8 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            d[0] = (*s & 0xf800) >> 8;
            d[1] = (*s & 0x7e0) >> 3;
            d[2] = (*s & 0x1f) << 3;
            s++;
            d += 3;
        }
        src += srcPitch;
        dst += dstPitch * 3;
    }
    return 1;
}

/* The same-layout copies: the rows as they are, or halved levels times
 * (the source then 2^levels times the size; the halvings before the last
 * one go through a temporary image). */

/* 0x00149d00 (452 B) */
int Pixtrans_888To888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, s32 levels)
{
    s32 w, h;
    u8 *tmp;
    s32 y, i;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch * 3, src + y * srcPitch * 3, width * 3);
    } else {
        if (levels == 1) {
            Pixtrans_Halve888(dst, src, width, height, dstPitch, srcPitch);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u8 *)Mem_AllocTemp(w * h * 3, __FILE__, 0x555);
            Pixtrans_Halve888(tmp, src, w, h, w, srcPitch);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve888(tmp, tmp, w, h, w, w * 2);
            }
            Pixtrans_Halve888(dst, tmp, width, height, dstPitch, w);
            Mem_Free(tmp, __FILE__, 0x56a);
        }
    }
    return 1;
}

/* 0x00149ed0 (484 B) */
int Pixtrans_8888To8888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch, s32 levels)
{
    u8 *tmp;
    s32 y, w, h, i;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch * 4, src + y * srcPitch * 4, width * 4);
    } else {
        if (levels == 1) {
            Pixtrans_Halve8888(dst, src, width, height, dstPitch, srcPitch);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u8 *)Mem_AllocTemp(w * h * 4, __FILE__, 0x592);
            if (tmp == NULL)
                goto fail;
            Pixtrans_Halve8888(tmp, src, w, h, w, srcPitch);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve8888(tmp, tmp, w, h, w, w * 2);
            }
            Pixtrans_Halve8888(dst, tmp, width, height, dstPitch, w);
            Mem_Free(tmp, __FILE__, 0x5a8);
        }
    }
    return 1;

fail:
    if (tmp != NULL)
        Mem_Free(tmp, __FILE__, 0x5ad);
    return 0;
}

/* 0x0014a0c0 (208 B) 888 to 8888, the key colour (0xRRGGBB) transparent */
void Pixtrans_Keyed888To8888(u8 *dst, const u8 *src, s32 width, s32 height,
                             s32 dstPitch, s32 srcPitch, u32 key)
{
    u32 r = (key & 0xff0000) >> 16;
    u32 g = (key & 0xff00) >> 8;
    u32 b = key & 0xff;
    const u8 *s;
    s32 y;
    u8 *d;
    s32 x;

    for (y = 0; y < height; y++) {
        s = src + y * srcPitch * 3;
        d = dst + y * dstPitch * 4;
        for (x = 0; x < width; x++) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            if (s[0] == r && s[1] == g && s[2] == b)
                d[3] = 0;
            else
                d[3] = 0xff;
            s += 3;
            d += 4;
        }
    }
}

/* 0x0014a190 (584 B) 888 to 8888 (keyed), halved levels times: the whole
 * source made 8888 first */
int Pixtrans_888To8888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, s32 levels, u32 key)
{
    s32 i, w, h;
    u8 *full, *tmp;

    if (levels == 0) {
        Pixtrans_Keyed888To8888(dst, src, width, height, dstPitch, srcPitch, key);
    } else {
        w = width << levels;
        h = height << levels;
        full = (u8 *)Mem_AllocTemp(w * h * 4, __FILE__, 0x5f0);
        if (full == NULL)
            return 0;
        Pixtrans_Keyed888To8888(full, src, w, h, srcPitch, srcPitch, key);
        if (levels == 1) {
            Pixtrans_Halve8888(dst, full, width, height, dstPitch, srcPitch);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u8 *)Mem_AllocTemp(w * h * 4, __FILE__, 0x605);
            if (tmp == NULL)
                goto fail;
            Pixtrans_Halve8888(tmp, full, w, h, w, srcPitch);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve8888(tmp, tmp, w, h, w, w * 2);
            }
            Pixtrans_Halve8888(dst, tmp, width, height, dstPitch, w);
            Mem_Free(tmp, __FILE__, 0x61b);
        }
        Mem_Free(full, __FILE__, 0x61d);
    }
    return 1;

fail:
    if (tmp != NULL)
        Mem_Free(tmp, __FILE__, 0x621);
    if (full != NULL)
        Mem_Free(full, __FILE__, 0x622);
    return 0;
}

/* 0x0014a3e0 (448 B) */
int Pixtrans_4444To4444(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch, s32 levels)
{
    s32 w;
    s32 h;
    u16 *tmp;
    s32 y;
    s32 i;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch, src + y * srcPitch, width * 2);
    } else {
        if (levels == 1) {
            Pixtrans_Halve4444(dst, src, width, height, dstPitch, srcPitch, 0);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u16 *)Mem_AllocTemp(w * h * 2, __FILE__, 0x648);
            Pixtrans_Halve4444(tmp, src, w, h, w, srcPitch, 0);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve4444(tmp, tmp, w, h, w, w * 2, 0);
            }
            Pixtrans_Halve4444(dst, tmp, width, height, dstPitch, w, 0);
            Mem_Free(tmp, __FILE__, 0x65d);
        }
    }
    return 1;
}

/* 0x0014a5a0 (436 B) */
int Pixtrans_1555To1555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch, s32 levels)
{
    s32 w;
    s32 h;
    u16 *tmp;
    s32 y;
    s32 i;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch, src + y * srcPitch, width * 2);
    } else {
        if (levels == 1) {
            Pixtrans_Halve1555(dst, src, width, height, dstPitch, srcPitch);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u16 *)Mem_AllocTemp(w * h * 2, __FILE__, 0x684);
            Pixtrans_Halve1555(tmp, src, w, h, w, srcPitch);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve1555(tmp, tmp, w, h, w, w * 2);
            }
            Pixtrans_Halve1555(dst, tmp, width, height, dstPitch, w);
            Mem_Free(tmp, __FILE__, 0x699);
        }
    }
    return 1;
}

/* 0x0014a760 (484 B) the halvings with flags (key magenta) */
int Pixtrans_565To565(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, s32 levels, u32 flags)
{
    s32 y;
    s32 w;
    s32 h;
    u16 *tmp;
    s32 i;
    u16 key;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch, src + y * srcPitch, width * 2);
    } else if (levels == 1) {
        Pixtrans_Halve565(dst, src, width, height, dstPitch, srcPitch, flags, 0xf81f);
    } else {
        w = width << (levels - 1);
        h = height << (levels - 1);
        tmp = (u16 *)Mem_AllocTemp(w * h * 2, __FILE__, 0x6c1);
        Pixtrans_Halve565(tmp, src, w, h, w, srcPitch, flags, key = 0xf81f);
        for (i = 2; i < levels; i++) {
            w /= 2;
            h /= 2;
            Pixtrans_Halve565(tmp, tmp, w, h, w, w * 2, flags, 0xf81f);
        }
        Pixtrans_Halve565(dst, tmp, width, height, dstPitch, w, flags, 0xf81f);
        Mem_Free(tmp, __FILE__, 0x6d6);
    }
    return 1;
}

/* 0x0014a950 (476 B) the halvings with flags (key magenta) */
int Pixtrans_555To555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, s32 levels, u32 flags)
{
    s32 w;
    s32 h;
    u16 *tmp;
    s32 y;
    s32 i;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch, src + y * srcPitch, width * 2);
    } else {
        if (levels == 1) {
            Pixtrans_Halve555(dst, src, width, height, dstPitch, srcPitch, flags, 0x7c1f);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u16 *)Mem_AllocTemp(w * h * 2, __FILE__, 0x6fe);
            Pixtrans_Halve555(tmp, src, w, h, w, srcPitch, flags, 0x7c1f);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve555(tmp, tmp, w, h, w, w * 2, flags, 0x7c1f);
            }
            Pixtrans_Halve555(dst, tmp, width, height, dstPitch, w, flags, 0x7c1f);
            Mem_Free(tmp, __FILE__, 0x713);
        }
    }
    return 1;
}

/* 0x0014ab30 (456 B) the halvings through the mapper */
int Pixtrans_8To8(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                  s32 srcPitch, s32 levels, ColorMapper *mapper)
{
    s32 w;
    s32 h;
    u8 *tmp;
    s32 y;
    s32 i;

    if (levels == 0) {
        for (y = 0; y < height; y++)
            memcpy(dst + y * dstPitch, src + y * srcPitch, width);
    } else {
        if (levels == 1) {
            Pixtrans_Halve8(dst, src, width, height, dstPitch, srcPitch, mapper);
        } else {
            w = width << (levels - 1);
            h = height << (levels - 1);
            tmp = (u8 *)Mem_AllocTemp(w * h, __FILE__, 0x73c);
            Pixtrans_Halve8(tmp, src, w, h, w, srcPitch, mapper);
            for (i = 2; i < levels; i++) {
                w /= 2;
                h /= 2;
                Pixtrans_Halve8(tmp, tmp, w, h, w, w * 2, mapper);
            }
            Pixtrans_Halve8(dst, tmp, width, height, dstPitch, w, mapper);
            Mem_Free(tmp, __FILE__, 0x754);
        }
    }
    return 1;
}

/* 0x0014ad00 (224 B) 565 to 8888; the key colour (0xRRGGBB, as 565)
 * becomes opaque magenta (as the original) */
int Pixtrans_565To8888(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 key)
{
    const u16 *s;
    u8 *d;
    s32 x, y;
    u16 k = ((key & 0xf80000) >> 8) | ((key & 0xfc00) >> 5) | ((key & 0xf8) >> 3);

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if (*s == k) {
                d[0] = 0xff;
                d[1] = 0;
                d[2] = 0xff;
                d[3] = 0xff;
            } else {
                d[0] = (*s & 0xf800) >> 8;
                d[1] = (*s & 0x7e0) >> 3;
                d[2] = (*s & 0x1f) << 3;
                d[3] = 0xff;
            }
            d += 4;
            s++;
        }
        src += srcPitch;
        dst += dstPitch * 4;
    }
    return 1;
}

/* 0x0014ade0 (184 B) 1555 to 8888 */
int Pixtrans_1555To8888(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch)
{
    const u16 *s;
    u8 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            d[0] = (*s & 0x7c00) >> 7;
            d[1] = (*s & 0x3e0) >> 2;
            d[2] = (*s & 0x1f) << 3;
            if (*s & 0x8000)
                d[3] = 0xff;
            else
                d[3] = 0;
            d += 4;
            s++;
        }
        src += srcPitch;
        dst += dstPitch * 4;
    }
    return 1;
}

/* 0x0014aea0 (696 B) 4444 (ARGB) to 8888 */
int Pixtrans_4444To8888(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch)
{
    const u16 *s;
    u8 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            d[3] = (*s & 0xf000) >> 8;
            d[0] = (*s & 0xf00) >> 4;
            d[1] = *s & 0xf0;
            d[2] = (*s & 0xf) << 4;
            s++;
            d += 4;
        }
        src += srcPitch;
        dst += dstPitch * 4;
    }
    return 1;
}

/* 0x0014b160 (624 B) 888 to 565, dithered on request */
int Pixtrans_888To565(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, s32 dither)
{
    s32 y, x;
    const u8 *s;
    u16 *d;

    if (dither) {
        Pixtrans_Dither(src, 888, width, height, srcPitch, dstPitch, NULL, dst, NULL,
                        NULL, NULL);
    } else {
        for (y = 0; y < height; y++) {
            s = src;
            d = dst;
            for (x = 0; x < width; x++) {
                *d++ = ((s[0] >> 3) << 11) | ((s[1] >> 2) << 5) | (s[2] >> 3);
                s += 3;
            }
            src += srcPitch * 3;
            dst += dstPitch;
        }
    }
    return 1;
}

/* 0x0014b3d0 (624 B) 888 to 555, dithered on request */
int Pixtrans_888To555(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch, s32 dither)
{
    const u8 *s;
    u16 *d;
    s32 y, x;

    if (dither) {
        Pixtrans_Dither(src, 888, width, height, srcPitch, dstPitch, NULL, NULL, dst,
                        NULL, NULL);
    } else {
        for (y = 0; y < height; y++) {
            s = src;
            d = dst;
            for (x = 0; x < width; x++) {
                *d++ = ((s[0] >> 3) << 10) | ((s[1] >> 3) << 5) | (s[2] >> 3);
                s += 3;
            }
            src += srcPitch * 3;
            dst += dstPitch;
        }
    }
    return 1;
}

/* 0x0014b640 (816 B) 888 to 8-bit through the mapper, dithered on
 * request (with a mapper) */
int Pixtrans_888To8(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, s32 dither, ColorMapper *mapper)
{
    const u8 *s, *inverse;
    u8 *d;
    s32 y, x;

    if (dither && mapper != NULL) {
        Pixtrans_Dither(src, 888, width, height, srcPitch, dstPitch, NULL, NULL, NULL,
                        dst, mapper);
    } else {
        const u8 *srow = src;
        u8 *drow = dst;

        inverse = ColorMapper_Inverse(mapper);
        for (y = 0; y < height; y++) {
            s = srow;
            d = drow;
            for (x = 0; x < width; x++) {
                *d++ = inverse[(u16)(((s[0] >> 3) << 10) | ((s[1] >> 3) << 5) | (s[2] >> 3))];
                s += 3;
            }
            srow += srcPitch * 3;
            drow += dstPitch;
        }
    }
    return 1;
}

/* 0x0014b970 (448 B) 565 to 8-bit through the mapper's 565 table,
 * dithered on request (with a mapper) */
int Pixtrans_565To8(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, s32 dither, ColorMapper *mapper)
{
    const u16 *s;
    const u8 *inverse;
    u8 *d;
    s32 y, x;

    if (dither && mapper != NULL) {
        Pixtrans_Dither((const u8 *)src, 565, width, height, srcPitch, dstPitch, NULL,
                        NULL, NULL, dst, mapper);
    } else {
        const u16 *srow = src;
        u8 *drow = dst;

        inverse = ColorMapper_Inverse565(mapper);
        for (y = 0; y < height; y++) {
            s = srow;
            d = drow;
            for (x = 0; x < width; x++)
                *d++ = inverse[*s++];
            srow += srcPitch;
            drow += dstPitch;
        }
    }
    return 1;
}

/* 0x0014bb30 (280 B) contiguous 16-bit rows through a table */
void Pixtrans_Lookup16(const u16 *src, u8 *dst, s32 dstPitch, s32 width, s32 height,
                       const u8 *table)
{
    u8 *row = dst;
    s32 y, x;

    for (y = 0; y < height; y++) {
        dst = row;
        for (x = 0; x < width; x++)
            *dst++ = table[*src++];
        row += dstPitch;
    }
}

/* 0x0014bc50 (536 B) 555 to 8-bit through the mapper's inverse table,
 * dithered on request (with a mapper) */
int Pixtrans_555To8(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, s32 dither, ColorMapper *mapper)
{
    const u16 *s;
    const u8 *inverse;
    u8 *d;
    s32 y, x;

    if (dither && mapper != NULL) {
        Pixtrans_Dither((const u8 *)src, 555, width, height, srcPitch, dstPitch, NULL,
                        NULL, NULL, dst, mapper);
    } else {
        if (srcPitch == width && srcPitch % 8 == 0) {
            Pixtrans_Lookup16(src, dst, dstPitch, width, height, ColorMapper_Inverse(mapper));
        } else {
            inverse = ColorMapper_Inverse(mapper);
            for (y = 0; y < height; y++) {
                s = src;
                d = dst;
                for (x = 0; x < width; x++)
                    *d++ = inverse[*s++];
                src += srcPitch;
                dst += dstPitch;
            }
        }
    }
    return 1;
}

/* 0x0014be70 (224 B) 555 to 8888; the key colour (0xRRGGBB, as 555)
 * becomes opaque magenta (as the original) */
int Pixtrans_555To8888(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 key)
{
    const u16 *s;
    u8 *d;
    s32 x, y;
    u16 k = ((key & 0xf80000) >> 9) | ((key & 0xf800) >> 6) | ((key & 0xf8) >> 3);

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if (*s == k) {
                d[0] = 0xff;
                d[1] = 0;
                d[2] = 0xff;
                d[3] = 0xff;
            } else {
                d[0] = (*s & 0x7c00) >> 7;
                d[1] = (*s & 0x3e0) >> 2;
                d[2] = (*s & 0x1f) << 3;
                d[3] = 0xff;
            }
            d += 4;
            s++;
        }
        src += srcPitch;
        dst += dstPitch * 4;
    }
    return 1;
}

/* 0x0014bf50 (192 B) 555 to 888, the 555 magenta exactly magenta */
int Pixtrans_555To888(u8 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch)
{
    const u16 *s;
    u8 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if (*s == 0x7c1f) {
                d[0] = 0xff;
                d[1] = 0;
                d[2] = 0xff;
            } else {
                d[0] = (*s & 0x7c00) >> 7;
                d[1] = (*s & 0x3e0) >> 2;
                d[2] = (*s & 0x1f) << 3;
            }
            d += 3;
            s++;
        }
        src += srcPitch;
        dst += dstPitch * 3;
    }
    return 1;
}

/* 0x0014c010 (368 B) 555 to 565 */
int Pixtrans_555To565(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch)
{
    const u16 *s;
    u16 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d++ = (*s & 0x1f) | ((*s >> 5) << 6);
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014c180 (368 B) 565 to 555 */
int Pixtrans_565To555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                      s32 srcPitch)
{
    const u16 *s;
    u16 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d++ = (*s & 0x1f) | ((*s >> 6) << 5);
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014c2f0 (800 B) 8-bit to 888 through the mapper's palette */
int Pixtrans_8To888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, ColorMapper *mapper)
{
    const u8 *s;
    u8 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            d[0] = mapper->palette[*s][0];
            d[1] = mapper->palette[*s][1];
            d[2] = mapper->palette[*s][2];
            s++;
            d += 3;
        }
        src += srcPitch;
        dst += dstPitch * 3;
    }
    return 1;
}

/* 0x0014c610 (328 B) 8-bit to 565 through the mapper's palette */
int Pixtrans_8To565(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, ColorMapper *mapper)
{
    const u8 *s;
    u16 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++)
            *d++ = mapper->palette565[*s++];
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014c760 (328 B) 8-bit to 555 through the mapper's palette */
int Pixtrans_8To555(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, ColorMapper *mapper)
{
    const u8 *s;
    u16 *d;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++)
            *d++ = mapper->palette555[*s++];
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

static inline int Pixtrans_8888To4444_In(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch, s32 srcPitch)
{
    u16 *d;
    const u8 *s;
    s32 x, y;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d++ = ((s[3] >> 4) << 12) | ((s[2] >> 4) | (((s[0] >> 4) << 8) | (s[1] & ~0xf)));
            s += 4;
        }
        src += srcPitch * 4;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014c8b0 (680 B) 8888 to 4444 (ARGB) */
int Pixtrans_8888To4444(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch, s32 srcPitch)
{
    return Pixtrans_8888To4444_In(dst, src, width, height, dstPitch, srcPitch);
}

/* 0x0014cb60 (168 B) 8888 to 1555: opaque from alphaRef up */
int Pixtrans_8888To1555(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch, s32 alphaRef)
{
    s32 y, x;
    const u8 *s;
    u16 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d = ((s[0] >> 3) << 10) | ((s[1] >> 3) << 5) | (s[2] >> 3);
            if (!(s[3] < alphaRef))
                *d |= 0x8000;
            d++;
            s += 4;
        }
        src += srcPitch * 4;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014cc10 (376 B) 8888 to 888 */
int Pixtrans_8888To888(u8 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch)
{
    s32 y, x;
    const u8 *s;
    u8 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            d[0] = s[0];
            d[1] = s[1];
            d[2] = s[2];
            s += 4;
            d += 3;
        }
        src += srcPitch * 4;
        dst += dstPitch * 3;
    }
    return 1;
}

/* 0x0014cd90 (248 B) 888 to 1555: magenta becomes the (transparent) key
 * colour (0xRRGGBB, as 555), the rest opaque */
int Pixtrans_888To1555(u16 *dst, const u8 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, s32 key)
{
    s32 y;
    u16 k = ((key & 0xf80000) >> 9) | ((key & 0xf800) >> 6) | ((key & 0xf8) >> 3);
    s32 x;
    const u8 *s;
    u16 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if (s[0] == 0xff && s[1] == 0 && s[2] == 0xff) {
                *d = k;
            } else {
                *d = ((s[0] >> 3) << 10) | ((s[1] >> 3) << 5) | (s[2] >> 3);
                *d |= 0x8000;
            }
            d++;
            s += 3;
        }
        src += srcPitch * 3;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014ce90 (208 B) 4444 to 555: under alphaRef the key colour
 * (0xRRGGBB, as 555) */
int Pixtrans_4444To555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, s32 alphaRef, u32 key)
{
    s32 x;
    s32 y;
    u16 k;
    const u16 *s;
    u16 *d;

    alphaRef = (alphaRef >> 4) << 12;
    k = ((key & 0xf80000) >> 9) | ((key & 0xf800) >> 6) | ((key & 0xf8) >> 3);
    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if ((s32)(*s & 0xf000) < alphaRef)
                *d++ = k;
            else
                *d++ = ((*s & 0xf00) << 3) | ((*s & 0xf0) << 2) | ((*s & 0xf) << 1);
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014cf60 (176 B) 4444 to 1555: under alphaRef transparent black */
int Pixtrans_4444To1555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                        s32 srcPitch, s32 alphaRef)
{
    s32 y, x;
    const u16 *s;
    u16 *d;

    alphaRef = (alphaRef >> 4) << 12;
    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if ((s32)(*s & 0xf000) < alphaRef)
                *d++ = 0;
            else
                *d++ = ((*s & 0xf00) << 3) | ((*s & 0xf0) << 2) | ((*s & 0xf) << 1) | 0x8000;
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014d010 (208 B) 4444 to 565: under alphaRef the key colour
 * (0xRRGGBB, as 565) */
int Pixtrans_4444To565(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, s32 alphaRef, u32 key)
{
    s32 x;
    s32 y;
    u16 k;
    const u16 *s;
    u16 *d;

    alphaRef = (alphaRef >> 4) << 12;
    k = ((key & 0xf80000) >> 8) | ((key & 0xfc00) >> 5) | ((key & 0xf8) >> 3);
    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if ((s32)(*s & 0xf000) < alphaRef)
                *d++ = k;
            else
                *d++ = ((*s & 0xf00) << 4) | ((*s & 0xf0) << 3) | ((*s & 0xf) << 1);
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014d0e0 (192 B) 555 to 1555: magenta becomes the (transparent) key
 * colour (0xRRGGBB, as 555), the rest opaque */
int Pixtrans_555To1555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 key)
{
    s32 y;
    s32 x;
    u16 k = ((key & 0xf80000) >> 9) | ((key & 0xf800) >> 6) | ((key & 0xf8) >> 3);
    const u16 *s;
    u16 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d = *s;
            if (*s == 0x7c1f)
                *d = k;
            else
                *d |= 0x8000;
            d++;
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014d1a0 (176 B) 1555 to 555: the transparent ones the key colour
 * (0xRRGGBB, as 555); the opaque ones only lose the bit - of the
 * destination's own pixel, the source not copied (as the original: meant
 * in place) */
int Pixtrans_1555To555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 key)
{
    s32 y;
    s32 x;
    u16 k = ((key & 0xf80000) >> 9) | ((key & 0xf800) >> 6) | ((key & 0xf8) >> 3);
    const u16 *s;
    u16 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if (*s & 0x8000)
                *d++ &= 0x7fff;
            else
                *d++ = k;
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014d250 (192 B) 565 to 1555: the key colour (0xRRGGBB, as 565)
 * transparent, the rest opaque */
int Pixtrans_565To1555(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 key)
{
    s32 y;
    s32 x;
    const u16 *s;
    u16 k = ((key & 0xf80000) >> 8) | ((key & 0xfc00) >> 5) | ((key & 0xf8) >> 3);
    u16 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            *d = (*s & 0x1f) | ((*s >> 6) << 5);
            if (*s != k)
                *d |= 0x8000;
            d++;
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014d310 (176 B) 1555 to 565: the transparent ones the key colour
 * (0xRRGGBB, as 565) */
int Pixtrans_1555To565(u16 *dst, const u16 *src, s32 width, s32 height, s32 dstPitch,
                       s32 srcPitch, u32 key)
{
    s32 y;
    s32 x;
    u16 k = ((key & 0xf80000) >> 8) | ((key & 0xfc00) >> 5) | ((key & 0xf8) >> 3);
    const u16 *s;
    u16 *d;

    for (y = 0; y < height; y++) {
        s = src;
        d = dst;
        for (x = 0; x < width; x++) {
            if (*s & 0x8000)
                *d++ = (*s & 0x1f) | ((*s >> 5) << 6);
            else
                *d++ = k;
            s++;
        }
        src += srcPitch;
        dst += dstPitch;
    }
    return 1;
}

/* 0x0014d3c0 (200 B) an image of layout halved levels times (the mip
 * levels): 8-bit through the mapper, 555 and 565 with the halving flags */
int Pixtrans_Reduce(void *dst, const void *src, s32 width, s32 height, s32 dstPitch,
                    s32 srcPitch, s32 levels, s32 layout, ColorMapper *mapper, u32 flags)
{
    switch (layout) {
    case 8888:
        return Pixtrans_8888To8888((u8 *)dst, (const u8 *)src, width, height, dstPitch,
                                   srcPitch, levels);
    case 4444:
        return Pixtrans_4444To4444((u16 *)dst, (const u16 *)src, width, height, dstPitch,
                                   srcPitch, levels);
    case 1555:
        return Pixtrans_1555To1555((u16 *)dst, (const u16 *)src, width, height, dstPitch,
                                   srcPitch, levels);
    case 888:
        return Pixtrans_888To888((u8 *)dst, (const u8 *)src, width, height, dstPitch,
                                 srcPitch, levels);
    case 565:
        return Pixtrans_565To565((u16 *)dst, (const u16 *)src, width, height, dstPitch,
                                 srcPitch, levels, flags);
    case 555:
        return Pixtrans_555To555((u16 *)dst, (const u16 *)src, width, height, dstPitch,
                                 srcPitch, levels, flags);
    case 8:
        return Pixtrans_8To8((u8 *)dst, (const u8 *)src, width, height, dstPitch,
                             srcPitch, levels, mapper);
    }
    return 0;
}

/* 0x0014d490 (1144 B) an image converted from srcLayout to dstLayout (0
 * for a pair not handled); dither (to 8, 555, 565 and 888 from 888, to 8
 * from 555 and 565) and mapper (to and from 8), alphaRef (from 8888 and
 * 4444) and the key colour 0xRRGGBB as each converter takes them */
int Pixtrans_Convert(void *dst, const void *src, s32 width, s32 height, s32 dstPitch,
                     s32 srcPitch, s32 dstLayout, s32 srcLayout, s32 dither,
                     ColorMapper *mapper, s32 alphaRef, u32 key, s32 unused)
{
    s32 ok = 0;

    switch (srcLayout) {
    case 8888:
        switch (dstLayout) {
        case 8888:
            ok = Pixtrans_8888To8888(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, 0);
            break;
        case 888:
            ok = Pixtrans_8888To888(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch);
            break;
        case 4444:
            ok = Pixtrans_8888To4444(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch);
            break;
        case 1555:
            ok = Pixtrans_8888To1555(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, alphaRef);
            break;
        }
        break;
    case 888:
        switch (dstLayout) {
        case 8888:
            ok = Pixtrans_888To8888(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, 0, key);
            break;
                case 888:
            if (dither)
                ok = Pixtrans_Dither(((const u8 *)src), srcLayout, width, height, srcPitch, dstPitch, ((u8 *)dst),
                                       NULL, NULL, NULL, NULL);
            else
                ok = Pixtrans_888To888(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, 0);
            break;
        case 565:
            ok = Pixtrans_888To565(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, dither);
            break;
        case 555:
            ok = Pixtrans_888To555(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, dither);
            break;
        case 1555:
            ok = Pixtrans_888To1555(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, key);
            break;
        case 8:
            ok = Pixtrans_888To8(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, dither, mapper);
            break;
}
        break;
    case 4444:
        switch (dstLayout) {
        case 8888:
            ok = Pixtrans_4444To8888(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch);
            break;
        case 4444:
            ok = Pixtrans_4444To4444(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, 0);
            break;
        case 1555:
            ok = Pixtrans_4444To1555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, alphaRef);
            break;
        case 565:
            ok = Pixtrans_4444To565(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, alphaRef,
                                      key);
            break;
        case 555:
            ok = Pixtrans_4444To555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, alphaRef,
                                      key);
            break;
        }
        break;
    case 1555:
        switch (dstLayout) {
        case 8888:
            ok = Pixtrans_1555To8888(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch);
            break;
        case 1555:
            ok = Pixtrans_1555To1555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, 0);
            break;
        case 565:
            ok = Pixtrans_1555To565(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, key);
            break;
        case 555:
            ok = Pixtrans_1555To555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, key);
            break;
}
        break;
    case 565:
        switch (dstLayout) {
        case 8888:
            ok = Pixtrans_565To8888(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, key);
            break;
        case 888:
            ok = Pixtrans_565To888(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch);
            break;
        case 565:
            ok = Pixtrans_565To565(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, 0, 2);
            break;
        case 555:
            ok = Pixtrans_565To555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch);
            break;
        case 1555:
            ok = Pixtrans_565To1555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, key);
            break;
        case 8:
            ok = Pixtrans_565To8(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, dither, mapper);
            break;
        }
        break;
    case 555:
        switch (dstLayout) {
        case 8888:
            ok = Pixtrans_555To8888(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, key);
            break;
                case 888:
            ok = Pixtrans_555To888(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch);
            break;
        case 1555:
            ok = Pixtrans_555To1555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, key);
            break;
        case 565:
            ok = Pixtrans_555To565(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch);
            break;
        case 555:
            ok = Pixtrans_555To555(((u16 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, 0, 2);
            break;
        case 8:
            ok = Pixtrans_555To8(((u8 *)dst), ((const u16 *)src), width, height, dstPitch, srcPitch, dither, mapper);
            break;
}
        break;
    case 8:
        switch (dstLayout) {
        case 888:
            ok = Pixtrans_8To888(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, mapper);
            break;
        case 565:
            ok = Pixtrans_8To565(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, mapper);
            break;
        case 555:
            ok = Pixtrans_8To555(((u16 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, mapper);
            break;
        case 8:
            ok = Pixtrans_8To8(((u8 *)dst), ((const u8 *)src), width, height, dstPitch, srcPitch, 0, mapper);
            break;
}
        break;
    }
    return ok;
}

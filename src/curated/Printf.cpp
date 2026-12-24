/* Printf.cpp - curated reconstruction of the assert-less printf TU
 * (0x101e90-0x103aef; our name): the engine's own formatter - a doprnt
 * writing into a buffer (a flush callback for when it is full), the
 * conversions it uses (integers in bases 8/10/16 from 32- or 64-bit
 * values, and the ecvt/fcvt-style float conversions for %e %f %g), and
 * snprintf/vsnprintf on top. Flags - + # space 0, width and precision
 * (or *), sizes h l q and Microsoft's I64; "%pp" prints a pointer (any
 * other character after %p gives "bogus %p"). MemoryPoolManager.cpp ends
 * before it; Memory.cpp follows at 0x103af0.
 *
 * The float conversions are the classic V7/BSD cvt, ecvt, fcvt and gcvt
 * (cvt's 80 B buffer, at most 78 digits), the doubles soft-float.
 *
 * Checked against the disassembly (the readable dump is unreliable here).
 */
#include <stdarg.h>
#include "types.h"

extern "C" u32   strlen(const char *s);                                             /* 0x0036fb98 */
extern "C" int   strncmp(const char *a, const char *b, u32 n);                      /* 0x0036ffa8 */
extern "C" char *strcpy(char *dst, const char *src);                               /* 0x0036fa00 */
extern double modf(double x, double *ip);                                       /* 0x003689a0 */
extern const char _ctype_[];                                                      /* 0x00449500 (index c + 1) */

#define CT_UPPER                0x01
#define CT_LOWER                0x02
#define CT_DIGIT                0x04
#define IS_LOWER(c)             (_ctype_[(s32)(c) + 1] & CT_LOWER)
#define IS_DIGIT(c)             (_ctype_[(s32)(c) + 1] & CT_DIGIT)
#define IS_ALPHA(c)             (_ctype_[(s32)(c) + 1] & (CT_UPPER | CT_LOWER))

/* the output: the buffer being filled and its end */
typedef struct PrintfOut {
    char       *ptr;                /* +0x0 */
    char       *end;                /* +0x4 */
} PrintfOut;

typedef int (*PrintfFlush)(PrintfOut *out);

static const char kNull[] = "(null)";           /* 0x0041d660 (the sign is not put before it) */
static const char kBogus[] = "bogus %p";        /* 0x0041d668 */

/* the sizes */
#define SZ_QUAD                 0       /* q, I64 */
#define SZ_LONG                 1       /* l */
#define SZ_SHORT                2       /* h */
#define SZ_INT                  3

#define NDIG                    80      /* cvt's buffer */

/* 0x00101e90 (800 B) the classic cvt: arg's digits into buf (80 B), the
   decimal point's place in *decpt and its sign in *sign; ndigits digits
   in all (eflag) or after the point, rounded (at most 78) */
char *Printf_Cvt(double arg, s32 ndigits, s32 *decpt, s32 *sign, s32 eflag, char *buf)
{
    s32 r2;
    double fi, fj;
    char *p, *p1;

    if (ndigits >= NDIG - 1)
        ndigits = NDIG - 2;
    r2 = 0;
    *sign = 0;
    p = &buf[0];
    if (arg < 0) {
        *sign = 1;
        arg = -arg;
    }
    arg = modf(arg, &fi);
    p1 = &buf[NDIG];
    if (fi != 0) {
        p1 = &buf[NDIG];
        while (p1 > &buf[0] && fi != 0) {
            fj = modf(fi / 10, &fi);
            *--p1 = (s32)((fj + .03f) * 10) + '0';
            r2++;
        }
        while (p1 < &buf[NDIG])
            *p++ = *p1++;
    } else if (arg > 0) {
        while ((fj = arg * 10) < 1) {
            arg = fj;
            r2--;
        }
    }
    p1 = &buf[ndigits];
    if (eflag == 0)
        p1 += r2;
    *decpt = r2;
    if (p1 < &buf[0]) {
        buf[0] = '\0';
        return buf;
    }
    while (p <= p1 && p < &buf[NDIG]) {
        arg *= 10;
        arg = modf(arg, &fj);
        *p++ = (s32)fj + '0';
    }
    if (p1 >= &buf[NDIG]) {
        buf[NDIG - 1] = '\0';
        return buf;
    }
    p = p1;
    *p1 += 5;
    while (*p1 > '9') {
        *p1 = '0';
        if (p1 > buf) {
            ++*--p1;
        } else {
            *p1 = '1';
            (*decpt)++;
            if (eflag == 0) {
                if (p > buf)
                    *p = '0';
                p++;
            }
        }
    }
    *p = '\0';
    return buf;
}

/* 0x001021b0 (12 B) ndigits digits in all */
char *Printf_Ecvt(double arg, s32 ndigits, s32 *decpt, s32 *sign, char *buf)
{
    return Printf_Cvt(arg, ndigits, decpt, sign, 1, buf);
}

/* 0x001021c0 (12 B) ndigits digits after the point */
char *Printf_Fcvt(double arg, s32 ndigits, s32 *decpt, s32 *sign, char *buf)
{
    return Printf_Cvt(arg, ndigits, decpt, sign, 0, buf);
}

/* 0x001021d0 (880 B) the classic gcvt (%g): ndigit significant digits,
   trailing zeros dropped, e-style for large or small exponents; a final
   point kept with alt */
char *Printf_G(double v, s32 ndigit, char *buf, s32 alt)
{
    char digits[0x58];
    s32 sign, decpt, i;
    char *p1, *p2;

    p1 = Printf_Ecvt(v, ndigit, &decpt, &sign, digits);
    p2 = buf;
    if (sign)
        *p2++ = '-';
    for (i = ndigit - 1; i > 0 && p1[i] == '0'; i--)
        ndigit--;
    if ((decpt >= 0 && decpt - ndigit > 4) || (decpt < 0 && decpt < -3)) {
        decpt--;
        *p2++ = *p1++;
        *p2++ = '.';
        for (i = 1; i < ndigit; i++)
            *p2++ = *p1++;
        *p2++ = 'e';
        if (decpt < 0) {
            decpt = -decpt;
            *p2++ = '-';
        } else {
            *p2++ = '+';
        }
        if (decpt / 100 > 0)
            *p2++ = (char)(decpt / 100) + '0';
        if (decpt / 10 > 0)
            *p2++ = (decpt % 100) / 10 + '0';
        *p2++ = decpt % 10 + '0';
    } else {
        if (decpt <= 0) {
            if (*p1 != '0')
                *p2++ = '.';
            while (decpt < 0) {
                decpt++;
                *p2++ = '0';
            }
        }
        for (i = 1; i <= ndigit; i++) {
            *p2++ = *p1++;
            if (i == decpt)
                *p2++ = '.';
        }
        if (ndigit < decpt) {
            while (ndigit++ < decpt)
                *p2++ = '0';
            *p2++ = '.';
        }
    }
    if (p2[-1] == '.' && alt == 0)
        p2--;
    *p2 = '\0';
    return buf;
}

/* 0x00102540 (172 B) v in decimal (signed unless isUnsigned: *neg set and
   the magnitude taken), back from end */
char *Printf_Dec(s64 v, s32 isUnsigned, s32 *neg, char *end, s32 *len)
{
    char *s = end;
    u64 n, q;

    if (isUnsigned != 0) {
        *neg = 0;
        n = v;
    } else {
        *neg = v < 0;
        if (*neg != 0)
            n = (u64)-(v + 1) + 1;
        else
            n = v;
    }
    do {
        q = n / 10;
        *--s = (n - q * 10) + '0';
        n = q;
    } while (q != 0);
    *len = (s32)(end - s);
    return s;
}

/* 0x001025f0 (272 B) a 64-bit value in decimal: Printf_Dec when it fits
   32 bits, else with unsigned division */
char *Printf_Dec64(u64 v, s32 isUnsigned, s32 *neg, char *end, s32 *len)
{
    char *s = end;
    s64 n, q;

    if ((v < 0x100000000ULL && isUnsigned != 0) || ((s64)v < 0x80000000LL && isUnsigned == 0))
        return Printf_Dec((s64)v, isUnsigned, neg, end, len);
    if (isUnsigned != 0) {
        *neg = 0;
        n = v;
    } else {
        *neg = (s64)v < 0;
        if (*neg != 0)
            n = -v;
        else
            n = v;
    }
    do {
        q = n / 10;
        *--s = (n - q * 10) + '0';
        n = q;
    } while (q != 0);
    *len = (s32)(end - s);
    return s;
}

/* 0x00102700 (720 B) %e/%E/%f: v with prec digits after the point (a
   point anyway with alt), the exponent at least two digits; its sign in
   *neg, the length in *len (digits that are not - letters - copied as
   they are, unsigned) */
char *Printf_EF(s32 c, double v, s32 alt, s32 prec, s32 *neg, char *buf, s32 *len)
{
    char digits[0x50], ebuf[0x12];
    s32 decpt, elen, eneg;
    char *p, *q, *e, d;

    q = buf;
    if ((s8)c == 'f')
        p = Printf_Fcvt(v, prec, &decpt, neg, digits);
    else
        p = Printf_Ecvt(v, prec + 1, &decpt, neg, digits);
    d = *p;
    if (IS_ALPHA(d)) {
        *len = (s32)strlen(strcpy(buf, p));
        *neg = 0;
        return buf;
    }
    if ((s8)c == 'f') {
        if (decpt < 1) {
            *q++ = '0';
            if (!(prec < 1)) {
                *q++ = '.';
                while (decpt++ < 0)
                    *q++ = '0';
            } else {
                if (alt)
                    *q++ = '.';
            }
        } else {
            while (decpt-- > 0)
                *q++ = *p++;
            if (prec > 0 || alt)
                *q++ = '.';
        }
    } else {
        *buf = d;
        p++;
        q++;
        if (prec > 0 || alt)
            *q++ = '.';
    }
    while (*p != '\0')
        *q++ = *p++;
    if ((s8)c != 'f') {
        *q = (char)c;
        decpt--;
        if (decpt != 0) {
            e = Printf_Dec(decpt, 0, &eneg, &ebuf[0x12], &elen);
            q[1] = (eneg != 0) ? '-' : '+';
            q += 2;
            if (elen == 1)
                *q++ = '0';
            while (elen-- != 0)
                *q++ = *e++;
        } else {
            q[1] = '+';
            q[2] = '0';
            q[3] = '0';
            q += 4;
        }
    }
    *len = (s32)(q - buf);
    return buf;
}

/* 0x001029d0 (116 B) v in base 1 << shift ("0123456789abcdef", upper case
   for 'X'), written back from end; its length in *len */
char *Printf_Base(u64 v, s32 shift, s32 c, char *end, s32 *len)
{
    s32 mask = (1 << shift) - 1;
    char *s = end;
    const char *digits = ((s8)c == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";

    do {
        *--s = digits[v & mask];
        v >>= shift;
    } while (v != 0);
    *len = (s32)(end - s);
    return s;
}

/* each function keeps its own copy of the digit strings (the image has the pair twice) */
#pragma dont_reuse_strings on
/* 0x00102a50 (180 B) the same for a 64-bit value (under 2^32: Printf_Base;
   above it shifted arithmetically - a value with bit 63 set never ends,
   as the original) */
char *Printf_Base64(s64 v, s32 shift, s32 c, char *end, s32 *len)
{
    s32 mask = (1 << shift) - 1;
    char *s = end;
    const char *digits = ((s8)c == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";

    if ((u64)v < 0x100000000ULL)
        return Printf_Base((u64)v, shift, c, end, len);
    do {
        *--s = digits[v & mask];
        v >>= shift;
    } while (v != 0);
    *len = (s32)(end - s);
    return s;
}

/* strchr, inlined */
static inline char *Printf_StrChr(char *s, char c)
{
    char ch;
    char *p = s;

    while ((ch = *p) != '\0' && ch != c)
        p++;
    return (ch == c) ? p : (char *)0;
}

/* 0x00102b10 (3760 B) fmt written through out (flush called when it is
   full; nonzero there: -1 returned): the characters written, or -1 */
s32 Printf_Do(PrintfFlush flush, PrintfOut *out, const char *fmt, va_list ap)
{
    char *p, *end;
    char fbuf[0x200];                   /* the float conversions' (the integers' are written
                                           back from its end) */
    s32 len;                            /* no initialiser in the original: a "%n" with a width
                                           compares the previous field's length */
    char cbuf[2];
    char *s = 0, *t;
    s32 count = 0, width = 0, prec = 0, neg;
    s32 rightJustify;
    char pad, sign;
    s64 last = 0;                       /* the last decimal's value ("#x" reads it, as
                                           the original) */
    s32 alt, plus, space, havePrec, haveWidth, print, size;
    u64 u;
    char c;

    p = out->ptr;
    end = out->end;
#define PUTC(ch)                                                                \
    do {                                                                        \
        if (p >= end) {                                                         \
            out->ptr = p;                                                       \
            if (flush(out) != 0)                                                \
                return -1;                                                      \
            p = out->ptr;                                                       \
            end = out->end;                                                     \
        }                                                                       \
        *p++ = (ch);                                                            \
        count++;                                                                \
    } while (0)

    while ((c = *fmt) != '\0') {
        if (c != '%') {
            PUTC(*fmt);
            goto next;
        }
        print = 1;
        fmt++;
        space = 0;
        plus = 0;
        alt = 0;
        sign = 0;
        rightJustify = 1;
        pad = ' ';
        if (!IS_LOWER(*fmt)) {
            for (;; fmt++) {
                if (*fmt == '-')
                    rightJustify = 0;
                else if (*fmt == '+')
                    plus = 1;
                else if (*fmt == '#')
                    alt = 1;
                else if (*fmt == ' ')
                    space = 1;
                else if (*fmt == '0')
                    pad = '0';
                else
                    break;
            }
            c = *fmt;
            if (IS_DIGIT(c)) {
                width = *fmt - '0';
                for (fmt++; IS_DIGIT(c = *fmt); fmt++) {
                    width *= 10;
                    width += c - '0';
                }
                haveWidth = 1;
            } else if (*fmt == '*') {
                width = va_arg(ap, s32);
                fmt++;
                haveWidth = 1;
                if (width < 0) {
                    rightJustify = 0;
                    width = -width;
                }
            } else {
                haveWidth = 0;
            }
            if (*fmt == '.') {
                havePrec = 1;
                fmt++;
                if (IS_DIGIT(*fmt)) {
                    c = *fmt;
                    prec = c - '0';
                    for (fmt++; IS_DIGIT(c = *fmt); fmt++) {
                        prec *= 10;
                        prec += c - '0';
                    }
                } else if ((c = *fmt) == '*') {
                    prec = va_arg(ap, s32);
                    fmt++;
                    if (prec < 0)
                        prec = 0;
                } else {
                    prec = 0;
                }
            } else {
                havePrec = 0;
            }
        } else {
            haveWidth = 0;
            havePrec = 0;
        }
        if (strncmp(fmt, "I64d", 3) == 0) {
            size = SZ_QUAD;
            fmt += 3;
        } else if (*fmt == 'q') {
            size = SZ_QUAD;
            fmt++;
        } else if (*fmt == 'l') {
            size = SZ_LONG;
            fmt++;
        } else if (*fmt == 'h') {
            size = SZ_SHORT;
            fmt++;
        } else {
            size = SZ_INT;
        }
        c = *fmt;
        if (c == '\0')
            continue;
        switch (c) {
        case 'u':
            if (size == SZ_QUAD) {
                s = Printf_Dec64(va_arg(ap, u64), 1, &neg, &fbuf[0x200], &len);
            } else {
                if (size == SZ_LONG)
                    last = va_arg(ap, s64);
                else if (size == SZ_SHORT)
                    last = (u16)va_arg(ap, u32);
                else
                    last = va_arg(ap, u32);
                s = Printf_Dec(last, 1, &neg, &fbuf[0x200], &len);
            }
            if (havePrec) {
                for (; len < prec; len++)
                    *--s = '0';
            }
            break;
        case 'd':
        case 'i':
            if (size == SZ_QUAD) {
                s = Printf_Dec64(va_arg(ap, u64), 0, &neg, &fbuf[0x200], &len);
            } else {
                if (size == SZ_LONG)
                    last = va_arg(ap, s64);
                else if (size == SZ_SHORT)
                    last = (s16)va_arg(ap, s32);
                else
                    last = va_arg(ap, s32);
                s = Printf_Dec(last, 0, &neg, &fbuf[0x200], &len);
            }
            if (havePrec) {
                for (; len < prec; len++)
                    *--s = '0';
            }
            if (neg != 0)
                sign = '-';
            else if (plus)
                sign = '+';
            else if (space)
                sign = ' ';
            break;
        case 'o':
            if (size == SZ_QUAD) {
                s = Printf_Base64(va_arg(ap, s64), 3, c, &fbuf[0x200], &len);
            } else {
                if (size == SZ_LONG)
                    u = va_arg(ap, u64);
                else if (size == SZ_SHORT)
                    u = (u16)va_arg(ap, u32);
                else
                    u = va_arg(ap, u32);
                s = Printf_Base(u, 3, c, &fbuf[0x200], &len);
            }
            if (havePrec) {
                for (; len < prec; len++)
                    *--s = '0';
            }
            if (alt && *s != '0') {
                *--s = '0';
                len++;
            }
            break;
        case 'x':
        case 'X':
            if (size == SZ_QUAD) {
                s = Printf_Base64(va_arg(ap, s64), 4, c, &fbuf[0x200], &len);
            } else {
                if (size == SZ_LONG)
                    u = va_arg(ap, u64);
                else if (size == SZ_SHORT)
                    u = (u16)va_arg(ap, u32);
                else
                    u = va_arg(ap, u32);
                s = Printf_Base(u, 4, c, &fbuf[0x200], &len);
            }
            if (havePrec) {
                for (; len < prec; len++)
                    *--s = '0';
            }
            if (alt && last != 0) {
                *--s = *fmt;
                *--s = '0';
                len += 2;
            }
            break;
        case 's':
            s = va_arg(ap, char *);
            if (s != 0) {
                len = (s32)strlen(s);
                if (havePrec && prec < len)
                    len = prec;
            } else {
                s = (char *)kNull;
                len = 6;
            }
            pad = ' ';
            break;
        case 'f':
        case 'e':
        case 'E':
            {
                double d = va_arg(ap, double);

                s = Printf_EF(c, d, alt, havePrec == 0 ? 6 : prec, &neg, fbuf + 1, &len);
            }
            if (neg != 0)
                sign = '-';
            else if (plus)
                sign = '+';
            else if (space)
                sign = ' ';
            break;
        case 'g':
        case 'G':
            if (!havePrec)
                prec = 6;
            else if (prec == 0)
                prec = 1;
            s = Printf_G(va_arg(ap, double), prec, fbuf + 1, alt);
            if (*s == '-') {
                sign = *s++;
            } else if (plus) {
                sign = '+';
            } else if (space) {
                sign = ' ';
            }
            len = (s32)strlen(s);
            if (alt) {
                if (Printf_StrChr(s, '.') == NULL) {
                    s[len++] = '.';
                    s[len] = '\0';
                }
            }
            if (*fmt == 'G') {
                t = Printf_StrChr(s, 'e');
                if (t != NULL)
                    *t = 'E';
            }
            break;
        case 'c':
            cbuf[0] = (char)va_arg(ap, s32);
            s = cbuf;
            len = 1;
            pad = ' ';
            break;
        case '%':
            cbuf[0] = '%';
            s = cbuf;
            len = 1;
            pad = ' ';
            break;
        case 'n':
            if (size == SZ_QUAD)
                *va_arg(ap, s64 *) = count;
            else if (size == SZ_LONG)
                *va_arg(ap, s64 *) = count;
            else if (size == SZ_SHORT)
                *va_arg(ap, s16 *) = (s16)count;
            else
                *va_arg(ap, s32 *) = count;
            print = 0;
            break;
        case 'p':
            fmt++;
            if (*fmt == '\0')
                continue;
            switch (*fmt) {
            case 'p':
                s = Printf_Base((u32)va_arg(ap, void *), 4, 'x', &fbuf[0x200], &len);
                pad = ' ';
                break;
            default:
                s = (char *)kBogus;
                sign = 0;
                len = 8;
                break;
            }
            break;
        default:
            cbuf[0] = '%';
            cbuf[1] = *fmt;
            s = cbuf;
            len = 2;
            pad = ' ';
            break;
        }
        if (sign != 0 && s != kNull && s != cbuf) {
            *--s = sign;
            len++;
        }
        if (haveWidth && rightJustify == 1 && len < width) {
            if (pad == '0' && sign != 0) {
                PUTC(*s);
                width--;
                s++;
                len--;
            }
            do {
                PUTC(pad);
                width--;
            } while (width > len);
        }
        if (print == 1) {
            s32 n;

            for (n = len; n != 0; n--)
                PUTC(*s++);
        }
        if (haveWidth && !rightJustify && len < width) {
            do {
                PUTC(pad);
                width--;
            } while (width > len);
        }
next:
        fmt++;
    }
    out->ptr = p;
    if (p >= end && flush(out) != 0)
        return -1;
    return count;
#undef PUTC
}

/* 0x001039c0 (8 B) the buffer's flush: nothing more fits */
int Printf_FlushFull(PrintfOut *out)
{
    return -1;
}

/* C linkage, as their users declare them */
extern "C" s32 snprintf(char *buf, u32 n, const char *fmt, ...);
extern "C" s32 vsnprintf(char *buf, u32 n, const char *fmt, va_list ap);

/* 0x001039d0 (176 B) fmt into buf (n bytes, terminated): the length, or n
   when it did not fit (0 for n 0) */
s32 snprintf(char *buf, u32 n, const char *fmt, ...)
{
    PrintfOut out;
    va_list ap;
    s32 r;

    if (n == 0)
        return 0;
    out.ptr = buf;
    out.end = buf + n - 1;
    va_start(ap, fmt);
    r = Printf_Do(Printf_FlushFull, &out, fmt, ap);
    va_end(ap);
    *out.ptr = '\0';
    return (r == -1) ? (s32)n : r;
}

/* 0x00103a80 (108 B) */
s32 vsnprintf(char *buf, u32 n, const char *fmt, va_list ap)
{
    PrintfOut out;
    s32 r;

    if (n == 0)
        return 0;
    out.ptr = buf;
    out.end = buf + n - 1;
    r = Printf_Do(Printf_FlushFull, &out, fmt, ap);
    *out.ptr = '\0';
    if (r == -1)
        return (s32)n;
    return r;
}

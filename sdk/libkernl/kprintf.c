// cc: 2.9+2.96 -O2 -G0
/* libkernl: the kernel's own printf. It needs nothing of the C library and sends one character at a time. */
#include "../include/kernel.h"
#include <stdarg.h>

extern int s_col; /* 0x00410ae0 */
typedef void (*PutFn)(int c);
extern PutFn s_putchar; /* 0x00410ae4 */
char s_line[128]; /* 0x004fe600 */
/* the serial port */
#define SIO_ISR    (*(volatile int *)0x1000f130)
#define SIO_FULL   0x8000
#define SIO_TXFIFO (*(volatile char *)0x1000f180)

/* 0x0035b900 (56 B) one character on the serial port */
int kputchar(int c)
{
    while (SIO_ISR & SIO_FULL)
        ;
    SIO_TXFIFO = c;
    return c;
}

/* 0x0035b938 (176 B) one character for the debugger's console: a line at a time */
void deci2Putchar(int c)
{
    if (s_col >= 126) {
        s_col = 0;
        s_line[127] = 0;
        kputs(s_line);
    }
    if (c == '\n') {
        s_line[s_col] = c;
        s_line[s_col + 1] = 0;
        s_col = 0;
        kputs(s_line);
    } else {
        s_line[s_col] = c;
        s_col++;
    }
}

/* 0x0035b9e8 (56 B) one character on the serial port, with a CR before a LF */
void serialPutchar(int c)
{
    if (c == '\n') {
        kputchar('\r');
        kputchar('\n');
    } else
        kputchar(c);
}

/* 0x0035ba20 (144 B) a double's bits to an integer, rounded; 9999 when it is too large.
   Old-style definition: printfloat gives it an integer which is taken as the bits of a double (the original's mistake) */
int ftoi(d)
    double d;
{
    union { u_long l; double d; } u;
    u_long m;
    long e;

    u.d = d;
    m = u.l;
    e = (m << 1) >> 53;
    e = e - 1075;
    if (e < -53)
        return 0;
    if (e >= 13)
        return 9999;
    m = (m << 12) >> 12;
    m |= 0x10000000000000;
    if (e < 0) {
        e = -e;
        m >>= e - 2;
        if ((m & 3) == 3)
            m = (m >> 2) + 1;
        else
            m >>= 2;
    } else
        m <<= e;
    return m;
}

/* 0x0035bab0 (360 B) 0.ddddde+x */
void printfloat(double d)
{
    int e = 0;
    int digits;

    if (d < 0) {
        d = -d;
        s_putchar('-');
    }
    if (d < 0.1) {
        while (d < 0.1) {
            d *= 10.0;
            e--;
        }
    } else if (d >= 1.0) {
        while (d >= 1.0) {
            d /= 10.0;
            e++;
        }
    }
    digits = ftoi((u_long)(d * 1000000.0));
    kprintf("0.%d", digits);
    if (e >= 0)
        kprintf("e+%d", e);
    else
        kprintf("e%d", e);
}

/* 0x0035bc18 (1520 B) %d %u %x %o %c %s %f, with l, h and a zero-padded width */
void _printf(const char *fmt, va_list ap)
{
    char buf[32];
    int on = DIntr();

    /* the digits are at s, the padding zeros at pad: the longer one is printed */
#define PUT_STRING()            \
    if (pad && pad < s)         \
        s = pad;                \
    while (*s)                  \
        s_putchar(*s++)

    while (*fmt) {
        char *s, *str, *end;
        u_long v;
        long sv;
        char *pad = 0;
        int size = 0;
        int width, next;

        if (*fmt == '%') {
        again:                  /* the conversion goes on: after the width, `l` or `h` */
            fmt++;
            switch (*fmt) {
            case '0':
                width = fmt[1] - '0';
                next = fmt[2];
                if ((u_char)width < 10) {
                    if (next >= '0' && next <= '9') {
                        fmt += 2;
                        width = width * 10 + (next - '0');
                        if (width >= 32)
                            width = 31;
                    } else
                        fmt++;
                    end = &buf[31];
                    pad = end - width;
                    while (width > 0) {
                        buf[31 - width] = '0';
                        width--;
                    }
                }
                goto again;
            case 'l':
                size = 'l';
                goto again;
            case 'h':
                size = 'h';
                goto again;
            case 'o':
                if (size == 'l')
                    v = va_arg(ap, u_long);
                else if (size == 'h')
                    v = va_arg(ap, unsigned short);
                else
                    v = va_arg(ap, u_int);
                s = &buf[31];
                *s = 0;
                if (v == 0)
                    *--s = '0';
                else {
                    do {
                        *--s = (v & 7) + '0';
                        v = v >> 3;
                    } while (v);
                }
                PUT_STRING();
                break;
            case 'x':
                if (size == 'l')
                    v = va_arg(ap, u_long);
                else if (size == 'h')
                    v = va_arg(ap, unsigned short);
                else
                    v = va_arg(ap, u_int);
                s = &buf[31];
                *s = 0;
                if (v == 0)
                    *--s = '0';
                else {
                    do {
                        u_long d = v & 15;

                        if (d < 10)
                            *--s = d + '0';
                        else
                            *--s = d + 'a' - 10;
                        v = v >> 4;
                    } while (v);
                }
                PUT_STRING();
                break;
            case 'd':
                if (size == 'l')
                    sv = va_arg(ap, long);
                else if (size == 'h')
                    sv = va_arg(ap, short);
                else
                    sv = va_arg(ap, int);
                s = &buf[31];
                *s = 0;
                if (sv == 0)
                    *--s = '0';
                else {
                    if (sv < 0) {
                        sv = -sv;
                        s_putchar('-');
                    }
                    while (sv) {
                        *--s = sv % 10 + '0';
                        sv /= 10;
                    }
                }
                PUT_STRING();
                break;
            case 'u':
                if (size == 'l')
                    v = va_arg(ap, u_long);
                else if (size == 'h')
                    v = va_arg(ap, unsigned short);
                else
                    v = va_arg(ap, u_int);
                s = &buf[31];
                *s = 0;
                if (v == 0)
                    *--s = '0';
                else {
                    do {
                        *--s = v % 10 + '0';
                        v = v / 10;
                    } while (v);
                }
                PUT_STRING();
                break;
            case 'f':
            case 'e': {
                float x = va_arg(ap, float);

                if (x == 0)
                    s_putchar('0');
                else
                    printfloat(x);
                break;
            }
            case 's':
                str = va_arg(ap, char *);
                if (*str == 0) {
                    s_putchar('(');
                    s_putchar('n');
                    s_putchar('u');
                    s_putchar('l');
                    s_putchar('l');
                    s_putchar(')');
                } else {
                    s = str;
                    do
                        s_putchar(*s++);
                    while (*s);
                }
                break;
            case 'c':
                sv = va_arg(ap, char);
                s_putchar(sv);
                break;
            }
        } else {
            s_putchar(*fmt);
        }
        fmt++;
    }
    if (on)
        EIntr();
}

/* 0x0035c208 (56 B) */
void kprintf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    _printf(fmt, ap);
}

/* 0x0035c240 (96 B) the same on the debugger's console */
void scePrintf(const char *fmt, ...)
{
    va_list ap;
    PutFn old = s_putchar;

    s_putchar = deci2Putchar;
    va_start(ap, fmt);
    _printf(fmt, ap);
    s_putchar = old;
}

/* The string functions of newlib's version for the EE, in C for other machines (-DSDK_PORTABLE): the build of the
   executable uses the .S files beside it, not this one. Same behaviour, 16 bytes at a time: written from the executable,
   after the generic C version of newlib (see COPYING.NEWLIB).

   For all: x has a zero byte if (x - ones) & ~x & highs is not zero. */

#ifdef SDK_PORTABLE

/* 64 and 128 bits which may lie over any other type. For a build with GCC: -fno-builtin -fno-tree-loop-distribute-patterns,
   or it makes calls of these functions out of their own loops. char has a sign, as on the EE. */
#ifdef __GNUC__
#define MAY_ALIAS __attribute__((may_alias))
#else
#define MAY_ALIAS
#endif
typedef unsigned long long u64 MAY_ALIAS;
typedef struct { u64 lo, hi; } MAY_ALIAS u128;

#define ONES  0x0101010101010101ull
#define HIGHS 0x8080808080808080ull
#define LOW(p, mask) ((unsigned int) (__SIZE_TYPE__) (p) & (mask))

/* what the multimedia instructions do */
static u64 subBytes (u64 a, u64 b) { return ((a | HIGHS) - (b & ~HIGHS)) ^ ((a ^ ~b) & HIGHS); }
static u128 psubb (u128 a, u128 b) { a.lo = subBytes (a.lo, b.lo); a.hi = subBytes (a.hi, b.hi); return a; }
static u128 pand (u128 a, u128 b) { a.lo &= b.lo; a.hi &= b.hi; return a; }
static u128 pxor (u128 a, u128 b) { a.lo ^= b.lo; a.hi ^= b.hi; return a; }
static u128 pnot (u128 a) { a.lo = ~a.lo; a.hi = ~a.hi; return a; }
/* only compared with zero, so the difference of the words is as good as their exclusive or */
#define psubw(a, b) pxor (a, b)
/* the 64 bit value in both halves */
static u128 dup64 (u64 a) { u128 r; r.lo = r.hi = a; return r; }
/* the low 16 bits in all four halfwords */
static u64 dup16 (u64 a) { return (a & 0xffff) * 0x0001000100010001ull; }
/* not zero if any bit is set */
static u64 any (u128 a) { return a.lo | a.hi; }
/* not zero if one of the bytes is zero */
#define QNULL(x, ones, highs) any (pand (pand (psubb ((x), (ones)), pnot (x)), (highs)))
#define DNULL(x, ones, highs) (((x) - (ones)) & ~(x) & (highs))

char *strcpy (char *dst0, const char *src0);

/* 0x0036c7f0: first byte equal to c, or 0 */
void *memchr (const void *src_void, int c, unsigned int length)
{
  const unsigned char *src = src_void;

  c &= 0xff;
  if (length >= 16 && !LOW (src, 15))
    {
      const u128 *q = (const u128 *) src;
      u64 ones = ONES, highs = HIGHS;
      u128 mask = dup64 (dup16 (((u64) c << 8) + c));

      do
        {
          u128 x = pxor (*q, mask);
          if (QNULL (x, dup64 (ones), dup64 (highs))) break;
          length -= 16;
          q++;
        }
      while (length >= 16);
      src = (const unsigned char *) q;
    }
  while (length--)
    {
      if (*src == c) return (void *) src;
      src++;
    }
  return 0;
}

/* 0x0036c8d0: compare n bytes */
int memcmp (const void *m1, const void *m2, unsigned int n)
{
  const unsigned char *s1 = m1, *s2 = m2;

  if (n >= 16 && !(LOW (s1, 15) | LOW (s2, 15)))
    {
      const u128 *a1 = (const u128 *) s1, *a2 = (const u128 *) s2;

      do
        {
          if (any (pxor (*a2, *a1))) break;
          a1++;
          a2++;
          n -= 16;
        }
      while (n >= 16);
      s1 = (const unsigned char *) a1;
      s2 = (const unsigned char *) a2;
    }
  while (n--)
    {
      if (*s1 != *s2) return *s1 - *s2;
      s1++;
      s2++;
    }
  return 0;
}

/* 0x0036c968: copy */
void *memcpy (void *dst0, const void *src0, unsigned int len0)
{
  char *dst = dst0;
  const char *src = src0;
  int len = len0;

  if ((unsigned int) len >= 32 && !(LOW (src, 15) | LOW (dst, 15)))
    {
      u128 *qd = (u128 *) dst;
      const u128 *qs = (const u128 *) src;
      u64 *ld;
      const u64 *ls;

      while ((unsigned int) len >= 32)
        {
          *qd++ = *qs++;
          *qd++ = *qs++;
          len -= 32;
        }
      ld = (u64 *) qd;
      ls = (const u64 *) qs;
      while ((unsigned int) len >= 8)
        {
          *ld++ = *ls++;
          len -= 8;
        }
      dst = (char *) ld;
      src = (const char *) ls;
    }
  while (len--)
    *dst++ = *src++;

  return dst0;
}

/* 0x0036ca18: copy, the areas may overlap */
void *memmove (void *dst0, const void *src0, unsigned int len0)
{
  char *dst = dst0;
  const char *src = src0;
  int len = len0;

  if (src < dst && dst < src + len)
    {
      /* backwards */
      src += len;
      dst += len;
      while (len--)
        *--dst = *--src;
      return dst0;
    }
  if ((unsigned int) len >= 32 && !(LOW (src, 15) | LOW (dst, 15)))
    {
      u128 *qd = (u128 *) dst;
      const u128 *qs = (const u128 *) src;
      u64 *ld;
      const u64 *ls;

      while ((unsigned int) len >= 32)
        {
          *qd++ = *qs++;
          *qd++ = *qs++;
          len -= 32;
        }
      ld = (u64 *) qd;
      ls = (const u64 *) qs;
      while ((unsigned int) len >= 8)
        {
          *ld++ = *ls++;
          len -= 8;
        }
      dst = (char *) ld;
      src = (const char *) ls;
    }
  while (len--)
    *dst++ = *src++;

  return dst0;
}

/* 0x0036cb20: fill */
void *memset (void *m, int c, unsigned int n)
{
  char *s = m;

  if (n >= 8 && !LOW (m, 15))
    {
      u64 *al = (u64 *) m;
      int byte = c & 0xff;
      u64 b = dup16 (((u64) byte << 8) | byte);

      if (n >= 32)
        {
          u128 q = dup64 (b);

          while (n >= 32)
            {
              *(u128 *) al = q;
              al += 2;
              *(u128 *) al = q;
              al += 2;
              n -= 32;
            }
        }
      while (n >= 8)
        {
          *al++ = b;
          n -= 8;
        }
      s = (char *) al;
    }
  while (n--)
    *s++ = (char) c;
  return m;
}

/* 0x0036f788: append s2 to s1 */
char *strcat (char *s1, const char *s2)
{
  char *s = s1;

  if (!LOW (s1, 7))
    {
      if (!LOW (s1, 15))
        {
          const u128 *q = (const u128 *) s1;
          u128 ones = dup64 (ONES), highs = dup64 (HIGHS);

          while (!QNULL (*q, ones, highs)) q++;
          s1 = (char *) q;
        }
      else
        {
          const u64 *l = (const u64 *) s1;
          u64 ones = ONES, highs = HIGHS;

          while (!DNULL (*l, ones, highs)) l++;
          s1 = (char *) l;
        }
    }
  while (*s1) s1++;
  strcpy (s1, s2);
  return s;
}

/* 0x0036f8b8: compare */
int strcmp (const char *s1, const char *s2)
{
  if (!(LOW (s1, 7) | LOW (s2, 7)))
    {
      if (!(LOW (s1, 15) | LOW (s2, 15)))
        {
          const u128 *a1 = (const u128 *) s1, *a2 = (const u128 *) s2;
          u128 ones = dup64 (ONES), highs = dup64 (HIGHS);

          while (!any (psubw (*a1, *a2)))
            {
              if (QNULL (*a1, ones, highs)) return 0;
              a1++;
              a2++;
            }
          s1 = (const char *) a1;
          s2 = (const char *) a2;
        }
      else
        {
          const u64 *a1 = (const u64 *) s1, *a2 = (const u64 *) s2;
          u64 ones = ONES, highs = HIGHS;

          while (*a1 == *a2)
            {
              if (DNULL (*a1, ones, highs)) return 0;
              a1++;
              a2++;
            }
          s1 = (const char *) a1;
          s2 = (const char *) a2;
        }
    }
  while (*s1 != 0 && *s1 == *s2)
    {
      s1++;
      s2++;
    }
  return *(const unsigned char *) s1 - *(const unsigned char *) s2;
}

/* 0x0036fa00: copy a string */
char *strcpy (char *dst0, const char *src0)
{
  char *dst = dst0;
  const char *src = src0;

  if (!(LOW (src, 7) | LOW (dst, 7)))
    {
      if (!(LOW (src, 15) | LOW (dst, 15)))
        {
          u128 *d = (u128 *) dst;
          const u128 *s = (const u128 *) src;
          u128 ones = dup64 (ONES), highs = dup64 (HIGHS);

          while (!QNULL (*s, ones, highs)) *d++ = *s++;
          dst = (char *) d;
          src = (const char *) s;
        }
      else
        {
          u64 *d = (u64 *) dst;
          const u64 *s = (const u64 *) src;
          u64 ones = ONES, highs = HIGHS;

          while (!DNULL (*s, ones, highs)) *d++ = *s++;
          dst = (char *) d;
          src = (const char *) s;
        }
    }
  while ((*dst++ = *src++) != 0)
    ;
  return dst0;
}

/* 0x0036fb98: length */
unsigned int strlen (const char *str)
{
  const char *start = str;

  if (!LOW (str, 7))
    {
      if (!LOW (str, 15))
        {
          const u128 *q = (const u128 *) str;
          u128 ones = dup64 (ONES), highs = dup64 (HIGHS);

          while (!QNULL (*q, ones, highs)) q++;
          str = (char *) q;
        }
      else
        {
          const u64 *l = (const u64 *) str;
          u64 ones = ONES, highs = HIGHS;

          while (!DNULL (*l, ones, highs)) l++;
          str = (char *) l;
        }
    }
  while (*str) str++;
  return str - start;
}

/* 0x0036fdf8: append at most n characters of s2 to s1 */
char *strncat (char *s1, const char *s2, unsigned int n)
{
  char *s = s1;

  if (!LOW (s1, 7))
    {
      if (!LOW (s1, 15))
        {
          const u128 *q = (const u128 *) s1;
          u128 ones = dup64 (ONES), highs = dup64 (HIGHS);

          while (!QNULL (*q, ones, highs)) q++;
          s1 = (char *) q;
        }
      else
        {
          const u64 *l = (const u64 *) s1;
          u64 ones = ONES, highs = HIGHS;

          while (!DNULL (*l, ones, highs)) l++;
          s1 = (char *) l;
        }
    }
  while (*s1) s1++;
  while (n-- != 0 && (*s1++ = *s2++) != 0)
    {
      if (n == 0) *s1 = 0;
    }
  return s;
}

/* 0x0036ffa8: compare at most n characters */
int strncmp (const char *s1, const char *s2, unsigned int n)
{
  if (n == 0) return 0;
  if (!(LOW (s1, 7) | LOW (s2, 7)))
    {
      if (!(LOW (s1, 15) | LOW (s2, 15)) && n >= 16)
        {
          const u128 *a1 = (const u128 *) s1, *a2 = (const u128 *) s2;
          u128 ones = dup64 (ONES), highs = dup64 (HIGHS);

          while (n >= 16 && !any (psubw (*a1, *a2)))
            {
              n -= 16;
              if (n == 0 || QNULL (*a1, ones, highs)) return 0;
              a1++;
              a2++;
            }
          s1 = (const char *) a1;
          s2 = (const char *) a2;
        }
      else
        {
          const u64 *a1 = (const u64 *) s1, *a2 = (const u64 *) s2;
          u64 ones = ONES, highs = HIGHS;

          while (n >= 8 && *a1 == *a2)
            {
              n -= 8;
              if (n == 0 || DNULL (*a1, ones, highs)) return 0;
              a1++;
              a2++;
            }
          s1 = (const char *) a1;
          s2 = (const char *) a2;
        }
    }
  while (n-- > 0 && *s1 == *s2)
    {
      if (n == 0 || *s1 == 0) return 0;
      s1++;
      s2++;
    }
  return *(const unsigned char *) s1 - *(const unsigned char *) s2;
}

/* 0x00370160: copy at most count characters and fill with zeros */
char *strncpy (char *dst0, const char *src0, unsigned int count)
{
  char *dst = dst0;
  const char *src = src0;
  unsigned int block = (LOW (src, 15) | LOW (dst, 15)) ? 8 : 16;

  if (!(LOW (src, 7) | LOW (dst, 7)) && count >= block)
    {
      u64 *d = (u64 *) dst;
      const u64 *s = (const u64 *) src;
      u64 ones = ONES, highs = HIGHS;

      if (block == 16)
        {
          /* one quadword only: the original goes on in the loop below */
          u128 qones = dup64 (ONES), qhighs = dup64 (HIGHS);

          if (QNULL (*(const u128 *) s, qones, qhighs)) goto bytes;
          *(u128 *) d = *(const u128 *) s;
          d += 2;
          s += 2;
          count -= 16;
          if (count < 16 || QNULL (*(const u128 *) s, qones, qhighs)) goto bytes;
        }
      while (count >= 8 && !DNULL (*s, ones, highs))
        {
          *d++ = *s++;
          count -= 8;
        }
    bytes:
      dst = (char *) d;
      src = (const char *) s;
    }
  while (count > 0)
    {
      --count;
      if ((*dst++ = *src++) == 0) break;
    }
  while (count-- > 0)
    *dst++ = 0;
  return dst0;
}

#endif

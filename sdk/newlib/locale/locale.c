// cc: 2.96 -O2 -g -G0 -fno-builtin -Inewlib/include
/* From newlib 1.10.0, libc/locale/locale.c (licence: COPYING.NEWLIB). */
/*
 * setlocale, localeconv : internationalize your locale.
 *                         (Only "C" or null supported).
 */

#include <locale.h>
#include <string.h>
#include <limits.h>
#include <reent.h>

/* symbols of the executable */
extern struct _reent *_impure_ptr; /* 0x004124b8 */

int __mb_cur_max = 1; /* 0x004124c0 */

static _CONST struct lconv lconv = 
{
  ".", "", "", "", "", "", "", "", "", "",
  CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
  CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
};

/* 0x0036baf8 (144 B) only the "C" locale exists */
char *
_setlocale_r (struct _reent *p, int category, _CONST char *locale)
{
  if (locale)
    { 
      if (strcmp (locale, "C") && strcmp (locale, ""))
        return 0;
      p->_current_category = category;  
      p->_current_locale = locale;
    }
  return "C";
  
}

/* 0x0036bb88 (16 B) the number format of the locale */
struct lconv *
_localeconv_r (struct _reent *data)
{
  return (struct lconv *) &lconv;
}

/* 0x0036bb98 (40 B) only the "C" locale exists */
char *
setlocale (int category, _CONST char *locale)
{
  return _setlocale_r (_REENT, category, locale);
}

/* 0x0036bbc0 (32 B) the number format of the locale */
struct lconv *
localeconv (void)
{
  return _localeconv_r (_REENT);
}

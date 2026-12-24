/* stdarg.h for MWCC builds only: tools/curated_baseline.py puts
 * include/mwcc on MWCC's path; the ee-g++ builds keep GCC's own.
 *
 * va_start is checked against the original (snprintf exact); va_arg is
 * still the provisional 8-byte-slot walk.
 */
#ifndef MWCC_STDARG_H
#define MWCC_STDARG_H

typedef char *va_list;

#define __va_size(type)     ((sizeof(type) + 7) & ~7)
/* the EABI form (GCC's va-mips.h): back from the end of the eight saved
   argument registers by the ones the named arguments did not use;
   __builtin_args_info(2) is the count of named integer arguments and
   MWCC tests it at run time, as the original does (snprintf exact) */
#define va_start(ap, last)  ((ap) = (va_list)((char *)__builtin_next_arg(last) - (__builtin_args_info(2) >= 8 ? 0 : (8 - __builtin_args_info(2)) * 8)))
#define va_arg(ap, type)    (*(type *)(((ap) += __va_size(type)) - __va_size(type)))
#define va_end(ap)          ((void)0)

#endif /* MWCC_STDARG_H */

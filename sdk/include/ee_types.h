/* the integers of the console's libraries, by their size */
#ifndef SDK_INCLUDE_EE_TYPES_H
#define SDK_INCLUDE_EE_TYPES_H

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
#ifdef SDK_PORTABLE                     /* 64 bits, as `long` is on the EE */
typedef unsigned long long u_long;
typedef long long s64;
#else
typedef unsigned long u_long;
typedef long s64;
#endif

#endif

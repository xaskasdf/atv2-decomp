/* What the network libraries use of the C library. */
#ifndef LIBC_H
#define LIBC_H
#include "types.h"
extern void *memcpy(void *to, const void *from, u32 n);
extern void *memmove(void *to, const void *from, u32 n);
extern void *memset(void *to, int value, u32 n);
extern u32 strlen(const char *text);
extern char *strcpy(char *to, const char *from);
extern char *strncpy(char *to, const char *from, u32 n);
extern int strcmp(const char *a, const char *b);
extern int strncmp(const char *a, const char *b, u32 n);
extern char *strstr(const char *text, const char *part);
extern int atoi(const char *text);
extern int sprintf(char *out, const char *format, ...);
extern int sscanf(const char *text, const char *format, ...);
extern int printf(const char *format, ...);
#endif

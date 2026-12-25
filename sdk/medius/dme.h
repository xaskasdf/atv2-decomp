/* Medius DME library: what table.c and msgtype.c share. */
#ifndef SDK_MEDIUS_DME_H
#define SDK_MEDIUS_DME_H
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

enum {
    DME_OK = 0, DME_ERR_NO_ROOM = 8, DME_ERR_NO_ENTRY = 10, DME_ERR_NOT_INITIALIZED = 17, DME_ERR_NO_MEMORY = 22, DME_ERR_BAD_ARG = 23,
    DME_ERR_TABLE_FULL = 25, DME_ERR_TOO_MANY = 30
};
enum { CLIENT_SERVER = 0xffff };

void *memset(void *, int, u32);
void *memcpy(void *, const void *, u32);
char *strncpy(char *, const char *, u32);

#endif

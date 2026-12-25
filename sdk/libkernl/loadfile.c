// cc: 2.9+2.96 -O2 -G0
/* libkernl: loads programs and modules through the I/O processor's file loader (0x80000006). */
#include "../include/kernel.h"

#define NARG 252
#define ERR_BIND 0xffff0000
#define ERR_CALL 0xfffeffff
#define ERR_TYPE 0xfffefffe
#define ERR_FILE 0xfffefffd
#define ERR_VERSION 0xfffefffc

struct LoadArg {
    union { int id; int argLen; int result; } a;    /* the request's object, or the length of the arguments */
    union { int argLen; int type; int result; } b;
    char path[NARG];
    char arg[NARG];
};

struct IopMem {
    void *addr;
    int type;
    union { u_char b; u_short h; int w; } data;
};

/* the one buffer, both ways; a word of the other memory comes back at its start */
union LfArg {
    struct LoadArg load;
    struct IopMem mem;
    u_char b;
    u_short h;
    int w;
};

enum {
    LF_LOAD, LF_ELF, LF_SET_ADDR, LF_GET_ADDR, LF_MG_LOAD, LF_MG_ELF, LF_LOAD_BUFFER, LF_STOP, LF_UNLOAD, LF_BY_NAME,
    LF_BY_ADDR, LF_VERSION = 255
};

extern int memcmp(const void *a, const void *b, u_int n); /* 0x0036c8d0 */
extern void *memcpy(void *d, const void *s, u_int n); /* 0x0036c968 */
extern void *memset(void *d, int c, u_int n); /* 0x0036cb20 */
extern char *strncpy(char *d, const char *s, u_int n); /* 0x00370160 */

extern char s_libName[]; /* 0x00410ac0 */
extern int s_lfReady; /* 0x00410ba0 */
extern char *s_lfAnyRev; /* 0x00410ba4 */
union LfArg s_lfArg; /* 0x00501b00 */
struct ClientData s_lfClient; /* 0x00501d00 */
char s_lfRev[4]; /* 0x00501d28 */

#define LF_CALL(fn, arg, size, rsize) sceSifCallRpc(&s_lfClient, fn, 0, arg, size, arg, rsize, 0, 0)

/* bind, and compare the versions */
#define LF_CHECK() \
    if (_lf_bind() < 0) \
        return ERR_BIND; \
    if (_lf_bad_rev()) \
        return ERR_VERSION

/* the arguments of a module: at most 252 bytes */
#define COPY_ARGS(len, n, args) \
    if (args) { \
        if (n > NARG) { \
            memcpy(s_lfArg.load.arg, args, NARG); \
            len = NARG; \
        } else { \
            memcpy(s_lfArg.load.arg, args, n); \
            len = n; \
        } \
    }

/* 0x00361558 (256 B) */
int _lf_bind(void)
{
    int i;

    if (s_lfReady < 0) {
        for (;;) {
            if (sceSifBindRpc(&s_lfClient, 0x80000006, 0) < 0)
                return -1;
            if (s_lfClient.serve) {
                s_lfReady = 0;
                if (sceSifCallRpc(&s_lfClient, LF_VERSION, 0, 0, 0, &s_lfArg, 4, 0, 0) < 0)
                    return ERR_CALL;
                memcpy(s_lfRev, (char *)&s_lfArg, 4);
                return 0;
            }
            i = 0x100000;
            while (--i != -1)
                ;
        }
    }
    return 0;
}

/* 0x00361658 (144 B) is the loader of another version? */
int _lf_bad_rev(void)
{
    char *rev = &s_libName[12];
    int r = 0;

    if (memcmp(s_lfRev, rev, 4) != 0 && memcmp(s_lfRev, s_lfAnyRev, 4) != 0)
        r = memcmp(rev, s_lfAnyRev, 4) != 0;
    return r;
}

/* 0x003616e8 (56 B) */
int sceSifLoadFileReset(void)
{
    s_lfReady = -1;
    memset(s_lfRev, 0, 4);
    return 0;
}

/* 0x00361720 (520 B) start a module which already is in the I/O processor's memory */
int _sceSifLoadModuleBuffer(void *addr, int argLen, const char *args, int *result)
{
    int r, id;

    LF_CHECK();
    s_lfArg.load.a.id = (int)addr;
    COPY_ARGS(s_lfArg.load.b.argLen, argLen, args)
    else
        s_lfArg.load.b.argLen = 0;
    if (LF_CALL(LF_LOAD_BUFFER, &s_lfArg, 512, 8) < 0)
        return ERR_CALL;
    r = s_lfArg.load.b.result;
    id = s_lfArg.load.a.result;
    *result = r;
    return id;
}

/* 0x00361928 (520 B) */
int sceSifStopModule(int id, int argLen, const char *args, int *result)
{
    int r, ret;

    LF_CHECK();
    s_lfArg.load.a.id = id;
    COPY_ARGS(s_lfArg.load.b.argLen, argLen, args)
    else
        s_lfArg.load.b.argLen = 0;
    if (LF_CALL(LF_STOP, &s_lfArg, 512, 8) < 0)
        return ERR_CALL;
    r = s_lfArg.load.b.result;
    ret = s_lfArg.load.a.result;
    *result = r;
    return ret;
}

/* 0x00361b30 (144 B) */
int sceSifUnloadModule(int id)
{
    LF_CHECK();
    s_lfArg.load.a.id = id;
    if (LF_CALL(LF_UNLOAD, &s_lfArg, 4, 4) < 0)
        return ERR_CALL;
    return s_lfArg.load.a.result;
}

/* 0x00361bc0 (160 B) */
int sceSifSearchModuleByName(const char *name)
{
    LF_CHECK();
    strncpy(s_lfArg.load.path, name, NARG);
    s_lfArg.load.path[NARG - 1] = 0;
    if (LF_CALL(LF_BY_NAME, &s_lfArg, 512, 4) < 0)
        return ERR_CALL;
    return s_lfArg.load.a.result;
}

/* 0x00361c60 (144 B) */
int sceSifSearchModuleByAddress(void *addr)
{
    LF_CHECK();
    s_lfArg.load.a.id = (int)addr;
    if (LF_CALL(LF_BY_ADDR, &s_lfArg, 4, 4) < 0)
        return ERR_CALL;
    return s_lfArg.load.a.result;
}

/* 0x00361cf0 (32 B) */
int sceSifLoadModuleBuffer(void *addr, int argLen, const char *args)
{
    int result;

    return _sceSifLoadModuleBuffer(addr, argLen, args, &result);
}

/* 0x00361d10 (32 B) */
int sceSifLoadStartModuleBuffer(void *addr, int argLen, const char *args, int *result)
{
    return _sceSifLoadModuleBuffer(addr, argLen, args, result);
}

/* 0x00361d30 (552 B) load a module from a file and start it; here the length is the first word */
int _sceSifLoadModule(const char *path, int argLen, const char *args, int *result, int fn)
{
    int r, id;

    LF_CHECK();
    strncpy(s_lfArg.load.path, path, NARG);
    s_lfArg.load.path[NARG - 1] = 0;
    COPY_ARGS(s_lfArg.load.a.argLen, argLen, args)
    else {
        s_lfArg.load.arg[0] = 0;
        s_lfArg.load.a.argLen = 0;
    }
    if (LF_CALL(fn, &s_lfArg, 512, 8) < 0)
        return ERR_CALL;
    r = s_lfArg.load.b.result;
    id = s_lfArg.load.a.result;
    *result = r;
    return id;
}

/* 0x00361f58 (32 B) */
int sceSifLoadModule(const char *path, int argLen, const char *args)
{
    int result;

    return _sceSifLoadModule(path, argLen, args, &result, LF_LOAD);
}

/* 0x00361f78 (32 B) */
int sceSifLoadStartModule(const char *path, int argLen, const char *args, int *result)
{
    return _sceSifLoadModule(path, argLen, args, result, LF_LOAD);
}

/* 0x00361f98 (264 B) load a section of a program into this processor's memory */
int _sceSifLoadElfPart(const char *path, const char *section, struct ExecData *data, int fn)
{
    LF_CHECK();
    strncpy(s_lfArg.load.path, path, NARG);
    s_lfArg.load.path[NARG - 1] = 0;
    strncpy(s_lfArg.load.arg, section, NARG);
    s_lfArg.load.arg[NARG - 1] = 0;
    if (LF_CALL(fn, &s_lfArg, 512, 16) < 0)
        return ERR_CALL;
    if (s_lfArg.load.a.result == 0)
        return ERR_FILE;
    data->entry = s_lfArg.load.a.result;
    data->gp = s_lfArg.load.b.result;
    return 0;
}

/* 0x003620a0 (32 B) */
int sceSifLoadElfPart(const char *path, const char *section, struct ExecData *data)
{
    return _sceSifLoadElfPart(path, section, data, LF_ELF);
}

/* 0x003620c0 (40 B) */
int sceSifLoadElf(const char *path, struct ExecData *data)
{
    return _sceSifLoadElfPart(path, "all", data, LF_ELF);
}

/* 0x003620e8 (240 B) read 1, 2 or 4 bytes of the I/O processor's memory (type 0, 1, 2) */
int sceSifGetIopAddr(void *addr, void *dst, u_int type)
{
    if (_lf_bind() < 0)
        return ERR_BIND;
    if (type > 2)
        return ERR_TYPE;
    s_lfArg.mem.addr = addr;
    s_lfArg.mem.type = type;
    if (LF_CALL(LF_GET_ADDR, &s_lfArg, 32, 32) < 0)
        return ERR_CALL;
    if (type == 0)
        *(u_char *)dst = s_lfArg.b;
    else if (type == 1)
        *(u_short *)dst = s_lfArg.h;
    else if (type == 2)
        *(int *)dst = s_lfArg.w;
    else
        return ERR_TYPE;
    return 0;
}

/* 0x003621d8 (224 B) */
int sceSifSetIopAddr(void *addr, void *src, int type)
{
    if (_lf_bind() < 0)
        return ERR_BIND;
    s_lfArg.mem.addr = addr;
    s_lfArg.mem.type = type;
    if (type == 0)
        s_lfArg.mem.data.b = *(u_char *)src;
    else if (type == 1)
        s_lfArg.mem.data.h = *(u_short *)src;
    else if (type == 2)
        s_lfArg.mem.data.w = *(int *)src;
    else
        return ERR_TYPE;
    if (LF_CALL(LF_SET_ADDR, &s_lfArg, 32, 16) < 0)
        return ERR_CALL;
    return 0;
}

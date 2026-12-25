// cc: 2.9+2.96 -O2 -G0
/* libkernl: restart the I/O processor with another set of modules. */
#include "../include/kernel.h"

struct ResetPacket {
    struct CmdHdr hdr;
    int argLen;
    int mode;
    char arg[80];
} __attribute__((aligned(16)));

extern void _resetTty(void); /* 0x0035a620 */
extern void sceSifExitRpc(void); /* 0x0035cb88 */

struct ResetPacket s_reset; /* 0x00501d40 */

/* 0x003622b8 (320 B) send the reset command by hand: the command layer is not needed */
int sceSifResetIop(const char *arg, int mode)
{
    struct SifDma d;
    int i, addr;

    sceSifStopDma();
    addr = sceSifGetReg(0x80000000);
    s_reset.mode = mode;
    for (i = 0; arg[i]; i++)
        s_reset.arg[i] = arg[i];
    s_reset.hdr.daddr = 0;
    s_reset.argLen = i;
    s_reset.hdr.cid = 0x80000003;
    s_reset.hdr.dsize = 0;
    s_reset.hdr.psize = 104;
    d.data = (u_int)&s_reset;
    d.addr = addr;
    d.size = 104;
    d.mode = 0x44;
    sceSifWriteBackDCache(&s_reset, 104);
    sceSifSetReg(4, 0x40000);
    if (sceSifSetDma(&d, 1)) {
        sceSifSetReg(4, 0x10000);
        sceSifSetReg(4, 0x20000);
        sceSifSetReg(0x80000002, 0);
        sceSifSetReg(0x80000000, 0);
        return 1;
    }
    return 0;
}

/* 0x003623f8 (40 B) */
int sceSifIsAliveIop(void)
{
    u_int r = sceSifGetReg(4) & 0x10000;

    return r > 0;
}

/* 0x00362420 (56 B) */
int sceSifSyncIop(void)
{
    if (sceSifGetReg(4) & 0x40000) {
        _resetTty();
        return 1;
    }
    return 0;
}

/* 0x00362458 (272 B) restart with the image of modules `path` */
int sceSifRebootIop(const char *path)
{
    char buf[80];
    const char *prefix = "rom0:UDNL ";
    const char *s;
    char *d;
    const char *base;
    u_int n;

    for (s = path; *s; s++)
        ;
    base = path - 11;
    n = s - base;
    if (n > 80) {
        scePrintf("too long parameter '%s'\n", path);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    for (d = buf; *prefix; )
        *d++ = *prefix++;
    while (*path)
        *d++ = *path++;
    *d = 0;
    return sceSifResetIop(buf, 0);
}

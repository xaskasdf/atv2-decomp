// cc: 2.9+2.96 -O2 -G0
/* libkernl: commands between the two processors. A command is a packet of 16 to 112 bytes, sent by DMA to the other side's
   buffer, where an interrupt looks its handler up. */
#include "../include/kernel.h"
#include "../include/hw.h"

#define D_STAT  (*(volatile u_int *)0x1000e010)
#define D5_CHCR (*(volatile u_int *)0x1000c000)
#define DMAC_SIF0 5

#define SIF_CMD_CHANGE_SADDR 0x80000000
#define SIF_CMD_INIT         0x80000002
#define SIF_REG_SUBADDR      2
#define SIF_REG_SMFLAG       4
#define SIF_SYSREG_SUBADDR   0x80000000
#define SIF_SYSREG_MAINADDR  0x80000001

struct CmdPacket {
    struct CmdHdr hdr;
    u_int arg[4];
};

struct CmdData {
    void *pktbuf;
    void *ctlbuf;
    void *iopbuf;
    struct CmdHandler *sys;
    int nsys;
    struct CmdHandler *usr;
    int nusr;
    int *sreg;
};

extern int EnableDmac(int cause); /* 0x0035adb8 */

extern int s_cmdInit; /* 0x00410ae8 */
struct CmdHdr s_pktbuf[128 / sizeof(struct CmdHdr)]; /* 0x004fe680 */
char s_ctlbuf[64]; /* 0x004fe700 */
struct InitPacket {
    struct CmdHdr hdr;
    u_int buffer[1];
};
struct InitPacket s_initPkt; /* 0x004fe740 */
int s_dmacHandler; /* 0x004fe754 */
struct CmdData s_cmd; /* 0x004fe758 */
struct CmdHandler s_sysHandlers[32]; /* 0x004fe780 */
int s_sreg[32]; /* 0x004fe880 */

int sceSifSendCmd(int cid, void *pkt, int size, void *src, void *dst, int dsize);
int _sceSifCmdIntrHdlr(int cause);

/* 0x0035c2a0 (32 B) command 0x80000001: the other side sets a software register */
void _change_sreg(struct CmdPacket *pkt, struct CmdData *d)
{
    d->sreg[pkt->arg[0]] = pkt->arg[1];
}

/* 0x0035c2c0 (16 B) command 0x80000000: the other side's buffer moved */
void _change_addr(struct CmdPacket *pkt, struct CmdData *d)
{
    d->iopbuf = (void *)pkt->arg[0];
}

/* 0x0035c2d0 (24 B) */
int sceSifGetSreg(int i)
{
    return s_sreg[i];
}

/* 0x0035c2e8 (32 B) */
int sceSifSetSreg(int i, int v)
{
    s_sreg[i] = v;
    return v;
}

/* 0x0035c308 (16 B) */
struct CmdData *sceSifGetCmdData(void)
{
    return &s_cmd;
}

/* 0x0035c318 (640 B) set the tables, the DMA interrupt and the other side's idea of our buffer */
void sceSifInitCmd(void)
{
    int i;

    DIntr();
    if (s_cmdInit) {
        EIntr();
        return;
    }
    s_cmdInit = 1;
    s_cmd.pktbuf = (struct CmdHdr *)UNCACHED(s_pktbuf);
    s_cmd.ctlbuf = UNCACHED(s_ctlbuf);
    s_cmd.iopbuf = 0;
    s_cmd.sys = s_sysHandlers;
    s_cmd.nsys = 32;
    s_cmd.usr = 0;
    s_cmd.nusr = 0;
    s_cmd.sreg = s_sreg;
    for (i = 0; i < 32; i++) {
        s_sysHandlers[i].fn = 0;
        s_sysHandlers[i].arg = 0;
    }
    for (i = 0; i < 32; i++)
        s_sreg[i] = 0;
    s_sysHandlers[0].fn = (CmdFn)_change_addr;
    s_sysHandlers[0].arg = &s_cmd;
    s_sysHandlers[1].fn = (CmdFn)_change_sreg;
    s_sysHandlers[1].arg = &s_cmd;
    EIntr();
    FlushCache(0);
    if (D_STAT & (1 << DMAC_SIF0))
        D_STAT = 1 << DMAC_SIF0;
    if (!(D5_CHCR & 0x100))
        sceSifSetDChain();
    s_dmacHandler = AddDmacHandler(DMAC_SIF0, _sceSifCmdIntrHdlr, 0);
    EnableDmac(DMAC_SIF0);
    s_cmd.iopbuf = (void *)sceSifGetReg(SIF_SYSREG_SUBADDR);
    if (s_cmd.iopbuf) {
        s_initPkt.buffer[0] = (u_int)s_pktbuf;
        sceSifSendCmd(SIF_CMD_CHANGE_SADDR, &s_initPkt, 20, 0, 0, 0);
        return;
    }
    while (!(sceSifGetReg(SIF_REG_SMFLAG) & 0x20000))
        ;
    s_cmd.iopbuf = (void *)sceSifGetReg(SIF_REG_SUBADDR);
    sceSifSetReg(SIF_SYSREG_SUBADDR, (int)s_cmd.iopbuf);
    sceSifSetReg(SIF_SYSREG_MAINADDR, (int)&s_cmd);
    s_initPkt.buffer[0] = (u_int)s_pktbuf;
    s_initPkt.hdr.opt = 0;
    sceSifSendCmd(SIF_CMD_INIT, &s_initPkt, 20, 0, 0, 0);
}

/* 0x0035c598 (56 B) */
void sceSifExitCmd(void)
{
    DisableDmac(DMAC_SIF0);
    RemoveDmacHandler(DMAC_SIF0, s_dmacHandler);
    s_cmdInit = 0;
}

/* 0x0035c5d0 (24 B) the program's own handlers; the old table */
struct CmdHandler *sceSifSetCmdBuffer(struct CmdHandler *h, int n)
{
    struct CmdHandler *old = s_cmd.usr;

    s_cmd.usr = h;
    s_cmd.nusr = n;
    return old;
}

/* 0x0035c5e8 (24 B) the system's handlers */
struct CmdHandler *sceSifSetSysCmdBuffer(struct CmdHandler *h, int n)
{
    struct CmdHandler *old = s_cmd.sys;

    s_cmd.sys = h;
    s_cmd.nsys = n;
    return old;
}

/* 0x0035c600 (48 B) a negative number is a system command */
void sceSifAddCmdHandler(int cid, CmdFn fn, void *arg)
{
    if (cid < 0) {
        s_cmd.sys[cid & 0x7fffffff].fn = fn;
        s_cmd.sys[cid & 0x7fffffff].arg = arg;
    } else {
        s_cmd.usr[cid].fn = fn;
        s_cmd.usr[cid].arg = arg;
    }
}

/* 0x0035c630 (40 B) */
void sceSifRemoveCmdHandler(int cid)
{
    if (cid < 0)
        s_cmd.sys[cid & 0x7fffffff].fn = 0;
    else
        s_cmd.usr[cid].fn = 0;
}

/* 0x0035c658 (312 B) mode 1: from an interrupt handler; 4: write the data back from the cache first */
int _sceSifSendCmd(int cid, int mode, struct CmdHdr *pkt, int size, void *src, void *dst, int dsize)
{
    struct SifDma dma[2];
    int n;

    if ((u_int)(size - 16) > 96)
        return 0;
    n = 0;
    if (dsize > 0) {
        dma[n].data = (u_int)src;
        dma[n].addr = (u_int)dst;
        dma[n].size = dsize;
        dma[n].mode = 0;
        pkt->daddr = (u_int)dst;
        pkt->dsize = dsize;
        n++;
        if (mode & 4)
            sceSifWriteBackDCache(src, dsize);
    } else {
        pkt->dsize = 0;
        pkt->daddr = 0;
    }
    dma[n].data = (u_int)pkt;
    dma[n].addr = (u_int)s_cmd.iopbuf;
    dma[n].size = size;
    pkt->psize = size;
    pkt->cid = cid;
    dma[n].mode = 0x44;
    n++;
    sceSifWriteBackDCache(pkt, size);
    if (mode & 1)
        return isceSifSetDma(dma, n);
    return sceSifSetDma(dma, n);
}

/* 0x0035c790 (64 B) */
int sceSifSendCmd(int cid, void *pkt, int size, void *src, void *dst, int dsize)
{
    return _sceSifSendCmd(cid, 0, pkt, size, src, dst, dsize);
}

/* 0x0035c7d0 (64 B) */
int isceSifSendCmd(int cid, void *pkt, int size, void *src, void *dst, int dsize)
{
    return _sceSifSendCmd(cid, 1, pkt, size, src, dst, dsize);
}

/* 0x0035c810 (296 B) a packet came: copy it, let the next one in, and call its handler */
int _sceSifCmdIntrHdlr(int cause)
{
    union { HwQuad q[7]; volatile struct CmdHdr hdr; } pkt;
    struct CmdData *d = &s_cmd;
    volatile struct CmdHdr *p;
    HwQuad *s;
    CmdFn fn;
    int i, n;

    EIntr();
    p = d->pktbuf;
    n = p->psize;
    if (n == 0)
        return 0;
    p->psize = 0;
    s = (HwQuad *)p;
    n = (n + 15) / 16;
    for (i = 0; i < n; i++)
        pkt.q[i] = *s++;
    isceSifSetDChain();
    if (pkt.hdr.cid < 0) {
        n = pkt.hdr.cid & 0x7fffffff;
        if (n < d->nsys) {
            fn = d->sys[n].fn;
            if (fn)
                fn(&pkt, d->sys[n].arg);
        }
    } else {
        n = pkt.hdr.cid;
        if (n < d->nusr) {
            fn = d->usr[n].fn;
            if (fn)
                fn(&pkt, d->usr[n].arg);
        }
    }
    sync_memory();
    interrupts_on();
    return 0;
}

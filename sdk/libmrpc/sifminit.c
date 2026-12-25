// cc: 2.9+2.96 -O2 -G0
/* libkernl: start of the remote calls for several threads (sifmrpc.c).
   That these two functions were an object of their own is inferred, only from the compiler's flags: sceSifMInitRpc is exact
   with strict aliasing on, the rest of sifmrpc.c with it off. Nothing else in the program shows the border. */
#include "sifmrpc.h"

#define CMD_SET_SREG 0x80000001
#define CMD_M_END 0x80000018

extern int sceSifGetSreg(int i); /* 0x0035c2d0 */
extern void _sceSifMEndHandler(struct MPacket *p, void *arg); /* 0x00363ec8 */

extern int s_mrpcReady; /* 0x004121c0 */
struct MPacket s_mpackets[32]; /* 0x00503000 */
struct MData s_mrpc; /* 0x00503800 */

/* 0x00363d28 (200 B) */
void sceSifMInitRpc(int mode)
{
    struct MPacket *p;

    if (s_mrpcReady == 0) {
        s_mrpcReady = 1;
        DIntr();
        s_mrpc.nTable = 32;
        s_mrpc.table = UNCACHED(s_mpackets);
        s_mrpc.pid = 1;
        s_mrpc.tableNext = 0;
        s_mrpc.serial = 0;
        sceSifAddCmdHandler(CMD_M_END, (CmdFn)_sceSifMEndHandler, &s_mrpc);
        EIntr();
        p = &s_mpackets[1];
        p->rec = 1;
        p->addr = (struct MPacket *)1;
        sceSifSendCmd(CMD_SET_SREG, p, 24, 0, 0, 0);
        while (sceSifGetSreg(1) == 0)
            ;
    }
}

/* 0x00363df0 (16 B) */
void sceSifMExitRpc(void)
{
    s_mrpcReady = 0;
}

// cc: 2.9+2.96 -O2 -G0
/* libdev: state of VU0, VU1 and VIF1, for debugging. Their registers are reached through hw.h. */

#include "../include/hw.h"
#ifndef SDK_PORTABLE
#include "../include/vu0.h"
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#ifndef SDK_PORTABLE
typedef unsigned long u64;
#else
typedef unsigned long long u64;
#endif
typedef HwQuad u128;

typedef union { u64 d[2]; u32 w[4]; u16 h[8]; u128 q; } Quad;

typedef struct { u128 vf[32]; u32 status, mac, clip, r, i, q; u16 vi[16]; } Vu0Cnd;
typedef struct { u128 vf[32]; u32 status, mac, clip, r, i, q, p; u16 vi[16]; } Vu1Cnd;

typedef struct {
    u32 row[4], col[4], mask, code, stat;
    u16 itop, itops, base, ofst, top, tops, mark, num;
    u8 err, cl, wl, mode;
} Vif1Cnd;

extern u128 s_vu0Reset[2];        /* 0x00410850 VIF codes */

/* 0x003501c8 (24 B) */
int sceDevVu0IsBusy(void) { u32 s; VU0_GET(VU0_VPUSTAT, s); return (s & 0xf) == 1; }

/* 0x003501e0 (24 B) */
void sceDevVu0Reset(void) { u32 f; VU0_GET(VU0_FBRST, f); f |= 2; VU0_PUT(VU0_FBRST, f); }

extern int sceDevVu0Sync(void), sceDevVu1Sync(void);
extern u32 sceDevVu0GetTpc(void), sceDevVu1GetTpc(void);
extern void sceDevVu0Exec(u32), sceDevVu1Exec(u32);

/* 0x003501f8 (96 B) 0: it had stopped by itself at a D or T bit of VU0 */
int sceDevVu0Pause(void)
{
    u32 f;
    int done = 0;
    switch (sceDevVu0Sync()) {
    case 1: case 2: break;
    case 4: VU0_GET(VU0_FBRST, f); f |= 1; VU0_PUT(VU0_FBRST, f);    /* and */
    case 0: case 3: done = 1;
    }
    return done;
}

/* 0x00350258 (80 B) */
int sceDevVu0Continue(void)
{
    int done = 0, state = sceDevVu0Sync();
    if (state < 4) {
        if (state > 0) {
            done = 1;
            sceDevVu0Exec(sceDevVu0GetTpc());
        }
    }
    return done;
}

/* 0x003502a8 (48 B) */
void sceDevVu0PutDBit(int on)
{
    u32 f;
    VU0_GET(VU0_FBRST, f);
    if (on == 1) f |= 0x4;
    else f &= ~0x4;
    VU0_PUT(VU0_FBRST, f);
}

/* 0x003502d8 (48 B) */
void sceDevVu0PutTBit(int on)
{
    u32 f;
    VU0_GET(VU0_FBRST, f);
    if (on == 1) f |= 0x8;
    else f &= ~0x8;
    VU0_PUT(VU0_FBRST, f);
}

/* 0x00350308 (16 B) */
int sceDevVu0GetDBit(void) { u32 f; VU0_GET(VU0_FBRST, f); return f >> 2 & 1; }

/* 0x00350318 (16 B) */
int sceDevVu0GetTBit(void) { u32 f; VU0_GET(VU0_FBRST, f); return f >> 3 & 1; }

/* 0x00350328 (64 B) 0: at rest, 1: D bit, 2: T bit, 3: forced break, 4: runs */
int sceDevVu0Sync(void)
{
    u32 s;
    VU0_GET(VU0_VPUSTAT, s);
    if (s & 2) return 1;
    if (s & 4) return 2;
    if (s & 8) return 3;
    if (s & 1) return 4;
    return 0;
}

/* 0x00350368 (16 B) */
void sceDevVu0Exec(u32 addr)
{
    addr &= 0xffff;
#ifndef SDK_PORTABLE
    VU0_PUT(VU0_CMSAR0, addr);
    vcallmsr();
#else
    hwStartVu0(addr);
#endif
}

/* 0x00350378 (16 B) */
u32 sceDevVu0GetTpc(void) { u32 a; VU0_GET(VU0_TPC, a); return a & 0xffff; }

/* 0x00350388 (224 B) */
int sceDevVu0GetCnd(Vu0Cnd *c)
{
    u32 v;
    if (sceDevVu0IsBusy()) return 0;
    VU0_GET_ANY(VU0_STATUS, v); c->status = v;
    VU0_GET_ANY(VU0_MAC, v); c->mac = v;
    VU0_GET_ANY(VU0_CLIP, v); c->clip = v;
    VU0_GET_ANY(VU0_R, v); c->r = v;
    VU0_GET_ANY(VU0_I, v); c->i = v;
    VU0_GET_ANY(VU0_Q, v); c->q = v;
    VU0_GET_ANY(0, v); c->vi[0] = v;
    VU0_GET_ANY(1, v); c->vi[1] = v;
    VU0_GET_ANY(2, v); c->vi[2] = v;
    VU0_GET_ANY(3, v); c->vi[3] = v;
    VU0_GET_ANY(4, v); c->vi[4] = v;
    VU0_GET_ANY(5, v); c->vi[5] = v;
    VU0_GET_ANY(6, v); c->vi[6] = v;
    VU0_GET_ANY(7, v); c->vi[7] = v;
    VU0_GET_ANY(8, v); c->vi[8] = v;
    VU0_GET_ANY(9, v); c->vi[9] = v;
    VU0_GET_ANY(10, v); c->vi[10] = v;
    VU0_GET_ANY(11, v); c->vi[11] = v;
    VU0_GET_ANY(12, v); c->vi[12] = v;
    VU0_GET_ANY(13, v); c->vi[13] = v;
    VU0_GET_ANY(14, v); c->vi[14] = v;
    VU0_GET_ANY(15, v); c->vi[15] = v;
    return 1;
}

/* 0x00350468 (368 B) instruction by instruction: */
int sceDevVu0PutCnd(Vu0Cnd *c)
{
    u128 *vf = c->vf;
    u32 v;
    if (sceDevVu0IsBusy()) return 0;
    VU0_LOAD(0, vf[0]);
    VU0_LOAD(1, vf[1]);
    VU0_LOAD(2, vf[2]);
    VU0_LOAD(3, vf[3]);
    VU0_LOAD(4, vf[4]);
    VU0_LOAD(5, vf[5]);
    VU0_LOAD(6, vf[6]);
    VU0_LOAD(7, vf[7]);
    VU0_LOAD(8, vf[8]);
    VU0_LOAD(9, vf[9]);
    VU0_LOAD(10, vf[10]);
    VU0_LOAD(11, vf[11]);
    VU0_LOAD(12, vf[12]);
    VU0_LOAD(13, vf[13]);
    VU0_LOAD(14, vf[14]);
    VU0_LOAD(15, vf[15]);
    VU0_LOAD(16, vf[16]);
    VU0_LOAD(17, vf[17]);
    VU0_LOAD(18, vf[18]);
    VU0_LOAD(19, vf[19]);
    VU0_LOAD(20, vf[20]);
    VU0_LOAD(21, vf[21]);
    VU0_LOAD(22, vf[22]);
    VU0_LOAD(23, vf[23]);
    VU0_LOAD(24, vf[24]);
    VU0_LOAD(25, vf[25]);
    VU0_LOAD(26, vf[26]);
    VU0_LOAD(27, vf[27]);
    VU0_LOAD(28, vf[28]);
    VU0_LOAD(29, vf[29]);
    VU0_LOAD(30, vf[30]);
    VU0_LOAD(31, vf[31]);
    v = c->status; VU0_PUT(VU0_STATUS, v);
    v = c->mac; VU0_PUT(VU0_MAC, v);
    v = c->clip; VU0_PUT(VU0_CLIP, v);
    v = c->r; VU0_PUT(VU0_R, v);
    v = c->i; VU0_PUT(VU0_I, v);
    v = c->q; VU0_PUT(VU0_Q, v);
    v = c->vi[0]; VU0_PUT(0, v);
    v = c->vi[1]; VU0_PUT(1, v);
    v = c->vi[2]; VU0_PUT(2, v);
    v = c->vi[3]; VU0_PUT(3, v);
    v = c->vi[4]; VU0_PUT(4, v);
    v = c->vi[5]; VU0_PUT(5, v);
    v = c->vi[6]; VU0_PUT(6, v);
    v = c->vi[7]; VU0_PUT(7, v);
    v = c->vi[8]; VU0_PUT(8, v);
    v = c->vi[9]; VU0_PUT(9, v);
    v = c->vi[10]; VU0_PUT(10, v);
    v = c->vi[11]; VU0_PUT(11, v);
    v = c->vi[12]; VU0_PUT(12, v);
    v = c->vi[13]; VU0_PUT(13, v);
    v = c->vi[14]; VU0_PUT(14, v);
    v = c->vi[15]; VU0_PUT(15, v);
    return 1;
}

/* 0x003505d8 (48 B) */
int sceVuCheckBusy(void)
{
    u32 s;
    VU0_GET(VU0_VPUSTAT, s);
    if ((s & 0xf) == 1) return 1;
    if ((s & 0xf00) == 0x100) return 1;
    return 0;
}

/* 0x00350608 (64 B) to a quadword of the memory of VU0; from 0x400 on it holds the registers of VU1 */
void sceVu0MemWriteQ(u16 addr, Quad *from)
{
#ifndef SDK_PORTABLE
    Quad q = *from;
    u32 vi1;                            /* the two registers which it uses are kept */
    u128 vf1;
    VU0_GET_ANY(1, vi1);
    qmfc2_any(vf1, 1);
    qmtc2(q.q, 1);
    VU0_PUT(1, addr);
    vsqi(1, 1);
    VU0_PUT(1, vi1);
    qmtc2(vf1, 1);
#else
    hwWriteVu0Memory(addr, from);
#endif
}

/* 0x00350648 (72 B) */
Quad sceVu0MemReadQ(u16 addr)
{
    Quad q;
#ifndef SDK_PORTABLE
    u32 vi1;
    u128 vf1, v;
    VU0_GET_ANY(1, vi1);
    qmfc2_any(vf1, 1);
    VU0_PUT(1, addr);
    vlqi(1, 1);
    qmfc2(v, 1);
    VU0_PUT(1, vi1);
    qmtc2(vf1, 1);
    q.q = v;
#else
    hwReadVu0Memory(addr, &q);
#endif
    return q;
}

/* 0x00350690 (24 B) */
void sceDevVu1Reset(void) { u32 f; VU0_GET(VU0_FBRST, f); f |= 0x200; VU0_PUT(VU0_FBRST, f); }

/* 0x003506a8 (96 B) 0: it had stopped by itself at a D or T bit of VU1 */
int sceDevVu1Pause(void)
{
    u32 f;
    int done = 0;
    switch (sceDevVu1Sync()) {
    case 1: case 2: break;
    case 4: VU0_GET(VU0_FBRST, f); f |= 0x100; VU0_PUT(VU0_FBRST, f);    /* and */
    case 0: case 3: done = 1;
    }
    return done;
}

/* 0x00350708 (80 B) */
int sceDevVu1Continue(void)
{
    int done = 0, state = sceDevVu1Sync();
    if (state < 4) {
        if (state > 0) {
            done = 1;
            sceDevVu1Exec(sceDevVu1GetTpc());
        }
    }
    return done;
}

/* 0x00350758 (48 B) */
void sceDevVu1PutDBit(int on)
{
    u32 f;
    VU0_GET(VU0_FBRST, f);
    if (on == 1) f |= 0x400;
    else f &= ~0x400;
    VU0_PUT(VU0_FBRST, f);
}

/* 0x00350788 (48 B) */
void sceDevVu1PutTBit(int on)
{
    u32 f;
    VU0_GET(VU0_FBRST, f);
    if (on == 1) f |= 0x800;
    else f &= ~0x800;
    VU0_PUT(VU0_FBRST, f);
}

/* 0x003507b8 (16 B) */
int sceDevVu1GetDBit(void) { u32 f; VU0_GET(VU0_FBRST, f); return f >> 10 & 1; }

/* 0x003507c8 (16 B) */
int sceDevVu1GetTBit(void) { u32 f; VU0_GET(VU0_FBRST, f); return f >> 11 & 1; }

/* 0x003507d8 (72 B) as sceDevVu0Sync */
int sceDevVu1Sync(void)
{
    u32 s;
    int state;
    VU0_GET(VU0_VPUSTAT, s);
    if (s & 0x200) state = 1;
    else if (s & 0x400) state = 2;
    else if (s & 0x800) state = 3;
    else if (s & 0x100) state = 4;
    else state = 0;
    return state;
}

/* 0x00350820 (16 B) */
void sceDevVu1Exec(u32 addr) { addr &= 0xffff; VU0_PUT(VU0_CMSAR1, addr); }

/* 0x00350830 (40 B) */
u32 sceDevVu1GetTpc(void) { return sceVu0MemReadQ(0x43a).h[0]; }

/* 0x00350858 (400 B) */
int sceDevVu1GetCnd(Vu1Cnd *c)
{
    u32 i;
    if (sceVuCheckBusy()) return 0;
    for (i = 0; i < 32; i++) { Quad q = sceVu0MemReadQ(0x400 + i); c->vf[i] = q.q; }
    c->status = sceVu0MemReadQ(0x430).w[0];
    c->mac = sceVu0MemReadQ(0x431).w[0];
    c->clip = sceVu0MemReadQ(0x432).w[0];
    c->r = sceVu0MemReadQ(0x434).w[0];
    c->i = sceVu0MemReadQ(0x435).w[0];
    c->q = sceVu0MemReadQ(0x436).w[0];
    c->p = sceVu0MemReadQ(0x437).w[0];
    for (i = 0; i < 16; i++) c->vi[i] = sceVu0MemReadQ(0x420 + i).h[0];
    return 1;
}

/* 0x003509e8 (328 B) */
int sceDevVu1PutCnd(Vu1Cnd *c)
{
    u32 i;
    Quad q;
    if (sceVuCheckBusy()) return 0;
    for (i = 0; i < 32; i++) {
        q.q = c->vf[i];
        sceVu0MemWriteQ(0x400 + i, &q);
    }
    QUAD_CLEAR(q.q);
    q.d[0] = c->status;
    sceVu0MemWriteQ(0x430, &q);
    q.d[0] = c->mac;
    sceVu0MemWriteQ(0x431, &q);
    q.d[0] = c->clip;
    sceVu0MemWriteQ(0x432, &q);
    q.d[0] = c->r;
    sceVu0MemWriteQ(0x434, &q);
    q.d[0] = c->i;
    sceVu0MemWriteQ(0x435, &q);
    q.d[0] = c->q;
    sceVu0MemWriteQ(0x436, &q);
    q.d[0] = c->p;
    sceVu0MemWriteQ(0x437, &q);
    for (i = 0; i < 16; i++) {
        q.d[0] = c->vi[i];
        sceVu0MemWriteQ(0x420 + i, &q);
    }
    return 1;
}

/* 0x00350b30 (40 B) */
void sceDevVif1Reset(void)
{
    HW_WRITE32(VIF1_FBRST, 1);
    HW_WRITE32(VIF1_ERR, 6);
}

extern int sceDevVif1Sync(void);

/* 0x00350b58 (104 B) mode 0: at once, 1: after the current VIF code */
int sceDevVif1Pause(int mode)
{
    int state = sceDevVif1Sync();
    if (state == 0) return 0;
    if (state == 1) return 0;
    if (mode == 0) HW_WRITE32(VIF1_FBRST, 2);
    else if (mode == 1) HW_WRITE32(VIF1_FBRST, 4);
    return 1;
}

/* 0x00350bc0 (64 B) */
int sceDevVif1Continue(void)
{
    if (sceDevVif1Sync() != 1) return 0;
    HW_WRITE32(VIF1_FBRST, 8);
    return 1;
}

/* 0x00350c00 (32 B) */
int sceDevVif1PutErr(int interrupt, int tag, int code) { u32 v = interrupt | tag << 1 | code << 2; HW_WRITE32(VIF1_ERR, v); return v; }

/* 0x00350c20 (16 B) */
u32 sceDevVif1GetErr(void) { return HW_READ32(VIF1_ERR); }

/* 0x00350c30 (80 B) 0: at rest, 1: stopped, 2: waits for the VU, 3: error, 4: runs */
int sceDevVif1Sync(void)
{
    u32 s = HW_READ32(VIF1_STAT);
    if (!(s & 3)) return 0;
    if (s & 0x700) return 1;
    if (s & 0xc) return 2;
    if (s & 0x3000) return 3;
    return 4;
}

/* 0x00350c80 (472 B) */
int sceDevVif1GetCnd(Vif1Cnd *c)
{
    u32 cycle = HW_READ32(VIF1_CYCLE);
    if ((u32)sceDevVif1Sync() >= 2) return 0;
    c->row[0] = HW_READ32(VIF1_ROW0);
    c->row[1] = HW_READ32(VIF1_ROW1);
    c->row[2] = HW_READ32(VIF1_ROW2);
    c->row[3] = HW_READ32(VIF1_ROW3);
    c->col[0] = HW_READ32(VIF1_COL0);
    c->col[1] = HW_READ32(VIF1_COL1);
    c->col[2] = HW_READ32(VIF1_COL2);
    c->col[3] = HW_READ32(VIF1_COL3);
    c->mask = HW_READ32(VIF1_MASK);
    c->code = HW_READ32(VIF1_CODE);
    c->stat = HW_READ32(VIF1_STAT);
    c->itop = HW_READ32(VIF1_ITOP);
    c->itops = HW_READ32(VIF1_ITOPS);
    c->base = HW_READ32(VIF1_BASE);
    c->ofst = HW_READ32(VIF1_OFST);
    c->top = HW_READ32(VIF1_TOP);
    c->tops = HW_READ32(VIF1_TOPS);
    c->mark = HW_READ32(VIF1_MARK);
    c->num = HW_READ32(VIF1_NUM);
    c->err = HW_READ32(VIF1_ERR);
    c->cl = cycle;
    c->wl = cycle >> 8;
    c->mode = HW_READ32(VIF1_MODE);
    return 1;
}

/* 0x00350e58 (96 B) quadwords written before the fifo was full */
int sceDevVif1PutFifo(u128 *data, int count)
{
    int n = 0;
    while (count--) {
        if (HW_READ32(VIF1_STAT) & VIF1_STAT_FIFO_FULL) return n;
        HW_WRITE128(VIF1_FIFO, *data);
        data++;
        n++;
    }
    return n;
}

/* 0x00350eb8 (96 B) quadwords read before the fifo was empty */
int sceDevVif1GetFifo(u128 *data, int count)
{
    int n = 0;
    while (count--) {
        if (!(HW_READ32(VIF1_STAT) & 0x1f000000)) return n;
        *data++ = HW_READ128(VIF1_FIFO);
        n++;
    }
    return n;
}

/* 0x00351c00 (96 B) instruction by instruction: VIF0 and VU0 */
void sceVpu0Reset(void)
{
#ifndef SDK_PORTABLE
    register u32 fbrst __asm__ ("$8");
#else
    u32 fbrst;
#endif
    HW_WRITE32(VIF0_MARK, 0);
    HW_WRITE32(VIF0_ERR, 0);
    HW_WRITE32(VIF0_FBRST, 1);
    VU0_SET_BITS(VU0_FBRST, 2, fbrst);
    sync_pipeline();
    HW_WRITE128(VIF0_FIFO, s_vu0Reset[0]);
    HW_WRITE128(VIF0_FIFO, s_vu0Reset[1]);
}

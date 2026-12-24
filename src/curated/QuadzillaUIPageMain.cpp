/* QuadzillaUIPageMain - 4 funcs (main UI page: profile-load + setup)
 * globals: DAT_00404818 (cfg: +0x298 event-screen (+0x10 flag), +0x2c8
 *     profile-page, +0x2d0 (extra)); pools: FUN-0036fa00/0036fb98/00370160
 *     (sound-queue/stats), FUN-002f58d0/002f5b90/002f5ce0/002f65b0/002f65e0/
 *     002f76e0 (UI-layer)
 * helpers: FUN_0025be60/0025c090 (QuadzillaUIPage base), QuadzillaUIPages_
 *     internal_0025c1a0, FUN_00151e10, FUN_00103e70 free
 * vtable: 0x45cf30
 */

/* 00265620 (376B) OnOpen (page+0x514 = 1; profile-fade FUN-002f58d0 (5, 0);
     FUN-002f5b90 snapshot; FUN-0036fa00 stat-queue; FUN-002f65e0 fade-args
     (page+4/0xc persists); vptr+0xc4 (0x3c,1,1); FUN-002f5ce0 -> **page;
     page+0x610=1; FUN-002f65b0 -> page+8; event-screen+0x10=1; copy save-name:
     FUN-0036fb98 (len<=8) + FUN-00370160 into page+0x67b; page+0x6a8 =
     [save+0x12]; FUN-002f76e0 page+0x6bc extras) */
void QuadzillaUIPageMain::OnOpen(u64 self) { }
/* 002657a0 (60B) ctor (FUN_0025be60 base; vtable 0x45cf30; obj+0x3e4 = 1) */
QuadzillaUIPageMain::QuadzillaUIPageMain() { }
/* 002657e0 (96B) dtor (vtable; FUN_0025c090 base) */
long QuadzillaUIPageMain::~QuadzillaUIPageMain(short free) { }
/* 00265850 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN_0025d700
     (0x433a60); FUN_00151e10 (obj+0x414, 0)) */
u64 QuadzillaUIPageMain::OnSwitch(u64 self) { }

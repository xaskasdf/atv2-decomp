/* QuadzillaUIPageAttract - 7 funcs (attract/solo mode-select page)
 * globals: DAT_00404818 (cfg: +0x298 event-screen (+0x7d8 in-event flag,
 *     +0x7da busy), +0x2c8 mode-page, +0x2e4 profile-ctx (+0x60 mode, +
 *     0x304 slots)); page: +0x428 (widget-idx), +0x42c/0x55c pages (0x544 event-
 *     screen, +0x79c, +0x1a11/0x1a0c badge +0xa11, +0x55c = 0x568 (0x41f00000
 *     free gate)), +0x560 busy, +0x264 player-obj, +0x550 idle
 * tables: 0x4a7d50 (stat-bar), 0x433a60 name, 0x433ad8/0x433ac0 (trigger-scan)
 *     0x433af0/0x433b08 (alt names)
 * helpers: FUN_00234130/002344e0/00234210/00234110 (UIWidgets base), FUN_0025ba
 *     00/0025be60/0025c090/0025c510/0025c750/0025c680/0025c1a0/0025d430/0025d700
 *     /0025d950/0025da30/00264700/00264740/0024740 (UIWidget-page base), FUN_
 *     001df8f0/001df710 (QuadGame-harvest), FUN_002f58d0/002f65b0/002f5ce0/
 *     002f65e0/002f76e0/002f5b90 (UI-page-fade), FUN_002f68e0/002f69c0 (mode-
 *     page-select), FUN_0021e960 (mgr-tasks), FUN_00189bf0 (set-label), FUN_
 *     003030a0/003031a0/003033e0 (profile-pool), FUN_00309100 (audio-harvest),
 *     FUN_00317330/003171f0/00317290 (solo/load asset), FUN_0039e778 (auth),
 *     FUN_00151e10 (page-sfx), SignalSema/WaitSema (uRam004aec30/004aec40),
 *     FUN_001df8f0, FUN-00103e70 free
 * vtable: 0x45cc30
 */

/* 00266d80 (96B) dtor (vtable 0x45cc30; FUN_0025c090 base) */
long QuadzillaUIPageAttract::~QuadzillaUIPageAttract(short free) { }
/* 00266de0 (148B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; mode-2e4 ==1:
     0x433ad8 else 0x433ac0 mode-page + page+0x560=0; FUN-00151e10 (0x414, 0);
     FUN-003030a0 (0x41f00000, page+0x568) fade) */
u64 QuadzillaUIPageAttract::OnSwitch(u64 self) { }
/* 00266e80 (544B) OnOpenAnim (event-screen +0x5c8/0x5c4 stat-bar; if in-event
     mask: page+0x1a11 = 0xff; fade-profile-0x60 check; FUN-0021e960 (game-
     label?) else if page+0x79c (waiting-solo): fade-arg; walk widgets: labels
     0x433af0/0x433b08; widget-10/0xb: vptr+0x84/0x8c/0x18 show-lists; FUN-0025d
     430 page-refresh) */
void QuadzillaUIPageAttract::OnOpenAnim(u64 self) { }
/* 002670a0 (1272B) OnMenu (mode-select redir: widget-0x24 with vptr+0xf0 / 0x30/
     0x31 key-0x2a -> FUN-00267ad0; in-event-mode-2e4:false funnel page-fade;
     widget-0x34: vptr+0xec (0x34,3,0, **0x264, 1) or event-screen+0x6c5 = 1 +
     vptr+0xc8; else widget-0x34/0x2a: 0x42c translate; widget-0x34: multi-string
     or FUN-002f58d0 (tbl-0x33, mode 3/2/1-arg by widget-1..4) vptr+0xc4 (6,1,1)
     or page+0x560 = 1 + +0x564 = mode-1/2/3; page+0x1a11 = mode; page+0x1a0c =
     1; else page+0x3e0 = 0; FUN-0025c510 base) */
u64 QuadzillaUIPageAttract::OnMenu(u64 self, long p2, long p3) { }
/* 002675a0 (348B) OnSubSelect (page+0x79c == 0: fade; mode-page-arg+4 key (8/7
     0x26/0x25): page+0x1a11 |= arg+0x14 & 0x1f; widget-mode 0x14-low-3 (0x14 &
     0x1f) sets mode-page 3/2/1; FUN-002f68e0 (mode-page, arg+0x14); page+0x1a0c
     = 1; FUN-0025c510; FUN-0025da30 base) */
u64 QuadzillaUIPageAttract::OnSubSelect(u64 self, u64 p2) { }
/* 00267700 (268B) OnConfirmResult (page+0x79c == 0 and page+0x1a11 mode 1..3:
     uRam004b7e34 = 7; bRam004b7e36 bits (param-2/arg-3); FUN-002f69c0 (mode-
     page, 0x4b7e44); FUN-00309100 (page+0x784, -1, 0x50); if arg-2 and mode-
     page-0x60 == 1: FUN-0039e778 auth) */
u32 QuadzillaUIPageAttract::OnConfirmResult(int self, long p2, byte p3) { }
/* 00267810 (692B) OnTick (in-event + 2e4 present: mode-0x60 case 1/2:
     walk page+0x560 mode-1/2/3 sequencer: FUN-00317330 (uRam004b7e68, 0x30a310)
     page+0x560 = 2 / 7; or FUN-003171f0 (uRam004b7e68, page+0x564, 0x30a200)
     + FUN-00317290 (uRam004b7e68, 1 or 2 by cfg+0x304, 0x30a200) -> page+0x560
     = 4 or 7; mode-5: vptr+0xc4 (0xb, 1, 1) + page+0x560 = 6 + SemaSignal signal
     (uRam004aec30/40) unless event-screen+0x7da busy; mode-2 case 1: iRam-
     004b7e78+0x74 = page+0x564 + vptr+0xc4 (0x3a, 1, 1) + page+0x560 = 6 +
     signal-wait; mode-0 if page+0x79c == 0: FUN-003031a0 walk page+0x568 fade:
     FUN-003033e0 loaded: FUN-00234110 + vptr+0xec (0x31, 4, 0, obj, 1);
     FUN-0025c750 base) */
void QuadzillaUIPageAttract::OnTick(u32 self, u64 p2) { }
/* 002-aux: find fallback for FUN_00267ad0 (skip for now) */

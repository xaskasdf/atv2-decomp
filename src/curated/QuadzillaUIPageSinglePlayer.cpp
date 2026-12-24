/* QuadzillaUIPageSinglePlayer - 8 funcs (solo-player sub-select page)
 * tables: 0x433a70 (page-id)
 * events: page+0x248 widget, +0x264 player-obj vptr, +0x42c sound-id,
 *     +0x55c profile (0x544 event-screen +0x6c5 +0x6c7, +0x7d8, +0x79c, +0x7db),
 *     +0x550 idle, +0x560/0x554 seq
 * helpers: FUN_00234130/00234110/00234210/002344e0/00231e80/002313e0/00232230/
 *     002321c0/00232310/00232400 (UIWidgets base), FUN_00264700/00264740 (page
 *     -select base), FUN-00255180 (sfx), FUN-00233ae0, FUN-002f58d0 (mode-harv),
 *     FUN-001df710 (QuadGame-harvest), FUN-00314410 (hard-state), QuadzillaUI-
 *     Pages_internal_0025c1a0, FUN-0025be60/0025c090/0025c510/0025c750/0025c680
 *     (QuadzillaUIPage base), FUN-00151e10, FUN-00103e70 free
 * vtable: 0x45ce30
 */

/* 00265b70 (60B) ctor (FUN_0025be60 base; vtable 0x45ce30 at obj+8;
     obj+0x3e4 = 1) */
QuadzillaUIPageSinglePlayer::QuadzillaUIPageSinglePlayer() { }
/* 00265bb0 (96B) dtor (vtable; FUN_0025c090 base) */
long QuadzillaUIPageSinglePlayer::~QuadzillaUIPageSinglePlayer(short free) { }
/* 00265c10 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN_0025d700
     (0x433a70); FUN_00151e10 (0x414, 0)) */
u64 QuadzillaUIPageSinglePlayer::OnSwitch(u64 self) { }
/* 00265c60 (880B) OnMenuRefresh (FUN-0025d430 refresh; page+0x560 seq = 1,
     +0x564 = -1; walk 4-settings availability (cfg+4 + 0x10 + vptr+0x48):
     if busy page+0x560 = 0; if available: FUN-00234130 (1-id) widget-fetch:
     FUN-002313e0 (0); slot-2 (FUN-00231e80): FUN-00232400 (0), FUN-00232230;
     page+0x564 = 100; FUN-0021e960 (profile-obj); if page+0x55c +0x7db: clear
     + vptr+0xec (0x24, 4, 0, **0x264, 1); profile-ctx modes 1/2: widget-2/3
     (FUN-002313e0, FUN-00231e80->_slot FUN-00232400 (0)/FUN-00232230); mode-0:
     widget-4/5 same) */
void QuadzillaUIPageSinglePlayer::OnMenuRefresh(u64 self) { }
/* 00265fd0 (988B) OnMenu (idle + p2==0: player-id = **0x264; by key:
     0x26/0x25 -> page+0x3e0 = 1; 0x29: if widget-both (page+0x248): vptr+0xc8
     (1) + page+0x37c = 0 + 0x3e0 = 1; 0x2a: if same: vptr+0xf0 + FUN-00233ae0
     + 0x3e0 = 0 + FUN-00255180 (cfg+0x2ac, 2, 0); else page+0x3e0 = 1 and by
     widget-idx: 4/5: if event-screen +0x6c7 set-or-empty: vptr+0xec (0x15, 4, 0,
     1, 1) error-return; else +0x6c5 = 0, QuadGame-001df710 (1 or 2), FUN-0025
     5180 (cfg+0x2ac, 5, 0), vptr+0xc4 (0xc, 1, 1); 3/2: +0x7d8 = 1 (in-event),
     +0x79c = 0/1 (mode), +0x6c5 = 0, QuadGame-001df710 (0), FUN-00314410
     (uRam004b7e60, 0), FUN-00255180 (cfg+0x2ac, 5, 0), vptr+0xc4 (0x38, 1, 1);
     1: +0x7d8 = 0, vptr+0xc4 (4, 1, 1); else page+0x3e0 = 0; FUN-0025c510
     base) */
void QuadzillaUIPageSinglePlayer::OnMenu(u64 self, long p2, long p3) { }
/* 002663b0 (104B) OnMenuEnd (page+0x564 != -1: widget-fetch 1-idx-3 via FUN-
     00234210 vptr+0xac (page+0x564); page+0x564 = -1; FUN-0025c680 base) */
void QuadzillaUIPageSinglePlayer::OnMenuEnd(u64 self) { }
/* 00266420 (212B) OnMenuState (FUN-00264700 base; page+0x560 seq: arg-3 == 0:
     slot-1 FUN-00232230 spread; else page+0x560 = 0 + FUN-00232400 (1) +
     FUN-002321c0 + FUN-00232310 + page+0x564 = 0xff) */
void QuadzillaUIPageSinglePlayer::OnMenuState(u64 self, u64 p2, long p3) { }
/* 00266500 (292B) OnMenuSel (FUN-00264740 base; arg-3 != 0: walk 4-settings
     availability; if *(page+0x24c sub-obj +0x3c) == 1: FUN-002313e0 (0); slot-1
     FUN-00232400 (0) / FUN-00232230; page+0x564 = 100) */
void QuadzillaUIPageSinglePlayer::OnMenuSel(u64 self, u64 p2, int p3) { }

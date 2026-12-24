/* QuadzillaUIPageMultiATVRiderSelect - 32 funcs (multi-player ATV/rider select)
 * globals: DAT_00404818 (cfg: +0x2ac sfx, +0x2cc ATV-store (FUN-002f6d70/002f6
     ca0/002f6c60/002f6c20 walker), +0x2d0 gear-store (FUN-002f7760/002f7850/
     002f7820), +0x55c profile (0x1a0f-0x1a12 modes, 0x544 event-screen locks
     +0x590-0x5c8/0x5cd)); page: +0x234 sub-ctx, +0x264 player-obj, +0x248 widget,
 *     +0x3e0/0x42c/0x428 slots, +0x550 idle, +0xa84-0xa8c (4x rider-locked flags
 *     stride 0x78), +0xc6c (4x ATV-idx), +0xcb0 (4x gear-idx), rows +0x570-0x5xx
 * tables: 0x433c88/0x433f80/0x433f88 (header-labels), 0x433ff0 (%d,%d)
 * helpers: FUN-0025be60/0025c510/0025c750/0025d430/0025c1a0/0025d700 (p), FUN_
 *     00233ae0/00233ca0/00233ce0/00233f60/00233f00 (mode-slots), FUN-00234130/
 *     00234110/00234210/00234270/002344e0/00231e80 (widget-hub), FUN-00189bf0,
 *     FUN-00255180 (sfx), FUN-00151e10, FUN-002baf0 (rider-refresh), FUN-002f6c
 *     20-002f6d70 (ATV-store), FUN-002f7760-002f7850 (gear-store), FUN-001039d0/
 *     00103f20/00103e70 (alloc/free), FUN-0036fa00/0036fb98/0036cb20 (strings)
 * vtable: (page-obj +8 vptr+0xa0/0xa8/0x8c/0x104/0xc4/0xc8/0xf0; widget vptr+
 *     0x30/0x48/0x4c/0x10)
 */

/* 0027c7a0 (616B) CycleSel (by FUN-00234130 mode: 7/9/0xb/0xc/0xf/0x10: toggle
     f+0xcb0 [arg-2] 1<->2 + FUN-0027baf0 refresh; 0xd: rider-idx cycle (f+0xcb0
     --, wrap 3, search f+0xa84-locked riders backwards); 0xe: ATV-idx cycle
     (f+0xcb0--, wrap, search f+0xa8c via f+0xc6c-idx * 0x78 stride)) */
void QuadzillaUIPageMultiATVRiderSelect::CycleSel_0027c7a0(u64 self, u64 p2) { }
/* 0027ca10 (640B) CycleSelDir (mirror with opposite direction per-mode) */
void QuadzillaUIPageMultiATVRiderSelect::CycleSelDir_0027ca10(u64 self, u64 p2) { }
/* 0027cc90 (84B) RefreshHeader-lite (labels + preview) */
void QuadzillaUIPageMultiATVRiderSelect::HeaderLite_0027cc90(u64 self) { }
/* 0027ccf0 (1220B) RowsRefresh (walk 4-player rows: labels + locks (f+0xa84/
     0xa8c) + vptr-anim per-slot) */
void QuadzillaUIPageMultiATVRiderSelect::RowsRefresh_0027ccf0(u64 self) { }
/* 0027d1c0 (132B) RefreshHeader (FUN-1039d0 (0x433ff0, f+0x7a8/0x7ac) + labels) */
void QuadzillaUIPageMultiATVRiderSelect::RefreshHeader_0027d1c0(u64 self) { }
/* 0027d250 (164B) OnSelAnim (accept-highlight per-slot) */
void QuadzillaUIPageMultiATVRiderSelect::OnSelAnim_0027d250(u64 self) { }
/* 0027d300 (2460B) OnMenu (main key-dispatch: dpad (FUN-0027c7a0/0027ca10 cycles),
     lb/rb tab-switch, select (FUN-00255180 sfx + commit via FUN-00233ce0 + save-
     check), back vptr+0xc8 (1)) */
void QuadzillaUIPageMultiATVRiderSelect::OnMenu_0027d300(u64 self, long p2, u64 p3) { }
/* 0027dca0 (244B) OnConfirmResult (widget anim confirm) */
void QuadzillaUIPageMultiATVRiderSelect::OnConfirmResult_0027dca0(u64 self) { }
/* 0027dda0 (1164B) RiderRowsRefresh (walk rider rows (f+0xa84 stride 0x78):
     FUN-002f7760 labels + locks + FUN-00233ce0 args) */
void QuadzillaUIPageMultiATVRiderSelect::RiderRows_0027dda0(u64 self) { }
/* 0027e230 (304B) ModeRefresh (per-profile-0x1a0f mode widget-show/hide) */
void QuadzillaUIPageMultiATVRiderSelect::ModeRefresh_0027e230(u64 self) { }
/* 0027e360 (1052B) ATVRowsRefresh-a (walk ATV rows for slot-1) */
void QuadzillaUIPageMultiATVRiderSelect::ATVRowsA_0027e360(u64 self) { }
/* 0027e780 (1004B) ATVRowsRefresh-b (mirror slot-2) */
void QuadzillaUIPageMultiATVRiderSelect::ATVRowsB_0027e780(u64 self) { }
/* 0027eb70 (112B) RefreshHeader-lite2 (small label-refresh) */
void QuadzillaUIPageMultiATVRiderSelect::HeaderLite2_0027eb70(u64 self) { }
/* 0027ebe0 (1052B) GearRowsRefresh-a (walk gear rows slot-1 (FUN-002f7760)) */
void QuadzillaUIPageMultiATVRiderSelect::GearRowsA_0027ebe0(u64 self) { }
/* 0027f000 (876B) GearRowsRefresh-b (mirror) */
void QuadzillaUIPageMultiATVRiderSelect::GearRowsB_0027f000(u64 self) { }
/* 0027f370 (576B) PreviewRefresh (preview-model config per-slot (vptr+0x88/0x8c/
     0x84 anim + cam-args)) */
void QuadzillaUIPageMultiATVRiderSelect::PreviewRefresh_0027f370(u64 self) { }
/* 0027f5b0 (236B) OnTick-lite (preview-rotate tick) */
void QuadzillaUIPageMultiATVRiderSelect::TickLite_0027f5b0(u64 self) { }
/* 0027f6a0 (1016B) CommitSlot (commit rider+ATV+gear for slot: lock-checks +
     FUN-00233ce0 + save-path) */
void QuadzillaUIPageMultiATVRiderSelect::CommitSlot_0027f6a0(u64 self) { }
/* 0027faa0 (928B) StandingsRowRefresh (lobby-standings rows per-slot) */
void QuadzillaUIPageMultiATVRiderSelect::StandingsRow_0027faa0(u64 self) { }
/* 0027fe40 (340B) OnSelAnim-2 (accept-highlight variant) */
void QuadzillaUIPageMultiATVRiderSelect::OnSelAnim2_0027fe40(u64 self) { }
/* 0027ffa0 (584B) OnFadeInit (per-slot fade-args init) */
void QuadzillaUIPageMultiATVRiderSelect::OnFadeInit_0027ffa0(u64 self, u64 p2, long p3) { }
/* 002801f0 (728B) ReadyCheckRefresh (ready-state per-slot: FUN-00233ce0 (1/2-
     states) + labels) */
void QuadzillaUIPageMultiATVRiderSelect::ReadyRefresh_002801f0(u64 self) { }
/* 002804d0 (256B) TexPrep (gear/ATV tex-pair fetch (FUN-002f7820 + mesh-table)) */
void QuadzillaUIPageMultiATVRiderSelect::TexPrep_002804d0(u64 self, u64 p2) { }
/* 002805d0 (156B) RefreshHeader-lite3 (small) */
void QuadzillaUIPageMultiATVRiderSelect::HeaderLite3_002805d0(u64 self) { }
/* 00280670 (368B) OnMenuEnd (FUN-0025c680-style sync) */
void QuadzillaUIPageMultiATVRiderSelect::OnMenuEnd_00280670(u64 self) { }
/* 002807e0 (60B) OnLeave (mgr-release hooks) */
void QuadzillaUIPageMultiATVRiderSelect::OnLeave_002807e0(u64 self) { }
/* 00280820 (124B) OnSwitch-lite (page-id + FUN-00151e10) */
u64 QuadzillaUIPageMultiATVRiderSelect::OnSwitchLite_00280820(u64 self) { }
/* 002808a0 (76B) OnSelAnim-3 (small) */
void QuadzillaUIPageMultiATVRiderSelect::OnSelAnim3_002808a0(u64 self) { }
/* 002808f0 (188B) TickLite2 (timer/anim tick) */
void QuadzillaUIPageMultiATVRiderSelect::TickLite2_002808f0(u64 self) { }
/* 002809b0 (1480B) OnOpen (FUN-0025d430; per-slot rows init + locks + preview
     + FUN-00233ce0 modes + fade) */
void QuadzillaUIPageMultiATVRiderSelect::OnOpen_002809b0(u64 self) { }
/* 002817a0 (448B) OnConfirmCommit (final commit-all + page-fwd) */
void QuadzillaUIPageMultiATVRiderSelect::CommitAll_002817a0(u64 self) { }
/* 00281960 (1128B) StandingsCommitShared (shared standings/ready refresh with
     save-checks + vptr+0xec (100, 2, 0, player-obj) availability) */
void QuadzillaUIPageMultiATVRiderSelect::StandingsShared_00281960(u64 self) { }

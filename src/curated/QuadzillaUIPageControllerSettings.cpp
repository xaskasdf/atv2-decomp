/* QuadzillaUIPageControllerSettings - 10 funcs (controller-settings editor)
 * globals: DAT_00404818 (cfg: +0x2e0 settings-obj (+0x44 vptr+0x8c rows-mode,
 *     +0x30 modes), page+0x1a0f sel-controller); page: +0x234 sub-ctx, +0x264
 *     player-obj, +0x248 widget, +0x3e0 dirty, +0x560/0x564 page/rows-args,
 *     +0x568 = 0x437f0000 (max-dist), +0x56c = -1.0 (timer), +0x568/0 x5a8 row-idx
 *     table, +0x578 arr, +0x57c count, +0x580/0x584 (2-idx bounce), +0x588-5a4
 *     rows-arr, +0x5b0, +0x59c = -1
 * tables: 0x4346f0 (page-id), 0x434700 (tag-str), 0x434720 (arg), 0x434740,
 *     0x430c60/0x3791-0x37a0 (alloc-tags), 0x433aa8 (?)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c1a0/0025d700/0025d430 (p), FUN_
 *     00234110/00234210/00234270/002344e0 (widget-hub), FUN-00233ae0 (mode-sel),
 *     FUN-002b47f0/002b48b0 (PSX-screen-obj), PSXScreenObjects_internal_002b4920,
 *     TextScroller_internal_00340220, FUN-00340050 (TextScroller ctor), FUN_
 *     002876a0/00287980/002883e0/00288430/00288ec0/002883b4/00289490 (page-hub),
 *     fun-00288ec0 (hub-fetch), fun-soultree_internal_00168080, fun-00168180/
 *     00169750/00166950/00166970/00165c40/00165c50/00165c55 (base), FUN-00105fa
 *     0, FUN-00165800/00168100 (set), FUN-00165c40/00166180, FUN-00103e30/
 *     00103d80/00103f20/00103e70 (alloc/free), FUN-00376c30 + FUN-0036e77xx/
 *     0036e7a0 (clock-seed / FUN-00168180-stubs: REG_RCNT0-clock * 0.00173611
 *     11) etc
 * vtable: 0x45c010 (freepg-arg)
 */

/* 002874d0 (152B) ctor (FUN-0025be60 base; vtable 0x45c010 at obj+8; obj+0x560/
     0x564 = 0; +0x56c = -1.0; +0x570 = 1; +0x568 = 0x437f0000; +0x578-0x59c
     rows/cnt = 0 (rows obj +0x59c = -1); +0x574 = 0) */
QuadzillaUIPageControllerSettings::QuadzillaUIPageControllerSettings() { }
/* 00287570 (292B) dtor (vtable; settings-obj +0x44 vptr+0x8c (0x3f19999a -mode);
     release f+0x578 arr (arr-0x10 base FUN-00103f20); f+0x564 screen-obj FUN_
     002b48b0; f+0x5b0 ptr-free; FUN-0025c090 base; free-arg) */
QuadzillaUIPageControllerSettings::~QuadzillaUIPageControllerSettings(short free) { }
/* 002879f0 (44B) OnRefresh (FUN_00288ec0 hub-fetch; FUN-0025d430 base) */
void QuadzillaUIPageControllerSettings::OnRefresh_002879f0(u64 self) { }
/* 00287a20 (552B) OnMenu - misc-args ... */
void QuadzillaUIPageControllerSettings::OnMenuSel_00287a20(int self, int p2) { }
/* 00287c50 (548B) OnFetch2 .. (walk row-len FUN-002f65b0-arg) */
void QuadzillaUIPageControllerSettings::OnMenu_00287c50(u64 self, u64 p2, long p3) { }
/* 002883e0 (72B) SheetReset (obj f+0x564 -> +0x10 = short f+0x568; FUN-002b4
     bd0 (screen-object); FUN-0025c680 base-refresh) */
void QuadzillaUIPageControllerSettings::OnSheetReset_002883e0(u64 self) { }
/* 00288430 (84B) ReleaseWidgets (walk 5-rows (f+0x588 + i*4): FUN-00168180
     -release) */
void QuadzillaUIPageControllerSettings::ReleaseWidgets_00288430(int self) { }
/* 00288ec0 (1484B) Hub-refresh-bounce (fun-clock: iRam-00461748-lazy (FUN-00376
     c30 + FUN-0036e788 / 60s-1680h); f+0x57c-row-rand-select (FUN-0036e7a0 *
     4.656613e-10, bounce pct -> count mode walk (sampler bounce f+0x580 and f+
     0x584 by >= 12 or 5.0); sub-ctx +0x30 fetch; FUN-00166950/00168180/00166970
     (row-fetch + met-row-release); f+0x578-row-arg fetch (f+0x14/0x18/0x10/0x1c
     vecs); VU0: grid-matrix 3x3 _lqc2-of-arg-arg + _sqc2-clear-sqc2-vfo +
     _vopmula/_vopmsub (auStack 4x-3x-vec) + paul-barry-arg-_vrsqrt + _vsub +
     _vaddbc-mul-table-4x-2x-args (2)# in-fan-char; walk FUN-00165c40 (grid);
     soultree_internal_00168080 (row-arg, f+0x168, 2); f+0x570 = 1; f+0x56c = 1.
     5 (0x3fc00000); f+0x584/0x580 = new-bounce-args) */
void QuadzillaUIPageControllerSettings::HubRefresh_00288ec0(int self) { }
/* 00289490 (128B) OnMenu2 (p2 == 0 idle and key-0x29: vptr+0xc8 (1); page+0x3e0
     = 1; FUN-0025c510 base) */
void QuadzillaUIPageControllerSettings::OnMenu_00289490(u64 self, long p2, long p3) { }
/* 002876a0 (464B) QuadzillaUIPages_internal_002876a0 shared (QuadzillaUIPages_
     internal_0025c1a0; FUN-0025d700 (0x4346f0); page+900 = 0; alloc 0xc0 (0x430
     c60/0x3791) -> FUN_00340050 (TextScroller) -> f+0x560; TextScroller_
     internal_00340220 (f+0x560, 0x434700 tag-arg); FUN-00105fa0 (f+0x560, -1);
     page+0x574 = scroller+0x98 + 0.5; alloc 0x4c (0x430c60/0x3796) -> FUN-002b4
     7f0 -> f+0x564 screen-obj; PSXScreenObjects_internal_002b4920 (0, 0, 0x434
     720-arg-tag); screen-obj +0x1c/0x20/0x24/0x28 = 0x42fa0000/0x42fe0000/0/
     0x40000000; +0x40 bit0 = 1; screen-obj +8/0xc = 0x44200000/0x43e00000;
     screen-obj +0 = 0, +0x10 = short page+0x568; QuadzillaUIPages_internal_
     00288490 (0x434740); alloc 0x14 (0x430c60/0x37a0): puVar3 = 0/0 x40-
     0x407-0xff7f-0x3f; f+0x5b0 = stack-arg; settings-obj +0x44 vptr+0xa0 (1)) */
QuadzillaUIPages_internal_002876a0(u64 self) { }

/* QuadzillaUIPageProfileView_ProStunt - 37 funcs (pro-stunt profile-view pages
 * + QuadzillaUIPageProfileView base + pro-stunt/trick-track variants)
 * globals: DAT_00404818 (cfg: +0x2c8 fs-obj (FUN-002f5980/002f5a60/002f59e0/
 *     002f5af0/002f65b0/002f5c10/002f5c30/002f5c90 walker), +0x2cc ATV-store
 *     (FUN-002f6c20/002f6c60/002f6d70/002f6d80/002f6ca0/002f6cf0/002f73d0/
 *     002f76a0), +0x2ac sfx, +0x55c profile (0x544 event-screen: +0x5d0/0x5d0
 *     +row*0xc/0x5cd/0x598/0x5c8 lock-tables (stride 0x3c/0xc), +0x6b0 units,
 *     +0x6bc label, 0xe80 tab-stats (stride 0x7c), 0x1a12 nav, +0xfa4/0xf28
 *     save-slots); page: +0x130 tex-path, +0x234 sub-ctx (+0x30 state, +0x17c/
 *     0x17d tab), +0x24c widget-set, +0x264 player-obj, +0x3e0/0x42c/0x428 slots,
 *     +0x4c0-0x51c fan-timers, +0x550 idle, +0x560 busy, +0x570-0x57c vec,
 *     +0x580 count, +0x584/0x588 limits, +0x58c rows, +0x590-0x59c vec2, +0x5a0-
 *     0x5ac (ATV-mode: +0x5a4 count, +0x5a8 min, +0x5ac max, +0x5b0 rows), +0x694
 *     /0x698/0x690 (tex-ids), +0x6b8/0x6bc
 * tables: 0x434d60 (locked-label), 0x434d30 (ext), 0x434520-0x434540 (time-ovf),
 *     0x434550/0x434558 (rank/dist), 0x434560/0x434568 (units m/ft), 0x433be0/
 *     0x433be8 (empty/name), 0x433dd0/0x406cf0/0x407350 (tex-path), 0x430c60/
 *     0x4f76/0x4bb3/0x5319 (alloc-tags), 0x434df0/0x434e08/0x434e18 (variant-
 *     page-ids), 0x434cd0/0x434d20 (gear pages)
 * constants: 3.4028235e+38 (max-float sentinel), 5999.99 clamp, 0.3048 m-to-ft,
 *     6.2831855/3.1415927 (PI), 0.0017361111 (clock), 0x42a00000/0x40c00000
 * helpers: FUN-00293880/002938d0/00293930/00293970/00293ae0/00293bb0 (gear-base
 *     in Gear.cpp), FUN_00295e80/00295ee0/00295f90/00296730/00296ca0/00296e60/
 *     002971f0/00297ea0/002981e0/00298220 (ProStunt base), QuadzillaUIPages_
 *     internal_002960d0/002990e0/0029bb80 (OnOpen-shared), FUN-00234x (widget),
 *     FUN_00233ca0/00233ce0/00233e00/00233f60/00233f00/002311d0/00231170/00232
 *     400/002313e0/00231330/002314b0/00231e80/00230fa0/00230f10 (UIWidgets), FUN_
 *     002aec30 (helper), FUN-00189bf0 (set-label), FUN-00255180 (sfx), FUN-002f
 *     58d0/002f59f0 (profile-fade), FUN-00321ff0 (stats-fetch), FUN-00323480/
 *     00323850/00323640 (saveあり), FUN-00103e30/PSXTexMap_internal_001597000
 *     (alloc), FUN-001b10d0/001b3d20, FUN-003694d8/00189bf0/00151e10, FUN-00103
 *     ee0/00103f20/00103e70 (alloc/free), FUN-001412c0/00141310 (param-blocks),
 *     FUN-0036fa00/0036f6b0/0036fb98/0036cb20/0036f788 (strings), FUN-002ff36
 *     0/002ff570 (fmt-arg), FUN-003b4980 (int-to-str), FUN-002b4920, FUN-002ef
 *     -6f0, FUN-002e7580 etc (none here), SignalSema/WaitSema (no), REG_RCNT0-
 *     clock (no — not this file)
 * vtables: 0x45b4c0 (fs-base), 0x45b3c0 (Champ), 0x45a9c0 (variant-base),
 *     0x45a8c0 (variant-base2), 0x45aac0/0x45abc0/0x45acc0 (variant-modes-1/
 *     2/3), 0x45adc0 (FreestyleEvent-on-same-family), 0x45b5c0/0x45b6c0/0x45b7c0
 *     (Gear-family-in-same-file)
 */

/* 00295e80 (88B) ProStunt-base ctor (FUN-00293880 base; vtable 0x45b4c0 at obj+8;
     VU0-zero sqc2 f+0x570; f+0x580-0x588 = -1; f+0x58c = 0; f+0x694/0x698 = 0) */
QuadzillaUIPageProfileView_ProStunt::fsBase_00295e80(u64 self) { }
/* 00295ee0 (176B) ProStunt-base dtor (vtable; release f+0x58c (FUN-00103f20);
     f+0x694/0x698 tex-ids vptr+0x10; FUN-002938d0 base; free-arg) */
QuadzillaUIPageProfileView_ProStunt::fsBase_00295ee0(long self, short free) { }
/* 00295f90 (320B) ProStunt-base LoadTexs (FUN-00293930 base; if profile+0x1a12
     != '01': FUN-1039d0 (0x433dd0/0x406cf0 path=f+0x130) -> PSXTexMap_internal_
     0015990 (0x22b8) -> f+0x694; copy f+0x130 into f+0x590; ext-strip and FUN_
     0036f788/0036fa00 -> 0x434d30; repeat on f+0x590 -> f+0x698; FUN-00151e10
     (0x414, 3)) */
QuadzillaUIPageProfileView_ProStunt::LoadTexs_00295f90(u64 self) { }
/* 00296730 (1388B) ProStunt-base RefreshList (fun-counts row-count = event-
     screen +0xe80+tab*0x7c + 0x0 (FUN-002f65b0 (0x2c8)); mode: tab-idx = not-4/
     2/7/6 invert; row-count f+0x580 = 0; walk tab-count rows: label = FUN-002f5b
     90 (FUN-00189bf0 widget-1-sel (FUN-00234210 (1, i+1, 1))); tab-char-02'mode:
     if event-screen +0x5d0-slot (FUN-002f5c10) == 0 (unlocked): pos + f+0x574 +
     f+0x580*0x19 (child vptr+0xa8) + FUN-002379a0 (fun-0x78) + first-slot f+
     0x584-arg walk-index i (if f+0x580 == 0); f+0x580++ (child vptr+0x88 show if
     count < 11 else 0x8c); if not-last-in-orbit (or-arg): f+0x588 = i; else
     (row-locked) FUN-00231e80 (FUN-00232400 (0)) hide + child vptr+0x8c;
     tab-mode-else: FUN-002f5c30 (tab + walk (unlock-else)) unlock-check mirror;
     then walk sel (FUN-002f5c10) until f+0x584-match; FUN-00233ce0 (1, sel+1,
     0); widget-0x11: f+0x94/0x98 = f+0x7c/0x80; f+0xd8/0x78 = 0; f+0xd4 = f+
     0x580-1; child vptr+0x80; if mode-valid-tab: widget-1-last (FUN-00234210
     (1, tab-count, 1)) vptr+0x88 (if bVar4 (lock check)) else 0x8c hide) */
QuadzillaUIPageProfileView_ProStunt::fsBase_00296730(u64 self) { }
/* 00296ca0 (440B) ProStunt-base ApplyRecord (if event-screen +0x5d0-slot (FUN-
     002f5c10) == 0 lock-clean): FUN-002f5b90 name; FUN-00323480 (save-check):
     if fail: FUN-00255180 (cfg+0x2ac, 6, 0) deny-sfx; else: FUN-00323640 (save
     -record tab/fan); widget-1-sel (FUN-00234210 (1, sel+1, 1)) FUN-002379a0
     (0, 0xff); page+0x3e0 = 1; sub-ctx +0x17c = 1 (+0x6bc-label); widget-0x13
     label = event-screen +0x6bc; FUN-00255180 (cfg+0x2ac, 8, 0); page+0x3e0 =
     0; vptr+0x90 (page+0x698, 0)) */
QuadzillaUIPageProfileView_ProStunt::fsBase_00296ca0(u64 self) { }
/* 00296e60 (908B) ProStunt-base OnMenu (p2==0 idle; sub-ctx prompt +0x30 (by
     prompt-tab slot FUN-002344e0 (page+0x248) +0x30 check (widget-0x248-ton)); 
     key-0x23/0x24: page+0x3e0 = 1; key-0x25/0x26: FUN_002314b0/002313e0 +
     FUN-00297ea0 + FUN-002f5c90/002f5c30 loop (FUN-002f5c10) + FUN-002971f0
     refresh; if profile+0x1a12 != '01': event-screen +0x5d0-slot (FUN-002f65b0
     /002f5c10): vptr+0x90 (f+0x694/0x698, 0) sfx-sel; page+0x3e0 = 1;
     key-0x27/0x28/0x29: fall-through; key-0x2a (if tab-char '02' and not mode-2
     failed): FUN-00296ca0 apply + FUN-002971f0 refresh; thunk FUN-00293ae0) */
QuadzillaUIPageProfileView_ProStunt::base_00296e60(u64 self, long p2, u64 p3) { }
/* 002971f0 (3248B) ProStunt-base OnHeaderScore (fetch 2 loop-fs (FUN-00321ff0
     (bag-1/2 args)); widget-1/3 labels (FUN-002f5b90), name-stack, lock-check
     (0x433be8 or 0x434d60); walk widget-8..19 hide/add; if unlocked: widget-
     2/3 vptr+0x88; walk 2: if tab-char != '02': return; widget-8/9 vptr+0x88/
     0x80; totals: sum-by-bag (piVar4 + piVar5 by-widget 9 / 0xb sets: iVar6/iVar7
     /piVar4[1]/piVar5[1] res); widget-0xd best-time: mm:ss.cc mode (piVar4/
     5[0x1c]) 5999.99-clamp else 0x433be0-empty-0x434520-ovf-bad man-mode M-muted;
     widget-0xf best-2nd (piVar4/5[0x1f]); widget-0x11 best-dist (piVar4/5[0x22])
     * 0.3048 (*if event-screen +0x6b0-not-units) else 0x434558-mode; widget-0x13
     best-trick: walk 0x1a slots (piVar4/5[2..]) find-max-idx; if -1: 0x433be0
     else FUN-002f6d70/002f6d80/002f6cf0/002f6ca0 (FUN-00234270) trick-name;
     tab-char-'02': widget-8/9 vptr+0x84/0x8c) */
QuadzillaUIPageProfileView_ProStunt::base_002971f0(u64 self) { }
/* 00297ea0 (828B) base RefreshClamp (f+0x580 count; walk f+0x58c arr (strides
     4): first-non-zero expand-start-idx (f+0x584-0x588 limits); 10-slot walk;
     widget-0x3c-i (FUN-00231ec0 etc): child vptr+0x8c hide if slot off;
     child vptr+0xa8 (f+0x570, f+0x574 + child-idx * 0x19) pos + vptr+0x88 show) */
QuadzillaUIPageProfileView_ProStunt::base_00297ea0(u64 self) { }
/* 002981e0 (64B) ProStunt-base OnSelAnim (arg-3 == 0 and page+0x428 == 100: vptr
     +0xf0 (0, page+0x42c, 0)) */
QuadzillaUIPageProfileView_ProStunt::OnSelAnim_002981e0(u64 self, u64 p2, long p3) { }
/* 00298220 (224B) base OnFadeInit (arg-3 == 0 and page+0x428 == 0: player-id (
     **0x264 < 0 -> 1); vptr+0xec (100, 2, 0, playerId, 0); loop-fan 4-slot:
     (f+0x4c0 + arg-3 * 4 + 0x51c): * = 0 + f+0x4d0-5x slots = 0x3f000000 (on-
     fan-drive mode) + 0x3dcccccd timer) */
QuadzillaUIPageProfileView_ProStunt_base_00298220(u64 self, u64 p2, long p3) { }
/* 0029a030 (68B) FS-STUNT-page-1 ctor (fun-00299040 (fs-obj-arg); vtable 0x45a
     c0 at obj+8; FUN_0025d700 (0x434df0)) */
QuadzillaUIPageProfileView_ProStunt_0029a030::ctor_0029a030(u64 self) { }
/* 0029a080 (96B) FS-page-1 dtor (vtable 0x45acc0; fun-00299080 base) */
QuadzillaUIPageProfileView_ProStunt_0029a080(u64 self) { }
/* 0029a0e0 (60B) FS-page-1 OnOpen (FUN-002f59f0 (3); QuadzillaUIPages_internal_
     002990e0 base) */
QuadzillaUIPageProfileView_ProStunt_0029a0e0(u64 self) { }
/* 0029a120 (304B) FS-page-1 OnMenu (only p2 == 0 idle and widget-prompt row-+
     +0x30-slot prompt: key-0x23/0x24: cVar1 = tab-char-02: FUN-00293bb0 (0x28/
     0x2c, 0) or else-mode/key-01 ('01' ...); FUN-00299790 base) */
QuadzillaUIPageProfileView_ProStunt_0029a120(u64 self, long p2, long p3) { }
/* 0029a250 (68B) FS-page-2 ctor (fun-00299040 (fs-obj-arg); vtable 0x45abc0 at
     obj+8; FUN_0025d700 (0x434e08)) */
QuadzillaUIPageProfileView_ProStunt_0029a250::ctor_0029a250(u64 self) { }
/* 0029a2a0 (96B) FS-page-2 dtor (vtable 0x45abc0; fun-00299080 base) */
QuadzillaUIPageProfileView_ProStunt_0029a2a0(u64 self) { }
/* 0029a300 (60B) FS-page-2 OnOpen (FUN-002f59f0 (2); QuadzillaUIPages_internal_
     002990e0 base) */
QuadzillaUIPageProfileView_ProStunt_0029a300(u64 self) { }
/* 0029a340 (296B) FS-page-2 OnMenu (p2==0 idle and widget-set idle; tab-0x17d
     mode: key-0x23/0x24: FUN-00293bb0 (0x2b/0x2d, 0) or (0x21/0x23, 0) mode);
     FUN-00299790 base) */
QuadzillaUIPageProfileView_ProStunt_0029a340(u64 self, long p2, long p3) { }
/* 0029a470 (68B) FS-page-3 ctor (fun-00295e80 (fs-obj-arg); vtable 0x45aac0 at
     obj+8; FUN_0025d700 (0x434e18)) */
QuadzillaUIPageProfileView_ProStunt_0029a470::ctor_0029a470(u64 self) { }
/* 0029a4c0 (96B) FS-page-3 dtor (vtable 0x45aac0; fun-00295ee0 base) */
QuadzillaUIPageProfileView_ProStunt_0029a4c0(u64 self) { }
/* 0029a520 (84B) FS-page-3 OnOpen (FUN-002f58d0 (0, 0); FUN-002f59f0 (8);
     QuadzillaUIPages_internal_002960d0 base) */
QuadzillaUIPageProfileView_ProStunt_0029a520(u64 self) { }
/* 0029a580 (316B) FS-page-3 OnMenu (tab-0x17d mode: key-0x23/0x24: FUN-00293bb0
     (0x2c/0x25, 0) or (0x22/0x1b, 0); page+0x3e0 = 1; FUN-00296e60 base) */
QuadzillaUIPageProfileView_ProStunt_0029a580(u64 self, long p2, long p3) { }
/* 0029a6c0 (84B) TrkTrack-base ctor (FUN-00293880 base; vtable 0x45a9c0 at obj
     +8; VU0-zero sqc2 f+0x570; f+0x580-0x588 = -1; f+0x690/0x694 = 0) */
QuadzillaUIPageProfileView_ProStunt_0029a6c0::ctor2_0029a6c0(u64 self) { }
/* 0029a720 (156B) TrkTrack-base dtor (vtable 0x45a9c0; f+0x690/0x694 tex-ids
     vptr+0x10; FUN-002938d0 base-arg) */
QuadzillaUIPageProfileView_ProStunt_0029a720(u64 self) { }
/* 0029a7c0 (304B) TrkTrack-base LoadTexs (FUN-00293930 base; FUN-1039d0 (0x433
     dd0/0x406cf0 path=f+0x130) -> PSXTexMap_internal_0015990 (0x22b8) -> f+0x690;
     copy f+0x130 into f+0x58c; ext-strip and FUN-0036f788/0036fa00 -> 0x434d30;
     repeat on f+0x58c -> f+0x694; FUN-00151e10 (0x414, 3)) */
QuadzillaUIPageProfileView_ProStunt_0029a7c0(u64 self) { }
/* 0029a8f0 (1236B) TrkTrack-base OnOpen (FUN-00293970 base; widget-1 vptr+0xa4
     (vec-arg) -> f+0x570-0x57c; FUN-002f58d0 profile-fade (3, 0); widget-0x11
     (f+0x94/0x98 = f+0x7c/0x80; f+0xd8/0x78 = 0) + child vptr+0x80);
     widget-2-phys (FUN-002311d0/00233f60 (2)); FUN-00233ce0 (1, 1, 0); FUN_
     0029b080 (rows); if f+0x580 < 1: empty-mode (widget-1-2 (FUN-00231170/
     00233f00/00233f60/00233ce0)); widget-0x12/0x13-9/8 (+0x84/0x8c or hide-args)
     + FUN-002aec30 (0); else FUN-002999d0 (i-arg-0x13 + FUN-001039d0 (0x433be8
     /0x1a12 mode) etc dir); FUN-0029b520 (rows-arg); widget-0x11 f+0xd4 = f+
     0x580-1; if empty: FUN-002aec30 (0); mode-branches: 0x1a12-mode-01 (widget-
     0x12/0x13 vptr+0x84/0x8c-show) else hide-0x80/0x88; then walk-static;
     main-availability == 0: vptr+0xec (100, 2, 0, player-obj); widget-0x18
     label = event-screen + 9 name) */
QuadzillaUIPageProfileView_ProStunt_0029a8f0(u64 self) { }
/* 0029add0 (676B) TrkTrack-base OnMenu (p2 == 0 mode player-** != 2 and idle:
     key-0x25/0x26: FUN-002314b0/002313e0 + FUN-002f59e0/002f5af0/002f5a60 cycle-
     walk (FUN-002f5980 (mode-args)); FUN-0029b520 refresh; if event-screen +0x5
     cd-slot (FUN-002f65b0) == 0 (unlocked): vptr+0x90 (f+0x690/0x694, 0) sfx;
     page+0x3e0 = 1; key-0x2a: FUN-0029b3b0 apply + FUN-0029b520 refresh;
     FUN-00293ae0 base) */
QuadzillaUIPageProfileView_ProStunt_0029add0(u64 self, long p2, long p3) { }
/* 0029b080 (804B) TrkTrack-base RefreshList (profile +0x1a12 mode; f+0x580 = 0;
     walk 4-slots (FUN-002f5980 walk-name): widget-1-sel (FUN-00234210 (1, i+1,
     1)) label; mode-01 branch: if +0x1a12-mode-1: event-screen +0x5cd-slot lock:
     FUN-00231e80/FUN-00232400-hide + child vptr+0x8c; else: child vptr+0x88
     slot-pos (child vptr+0xa8 (f+0x570, f+0x574 + f+0x580 * 0x19); f+0x584 = i
     if f+0x580 == 0; f+0x580++; child vptr+0x88 show (count < 11) else 0x8c;
     f+0x588 = i); else branch mirrors; FUN-002f5a60 walk; FUN-00233ce0 (1, sel
     +1, 0); FUN-002f59e0/002f5af0 walk-sel until f+0x584-match) */
QuadzillaUIPageProfileView_ProStunt_0029b080(u64 self) { }
/* 0029b3b0 (356B) TrkTrack-base ApplyRecord (if event-screen +0x5cd-slot (FUN-
     002f65b0) == 0 lock-clean): FUN-002f5980 name; FUN-00323480 check; else:
     FUN-00255180 (cfg+0x2ac, 6, 0); else: FUN-00323850 (save-record tab); widget
     -1-sel (FUN-00234210 (1, sel+1, 1)) FUN-002379a0 (0, 0xff); page+0x3e0 = 1;
     sub-ctx +0x17c = 1; widget-0x13 label = event-screen +0x6bc; vptr+0x90
     (page+0x694, 0)) */
QuadzillaUIPageProfileView_ProStunt_0029b3b0(u64 self) { }
/* 0029b520 (968B) TrkTrack-base OnHeaderRefresh (widget-1/3 labels (FUN-002f59
     80 / + 0x5cd-lock check 0x433be8 or 0x434d60); widget-8/9 vptr+0x88/0x80 or
     0x8c/0x84; widget-2/3 of widget-0x3c-mode vptr+0x88 show (FUN-00234210 (1,
     0x3c, 2) etc) / 0x8c hide (tab-char '02' mode)) */
QuadzillaUIPageProfileView_ProStunt_0029b520(u64 self) { }
/* 0029b8f0 (132B) ATV-store-base ctor (variant-3) (FUN-00293880 base; vtable
     0x45a8c0 at obj+8; VU0-zero sqc2 f+0x580/0x590; f+0x570 = 1; copy uRam-
     004a7d10-0x1c vec into f+0x580-0x58c and f+0x590-0x59c; f+0x5a4-0x5ac = -1;
     f+0x5a0/0x5b0 = 0; f+0x6b8/0x6bc = 0) */
QuadzillaUIPageProfileView_ProStunt_0029b8f0(u64 self) { }
/* 0029b980 (208B) ATV-store-base dtor-2 (vtable; FUN-002f6cf0 (cfg+0x2cc, 0,
     f+0x5a0 restore); FUN-0029d180 float-copy-lock; release f+0x5b0 (FUN-00103
     f20); f+0x6b8/0x6bc tex-ids vptr+0x10; FUN-002938d0 base; free-arg) */
QuadzillaUIPageProfileView_ProStunt_0029b980(u64 self) { }
/* 0029ba50 (304B) ATV-store-base LoadTexs (FUN-00293930 base; FUN-1039d0 (0x43
     3dd0/0x406cf0 path=f+0x130) -> PSXTexMap_internal_0015990 (0x22b8) -> f+0x6
     b8; copy f+0x130 into f+0x5b4; ext-strip and FUN-0036f788/0036fa00 -> 0x434
     d30; repeat on f+0x5b4 -> f+0x6bc; FUN-00151e10 (0x414, 3)) */
QuadzillaUIPageProfileView_ProStunt_0029ba50(u64 self) { }
/* 0029c100 (972B) ATV-store-base RefreshList (profile +0x1a12 mode; ATV-count =
     **cfg+0x2cc; f+0x5a4 = 0; FUN-002f6cf0 (0x2cc, 0, 0); walk count (FUN-002f6
     ca0 label-walk): widget-1-sel (FUN-00234210 (1, i+1, 1)) label; mode-01: if
     event-screen +0x5c8-slot lock: FUN-00231e80+FUN-00232400-hide + child vptr
     +0x8c; else: child vptr+0xa8 slot (f+0x580, f+0x584 + child-idx * 0x19) pos
     + f+0x5a8 = i (first) + f+0x5a4++; child vptr+0x88 show; f+0x5ac = i; else
     -mirrored, last-slot f+0x5a4--; FUN-002f6c20 walk; FUN-00233ce0 (1, sel+1,
     0); walk-sel FUN-002f6d70/002f6c60 until f+0x5a8-match) */
QuadzillaUIPageProfileView_ProStunt_0029c100(u64 self) { }
/* 0029c4d0 (400B) ATV-store-base ApplyRecord (FUN-002f6d70 sel; if event-screen
     +0x5c8-slot == 0 (lock-clean): FUN-002f73d0 fail-check; FUN-002f6ca0 name;
     FUN-00323480 save-check; FUN-003235e0 (save-tab sel); widget-1-sel (FUN_
     00234210 (1, sel+1, 1)) FUN-002379a0 (0, 0xff); sub-ctx +0x17c = 1; widget
     -0x13 label = event-screen +0x6bc; page+0x3e0 = 1; vptr+0x90 (f+0x6bc, 0);
     else: FUN-00255180 (cfg+0x2ac, 6, 0) deny-sfx) */
QuadzillaUIPageProfileView_ProStunt_0029c4d0(u64 self) { }
/* 002960d0 (1628B) OnOpen-shared QuadzillaUIPages_internal_002960d0 (FunCool:
     fun-00293970 base; widget-2-phys (FUN-002311d0/00233f60 (2)); FUN-00233ce0
     (1, 1, 0); widget-1-0x248-+(+0xa4 vec) -> f+0x570-0x57c; FUN-00296730; check
     -f+0x580 count; if < 1: empty-mode (widget-1/2走过 (FUN-00231170/00233f00/
     00233f60/00233ce0)); widget-0x12/0x13-9/8 (vptr+0x84/0x8c + 0x80/0x88);
     FUN-002aec30 (0); else FUN-002971f0 + alloc (0x430c60/0x4bb3) rows (f+0x580
     count < 10 else 0; if widget-0x11 +0xd4 empty: FUN-002aec30); mode-otherwise
     branch; widget-0x13 label = event-screen +0x6bc; widget-0x1a label = event-
     screen + 9 name; main-availability == 0: vptr+0xec (100, 2, 0, player-obj)) */
QuadzillaUIPages_internal_002960d0(u64 self) { }
/* 0029bb80 (1404B) QuadzillaUIPages_internal_0029bb80 shared (fun-002f6d70-slot
     (0x2cc) -> f+0x5a0 restore; widget-1/0xf +0xa4-vec -> f+0x570-0x57c/0x590-
     0x59c; FUN-00293970; widget-0x11-0x13-0x18 (f+0x94/0x98 = f+0x7c/0x80; f+
     0xd8/0x78 = 0; vptr+0x80); FUN-0029c100; if f+0x5a4 < 1: empty-mode; else:
     FUN-0029cc90/0029cfe0 refresh; widget-0x11 f+0xd4 = f+0x5a4-1; alloc (0x43
     0c60/0x5319) rows; if empty: FUN-002aec30 (0); mode-otherwise branch;
     main-availability == 0: vptr+0xec (100, 2, 0, player-obj); widget-0x18
     label = event-screen + 9 name)) */
QuadzillaUIPages_internal_0029bb80(u64 self) { }

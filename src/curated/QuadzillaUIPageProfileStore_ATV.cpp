/* QuadzillaUIPageProfileStore_ATV - 18 funcs (gear-store: ATV colors/hub, plus
 * shared QuadzillaUIPageProfileStoreGear base funcs)
 * globals: DAT_00404818 (cfg: +0x2cc ATV-store-obj (FUN-002f6c20/002f6c60/002f6d
 *     70/002f6ca0/002f73d0/002f8510/002f76e0 walker), +0x2d0 gear-store-obj,
 *     +0x2ac sfx, +0x55c profile (0x544 event-screen: +0x590 lock-table ATVs +
 *     0x5c8 + 0x598, 0x1a12 nav-byte, +0x6b8/0x6bc sfx, page +0x1a0e back-mode),
 *     +0x298 event-ctx); page: +0x264 player-obj, +0x24c widget-set, +0x550 idle,
 *     +0x574 slot-restore, +0x580-0x58c colors, +0x590-0x59c gtk (page+0x59c
 *     rows), +0x5a0-0x5ac (ATV: +0x5a4/0x5a8/0x5ac scroll), +0x5b0 colors-arr,
 *     +0x3e0 dirty
 * tables: 0x434e50 (page-id ATV), 0x434d30 (ext-string), 0x434d60 (locked-label),
 *     0x434e28 (alt-label), 0x433be8/0x433dd0/0x406cf0 (tex-path), 0x430c60/
 *     0x56a0-0x582e (alloc-tags), 0x42e0a0 etc; uRam004a7d10-0x1c (default vec)
 * helpers: FUN-00293880/002938d0/00293930/00293970 (QuadzillaUIPageProfileStore
 *     base), FUN-00293bb0/00293ae0 (goto + thunk), FUN-00234130/00234210/
 *     002344e0/00234270/00231f10/00231ec0/00232580/002325c0/002313e0/002314b0/
 *     00232400/002379a0 (widget-hub), FUN-001514d0, FUN-00189bf0, FUN-00255180,
 *     FUN-001b10d0, FUN-001b3d20 (mesh-set), FUN-00151e10, FUN-0025c510 (page),
 *     FUN-00161700/Ir, FUN-00323480/00323580 (save-sig), PSXTexMap_internal_
 *     001599090, FUN-0036fa00/0036f788/001412c0/00141310 (strings + param-blocks),
 *     FUN-00103e30/00103d80/00103ee0/00103f20/00103e70 (alloc/free), FUN-001064b0
 * vtable: 0x45a7c0 (base-gear), 0x45a6c0 (ATV-page)
 */

/* 0029d2f0 (112B) gear-base ctor (FUN-00293880 base; vtable 0x45a7c0 at obj+8;
     VU0-zero sqc2 f+0x580; f+0x570 = 1; copy uRam004a7d10-0x1c vec into f+0x580-
     0x58c; f+0x574/0x594/0x598 = 0 / -1; f+0x590 = -1; f+0x59c/0x6a4/0x6a8 = 0) */
QuadzillaUIPageProfileStoreGear_baseCtor_0029d2f0(u64 self) { }
/* 0029d360 (176B) gear-base dtor (vtable; release f+0x59c (FUN-00103f20);
     f+0x6a4/0x6a8 child vptr+0x10; FUN-002938d0 base; free-arg) */
QuadzillaUIPageProfileStoreGear_baseDtor_0029d360(long self, short free) { }
/* 0029d410 (304B) gear-base LoadTexs (FUN-00293930 base; FUN-1039d0 settings;
     path f+0x130 -> PSXTexMap_internal_001599090 (0x22b8) -> f+0x6a4; copy f+
     0x130 into f+0x5a0 string; strip ext (. walk); FUN-0036f788/0036fa00 add
     0x434d30 ext; FUN-1039d0 (f+0x5a0) -> PSXTexMap -> f+0x6a8; FUN-00151e10
     (0x414, 3)) */
QuadzillaUIPageProfileStoreGear_baseLoadTexs_0029d410(u64 self) { }
/* 0029d540 (208B) gear-base OnOpen (fetch widget-1 (FUN-00234210 (1, 1, 1))
     vptr+0xa4 color -> f+0x580-0x58c; FUN-00293970 base; widget-0x13 label =
     event-screen +0x6bc; widget-0x1a label = event-screen + 9) */
QuadzillaUIPageProfileStoreGear_baseOnOpen_0029d540(u64 self) { }
/* 0029d610 (1164B) gear-base RefreshList (arg-2 slot; table (cfg+0x2d0 + slot*
     0xc +0x1c0) count; walk count: widget-1-sel (FUN-00234210 (1, i+1, 1)):
     label = (cfg+0x2d0 slot*0xc +0x1c8)+i*0xd8 +0x40 (FUN-00189bf0); if profile
     +0x1a12 '01' mode: skip if event-screen +0x590-slot lock (hide via FUN-
     00232400 + child vptr+0x8c); else: child vptr+0xa8 (f+0x580, f+0x584 + f+
     0x590 * 0x19-stride) pos + vptr+0x88 (show if f+0x590 < 11 else hide);
     f+0x594 = first-slot-idx (if count == 0); f+0x590++; f+0x598 = i; else-
     branch (mode '01'): FUN-002379a0 (0, child, 0x78); count-- at last; FUN_
     002f75c0 (slot-walk + slot-6/5 sync if slot == 1); after-loop: walk scroll
     (FUN-002f7760/002f7630 (slot; sync 6/5)) until f+0x594 sel; FUN-00233ce0
     (1, sel+1, 0); widget-0x11: f+0x94/0x98 = f+0x7c/0x80 w, f+0xd8 = 0, f+0x78
     = 0, f+0xd4 = f+0x590-1; child vptr+0x80) */
QuadzillaUIPageProfileStoreGear_baseRefreshList_0029d610(u64 self, long slot) { }
/* 0029daa0 (616B) gear-base ApplyColor (arg-2 slot: fetch sel idx (FUN-002f7760
     (slot)); if event-screen +0x590-slot lock): FUN-002f8510 (fail?); FUN-002f76
     e0 name; FUN-00323480 (save-check); persist (FUN-00323580 (save, slot,
     sel-idx)) + sync slot-6/5 if slot == 1; widget-1-sel FUN-002379a0 (0, 0xff
     -refresh); sub-ctx +0x17c = 1; widget-0x13 label = event-screen +0x6bc;
     FUN-00255180 (cfg+0x2ac, 8, 0); page+0x3e0 = 0; vptr+0x90 (page+0x6a8, 0);
     else FUN-00255180 (cfg+0x2ac, 6, 0) deny-sfx) */
QuadzillaUIPageProfileStoreGear_baseApplyColor_0029daa0(u64 self, long slot) { }
/* 0029dd20 (1204B) gear-base RefreshHeader (arg-2 slot; FUN-001412c0 stacks;
     fetch widget-8 (FUN-00234270 (1, 1, 8)); FUN-002f76e0 (slot-name) -> auStack;
     per-slot-arg switch: 0/2/3/4 -> 0, 1 -> 1, 5 -> 2, 6 -> 3 sub-idx; FUN-
     001b3d20 (mesh (widget-8 vptr +0x68, +0x188 array idx), uStack_21c name);
     fetch widget-1: label = (cfg+0x2d0 + slot*0xc + 0x1c8) + sel*0xd8 +0x40;
     widget-3: if event-screen +0x590-slot lock: name 0x433be8 else 0x434d60/
     0x434e28 alt-labels + widget-2/3 of widget-0x3c-mode vptr+0x88/0x20 or
     0x8c/0x18; widget-8/9 vptr+0x88/0x80 or 0x84/0x8c; FUN-00141310 (param-
     stacks) flush) */
QuadzillaUIPageProfileStoreGear_baseRefreshHeader_0029dd20(u64 self, u64 slot) { }
/* 0029e520 (68B) ATV-page ctor (fun-0029d2f0 gear-base; vtable 0x45a6c0 at obj+8;
     FUN_0025d700 (0x434e50)) */
QuadzillaUIPageProfileStore_ATV::QuadzillaUIPageProfileStore_ATV() { }
/* 0029e570 (184B) ATV-page dtor (vtable; FUN-002f76a0 (cfg+0x2d0, 0, slot-1+
     6+5, f+0x574); FUN-0029d360 base; free-arg) */
QuadzillaUIPageProfileStore_ATV::~QuadzillaUIPageProfileStore_ATV(short free) { }
/* 0029eb20 (988B) ATV-page OnMenu (p2==0 idle; player-id = **0x264 (mode-2
     guard); key-0x23/0x24: FUN-00293bb0 (0x34/0x31, 0); key-0x25 (scroll down):
     f+0x594 limit-check: FUN-002314b0 + FUN-0029e1e0; FUN-002f7630 (slot-1 +
     sync 6/5) loop until row-idx-1; FUN-0029dd20 (6/5/1) cycle; if event-
     screen +0x598-lock (ATV-color): vptr+0x90 (page+0x6a4/0x6a8, 0) sfx-sel;
     key-0x26 (scroll up): FUN-002313e0 mirrored; FUN-002f75c0 (slot-1 + sync 6)
     ; key-0x2a (if player != 2): FUN-0029daa0 (1) + FUN-0029dd20 (6/5/1 apply);
     thunk_FUN_00293ae0 base) */
QuadzillaUIPageProfileStore_ATV::OnMenu(u64 self, long p2, u64 p3) { }
/* 0029e630 (1264B) ATV-page OnOpen (QuadzillaUIPages_internal: fetch slot-1 sel
     (FUN-002f7760) -> f+0x574; FUN-002f76a0 (slots 1/6/5, 0); FUN-0029d540
     base-refresh; widget-2 phys (FUN-002311d0/00233f60 (2)); FUN-00233ce0
     (1, 1, 0); FUN-0029d610 (1); if f+0x590 < 1: empty-mode (widget-2+
     +0x594-598-rows + FUN-002aec30 (0)); else FUN-0029dd20 (1/5/6) + widget-0x11
     +0xd4 = f+0x590-1; alloc f+0x590*4 (tag 0x430c60/0x56a0...0x582e rpm) -> f+
     0x59c rows (count 10 -> 1 else 0); if empty: FUN-002aec30 (0); profile+
     0x1a12 '01': widget-0x12/0x13 show; else hide; if mode: vptr+0x90 (page+
     0x6a8, 0) sfx-sel; main-availability == 0: vptr+0xec (100, 2, 0, player-obj)) */
QuadzillaUIPages_internal_0029e630(u64 self) { }
/* 0029c660 (740B) ATV-page OnMenuAlt (p2 == 0 and player-id != 2 and idle:
     key-0x26/0x25 (scroll up + sync (FUN-002f6d70/002f6c20/002f6c60 (0x2cc)-
     loop)) FUN-002314b0/002313e0; FUN-0029cc90; FUN-0029cfe0; if event-screen +
     0x5c8-lock (ATV-color): vptr+0x90 (page+0x6b8/0x6bc, 0) sfx; FUN-0029c4d0
     base; FUN-00293ae0 base) */
QuadzillaUIPageProfileStore_ATV_alt::OnMenuAlt_0029c660(u64 self, long p2, long p3) { }
/* 0029cc90 (840B) WalkColors-of-model (FUN-00234270 (1,1,1) + 3 (FUN-002f6ca0
     snapshot; FUN-002f6d70 sel); if event-screen +0x5c8-lock clean: 0x434e28
     -alloc names; else FUN-002f73d0; FUN-0036fd20 walker; if empty: FUN-00323f60
     walker 0x433be8 else 0x434d60-0x434e28 alternate) */
QuadzillaUIPageProfileStoreWalkColors_0029cc90(u64 self) { }
/* 0029cfe0 (412B) Header-sel-scores (FUN-002f6ca0 into auStack (168 u32s); walk
     widgets 8/9/0xb/0xc/0xd (vptr + 0x68); f+0x590+offsets * 75.0-stride slot-
     f-scaled (f+0x590/0x584); float-copy * 75.0 -scale) */
QuadzillaUIPageProfileStoreAltSel_0029cfe0(u64 self) { }
/* 0029d180 (360B) Header-float-scaled (same copy; widgets 0xb/0xc/0xd vptr+
     0x68 (f + 0x590); f-scaled * 75.0 (auStack mode)) */
QuadzillaUIPageProfileStoreAltSel2_0029d180(u64 self) { }
/* 0025c750 (2412B) PageTick (trophy page tick: shared-mode by 4 tabs; walk 4-
     page-slot fan-mode f+0x56c/0x570/0x574 (FUN-003395e0/003393d0 (0x540) and
     FUN-00233ca0/00232400 + widget-8/9 (FUN-00234210, 1, 1 / 10/11 (0x430d40/
     0x430d60)-labels (FUN-00189bf0); page+0x434-0x43c walk (FUN-0021c5c0/
     0021c540 (0x55c-obj); page+0x4c0-0x510 FanIdx-events + FUN-003238f0 (start-
     fan-init (all 4 slots)); FUN-001064b0 base) */
/* 0025c750 PageTick -> decl in QuadzillaUIPageTrophy.cpp */
/* 0029c950 (828B) WalkColors-widgets (f+0x5a4 count; walk f+0x5b0 arr: first-non-
     zero expand-start-idx (f+0x590-0x594 limits) 10-slot; walk sel-count
     (FUN-00231f10/00231ec0/002325c0/00232580 (FUN-002344e0 widget-0x3c idx)):
     child vptr+0x8c hide if slot off; child vptr+0xa8 (f+0x580, f+0x584 +
     child-idx * 0x19) pos + vptr+0x88 (if slot in-window) else vptr+0x8c) */
QuadzillaUIPageProfileStoreWalkColors_0029c950(u64 self) { }
/* 0029e1e0 (828B) ATV-page WalkColorsAlt (f+0x590 count; walk f+0x59c arr,
     first-non-zero expand-start-idx (f+0x590-0x594 limits) 10-slot; walk sel-
     count (FUN-00231f10/00231ec0/002325c0/00232580 (FUN-002344e0 widget-0x3c
     idx)): child vptr+0x8c hide if slot off; child vptr+0xa8 (f+0x580, f+
     0x584 + child-idx * 0x19) pos + vptr+0x88 (show); FUN-002325c0 walker) */
QuadzillaUIPageProfileStoreWalkColorsAlt_0029e1e0(u64 self) { }
/* 0029dd10 (8B) thunk_FUN_00293ae0 (p2==0 idle and key-0x29: page+0x3e0 = 1;
     profile +0x1a0e mode-2: vptr+0xc8 (2); mode-1: vptr+0xc8 (0); else 0x3e0 =
     0; FUN-0025c510 base) */
void thunk_FUN_00293ae0(u64 self, long p2, long p3) { }

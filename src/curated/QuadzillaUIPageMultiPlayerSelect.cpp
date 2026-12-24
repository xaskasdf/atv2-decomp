/* QuadzillaUIPageMultiPlayerSelect - 8 funcs (multiplayer/racer select page)
 * globals: DAT_00404818 (cfg: +0x2ac sfx, +0x2c8 mode-page, +0x2e4 profile-ctx
 *     (+0x60 mode), +0x298 event-screen (+0x7d8 in-event)); page: +0x264
 *     player-obj, +0x248 widget, +0x3e0/0x42c/0x428 slots, +0x550 idle, +0x560
 *     busy, +0x55c profile
 * tables: 0x433a90/0x433b50 (page-entries), 0x433b80/0x433ba0 (locked-labels)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c1a0/0025d700/0025d430 (p), FUN_
 *     00234210/00234130/00234270/002344e0 (widget-hub), FUN-00233ae0/00233f60/
 *     00233f00 (mode-slots), FUN-00189bf0, FUN-00255180 (sfx), FUN-0021e960
 *     (mgr-tasks), FUN-0025ba50 (stat-bar), FUN-002f58d0 (profile-fade), FUN-
 *     002f59e0/002f5a60/002f5af0/002f63c0/002f65b0 (mode-walk), FUN-002f5c30/
 *     002f5c90/002f64f0/002f6550 (cycle), FUN-00269930/002699c0/00269a60/
 *     00269a10 (page-mgr), FUN-00322be0/00322c20/00322f70/00323010 (SFX-len),
 *     FUN-001514d0 (icon-state), FUN-00103e70 free
 * vtable: 0x45cb30
 */

/* 00267ad0 (128B) OnConfirmResult (in-event check cfg+0x298+0x7d8: if profile-
     ctx +0x60 == 0: FUN-0021e960 (page+0x55c refresh); FUN-0025ba50 (stat-bar
     uRam004a7d50 + event-screen +0x5c8/0x5c4 args); vptr+0xc8 (1)) */
void QuadzillaUIPageMultiPlayerSelect::OnConfirmResult_00267ad0(u64 self) { }
/* 00267b50 (56B) ctor (FUN-0025be60 base; vtable 0x45cb30 at obj+8;
     obj+0x560 = 0) */
QuadzillaUIPageMultiPlayerSelect::QuadzillaUIPageMultiPlayerSelect() { }
/* 00267b90 (96B) dtor (vtable; FUN-0025c090 base) */
long QuadzillaUIPageMultiPlayerSelect::~QuadzillaUIPageMultiPlayerSelect(short free) { }
/* 00267bf0 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN-0025d700
     (0x433b50); FUN-00151e10 (0x414, 1)) */
u64 QuadzillaUIPageMultiPlayerSelect::OnSwitch(u64 self) { }
/* 00267c40 (96B) OnOpen (FUN-002f58d0 profile-fade (4, 0); FUN-0025d430 refresh;
     FUN-00269a60 page-refresh; if FUN-002684f0 (widget-harvest) == 0:
     FUN-002683b0 (0) labels-off) */
void QuadzillaUIPageMultiPlayerSelect::OnOpen_00267c40(u64 self) { }
/* 00267ca0 (1800B) OnMenu (p2 == 0 non-idle; sel = FUN-00234110; by-key:
     0x23 (dpad-down): if not-page+0x248-slot: mode-2 dir: FUN-002f65b0 (mode-3
     : FUN-002f65b0/002f63c0/FUN-00322c20 (SFX-len); FUN-002f5c90 cycle-until-len-
     mode; FUN-002699c0 refresh) else-mode-2: FUN-002684f0 check (non-0 inline)
     else: FUN-002f6550 mode + FUN-00269930; mode-1: FUN-002f5af0; arg-then by
     modes: FUN-002684f0-check: if 0: FUN-002683b0 (0) else: FUN-002683b0 (1) +
     FUN-00269a60; page+0x3e0 = 1; key-0x24 (dpad-up): FUN-002f5a60 mirror-mode (
     mode-2 dir: FUN-00322c20 + FUN-002f5c30 / FUN-002f64f0 mode); key-0x25/0x26:
     page+0x3e0 = 1; key-0x28: if same-page-0x248-slot: page+0x428 == 0x85: vptr+
     0xf0 (0, 0x42c, 1) + FUN-00233ae0 (0, 0x42c) + FUN-00255180 (cfg+0x2ac, 2,
     0) + page+0x3e0 = 0; else (not-page+0x248-slot): FUN-002684f0 check: if 0:
     FUN-00255180 (cfg+0x2ac, 6, 0) deny-sfx else vptr+0xec (0x85, 3, 0, sel, 1)
     + FUN-00255180 (cfg+0x2ac, 5, 0) ok-sfx; key-0x29: vptr+0xc8 (1); key-0x2a:
     if same-widget: page+0x428 == 0x86: vptr+0xf0; else if 0x85: if mode-3/2:
     FUN-00323010 (save-cancel (tab)); FUN-002f5c30 cycle-until-sel-0; else FUN
     _00322f70 SFX; FUN-00255180 (0xc, 0); page+0x3e0 = 0 + FUN-00269a60 page-
     refresh + vptr+0xec (0x86, 4, 0, 0x42c, 1); else (not-same-widget): FUN_
     002684f0-check: if 0 deny-sfx else: if mode-3/2: vptr+0xc4 (7, 1, 1) fwd;
     else FUN-00322c20/00322be0 SFX-len-check: if different: vptr+0xc4 (7, 1, 1);
     page+0x3e0 = 1; FUN-0025c510 base) */
void QuadzillaUIPageMultiPlayerSelect::OnMenu(u64 self, long p2, u64 p3) { }
/* 002683b0 (312B) RefreshLockedLabels (arg-2 == 0: FUN-00269a10 base; if mode-3
     /2: widget-2-3-1/2 labels = 0x433b80 + FUN-002699c0; else 0x433ba0 + FUN_
     00269930 (mode-mode); FUN-00233f60 (3, 4)); else: FUN-00233f00 (3, 4)) */
void QuadzillaUIPageMultiPlayerSelect::RefreshLockedLabels_002683b0(u64 self, long p2) { }
/* 002684f0 (5172B) OnLobbyStateRefresh (walk widget-5 vptr+0x8c/0x84 alt-hide
     cycle-11; if mode (cfg-0x2cc etc by FUN-002f63c0/002f65b0/002f65b0-triple):
     1/3/2-solo-dirs: event-screen +0x5d4-arg-0x3c-stride: if slot==0 (unlocked):
     walk widget-0x4e0 (FUN-00234210): by-mode-2/1/7: FUN-00233ce0-vtable (vptr+
     0x88/0x80 + widget-5 (1/0xb / 0xe0-0xf0-0x15)) + widget-0x16/0x17/0x18/0x1a/
     0x1b/0x1c vptr+0x80-0x8c anim; else: widget-2 (FUN-00234210) vptr+0x8c/0x84++
     +0xe-0xf15-8 -0x19-0xfb-0x84 (bVar1 = event-screen +0x204 bit-mank; per-tab
     walkshow-0x15-0x17 + sets); else-called-arg-2 (mode-0-args: widget-0x25-0x
     26-5-4-6-7 vptr+0x8c / hide-slots; event-screen +0x5d5-slot-arg: widget-
     0x15-0x17-0x18-0x1a-0x1b-0x1c vptr+0x8c/0x84 (by-tab-0x204/0x205 bit-mank))
     return row-arg) */
u32 QuadzillaUIPageMultiPlayerSelect::OnLobbyStateRefresh(u64 self) { }

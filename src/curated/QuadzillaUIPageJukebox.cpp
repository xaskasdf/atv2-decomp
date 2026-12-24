/* QuadzillaUIPageJukebox - 8 funcs (audio-options/jukebox page)
 * globals: DAT_00404818 (cfg: +0xab sfx, +4 (main-obj +0x10 arr of tabs, sub
 *     +0x18 vptr+0x48 availability), +0xb5-0xb7 fan-widgets, +0xc0 music
 *     (sub +0x2c vptr+0x14 mode-set)), iRam0048a1e0 (music-mode (FUN-00161700
 *     set-state + +4 status))
 * page fields: +0x264 player-obj, +0x248 widget, +0x428 widget-idx, +0x42c sfx-
 *     id, +0x430/0x434 pool-free, +0x438/0x43c save-slots, +0x550 idle, +0x55c
 *     profile (0x544 event-screen: +0x6a2/0x6a4/0x6a8/0x6ac/0x6b0/0x6b1/0x6c3-6
 *     5, +0x67a), +0x56c/0x570/0x574 saved-states, +0x560 seq timer, +0x564 mode
 * tables: 0x4345b8 (page-id), 0x434630 (off|on-string)
 * helpers: FUN_00234130/00234210/00234110/002344e0/002314b0/002313e0 (widget
 *     -fetch), FUN_001514d0 (icon-state), FUN_00189bf0 (set-label), FUN_00255180
 *     (sfx), FUN_0025be60/0025c090/0025c510/0025c750/0025d0c0/0025db20/0025d430/
 *     0025d700/0025da30 (QuadzillaUIPage base), QuadzillaUIPages_internal_0025
 *     c1a0, FUN_00151e10, FUN_002646e0 (page-mgr), FUN_00103e70 free
 * vtable: 0x45c310
 */

/* 00284ed0 (52B) ctor (FUN_0025be60 base; vtable 0x45c310 at obj+8) */
QuadzillaUIPageJukebox::QuadzillaUIPageJukebox() { }
/* 00284f10 (96B) dtor (vtable; FUN_0025c090 base) */
long QuadzillaUIPageJukebox::~QuadzillaUIPageJukebox(short free) { }
/* 00284f70 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN_0025d700
     (0x4345b8-entry); FUN_00151e10 (0x414, 3)) */
u64 QuadzillaUIPageJukebox::OnSwitch(u64 self) { }
/* 00284fc0 (752B) OnOpen (FUN-0025d430 refresh; fetch event-screen +0x6a4/0x6a8
     /0x6ac into page+0x56c/0x570/0x574; FUN-00285f20 header-mode; widget-4 walk
     by map (idx 4..0): FUN-00233ca0; event-screen +0x6b0/0x67a/0x6b1/0x6a2 mark
     (widget-5/6/7/1 via FUN-00233ca0/00233ce0 1-or-2); widget-0xc/0xd vptr+0x18/
     0x8c/0x84 sub-refresh; if main-availability == 0: vptr+0xec (100, 2, 0,
     player-obj); page+0x560 = -1.0 (timer-init)) */
void QuadzillaUIPageJukebox::OnOpen(u64 self) { }
/* 002852b0 (3180B) OnMenu (FUN-00234110 idle-check; page+0x550 idle and f+0x560
     < 0 mode: key-0x23/0x24 down-0x1 by-widget dec/min-in-timeout (widgets 2/3:
     FUN-001514d0 (DAT-00404818[0xb6/0xb7], -5 or 5) + event-screen +0x6a4/0x6a8
     refresh; FUN-00285f20 header-refresh): key-4: vptr-0x14 (mgr+0xc0-obj+0x2c
     (event-screen +0x6ac) refresh; page +0x564 = 1; widget-6: if widget-av == 
     1: FUN-00161700 (music-mode, 1) + +4 = 1 + widget-anim +0x3e0-refresh;
     page+0x568 = event-screen+0x67a-state (true-false); page+0x564 = 1; else
     vptr+0xec (0x3c, 3, 0, 6); widget-7: if widget-av == 2: FUN-002314b0;
     else vptr+0xec (0x90, 3, 0, 7, 1)
     key-0x25/0x26 (up-down): if not-0x428 widget-both: page+0x3e0 = 1;
     key-0x28 (cancel): if page+0x428 widget == page+0x248: page+0x560 = 0x417
     00000 (15.0 timer-set) or 0xbf800000 (cancel-mode) based on widget-0x90/0x3c/
     0x3d (FUN-00161700 (music-0-mode) or + 0x4); FUN-00255180 (cfg+0xab, 5, 0);
     page+0x3e0 = 0
     key-0x29 (cancel-by-idx): if widget-both: refresh event-screen +0x6a4/0x6a8/
     0x6ac + widgets 0xb5-0xb7 vptr+0x80; if +0x568: FUN-00161700 (music-mode,
     +0x67a-mode); vptr+0xc8 (1); page+0x3e0 = 1
     key-0x2a: if widget-both == +0x428 widget: widget-7 -> vptr+0xc8 (1) abort
     (only if page+0x430 == 0 && +0x434 < 1); widget-0x89/0x8c/1/0x88/0x90/
     0x3c/0x3d: vptr+0xf0 + FUN-00255180 (2, 0) + page+0x3e0 = 0; else if page+
     0x564: refresh 0x6a2/0x6b0/0x67a/0x6b1 (by-widget 1/2 set); page+0x674 =
     [+0x6b1]; if event-screen +0x6c5 clean: vptr+0xc8 (1) + page+0x3e0 = 1;
     else: page+0x438 = +0x6c3, +0x43c = +0x6c4; vptr+0xec (7, 2, 0, mode-1);
     FUN-002646e0; page+0x3e0 = 1; walk widget-0xc/0xd vptr+0x20/0x88/0x80 anim-
     refresh if +0x564 != 0; FUN-0025c510 base) */
void QuadzillaUIPageJukebox::OnMenu(u64 self, long p2, u64 p3) { }
/* 00285f20 (204B) OnFanRefreshHeader (fetch fan-fan-args (cfg+0x2d8/0x2dc +
     0x34 -mode1: 0-else); FUN-1039d0 (0x40, 0x434630, idx); widgets 2/3 (FUN-
     00234210 (2/3, 1, 1)) vptr+0xc8 labels) */
void QuadzillaUIPageJukebox::OnFanRefreshHeader(u64 self) { }
/* 00285ff0 (548B) OnModeWidgetRefresh (FUN-00234210 by-widget 1-and-2: (4, 5)
     vptr+0xa8 (page+0x91/0x191, 0x5c); (6, 7): page+0x152 (0x96/0x10c) or
     (page+0x10b/0x199, 199); (0: page+0x92/0xd4, 0x58/0x15c); FUN-0025db20
     base-refresh) */
void QuadzillaUIPageJukebox::OnModeWidgetRefresh(float p1, u64 self) { }
/* 00286220 (264B) Tick (page+0x560 >= 0 countdown: vptr+0xf0 (0, 0x42c, 1) +
     vptr+0xec (0x3d, 3, 0, 6, 1); FUN-00161700 (iRam-0048a1e0, 1) + +4 = 1; if
     main-availability == 0: vptr+0xec (100, 2, 0, player-obj); FUN-0025c750
     base-tick) */
QuadzillaUIPageJukebox::Tick(float dt, u64 self) { }

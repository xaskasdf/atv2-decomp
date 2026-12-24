/* QuadzillaUIPageOptions_Main - 12 funcs (main options page + track-wheel)
 * globals: DAT_00404818 (cfg: +0x2ac sfx, +0x2e0 (settings-obj +0x30/0x44/60/100/
 *     0x5c), +0x55c profile (0x544 event-screen: +0x6c3-6c5/0x6b4, 0x430d40/60-
 *     sub-mode, page +0x1a12)) page: +0x234 sub-ctx (+0x30 state, +0x160 head),
 *     +0x24c widget-set, +0x264 player-obj, +0x3e0 dirty, +0x560 sel-id, +0x564
 *     timer, +0x568 fade, +0x56c dirty2, +0x570 bit-args, +0x4c0-0x51c slots
 * tables: 0x434578 (page-id), 0x434580 (args), 0x430d40/0x430d60 (save-tests),
 *     0x430c60/0x32db (alloc-args)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c750 (QuadzillaUIPage base),
 *     QuadzillaUIPages_internal_0025c1a0/002842b0, FUN-0025d700, FUN-00234x
 *     prime/002314b0/00232150/00232310/002322a0/00232400/00232580 (widget-hub),
 *     FUN-00233ae0/00233f60/00233f00/00233ca0/00233ce0 (mode-slots), FUN-002344e0
 *     (widget-fetch), FUN-0021c5c0/0021c540 (trophy-harvest), FUN-002ac5b0
 *     (settings-arg), FUN-0021ff20 (settings-request), FUN-002f9b00/002f9ca0
 *     (page-hub-walker), FUN-0027x (?), FUN-0033ba80/0033b4f0/0033b970/0039e778:
 *     not-here; FUN-00234270 (widget-fetch2), FUN-00189bf0 (set-label), FUN_
 *     00255180 (sfx), FUN-001039d0/00103ee0/00103e30/00103f20/00103e70 (alloc/
 *     free), Parameterblocks_internal_001412c0/00141310/00141630, FUN-002f8a60/
 *     002f8a80 (settings-harvest), QuadzillaUIObjects_internal_0033b5a0
 *     (fetch objs), FUN-002646e0 (page-mgr-sync)
 * vtable: 0x45c410
 */

/* 00283820 (68B) ctor (FUN-0025be60 base; vtable 0x45c410 at obj+8; obj+0x560 =
     0xff; obj+0x568/0x564 = 0) */
QuadzillaUIPageOptions_Main::QuadzillaUIPageOptions_Main() { }
/* 00283870 (116B) dtor (vtable 0x45c410; FUN-002f9b00 (page-0x30->0x160 top-obj);
     FUN-0025c090 base) */
QuadzillaUIPageOptions_Main::~QuadzillaUIPageOptions_Main(short free) { }
/* 002838f0 (140B) ctor-alt (FUN-002f9ca0 (page-0x30->0x160) +
     QuadzillaUIPages_internal_0025c1a0 (p2/3/4/5, 1); FUN-0025d700 (0x434578)) */
QuadzillaUIPageOptions_Main::ctor01_002838f0(u64 self, u64 p2, u64 p3, u64 p4, u64 p5) { }
/* 00283980 (172B) OnFadeRefresh (if page+0x568: walk widget-1 rows (FUN-002344e0
     (page+0x24c, 1) + 0x34-slot count + FUN-00231e80 (i+1)): if child +0x70-fail
     : FUN-0033ba80 (0xff); else: FUN-0033ba80 (page+0x560-id); page+0x568 = 0;
     FUN-00234020 base-refresh) */
void QuadzillaUIPageOptions_Main::OnFadeRefresh(u64 self) { }
/* 00283a30 (980B) Tick (page+0x564 -= arg-1; if page+0x430 == 5 and +0x434 == 0:
     FUN-0021c5c0/0021c540 (profile-harvest page+0x438/0x43c args); walk 8
     widgets (FUN-00234270 (page+0x248, 1, i+1)) vptr+0x8c-hide; per-arg (FUN-
     00189bf0 sel-widget (page+0x24c) set-slots + 0x430d60-label): mode-4 ->
     vptr+0xec (0x88, 4, 0, page+0x42c, 0) + page+0x430 = 0; mode-1 -> vptr+0xec
     (0x8c, 4, 0, page+0x42c, 0) + *event-screen +0x6c5 = 0; else (3 or 0xc) ->
     vptr+0xec (1, 4, 0, page+0x42c, 0) + *event-screen +0x6c5 = 0 to-clear;
     mode-set +0x6c3/0x6c4/0x6c5 = 1-fan-mode (widget-8-17 vptr+0x80/0x84/0x88/
     0x8c anim-refresh); FUN-0025c750 base-tick) */
void QuadzillaUIPageOptions_Main::Tick(float dt, u64 self) { }
/* 00283e10 (1180B) OnOpen (FUN-0025d430 refresh; widget-1 (FUN-00234270 (1, 1,
     1)) +0xc0-obj, +0xb0/0xb4/0xb8/0xbc cfg-things -> page+0x560 mode; walk
     widget-count rows (page-idx (FUN-00231e80)): FUN-0033b970 (idx, page-obj +
     0xb0 + (cfg+0xb4 + cfg+0xb8 * (idx-1))); if mode-overflow (cfg+0xbc):
     FUN-00232150 hide-slot; else FUN-00232310 + FUN-002ac5b0 (settings, idx-1)
     -> mode (-1: FUN-00232580 (2) vptr+0x84 + (5) vptr+0x80; else inverted);
     page+0x568 = 1; widget-1 sub (FUN-002344e0 + 0x24c) FUN-00231e80 + FUN$
     002322a0-anim; else +0x70 mode-set: by-mode 0/hold: widget-0x12/0x13 show
     /hide; widget-0xb: f+0x94/0x98 = f+0x7c/0x80 w; f+0xd8/0x78 = 0; f+0xd4 =
     (cfg+0x2e0 + 100) - 1; child vptr+0x80 show; page+0x56c = 0; widget-0x16/
     0x17 vptr+0x18/0x8c/0x84 anim-refresh) */
void QuadzillaUIPageOptions_Main::OnOpen(u64 self) { }
/* 00284440 (312B) SetBit (arg-2 set-a-bits (cfg+0x2e0->+100 count): bits set 1
     walk; page+0x570 |= arg-2-bit; page+0x56c = 1; widget-0x16/0x17 vptr+0x20/
     0x88/0x80 anim-refresh) */
void QuadzillaUIPageOptions_Main::SetBit(u64 self, int p2) { }
/* 00284580 (312B) ClearBit (arg-2 clear-bits (cfg+0x2e0->+100 count): bits set
     1-walk; page+0x570 &= arg-2-bits; page+0x56c = 1; widget-0x16/0x17 vptr+
     0x20/0x88/0x80 anim-refresh) */
void QuadzillaUIPageOptions_Main::ClearBit(u64 self, int p2) { }
/* 002846c0 (1776B) OnMenu (p2==0 idle; widget-0x248-based-row; by-key: 0x25/0x26
     (dpad): if not-page+0x248-slot: fetch row (FUN-00231e80 (FUN-002344e0 (1)-
     -ptr 0x24c-set + 0x34 count)); if child +0x70-scene: swap-mode via widget-
     0x12/0x13/0x14/0x15 vptr+0x80/0x84/0x8c; page+0x3e0 = 1; key-0x27 (lb):
     if not-page+0x248-slot and page+0x564 <= 0.0: page+0x3e0 = 1; fetch (cfg+
     0x2e0 + 0x44 sub-obj) vptr+0x8c hide-rows; vptr+0x84 (idx-1, 1); page+0x564
     = 1.0; key-0x28 (rb mirror): if widget-0x248-slot clean: page+0x3e0 = 1;
     page+0x568 = 1; fetch row (FUN-002344e0/0x24c) FUN-00231e80 (idx)+ child
     +0x70 toggle (page+0x3e0-anim (2-mode): (5-mode-suffix vptr+0x80/0x84 +
     widget-0x12/0x13/0x14/0x15 0x80/0x84) + FUN-00284580 (idx-1)); FUN-00255180
     (cfg+0x2ac, 0xd, 0); key-0x29 (back): if not-page-obj +0x44-slot: (vptr+8c
     ()); vptr+0xc8 (1); page+0x3e0 = 1; key-0x2a (save/exit): if page+0x428 ==
     page+0x248 (widget-0x248-slot): widget-0x7 (0x430-0x434 mode): vptr+0xc8 (1)
     if idle; widget-0x89/0x8c/1/0x88: vptr+0xf0 (0, page+0x42c, 0) + FUN-002551
     80 (cfg+0x2ac, 2, 0) sfx + page+0x3e0 = 0; else page+0x3e0 = 1 else if page
     +0x56c: (page-obj +0x44) vptr+0x8c + FUN-0021ff20 (profile-arg, page+0x570);
     event-screen +0x6b4 = page+0x570 arg-args; if event-screen +0x6c5 clean:
     vptr+0xc8 (1) + page+0x3e0 = 1; else FUN-00333360 (page+0x438, page+0x43c
     [arg-suffix] + FUN-002646e0; page+0x3e0 = 1); FUN-00234110/00234130 (FUN_
     0025c510 base)) */
void QuadzillaUIPageOptions_Main::OnMenu(u64 self, long p2, long p3) { }
/* 00284db0 (64B) OnSelAnim (arg-3 == 0 and page+0x428 == 100: vptr+0xf0 (0, page
     +0x42c, 0)) */
void QuadzillaUIPageOptions_Main::OnSelAnim_00284db0(u64 self, u64 p2, long p3) { }
/* 00284df0 (224B) OnFadeInit (arg-3 == 0 and page+0x428 == 0: player-id (**0x264
     < 0 -> 1); vptr+0xec (100, 2, 0, playerId, 0); loop-fan 4-slot: *(f+0x4c0 +
     arg-3 * 4 + 0x51c) = 0 + f+0x4d0-5x slots = 0x3f000000 (on-fan-drive mode)
     + 0x3dcccccd timer (fun-0x4c0-0x4c3 slots)) */
void QuadzillaUIPageOptions_Main::OnFadeInit_00284df0(u64 self, u64 p2, long p3) { }
/* 002842b0 (388B) QuadzillaUIPages_internal_002842b0 shared (FUN-001412c0 stacks
     + 00141630 (0x434580, 0); page+0x570 = 0; walk cfg+0x2e0->+100 count: FUN-
     002f8a60/002f8a80 (settings, idx) + alloc 0x78 (0x430c60/0x32db) + FUN_
     0033b4f0 (1); QuadzillaUIObjects_internal_0033b5a0 (fetch, stacks, arg-a,
     arg-b, page+0x234 -args); FUN-00232150 (hide); FUN-002342d0 (widget-set +
     (idx + 1) arg); if cfg +0x5c slot bit0 (page-mode '01'): page+0x570 |= 1;
     if not-last: page+0x570 <<= 1; FUN-00141310 flush) */
void QuadzillaUIPages_internal_002842b0(u64 self) { }

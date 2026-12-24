/* QuadzillaUIPageProfileStore_Gear - 23 funcs (gear-store legacy pages + base)
 * globals: DAT_00404818 (cfg: +0x2c8 wp-obj (FUN-002f5980/002f65b0/002f63c0/
 *     002f5c10/002f6d70/002f6d80/002f6ca0/002f6cf0/002f58d0 walker), +0x2cc
 *     ATV-store, +0x55c profile (0x544 event-screen: +0x14/0x18/0x1c/0x20/0x24/
 *     0x28 stats, +0x6b8/0x6bc/0x14/0x18-0x28 labels, +0x204/0x205 state-bytes
 *     per-tab (stride 0x3c), 0x9-name, 0xfa4/0xf28 save-slots, 0x1a13 mode,
 *     0x1a0e/0x1a12/0x1a13 nav); page: +0x264 player-obj, +0x248 widget,
 *     +0x428/0x42c pages/34 slots, +0x55c profile, +0x570-0x5f8 (0x570 name,
 *     0x5b0-0x5e8 rows, 0x5ec save-idx, 0x5f0 widget-lb, 0x5f4 fade, 0x5f8 mode),
 *     +0x4c0-0x51c fan-slots (4x-timer))
 * tables: 0x434cd0/0x434d20 (pages), 0x434ce8/%d-str, 0x434cf0/0x406f10+0x434d10
 *     (ext-wall), 0x434d30 (ATV-name/tag), 0x434e28 (alt-tab), 0x433be0/0x433be8
 *     (name), 0x434520-0x434568 (time), 0x434e50/0x434eb0-0x434f40 (pages-ATV)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c680 (QuadzillaUIPage base),
 *     QuadzillaUIPages_internal_0025c1a0, FUN-0025d700, FUN-00151e10, FUN-002f58
 *     d0 (profile-fade), FUN-002559d0/00255180 (sfx), FUN-0021ead0 (mgr), FUN_
 *     00234x-prime/002313e0/002314b0/00232400/002311d0/00231170/00231330/00230fa0
 *     /00230f10/00231f10/00231ec0/00232580/002325c0 (widget-hub), FUN-00233ca0/
 *     00233ce0/00233f60/00233f00/00233e00 (mode-slots), FUN-002b0a70/002b18a0
 *     (widget-profile), FUN-001b3d20 (mesh-set), FUN-00189bf0, FUN-0036f6b0/
 *     0036fa00/0036fb98/0036cb20/0036f788 (strings), FUN-001cde00/001cdc30
 *     (font-arg), FUN-002ff360/002ff570 (arg-fetch), UIWidgets_internal_0023afc0,
 *     FUN-003b4980 (int-to-str), FUN-00324970 (latest-fan), FUN-00323a20/00323ac
 *     0 (save-check), FUN-002aefa0/002aec30 (helper), FUN-00103e30/PSXTexMap_
 *     internal_001599090, FUN-00103e70 free
 * vtables: 0x45b7c0 (gear-base), 0x45b6c0 (legacy-arg), 0x45b5c0 (legacy-arg2)
 */

/* 00293880 (68B) gear-base ctor (FUN-0025be60 base; vtable 0x45b7c0 at obj+8;
     obj+0x560 = 0; +0x564/0x568 = -1) */
QuadzillaUIPageProfileStore_Gear_baseCtor_00293880(u64 self) { }
/* 002938d0 (96B) gear-base dtor (vtable; FUN-0025c090 base; free-arg) */
QuadzillaUIPageProfileStore_Gear_baseDtor_002938d0(long self, short free) { }
/* 00293930 (56B) gear-base OnSwitch (QuadzillaUIPages_internal_0025c1a0;
     FUN-00151e10 (0x414, 3) refresh) */
QuadzillaUIPageProfileStore_Gear_baseOnSwitch_00293930(u64 self) { }
/* 00293970 (364B) gear-base OnOpen (FUN-002f58d0 profile-fade (0, 0); sub-ctx
     +0x30-refresh FUN-002559d0 (page+0x3e4 arg); walk page+0x248 widgets (FUN_
     00233ca0 (i+1, 1)); FUN-00233f60 /FUN-00233e00 (0) mode-slots; if page+
     900: if +0x560: FUN-00233ce0 (page+0x564, +0x568, 0) else (page+0x388, +
     0x38c); FUN-0021ead0 (profile-obj); f+0x394/0x39cd = 0.5-string; if f+0x39
     c: widget-1 label = f+0x39c; if main-availability == 0: vptr+0xec (100, 2,
     0, 1, 1)) */
QuadzillaUIPageProfileStore_Gear_baseOnOpen_00293970(u64 self) { }
/* 00293ae0 (200B) gear-base OnSelect (p2==0 idle; FUN_00234110; key-0x29: page+
     0x3e0 = 1; profile +0x1a0e mode-2: vptr+0xc8 (2); mode-1: vptr+0xc8 (0);
     else 0x3e0 = 0; FUN-0025c510 base) */
QuadzillaUIPageProfileStore_Gear_baseOnSelect_00293ae0(u64 self, long p2, long p3) { }
/* 00293bb0 (108B) gear-base GotoPage (sub-ctx +0x184 = 7; +0x17c = p2 (state);
     if page+900: FUN-00234110/00234130 -> page+0x564/0x568 + page+0x560 = 1) */
QuadzillaUIPageProfileStore_Gear_baseGotoPage_00293bb0(u64 self, u32 p2, u64 p3) { }
/* 00293c20 (52B) legacy-lb ctor (FUN-00293880 base; vtable 0x45b6c0 at obj+8) */
QuadzillaUIPageProfileStore_Gear_legacy_00293c20(u64 self) { }
/* 00293c60 (96B) legacy-lb dtor (vtable 0x45b6c0; FUN-002938d0 base) */
QuadzillaUIPageProfileStore_Gear_legacy_00293c60(long self, short free) { }
/* 00293cc0 (80B) legacy-lb OnSwitch (FUN-00293930 base; FUN-0025d700 (0x434cd0);
     page+900 = 0; FUN-002941e0; FUN-00151e10 (0x414, 3)) */
QuadzillaUIPageProfileStore_Gear_legacy_00293cc0(u64 self) { }
/* 00293d10 (1220B) legacy-lb OnMenu (fetch event-save-save (FUN-00323a20) * 100
     -> FUN-003b4980 (%d-str) widget-0xd label; widget-0xf/0x1f/0x11/0x13 labels
     = event-screen + 0x6b8/0x6bc/0x14/0x18; widget-0x23 = int (+0x18积极的ient)
     / (+0x14) * 100 %d (FUN-003b4980); FUN-00324970 (0x15): if 0-arg: 0x433be
     0 empty else: FUN-002f6d70/002f6d80/002f6ca0/002f6cf0 (0x2cc) ATV-name;
     height +0x1c (0x17) * 0.3048 (if not-event-screen +0x6b0) via FUN-1039d0
     (0x434558; 0x434560-8 mode); sitcom+0x20/0x24/0x28 widgets 0x19/0x1b/0x1d) */
QuadzillaUIPageProfileStore_Gear_legacy_00293d10(u64 self) { }
/* 002941e0 (660B) legacy-lb PopulateMesh (if iRam004a97c8 == 0-fan: if event-
     screen +0x13: widget-0xb FUN-1039d0 (0xa0, 0x104, 0x434cf0, 0x406f10) +
     QuadzillaUIWidgets_internal_002b0a70 + widget-0xb +0x4bc = 0 + FUN-0036fa00
     (+0x1a4, 0x434d10); widget-0xb vptr+0xb8 -> obj+0x2a4 rot-arg; walk 7
     slots: FUN-002f76e0 (auStack_e0 name) + FUN-1039d0 (auStack_1c0 stride-arg)
     + widget-0xb (uVar2 = child-0x2b4-1-obj +0x188-array: FUN-001b3d20 (mesh-
     arg, slot-arg, auStack_e0) 7-slot mesh-load); else: (FUN-002b18a0 via vptr+
     0xb8 walker) reset-req-mode) */
QuadzillaUIPageProfileStore_Gear_legacy_002941e0(u64 self) { }
/* 00294480 (392B) gear-base-load-assets (FUN-002f6ca0 name-snapshot; FUN-1039d0
     (0x433dd0, 0x407350 path-past); ext-strip (. walk) zero-tail (FUN-0036fb98
     + FUN-0036cb20 walk-end); FUN-002ff360 (arg-args); widget-10 vptr+0xe0 =
     FUN-0036fa00 (arg-lst); UIWidgets_internal_0023afc0 -widget-10 +0x1e4 =
     ret; FUN-002ff570) */
QuadzillaUIPageProfileStore_Gear_baseLoadAssets_00294480(u64 self) { }
/* 00294610 (96B) legacy-lb OnOpenRefresh (FUN-00293970 base; FUN-00293d10
     stats-refresh; FUN-00294480 assets; widget-0x21 label = event-screen + 9) */
QuadzillaUIPageProfileStore_Gear_legacy_00294610(u64 self) { }
/* 00294670 (52B) legacy-lb2 ctor (FUN-00293880 base; vtable 0x45b5c0 at obj+8) */
QuadzillaUIPageProfileStore_Gear_legacy2_00294670(u64 self) { }
/* 002946b0 (96B) legacy-lb2 dtor (vtable 0x45b5c0; FUN-002938d0 base) */
QuadzillaUIPageProfileStore_Gear_legacy2_002946b0(long self, short free) { }
/* 00294710 (68B) legacy-lb2 OnSwitch (FUN-00293930 base; FUN-0025d700 (0x434d20);
     FUN-00151e10 (0x414, 3)) */
QuadzillaUIPageProfileStore_Gear_legacy2_00294710(u64 self) { }
/* 00294760 (144B) legacy-lb2 OnPage (walk 8 widget-rows (FUN-00234210 (1, i+1,
     1)); FUN-002f5980 label + FUN-002f5a60 cycle) */
QuadzillaUIPageProfileStore_Gear_legacy2_00294760(u64 self) { }
/* 002947f0 (1272B) legacy-lb2 TilesRefresh (FUN-002f65b0 mode; widget-3/4 vptr+
     0x20 anim; FUN-00294cf0 clear; per-tab state (event-screen +0x204/0x205
     (mode*0x3c)+bit1/2/4 walk: widget tabs 0xd-0xe / 0x12-0x14 / 0x15-0x17 /
     0xf-0x11 (or 0x18-0x19 / 0x20-0x22 / 0x1d-0x1f / 0x1a-0x1c) hide-vptr+0x80);
     if mode-3/2 vptr+0x18; widget-1 label = FUN-002f5980 (name)) */
QuadzillaUIPageProfileStore_Gear_legacy2_002947f0(u64 self) { }
/* 00294cf0 (820B) legacy-lb2 TilesClear (walk widgets 0xd..0x22 (idx 0xd-0x14/
     0x15-0x17/0x18-0x19/0x1a-0x1c/0x1d-0x1f/0x20-0x22): vptr+0x8c + 0x84 clear-
     modes) */
QuadzillaUIPageProfileStore_Gear_legacy2_00294cf0(u64 self) { }
/* 00295030 (2108B) ATV-page OnOpen (profile +0x1a13 mode-2: FUN-002f5980 ->
     f+0x570-suff (9-byte-name-str) + f+0x5b0-0x5e8 row-labels; FUN-0036f6b0
     (f+0x570 vs profile+0xfa4/0xf28 save-slots): if match np: f+0x5ec = 1 else
     mode-0x2cc FUN-002f63c0 save-idx; profile +0x1a10 mode-0xe/0xc/0xb: widget-
     0x21/0x16-0x1e/0x13-0x10b picks (by f+0x5ec == 2 mode); widget-0x12-0x14/
     0x15 vptr+0x88/0x80/0x20 show; widget-8/9 vptr+0x8c/0x84/0x18; f+0x5f0-wid
     get-idx / lb f+0x5f4 = -1.0 (timer-off) or 1.0 (fade-on) + vptr+0xac (0);
     else profile-mode: widgets 0x12-0x15/8/9 vptr+0x8c/0x84/0x18/0x88/0x80/
     0x20; f+0x5f4 = -1.0; FUN-002f58d0 (profile-fade (4, 1)); FUN-00294760
     (page-rows); FUN-00293970 base-refresh; FUN-002f58d0 (profile-fade (4, 1));
     walk 8-rows: FUN-002f5980-sel (FUN-0036f6b0 arg): if-match break (FUN-002f5
     a60 cycle); FUN-00234110/002344e0 (FUN-002313e0 (0)); FUN-002947f0 tiles-
     refresh; widget-0xf (FUN-00234210 (0, 1, 0xf)): f+0x94/0x98 = f+0x7c/0x80 w;
     f+0xd8/0x78 = 0; f+0xd4 = 7; vptr+0x80 show; if 0x1a13 mode-2: FUN_
     002aefa0 (widget, walk-idx); widget-0x11 label = event-screen + 9 name) */
QuadzillaUIPageProfileStore_Gear_ATVPageRefresh_00295030(u64 self) { }
/* 00295870 (428B) ATV-page OnFadeTick (f+0x5f4 >= 0: f+0x5f8 mode-0: if 0 < f+
     0x5f4 < 1: fade = f+0x5f4 * 255.0 else 255.0 (>1), else 0; f+0x5f8-mode-0:
     fade = 255.0 <= 0 else 255.0 (f+0x5f4 >= 1 or 255 * -f+0x5f4 + 255); FUN-
     002f5980 name-match (FUN-0036f6b0) check: if not: vptr+0xac (f+0x5f0 (-1 or
     fade)); else: vptr+0xac (f+0x5f0, 0xff) mode-2; FUN-0025c680 base) */
QuadzillaUIPageProfileStore_Gear_ATVFadeTick_00295870(u64 self) { }
/* 00295d60 (64B) ATV-page OnSelAnim (arg-3 == 0 and page+0x428 == 100: vptr+0xf0
     (0, page+0x42c, 0)) */
QuadzillaUIPageProfileStore_Gear_ATVSelAnim_00295d60(u64 self, u64 p2, long p3) { }
/* 00295da0 (224B) ATV-page OnFadeInit (arg-3 == 0 and page+0x428 == 0: player-id
     (**0x264 < 0 -> 1); vptr+0xec (100, 2, 0, playerId, 0); loop-fan pages+0x3e
     0 + 0x4c0-0x51c slots (arg-3 * 0x10): * = 0 (fan page+0x4c0-ish) + 0x4d0-5x
     slots = 0x3f000000 (fan-drive) height + 0x3dcccccd timer (0x3e0 mode)) */
QuadzillaUIPageProfileStore_Gear_ATVFadeInit_00295da0(u64 self, u64 p2, long p3) { }

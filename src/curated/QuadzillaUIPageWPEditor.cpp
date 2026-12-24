/* QuadzillaUIPageWPEditor - 10 funcs (waypoint-editor stats page)
 * globals: DAT_00404818 (cfg: +0x2c8 wp-event-obj (FUN-002f5a60/002f5af0/002f5c
 *     30/002f5c90/002f63c0/002f6550/002f64f0/002f65b0/002f5980/002f5b90/002f5ce0
 *     walker), +0x55c profile (0x544 event-screen (+0x6b0 units), 0x560 pool));
 *     page: +0x24c widget-set, +0x550 idle, +0x560/0x564 seq-mode, +0x3e0 dirty,
 *     +0x264 player-obj
 * tables: 0x434510 (page-id), 0x434520 (zero-time), 0x434530/0x434540 (ovf/neg
 *     ovf), 0x434550 (rank-arg), 0x434558 (dist-arg), 0x434560/0x434568 (units),
 *     0x433be0/0x433be8 (name)
 * formats: mm:ss.cc manual format (f * 100 + 0.5 / 6000 / 100 hex; '-' prefix
 *     if neg)
 * constants: 5999.99 clamp, 0.3048 meter-to-feet
 * helpers: FUN-0025be60/0025c090/0025c510/0025c680/0025c750/0025d430/0025d700
 *     /0025c1a0 (QuadzillaUIPage base), FUN-00234130/00234110/00234210/00234270
 *     /002344e0/00230fa0/00230f10/00231330/002313e0/00231e80 (widget-hub), FUN-
 *     00233ae0/00233f60/00233f00 (mode-set), FUN-00189bf0, FUN-00151e10, FUN_
 *     002f58d0 (profile-fade), FUN-002f5980/002f5b90/002f5c10/002f5a60/002f5af0/
 *     002f5c30/002f5c90/002f63c0/002f6550/002f64f0/002f65b0/002f5ce0 (wp-fan),
 *     Fun-00331970 (fetch-wp-rows), FUN-0036fa00 (str-copy), FUN-001039d0 (mem
 *     -init), FUN-00283140/00282640/00282600/00282510/002822e0/00282270 (page-fan
 *     -helpers), FUN-00103e70 free
 * vtable: 0x45c610
 */

/* 00281dd0 (56B) ctor (FUN-0025be60 base; vtable 0x45c610 at obj+8;
     obj+0x560 = 0) */
QuadzillaUIPageWPEditor::QuadzillaUIPageWPEditor() { }
/* 00281e10 (96B) dtor (vtable; FUN-0025c090 base) */
long QuadzillaUIPageWPEditor::~QuadzillaUIPageWPEditor(short free) { }
/* 00281e70 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN-0025d700
     (0x434510); FUN-00151e10 (0x414, 3)) */
u64 QuadzillaUIPageWPEditor::OnSwitch(u64 self) { }
/* 00281ec0 (96B) OnOpen (obj+0x564 = -1; FUN-002f58d0 profile-fade (0, 0);
     FUN-0025d430 refresh; FUN-00282510 mode-slots; FUN-00282600 page-refresh;
     FUN-002822e0 label-refresh) */
u64 QuadzillaUIPageWPEditor::OnOpen(u64 self) { }
/* 00281f20 (840B) OnMenu (p2==0 idle; sel = FUN-00265b0 (wp-obj mode-0..3):
     key-0x26/0x25 (dpad down/up): mode-2/3 widget-larger 2/1-else-vptr+0x9c/
     0xa4; else-mode 3/2 min or max-arg via FUN-00233ae0 (0, 1-or-2) + page
     +0x3e0 = 1; key-0x23/0x24 (lb/rb): mode-3: FUN-002f6550/002f64f0 (player-idx
     -=2, 0); mode-2: FUN-002f5c90/002f5c30; mode-1: FUN-002f5af0/002f5a60; else
     page+0x3e0 expand (or 0 for 0x24); FUN-00282510 + FUN-00282600 + FUN-00282
     2e0 refresh; key-0x29: vptr+0xc8 (1) + page+0x3e0 = 1; FUN-0025c510 base) */
void QuadzillaUIPageWPEditor::OnMenu(u64 self, long p2, long p3) { }
/* 00282270 (104B) OnMenuEnd (page+0x564 != -1: widget-3-2-3 (FUN-00234270 (3, 2,
     3)) vptr+0xac (page+0x564); page+0x564 = -1; FUN-0025c680 base) */
void QuadzillaUIPageWPEditor::OnMenuEnd(u64 self) { }
/* 002822e0 (552B) RefreshHeader (FUN-002f5980 (0x30 u32) + FUN-002f5b90 (0x40
     u32) vec-copy; FUN-002f5ce0 lock-check; widget-1 label = cp-vec; widget-2
     label = cp-name (FUN-002f5b90 (0x10c arg) + mode of cp-vec arg); if wp-obj
     mode-2/3: widget-3 label = 0x433be0 (empty); widget-3-3 = FUN-00231330 (0)-
     slot-refresh; page+0x564 = 100; else if mode-0/1: widget-3 label = (cfg+
     0x298 (0x298 mode-track 0x40-stride + depth-mode 0x40) FUN-0032ab (0x298 c
     on-text) + (idx*0x40 + 0x17b0); widget-3-3 = FUN-00231330 (1) show; FUN-
     00230f10 mode; if player-objs id != 3: FUN-002311d0 (0x24c-pasted-arg);
     page+0x564 = 0xff) */
QuadzillaUIPageWPEditor::RefreshHeader(u64 self) { }
/* 00282510 (232B) RefreshMode (sel by FUN-002f65b0: mode-1/0: FUN-00233f60 (5, 4)
     + FUN-00233f00 (6) show-rows; page+0x560 = 1; mode-3/2: (4, 6) + (5) hide
     mode: page+0x560 = 0; else: (5, 6) + (4) mode-1) */
void QuadzillaUIPageWPEditor::RefreshMode(u64 self) { }
/* 00282600 (56B) RefreshLabels (page+0x560 == 0: FUN-00283140 else FUN-00282640) */
QuadzillaUIPageWPEditor::RefreshLabels(int self) { }
/* 00282640 (2816B) RefreshRaceData (FUN-002f5980 (0x30 u32) + FUN-002f5b90 (0x40
     u32) vec-copy; FUN-00331970 (page+0x560 fan, wp-vec args) -> rows; walk 3
     ranks: (f-scan) per-row (rank-time + row+0xc name/0x40 rank-2; manual
     mm:ss.cc format (6000 / 100-arg) '-' prefix if neg; 0x434520/0x434530/0x434540
     ovf-or-zeros); widget-0x4 (if lb) or 0x6 (else) via FUN-00189bf0 labels
     4/5/9+10, 9/10/3+8/0xb+0xc/0xb/0xc-…-0xe (FUN-001039d0 + rank-i+1 tags);
     row-3 float 0x1c-94 + 0x90-name + row-6c-0x68 + 0x3048 (height, un cis-c):
     0x434550/0x434560/0x434568 mode-suffix; widget-0x10-0x14 (FUN-00189bf0)) */
QuadzillaUIPageWPEditor::RefreshRaceData(u64 self) { }

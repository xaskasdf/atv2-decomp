/* QuadzillaStuntText - 14 funcs (race stunt-text overlay + billboard-tag 3D)
 * globals: DAT_00404818 (cfg: +0x298 event-screen (+0x7d8 in-event, +0x36d,
 *     +4 mode, +0x544 sound, +0x8/0x1890 SFX-args), +0x29c manager (+0x88
 *     player-count), +0x2a0 (fan +0x4c8 tex)); iRam004a95e0 (racer-root +0x30/
 *     +0x40), uRam004a9540-0x4c (facing-vec)
 * tags/tables: 0x43ae08/0x43ae20 (inst-count), 0x43b0e8/0x43b130/0x43b138
 *     (pool-hooks), 0x43b038-0x43b068 (fade-args: 0.1/0.3/0.1/1.6), 0x43b0f0
 *     (color), 0x433a88 (empty)
 * fields: f+0x3c event-display (0x4-rows, +0xc count, +0x10/0x14 anchors),
 *     +0x44 slot, +0x60/0xcc pairs, +0x88/0x9c/0x98/0xa0 row-idx, +0xb0 row-count,
 *     +0xb4/0xb8/0xbc sel-row, +0xc0/0xc4 fade/color, +0x130-0x13c flash,
 *     +0x140-0x158 grow-state (0x144 rate, 0x148 cur, 0x14c mode 0..3, 0x150
 *     loop, 0x154 timer), +0x160-0x16c fade-args, +0x168 vtable (0x45ef30
 *     billboard), +0x1d0-0x200 (billboard 3D state)
 * vtables: 0x45f000 (stunt-text), 0x45ef30/0x45ef38 (billboard-tag)
 * helpers: FUN-002e16b0/002e1770/002e1850/002e18b0/002e1c70/002e1cb0 (base),
 *     FUN-002e00c0 (tag-pos-apply), FUN-002b5610 (text-width), FUN-00322d80
 *     (SFX), FUN-002deb30 (pool-arg), FUN-002484c0 (racer-fetch), FUN-00370320
 *     (pool-hook), FUN-00141810/001421b0/00142200/00142330 (per-item-parse),
 *     FUN-001039d0, FUN-001b10d0/001b1140/001b1430 (PSXRenderableObject),
 *     soultree_internal_00168080, FUN-00167a00/00168120 (model-refresh), FUN_
 *     001ab0e0/001ab180 (cos/sin), FUN-0036cb20 (zero-mem), FUN-00103e70 free
 */

/* 002e46a0 (96B) dtor (vtable 0x45f000; FUN-002e1850 base; free-arg) */
long QuadzillaStuntText::~QuadzillaStuntText(short free) { }
/* 002e4700 (1464B) OnMenuDraw (arg-2 = in-event ? FUN-0021d9f0 (racer-count) : 4;
     FUN-002e16b0 base; walk event-rows +0xc: if row-fn == FUN-002deb30 (active):
     fetch vptr+0x28 pos -> row-pair (f+0x60/0xcc slots by f+0xb0); f+0x88 [row]
     = row-idx; if f+0xb0 < arg-2 and racer-bit0x4 (iRam004a95e0 +0x40->+0x34 rows):
     f+0xb8/0xb4 = row/idx; f+0xbc = racer+0x28-row; child vptr+0x34 (f+0xc4
     color) x2; f+0x140 = child vptr+0x58 (max-w); f+0xb0++;
     clear rows f+0xb0..5; if event +0x8: if cfg+0x36d clean or cfg+4 == 2:
     **event+0x10 = 0 (hide); else: max-w = max (FUN-002b5610 row-widths); center
     x via pos-pair diff; sound-len FUN-00322d80 -> FUN-002e5010 center; walk
     rows: child +0x18 x-offset += idx * 2 * +0xc; FUN-002e00c0 (x2 pairs);
     f+0xcc/0xd0 slots += offset) */
void QuadzillaStuntText::OnMenuDraw_002e4700(u64 self, u64 p2, u64 p3) { }
/* 002e4cc0 (556B) ctor-full (if f+0x44 == -1: = 0xb; FUN-002e18b0 base; walk
     event-rows: vptr+0x20 (pool-id) vs FUN-00370320 (0x43b0e8): f+0x9c [cnt] =
     row-idx; if f+200 == -1: f+200 = child vptr+0x38 (color); FUN-001421b0 (0x43
     ae08 count) + FUN-1039d0 (0x104, 0x43ae20) + FUN-00141810 (instance-ok):
     FUN-00142200 fade-args (0x43b038-0x43b068: 0.1/0.3/0.1/1.6) -> f+0x160-0x16c
     ; FUN-00142330 (0x43b0f0 rgb) -> f+0xc4 color; FUN-002e1770 base) */
QuadzillaStuntText::CtorFull_002e4cc0(u64 self, u64 p2) { }
/* 002e4ef0 (288B) ResetRows (FUN-002e5440 (i, 5, 0) x5 + clear +0x88/0x9c row-
     anchors; then walk 5 racers (FUN-002484c0 (iRam004a95e0 +0x30)): if valid:
     **event+0x14 [+0x88 [i]] = 1 (+0x9c slot); FUN-002e5440 (racer-idx, racer+40
     (0x28), 0) restore) */
void QuadzillaStuntText_ResetRows_002e4ef0(u64 self) { }
/* 002e5010 (320B) CenterText (VU0 pos-pair diff (f+0x9c/0xa0 rows); x-center =
     row[pos-arg] - half-diff; **event+0x10 = x, +0x14 + y-half) */
void QuadzillaStuntText_CenterText_002e5010(int self, int p2) { }
/* 002e5150 (744B) Tick (grow-state machine f+0x14c: 0 (grow-in): timer f+0x154
     -=dt; if <= 0: mode 1, timer = f+0x164; else f+0x148 += rate * dt, f+0x158
     = 1; 1 (hold): timer out: f+0x150 loop? mode 2 (rate = (cur - target) / f+
     0x168) else mode 3 (target-set); 2 (grow-out): mode 3 at end; walk rows f+
     0xb0: if f+0x108-flag: f+0xd0-slot lerp by f+0x11c timer (target f+0x100
     [f+0xf4-row]); at end: flag 0 + if row == f+0xb8 (sel): f+0x130/0x138/0x13c
     flash-set + FUN-002e5530 (grow-anim (f+0x16c, f+0x160)); child vptr+0x24
     (f+0xcc-pair); FUN-002e1c70 base) */
void QuadzillaStuntText::Tick(float dt, u64 self) { }
/* 002e5440 (228B) SetRowMode (f+0xf4 [arg-2] = arg-3 - 1; arg-4 == 0: timer 0,
     f+0xd0 = target, flag 0, child vptr+0x24 apply; else if flag 0 and target !=
     cur: flag 1 + timer = f+0xc0; if arg-2 == f+0xb8: f+0x134 = 1) */
void QuadzillaStuntText_SetRowMode_002e5440(int self, int p2, int p3, long p4) { }
/* 002e5530 (48B) StartGrow (f+0x15c = 1; f+0x154 = arg-2; f+0x144 = (arg-1 - f+
     0x140) / arg-2; f+0x150 = arg-4; f+0x148 = f+0x140; f+0x14c = 0) */
void QuadzillaStuntText_StartGrow_002e5530(float p1, float p2, int self, u32 p4) { }
/* 002e5560 (136B) ShrinkAll (if f+0x140 == 0: f+0x140 = child vptr+0x58 (max-w
     of f+0xb4-row); f+0x154 = 0; f+0x14c = 3; f+0x148 = f+0x140; f+0x158 = 1;
     f+0x134 = 1; f+0x130 = 0) */
void QuadzillaStuntText_ShrinkAll_002e5560(int self) { }
/* 002e55f0 (492B) LateTick (if f+0x134: walk f+0x9c rows: child vptr+0x34 (f+
     200 color) + vptr+0x54 (f+0x140 max-w); f+0x134 = 0; if f+0x130: child (f+
     0x13c-row) vptr+0x34 (f+0x138); f+0x130 = 0; if f+0x158 and f+0xbc: child
     (f+0x98 [f+0xbc]) vptr+0x38 (color) vs f+0x200: vptr+0x54 (f+0x140 or f+
     0x148 by match); FUN-002e1cb0 base) */
void QuadzillaStuntText_LateTick_002e55f0(u64 self) { }
/* 002e57e0 (80B) Billboard-tag ctor (FUN-001b10d0; vtable 0x45ef30 at obj+0x168
     + 0x45ef38 at obj+0x10; VU0-zero sqc2 f+0x1e0; f+0x1d8/0x1d4 = 0) */
QuadzillaStuntText::BillboardTag_002e57e0(u64 self) { }
/* 002e5830 (108B) Billboard-tag dtor (vtables; PSXRenderableObject_internal_
     001b1140 base; free-arg) */
long QuadzillaStuntText_BillboardTag_002e5830(long self, short free) { }
/* 002e58a0 (484B) Billboard-config (f+0x1d8 = p5 (owner); f+0x1d4 = p7; FUN-
     001b1430 base; f+0x1dc = p1 (y-arg); copy uRam004a9540-0x4c facing-vec ->
     f+0x1e0-0x1ec; zero-mem f+0xc0-0x100 + mirrors; soultree_internal_00168080
     (model, cfg+0x2a0 -> +0x4c8 tex, 2); FUN-00167a00 refresh; f+0x200 = 3.0
     (0x40400000); f+0x1f8 = 0; per-player-count (cfg+0x29c +0x88): 4/3: f+0x1fc
     = 1.2, f+0x1dc = 0.28; 2: 1.6/0.28; 1: 0.68/0.28; f+0x1d0 = p6 (flags);
     flags bit1: f+0x1f0/0x1f4 = cos/sin (FUN-001ab0e0/001ab180 of p2 angle) else
     1.0/0; return self + 8) */
QuadzillaStuntText::BillboardConfig(u32 p1, u32 p2, int self, u64 p4, u32 p5, u32 p6, u32 p7) { }
/* 002e5a90 (680B) BillboardTick (flags bit1-gate (byte +3): project pos via
     owner-mat (f+0x1d8->+0xc0-0x188 mats) * (f+0x1f8/0x1fc offsets) + f+0x200
     scale + +0x180-0x188 -> f+0xf0-0xf8; normalize facing (f+0x1e0/0x1e8) via
     rsqrt * f+0x1dc; per-flags build basis f+0xc0-0xe8 (bit0: full mat w/ f+
     0x1e4; bit1: cos/sin (f+0x1f0/0x1f4); else flat); FUN-00168120 refresh) */
u32 QuadzillaStuntText_BillboardTick_002e5a90(int self) { }

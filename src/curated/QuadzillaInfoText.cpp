/* QuadzillaInfoText - 20 funcs (race info-text overlay + stunt-text base + HUD)
 * globals: DAT_00404818 (cfg: +0xa6 mode, +0xb7, *DAT (mgr +0xc0)); iRam004a95e0
 *     (racer-root +0x40/+0x1c4), fRam004a9510-0x18 (white rgb)
 * tags/tables: 0x43adf0/0x865/0x875/0x87a/0x991/0x99d, 0x43ae08/0x43ae20 (inst),
 *     0x43b038-0x43b068 (fade-args 0.1/0.3/0.1/1.6), 0x43b080/0x43b090/0x43b0a0
 *     (args), 0x43b0b8/0x43b0c8 (anim-names), 0x43b0d8
 * fields: f+0x30/0x34 pos, +0x38 slot-idx, +0x40 roster, +0x44 slot, +0x50-0x88
 *     text-slots (4x: +0x50 sprite, +0x78 chain-head, +0x88 cur, +0x98 count),
 *     +0x60 count, +0x68/0x6c/0x70/0x74/0x78/0x7c grow-state (mode 0..3, rate,
 *     cur, target 100), +0x80-0x8c fade-args, +0x8c, +0x90-0xb8 (rgb lerp),
 *     +0xbc/0xc0/0xc4 target-color, +0xcc-0xe4 (shadow lerp +0xd4 cur), +0xe8
 *     racer, +0xec flag, +0xf0/0xf4 ghost-gate
 * vtables: 0x45f080 (info-text), 0x45f000 (stunt-text-family)
 * helpers: FUN-002e1800/002e1850/002e18b0/002e1c70/002e1cb0 (base), FUN-002e00
 *     c0 (tag-pos-apply), FUN-002b4f30 (PSX-screen-text), FUN-001a98a0 (trans-obj
 *     -ctor), FUN-00103e30/001039d0/00103f20/00103e70 (alloc/free), FUN-00141810/
 *     001421b0/00142200/00142330 (per-item-parse), FUN-0014dfd0 (anim-obj ctor),
 *     FUN-0036fb98/00370160 (strncpy), FUN-0036e7a0 (rand), FUN-00105d50
 *     (event-base-dtor)
 */

/* 002e2b30 (72B) SetSlotPos (row f+0x50 [arg-2]: child vptr+0x24 (arg-3/4 pos)) */
void QuadzillaInfoText_SetSlotPos_002e2b30(int self, int p2, int p3, int p4) { }
/* 002e2c30 (184B) Tick (walk f+0x60 slots: if +0x98 count != 0 and chain-timer
     (+0x88->+0x44) >= +0x40: FUN-002e2f80 (pop); FUN-001064b0 base) */
void QuadzillaInfoText::Tick(float dt, u64 self) { }
/* 002e2cf0 (656B) ShowText (args (fade, hold, slots-obj, str, from, to, skip):
     clamp range (f+0x60 count); walk slots (skip == slot-arg-7): if arg-6: FUN-
     002e3080 (reset); fetch chain-tail (+0x88): walk to last (+0x48) with +0x40
     timer > 0; strncpy (FUN-0036fb98/00370160 clamp 0x3f) + null; timer = arg-1
     ; if head empty (+0x40 == 0): FUN-002e2f80 (shift); f+0x98++; if head ==
     new: sprite vptr+0x1c (show) + vptr+0x54 (hold arg-2 or f+100); if count > 3:
     drop-head (f+0x88 = +0x48, count = 3); if count > 1 and timer > 1.0: = 1.0) */
void QuadzillaInfoText_ShowText_002e2cf0(float p1, float p2, u64 p3, u64 p4, int p5, int p6, int p7) { }
/* 002e2f80 (252B) PopSlot (if head-timer > 0: count--; head: str[0] = 0, timer/fade
     = 0; head = +0x48 next; if count != 0: skip empty-heads (walk +0x48); sprite
     vptr+0x1c (next-str); if count > 1 and next-timer > 1.0: = 1.0) */
void QuadzillaInfoText_PopSlot_002e2f80(int self, int p2) { }
/* 002e3080 (76B) ResetSlotChain (walk 3-node chain (f+0x78 [arg-2]): str[0] = 0,
     timer/fade = 0); f+0x98 count = 0) */
void QuadzillaInfoText_ResetSlotChain_002e3080(int self, int p2) { }
/* 002e30d0 (336B) ctor (FUN-002e1800 base; vtable 0x45f080 at obj+8; f+0x60-0x
     f4 mostly 0; f+0x68/0x6c = 1.0; f+0x70 = 3 (mode-done); copy uRam004a9510-8
     rgb into f+0x90-0xb4 (4x); f+0xc0 = 0x437f0000 (255.0)) */
QuadzillaInfoText::QuadzillaInfoText() { }
/* 002e3220 (96B) dtor (vtable; FUN-002e1850 base; free-arg) */
long QuadzillaInfoText::~QuadzillaInfoText(short free) { }
/* 002e3640 (1328B) Tick-full (f+0x60 timer -= dt; gate flags (racer +0x30 bit0x80
     or +0x928; ghost f+0xf0/f+0x4-race-match); if timer out and mode-3 and racer
     +0x918 == 0: vptr+0x18 (hide), return 1; per f+0xec: show/hide sub-anim (f+
     0x40 +0x150 [f+0x38] vptr+0x1c/0x20); grow-state (f+0x70 0..3: grow-in/hold/
     grow-out/done with f+0x78 timer, f+0x6c cur vs target f+100, rates f+0x68,
     loop f+0x74/f+0x88, f+0x7c dirty); rgb-lerp (f+0xb4 timer, rates f+0x9c-0xa4
     -> f+0xa8-0xb0, f+0xb8 dirty); shadow-lerp (f+0xd8 timer, rate f+0xd0 -> f+
     0xd4, f+0xdc dirty); shake (f+0xe4 timer: rand +-3.0 jitter per row (FUN-003
     6e7a0), at end FUN-002e00c0 restore x2); f+0xec = gate; FUN-002e1c70 base) */
u64 QuadzillaInfoText::TickFull_002e3640(float dt, u64 self) { }
/* 002e3b70 (252B) Respawn (if mode-3: f+0x60 = 2.0 (0x40000000); head-sprite vptr
     +0x1c hide; walk f+0x3c rows (+0xc count): if child +4: child+0x2c vptr+8 (0)
     ; if not-bit0x1-active (byte +0x29) and racer +0x30 bit0 clear: FUN-002e4000
     (reset-appear) + vptr+0x20) */
void QuadzillaInfoText_Respawn_002e3b70(u64 self) { }
/* 002e3c70 (256B) OnMenu (arg-2 == 0: FUN-002e3e00 (rgb-lerp-setup f+0xbc/f+0xc0
     vec); FUN-002e3f60 (shadow-lerp f+0xe0); FUN-002e3ff0 (f+0xe4 = 1 shake);
     else: if arg-3 > 1: FUN-1039d0 (0x28, 0x43b0d8) + row-1 vptr+0x1c; FUN-002e3
     d70 (grow-args (f+0x8c, f+0x80)); f+0x40 +0x150 [f+0x38] vptr+0x20 show; f+
     0x40 +0x160 vptr+0x1c hide; row-1 child+0x2c vptr+8 (0)) */
void QuadzillaInfoText_OnMenu_002e3c70(u64 self, long p2, long p3) { }
/* 002e3d70 (136B) StartGrow (f+100 = row vptr+0x58 (target); f+0x78 = arg-2; f+
     0x68 = (arg-1 - target) / arg-2; f+0x74 = arg-4; f+0x6c = target; f+0x70 =
     0 (mode grow-in)) */
void QuadzillaInfoText_StartGrow_002e3d70(float p1, float p2, int self, u32 p4) { }
/* 002e3e00 (352B) SetupColorLerp (cur rgb = row vptr+0x38 (u32 -> 3 bytes) -> f+
     0x90-0x98; rates = (f+0xc0-vec [arg-3] - cur) / arg-1 -> f+0x9c-0xa4; cur-
     copy -> f+0xa8-0xb0; f+0xb4 = arg-1) */
void QuadzillaInfoText_SetupColorLerp_002e3e00(float p1, int self, float *p3) { }
/* 002e3f60 (140B) SetupShadowLerp (f+0xcc = row vptr+0x40 (short shadow); f+0xd0
     = (arg-3 - f+0xcc) / arg-1; f+0xd4 = f+0xcc; f+0xd8 = arg-1) */
void QuadzillaInfoText_SetupShadowLerp_002e3f60(float p1, int self, int p3) { }
/* 002e3ff0 (8B) SetShake (f+0xe4 = arg-1) */
void QuadzillaInfoText_SetShake_002e3ff0(u32 p1, int self) { }
/* 002e4000 (712B) AppearReset (if f+100 == 0: f+100 = row vptr+0x58; if rgb ==
     fRam-004a9510-8 white: refresh cur from vptr+0x38; if f+0xcc == 0: from vptr+
     0x40; f+0x78 = 0; f+0x70 = 3; f+0x6c = f+100; f+0x7c = 1; f+0xb4 = 0; rgb-
     copy (f+0x90-8 -> f+0xa8-b0); f+0xb8 = 1; f+0xd8 = 0; f+0xd4 = f+0xcc; f+
     0xdc = 1; f+0xe4 = 0; f+0xec = 0; walk f+0x3c rows: FUN-002e00c0 (restore);
     f+0x40 +0x184 [f+0x38] sprite vptr+0x54 (f+0x6c); f+0x40 +0x150 [f+0x38]
     vptr+0x20 (show)) */
void QuadzillaInfoText_AppearReset_002e4000(int self) { }
/* 002e42d0 (448B) LateTick (if f+0x7c: row-0 vptr+0x54 (f+0x6c) + f+0x40 +0x184
     [f+0x38] vptr+0x54; f+0x7c = 0; if f+0xb8: rgb-pack (f+0xa8-0xb0 -> u32) ->
     row-0/row-1 vptr+0x34; f+0xb8 = 0; if f+0xdc: shadow (f+0xd4 short) -> row-
     0/1 vptr+0x3c; f+0xdc = 0; FUN-002e1cb0 base) */
void QuadzillaInfoText_LateTick_002e42d0(u64 self) { }
/* 002e4490 (44B) RespawnAlt (FUN-002e4000 (reset) + FUN-00105d50 (base)) */
void QuadzillaInfoText_RespawnAlt_002e4490(u64 self) { }
/* 002e44c0 (476B) StuntText-base ctor (FUN-002e1800 base; vtable 0x45f000 at obj
     +8; FUN-001a98a0 x5 (f+0x60-0x88) + x4 (f+0xcc-0xf4); clear slot-arrays (f+
     100/0x60/0xd0/0xcc/0xf4/0x108/0x88/0x9c); f+0xb0 = 0; f+0xc0 = 0.3 (0x3e9999
     9a); f+0xc4 = 0xffff00; f+200 = -1; f+0x138 = -1; f+0x144/0x148 = 1.0; f+
     0x14c = 3) */
QuadzillaInfoText::StuntTextBase_002e44c0(u64 self) { }
/* 002e27e0 (848B) QuadzillaOverlays_internal_002e27e0 ctor-full (if f+0x44 == -1
     : = 3; FUN-002e06c0 (display-load); f+0x60 = arg-4 slot-count; head-vtable
     vptr+100 (u32-id) + +0x58 (max-w -> f+100); walk slots: alloc sprite (0x43
     adf0/0x865) + FUN-002b4f30 -> f+0x50 [i]; child vptr+0xc (id, +4, 0x40, 0);
     copy head-attrs (vptr+0x20 str / +0x38 rgb / +0x68 font / +0x40 shadow / +
     0x48 pad / +0x60 wrap) via vptr+0x1c/0x34/0x68/0x3c/0x44/0x5c/0x54 (f+100);
     pos = f+0x30/0x34 + head +0x1c/0x20 (vptr+0x4c); alloc str-chain x3 (0x875/
     0x87a tags) -> f+0x78/0x88 (+0x48 links, +0x48-tail -> head)) */
QuadzillaOverlays_internal_002e27e0(u64 self, u64 p2, u64 p3, u32 p4) { }
/* 002e3280 (960B) QuadzillaOverlays_internal_002e3280 ctor-alt (if f+0x44 == -1
     : = 4; FUN-002e18b0 base; FUN-001421b0 (0x43ae08) + FUN-1039d0 (0x43ae20) +
     FUN-00141810 (instance-ok): FUN-00142200 fade-args (0x43b038-0x43b068) -> f+
     0x80-0x8c; FUN-00142200 (0x43b080 1.0) -> f+0xbc; FUN-00142330 (0x43b090 rgb)
     -> f+0xc0-0xc8; FUN-00142200 (0x43b0a0 2.0) -> f+0xe0; if f+0x40 +0x150
     [f+0x38] == 0: alloc anim-obj (0x1d0, 0x43adf0/0x991) + FUN-0014dfd0 (cfg->
     mgr +0xc0, cfg[0xb7], 1); vptr+0x18 (0x43b0b8, 0x81, 1): if fail: vptr+8 (1)
     + slot = 0 else vptr+0x2c (100); f+0x40 +0x160 same (0x99d/0x43b0c8); f+0xe8
     = racer (iRam004a95e0 +0x40->+0x34 [f+0x38]); if cfg[0xa6] +4 == 8: f+0xf0 =
     1, f+0xf4 = iRam004a95e0 + 0x1c4 (ghost-gate)) */
QuadzillaOverlays_internal_002e3280(u64 self, u64 p2) { }

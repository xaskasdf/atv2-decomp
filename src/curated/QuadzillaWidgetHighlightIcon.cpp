/* QuadzillaWidgetHighlightIcon - 13 funcs (UI highlight-icon widget w/ slide-in)
 * helpers: FUN-00239360/002393a0/00239420 (UIWidgets base), FUN-00235180
 *     (UIWidget-tick), FUN-002b4bd0 (PSX-screen-refresh), FUN-00106370 (base),
 *     FUN-002af060 (font-idx), FUN-00142200/00141ca0/001421b0 (per-item-parse),
 *     FUN-00103e70 free, FUN-00121cb0 (key-press-check), FUN-00233ae0
 * vtable: 0x45d610
 * fields: f+0x68 (font), +0x70 sel-id, +0x78 slide-t (neg = out), +0x7c/0x80
 *     pos, +0x84-0x90 extents, +0x94/0x98 cur-pos, +0x9c-0xb0 (4 slide-offsets),
 *     +0xb4 flag, +0xb8/0xbc font-ids, +0xc0-0xd0 zero, +0xd4/0xd8/0xdc/0xe0
 *     slide-frame counters, +0xe4 enabled
 */

/* 00239940 (12B) SetId (f+0x34 = p2) */
u64 QuadzillaWidgetHighlightIcon_SetId_00239940(u64 self, u32 p2) { }
/* 00239950 (48B) Refresh (FUN-002b4bd0 (f+0x68); FUN-00106370 base) */
void QuadzillaWidgetHighlightIcon_Refresh_00239950(u64 self) { }
/* 00239a20 (100B) SelChanged (if f+0x70 != p2: child (f+0x68 -> +0x3c-obj):
     child[2]-vptr+0x14; f+0x70 = *child) */
void QuadzillaWidgetHighlightIcon_SelChanged_00239a20(int self, int p2) { }
/* 002ae840 (176B) ctor (FUN-00239360 base; vtable 0x45d610 at obj+8; f+0x78-
     0xb4 = 0; f+0xb8/0xbc = -1; f+0xe4/0xe8 = 1) */
QuadzillaWidgetHighlightIcon::QuadzillaWidgetHighlightIcon() { }
/* 002ae8f0 (96B) dtor (vtable; FUN-002393a0 base; free-arg) */
long QuadzillaWidgetHighlightIcon::~QuadzillaWidgetHighlightIcon(short free) { }
/* 002ae950 (612B) ctor-full (UIWidgets_internal_00239420 base; f+0x7c/0x80 =
     font-dims (f+0x68-obj); FUN-00142200 loads (0x436ff8/0x437008/0x437018/
     0x437028 slide-offsets, 0x437038/0x437048 times) into f+0x9c-0xb0;
     FUN-00141ca0 (0x437058/0x437068 fonts, 0x40) + FUN-002af060 -> f+0xb8/0xbc
     (if equal: f+0xe4 = 0); FUN-001421b0 (0x437080/0x4370a0 slide-frames) ->
     f+0xd4/0xdc; f+0x94/0x98 = f+0x7c/0x80; f+0x84-0x90 extents (+/- offsets)) */
QuadzillaWidgetHighlightIcon::CtorFull_002ae950(u64 self, u64 p2, u64 p3) { }
/* 002aebc0 (40B) OnSel (FUN-00239940 SelChanged) */
u64 QuadzillaWidgetHighlightIcon_OnSel_002aebc0(u64 self) { }
/* 002aec30 (8B) SetEnabled (f+0xe4 = p2) */
void QuadzillaWidgetHighlightIcon_SetEnabled_002aec30(int self, u32 p2) { }
/* 002aec40 (212B) SetPos (f+0x7c/0x80 = p1/p2; slide-t f+0x78: if > 0: f+0x94/
     0x98 = pos + t * +offsets (0x9c/0xa0); else pos + t * -offsets (0xa8/0xac)) */
void QuadzillaWidgetHighlightIcon_SetPos_002aec40(float x, float y, int self) { }
/* 002aed20 (636B) Tick (FUN-00121cb0 key-checks on f+0xb8/0xbc (press-up/down):
     if f+0xe4 enabled and frames (f+0xd4/0xdc) set: per-key advance slide-t
     (f+0x78) 0..1 (f+0xd8/f+0xd4) or 0..-1 (f+0xe0/f+0xdc); recompute f+0x94/
     0x98 = pos + t * offsets; FUN-00235180 base-tick) */
void QuadzillaWidgetHighlightIcon_Tick_002aed20(u64 self, u64 p2, u64 p3, u64 p4, u64 p5) { }
/* 002aefa0 (192B) JumpSlide (arg-2 == 0: counters 0, t = 0; < 0: f+0xe0 = -arg,
     t = -(arg / f+0xdc); > 0: f+0xd8 = arg, t = arg / f+0xd4; recompute f+0x94/
     0x98) */
void QuadzillaWidgetHighlightIcon_JumpSlide_002aefa0(int self, long p2) { }
/* 002399e0 (8B) thunk_FUN_00235050 */
void thunk_FUN_00235050_002399e0() { }
/* 002399f0 (8B) thunk_FUN_002350d0 (focus-out: f+0x38 = 0; vptr+0x24/0x1c hides) */
void thunk_FUN_002350d0_002399f0(u64 self) { }

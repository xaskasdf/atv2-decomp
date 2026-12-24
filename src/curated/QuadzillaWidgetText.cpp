/* QuadzillaWidgetText - 18 funcs (UI text-list widget + text-icon widget)
 * globals: DAT_00460f10 (str-sep), DAT_00408398 (+0x1c table), iRam0048a1e0
 *     (music-obj +0x6c)
 * tags/tables: 0x436c30/0x30d/0x30e/0x49b/0x4c8, 0x436c10 (font-path), 0x436db0-
 *     0x436fe0 (widget-settings), 0x436ff8-0x437068 (HighlightIcon-settings),
 *     0x437080-0x4370a0
 * fields (text-list): f+0x68 row-arr, +0x6c font, +0x70/0x74 ids, +0x78 mode,
 *     +0x7c state, +0xc0/0xc4 scale, +0xf4 count, +0xf8/0xfc colors, +0x100-0x108
 *     pos (x/y/stride), +0x10c width-mode, +0x114/0x118 focus-pair, +0x120/0x124
 *     shadow, +0x128/0x12c, +0x130 dirty
 * vtables: 0x45d790 (text-list), 0x45d6d0 (text-icon)
 * helpers: FUN-00234ed0/00234f50 (UIWidgets base), FUN-00235050/002350d0/
 *     00235160/00235170 (focus hooks), FUN-00239360/002393a0/00239420/00239940
 *     (text-icon base), FUN-002b47f0/002b48b0/002b4bd0/002b4f30 (PSX-screen-obj),
 *     PSXScreenObjects_internal_002b4920, FUN-001421b0/00142150/00142200/001422
 *     50/00142460 (per-item-parse), FUN-00141ca0, FUN-00103cf0/00103e30 (allocs),
 *     FUN-0036fb98/0036cb20 (ext-strip), FUN-00371398 (strtok-sep), FUN-00106370
 *     FUN-00103e70 free
 */

/* 002ad410 (68B) OnFocusIn (FUN-00235050 base; f+0x130 = 1; if f+0x114: SetColor
     (f+0x118)) */
void QuadzillaWidgetText_OnFocusIn_002ad410(u64 self) { }
/* 002ad460 (72B) OnFocusOut (FUN-002350d0 base; if f+0x114 == 0: f+0x130 = 0
     else SetColor (f+0xfc)) */
void QuadzillaWidgetText_OnFocusOut_002ad460(u64 self) { }
/* 002ad4b0 (48B) OnSelect (FUN-00235160 base; SetColor (f+0xfc)) */
void QuadzillaWidgetText_OnSelect_002ad4b0(u64 self) { }
/* 002ad4e0 (116B) HideRows (walk f+0xf4 rows (f+0x68 arr): child vptr+0x14) */
u32 QuadzillaWidgetText_HideRows_002ad4e0(int self) { }
/* 002ad560 (124B) SetColor (walk rows: child vptr+0x34 (param-2 color)) */
void QuadzillaWidgetText_SetColor_002ad560(int self, u64 p2) { }
/* 002ad5e0 (96B) ctor (FUN-00234ed0 base; vtable 0x45d790 at obj+8; f+0x68/0x6c
     /0x78/0x7c/0xc0/0xc4 = 0; f+0x70/0x74 = -1; f+200 = 1) */
QuadzillaWidgetText::QuadzillaWidgetText() { }
/* 002ad640 (128B) dtor (vtable; FUN-002b48b0 (f+0x68/0x6c release); f+0x78 = 0;
     FUN-00234f50 base; free-arg) */
long QuadzillaWidgetText::~QuadzillaWidgetText(short free) { }
/* 002ae220 (88B) Refresh (if f+0x7c == 0 or f+200 == 0: FUN-002b4bd0 (f+0x6c)
     else (f+0x68); FUN-00106370 base) */
void QuadzillaWidgetText_Refresh_002ae220(u64 self) { }
/* 002ae370 (52B) Reset (FUN-00235170 base; f+0x7c = 0; f+200 = 1; f+0xc4 = 0) */
void QuadzillaWidgetText_Reset_002ae370(int self) { }
/* 002ae540 (12B) SetState1 (f+200 = 1) */
void QuadzillaWidgetText_SetState1_002ae540(int self) { }
/* 002ae550 (8B) SetState0 (f+200 = 0) */
void QuadzillaWidgetText_SetState0_002ae550(int self) { }
/* 002ae560 (52B) text-icon ctor (FUN-00239360 base; vtable 0x45d6d0 at obj+8) */
QuadzillaWidgetText_Icon::Ctor_002ae560(u64 self) { }
/* 002ae5a0 (96B) text-icon dtor (vtable; FUN-002393a0 base; free-arg) */
long QuadzillaWidgetText_Icon_Dtor_002ae5a0(long self, short free) { }
/* 002ae600 (40B) icon-ctor-full (UIWidgets_internal_00239420 base) */
u64 QuadzillaWidgetText_Icon_CtorFull_002ae600(u64 self) { }
/* 002ae630 (40B) icon-sel (FUN-00239940 sel-change) */
u64 QuadzillaWidgetText_Icon_Sel_002ae630(u64 self) { }
/* 002ae750 (224B) RowFlags (thunk_FUN_002350d0; fetch table (cfg-0x408398 +0x1c
     by f+0x70 * 0x10): walk +0x58 rows (+0x5c arr): if child +0x1c: 2 x subs
     (+0x1c arr +0xc): bit3-clear + bit2-set (0xfb | 4)) */
void QuadzillaWidgetText_RowFlags_002ae750(int self) { }
/* 002ad1f0 (540B) QuadzillaUIWidgets_internal_002ad1f0 SetRows (f+0x68/0xf4 = 0;
     strtok (param-2, DAT_00460f10 sep): per-line: grow f+0x68 arr (FUN-00103cf
     0, tag 0x436c30/0x30d); alloc row (0x4c, 0x436c30/0x30e) via FUN-002b4f30;
     if f+0x10c == 0: child vptr+0xc (f+0x6c font, f+0x74 pos, strlen, str) else
     (fixed-width f+0x10c); child vptr+0x68 (f+0xf8 color) + vptr+0x34 (f+0xfc);
     child vptr+0x24 (f+0x100 x, f+0x104 + f+0x108 * row-idx y); if f+0x120:
     vptr+0x3c (f+0x124 shadow); if f+0x128: vptr+0x5c (f+0x12c); f+0x130 = 1) */
void QuadzillaUIWidgets_internal_002ad1f0(int self, u64 p2) { }
/* 002ad6c0 (2904B) QuadzillaUIWidgets_internal_002ad6c0 ctor-full (FUN-00234fb0
     base; f+0x7c = 0; FUN-00142200 (1.0, 0x436db8) -> f+0xc0; f+0xc4 = 0;
     key-flags walk (0x436dc8-0x436ec0, 16 slots -> f+0x80-0xbc ids 0x23-0x32,
     rest -1); FUN-00142200 (0x436ed0-0x436ee0 f/x/y) + FUN-001421b0 (0x436d98
     alpha) + FUN-00142200 (0x436db0 z) + FUN-00142250 (0x436ca0 rgb -> 0x437f00
     00 defaults); if f+0xc4 < 0: = music-obj +0x6c - 300 (z-under); font-path
     (0x436ee8 or 0x436ef8 fallback via FUN-00142150 0x436c10) + ext-strip (FUN_
     0036fb98/0036cb20); alloc (0x4c, 0x436c30/0x49b) + FUN-002b47f0; PSXScreen
     Objects_internal_002b4920 (f+0x68 sprite); f+0x70 = child+0x3c-id; geom (FUN
     -00142460 0x436f10/0x436f28 or 0x436f40/0x436f50 fallback) -> sprite pos/
     size; sprite +0x10 alpha +0x18 z +0x14 rgb; if f+0xc0 > 0: +0x30/0x34/0x38
     loop-args; if geom: +0x1c-0x28 src-rect + +0x40 bit0 = 1; second sprite (f+
     0x6c, 0x436f60/0x436f80, 0x436f90-0x436fe0, tag 0x4c8) mirrored; f+0x38 =
     1) */
QuadzillaUIWidgets_internal_002ad6c0(u64 self, u64 p2, u64 p3) { }

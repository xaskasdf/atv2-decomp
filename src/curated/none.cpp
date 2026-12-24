/* none (radial-dial UI widget) - 8 funcs (arc-angle wheel + cont-dial stubs)
 * constants: 0x3f800000=1.0, 6.2831855 = PI*2, 3.1415927 = PI
 * helpers: FUN-00235170/00235160/002350d0/00235050/00234fb0/00234f50/002352b0
 *     (UIWidgets_base), FUN-001064b0/00105fa0 (tick), FUN-001657c0/00164dd0
 *     (sheet-dir), FUN-001662b0 (angle-to-vec), FUN-00103e30 (alloc-tag),
 *     FUN-0034d200 (table), FUN-0036fa00/0013ca0 (queue), FUN-00103e70 free
 * mem-tags: 0x42e048-0x42e0d0/0xcb, 0x42e0a0, 0x42e078, 0x42e090/0x42e0b0/100
 * vtable: 0x458cb0 (wheel-dial)
 */

/* 00235250 (96B) dtor (vtable 0x458cb0; FUN_00234f50 base; free-arg) */
long QuadzillaUIWidgetDial::~QuadzillaUIWidgetDial(short free) { }
/* 00235460 (60B) Tick (inner FUN-00235580; FUN-001064b0 base) */
void QuadzillaUIWidgetDial::Tick(u32 self, u64 p2) { }
/* 002354a0 (76B) Draw (FUN-00235170 base; FUN-001657c0 (f+0x68; f+0x70);
     FUN-00164dd0 (f+0x68, f+0x80, f+0x90, 0, 1, 0)) */
void QuadzillaUIWidgetDial::Draw(int self) { }
/* 002354f0 (44B) OnFocusIn (FUN-00235050 base; FUN-00235660 follow) */
void QuadzillaUIWidgetDial::OnFocusIn(u64 self) { }
/* 00235520 (44B) OnFocusOut (FUN-002350d0 base; FUN-00235670 follow) */
void QuadzillaUIWidgetDial::OnFocusOut(u64 self) { }
/* 00235550 (44B) OnSelect (FUN-00235160 base; FUN-00235670 follow) */
void QuadzillaUIWidgetDial::OnSelect(u64 self) { }
/* 00235580 (212B) TurnDial (arg-1 +0xa0 (wheel-speed-turns) != 0: angle f+0xa4 =
     + p1 / (speed * 2pi); wrap-2pi; build vec via FUN-001662b0 (f+0xa4, f+0x68,
     set-vec (0,0,0,1 or 0,0,1,1))) */
void QuadzillaUIWidgetDial::TurnDial(float p1, int self) { }
/* 002352b0 (420B) ctor (FUN_00234fb0 base; load-vecs 0x42e048-0x42e068 into
     obj+0x70/0x80/0x90 (defaults 1.0s); FUN-00142200 (0, tags 0x42e078-0x42e0c8
     load obj+0xa0-0xa8; FUN-00141ca0 (+ 0x10c) defaults 0x42e0a0 fallback;
     alloc 0x1d0 tag 0x42e0d0/0xcb -> FUN_001b10d0 (1) -> obj+0x68 sheet; sheet
     vptr+0x168 slot+0xa4 (settings, 0, 0); obj+0x68 = sheet+8; FUN-00105fa0
     (self, sheet, -1)) */
QuadzillaUIWidgetDial::ctor(u64 self, u64 p2, u64 p3) { }
